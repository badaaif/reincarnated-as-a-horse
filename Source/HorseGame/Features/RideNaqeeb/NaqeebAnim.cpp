#include "Features/RideNaqeeb/NaqeebAnim.h"
#include "Animation/AnimSequence.h"
#include "AnimationRuntime.h"

void FNaqeebAnimProxy::PreUpdate(UAnimInstance* Instance, float DeltaSeconds)
{
    FAnimInstanceProxy::PreUpdate(Instance, DeltaSeconds);
    Pose = CastChecked<UNaqeebAnim>(Instance)->Pose;
}

bool FNaqeebAnimProxy::Evaluate(FPoseContext& Output)
{
    auto Sample = [](UAnimSequence* Clip, float Time, FPoseContext& Into) {
        if (!Clip)
        {
            Into.ResetToRefPose();
            return;
        }
        FAnimationPoseData Data(Into);
        Clip->GetAnimationPose(Data, FAnimExtractContext(double(Time), false, {}, true));
    };
    float Total = 0;
    for (int32 I = 0; I < 6; ++I)
    {
        const float Weight = Pose.Weights[I];
        if (Weight <= 0)
            continue;
        if (Total == 0)
            Sample(Pose.Clips[I], Pose.Times[I], Output);
        else
        {
            FPoseContext Layer(Output);
            Sample(Pose.Clips[I], Pose.Times[I], Layer);
            FAnimationPoseData Blended(Output), Other(Layer);
            FAnimationRuntime::BlendTwoPosesTogetherInPlace(Blended, Other, Total / (Total + Weight));
        }
        Total += Weight;
    }

    // Rotate each tail bone about component-space axes, so the offset is independent of how
    // the bones were oriented in Blender. The model faces -X; +Y is lateral and +Z is up.
    if (FMath::IsNearlyZero(Pose.TailSwing) && FMath::IsNearlyZero(Pose.TailLift))
        return true;
    const FBoneContainer& Bones = Output.Pose.GetBoneContainer();
    const int32 First = Bones.GetPoseBoneIndexForBoneName(TEXT("Tail1"));
    if (First == INDEX_NONE)
        return true;
    FCompactPoseBoneIndex Bone = Bones.MakeCompactPoseIndex(FMeshPoseBoneIndex(First));
    if (Bone == INDEX_NONE)
        return true;
    FQuat Parent = FQuat::Identity;
    for (FCompactPoseBoneIndex Up = Bones.GetParentBoneIndex(Bone); Up != INDEX_NONE; Up = Bones.GetParentBoneIndex(Up))
        Parent = Output.Pose[Up].GetRotation() * Parent;
    static const FName Names[] = {TEXT("Tail1"), TEXT("Tail2"), TEXT("Tail3"), TEXT("Tail4"), TEXT("Tail5")};
    for (int32 I = 0; I < UE_ARRAY_COUNT(Names); ++I)
    {
        const int32 Mesh = Bones.GetPoseBoneIndexForBoneName(Names[I]);
        if (Mesh == INDEX_NONE)
            break;
        Bone = Bones.MakeCompactPoseIndex(FMeshPoseBoneIndex(Mesh));
        if (Bone == INDEX_NONE)
            break;
        // Later segments bend more, like a hanging rope.
        const float Share = (0.12f + 0.06f * I);
        const FQuat Offset = FQuat(FVector::UpVector, FMath::DegreesToRadians(Pose.TailSwing * Share)) *
                             FQuat(FVector::RightVector, FMath::DegreesToRadians(-Pose.TailLift * Share));
        FTransform& Local = Output.Pose[Bone];
        Local.SetRotation((Parent.Inverse() * Offset * Parent * Local.GetRotation()).GetNormalized());
        Parent = Parent * Local.GetRotation();
    }
    return true;
}
