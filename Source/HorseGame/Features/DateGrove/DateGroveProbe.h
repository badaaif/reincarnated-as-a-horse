#pragma once

#include "Foundation/PastureProbe.h"
#include "DateGroveProbe.generated.h"

// Each rider asks for a date from the start and is refused by its own client and by the server.
// It then rides to the tray, eats, is refused a second date while busy, dances and rides off.
// Each client also checks that the other horse's hips sway over planted hooves and then rest.
// Run with: Tools/test-server.sh DateGrove DateGroveProbe
UCLASS()
class UDateGroveProbe : public UPastureProbe
{
    GENERATED_BODY()
protected:
    virtual void Drive(AHorseRunner& Self, float DeltaTime) override;
    virtual void Watch(AHorseRunner& Peer, float DeltaTime) override;

private:
    int32 Step = 0;
    double StepAt = 0; // Elapsed when this step began
    FVector Side = FVector::ZeroVector; // where this rider stands, from the tray
    float Danced = 0; // seconds this client has watched the peer eat and dance
    FBox Hips = FBox(ForceInit), Hoof = FBox(ForceInit);

    void Next();
};

UCLASS()
class UDateGroveProbeFeature : public UPastureProbeFeature
{
    GENERATED_BODY()
public:
    UDateGroveProbeFeature() { ProbeClass = UDateGroveProbe::StaticClass(); }
};
