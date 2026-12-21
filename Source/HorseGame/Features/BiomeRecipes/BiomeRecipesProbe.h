#pragma once

#include "CoreMinimal.h"
#include "Foundation/PastureProbe.h"
#include "BiomeRecipesProbe.generated.h"

class ABiomeRecipes;

// Two riders cross the biome's transect at a gallop from opposite ends. The first gallops out along
// the path; the second rides round the field's south side, turns past its far end and gallops
// back. Each client checks that it built the same solids as the server, keeps its speed across the
// blend, and watches the other horse cross the other way. The watching copy only ever fails; the
// driving copy passes once both crossings are done.
//
// test-server.sh cannot pass the server's -BiomeBlendTo, so it rides one preset across the same
// stretch. Tools/BiomeRecipes/test-session.sh starts the server with a transect (PineForest by
// default) and is the run that crosses a real blend:
//
//   ./Tools/BiomeRecipes/test-session.sh                     # AlpineMeadow to PineForest
//   ./Tools/test-server.sh GenerationField BiomeRecipes BiomeRecipesProbe   # single preset only
UCLASS()
class UBiomeRecipesProbe : public UPastureProbe
{
    GENERATED_BODY()
protected:
    virtual void Drive(AHorseRunner& Self, float DeltaTime) override;
    virtual void Watch(AHorseRunner& Peer, float DeltaTime) override;

private:
    void Track(const ABiomeRecipes& Biome, const AHorseRunner& Horse, double PathV);
    bool Crossed() const { return bBefore && bAfter; }

    int32 Role = -1; // 0 out along the path, 1 round and back.
    int32 Leg = 0;
    bool bBefore = false, bAfter = false;
    bool bDone = false;
    double SlowestInBlend = TNumericLimits<double>::Max();
    int32 BlendSamples = 0; // Speed samples taken inside the blend; the speed check needs some.
};

UCLASS()
class UBiomeRecipesProbeFeature : public UPastureProbeFeature
{
    GENERATED_BODY()
public:
    UBiomeRecipesProbeFeature() { ProbeClass = UBiomeRecipesProbe::StaticClass(); }
};
