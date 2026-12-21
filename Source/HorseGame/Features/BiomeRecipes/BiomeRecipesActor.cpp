#include "Features/BiomeRecipes/BiomeRecipesActor.h"

#include "Components/BoxComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/HierarchicalInstancedStaticMeshComponent.h"
#include "Components/SphereComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Features/GenerationField/GenerationField.h"
#include "Features/MeadowCover/MeadowCoverActor.h"
#include "Features/RockCover/RockCoverActor.h"
#include "Features/WoodlandCover/WoodlandCoverActor.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/App.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Net/UnrealNetwork.h"
#include <map>

namespace
{
const TCHAR* const BiomePresetNames[] = {TEXT("AlpineMeadow"), TEXT("PineForest"), TEXT("DryGrassland")};

UStaticMesh* BiomeLoadMesh(const TCHAR* Path) { return LoadObject<UStaticMesh>(nullptr, Path, nullptr, LOAD_NoWarn | LOAD_Quiet); }
} // namespace

namespace
{
// std::map, not TMap: a preset holds std::string and std::vector, which TMap would move with memcpy.
std::map<uint8, biome::Preset>& BiomeRegisteredPresets()
{
    static std::map<uint8, biome::Preset> Presets;
    return Presets;
}
} // namespace

void BiomeRecipesArt::RegisterPreset(uint8 Index, const biome::Preset& Preset)
{
    if (Index < 3 || Index == NoPreset)
    {
        UE_LOG(LogTemp, Error, TEXT("BiomeRecipes: preset index %d is reserved"), Index);
        return;
    }
    BiomeRegisteredPresets()[Index] = Preset;
}

biome::Preset BiomeRecipesArt::PresetByIndex(uint8 Index)
{
    if (Index >= 3)
        if (const auto Found = BiomeRegisteredPresets().find(Index); Found != BiomeRegisteredPresets().end())
            return Found->second;
    return Index == 1 ? biome::pineForest() : Index == 2 ? biome::dryGrassland() : biome::alpineMeadow();
}

uint8 BiomeRecipesArt::PresetIndex(const FString& Name)
{
    for (int32 I = 0; I < int32(UE_ARRAY_COUNT(BiomePresetNames)); ++I)
        if (Name.Equals(BiomePresetNames[I], ESearchCase::IgnoreCase))
            return uint8(I);
    return NoPreset;
}

FString BiomeRecipesArt::MeshPath(const biome::Batch& Batch)
{
    switch (Batch.source)
    {
    case biome::Source::Meadow:
        return MeadowCoverArt::MeshPath(meadow::Clump(Batch.kind), Batch.variant != 0);
    case biome::Source::Rocks:
    {
        rocks::Stone Stone;
        Stone.shape = rocks::Shape(Batch.kind);
        Stone.mineral = rocks::Mineral(Batch.variant & 3);
        Stone.worn = (Batch.variant & 4) != 0;
        Stone.mossy = (Batch.variant & 8) != 0;
        return RockCoverArt::MeshPath(Stone);
    }
    case biome::Source::Woods:
        return WoodlandCoverArt::MeshPath(woods::Kind(Batch.kind), woods::Tint(Batch.variant));
    }
    return FString();
}

BiomeRecipesArt::FDefinition BiomeRecipesArt::FromCommandLine(const TCHAR* CommandLine)
{
    FDefinition Out;
    FString Name;
    if (FParse::Value(CommandLine, TEXT("BiomePreset="), Name))
    {
        const uint8 Index = PresetIndex(Name);
        if (Index == NoPreset)
            UE_LOG(LogTemp, Warning, TEXT("BiomeRecipes: unknown preset '%s', using AlpineMeadow"), *Name);
        Out.From = Index == NoPreset ? 0 : Index;
    }
    if (FParse::Value(CommandLine, TEXT("BiomeBlendTo="), Name))
        Out.To = PresetIndex(Name);
    FString Range;
    if (FParse::Value(CommandLine, TEXT("BiomeBlend="), Range))
    {
        FString Left, Right;
        if (Range.Split(TEXT(":"), &Left, &Right))
            Out.BlendFrom = FCString::Atof(*Left), Out.BlendTo = FCString::Atof(*Right);
    }
    int32 Vista = 1;
    if (FParse::Value(CommandLine, TEXT("BiomeVista="), Vista))
        Out.bVista = Vista != 0;
    return Out;
}

biome::Recipe BiomeRecipesArt::ToRecipe(const FDefinition& Definition)
{
    std::vector<biome::Override> Overrides;
    if (Definition.bVista)
        Overrides.push_back(biome::vista());
    if (Definition.To == NoPreset)
        return biome::single(PresetByIndex(Definition.From), Overrides);
    return biome::transect(PresetByIndex(Definition.From), PresetByIndex(Definition.To), Definition.BlendFrom, Definition.BlendTo, Overrides);
}

TArray<double> BiomeRecipesArt::PackOverrides(const std::vector<biome::Override>& Overrides)
{
    TArray<double> Values;
    for (const biome::Override& O : Overrides)
        Values.Append({O.u0, O.v0, O.u1, O.v1, O.halfWidth, O.solids ? 1.0 : 0.0, O.understory ? 1.0 : 0.0, O.groundCover ? 1.0 : 0.0});
    return Values;
}

bool BiomeRecipesArt::UnpackOverrides(const TArray<double>& Values, std::vector<biome::Override>& Overrides)
{
    if (Values.Num() % 8)
        return false;
    for (int32 I = 0; I < Values.Num(); I += 8)
    {
        const double* V = &Values[I];
        Overrides.push_back({"Caller" + std::to_string(I / 8), V[0], V[1], V[2], V[3], V[4], V[5] != 0, V[6] != 0, V[7] != 0});
    }
    return true;
}

ABiomeRecipes::ABiomeRecipes()
{
    bReplicates = true;
    bAlwaysRelevant = true;
    PrimaryActorTick.bCanEverTick = true;
    PrimaryActorTick.TickInterval = 0.25f;
    USceneComponent* Origin = CreateDefaultSubobject<USceneComponent>(TEXT("Origin"));
    // Static, so the static solids can attach to it.
    Origin->SetMobility(EComponentMobility::Static);
    SetRootComponent(Origin);
}

void ABiomeRecipes::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);
    DOREPLIFETIME_CONDITION(ABiomeRecipes, From, COND_InitialOnly);
    DOREPLIFETIME_CONDITION(ABiomeRecipes, To, COND_InitialOnly);
    DOREPLIFETIME_CONDITION(ABiomeRecipes, BlendFrom, COND_InitialOnly);
    DOREPLIFETIME_CONDITION(ABiomeRecipes, BlendTo, COND_InitialOnly);
    DOREPLIFETIME_CONDITION(ABiomeRecipes, bVista, COND_InitialOnly);
    DOREPLIFETIME_CONDITION(ABiomeRecipes, ExtraOverrides, COND_InitialOnly);
    DOREPLIFETIME(ABiomeRecipes, ServerDigest);
}

ABiomeRecipes* ABiomeRecipes::Find(const UWorld* World)
{
    if (!World)
        return nullptr;
    TActorIterator<ABiomeRecipes> It(const_cast<UWorld*>(World));
    return It ? *It : nullptr;
}

void ABiomeRecipes::Configure(const BiomeRecipesArt::FDefinition& D)
{
    From = D.From, To = D.To, BlendFrom = D.BlendFrom, BlendTo = D.BlendTo, bVista = D.bVista;
}

void ABiomeRecipes::ConfigureOverrides(const std::vector<biome::Override>& Extra)
{
    ExtraOverrides = BiomeRecipesArt::PackOverrides(Extra);
}

void ABiomeRecipes::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    if (!bWaiting)
    {
        // Initial-only properties arrive with the actor; the field may replicate after it.
        if (AGenerationField* Field = AGenerationField::Find(GetWorld()))
        {
            bWaiting = true;
            Ground = Field;
            TWeakObjectPtr<ABiomeRecipes> Self(this);
            Field->WhenBuilt([Self](AGenerationField& Built) {
                if (Self.IsValid())
                    Self->Plan(Built);
            });
        }
        return;
    }
    if (Pending && Pending->Task.IsCompleted())
    {
        FPending Done = MoveTemp(*Pending);
        Pending.Reset();
        AppliedFor = Done.Checksum;
        Apply(Done.Task.GetResult(), Done.Recipe, Done.Seed);
    }
    // The field rebuilt with different ground: plan again. The old solids stay until then.
    const AGenerationField* Field = Ground.Get();
    if (Field && Field->IsBuilt() && (bBuilt || Pending) && Field->Checksum() != PlannedFor)
        Plan(*Field);
}

void ABiomeRecipes::Plan(const AGenerationField& Field)
{
    biome::Recipe Recipe = BiomeRecipesArt::ToRecipe(Definition());
    if (!BiomeRecipesArt::UnpackOverrides(ExtraOverrides, Recipe.overrides))
        UE_LOG(LogTemp, Error, TEXT("BiomeRecipes: %d caller override values are not whole overrides; ignoring them"), ExtraOverrides.Num());
    const genfield::Field Def = Field.Definition();
    PlannedFor = Field.Checksum();
    // A newer plan replaces any pending one; the older task finishes on its own and is dropped.
    FPending Next;
    Next.Recipe = Recipe;
    Next.Seed = Def.seed;
    Next.Checksum = PlannedFor;
    Next.Task = UE::Tasks::Launch(
        UE_SOURCE_LOCATION,
        [Def, Recipe] { return biome::planArea(Def, Recipe, {0, 0}, {Def.layout.patchesX - 1, Def.layout.patchesY - 1}); },
        UE::Tasks::ETaskPriority::BackgroundNormal);
    Pending.Emplace(MoveTemp(Next));
}

void ABiomeRecipes::AddSolid(const biome::Solid& S)
{
    const biome::Body& B = S.body;
    // Horses stand on rocks and logs, and character movement replicates what a horse stands on.
    // Every peer names a solid the same, from the field it was planned for and its id, and marks
    // it net-addressable, so a base sent by the server resolves on clients.
    const FName Name(*FString::Printf(TEXT("BiomeSolid_%08x_%016llx"), uint32(AppliedFor), (unsigned long long)S.id));
    UShapeComponent* Shape = nullptr;
    if (B.kind == biome::Body::Sphere)
    {
        auto* Sphere = NewObject<USphereComponent>(this, Name);
        Sphere->InitSphereRadius(float(B.ex));
        Shape = Sphere;
    }
    else if (B.kind == biome::Body::Box)
    {
        auto* Box = NewObject<UBoxComponent>(this, Name);
        Box->InitBoxExtent(FVector(B.ex, B.ey, B.ez));
        Shape = Box;
    }
    else
    {
        auto* Capsule = NewObject<UCapsuleComponent>(this, Name);
        Capsule->InitCapsuleSize(float(B.ex), float(B.ez));
        Shape = Capsule;
    }
    Shape->SetMobility(EComponentMobility::Static);
    Shape->SetupAttachment(GetRootComponent());
    Shape->SetRelativeLocationAndRotation(FVector(B.x, B.y, B.z), FRotator(0, B.yaw, 0));
    Shape->SetCollisionProfileName(TEXT("BlockAll"));
    Shape->SetGenerateOverlapEvents(false);
    Shape->SetNetAddressable();
    // As in RockCover: ledges and boulders block instead of becoming steps.
    if (S.layer == biome::Rocks)
        Shape->CanCharacterStepUpOn = ECB_No;
    // As in the woodland: the gameplay camera passes trunks and logs instead of snapping in front of the horse.
    if (S.layer != biome::Rocks)
        Shape->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);
    Shape->SetHiddenInGame(true);
    Shape->RegisterComponent();
    Solids.Add(Shape);
}

UHierarchicalInstancedStaticMeshComponent* ABiomeRecipes::Batch(UStaticMesh* Mesh, biome::Layer Layer, const FLinearColor* Colour)
{
    auto* Instances = NewObject<UHierarchicalInstancedStaticMeshComponent>(this);
    Instances->SetupAttachment(GetRootComponent());
    Instances->SetStaticMesh(Mesh);
    Instances->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    const bool bTall = Layer == biome::Trees || Layer == biome::Rocks || Layer == biome::Deadwood;
    const float Cull = Layer == biome::Trees ? TreeCull : Layer == biome::Understory ? UnderstoryCull : GroundCull;
    Instances->SetCullDistances(int32(Cull * 0.8f), int32(Cull));
    // Only tall pieces cast shadows, so grass and shrubs never darken the legs.
    Instances->SetCastShadow(bTall);
    Instances->bAffectDistanceFieldLighting = false;
    Instances->WorldPositionOffsetDisableDistance = int32(WindEnd);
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

void ABiomeRecipes::Apply(const std::vector<biome::PatchPlan>& Plans, const biome::Recipe& Recipe, uint64 Seed)
{
    if (!bBuilt && (TActorIterator<AMeadowCover>(GetWorld()) || ARockCover::Find(GetWorld()) || AWoodlandCover::Find(GetWorld())))
        UE_LOG(LogTemp, Warning, TEXT("BiomeRecipes: MeadowCover, RockCover or WoodlandCover is also enabled; their pieces will overlap the biome's"));
    // A rebuild: the old pieces go only now, in the same frame the new ones arrive.
    for (UShapeComponent* Old : Solids)
        if (Old)
        {
            // Free the name: a replan for the same field reuses it.
            Old->Rename(nullptr, nullptr, REN_DontCreateRedirectors | REN_NonTransactional);
            Old->DestroyComponent();
        }
    for (UHierarchicalInstancedStaticMeshComponent* Old : Batches)
        if (Old)
            Old->DestroyComponent();
    Solids.Reset();
    Batches.Reset();
    for (int32& C : Counts)
        C = 0;
    std::vector<biome::Solid> All;
    for (const biome::PatchPlan& Plan : Plans)
    {
        if (!Plan.ok())
        {
            UE_LOG(LogTemp, Error, TEXT("BiomeRecipes patch %lld,%lld: %s"), (long long)Plan.patch.x, (long long)Plan.patch.y, UTF8_TO_TCHAR(Plan.error.c_str()));
            continue;
        }
        for (int32 L = 0; L < biome::LayerCount; ++L)
            Counts[L] += int32(Plan.count(biome::Layer(L)));
        All.insert(All.end(), Plan.solids.begin(), Plan.solids.end());
    }
    // Server and clients alike: a horse must meet the same trunks and boulders everywhere.
    for (const biome::Solid& S : All)
        AddSolid(S);
    LocalDigest = biome::digest(All, Seed);
    if (HasAuthority())
        ServerDigest = LocalDigest;

    const bool bRenders = GetNetMode() != NM_DedicatedServer && FApp::CanEverRender();
    int32 Placeholders = 0;
    if (bRenders)
    {
        UStaticMesh* Tuft = BiomeLoadMesh(TEXT("/Game/Features/PineValley/Tuft.Tuft"));
        UStaticMesh* Sphere = BiomeLoadMesh(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
        UStaticMesh* Cube = BiomeLoadMesh(TEXT("/Engine/BasicShapes/Cube.Cube"));
        UStaticMesh* Cylinder = BiomeLoadMesh(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
        UStaticMesh* Cone = BiomeLoadMesh(TEXT("/Engine/BasicShapes/Cone.Cone"));
        const FLinearColor Stone(0.25f, 0.24f, 0.22f), Bark(0.12f, 0.06f, 0.03f), Fir(0.02f, 0.12f, 0.08f), Leaf(0.08f, 0.25f, 0.04f);
        // Gather each named batch across patches, so one mesh is one component.
        TMap<FString, TArray<FTransform>> Gathered;
        TMap<FString, const biome::Batch*> Sample;
        for (const biome::PatchPlan& Plan : Plans)
            for (const biome::Batch& B : Plan.batches)
            {
                const FString Name = UTF8_TO_TCHAR(B.name.c_str());
                Sample.FindOrAdd(Name) = &B;
                TArray<FTransform>& Into = Gathered.FindOrAdd(Name);
                for (const biome::Placed& P : B.items)
                    // Ground cover sinks 1 cm so no clump floats over a facet edge.
                    Into.Emplace(FRotator(0, P.yaw, 0), FVector(P.x, P.y, P.z - (B.source == biome::Source::Meadow ? 1 : 0)),
                                 FVector(P.scale[0], P.scale[1], P.scale[2]));
            }
        for (const TPair<FString, TArray<FTransform>>& Entry : Gathered)
        {
            const biome::Batch& B = *Sample[Entry.Key];
            if (UStaticMesh* Mesh = BiomeLoadMesh(*BiomeRecipesArt::MeshPath(B)))
            {
                Batch(Mesh, B.layer, nullptr)->AddInstances(Entry.Value, false, true);
                continue;
            }
            // Until the slices' import scripts have run: the same stand-ins the slices use.
            ++Placeholders;
            if (B.source == biome::Source::Meadow)
            {
                if (B.layer == biome::Grass && Tuft)
                    Batch(Tuft, B.layer, nullptr)->AddInstances(Entry.Value, false, true);
                continue;
            }
            if (B.source == biome::Source::Rocks)
            {
                const rocks::Size M = rocks::kModelled[B.kind];
                const bool bRound = B.kind == rocks::Pebble || B.kind == rocks::Cobble || B.kind == rocks::Boulder;
                TArray<FTransform> Shapes;
                for (FTransform T : Entry.Value)
                {
                    const FVector S = T.GetScale3D();
                    T.SetScale3D(FVector(S.X * M.x, S.Y * M.y, S.Z * M.z) / 100);
                    T.AddToTranslation(FVector(0, 0, S.Z * M.z / 2));
                    Shapes.Add(T);
                }
                if (UStaticMesh* Mesh = bRound ? Sphere : Cube)
                    Batch(Mesh, B.layer, &Stone)->AddInstances(Shapes, false, true);
                continue;
            }
            const auto Kind = woods::Kind(B.kind);
            const woods::Shape& S = woods::shape(Kind);
            TArray<FTransform> Trunks, Crowns;
            for (const FTransform& T : Entry.Value)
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
                Batch(Cylinder, B.layer, &Bark)->AddInstances(Trunks, false, true);
            if (!Crowns.IsEmpty() && Cone)
                Batch(Cone, B.layer, Kind <= woods::LeaningFir ? &Fir : &Leaf)->AddInstances(Crowns, false, true);
        }
    }
    bBuilt = true;
    UE_LOG(LogTemp, Display,
           TEXT("BiomeRecipes %s%s%s built: trees %d, rocks %d, deadwood %d, understory %d, stones %d, grass %d, flowers %d; %d solids, digest %016llx on %s%s"),
           UTF8_TO_TCHAR(Recipe.from.name.c_str()), Recipe.to ? TEXT(" to ") : TEXT(""), Recipe.to ? UTF8_TO_TCHAR(Recipe.to->name.c_str()) : TEXT(""),
           Counts[biome::Trees], Counts[biome::Rocks], Counts[biome::Deadwood], Counts[biome::Understory], Counts[biome::Stones], Counts[biome::Grass],
           Counts[biome::Flowers], Solids.Num(), (unsigned long long)LocalDigest, GetNetMode() == NM_Client ? TEXT("client") : TEXT("server"),
           !bRenders ? TEXT("") : Placeholders ? TEXT(", placeholder shapes for missing meshes") : TEXT(", imported meshes"));
}

void UBiomeRecipesFeature::OnWorldBeginPlay(UWorld& World)
{
    Super::OnWorldBeginPlay(World);
    if (World.GetNetMode() == NM_Client)
        return;
    FActorSpawnParameters Params;
    Params.bDeferConstruction = true;
    auto* Biome = World.SpawnActor<ABiomeRecipes>(ABiomeRecipes::StaticClass(), FTransform::Identity, Params);
    if (!Biome)
        return;
    Biome->Configure(BiomeRecipesArt::FromCommandLine(FCommandLine::Get()));
    Biome->FinishSpawning(FTransform::Identity);
}
