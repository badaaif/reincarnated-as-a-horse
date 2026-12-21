#pragma once

#include "CoreMinimal.h"
#include "Foundation/PastureProbe.h"
#include "GroundStreamingProbe.generated.h"

class AGroundStreaming;

// The streaming course's out-and-back ride on a real server. Both riders leave the starts and ride
// onto the course. The lower player id gallops east and the other west, so they split up; they
// meet in the middle, each rides to the end the other visited (evicted by then) and both ride
// home. Each copy checks its horse never falls through missing ground and stands on the streamed
// surface whenever it is grounded on the course. Its own horse must also never be grounded on a
// tile this client has no collision for, nor stand on anything but the streamed ground (the arena
// floor lies a few centimetres under the course, so sinking alone would miss missing ground). The
// driving copy passes once its own ride is complete, it has watched the peer finish too, and no
// frame's tile applies exceeded the apply budget (-GroundApplyBudgetMs, default 8 ms).
//
//   ./Tools/test-server.sh GroundStreaming GroundStreamingProbe
//   Tools/GroundStreaming/test-session.sh     (adds a forced slow load, the test edit and a late joiner)
UCLASS()
class UGroundStreamingProbe : public UPastureProbe
{
    GENERATED_BODY()
protected:
    virtual void Drive(AHorseRunner& Self, float DeltaTime) override;
    virtual void Watch(AHorseRunner& Peer, float DeltaTime) override;

private:
    // bLocal: Horse is this process's own, so its floor and this client's collision are authoritative.
    bool Track(const AGroundStreaming& Ground, AHorseRunner& Horse, double SinkLimit, double FloatLimit, float DeltaTime, bool bLocal);

    int32 Leg = 0;     // 0 onto the path, 1 first end, 2 middle, 3 other end, 4 back to the start line, 5 home, 6 done.
    float Side = 0;    // +1 rides east first, -1 west.
    float Falling = 0; // Seconds falling while over the course.
    float Held = 0;    // Seconds stopped short of a waypoint, such as at a blocker.
    float Waited = 0;  // Seconds waiting for the peer in the middle.
    double LowestGap = TNumericLimits<double>::Max();
    double HighestGap = TNumericLimits<double>::Lowest();
    int32 GroundedSamples = 0;
};

UCLASS()
class UGroundStreamingProbeFeature : public UPastureProbeFeature
{
    GENERATED_BODY()
public:
    UGroundStreamingProbeFeature() { ProbeClass = UGroundStreamingProbe::StaticClass(); }
};
