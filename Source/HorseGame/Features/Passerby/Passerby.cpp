#include "Features/Passerby/Passerby.h"

#include "Camera/PlayerCameraManager.h"
#include "Components/SceneComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Features/Passerby/Tourist.h"
#include "Features/RideNaqeeb/RideNaqeeb.h"
#include "Foundation/LowPolyMesh.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/PlayerController.h"
#include "Net/UnrealNetwork.h"
#include "Pasture.h"
#include "ProceduralMeshComponent.h"

namespace
{
const FName PasserbySlice(TEXT("Passerby"));
constexpr float CaptionRange = 3000;
constexpr float HorseCaptionHeight = 210; // above the capsule's middle, clear of name tags and hats

passerby::Horse SeenAs(const AHorseRunner& Horse)
{
    const FVector At = Horse.GetActorLocation(), Forward = Horse.GetActorForwardVector().GetSafeNormal2D(), Velocity = Horse.GetVelocity();
    return {Horse.GetUniqueID(), {At.X, At.Y, 0}, {Forward.X, Forward.Y, 0}, {Velocity.X, Velocity.Y, 0}, !Horse.GetCharacterMovement()->IsFalling()};
}

FPasserbyNews Announce(const passerby::State& State, AHorseRunner* Horse)
{
    FPasserbyNews News;
    News.Mode = static_cast<uint8>(State.mode);
    News.Since = State.since;
    News.Along = State.along;
    News.Way = State.way;
    News.From = LowPolyMesh::ToUnreal(State.from);
    News.To = LowPolyMesh::ToUnreal(State.to);
    News.Respect = State.respect;
    News.Lessons = State.lessons;
    News.Horse = Horse;
    return News;
}
} // namespace

APasserby::APasserby()
{
    bReplicates = true;
    bAlwaysRelevant = true;
    PrimaryActorTick.bCanEverTick = true;
    SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Ground")));
}

void APasserby::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);
    DOREPLIFETIME(APasserby, News);
}

TOptional<passerby::Route> APasserby::RouteOn(const FString& MapName)
{
    const FString Map = UWorld::RemovePIEPrefix(MapName);
    if (Map == TEXT("Entry"))
        return passerby::arena();
    if (Map == TEXT("PineTrail"))
        return passerby::pineTrail();
    return {};
}

APasserby* APasserby::Find(const UWorld* World)
{
    if (!World)
        return nullptr;
    TActorIterator<APasserby> It(const_cast<UWorld*>(World));
    return It ? *It : nullptr;
}

double APasserby::ServerNow(const UWorld& World)
{
    const auto* State = World.GetGameState();
    return State ? State->GetServerWorldTimeSeconds() : World.GetTimeSeconds();
}

passerby::State APasserby::GetState() const
{
    passerby::State State;
    State.mode = static_cast<passerby::Mode>(News.Mode);
    State.since = News.Since;
    State.along = News.Along;
    State.way = News.Way;
    State.from = {News.From.X, News.From.Y, News.From.Z};
    State.to = {News.To.X, News.To.Y, News.To.Z};
    State.respect = News.Respect;
    State.lessons = News.Lessons;
    State.horse = News.Horse ? News.Horse->GetUniqueID() : 0; // numbered separately on each machine
    return State;
}

void APasserby::BeginPlay()
{
    Super::BeginPlay();
    if (const TOptional<passerby::Route> Walk = RouteOn(GetWorld()->GetMapName()))
        Route = *Walk;
    if (HasAuthority())
    {
        Manners.state.along = Route.first();
        Manners.state.since = ServerNow(*GetWorld());
        News = Announce(Manners.state, nullptr);
    }
    if (GetNetMode() != NM_DedicatedServer)
        Build();
    UE_LOG(LogTemp, Display, TEXT("Passerby ready on a walk of %.0f m, lessons %d, mode %d"), Route.size() / 100, News.Lessons, int32(News.Mode));
}

void APasserby::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    std::vector<passerby::Horse> Horses;
    for (TActorIterator<AHorseRunner> It(GetWorld()); It; ++It)
        Horses.push_back(SeenAs(**It));
    const double Now = ServerNow(*GetWorld());
    Footing.step(Route, GetState(), Now, DeltaSeconds, Horses);
    SetActorLocationAndRotation(LowPolyMesh::ToUnreal(Footing.at), FRotator(0, Footing.yaw, 0));
    if (HasAuthority())
        Decide(Now, Horses);
    if (!Parts.IsEmpty())
        Draw(Now, Horses);
}

void APasserby::Decide(double Now, const std::vector<passerby::Horse>& Horses)
{
    const double Since = Manners.state.since;
    const passerby::Mode Mode = Manners.state.mode;
    auto Named = [this](uint32 Id) -> AHorseRunner* {
        for (TActorIterator<AHorseRunner> It(GetWorld()); It; ++It)
            if ((*It)->GetUniqueID() == Id)
                return *It;
        return nullptr;
    };
    for (const passerby::Manners::News& Event : Manners.step(Route, Now, Footing.at, Horses))
    {
        AHorseRunner* Horse = Named(Event.horse);
        if (!Horse)
            continue;
        if (Event.what == passerby::Manners::News::Kicks)
        {
            if (auto* Pride = Horse->FindComponentByClass<UHorsePride>())
                Pride->Kick(Now, Event.yaw);
        }
        else
            UE_LOG(LogTemp, Display, TEXT("Passerby %s %s"), *Horse->GetName(),
                   Event.what == passerby::Manners::News::Hit ? TEXT("taught the tourist some respect") : TEXT("kicked and missed"));
    }
    if (Manners.state.since != Since || Manners.state.mode != Mode)
    {
        News = Announce(Manners.state, Named(Manners.state.horse));
        ForceNetUpdate();
    }
}

UTextRenderComponent* APasserby::MakeLine(AActor& Owner, float Size, const FColor& Colour)
{
    auto Letters = [&Owner, Size](USceneComponent* Parent, const FColor& Ink) {
        auto* Text = NewObject<UTextRenderComponent>(&Owner);
        Text->SetupAttachment(Parent);
        Text->SetHorizontalAlignment(EHTA_Center);
        Text->SetVerticalAlignment(EVRTA_TextBottom);
        Text->SetWorldSize(Size);
        LowPolyMesh::SetCaptionMaterial(*Text);
        Text->SetTextRenderColor(Ink);
        Text->SetCastShadow(false);
        Text->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Text->SetVisibility(false);
        Text->RegisterComponent();
        return Text;
    };
    UTextRenderComponent* Text = Letters(Owner.GetRootComponent(), Colour);
    // A dark copy just behind keeps the letters readable against the sky and the snow.
    Letters(Text, FColor(24, 16, 14))->SetRelativeLocation(FVector(-1.5, .05 * Size, -.05 * Size));
    return Text;
}

bool APasserby::ShowLine(UTextRenderComponent& Text, const char* Line)
{
    const auto* Viewer = Text.GetWorld()->GetFirstPlayerController();
    const auto* Camera = Viewer ? Viewer->PlayerCameraManager.Get() : nullptr;
    const bool bShow = Line && Camera && FVector::DistSquared(Camera->GetCameraLocation(), Text.GetComponentLocation()) < FMath::Square(CaptionRange);
    if (Text.IsVisible() != bShow)
        Text.SetVisibility(bShow, true);
    if (!bShow)
        return false;
    const FString Words = UTF8_TO_TCHAR(Line);
    if (Text.Text.ToString() != Words)
    {
        Text.SetText(FText::FromString(Words));
        for (USceneComponent* Child : Text.GetAttachChildren())
            if (auto* Shade = Cast<UTextRenderComponent>(Child))
                Shade->SetText(FText::FromString(Words));
    }
    // Text faces its +X axis. Keep it upright and turned toward the camera.
    FRotator Face = (Camera->GetCameraLocation() - Text.GetComponentLocation()).Rotation();
    Face.Pitch = 0;
    Face.Roll = 0;
    Text.SetWorldRotation(Face);
    return true;
}

void APasserby::Build()
{
    UMaterialInterface* Paint = LowPolyMesh::Paint();
    for (int32 I = 0; I < passerby::kParts; ++I)
    {
        auto* Part = NewObject<UProceduralMeshComponent>(this);
        Part->SetupAttachment(RootComponent);
        Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Part->SetCastShadow(I < passerby::Eyes);
        Part->SetVisibility(false);
        Part->RegisterComponent();
        LowPolyMesh::AddSection(*Part, 0, passerby::shape(static_cast<passerby::Part>(I)), Paint);
        Parts.Add(Part);
    }
    Caption = MakeLine(*this, 24, FColor::White);
}

void APasserby::Draw(double Now, const std::vector<passerby::Horse>& Horses)
{
    passerby::Look Look;
    Look.state = GetState();
    Look.now = Now;
    Look.walked = Footing.walked;
    Look.pace = Footing.pace;
    const lowpoly::Quat Facing = lowpoly::about({0, 0, 1}, Footing.yaw);
    Look.strike = Facing.inverse().turn(Look.state.from - Footing.at);
    const passerby::Body Body = passerby::figure(Look);
    for (int32 I = 0; I < passerby::kParts; ++I)
    {
        const passerby::Placed& Placed = Body[I];
        if (Parts[I]->IsVisible() != Placed.shown)
            Parts[I]->SetVisibility(Placed.shown);
        if (Placed.shown)
            Parts[I]->SetRelativeTransform(FTransform(LowPolyMesh::ToUnreal(Placed.turn), LowPolyMesh::ToUnreal(Placed.at), FVector(Placed.size)));
    }
    HipHeight = Body[passerby::Torso].at.z;
    bool bHorseNear = false;
    for (const passerby::Horse& Horse : Horses)
        bHorseNear |= lowpoly::length(Horse.at - passerby::flat(Footing.at)) < passerby::kNoticed;
    Caption->SetRelativeLocation(FVector(0, 0, passerby::captionHeight(Body) + 25));
    ShowLine(*Caption, passerby::touristSays(Look.state, Now, bHorseNear));
}

UHorsePride::UHorsePride()
{
    PrimaryComponentTick.bCanEverTick = true;
}

void UHorsePride::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);
    DOREPLIFETIME(UHorsePride, Kicked);
}

void UHorsePride::Kick(double At, double Yaw)
{
    Kicked.At = At;
    Kicked.Yaw = float(Yaw);
    GetOwner()->ForceNetUpdate();
}

void UHorsePride::TickComponent(float Delta, ELevelTick Type, FActorComponentTickFunction* Tick)
{
    Super::TickComponent(Delta, Type, Tick);
    if (GetNetMode() == NM_DedicatedServer)
        return;
    if (!Naqeeb)
    {
        // RideNaqeeb registers its mesh when the horse is ready. Without it there is no kick to see.
        Naqeeb = GetOwner()->FindComponentByClass<UNaqeebMesh>();
        if (!Naqeeb)
            return;
        Naqeeb->AddTickPrerequisiteComponent(this);
        Caption = APasserby::MakeLine(*GetOwner(), 26, FColor(255, 190, 60));
        Caption->SetRelativeLocation(FVector(0, 0, HorseCaptionHeight));
    }
    // The wardrobe can swap the horse for its classic model at any time.
    if (Model != Naqeeb->GetSkeletalMeshAsset())
    {
        Model = Naqeeb->GetSkeletalMeshAsset();
        if (Model && !Kicker.setup(UNaqeebMesh::RestJoints(*Model)))
            UE_LOG(LogTemp, Error, TEXT("Passerby cannot find Naqeeb's joints, so the horse cannot kick"));
    }

    const auto* Tourist = APasserby::Find(GetWorld());
    if (!Tourist)
        return;
    const double Now = APasserby::ServerNow(*GetWorld());
    const passerby::State State = Tourist->GetState();
    const double SinceKick = Kicked.At < 0 ? -1 : Now - Kicked.At;
    const bool bPetted = State.mode == passerby::Mode::Pet && Tourist->GetHorse() == GetOwner();
    Petted = FMath::FInterpConstantTo(Petted, bPetted ? 1.f : 0.f, Delta, 3.f);

    std::vector<lowpoly::BoneTurn> Pose = Kicker.kick(SinceKick, Kicked.Yaw);
    const std::vector<lowpoly::BoneTurn> Joy = Kicker.enjoy(Petted, Now);
    Pose.insert(Pose.end(), Joy.begin(), Joy.end());
    Naqeeb->SetTurns(PasserbySlice, Pose);
    APasserby::ShowLine(*Caption, passerby::horseSays(State, GetOwner()->GetUniqueID(), Now, SinceKick));
}

void UPasserbyFeature::OnWorldBeginPlay(UWorld& World)
{
    Super::OnWorldBeginPlay(World);
    if (World.GetNetMode() != NM_Client && APasserby::RouteOn(World.GetMapName()))
        World.SpawnActor<APasserby>(APasserby::StaticClass(), FTransform::Identity);
}

void UPasserbyFeature::HorseReady(AHorseRunner& Horse)
{
    AddReplicatedComponent<UHorsePride>(Horse);
}
