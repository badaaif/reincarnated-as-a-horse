#include "Features/Paddock/PaddockFeature.h"

#include "Engine/World.h"
#include "EngineUtils.h"
#include "Features/MeadowReview/MeadowReviewFeature.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/Controller.h"
#include "GameFramework/PlayerController.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Net/UnrealNetwork.h"
#include "Pasture.h"
#include "TimerManager.h"

namespace
{
// A returned rider keeps the spot's facing once its horse stands within reach of the spot, for
// a moment, or gives up if the correction never arrives.
constexpr double PaddockFaceReach = 100;
constexpr float PaddockFaceHold = 0.5f;
constexpr float PaddockFaceWait = 3.f;

// The starts other riders hold.
std::array<bool, paddock::kStarts> PaddockClaims(const TMap<TWeakObjectPtr<AHorseRunner>, int32>& Starts, const AHorseRunner* Except)
{
    std::array<bool, paddock::kStarts> Out{};
    for (const auto& Entry : Starts)
        if (Entry.Key.IsValid() && Entry.Key.Get() != Except && Entry.Value >= 0 && Entry.Value < int32(paddock::kStarts))
            Out[size_t(Entry.Value)] = true;
    return Out;
}
} // namespace

PaddockArt::FOptions PaddockArt::FromCommandLine(const TCHAR* CommandLine)
{
    FOptions Out;
    Out.bBare = FParse::Param(CommandLine, TEXT("PaddockBare"));
    return Out;
}

TArray<FString> PaddockArt::Conflicts(const TCHAR* CommandLine)
{
    FString List;
    FParse::Value(CommandLine, TEXT("PastureFeatures="), List, false);
    TArray<FString> Out;
    for (const TCHAR* Name : {TEXT("MeadowReview"), TEXT("GenerationField"), TEXT("BiomeRecipes"), TEXT("MeadowFarm"), TEXT("MeadowCover"),
                              TEXT("RockCover"), TEXT("WoodlandCover"), TEXT("PineCorridor"), TEXT("StreamBanks"), TEXT("StreamFord"),
                              TEXT("PlanetGround"), TEXT("GroundStreaming")})
        if (UPastureFeature::IsListed(List, Name))
            Out.Add(Name);
    return Out;
}

FTransform PaddockArt::SpotTransform(int32 Spot)
{
    const auto All = paddock::spots();
    const paddock::Spot& S = All[size_t(FMath::Clamp(Spot, 0, int32(paddock::kSpots) - 1))];
    const double Ground = genfield::surfaceHeight(paddock::field(), S.x, S.y);
    // A little above the resting height, so the capsule settles onto the facets rather than into them.
    return FTransform(FRotator(0, S.yaw, 0), FVector(S.x, S.y, Ground + paddock::kCapsuleHalfHeight + 5));
}

UPaddockFeature* UPaddockFeature::Find(const UWorld* World)
{
    UPaddockFeature* Feature = World ? World->GetSubsystem<UPaddockFeature>() : nullptr;
    return Feature && Feature->IsActive() ? Feature : nullptr;
}

void UPaddockFeature::OnWorldBeginPlay(UWorld& World)
{
    Super::OnWorldBeginPlay(World);
    const TCHAR* CommandLine = FCommandLine::Get();
    Flags = PaddockArt::FromCommandLine(CommandLine);
    bChecked = true;
    const TArray<FString> Clashes = PaddockArt::Conflicts(CommandLine);
    if (Clashes.Num())
    {
        UE_LOG(LogTemp, Error, TEXT("Paddock stays off: it builds the review meadow itself, so drop %s from -PastureFeatures"),
               *FString::Join(Clashes, TEXT(", ")));
        return;
    }
    if (!APastureState::UsesBuiltInArena(World.GetMapName()))
    {
        UE_LOG(LogTemp, Error, TEXT("Paddock stays off: it builds into the built-in arena, so run it on the default Entry map, not %s"),
               *World.GetMapName());
        return;
    }
    bActive = true;
    if (World.GetNetMode() == NM_Client)
        return;

    FString Error;
    if (!MeadowReviewArt::SpawnScene(World, Flags.bBare, Error))
    {
        UE_LOG(LogTemp, Error, TEXT("Paddock stays off: the meadow preset was refused: %s"), *Error);
        bActive = false;
        return;
    }
    // The record from the plain layout; the biome's own solid digest follows from BiomeRecipes.
    // The record from the plain layout. The server does not plan the biome, so solids are checked
    // offline (build/paddock) and traced by PaddockProbe; BiomeRecipes logs the solid digest.
    const review::Scene Scene = Flags.bBare ? paddock::bare() : review::describe();
    const paddock::Report Report = paddock::inspect(Scene);
    for (const std::string& Problem : Report.problems)
        UE_LOG(LogTemp, Error, TEXT("Paddock layout: %s"), UTF8_TO_TCHAR(Problem.c_str()));
    TArray<FString> Lines;
    FString(UTF8_TO_TCHAR(paddock::record(Scene, Report, !Flags.bBare).c_str())).ParseIntoArrayLines(Lines);
    for (const FString& Line : Lines)
        UE_LOG(LogTemp, Display, TEXT("Paddock record: %s"), *Line);
    World.GetTimerManager().SetTimer(LimitTimer, FTimerDelegate::CreateUObject(this, &UPaddockFeature::CheckLimits), 0.1f, true);
}

void UPaddockFeature::Deinitialize()
{
    if (UWorld* World = GetWorld())
        World->GetTimerManager().ClearTimer(LimitTimer);
    Super::Deinitialize();
}

int32 UPaddockFeature::StartOf(const AHorseRunner& Horse) const
{
    const int32* Start = Starts.Find(TWeakObjectPtr<AHorseRunner>(const_cast<AHorseRunner*>(&Horse)));
    return Start ? *Start : paddock::kNone;
}

int32 UPaddockFeature::Place(AHorseRunner& Horse, int32 Own)
{
    std::vector<paddock::Point> Others;
    for (TActorIterator<AHorseRunner> It(Horse.GetWorld()); It; ++It)
        if (*It != &Horse)
            Others.push_back({It->GetActorLocation().X, It->GetActorLocation().Y});
    const int32 Spot = paddock::choose(Others, PaddockClaims(Starts, &Horse), Own);
    const FTransform At = PaddockArt::SpotTransform(Spot);
    Horse.SetActorLocationAndRotation(At.GetLocation(), At.GetRotation(), false, nullptr, ETeleportType::TeleportPhysics);
    if (UCharacterMovementComponent* Movement = Horse.GetCharacterMovement())
        Movement->StopMovementImmediately();
    if (AController* Controller = Horse.GetController())
    {
        Controller->SetControlRotation(At.Rotator());
        // A remote rider's own screen turns too. At a join the controller is not there yet, and
        // the game mode turns the new rider to the horse's facing when it possesses it.
        if (UPaddockRider* Rider = Horse.FindComponentByClass<UPaddockRider>(); Rider && !Controller->IsLocalController())
            Rider->ClientFace(At.Rotator(), At.GetLocation());
    }
    Horse.ForceNetUpdate();
    return Spot;
}

void UPaddockFeature::HorseReady(AHorseRunner& Horse)
{
    if (!bChecked)
    {
        // A horse can only begin play after the world has, but stay safe if the order ever changes.
        Flags = PaddockArt::FromCommandLine(FCommandLine::Get());
        bActive = PaddockArt::Conflicts(FCommandLine::Get()).Num() == 0 && APastureState::UsesBuiltInArena(Horse.GetWorld()->GetMapName());
        bChecked = true;
    }
    if (!bActive || !Horse.HasAuthority())
        return;
    for (auto It = Starts.CreateIterator(); It; ++It)
        if (!It.Key().IsValid())
            It.RemoveCurrent();
    UPaddockRider* Rider = AddReplicatedComponent<UPaddockRider>(Horse);
    // Before the first replication, so every client receives the horse where it stands.
    const int32 Spot = Place(Horse, paddock::kNone);
    // A start someone else holds (taken only when every return spot is occupied) stays theirs.
    if (Spot < int32(paddock::kStarts) && !PaddockClaims(Starts, &Horse)[size_t(Spot)])
    {
        Starts.Add(TWeakObjectPtr<AHorseRunner>(&Horse), Spot);
        if (Rider)
            Rider->Start = Spot;
    }
    UE_LOG(LogTemp, Display, TEXT("Paddock: %s joins at %s (%.0f, %.0f)"), *Horse.GetName(), UTF8_TO_TCHAR(paddock::spots()[size_t(Spot)].name),
           Horse.GetActorLocation().X, Horse.GetActorLocation().Y);
}

int32 UPaddockFeature::ReturnHorse(AHorseRunner& Horse, const TCHAR* Why)
{
    if (!bActive || !Horse.HasAuthority())
        return paddock::kNone;
    const FVector From = Horse.GetActorLocation();
    const int32 Spot = Place(Horse, StartOf(Horse));
    UE_LOG(LogTemp, Display, TEXT("Paddock: returned %s from (%.0f, %.0f, %.0f) to %s (%s)"), *Horse.GetName(), From.X, From.Y, From.Z,
           UTF8_TO_TCHAR(paddock::spots()[size_t(Spot)].name), Why);
    return Spot;
}

void UPaddockFeature::CheckLimits()
{
    UWorld* World = GetWorld();
    if (!World || !bActive)
        return;
    const genfield::Field Field = paddock::field();
    TArray<AHorseRunner*> Breached;
    TArray<paddock::Breach> Why;
    for (TActorIterator<AHorseRunner> It(World); It; ++It)
    {
        const FVector At = It->GetActorLocation();
        if (const paddock::Breach B = paddock::breach(Field, At.X, At.Y, At.Z); B != paddock::Breach::None)
        {
            Breached.Add(*It);
            Why.Add(B);
        }
    }
    for (int32 I = 0; I < Breached.Num(); ++I)
    {
        ++ReturnCount;
        ReturnHorse(*Breached[I], UTF8_TO_TCHAR(paddock::breachName(Why[I])));
    }
}

void UPaddockRider::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);
    DOREPLIFETIME(UPaddockRider, Start);
}

UPaddockRider::UPaddockRider()
{
    PrimaryComponentTick.bCanEverTick = true;
    PrimaryComponentTick.bStartWithTickEnabled = false;
}

void UPaddockRider::ClientFace_Implementation(FRotator NewFacing, FVector_NetQuantize At)
{
    HeldFacing = NewFacing;
    Target = At;
    Waited = 0;
    Held = 0;
    Face();
    SetComponentTickEnabled(true);
}

void UPaddockRider::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
    Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
    const AActor* Horse = GetOwner();
    Waited += DeltaTime;
    if (Horse && FVector::Dist2D(Horse->GetActorLocation(), Target) < PaddockFaceReach)
    {
        Face();
        Held += DeltaTime;
    }
    if (!Horse || Held > PaddockFaceHold || Waited > PaddockFaceWait)
        SetComponentTickEnabled(false);
}

void UPaddockRider::Face()
{
    auto* Horse = Cast<APawn>(GetOwner());
    if (!Horse)
        return;
    Horse->SetActorRotation(HeldFacing);
    if (AController* Controller = Horse->GetController())
        Controller->SetControlRotation(HeldFacing);
}
