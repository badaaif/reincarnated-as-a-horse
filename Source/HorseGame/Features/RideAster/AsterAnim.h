#pragma once

#include "Animation/AnimInstance.h"
#include "Animation/AnimInstanceProxy.h"
#include "AsterAnim.generated.h"

class UAnimSequence;

// What the game thread asks for each frame: up to two clips crossfaded, plus a tail offset.
struct FAsterPose
{
    UAnimSequence* From = nullptr; // null is the standing rest pose
    float FromTime = 0;
    UAnimSequence* To = nullptr;
    float ToTime = 0;
    float Alpha = 1; // weight of To
    float TailSwing = 0; // degrees about the up axis, spread along the tail
    float TailLift = 0; // degrees, positive raises the tail
};

struct FAsterAnimProxy : public FAnimInstanceProxy
{
    using FAnimInstanceProxy::FAnimInstanceProxy;
    virtual void PreUpdate(UAnimInstance* Instance, float DeltaSeconds) override;
    virtual bool Evaluate(FPoseContext& Output) override;

    FAsterPose Pose;
};

// Samples Aster's clips directly, without an Animation Blueprint.
UCLASS(Transient, NotBlueprintable)
class UAsterAnim : public UAnimInstance
{
    GENERATED_BODY()
public:
    FAsterPose Pose;

protected:
    virtual FAnimInstanceProxy* CreateAnimInstanceProxy() override { return new FAsterAnimProxy(this); }
};
