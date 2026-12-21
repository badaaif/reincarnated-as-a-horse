#pragma once

#include "CoreMinimal.h"
#include "Foundation/PastureProbe.h"
#include "StreamBanksProbe.generated.h"

// Each client first checks that its bank solids match the server's digest. The first rider by
// player id then trots to the far-bank landmark and must be stopped by it: still against the
// boulder for a second, and its own chest sweep hits the landmark's collision. The
// watching copy only checks this client's digest and never passes on its own.
//
//   EXTRA_ARGS="-FieldPatches=3x2" ./Tools/test-server.sh GenerationField StreamFord StreamBanks StreamBanksProbe
UCLASS()
class UStreamBanksProbe : public UPastureProbe
{
    GENERATED_BODY()
public:
    bool DigestMatched() const { return bDigestMatched; }

protected:
    virtual void Drive(AHorseRunner& Self, float DeltaTime) override;
    virtual void Watch(AHorseRunner& Peer, float DeltaTime) override;

private:
    bool CheckDigest();

    bool bDigestMatched = false;
    int32 Approach = 0;
    float StillSeconds = 0;
};

UCLASS()
class UStreamBanksProbeFeature : public UPastureProbeFeature
{
    GENERATED_BODY()
public:
    UStreamBanksProbeFeature() { ProbeClass = UStreamBanksProbe::StaticClass(); }
};
