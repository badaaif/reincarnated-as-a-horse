#pragma once

#include "Foundation/PastureFeature.h"
#include "PinePostcard.generated.h"

// Opt-in gameplay camera capture for reviewing the approach without the editor.
UCLASS()
class UPinePostcardFeature : public UPastureFeature
{
    GENERATED_BODY()
public:
    virtual void OnWorldBeginPlay(UWorld& World) override;
private:
    FTimerHandle FilmTimer;
};
