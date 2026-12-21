#pragma once

#include "CoreMinimal.h"
#include "Features/PineCorridor/PineCorridor.h"
#include "Engine/EngineTypes.h"
#include "Foundation/PastureFeature.h"
#include "PineCorridorFeature.generated.h"

namespace PineCorridorArt
{
// The BiomeRecipes preset indices this slice registers on every peer.
inline constexpr uint8 FirsIndex = 3, MixedIndex = 4;
// The corridor's clearances on the stream StreamFord carved into this field, or empty with an error
// when the field is too small for the corridor.
HORSEGAME_API std::vector<biome::Override> Overrides(const genfield::Field& Field, const stream::Ground& Stream,
                                                     const corridor::Design& Design, FString& Error);
} // namespace PineCorridorArt

// The pine corridor of #29 on the generation field and StreamFord's channel: a BiomeRecipes biome
// with the corridor's two presets blended across the forest gap, and StreamFord's clearances. The
// server spawns the biome actor itself; every peer registers the presets, so only the indices and
// clearances replicate. Use it instead of BiomeRecipes, MeadowCover, RockCover and WoodlandCover.
//
// Opt-in on every process: -PastureFeatures=GenerationField,StreamFord,PineCorridor -FieldPatches=3x2
// Planet ground is not supported yet: the region entry of #27 decides where a corridor goes.
// StreamBanks is an alternative for now: with both listed, the corridor refuses to spawn.
UCLASS()
class UPineCorridorFeature : public UPastureFeature
{
    GENERATED_BODY()
public:
    virtual void Initialize(FSubsystemCollectionBase& Collection) override;
    virtual void OnWorldBeginPlay(UWorld& World) override;
    virtual void Deinitialize() override;

private:
    void TrySpawn();
    FTimerHandle WaitForStream;
};
