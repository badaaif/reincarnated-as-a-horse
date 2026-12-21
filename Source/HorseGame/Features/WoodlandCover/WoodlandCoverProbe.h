#pragma once

#include "CoreMinimal.h"
#include "Foundation/PastureProbe.h"
#include "WoodlandCoverProbe.generated.h"

class AWoodlandCover;

// Two riders gallop along the path, through the gap between the landmark old firs and on toward
// the hill. Each records the firs it passes by id and must keep its speed through the gap; the
// watching copy records the peer's ride and only ever fails. The driving copy passes once both
// rides went through, so one PASS line per client covers both horses.
//
//   ./Tools/test-server.sh GenerationField WoodlandCover WoodlandCoverProbe   (with -FieldPatches=2x2, see the README)
UCLASS()
class UWoodlandCoverProbe : public UPastureProbe
{
    GENERATED_BODY()
protected:
    virtual void Drive(AHorseRunner& Self, float DeltaTime) override;
    virtual void Watch(AHorseRunner& Peer, float DeltaTime) override;

private:
    void Track(const AWoodlandCover& Woods, const AHorseRunner& Horse);
    bool ThroughTheGap() const { return Passed.Num() == 2; }

    float Lane = 0;
    bool bDone = false;
    double PreviousX = TNumericLimits<double>::Lowest();
    double SlowestInGap = TNumericLimits<double>::Max();
    TArray<uint64> Passed;
};

UCLASS()
class UWoodlandCoverProbeFeature : public UPastureProbeFeature
{
    GENERATED_BODY()
public:
    UWoodlandCoverProbeFeature() { ProbeClass = UWoodlandCoverProbe::StaticClass(); }
};
