#pragma once

#include "CoreMinimal.h"
#include "Components/SkeletalMeshComponent.h"
#include "Foundation/PastureFeature.h"
#include "RideAster.generated.h"

UCLASS()
class URideAsterFeature : public UPastureFeature
{
    GENERATED_BODY()
public:
    URideAsterFeature();
    virtual void HorseReady(AHorseRunner& Horse) override;

    UPROPERTY()
    TObjectPtr<USkeletalMesh> Model;

    UPROPERTY()
    TArray<TObjectPtr<UAnimSequence>> Clips;
};

UCLASS()
class UAsterMesh : public USkeletalMeshComponent
{
    GENERATED_BODY()
public:
    virtual void TickComponent(float Delta, ELevelTick TickType, FActorComponentTickFunction* Tick) override;

    UPROPERTY()
    TObjectPtr<URideAsterFeature> Feature;

private:
    float Phase = 0;
};
