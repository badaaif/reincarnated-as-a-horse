#pragma once

#include "Features/HorseStyles/HorseLook.h"
#include "Foundation/PastureProbe.h"
#include "HorseStylesProbe.generated.h"

// Each rider asks for a crowned palomino accountant named PROBE. The other rider must see the coat,
// the crown and bell collar on the wardrobe and the name tag. Needs the imported Coat material.
UCLASS()
class UHorseLookProbe : public UPastureProbe
{
    GENERATED_BODY()
public:
    static FHorseLook Wanted();

protected:
    virtual void Drive(AHorseRunner& Self, float DeltaTime) override;
    virtual void Watch(AHorseRunner& Peer, float DeltaTime) override;

private:
    bool bAsked = false;
};

UCLASS()
class UHorseLookProbeFeature : public UPastureProbeFeature
{
    GENERATED_BODY()
public:
    UHorseLookProbeFeature() { ProbeClass = UHorseLookProbe::StaticClass(); }
};

// Each rider asks for coat number 200. The server must refuse with a reason, the rider must return
// to Naqeeb's look and the other rider must never see anything else.
UCLASS()
class UHorseLookRefusalProbe : public UPastureProbe
{
    GENERATED_BODY()
protected:
    virtual void Drive(AHorseRunner& Self, float DeltaTime) override;
    virtual void Watch(AHorseRunner& Peer, float DeltaTime) override;

private:
    bool bAsked = false;
};

UCLASS()
class UHorseLookRefusalProbeFeature : public UPastureProbeFeature
{
    GENERATED_BODY()
public:
    UHorseLookRefusalProbeFeature() { ProbeClass = UHorseLookRefusalProbe::StaticClass(); }
};
