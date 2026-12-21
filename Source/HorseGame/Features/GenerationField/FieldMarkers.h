#pragma once

#include "CoreMinimal.h"
#include "Foundation/PastureFeature.h"
#include "GameFramework/Actor.h"
#include "FieldMarkers.generated.h"

class AGenerationField;
class UInstancedStaticMeshComponent;

// The example for the next caller: a separate opt-in layer that reads the field without editing
// its map. Each peer finds the field, asks for one patch's placement candidates and stands a small
// disposable cube on each, red in the first patch and blue in the second. Nothing replicates:
// every peer derives the same cubes from the same seed. Grass, rocks and trees follow this shape.
UCLASS(NotPlaceable)
class AFieldMarkers : public AActor
{
    GENERATED_BODY()
public:
    AFieldMarkers();
    virtual void Tick(float DeltaSeconds) override;

    static constexpr double Spacing = 70;

private:
    void Populate(AGenerationField& Field);
    bool bWaiting = false;
};

// Opt-in: -PastureFeatures=GenerationField,FieldMarkers on the server and every client.
UCLASS()
class UFieldMarkersFeature : public UPastureFeature
{
    GENERATED_BODY()
public:
    virtual void OnWorldBeginPlay(UWorld& World) override;
};
