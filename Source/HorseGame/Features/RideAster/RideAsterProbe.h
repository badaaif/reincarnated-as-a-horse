#pragma once

#include "Foundation/PastureProbe.h"
#include "RideAsterProbe.generated.h"

UCLASS()
class URideAsterProbe : public UPastureProbe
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
class URideAsterProbeFeature : public UPastureProbeFeature
{
    GENERATED_BODY()
public:
    URideAsterProbeFeature() { ProbeClass = URideAsterProbe::StaticClass(); }
};
