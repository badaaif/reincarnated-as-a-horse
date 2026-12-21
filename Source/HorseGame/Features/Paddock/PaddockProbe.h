#pragma once

#include "CoreMinimal.h"
#include "Foundation/PastureProbe.h"
#include "PaddockProbe.generated.h"

class AHorseRunner;

enum class EPaddockProbePhase : uint8
{
    Walk,
    Ride,
    Wall,
    BreachOutside,
    Wander,
    BreachBelow,
    Done
};

// The Paddock ride for two or four riders (-PaddockRiders=N, default 2). Every client first traces
// the layout: each start, lane and room must hit only the ground, at the drawn height, and each wall
// ray must end on the arena wall; it logs a digest of what it hit, so a bare and a dressed session
// can be compared. Then each rider, staggered by join order:
//   walks toward the cart's room, trots to the foot of the hill and canters up the climb;
//   gallops the direct descent and the runout to the west wall, jumping on the way and at the wall,
//   failing if speed collapses on open ground (a caught hoof), the horse sinks below or floats
//   above the drawn ground, or it ever gets past a wall;
//   asks the server to move it past the east wall, walks a few metres off its start, then asks to be
//   moved under the ground; each time the Paddock must return it to a safe spot clear of every
//   other horse, facing the way the spot faces on its own screen.
// The driving copy passes once that is done and the watching copies on this client have seen
// every peer walk, gallop, turn and jump. After passing, the first rider waits: if a rider leaves,
// it stands on the start that rider freed, so a rejoin must avoid it.
// With -PaddockLate the probe only checks a rejoin: N horses, one per player, the same layout, and
// a spot of its own at least 3 m from every other horse.
//
//   ./Tools/test-server.sh Paddock PaddockProbe
//   ./Tools/Paddock/test-session.sh
UCLASS()
class UPaddockProbe : public UPastureProbe
{
    GENERATED_BODY()
public:
    UPaddockProbe();
    virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;
    virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

    // Read by the driving copy on this client from the copies watching each peer.
    bool SawAll() const { return bSawWalk && bSawGallop && bSawJump && Turned >= 120; }
    FString Seen() const;

    // Test only: the server moves this horse past the east wall (1) or under the ground (2), then
    // records in Returned whether the Paddock brought it back.
    UFUNCTION(Server, Reliable)
    void ServerBreach(uint8 Kind);

protected:
    virtual void Drive(AHorseRunner& Self, float DeltaTime) override;
    virtual void Watch(AHorseRunner& Peer, float DeltaTime) override;

private:
    bool SceneReady(FString& Why) const;
    bool TraceLayout(FString& Why);
    void CheckRejoin(AHorseRunner& Self);
    void Ride(AHorseRunner& Self, float DeltaTime);
    void Park(AHorseRunner& Self);
    bool CheckGround(AHorseRunner& Self, const TCHAR* Where);
    bool CheckReturned(AHorseRunner& Self, uint8 Bit, const TCHAR* What, FString& Note);
    FVector BreachedFrom = FVector::ZeroVector;

    // Server: bit 0 set when the horse was returned from past the wall, bit 1 from under the ground.
    UPROPERTY(Replicated)
    uint8 Returned = 0;
    uint8 PendingBreach = 0;
    int32 ReturnsBefore = 0;
    float PendingFor = 0;

    // Driving copy.
    EPaddockProbePhase Phase = EPaddockProbePhase::Walk;
    int32 Role = -1;
    int32 Riders = 2;
    int32 Next = 0;
    uint8 Gait = 255;
    float Wait = 0;
    float PhaseTime = 0;
    float SinceWaypoint = 0;
    float SinceProgress = 0;
    float Slow = 0;
    float JumpHeld = 0;
    double BestRemaining = TNumericLimits<double>::Max();
    double SlowestDescent = TNumericLimits<double>::Max();
    double WestMost = 0;
    FVector StartedAt = FVector::ZeroVector;
    FVector WallAt = FVector::ZeroVector;
    bool bLayoutDone = false;
    bool bRunoutJump = false;
    bool bWallJump = false;
    bool bAsked = false;
    bool bJumped = false;
    bool bFinished = false;
    bool bParked = false;
    bool bVia = false;
    int32 ParkTarget = -1;
    FString Layout;
    FString Notes;

    // Watching copies.
    bool bSawWalk = false;
    bool bSawGallop = false;
    bool bSawJump = false;
    double Turned = 0;
    double LastYaw = 0;
    bool bHaveYaw = false;
};

UCLASS()
class UPaddockProbeFeature : public UPastureProbeFeature
{
    GENERATED_BODY()
public:
    UPaddockProbeFeature() { ProbeClass = UPaddockProbe::StaticClass(); }
};
