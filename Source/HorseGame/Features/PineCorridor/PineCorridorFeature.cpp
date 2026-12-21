#include "Features/PineCorridor/PineCorridorFeature.h"

#include "Engine/World.h"
#include "TimerManager.h"
#include "Features/BiomeRecipes/BiomeRecipesActor.h"
#include "Features/GenerationField/GenerationField.h"
#include "Features/StreamFord/StreamFordActor.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

std::vector<biome::Override> PineCorridorArt::Overrides(const genfield::Field& Field, const stream::Ground& Stream,
                                                     const corridor::Design& Design, FString& Error)
{
    if (const std::string Invalid = corridor::validate(Field.layout, Design); !Invalid.empty())
    {
        Error = UTF8_TO_TCHAR(Invalid.c_str());
        return {};
    }
    return corridor::overrides(Stream, Design);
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
    // StreamBanks spawns its own biome with the bank solids as clearances; two biomes would ignore
    // each other's solids. The two are alternatives until one recipe carries both.
    if (IsListed(List, TEXT("StreamBanks")))
    {
        UE_LOG(LogTemp, Error, TEXT("PineCorridor refused: StreamBanks is also listed. Use one or the other for now."));
        return;
    }
    if (IsListed(List, TEXT("BiomeRecipes")) || IsListed(List, TEXT("PlanetGround")))
        UE_LOG(LogTemp, Warning, TEXT("PineCorridor runs its own biome on the test field: drop BiomeRecipes and PlanetGround"));
    // Plan from the stream StreamFord actually carved, once it is in the field.
    World.GetTimerManager().SetTimer(WaitForStream, FTimerDelegate::CreateUObject(this, &UPineCorridorFeature::TrySpawn), 0.25f, true);
}

void UPineCorridorFeature::Deinitialize()
{
    if (UWorld* World = GetWorld())
        World->GetTimerManager().ClearTimer(WaitForStream);
    Super::Deinitialize();
}

void UPineCorridorFeature::TrySpawn()
{
    UWorld* World = GetWorld();
    const UStreamFordFeature* Stream = World ? World->GetSubsystem<UStreamFordFeature>() : nullptr;
    const AGenerationField* Field = World ? AGenerationField::Find(World) : nullptr;
    if (!Stream || !Stream->IsReady() || !Stream->GetStream() || !Field || !Field->IsBuilt())
        return; // Keep waiting; StreamFord logs its own refusal if it cannot carve.
    World->GetTimerManager().ClearTimer(WaitForStream);
    const corridor::Design Design;
    FString Error;
    const std::vector<biome::Override> Overrides = PineCorridorArt::Overrides(Field->Definition(), *Stream->GetStream(), Design, Error);
    if (!Error.IsEmpty())
    {
        UE_LOG(LogTemp, Error, TEXT("PineCorridor refused: %s"), *Error);
        return;
    }
    FActorSpawnParameters Params;
    Params.bDeferConstruction = true;
    auto* Biome = World->SpawnActor<ABiomeRecipes>(ABiomeRecipes::StaticClass(), FTransform::Identity, Params);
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
    UE_LOG(LogTemp, Display, TEXT("PineCorridor: biome with %d clearances from the carved stream, gate at U %.0f, gap at U %.0f"),
           int32(Overrides.size()), Design.gateU, Design.gapU);
}
