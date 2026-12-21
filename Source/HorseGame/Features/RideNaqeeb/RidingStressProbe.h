#pragma once

#include "Foundation/PastureProbe.h"
#include "RidingStressProbe.generated.h"

// Loopback arena regression. Inject real key events and sample the final camera
// and pose together after the world tick. Only enabled by explicit probe flag.
UCLASS()
class URidingStressProbe : public UPastureProbe
{
    GENERATED_BODY()
protected:
    virtual void Drive(AHorseRunner& Self, float DeltaTime) override;

private:
    void Sample(UWorld* World, ELevelTick TickType, float Dt);
    double Time = 0;
    double ArmError = 0;
    double BufferedRise = 0;
    int32 Cues = 0;
    bool Started = false, Stalled = false, Spun = false, Landed = false;
};

UCLASS()
class URidingStressProbeFeature : public UPastureProbeFeature
{
    GENERATED_BODY()
public:
    URidingStressProbeFeature() { ProbeClass = URidingStressProbe::StaticClass(); }
};
