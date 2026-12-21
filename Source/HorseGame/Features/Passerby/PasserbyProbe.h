#pragma once

#include "Foundation/PastureProbe.h"
#include "PasserbyProbe.generated.h"

class APasserby;

// One rider trots past the tourist with the phone, kicks without losing speed, waits by the landing
// and gets a pat. Then the other rides past the polite tourist, who bows, and must not kick. Each
// client also checks what it saw the other horse do.
// Run with: Tools/test-server.sh Passerby PasserbyProbe
UCLASS()
class UPasserbyProbe : public UPastureProbe
{
    GENERATED_BODY()
protected:
    virtual void Drive(AHorseRunner& Self, float DeltaTime) override;
    virtual void Watch(AHorseRunner& Peer, float DeltaTime) override;

private:
    void Next();
    // Rides through the spot at this distance beyond the tourist, along the trail's middle.
    void RidePast(AHorseRunner& Self, const APasserby& Tourist, double Beyond);
    static bool GoesFirst(const AHorseRunner& Horse, const AHorseRunner& Other);

    int32 Step = 0;
    double StepAt = 0; // Elapsed when this step began
    double Way = 0; // of the ride past, along X
    int32 Role = 0; // 1 kicks, 2 is greeted
    double Slowest = 0; // while kicking
    double HoofHigh = 0, HipsHigh = 0; // seen on this client
    bool bGreeted = false;
};

UCLASS()
class UPasserbyProbeFeature : public UPastureProbeFeature
{
    GENERATED_BODY()
public:
    UPasserbyProbeFeature() { ProbeClass = UPasserbyProbe::StaticClass(); }
};
