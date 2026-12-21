#pragma once

#include "Foundation/PastureProbe.h"
#include "RideNaqeebProbe.generated.h"

UCLASS()
class URideNaqeebProbe : public UPastureProbe
{
    GENERATED_BODY()
protected:
    virtual void Drive(AHorseRunner& Self, float DeltaTime) override;
    virtual void Watch(AHorseRunner& Peer, float DeltaTime) override;

private:
    int32 Requested = -1;
    float FirstPosition[5] = {-1, -1, -1, -1, -1};
    FVector FirstHoof[5] = {};
    uint8 Observed = 0;
};

UCLASS()
class URideNaqeebProbeFeature : public UPastureProbeFeature
{
    GENERATED_BODY()
public:
    URideNaqeebProbeFeature() { ProbeClass = URideNaqeebProbe::StaticClass(); }
};
