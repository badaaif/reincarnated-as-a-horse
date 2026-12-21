#pragma once

#include "Foundation/PastureProbe.h"
#include "HorseStyles.generated.h"

class USkeletalMesh;
class USkeletalMeshComponent;

UCLASS()
class UHorseStylesFeature : public UPastureFeature
{
    GENERATED_BODY()
public:
    virtual void Initialize(FSubsystemCollectionBase& Collection) override;
    virtual void HorseReady(AHorseRunner& Horse) override;

    UPROPERTY()
    TArray<TObjectPtr<USkeletalMesh>> Models;
};

UCLASS()
class UHorseWardrobe : public UActorComponent
{
    GENERATED_BODY()
public:
    UHorseWardrobe();
    virtual void TickComponent(float Delta, ELevelTick Type, FActorComponentTickFunction* Tick) override;
    UFUNCTION(Server, Reliable)
    void ServerCycle(uint8 Slot);
    UFUNCTION(Client, Reliable)
    void ClientInvalidSlot();

    UPROPERTY(Replicated)
    uint16 Outfit = 0;
    bool bRejected = false;
    bool Wearing(uint16 Expected) const;

private:
    UPROPERTY()
    TArray<TObjectPtr<USkeletalMeshComponent>> Pieces;
    uint16 Displayed = 0;
};

UCLASS()
class UHorseStylesProbe : public UPastureProbe
{
    GENERATED_BODY()
    virtual void Drive(AHorseRunner& Self, float Delta) override;
    virtual void Watch(AHorseRunner& Peer, float Delta) override;
    bool bSent = false;
};

UCLASS()
class UHorseStylesProbeFeature : public UPastureProbeFeature
{
    GENERATED_BODY()
public:
    UHorseStylesProbeFeature() { ProbeClass = UHorseStylesProbe::StaticClass(); }
};
