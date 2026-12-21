#pragma once

#include "CoreMinimal.h"

// Camera angles stay local. Only the facing yaw (controller rotation), gait and
// normalized acceleration travel with the character's ordinary network moves.
struct FRidingInput
{
    enum class EView : uint8 { Chase, Eyes, Front };
    EView View = EView::Chase;
    float Pitch = -16, Orbit = 0, Zoom = 570, Distance = 570;
    bool Mouse = false, Facing = false;
    TOptional<uint8> BeforeModifier;

    static bool Classic()
    {
        bool Value = false;
        GConfig->GetBool(TEXT("Riding"), TEXT("Classic"), Value, GGameUserSettingsIni);
        return Value;
    }

    void Cycle()
    {
        View = EView((uint8(View) + 1) % 3);
    }

    void Look(float& Yaw, float X, float Y, float Wheel, bool Free, float Dt)
    {
        if (Free)
            Orbit = FRotator::NormalizeAxis(Orbit + X);
        else
        {
            Yaw = FRotator::NormalizeAxis(Yaw + X);
            Orbit *= FMath::Exp(-16.f * Dt);
            if (FMath::Abs(Orbit) < .05f)
                Orbit = 0;
        }
        Pitch = FMath::Clamp(Pitch + Y, -75.f, 55.f);
        Zoom = FMath::Clamp(Zoom - Wheel * 55.f, 260.f, 1000.f);
        Distance = FMath::Lerp(Zoom, Distance, FMath::Exp(-14.f * Dt));
    }

    static FVector Direction(float Yaw, int Forward, int Right)
    {
        return FRotator(0, Yaw, 0).RotateVector(FVector(Forward, Right, 0).GetSafeNormal());
    }
};
