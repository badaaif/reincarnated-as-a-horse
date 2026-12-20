#pragma once

#include "Components/ActorComponent.h"
#include "Foundation/PastureFeature.h"
#include "PinePostcard.generated.h"

// Opt-in gameplay camera capture for reviewing the approach without the editor.
// -PineTour gallops the trail and back. -PineStream wades into the stream beside the bridge.
// -PineRide drives the same route without capturing, for a second horse or a performance run.
UCLASS()
class UPinePostcardFeature : public UPastureFeature
{
    GENERATED_BODY()
public:
    virtual void OnWorldBeginPlay(UWorld& World) override;
private:
    FTimerHandle FilmTimer;
};

UCLASS()
class UPineGuide : public UActorComponent
{
    GENERATED_BODY()
public:
    UPineGuide();
    virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* Tick) override;

    bool bStream = false;
    bool bCapture = true;
    // Loop the route until the process exits.
    bool bRepeat = false;

private:
    float Elapsed = 0;
    float NextShot = 0;
    int32 Shots = 0;
    int32 Requested = -1;
};
