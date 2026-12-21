#include "Features/WoodlandCover/WoodlandCoverActor.h"

#include "Components/BoxComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/HierarchicalInstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Features/GenerationField/GenerationField.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/App.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Net/UnrealNetwork.h"

namespace
{
const TCHAR* const WoodlandKindNames[] = {TEXT("YoungFir"), TEXT("MatureFir"), TEXT("OldFir"), TEXT("LeaningFir"), TEXT("RoundBroadleaf"),
                                          TEXT("TallBroadleaf"), TEXT("Shrub"), TEXT("Reeds"), TEXT("Stump"), TEXT("FallenLog")};
const TCHAR* const WoodlandTintNames[] = {TEXT("Summer"), TEXT("Autumn"), TEXT("Snow")};
const TCHAR* const WoodlandPresetNames[] = {TEXT("Showcase"), TEXT("OpenPair"), TEXT("Grove")};
static_assert(UE_ARRAY_COUNT(WoodlandKindNames) == woods::KindCount);

uint8 WoodlandParseIndex(const TCHAR* CommandLine, const TCHAR* Key, const TCHAR* const* Names, int32 Count)
{
    FString Value;
    if (FParse::Value(CommandLine, Key, Value))
        for (int32 I = 0; I < Count; ++I)
            if (Value.Equals(Names[I], ESearchCase::IgnoreCase))
                return uint8(I);
    return 0;
}
} // namespace

FString WoodlandCoverArt::MeshPath(woods::Kind Kind, woods::Tint Tint)
{
    const FString Name = FString::Printf(TEXT("SM_Woods_%s_%s"), WoodlandKindNames[Kind], WoodlandTintNames[uint8(Tint)]);
    return FString::Printf(TEXT("/Game/Features/WoodlandCover/%s.%s"), *Name, *Name);
}

uint8 WoodlandCoverArt::PresetFromCommandLine(const TCHAR* CommandLine)
{
    return WoodlandParseIndex(CommandLine, TEXT("WoodlandPreset="), WoodlandPresetNames, UE_ARRAY_COUNT(WoodlandPresetNames));
}

uint8 WoodlandCoverArt::TintFromCommandLine(const TCHAR* CommandLine)
{
    return WoodlandParseIndex(CommandLine, TEXT("WoodlandTint="), WoodlandTintNames, UE_ARRAY_COUNT(WoodlandTintNames));
}

woods::Preset WoodlandCoverArt::PresetByIndex(uint8 Index)
{
    return Index == 1 ? woods::openPair() : Index == 2 ? woods::grove() : woods::showcase();
}

AWoodlandCover::AWoodlandCover()
{
    bReplicates = true;
    bAlwaysRelevant = true;
    PrimaryActorTick.bCanEverTick = true;
    PrimaryActorTick.TickInterval = 0.25f;
    SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Origin")));
}

void AWoodlandCover::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);
    DOREPLIFETIME_CONDITION(AWoodlandCover, Preset, COND_InitialOnly);
    DOREPLIFETIME_CONDITION(AWoodlandCover, Tint, COND_InitialOnly);
}

AWoodlandCover* AWoodlandCover::Find(const UWorld* World)
{
    if (!World)
        return nullptr;
    TActorIterator<AWoodlandCover> It(const_cast<UWorld*>(World));
    return It ? *It : nullptr;
}

void AWoodlandCover::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    if (bWaiting)
        return;
    // The field may replicate after this actor on a client; wait for it either way.
    if (AGenerationField* Field = AGenerationField::Find(GetWorld()))
    {
        bWaiting = true;
        SetActorTickEnabled(false);
        TWeakObjectPtr<AWoodlandCover> Self(this);
        Field->WhenBuilt([Self](AGenerationField& Built) {
            if (Self.IsValid())
                Self->Build(Built);
        });
    }
}

void AWoodlandCover::AddSolid(const woods::Footprint& F)
{
    UShapeComponent* Shape = nullptr;
    if (F.solid == woods::Solid::Capsule)
    {
        auto* Capsule = NewObject<UCapsuleComponent>(this);
        Capsule->InitCapsuleSize(F.radius, F.halfHeight);
        Capsule->SetRelativeLocation(FVector(F.x, F.y, F.z));
        Shape = Capsule;
    }
    else if (F.solid == woods::Solid::Box)
    {
        auto* Box = NewObject<UBoxComponent>(this);
        Box->InitBoxExtent(FVector(F.halfLength, F.radius, F.radius));
        Box->SetRelativeLocationAndRotation(FVector(F.x, F.y, F.z), FRotator(0, F.yaw, 0));
        Shape = Box;
    }
    if (!Shape)
        return;
    Shape->SetupAttachment(GetRootComponent());
    Shape->SetCollisionProfileName(TEXT("BlockAll"));
    // Let the gameplay camera pass trunks instead of snapping in front of the horse.
    Shape->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);
    Shape->SetHiddenInGame(true);
    Shape->RegisterComponent();
    Solids.Add(Shape);
}

UHierarchicalInstancedStaticMeshComponent* AWoodlandCover::Batch(UStaticMesh* Mesh, float CullEnd, const FLinearColor* Colour)
{
    auto* Instances = NewObject<UHierarchicalInstancedStaticMeshComponent>(this);
    Instances->SetupAttachment(GetRootComponent());
    Instances->SetStaticMesh(Mesh);
    Instances->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Instances->SetCullDistances(CullEnd * 0.8f, CullEnd);
    Instances->WorldPositionOffsetDisableDistance = WindEnd;
    if (Colour)
    {
        UMaterialInterface* Base =
            LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"), nullptr, LOAD_NoWarn | LOAD_Quiet);
        if (auto* Tinted = UMaterialInstanceDynamic::Create(Base, this))
        {
            Tinted->SetVectorParameterValue(TEXT("Color"), *Colour);
            Instances->SetMaterial(0, Tinted);
        }
    }
    Instances->RegisterComponent();
    Batches.Add(Instances);
    return Instances;
}

void AWoodlandCover::Build(AGenerationField& Field)
{
    const woods::Preset Plan = WoodlandCoverArt::PresetByIndex(Preset);
    const woods::Tint Look = woods::Tint(FMath::Min<uint8>(Tint, 2));
    const genfield::Field& Definition = Field.Definition();
    TArray<woods::Item> Items;
    for (int32 PY = 0; PY < Definition.layout.patchesY; ++PY)
        for (int32 PX = 0; PX < Definition.layout.patchesX; ++PX)
        {
            const woods::PatchWoods Woods = woods::plan(Definition, Plan, {PX, PY});
            if (!Woods.ok())
            {
                UE_LOG(LogTemp, Error, TEXT("WoodlandCover patch %d,%d: %s"), PX, PY, UTF8_TO_TCHAR(Woods.error.c_str()));
                continue;
            }
            for (const woods::Item& Item : Woods.items)
                Items.Add(Item);
        }
    uint64 Digest = genfield::mix(uint64(Items.Num()));
    for (const woods::Item& Item : Items)
    {
        Digest = genfield::mix(Digest ^ Item.id);
        AddSolid(Item.footprint); // Server and clients alike: the horse must meet the same trunks.
        if (Item.kind == woods::OldFir)
        {
            Landmarks.Add(Item.id);
            LandmarkBases.Add(FVector(Item.x, Item.y, Item.z));
        }
    }
    const bool bRenders = GetNetMode() != NM_DedicatedServer && FApp::CanEverRender();
    bool bImported = true;
    if (bRenders)
    {
        TArray<TArray<FTransform>> Transforms;
        Transforms.SetNum(woods::KindCount);
        for (const woods::Item& Item : Items)
            Transforms[Item.kind].Emplace(FRotator(0, Item.yaw, 0), FVector(Item.x, Item.y, Item.z), FVector(Item.scale));
        UStaticMesh* Cylinder = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
        UStaticMesh* Cone = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cone.Cone"));
        const FLinearColor Bark(0.12f, 0.06f, 0.03f), Fir(0.02f, 0.12f, 0.08f), Leaf(Look == woods::Tint::Autumn ? FLinearColor(0.6f, 0.2f, 0.02f) : FLinearColor(0.08f, 0.25f, 0.04f));
        for (int32 K = 0; K < woods::KindCount; ++K)
        {
            if (Transforms[K].IsEmpty())
                continue;
            const auto Kind = woods::Kind(K);
            const float Cull = K >= woods::Shrub ? UnderstoryCull : float(Plan.crownDetailDistance);
            if (UStaticMesh* Mesh = LoadObject<UStaticMesh>(nullptr, *WoodlandCoverArt::MeshPath(Kind, Look), nullptr, LOAD_NoWarn | LOAD_Quiet))
            {
                // Trees cast shadows to frame the light; understory does not, so legs stay readable.
                auto* Instances = Batch(Mesh, Cull, nullptr);
                Instances->SetCastShadow(K < woods::Shrub || K == woods::FallenLog);
                Instances->AddInstances(Transforms[K], false, true);
                continue;
            }
            // Until Tools/WoodlandCover/import_trees.py has run: a cylinder trunk and a cone crown
            // built to the same woods::shape() numbers.
            bImported = false;
            const woods::Shape& S = woods::shape(Kind);
            TArray<FTransform> Trunks, Crowns;
            for (const FTransform& T : Transforms[K])
            {
                const double Scale = T.GetScale3D().X;
                const FVector Base = T.GetLocation();
                if (Kind == woods::FallenLog)
                {
                    Trunks.Emplace(FRotator(90, T.Rotator().Yaw, 0).Quaternion(), Base + FVector(0, 0, S.trunkRadius * Scale),
                                   FVector(2 * S.trunkRadius * Scale / 100, 2 * S.trunkRadius * Scale / 100, S.height * Scale / 100));
                    continue;
                }
                const double TrunkHeight = Kind == woods::Stump ? S.height : S.crownBase + 0.3 * (S.height - S.crownBase);
                if (S.trunkRadius > 0)
                    Trunks.Emplace(FQuat::Identity, Base + FVector(0, 0, TrunkHeight * Scale / 2),
                                   FVector(2 * S.trunkRadius * Scale / 100, 2 * S.trunkRadius * Scale / 100, TrunkHeight * Scale / 100));
                if (Kind != woods::Stump)
                    Crowns.Emplace(FQuat::Identity, Base + FVector(0, 0, (S.crownBase + (S.height - S.crownBase) / 2) * Scale),
                                   FVector(2 * S.crownRadius * Scale / 100, 2 * S.crownRadius * Scale / 100, (S.height - S.crownBase) * Scale / 100));
            }
            if (!Trunks.IsEmpty() && Cylinder)
                Batch(Cylinder, Cull, &Bark)->AddInstances(Trunks, false, true);
            if (!Crowns.IsEmpty() && Cone)
                Batch(Cone, Cull, K <= woods::LeaningFir ? &Fir : &Leaf)->AddInstances(Crowns, false, true);
        }
    }
    bBuilt = true;
    FString Ids;
    for (uint64 Id : Landmarks)
        Ids += FString::Printf(TEXT("%s%016llx"), Ids.IsEmpty() ? TEXT("") : TEXT(","), Id);
    UE_LOG(LogTemp, Display, TEXT("WoodlandCover %s: %d items, %d solid, landmarks %s, digest %016llx on %s%s"), WoodlandPresetNames[FMath::Min<uint8>(Preset, 2)],
           Items.Num(), Solids.Num(), *Ids, Digest, GetNetMode() == NM_Client ? TEXT("client") : TEXT("server"),
           !bRenders ? TEXT("") : bImported ? TEXT(", imported meshes") : TEXT(", placeholder shapes until import_trees.py runs"));
}

void UWoodlandCoverFeature::OnWorldBeginPlay(UWorld& World)
{
    Super::OnWorldBeginPlay(World);
    if (World.GetNetMode() == NM_Client)
        return;
    FActorSpawnParameters Params;
    Params.bDeferConstruction = true;
    auto* Cover = World.SpawnActor<AWoodlandCover>(AWoodlandCover::StaticClass(), FTransform::Identity, Params);
    if (!Cover)
        return;
    Cover->Configure(WoodlandCoverArt::PresetFromCommandLine(FCommandLine::Get()), WoodlandCoverArt::TintFromCommandLine(FCommandLine::Get()));
    Cover->FinishSpawning(FTransform::Identity);
}
