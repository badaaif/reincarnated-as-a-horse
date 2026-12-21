#include "Features/MeadowReview/MeadowReviewFeature.h"

#include "Components/CapsuleComponent.h"
#include "Engine/World.h"
#include "Features/BiomeRecipes/BiomeRecipesActor.h"
#include "Features/GenerationField/GenerationField.h"
#include "Features/HorseStyles/HorseLookComponent.h"
#include "Features/HorseStyles/HorseStyles.h"
#include "Features/MeadowVista/MeadowVistaActor.h"
#include "GameFramework/Controller.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/SpringArmComponent.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Pasture.h"

MeadowReviewArt::FOptions MeadowReviewArt::FromCommandLine(const TCHAR* CommandLine)
{
    FOptions Out;
    Out.bStage = FParse::Param(CommandLine, TEXT("MeadowReviewStage"));
    Out.bCapture = FParse::Param(CommandLine, TEXT("MeadowReviewCapture"));
    Out.bLate = FParse::Param(CommandLine, TEXT("MeadowReviewLate"));
    Out.bBare = FParse::Param(CommandLine, TEXT("MeadowReviewBare"));
    return Out;
}

TArray<FString> MeadowReviewArt::Conflicts(const TCHAR* CommandLine)
{
    FString List;
    FParse::Value(CommandLine, TEXT("PastureFeatures="), List, false);
    TArray<FString> Out;
    for (const TCHAR* Name : {TEXT("GenerationField"), TEXT("BiomeRecipes"), TEXT("MeadowFarm"), TEXT("MeadowCover"), TEXT("RockCover"),
                              TEXT("WoodlandCover"), TEXT("Paddock")})
        if (UPastureFeature::IsListed(List, Name))
            Out.Add(Name);
    return Out;
}

uint8 MeadowReviewArt::BiomePresetIndex()
{
    return BiomeRecipesArt::PresetIndex(UTF8_TO_TCHAR(review::recipe().from.name.c_str()));
}

FTransform MeadowReviewArt::SlotTransform(int32 Slot, bool bStage)
{
    const auto Starts = review::starts();
    const auto Lineup = review::lineup();
    const review::Pose Pose = bStage && Slot < int32(Lineup.size()) ? Lineup[Slot] : Starts[FMath::Clamp(Slot, 0, int32(Starts.size()) - 1)];
    const double Ground = genfield::surfaceHeight(review::field(), Pose.x, Pose.y);
    // A little above the capsule's resting height, so it settles onto the facets rather than into them.
    return FTransform(FRotator(0, Pose.yaw, 0), FVector(Pose.x, Pose.y, Ground + review::kCapsuleHalfHeight + 5));
}

void UMeadowReviewFeature::OnWorldBeginPlay(UWorld& World)
{
    Super::OnWorldBeginPlay(World);
    const TCHAR* CommandLine = FCommandLine::Get();
    Flags = MeadowReviewArt::FromCommandLine(CommandLine);
    const TArray<FString> Clashes = MeadowReviewArt::Conflicts(CommandLine);
    bChecked = true;
    if (Clashes.Num())
    {
        UE_LOG(LogTemp, Error, TEXT("MeadowReview stays off: it spawns its own field, biome and farm, so drop %s from -PastureFeatures"),
               *FString::Join(Clashes, TEXT(", ")));
        return;
    }
    bActive = true;
    if (World.GetNetMode() == NM_Client)
        return;

    FString Error;
    if (!MeadowReviewArt::SpawnScene(World, Flags.bBare, Error))
    {
        UE_LOG(LogTemp, Error, TEXT("MeadowReview preset refused: %s"), *Error);
        bActive = false;
        return;
    }
    if (Flags.bBare)
        UE_LOG(LogTemp, Display, TEXT("MeadowReview: bare field only, for comparison; no biome or farm"));
    float Hour = 0;
    if (!FParse::Value(CommandLine, TEXT("MeadowHour="), Hour) || Hour != float(review::kHour))
        UE_LOG(LogTemp, Warning, TEXT("MeadowReview: the record assumes -MeadowHour=%.0f on every process"), review::kHour);
    // One line to file with a capture.
    TArray<FString> Lines;
    FString(UTF8_TO_TCHAR(review::record(review::describe()).c_str())).ParseIntoArrayLines(Lines);
    for (const FString& Line : Lines)
        UE_LOG(LogTemp, Display, TEXT("MeadowReview record: %s"), *Line);
}

bool MeadowReviewArt::SpawnScene(UWorld& World, bool bBare, FString& Error)
{
    // Validate only; BiomeRecipes plans the patches itself, once, on every peer.
    const review::Scene Check = review::describe();
    if (!Check.ok())
    {
        Error = UTF8_TO_TCHAR(Check.error.c_str());
        return false;
    }
    FActorSpawnParameters Params;
    Params.bDeferConstruction = true;
    // The ground first, so the biome finds it on the server at once.
    if (auto* Field = World.SpawnActor<AGenerationField>(AGenerationField::StaticClass(), FTransform::Identity, Params))
    {
        Field->Configure(review::field());
        Field->FinishSpawning(FTransform::Identity);
    }
    if (bBare)
        return true;
    if (auto* Biome = World.SpawnActor<ABiomeRecipes>(ABiomeRecipes::StaticClass(), FTransform::Identity, Params))
    {
        BiomeRecipesArt::FDefinition Definition;
        Definition.From = BiomePresetIndex();
        Definition.To = BiomeRecipesArt::NoPreset;
        Definition.bVista = false; // The fixture's sightline belongs to the 2 x 1 test field.
        Biome->Configure(Definition);
        Biome->ConfigureOverrides(review::recipe().overrides);
        Biome->FinishSpawning(FTransform::Identity);
    }
    if (auto* Farm = World.SpawnActor<AMeadowFarm>(AMeadowFarm::StaticClass(), FTransform::Identity, Params))
    {
        Farm->Configure(review::farmPlace(), review::wind());
        Farm->FinishSpawning(FTransform::Identity);
    }
    return true;
}

int32 UMeadowReviewFeature::ClaimSlot(AHorseRunner& Horse)
{
    for (auto It = Slots.CreateIterator(); It; ++It)
        if (!It.Key().IsValid())
            It.RemoveCurrent();
    const int32 Count = int32(review::starts().size());
    for (int32 Slot = 0; Slot < Count; ++Slot)
    {
        bool bTaken = false;
        for (const auto& Entry : Slots)
            bTaken |= Entry.Value == Slot;
        if (!bTaken)
        {
            Slots.Add(TWeakObjectPtr<AHorseRunner>(&Horse), Slot);
            return Slot;
        }
    }
    return INDEX_NONE;
}

void UMeadowReviewFeature::HorseReady(AHorseRunner& Horse)
{
    if (!bChecked)
    {
        // A horse can only begin play after the world has, but stay safe if the order ever changes.
        Flags = MeadowReviewArt::FromCommandLine(FCommandLine::Get());
        bActive = MeadowReviewArt::Conflicts(FCommandLine::Get()).Num() == 0;
        bChecked = true;
    }
    if (!bActive)
        return;
    if (Horse.HasAuthority())
    {
        // Before the first replication: every client receives the horse at its slot.
        const int32 Slot = ClaimSlot(Horse);
        if (Slot == INDEX_NONE)
        {
            UE_LOG(LogTemp, Warning, TEXT("MeadowReview: every start is taken; %s keeps the arena start"), *Horse.GetName());
            return;
        }
        const bool bStage = Flags.bStage && Slot < int32(review::kReviewStarts);
        const FTransform At = MeadowReviewArt::SlotTransform(Slot, bStage);
        Horse.SetActorLocationAndRotation(At.GetLocation(), At.GetRotation(), false, nullptr, ETeleportType::TeleportPhysics);
        if (AController* Controller = Horse.GetController())
            Controller->SetControlRotation(At.Rotator());
        UE_LOG(LogTemp, Display, TEXT("MeadowReview: %s takes %s at (%.0f, %.0f) yaw %.0f"), *Horse.GetName(),
               UTF8_TO_TCHAR(bStage ? review::lineup()[Slot].role : review::starts()[Slot].role), At.GetLocation().X, At.GetLocation().Y,
               At.Rotator().Yaw);
        if (bStage)
        {
            auto* Dresser = NewObject<UMeadowReviewDresser>(&Horse);
            Dresser->bServer = true;
            // A listen server's own horse also needs this peer to accept the staged look.
            Dresser->bAccept = Horse.GetNetMode() != NM_DedicatedServer;
            Dresser->Outfit = review::lineup()[Slot].outfit;
            Dresser->RegisterComponent();
        }
    }
    else if (Flags.bStage && Horse.GetNetMode() != NM_DedicatedServer)
    {
        // Possession may reach this client later, so the component checks it as it ticks.
        auto* Dresser = NewObject<UMeadowReviewDresser>(&Horse);
        Dresser->bAccept = true;
        Dresser->RegisterComponent();
    }
    if (Flags.bCapture && Horse.GetNetMode() != NM_DedicatedServer)
    {
        // Every rendered horse gets one; it only acts on the locally controlled horse.
        auto* Camera = NewObject<UMeadowReviewCamera>(&Horse);
        Camera->RegisterComponent();
    }
}

UMeadowReviewDresser::UMeadowReviewDresser()
{
    PrimaryComponentTick.bCanEverTick = true;
    PrimaryComponentTick.TickInterval = 0.2f;
}

void UMeadowReviewDresser::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
    Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
    Waited += DeltaTime;
    if (bServer)
        TickServer(DeltaTime);
    if (bAccept)
        TickAccept(DeltaTime);
    if (!bServer && !bAccept)
        SetComponentTickEnabled(false);
}

void UMeadowReviewDresser::TickServer(float DeltaTime)
{
    // HorseStyles adds the wardrobe and look from its own HorseReady, before or after this feature's.
    auto* Wardrobe = GetOwner()->FindComponentByClass<UHorseWardrobe>();
    auto* Look = GetOwner()->FindComponentByClass<UHorseLookComponent>();
    if (!bDressed)
    {
        if (!Wardrobe)
        {
            if (Waited > 10)
            {
                UE_LOG(LogTemp, Warning, TEXT("MeadowReview: no wardrobe on %s; list HorseStyles to stage outfits"), *GetOwner()->GetName());
                bServer = false;
            }
            return;
        }
        if (Look)
        {
            Staged = Look->Look;
            HorseLook::WearOutfit(Staged, Outfit);
        }
        bDressed = true;
        UE_LOG(LogTemp, Display, TEXT("MeadowReview: dressed %s in outfit %x"), *GetOwner()->GetName(), Outfit);
    }
    // Put the staged look back over the rider's saved look until the hold ends.
    bool bChanged = false;
    if (Look && Look->Look != Staged)
    {
        Look->Look = Staged;
        bChanged = true;
    }
    if (Wardrobe && Wardrobe->Outfit != Outfit)
    {
        Wardrobe->Outfit = Outfit;
        bChanged = true;
    }
    if (bChanged)
    {
        GetOwner()->ForceNetUpdate();
        if (Held > 0)
            UE_LOG(LogTemp, Display, TEXT("MeadowReview: kept the staged outfit on %s over a saved look"), *GetOwner()->GetName());
    }
    Held += DeltaTime;
    if (Held > StageHold)
        bServer = false;
}

void UMeadowReviewDresser::TickAccept(float DeltaTime)
{
    auto* Horse = Cast<APawn>(GetOwner());
    auto* Look = GetOwner()->FindComponentByClass<UHorseLookComponent>();
    if (Waited > GiveUp || !Horse)
    {
        bAccept = false;
        return;
    }
    if (!Look || !Horse->IsLocallyControlled())
        return;
    // Only a request the server is holding back keeps the shown look apart from the replicated one
    // for this long; a normal round trip takes a fraction of a second.
    Mismatch = Look->Displayed() == Look->Look ? 0 : Mismatch + DeltaTime;
    // It may take more than one try if the request went out before the server had dressed the horse.
    if (Mismatch > AcceptAfter)
    {
        Look->Request(Look->Look);
        Mismatch = 0;
        UE_LOG(LogTemp, Display, TEXT("MeadowReview: showing the staged look on this screen instead of the saved one"));
    }
}

UMeadowReviewCamera::UMeadowReviewCamera()
{
    PrimaryComponentTick.bCanEverTick = true;
    PrimaryComponentTick.TickInterval = 0.1f;
    PrimaryComponentTick.bAllowTickOnDedicatedServer = false;
}

void UMeadowReviewCamera::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
    Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
    auto* Horse = Cast<AHorseRunner>(GetOwner());
    Waited += DeltaTime;
    if (!Horse || !Horse->IsLocallyControlled())
    {
        // Another player's horse, or possession has not reached this client yet.
        if (Waited > 15)
            SetComponentTickEnabled(false);
        return;
    }
    // Every HorseReady has run by the first tick, so Ride Naqeeb's chase settings are in place. Ride
    // Naqeeb sets TargetOffset once and drives SocketOffset each frame, so the capture leaves both to
    // it, raises the boom itself by the difference, and keeps the yaw, pitch and field of view.
    const review::Camera Chase, Capture = review::captureCamera();
    USpringArmComponent* Boom = Horse->GetBoom();
    Boom->TargetArmLength = float(Capture.arm);
    Boom->SetRelativeLocation(FVector(0, 0, Capture.offsetZ - Chase.offsetZ));
    UE_LOG(LogTemp, Display, TEXT("MeadowReview capture framing: arm %.1f, boom raised %.1f cm (ears %.0f%%, lowest hoof %.0f%%)"), Capture.arm,
           Capture.offsetZ - Chase.offsetZ, 100 * review::kEarsLine, 100 * review::kHoofLine);
    SetComponentTickEnabled(false);
}
