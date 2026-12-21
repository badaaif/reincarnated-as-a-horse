#pragma once

#include "CoreMinimal.h"
#include "Foundation/PastureProbe.h"
#include "PineCorridorProbe.generated.h"

// Both riders gallop the corridor from the start: between the old firs at the gate, through the
// first stand and across the forest gap. Each client checks that its trunks match the server's
// (the biome's solid digest), that the gate's two old firs stand on this peer, and that nothing
// slows it on the ride. The driving copy passes once it is through the gap.
//
//   ./Tools/test-server.sh is not enough: the corridor needs -FieldPatches=3x2 on every process.
//   EXTRA_ARGS="-FieldPatches=3x2" ./Tools/test-server.sh GenerationField StreamFord PineCorridor PineCorridorProbe
//   (EXTRA_ARGS needs #86.)
UCLASS()
class UPineCorridorProbe : public UPastureProbe
{
    GENERATED_BODY()
protected:
    virtual void Drive(AHorseRunner& Self, float DeltaTime) override;

private:
    double Lane = 0;
    bool bStarted = false;
    double Slowest = TNumericLimits<double>::Max();
    int32 Samples = 0;
};

UCLASS()
class UPineCorridorProbeFeature : public UPastureProbeFeature
{
    GENERATED_BODY()
public:
    UPineCorridorProbeFeature() { ProbeClass = UPineCorridorProbe::StaticClass(); }
};
