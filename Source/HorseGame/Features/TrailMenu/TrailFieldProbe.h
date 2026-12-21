#pragma once

#include "CoreMinimal.h"
#include "Features/TrailMenu/TrailField.h"
#include "Foundation/PastureProbe.h"
#include "TrailFieldProbe.generated.h"

// Two riders on a dedicated server. Both see the field's name and each other in the herd. The rider
// who joined first asks the server to send the other home: the first sees the notice, the second
// lands on the title with "THE HOST SENT YOU HOME." The component only carries the request.
UCLASS()
class UTrailFieldProbe : public UPastureProbe
{
    GENERATED_BODY()
public:
    UFUNCTION(Server, Reliable)
    void ServerSendHome(int32 PlayerId);
};

UCLASS()
class UTrailFieldProbeFeature : public UPastureProbeFeature
{
    GENERATED_BODY()
public:
    UTrailFieldProbeFeature() { ProbeClass = UTrailFieldProbe::StaticClass(); }
    virtual void OnWorldBeginPlay(UWorld& World) override;

private:
    void Check();
    TrailMenu::FHerdWatch Herd;
    FTimerHandle Timer;
    float Elapsed = 0;
    bool bAsked = false;
};
