#pragma once

#include "Animation/AnimInstance.h"
#include "Animation/AnimInstanceProxy.h"
#include "NaqeebAnim.generated.h"

class UAnimSequence;

// What the game thread asks for each frame: up to two clips crossfaded, plus tail and head offsets.
struct FNaqeebPose
{
    UAnimSequence* From = nullptr; // null is the standing rest pose
    float FromTime = 0;
    UAnimSequence* To = nullptr;
    float ToTime = 0;
    float Alpha = 1; // weight of To
    float TailSwing = 0; // degrees about the up axis, spread along the tail
    float TailLift = 0; // degrees, positive raises the tail
    float HeadSpin = 0; // degrees about the up axis, turning the head at the poll
};

struct FNaqeebAnimProxy : public FAnimInstanceProxy
{
    using FAnimInstanceProxy::FAnimInstanceProxy;
    virtual void PreUpdate(UAnimInstance* Instance, float DeltaSeconds) override;
    virtual bool Evaluate(FPoseContext& Output) override;

    FNaqeebPose Pose;
};

// Samples Naqeeb's clips directly, without an Animation Blueprint.
UCLASS(Transient, NotBlueprintable)
class UNaqeebAnim : public UAnimInstance
{
    GENERATED_BODY()
public:
    FNaqeebPose Pose;

protected:
    virtual FAnimInstanceProxy* CreateAnimInstanceProxy() override { return new FNaqeebAnimProxy(this); }
};
