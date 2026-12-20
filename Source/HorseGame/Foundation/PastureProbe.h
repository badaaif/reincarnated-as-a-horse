#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Foundation/PastureFeature.h"
#include "PastureProbe.generated.h"

class AHorseRunner;

// A scripted player for Tools/test-server.sh. The server adds one to every horse. On each client,
// the copy on the local horse drives ordinary inputs and the copies on other horses watch them.
// Each copy logs at most one "PastureProbe PASS" or "PastureProbe FAIL" line.
UCLASS(Abstract)
class HORSEGAME_API UPastureProbe : public UActorComponent
{
    GENERATED_BODY()
public:
    UPastureProbe();
    virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

protected:
    // Runs once both players have joined. Elapsed counts from then.
    virtual void Drive(AHorseRunner& Self, float DeltaTime) {}
    virtual void Watch(AHorseRunner& Peer, float DeltaTime) {}

    void Pass(const FString& What);
    void Fail(const FString& What);

    float Elapsed = 0;

private:
    bool bReported = false;
    void Report(const TCHAR* Result, const FString& What);
};

// Adds a probe component to every horse. Subclass per probe and set ProbeClass.
UCLASS(Abstract)
class HORSEGAME_API UPastureProbeFeature : public UPastureFeature
{
    GENERATED_BODY()
public:
    virtual void HorseReady(AHorseRunner& Horse) override;

protected:
    TSubclassOf<UPastureProbe> ProbeClass;
};

// Core movement check: gallop forward and jump. Peers must see it.
UCLASS()
class HORSEGAME_API UGallopProbe : public UPastureProbe
{
    GENERATED_BODY()
protected:
    virtual void Drive(AHorseRunner& Self, float DeltaTime) override;
    virtual void Watch(AHorseRunner& Peer, float DeltaTime) override;
};

UCLASS()
class HORSEGAME_API UGallopProbeFeature : public UPastureProbeFeature
{
    GENERATED_BODY()
public:
    UGallopProbeFeature() { ProbeClass = UGallopProbe::StaticClass(); }
};
