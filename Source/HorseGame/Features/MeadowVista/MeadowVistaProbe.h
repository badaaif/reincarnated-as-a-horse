#pragma once

#include "CoreMinimal.h"
#include "Foundation/PastureProbe.h"
#include "MeadowVistaProbe.generated.h"

class AMeadowFarm;

// Two riders gallop at the paddock fence, one per segment, and must stop at its visible edge.
// Each client also checks that the fan angle follows server time, that exactly one sun lights the
// world and that the backdrop blocks nothing. The watching copy only fails; the driving copy passes
// once its own ride and the watched peer's are both complete.
//
//   ./Tools/test-server.sh MeadowFarm MeadowLight MeadowBackdrop MeadowVistaProbe
UCLASS()
class UMeadowVistaProbe : public UPastureProbe
{
    GENERATED_BODY()
protected:
    virtual void Drive(AHorseRunner& Self, float DeltaTime) override;
    virtual void Watch(AHorseRunner& Peer, float DeltaTime) override;

private:
    // Tracks a horse against the fence line. Returns false once it has failed.
    bool Track(const AMeadowFarm& Farm, AHorseRunner& Horse, float DeltaTime);
    bool StoppedAtFence() const { return bStopped; }

    double LaneY = 0;
    bool bLaneChosen = false;
    double FarthestX = TNumericLimits<double>::Lowest();
    double StillFor = 0;
    bool bStopped = false;
    double StopX = 0;
};

UCLASS()
class UMeadowVistaProbeFeature : public UPastureProbeFeature
{
    GENERATED_BODY()
public:
    UMeadowVistaProbeFeature() { ProbeClass = UMeadowVistaProbe::StaticClass(); }
};
