#pragma once

#include "CoreMinimal.h"
#include "Features/PlanetGround/PlanetGround.h"
#include "Foundation/PastureFeature.h"
#include "GameFramework/Actor.h"
#include "Tasks/Task.h"
#include "PlanetGroundActor.generated.h"

// The Unreal side of planet ground. PlanetGround.h owns the numbers; see Tools/PlanetGround/README.md.
namespace PlanetGroundArt
{
// What the server reads: -PlanetSeed=73 -PlanetDepth=4 -PlanetStep=240 -PlanetAnchor=face,u,v.
// Without -PlanetAnchor the anchor is planetground::temperate().
struct FRequest
{
    uint32 Seed = 73;
    int32 Depth = 4;
    int32 Step = 240;
    bool bHasAnchor = false;
    planetground::Anchor Anchor;
};
HORSEGAME_API FRequest FromCommandLine(const TCHAR* CommandLine);
} // namespace PlanetGroundArt

// The chosen snapshot, replicated once. The server resolves the anchor; every peer simulates the
// same seed, depth and step once, then hands the generation field its ground. Only seven numbers
// cross the network, so a late joiner builds the same ground and collision.
//
// Clients simulate on a background task and install on the game thread when it finishes. The
// server also replicates the digest of the world it simulated; a client whose world differs (a
// different C runtime or FMA rounding grew into different heights) refuses it, so it never builds
// collision the server does not have. That client's field stays unbuilt: its horse stands on the
// arena floor, which planet ground rests on, rather than on test ground that differs everywhere.
UCLASS()
class HORSEGAME_API APlanetGroundSnapshot : public AActor
{
    GENERATED_BODY()
public:
    APlanetGroundSnapshot();
    virtual void BeginPlay() override;
    virtual void Tick(float DeltaSeconds) override;
    virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

    // Server only, before BeginPlay. Simulates the request and resolves its anchor.
    void Configure(const PlanetGroundArt::FRequest& Request);

private:
    UPROPERTY(Replicated)
    uint32 Seed = 73;
    UPROPERTY(Replicated)
    int32 Depth = 4;
    UPROPERTY(Replicated)
    int32 Step = 240;
    UPROPERTY(Replicated)
    uint8 Face = 0;
    UPROPERTY(Replicated)
    double U = 0;
    UPROPERTY(Replicated)
    double V = 0;
    // planetground::digest of the server's world. Zero only before Configure.
    UPROPERTY(Replicated)
    uint64 WorldDigest = 0;

    void Finish(planetground::Snapshot Snap, double Seconds);

    // Set on the server by Configure, so it does not simulate twice.
    planetground::Snapshot Simulated;
    // A client's simulation, polled by Tick until it completes.
    UE::Tasks::TTask<planetground::Snapshot> Simulation;
    double SimulationStart = 0;
};

// Opt-in: -PastureFeatures=GenerationField,PlanetGround on the server and every client. Replaces
// the generation field's ground with planet ground framed onto the arena. Every layer that reads
// the field (markers, cover, biome recipes) follows without changes.
UCLASS()
class HORSEGAME_API UPlanetGroundFeature : public UPastureFeature
{
    GENERATED_BODY()
public:
    virtual void Initialize(FSubsystemCollectionBase& Collection) override;
    virtual void Deinitialize() override;
    virtual void OnWorldBeginPlay(UWorld& World) override;

    // Called by the snapshot actor on each peer once it holds the world.
    void Install(planetground::Snapshot InSnapshot, const planetground::Anchor& InAnchor);
    // Called instead of Install when this peer's world differs from the server's. The field then
    // stays unbuilt on this peer.
    void Refuse();
    bool IsDesynced() const { return bDesynced; }

    bool IsReady() const { return Snap.world != nullptr; }
    const planetground::Snapshot& GetSnapshot() const { return Snap; }
    const planetground::Anchor& GetAnchor() const { return Where; }

    // What the simulation says under a world position on the built field. False before the field
    // has planet ground.
    bool ReadoutAt(const FVector& World, planetground::Readout& Out, genfield::Sample& Sample) const;
    void LogReadout(const FVector& World) const;

private:
    bool Fill(genfield::Field& Next);

    planetground::Snapshot Snap;
    planetground::Anchor Where;
    // The planet field and its arena framing for the last patch count asked for.
    genfield::Field Arena;
    FIntPoint ArenaPatches = FIntPoint::ZeroValue;
    bool bRefused = false;
    bool bDesynced = false;
    bool bReadoutQueued = false;
};
