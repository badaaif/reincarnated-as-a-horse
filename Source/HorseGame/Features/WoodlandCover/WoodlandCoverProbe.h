#pragma once

#include "CoreMinimal.h"
#include "Foundation/PastureProbe.h"
#include "WoodlandCoverProbe.generated.h"

class AWoodlandCover;

// Two riders gallop along the path, through the gap between the landmark old firs and on toward
// the hill. Each records the firs it passes by id and must keep its speed through the gap. Then
// each trots back into the old fir on its own side and must stop against the trunk without ever
// entering it: a client missing that collision fails. The watching copy records the peer's ride
// and only ever fails. The driving copy passes once both rides went through the gap and stopped at a
// fir as this client saw them, so one PASS line per client covers both horses. A stop counts while
// the horse is in contact and not moving into the trunk, so sliding along the bark is fine, but a
// horse that slides past the fir fails. It works on the 2 x 1 and 2 x 2 fields: the firs, the
// path and the turn at U 1650 all lie in the first row of patches.
//
//   ./Tools/test-server.sh GenerationField WoodlandCover WoodlandCoverProbe   (default 2 x 1 field)
//   EXTRA_ARGS="-FieldPatches=2x2" ./Tools/test-server.sh GenerationField WoodlandCover WoodlandCoverProbe
//                                                                             (2 x 2 showcase, once #86 lands)
//   ./Tools/WoodlandCover/test-session.sh                                     (2 x 2 field and a late joiner)
UCLASS()
class UWoodlandCoverProbe : public UPastureProbe
{
    GENERATED_BODY()
protected:
    virtual void Drive(AHorseRunner& Self, float DeltaTime) override;
    virtual void Watch(AHorseRunner& Peer, float DeltaTime) override;

private:
    // Returns false once it has failed the probe.
    bool Track(const AWoodlandCover& Woods, const AHorseRunner& Horse, float DeltaTime);
    bool ThroughTheGap() const { return Passed.Num() == 2; }
    bool StoppedAtFir() const { return bStoppedAtFir; }

    float Lane = 0;
    bool bDone = false;
    double PreviousX = TNumericLimits<double>::Lowest();
    double SlowestInGap = TNumericLimits<double>::Max();
    TArray<uint64> Passed;
    int32 TargetFir = INDEX_NONE;
    FVector PushFrom = FVector::ZeroVector;
    double StillSeconds = 0;
    double ClosestToFir = TNumericLimits<double>::Max();
    bool bStoppedAtFir = false;
};

UCLASS()
class UWoodlandCoverProbeFeature : public UPastureProbeFeature
{
    GENERATED_BODY()
public:
    UWoodlandCoverProbeFeature() { ProbeClass = UWoodlandCoverProbe::StaticClass(); }
};
