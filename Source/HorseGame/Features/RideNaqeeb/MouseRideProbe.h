#pragma once

#include "Foundation/PastureProbe.h"
#include "MouseRideProbe.generated.h"

UCLASS()
class UMouseRideProbe : public UPastureProbe
{
    GENERATED_BODY()
protected:
    virtual void Drive(AHorseRunner& Self, float Dt) override;

private:
    bool Side = false, Back = false, Sprint = false, Walk = false, Eyes = false, Front = false;
};

UCLASS()
class UMouseRideProbeFeature : public UPastureProbeFeature
{
    GENERATED_BODY()
public:
    UMouseRideProbeFeature() { ProbeClass = UMouseRideProbe::StaticClass(); }
};
