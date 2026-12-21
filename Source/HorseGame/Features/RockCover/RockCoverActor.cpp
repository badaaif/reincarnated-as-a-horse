#include "Features/RockCover/RockCoverActor.h"

#include "Components/BoxComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/SphereComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Features/GenerationField/GenerationField.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerState.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/App.h"
#include "Pasture.h"

FString RockCoverArt::MeshPath(const rocks::Stone& Stone)
{
    static const TCHAR* Shapes[] = {TEXT("Pebble"), TEXT("Cobble"), TEXT("Slab"), TEXT("Boulder"), TEXT("Ledge")};
    static const TCHAR* Minerals[] = {TEXT("Granite"), TEXT("Sandstone"), TEXT("Slate")};
    static_assert(UE_ARRAY_COUNT(Shapes) == rocks::ShapeCount && UE_ARRAY_COUNT(Minerals) == rocks::MineralCount);
    const FString Name = FString::Printf(TEXT("SM_Rock_%s_%s_%s%s"), Shapes[Stone.shape], Stone.worn ? TEXT("Worn") : TEXT("Fresh"),
                                         Minerals[Stone.mineral], Stone.mossy ? TEXT("_Moss") : TEXT(""));
    return FString::Printf(TEXT("/Game/Features/RockCover/%s.%s"), *Name, *Name);
}

FTransform RockCoverArt::CollisionTransform(const rocks::Stone& Stone, FVector& OutBoxExtent, float& OutSphereRadius)
{
    const rocks::Footprint& F = Stone.footprint;
    OutBoxExtent = FVector::ZeroVector;
    OutSphereRadius = 0;
    if (F.box)
    {
        OutBoxExtent = FVector(F.halfLength, F.halfWidth, F.height / 2);
        return FTransform(FRotator(0, F.yaw, 0), FVector(Stone.x, Stone.y, Stone.z + F.height / 2));
    }
    // The sphere's top meets the boulder's top; its widest ring sits where a horse's chest meets it.
    OutSphereRadius = float(F.radius);
    return FTransform(FRotator::ZeroRotator, FVector(Stone.x, Stone.y, Stone.z + F.height - F.radius));
}

ARockCover::ARockCover()
{
    bReplicates = false;
    PrimaryActorTick.bCanEverTick = true;
    PrimaryActorTick.TickInterval = 0.25f;
    SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Origin")));
}

ARockCover* ARockCover::Find(const UWorld* World)
{
    if (!World)
        return nullptr;
    TActorIterator<ARockCover> It(const_cast<UWorld*>(World));
    return It ? *It : nullptr;
}

void ARockCover::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    if (bWaiting)
        return;
    if (AGenerationField* Field = AGenerationField::Find(GetWorld()))
    {
        bWaiting = true;
        SetActorTickEnabled(false);
        TWeakObjectPtr<ARockCover> Self(this);
        Field->WhenBuilt([Self](AGenerationField& Built) {
            if (Self.IsValid())
                Self->Build(Built);
        });
    }
}

void ARockCover::Build(AGenerationField& Field)
{
    const genfield::Field& Definition = Field.Definition();
    TArray<rocks::Stone> Stones;
    for (int32 PY = 0; PY < Definition.layout.patchesY; ++PY)
        for (int32 PX = 0; PX < Definition.layout.patchesX; ++PX)
        {
            const rocks::PatchStones Patch = rocks::plan(Definition, Settings, {PX, PY});
            if (!Patch.ok())
            {
                UE_LOG(LogTemp, Error, TEXT("RockCover patch %d,%d: %s"), PX, PY, UTF8_TO_TCHAR(Patch.error.c_str()));
                continue;
            }
            Stones.Append(Patch.stones.data(), static_cast<int32>(Patch.stones.size()));
        }
    // Collision on every peer, server included, from footprints alone.
    FString SolidIds;
    for (const rocks::Stone& S : Stones)
    {
        if (S.collision != rocks::Collision::Solid)
            continue;
        FVector Extent;
        float Radius;
        const FTransform At = RockCoverArt::CollisionTransform(S, Extent, Radius);
        UShapeComponent* Shape = nullptr;
        if (S.footprint.box)
        {
            auto* Box = NewObject<UBoxComponent>(this);
            Box->SetBoxExtent(Extent, false);
            Shape = Box;
        }
        else
        {
            auto* Sphere = NewObject<USphereComponent>(this);
            Sphere->SetSphereRadius(Radius, false);
            Shape = Sphere;
        }
        Shape->SetupAttachment(GetRootComponent());
        Shape->SetWorldTransform(At);
        Shape->SetCollisionProfileName(TEXT("BlockAll"));
        Shape->SetHiddenInGame(true);
        Shape->RegisterComponent();
        Solids.Add(Shape);
        SolidIds += FString::Printf(TEXT(" %016llx"), static_cast<unsigned long long>(S.id));
    }
    // Rendering peers draw every stone, one instanced batch per mesh.
    int32 Fallbacks = 0;
    if (FApp::CanEverRender() && GetNetMode() != NM_DedicatedServer)
    {
        UStaticMesh* Sphere = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Sphere.Sphere"));
        UStaticMesh* Cube = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
        UMaterialInterface* Basic = LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
        const FLinearColor Tints[] = {FLinearColor(0.25f, 0.24f, 0.22f), FLinearColor(0.32f, 0.13f, 0.08f), FLinearColor(0.1f, 0.12f, 0.15f)};
        TMap<FString, UInstancedStaticMeshComponent*> ByMesh;
        for (const rocks::Stone& S : Stones)
        {
            const FString Path = RockCoverArt::MeshPath(S);
            UStaticMesh* Mesh = LoadObject<UStaticMesh>(nullptr, *Path, nullptr, LOAD_NoWarn | LOAD_Quiet);
            FTransform At(FRotator(0, S.yaw, 0), FVector(S.x, S.y, S.z), FVector(S.scale[0], S.scale[1], S.scale[2]));
            FString Key = Path;
            if (!Mesh)
            {
                // Until Tools/RockCover/import_rocks.py has run: engine shapes, centred, 100 cm.
                const rocks::Size M = rocks::kModelled[S.shape];
                const bool bRound = !S.footprint.box;
                Mesh = bRound ? Sphere : Cube;
                At.SetScale3D(FVector(S.scale[0] * M.x, S.scale[1] * M.y, S.scale[2] * M.z) / 100);
                At.AddToTranslation(FVector(0, 0, S.scale[2] * M.z / 2));
                Key = FString::Printf(TEXT("%s-%d"), bRound ? TEXT("Sphere") : TEXT("Cube"), int32(S.mineral));
                ++Fallbacks;
            }
            UInstancedStaticMeshComponent*& Batch = ByMesh.FindOrAdd(Key);
            if (!Batch)
            {
                Batch = NewObject<UInstancedStaticMeshComponent>(this);
                Batch->SetupAttachment(GetRootComponent());
                Batch->SetStaticMesh(Mesh);
                Batch->SetCollisionEnabled(ECollisionEnabled::NoCollision);
                if (Key.StartsWith(TEXT("Sphere")) || Key.StartsWith(TEXT("Cube")))
                    if (auto* Tint = UMaterialInstanceDynamic::Create(Basic, this))
                    {
                        Tint->SetVectorParameterValue(TEXT("Color"), Tints[S.mineral]);
                        Batch->SetMaterial(0, Tint);
                    }
                Batch->RegisterComponent();
                Batches.Add(Batch);
            }
            Batch->AddInstance(At, true);
        }
    }
    bBuilt = true;
    UE_LOG(LogTemp, Display, TEXT("RockCover %s: %d stones, %d solid, %d batches, %d engine-shape fallbacks; solid ids%s"),
           ANSI_TO_TCHAR(Settings.name), Stones.Num(), Solids.Num(), Batches.Num(), Fallbacks, *SolidIds);
}

void URockCoverFeature::OnWorldBeginPlay(UWorld& World)
{
    Super::OnWorldBeginPlay(World);
    // Every peer, the dedicated server included, because solid stones block horses.
    World.SpawnActor<ARockCover>();
}

namespace
{
AHorseRunner* RockProbePeer(UWorld* World, const AHorseRunner& Self)
{
    for (TActorIterator<AHorseRunner> It(World); It; ++It)
        if (*It != &Self)
            return *It;
    return nullptr;
}

constexpr double RockProbeGravelEndU = 600;
constexpr double RockProbeStage = 260; // Staging distance from the boulder's edge.
} // namespace

const rocks::Stone* URockCoverProbe::Target(const genfield::Field& Field, const rocks::Preset& Preset)
{
    if (!bLookedUp)
    {
        TargetStone = rocks::probeBoulder(Field, Preset);
        bLookedUp = true;
    }
    return TargetStone ? &*TargetStone : nullptr;
}

bool URockCoverProbe::Stopped(const AHorseRunner& Horse, const rocks::Stone& Boulder, float DeltaTime)
{
    const double Distance = FVector2D::Distance(FVector2D(Horse.GetActorLocation()), FVector2D(Boulder.x, Boulder.y));
    Closest = FMath::Min(Closest, Distance);
    const double Contact = Boulder.footprint.radius + Horse.GetCapsuleComponent()->GetScaledCapsuleRadius();
    const bool bStill = Distance < Contact + 30 && Horse.GetVelocity().Size2D() < 60;
    StillFor = bStill ? StillFor + DeltaTime : 0;
    return StillFor > 0.4f;
}

void URockCoverProbe::Drive(AHorseRunner& Self, float DeltaTime)
{
    auto* Field = AGenerationField::Find(GetWorld());
    auto* Cover = ARockCover::Find(GetWorld());
    auto* Peer = RockProbePeer(GetWorld(), Self);
    if (!Field || !Field->IsBuilt() || !Cover || !Cover->IsBuilt() || !Peer)
    {
        if (Elapsed > 20)
            Fail(TEXT("the field or rock cover never appeared; enable GenerationField and RockCover on every process"));
        return;
    }
    const genfield::Field& Definition = Field->Definition();
    const rocks::Stone* Boulder = Target(Definition, Cover->Preset());
    if (!Boulder)
        return Fail(TEXT("this seed has no probe boulder in patch (0, 0); use the default -FieldSeed"));
    const FVector At = Self.GetActorLocation();
    const double U = At.X - Definition.layout.originX;
    if (Side == 0)
    {
        const APlayerState* Mine = Self.GetPlayerState();
        const APlayerState* Theirs = Peer->GetPlayerState();
        if (!Mine || !Theirs)
            return;
        Side = Mine->GetPlayerId() < Theirs->GetPlayerId() ? -1 : 1;
        Self.RequestGait(EHorseGait::Gallop);
        UE_LOG(LogTemp, Display, TEXT("RockCoverProbe: boulder %016llx at %.0f, %.0f radius %.0f, side %.0f"),
               static_cast<unsigned long long>(Boulder->id), Boulder->x, Boulder->y, Boulder->footprint.radius, Side);
    }
    const FVector Centre(Boulder->x, Boulder->y, At.Z);
    const double Radius = Boulder->footprint.radius;
    if (FVector2D::Distance(FVector2D(At), FVector2D(Centre)) < Radius * 0.9 - 10)
        return Fail(FString::Printf(TEXT("rode into boulder %016llx"), static_cast<unsigned long long>(Boulder->id)));
    if (Leg == 0)
    {
        // Gallop along the track, over its gravel, without slowing.
        const double V = genfield::detail::pathCentre(Definition.layout, U) + Side * 70;
        Self.AddMovementInput(FVector(250, V - (At.Y - Definition.layout.originY), 0).GetSafeNormal());
        if (U > 100 && U < RockProbeGravelEndU)
            SlowestOnGravel = FMath::Min(SlowestOnGravel, double(Self.GetVelocity().Size2D()));
        if (U >= RockProbeGravelEndU)
        {
            if (SlowestOnGravel < 0.6 * AHorseRunner::GaitSpeed(EHorseGait::Gallop))
                return Fail(FString::Printf(TEXT("gravel slowed the horse to %.0f cm/s"), SlowestOnGravel));
            Leg = 1;
        }
    }
    else if (Leg == 1)
    {
        // Reach a staging point 25 degrees to this rider's side of the line back to the track.
        const FVector Track(Definition.layout.originX + U, Definition.layout.originY + genfield::detail::pathCentre(Definition.layout, U), At.Z);
        const FVector Back = (Track - Centre).GetSafeNormal2D().RotateAngleAxis(25 * Side, FVector::UpVector);
        const FVector Stage = Centre + Back * (Radius + RockProbeStage);
        Self.AddMovementInput((Stage - At).GetSafeNormal2D());
        if (FVector::Dist2D(Stage, At) < 80)
            Leg = 2;
    }
    else if (Leg == 2)
    {
        // Straight at the centre, so nothing slides the horse around the stone.
        Self.AddMovementInput((Centre - At).GetSafeNormal2D());
        if (Stopped(Self, *Boulder, DeltaTime))
        {
            Leg = 3;
            bStopped = true;
            UE_LOG(LogTemp, Display, TEXT("RockCoverProbe: stopped by boulder %016llx at %.0f cm from its centre"),
                   static_cast<unsigned long long>(Boulder->id), Closest);
        }
    }
    else
    {
        const auto* Watcher = Peer->FindComponentByClass<URockCoverProbe>();
        if (Watcher && Watcher->bStopped)
            return Pass(FString::Printf(TEXT("galloped over gravel (slowest %.0f cm/s) and both horses stopped at boulder %016llx (%.0f and %.0f cm from its centre)"),
                                        SlowestOnGravel, static_cast<unsigned long long>(Boulder->id), Closest, Watcher->Closest));
    }
    if (Elapsed > 50)
        Fail(FString::Printf(TEXT("still on leg %d at %s after %.0f s"), Leg, *At.ToCompactString(), Elapsed));
}

void URockCoverProbe::Watch(AHorseRunner& Peer, float DeltaTime)
{
    auto* Field = AGenerationField::Find(GetWorld());
    auto* Cover = ARockCover::Find(GetWorld());
    if (!Field || !Field->IsBuilt() || !Cover || !Cover->IsBuilt() || bStopped)
        return;
    if (const rocks::Stone* Boulder = Target(Field->Definition(), Cover->Preset()))
    {
        if (FVector2D::Distance(FVector2D(Peer.GetActorLocation()), FVector2D(Boulder->x, Boulder->y)) < Boulder->footprint.radius * 0.9 - 20)
            return Fail(TEXT("watched the peer pass through the boulder"));
        bStopped = Stopped(Peer, *Boulder, DeltaTime);
    }
}
