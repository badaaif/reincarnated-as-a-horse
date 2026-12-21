#pragma once

#include "CoreMinimal.h"
#include "Foundation/PastureProbe.h"
#include "GenerationFieldProbe.generated.h"

class AGenerationField;

// Two riders gallop along the path into the field, across the join between the patches, over the
// hill, turn and ride back across the join. Each checks its own horse for snagging and for hooves
// floating above or sinking into the built surface, and watches the other horse do the same. The
// watching copy only ever fails; the driving copy passes once both rides are complete, so one PASS
// line per client covers both horses.
//
//   ./Tools/test-server.sh GenerationField GenerationFieldProbe
UCLASS()
class UGenerationFieldProbe : public UPastureProbe
{
    GENERATED_BODY()
protected:
    virtual void Drive(AHorseRunner& Self, float DeltaTime) override;
    virtual void Watch(AHorseRunner& Peer, float DeltaTime) override;

private:
    // Shared bookkeeping for the driven or watched horse. Returns false once it has failed.
    bool Track(const AGenerationField& Field, AHorseRunner& Horse, double SinkLimit, double FloatLimit);
    bool CrossedBothWays() const { return bCrossedOut && bCrossedBack; }

    float Lane = 0;
    int32 Leg = 0;
    double PreviousU = TNumericLimits<double>::Lowest();
    bool bCrossedOut = false;
    bool bCrossedBack = false;
    double SlowestAtJoin = TNumericLimits<double>::Max();
    double LowestGap = TNumericLimits<double>::Max();
    double HighestGap = TNumericLimits<double>::Lowest();
    double HighestHoof = TNumericLimits<double>::Lowest();
    int32 GroundedSamples = 0;
};

UCLASS()
class UGenerationFieldProbeFeature : public UPastureProbeFeature
{
    GENERATED_BODY()
public:
    UGenerationFieldProbeFeature() { ProbeClass = UGenerationFieldProbe::StaticClass(); }
};
