#pragma once

#include "CoreMinimal.h"

namespace Riding
{
inline bool ReducedMotion()
{
    bool Reduced = false;
    GConfig->GetBool(TEXT("Riding"), TEXT("ReducedMotion"), Reduced, GGameUserSettingsIni);
    return Reduced;
}

inline float Ease(float Value, float Target, float Rate, float Dt)
{
    if (Dt <= 0)
        return Value;
    const float Error = (Value - Target) * FMath::Exp(-Rate * Dt);
    return FMath::Abs(Error) < .0001f || Target + Error == Value ? Target : Target + Error;
}

inline float GaitCue(int32 Previous, int32 Next, float Cue, float Dt)
{
    return Previous >= 0 && Previous != Next ? 9.f + 3 * Next : Ease(Cue, 0, 8, Dt);
}

// Closed-form underdamped response with constant target during this sample.
struct FSpring
{
    float Value = 0, Velocity = 0;

    void Step(float Dt, float Target, float Stiffness, float Drag)
    {
        const float A = Drag * .5f, W = FMath::Sqrt(Stiffness - A * A);
        const float X = Value - Target, Decay = FMath::Exp(-A * Dt);
        float S, C;
        FMath::SinCos(&S, &C, W * Dt);
        Value = Target + Decay * (X * C + (Velocity + A * X) * S / W);
        Velocity = Decay * (Velocity * C - (A * Velocity + Stiffness * X) * S / W);
        if (FMath::Abs(Value - Target) < .00001f && FMath::Abs(Velocity) < .0001f)
            *this = {Target, 0};
    }
};

struct FImpact
{
    FSpring Squash, Dip;
    bool Air = false;
    float FallSpeed = 0;

    void Step(float Dt, bool Falling, float Vz)
    {
        const bool Landing = Air && !Falling;
        const bool Launch = !Air && Falling && Vz > 0;
        // An edge is first observed NOW. Don't age a fresh impulse by a preceding stall.
        if (Launch)
            Squash = {0, .9f};
        if (Landing)
        {
            const float Strength = FMath::Clamp(FallSpeed / 350.f, .35f, 1.f);
            Squash = {0, -1.4f * Strength};
            Dip = {0, -170 * Strength};
        }
        FallSpeed = Falling ? FMath::Max(FallSpeed, -Vz) : 0;
        Air = Falling;
        Squash.Step(Launch || Landing ? FMath::Min(Dt, .075f) : Dt, 0, 170, 14);
        Dip.Step(Landing ? FMath::Min(Dt, .1f) : Dt, 0, 60, 10);
    }
};

struct FBlend
{
    // Four gaits, jump and reference pose. Retarget from the entire visible mixture.
    float Weights[6] = {0, 0, 0, 0, 0, 1};
    float Start[6] = {};
    int32 Target = 5;
    float Progress = 1, Duration = .3f;
    float JumpHeight = 0, JumpTime = 0;

    void Step(int32 Next, float Dt, float Time, float Height)
    {
        if (Next != Target)
        {
            FMemory::Memcpy(Start, Weights, sizeof(Start));
            Duration = Next == 4 || Target == 4 ? .12f : .3f;
            Target = Next;
            Progress = 0;
        }
        if (Next == 4)
        {
            JumpTime = Time;
            JumpHeight = Height;
        }
        Progress = FMath::Min(1.f, Progress + Dt / Duration);
        const float Alpha = FMath::SmoothStep(0.f, 1.f, Progress);
        for (int32 I = 0; I < 6; ++I)
            Weights[I] = Start[I] * (1 - Alpha) + (I == Target ? Alpha : 0);
    }

    float Offset() const { return JumpHeight * Weights[4]; }
    static float PlayRate(float Speed, float Nominal) { return FMath::Min(1.25f, Speed / Nominal); }
};

// Integrate a first-order follower against a linearly moving target. The error
// includes the distance travelled *during* this frame, including a long hitch.
inline double FollowError(double Error, double Travel, double Rate, double Dt)
{
    const double K = Rate * Dt;
    const double Decay = FMath::Exp(-K);
    const double Next = Error * Decay - Travel * (K > 1.e-7 ? (1 - Decay) / K : 1);
    return FMath::Abs(Next) < .0001 ? 0 : Next;
}

struct FFollow
{
    FVector Last = FVector::ZeroVector, Offset = FVector::ZeroVector;
    double LastYaw = 0, YawOffset = 0;
    bool Ready = false;
    float Reach = 1;

    bool Step(FVector At, double Yaw, float Dt, bool Reduced)
    {
        const FVector Travel = At - Last;
        const double Turn = FMath::FindDeltaAngleDegrees(LastYaw, Yaw);
        const bool Cut = !Ready || (Travel.IsNearlyZero() && FMath::Abs(Turn) > 90) || Travel.Size() > 100 + 1100 * Dt || FMath::Abs(Turn) > 15 + 280 * Dt;
        Ready = true;
        Last = At;
        LastYaw = Yaw;
        if (Cut || Reduced)
        {
            Offset = FVector::ZeroVector;
            YawOffset = 0;
            Reach = 1;
        }
        else
        {
            for (int32 I = 0; I < 3; ++I)
                Offset[I] = FollowError(Offset[I], Travel[I], 9, Dt);
            Offset = Offset.GetClampedToMaxSize(120);
            YawOffset = FollowError(YawOffset, Turn, 6, Dt);
        }
        return Cut;
    }

    float Limit(float Safe, float Dt, float Approach = 1)
    {
        // Immediate safety takes priority over damping. Ease out on reveal.
        Reach = FMath::Min(Safe, Ease(Reach, Approach, Approach < Reach ? 15 : 8, Dt));
        return Reach;
    }
};
}
