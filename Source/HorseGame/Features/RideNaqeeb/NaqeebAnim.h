#pragma once

#include "Animation/AnimInstance.h"
#include "Animation/AnimInstanceProxy.h"
#include "NaqeebAnim.generated.h"

class UAnimSequence;

// The feature retains all clips for the lifetime of the mesh.
struct FNaqeebPose
{
    UAnimSequence* Clips[6] = {};
    float Times[6] = {};
    float Weights[6] = {0, 0, 0, 0, 0, 1};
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
