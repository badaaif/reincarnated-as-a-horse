#pragma once

#include "Components/ActorComponent.h"
#include "Foundation/PastureFeature.h"
#include "ValleyMotion.generated.h"

UCLASS()
class UValleyMotionFeature : public UPastureFeature
{
    GENERATED_BODY()
public:
    UValleyMotionFeature();
    virtual void OnWorldBeginPlay(UWorld& World) override;
};

UCLASS()
class UValleyMotion : public UActorComponent
{
    GENERATED_BODY()
public:
    UValleyMotion();
    virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* Tick) override;

    TWeakObjectPtr<AActor> Sails, Clouds, Current;
    FVector Hub = FVector::ZeroVector;
};
