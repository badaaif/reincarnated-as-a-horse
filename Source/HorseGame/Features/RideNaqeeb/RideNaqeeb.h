#pragma once

#include "CoreMinimal.h"
#include "Components/SkeletalMeshComponent.h"
#include "Foundation/PastureFeature.h"
#include "RideNaqeeb.generated.h"

class UAnimSequence;
class UMaterialInterface;

UCLASS()
class URideNaqeebFeature : public UPastureFeature
{
    GENERATED_BODY()
public:
    URideNaqeebFeature();
    virtual void HorseReady(AHorseRunner& Horse) override;

    UPROPERTY()
    TObjectPtr<USkeletalMesh> Model;

    UPROPERTY()
    TArray<TObjectPtr<UAnimSequence>> Clips;

    // A warm Fresnel rim drawn over the coat so Naqeeb separates from grass and shade.
    UPROPERTY()
    TObjectPtr<UMaterialInterface> Rim;
};

UCLASS()
class UNaqeebMesh : public USkeletalMeshComponent
{
    GENERATED_BODY()
public:
    virtual void TickComponent(float Delta, ELevelTick TickType, FActorComponentTickFunction* Tick) override;

    // The clip the horse is moving into and its position. Null while standing.
    UAnimSequence* CurrentClip() const { return Clip; }
    float CurrentTime() const { return Time; }

    // Degrees the head turns about the up axis at the poll. Other slices set it each frame
    // (SpinJump); RideNaqeeb never changes it.
    float HeadSpin = 0;

    UPROPERTY()
    TObjectPtr<URideNaqeebFeature> Feature;

private:
    void Feel(class AHorseRunner& Horse, float Delta, bool bFalling, float Speed);

    UPROPERTY()
    TObjectPtr<UAnimSequence> Clip;

    UPROPERTY()
    TObjectPtr<UAnimSequence> Previous;

    float Phase = 0;
    float Time = 0;
    float PreviousTime = 0;
    float Fade = 1;
    float FadeLength = .3f;

    // Airborne frames: where the capsule left the ground and how far through the arc it is.
    float TakeoffZ = 0;
    float AirT = 0;
    bool bKnowTakeoff = false;

    // Secondary motion, all springs: body lean and pitch, squash, tail, camera.
    float LastYaw = 0;
    float Roll = 0;
    float Pitch = 0;
    float Squash = 0, SquashSpeed = 0;
    float Swing = 0, SwingSpeed = 0;
    float Lift = 0;
    float Dip = 0, DipSpeed = 0;
    float Fov = 90;
    bool bWasFalling = false;
    bool bFirstTick = true;
};
