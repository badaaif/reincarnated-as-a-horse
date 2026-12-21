#pragma once

#include "CoreMinimal.h"
#include "Features/RockCover/RockCover.h"
#include "Foundation/PastureFeature.h"
#include "Foundation/PastureProbe.h"
#include "GameFramework/Actor.h"
#include "RockCoverActor.generated.h"

class AGenerationField;
class UInstancedStaticMeshComponent;
class UShapeComponent;

namespace RockCoverArt
{
// The imported mesh for a stone's shape, silhouette, mineral and moss. Private to this slice.
HORSEGAME_API FString MeshPath(const rocks::Stone& Stone);
// Solid collision for a stone: a box for a ledge, a sphere for a boulder, from the footprint alone.
// Returns the shape's centre and, for a box, its half extents (X along the stone's yaw).
HORSEGAME_API FTransform CollisionTransform(const rocks::Stone& Stone, FVector& OutBoxExtent, float& OutSphereRadius);
// A solid stone's shape: static, blocking, never stepped onto, never generating overlaps.
HORSEGAME_API void ConfigureSolid(UShapeComponent& Shape);
// A drawn batch: no collision at all, so gravel and slabs never slow or lift a horse.
HORSEGAME_API void ConfigureBatch(UInstancedStaticMeshComponent& Batch);
// 0 Bank, 1 Meadow. Unknown values give Bank.
HORSEGAME_API rocks::Preset PresetOf(uint8 Id);
// -RockPreset=Bank|Meadow, read by the server.
HORSEGAME_API uint8 PresetFromCommandLine(const TCHAR* CommandLine);
} // namespace RockCoverArt

// Stones on every patch of the generation field. The server spawns it and replicates only the
// preset, once. Every peer plans the same stones from that preset and the field's seed, so a client
// that lacks the feature flag still gets the server's stones. Solid stones get simple collision
// from their footprints on the server and on every client, named from their stable ids so a horse
// standing on one resolves the same base everywhere. Rendering peers also draw every stone.
UCLASS(NotPlaceable)
class HORSEGAME_API ARockCover : public AActor
{
    GENERATED_BODY()
public:
    ARockCover();
    virtual void BeginPlay() override;
    virtual void Tick(float DeltaSeconds) override;
    virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

    static ARockCover* Find(const UWorld* World);
    // Server only, before BeginPlay.
    void Configure(uint8 InPresetId) { PresetId = InPresetId; }
    bool IsBuilt() const { return bBuilt; }
    const rocks::Preset& Preset() const { return Settings; }

private:
    void Build(AGenerationField& Field);

    UPROPERTY(ReplicatedUsing = OnRep_PresetId)
    uint8 PresetId = 0;

    UFUNCTION()
    void OnRep_PresetId();

    bool bWaiting = false;
    bool bBuilt = false;
    rocks::Preset Settings = rocks::bank();

    UPROPERTY()
    TArray<TObjectPtr<UShapeComponent>> Solids;

    UPROPERTY()
    TArray<TObjectPtr<UInstancedStaticMeshComponent>> Batches;
};

// Opt-in: -PastureFeatures=GenerationField,RockCover on the server. Clients receive the replicated
// cover whether or not they list it.
UCLASS()
class URockCoverFeature : public UPastureFeature
{
    GENERATED_BODY()
public:
    virtual void OnWorldBeginPlay(UWorld& World) override;
};

// Both riders gallop along the track, then each rides straight at the same named boulder from its
// own side and is stopped by it. The driving copy passes once it has also watched the other horse
// stop at that boulder. That gravel never collides is checked by HorseGame.RockCover.BatchesNeverCollide,
// because test clients run with -nullrhi and draw no gravel.
//
//   ./Tools/test-server.sh GenerationField RockCover RockCoverProbe
UCLASS()
class URockCoverProbe : public UPastureProbe
{
    GENERATED_BODY()
protected:
    virtual void Drive(AHorseRunner& Self, float DeltaTime) override;
    virtual void Watch(AHorseRunner& Peer, float DeltaTime) override;

private:
    bool Stopped(const AHorseRunner& Horse, const rocks::Stone& Boulder, float DeltaTime);
    // The shared target, planned once when the field and cover exist.
    const rocks::Stone* Target(const genfield::Field& Field, const rocks::Preset& Preset);
    std::optional<rocks::Stone> TargetStone;
    bool bLookedUp = false;
    float Side = 0;
    int32 Leg = 0;
    double Closest = TNumericLimits<double>::Max();
    float StillFor = 0;
    bool bStopped = false;
};

UCLASS()
class URockCoverProbeFeature : public UPastureProbeFeature
{
    GENERATED_BODY()
public:
    URockCoverProbeFeature() { ProbeClass = URockCoverProbe::StaticClass(); }
};
