#include "Features/PineCorridor/PineCorridorFeature.h"

#include "Engine/World.h"
#include "Features/BiomeRecipes/BiomeRecipesActor.h"
#include "Features/GenerationField/GenerationField.h"
#include "Features/StreamFord/StreamFordActor.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

std::vector<biome::Override> PineCorridorArt::ServerOverrides(const TCHAR* CommandLine, const corridor::Design& Design, FString& Error)
{
    const genfield::Field Field = GenerationFieldMesh::FromCommandLine(CommandLine);
    const stream::Design Stream = StreamFordArt::DesignFor(Field, StreamFordArt::FromCommandLine(CommandLine), nullptr);
    const corridor::Corridor Built = corridor::build(Field, Design, Stream);
    if (!Built.ok())
    {
        Error = UTF8_TO_TCHAR(Built.error.c_str());
        return {};
    }
    return Built.recipe.overrides;
}

void UPineCorridorFeature::Initialize(FSubsystemCollectionBase& Collection)
{
    Super::Initialize(Collection);
    // The stream must carve the field before the biome plans on it.
    Collection.InitializeDependency<UStreamFordFeature>();
    const corridor::Design Design;
    BiomeRecipesArt::RegisterPreset(PineCorridorArt::FirsIndex, corridor::firs(Design));
    BiomeRecipesArt::RegisterPreset(PineCorridorArt::MixedIndex, corridor::mixed(Design));
}

void UPineCorridorFeature::OnWorldBeginPlay(UWorld& World)
{
    Super::OnWorldBeginPlay(World);
    if (World.GetNetMode() == NM_Client)
        return;
    FString List;
    FParse::Value(FCommandLine::Get(), TEXT("PastureFeatures="), List, false);
    if (IsListed(List, TEXT("BiomeRecipes")) || IsListed(List, TEXT("PlanetGround")))
        UE_LOG(LogTemp, Warning, TEXT("PineCorridor runs its own biome on the test field: drop BiomeRecipes and PlanetGround"));
    const corridor::Design Design;
    FString Error;
    const std::vector<biome::Override> Overrides = PineCorridorArt::ServerOverrides(FCommandLine::Get(), Design, Error);
    if (!Error.IsEmpty())
    {
        UE_LOG(LogTemp, Error, TEXT("PineCorridor refused: %s"), *Error);
        return;
    }
    FActorSpawnParameters Params;
    Params.bDeferConstruction = true;
    auto* Biome = World.SpawnActor<ABiomeRecipes>(ABiomeRecipes::StaticClass(), FTransform::Identity, Params);
    if (!Biome)
        return;
    BiomeRecipesArt::FDefinition Definition;
    Definition.From = PineCorridorArt::FirsIndex;
    Definition.To = PineCorridorArt::MixedIndex;
    Definition.BlendFrom = float(Design.gapU - Design.gapHalfWidth);
    Definition.BlendTo = float(Design.gapU + Design.gapHalfWidth);
    Definition.bVista = false; // The test field's sightline is not part of the corridor.
    Biome->Configure(Definition);
    Biome->ConfigureOverrides(Overrides);
    Biome->FinishSpawning(FTransform::Identity);
    UE_LOG(LogTemp, Display, TEXT("PineCorridor: biome with %d clearances, gate at U %.0f, gap at U %.0f"), int32(Overrides.size()),
           Design.gateU, Design.gapU);
}
