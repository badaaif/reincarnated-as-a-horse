#pragma once

#include "CoreMinimal.h"
#include "Features/GroundStreaming/Course.h"
#include "Foundation/PastureFeature.h"
#include "GameFramework/Actor.h"
#include "GroundStreamingActor.generated.h"

class UBoxComponent;
class UInstancedStaticMeshComponent;
class UMaterialInterface;
class UProceduralMeshComponent;

// Settings read from the command line. See Tools/GroundStreaming/README.md.
struct FGroundStreamingOptions
{
    uint32 Seed = 73;             // -GroundSeed=73, server only; replicated.
    int32 DetailBias = 0;         // -GroundDetail=0..2, this client's own choice.
    int32 ApplyPerFrame = 1;      // -GroundApplyPerFrame=1
    float SlowLoad = 0;           // -GroundSlowLoad=0.6: seconds added to every build, to force stalls.
    bool bTestEdit = false;       // -GroundTestEdit: the server removes the course's test boulder.
    float ReseedAfter = 0;        // -GroundReseedAfter=30: the server moves to Seed + 1 once, after this many seconds.

    static FGroundStreamingOptions FromCommandLine(const TCHAR* CommandLine);
};

namespace GroundStreamingMesh
{
// World-space flat-shaded triangles to one mesh section, with Pine Valley Paint colours.
HORSEGAME_API void ToSection(const std::vector<genfield::Vertex>& Source, TArray<FVector>& Vertices, TArray<int32>& Triangles,
                             TArray<FVector>& Normals, TArray<FColor>& Colours);
} // namespace GroundStreamingMesh

USTRUCT()
struct FGroundStreamingEdit
{
    GENERATED_BODY()

    UPROPERTY()
    FIntPoint Tile = FIntPoint::ZeroValue;

    UPROPERTY()
    uint64 Id = 0;
};

// One tile's components. Pooled: a retired tile's components return to the pool, cleared.
USTRUCT()
struct FGroundStreamingTile
{
    GENERATED_BODY()

    UPROPERTY()
    TObjectPtr<UProceduralMeshComponent> Collision = nullptr; // Full lattice, hidden, blocks everything.

    UPROPERTY()
    TObjectPtr<UProceduralMeshComponent> Visual = nullptr;    // This client's level of detail, no collision.

    UPROPERTY()
    TObjectPtr<UInstancedStaticMeshComponent> Boulders = nullptr;
};

// Streams the course's ground around every horse. The server replicates only the seed and the
// removed boulders; each peer runs its own streaming::Streamer, builds tiles on background tasks
// and applies at most ApplyPerFrame of them per frame. A tile's collision is replaced in the same
// frame its new build is applied, and missing tiles next to a horse are filled with invisible
// blockers, so a horse always has ground under it.
UCLASS()
class HORSEGAME_API AGroundStreaming : public AActor
{
    GENERATED_BODY()
public:
    AGroundStreaming();
    virtual void BeginPlay() override;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;
    virtual void Tick(float DeltaSeconds) override;
    virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

    static AGroundStreaming* Find(const UWorld* World);

    // Server only, before BeginPlay.
    void Configure(const FGroundStreamingOptions& Options);

    // Server only: removes a boulder for every peer, including late joiners.
    void RemoveBoulder(streaming::TileKey Tile, uint64 Id);

    // Null until BeginPlay.
    const streaming::Streamer* Streamer() const { return Stream.Get(); }
    // Z of the full-lattice collision under a world position.
    double SurfaceZ(const FVector& World) const;
    // True off the course or on a tile whose collision is applied.
    bool HasGroundAt(const FVector& World) const { return !Stream || Stream->canStand(World.X, World.Y); }

private:
    UPROPERTY(ReplicatedUsing = OnRep_Seed)
    uint32 Seed = 73;

    UPROPERTY(ReplicatedUsing = OnRep_Edits)
    TArray<FGroundStreamingEdit> Edits;

    UPROPERTY()
    TMap<FIntPoint, FGroundStreamingTile> Tiles;

    UPROPERTY()
    TArray<FGroundStreamingTile> Pool;

    UPROPERTY()
    TArray<TObjectPtr<UBoxComponent>> Blockers;

    TArray<FIntPoint> BlockerTiles; // The tile each active blocker covers, in Blockers order.

    UPROPERTY()
    TObjectPtr<UMaterialInterface> Paint = nullptr;

    UPROPERTY()
    TObjectPtr<UMaterialInterface> Stone = nullptr;

    UFUNCTION()
    void OnRep_Seed();

    UFUNCTION()
    void OnRep_Edits();

    void ApplyReplicatedEdits();
    void Launch(streaming::Job Job);
    void Place(const streaming::Apply& Apply);
    void Release(streaming::TileKey Key);
    FGroundStreamingTile& Acquire(streaming::TileKey Key);
    void UpdateBlockers(const std::vector<streaming::Rider>& Riders);
    void Report();

    // Finished builds, filled by background tasks and drained on the game thread.
    struct FMailbox
    {
        FCriticalSection Lock;
        TArray<streaming::TileBuild> Done;
    };
    TSharedPtr<FMailbox, ESPMode::ThreadSafe> Mailbox;
    TUniquePtr<streaming::Streamer> Stream;
    FGroundStreamingOptions Options;
    double NextReport = 0;
    double WorstApplyMs = 0;
    int32 ActiveBlockers = 0;
    bool bReseeded = false;
    bool bEdited = false;
};

// Opt-in: -PastureFeatures=GroundStreaming on the server and every client.
UCLASS()
class UGroundStreamingFeature : public UPastureFeature
{
    GENERATED_BODY()
public:
    virtual void OnWorldBeginPlay(UWorld& World) override;
};
