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
} // namespace RockCoverArt

// Stones on every patch of the generation field. Each peer plans the same stones from the field's
// seed, so nothing replicates. Solid stones get simple collision from their footprints on the
// server and on every client. Rendering peers also draw every stone, instanced per mesh.
UCLASS(NotPlaceable)
class ARockCover : public AActor
{
    GENERATED_BODY()
public:
    ARockCover();
    virtual void Tick(float DeltaSeconds) override;

    static ARockCover* Find(const UWorld* World);
    bool IsBuilt() const { return bBuilt; }
    const rocks::Preset& Preset() const { return Settings; }

private:
    void Build(AGenerationField& Field);
    bool bWaiting = false;
    bool bBuilt = false;
    rocks::Preset Settings = rocks::bank();

    UPROPERTY()
    TArray<TObjectPtr<UShapeComponent>> Solids;

    UPROPERTY()
    TArray<TObjectPtr<UInstancedStaticMeshComponent>> Batches;
};

// Opt-in: -PastureFeatures=GenerationField,RockCover on the server and every client.
UCLASS()
class URockCoverFeature : public UPastureFeature
{
    GENERATED_BODY()
public:
    virtual void OnWorldBeginPlay(UWorld& World) override;
};

// Both riders gallop along the track over scattered gravel without slowing, then each rides
// straight at the same named boulder from its own side and is stopped by it. The driving copy
// passes once it has also watched the other horse stop at that boulder.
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
    double SlowestOnGravel = TNumericLimits<double>::Max();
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
