#pragma once

#include "Foundation/PastureProbe.h"
#include "ListenHostProbe.generated.h"

// Online rides run on the host's machine as a listen server, so the host rides too. Run over IP:
//   ./Tools/test-server.sh --listen OnlinePlay ListenHostProbe
// The host gallops and jumps and must see the client do the same, and the client must see the host.
UCLASS()
class UListenHostProbe : public UPastureProbe
{
    GENERATED_BODY()
  public:
    void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction *ThisTickFunction) override;

  protected:
    void Drive(AHorseRunner &Self, float DeltaTime) override;
    void Watch(AHorseRunner &Peer, float DeltaTime) override;
};

UCLASS()
class UListenHostProbeFeature : public UPastureProbeFeature
{
    GENERATED_BODY()
  public:
    UListenHostProbeFeature()
    {
        ProbeClass = UListenHostProbe::StaticClass();
    }
};
