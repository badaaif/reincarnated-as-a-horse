#include "Features/RideNaqeeb/RideNaqeeb.h"
#include "Features/RideNaqeeb/NaqeebAnim.h"
#include "Animation/AnimSequence.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "Materials/MaterialInterface.h"
#include "Pasture.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
constexpr float BoomHeight = 38;
}

URideNaqeebFeature::URideNaqeebFeature()
{
    bEnabledByDefault = true;
    static ConstructorHelpers::FObjectFinder<USkeletalMesh> Naqeeb(TEXT("/Game/Features/RideNaqeeb/Naqeeb.Naqeeb"));
    Model = Naqeeb.Object;
    for (const TCHAR* Name : {TEXT("Walk"), TEXT("Trot"), TEXT("Canter"), TEXT("Gallop"), TEXT("Jump")})
    {
        const FString Path = FString::Printf(TEXT("/Game/Features/RideNaqeeb/%s.%s"), Name, Name);
        ConstructorHelpers::FObjectFinder<UAnimSequence> Clip(*Path);
        Clips.Add(Clip.Object);
    }
    static ConstructorHelpers::FObjectFinder<UMaterialInterface> Glow(TEXT("/Game/Features/RideNaqeeb/Rim.Rim"));
    Rim = Glow.Object;
}

void URideNaqeebFeature::HorseReady(AHorseRunner& Horse)
{
    if (Horse.GetNetMode() == NM_DedicatedServer || !Model || Clips.Contains(nullptr))
        return;

    auto* Mesh = NewObject<UNaqeebMesh>(&Horse);
    Mesh->Feature = this;
    Mesh->SetupAttachment(Horse.GetMesh()); // inherit network smoothing
    Mesh->SetRelativeLocation(FVector(0, 0, -Horse.GetCapsuleComponent()->GetUnscaledCapsuleHalfHeight()));
    Mesh->SetRelativeRotation(FRotator(0, 180, 0));
    Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Mesh->SetSkeletalMesh(Model);
    Mesh->SetAnimationMode(EAnimationMode::AnimationBlueprint);
    Mesh->SetAnimInstanceClass(UNaqeebAnim::StaticClass());
    if (Rim)
        Mesh->SetOverlayMaterial(Rim);
    Mesh->RegisterComponent();
    Horse.GetPlaceholder()->SetVisibility(false);
    auto* Boom = Horse.GetBoom();
    Boom->TargetArmLength = 570;
    Boom->TargetOffset.Z = BoomHeight;
    Boom->SetRelativeRotation(FRotator(-16, 28, 0));
    // The camera trails a little at speed and eases through turns.
    Boom->bEnableCameraLag = true;
    Boom->CameraLagSpeed = 9;
    Boom->CameraLagMaxDistance = 120;
    Boom->bEnableCameraRotationLag = true;
    Boom->CameraRotationLagSpeed = 6;
}

void UNaqeebMesh::TickComponent(float Delta, ELevelTick TickType, FActorComponentTickFunction* Tick)
{
    auto* Horse = CastChecked<AHorseRunner>(GetOwner());
    const auto* Movement = Horse->GetCharacterMovement();
    const FVector Velocity = Horse->GetVelocity();
    const float Speed = Velocity.Size2D();
    UAnimSequence* Jump = Feature->Clips.Last();
    UAnimSequence* Want = nullptr;
    float Position = 0;
    float Height = 0;
    const bool bFalling = Movement->IsFalling() && Movement->JumpZVelocity > 0;
    const float Z = Horse->GetActorLocation().Z;
    const float Rising = Velocity.Z;
    if (bFalling)
    {
        // Match the authored airborne frames to the capsule's height and vertical velocity,
        // including peers that first become visible partway through a jump.
        const float Authored = Movement->JumpZVelocity;
        const float Gravity = FMath::Max(1.f, -Movement->GetGravityZ());
        if (!bKnowTakeoff)
        {
            // First seen in the air: assume an ordinary jump from a floor below.
            TakeoffZ = Z - FMath::Max(0.f, Authored * Authored - Rising * Rising) / (2 * Gravity);
            bKnowTakeoff = true;
        }
        // Launch speed of the symmetric arc through this height and velocity. It stays at the
        // authored speed for an ordinary jump and rises after a boost in the air (SpinJump).
        const float Launch = FMath::Max(Authored, FMath::Sqrt(FMath::Max(0.f, Rising * Rising + 2 * Gravity * (Z - TakeoffZ))));
        // Never step back through the takeoff frames when a boost lengthens the arc.
        AirT = FMath::Max(bWasFalling ? AirT : 0.f, FMath::Clamp((Launch - Rising) / (2 * Launch), 0.f, 1.f));
        Want = Jump;
        Position = (4 + 23 * AirT) / 30;
        // The Blender pelvis already follows the authored arc. The capsule carries any extra height.
        Height = 2 * Authored * Authored * AirT * (1 - AirT) / Gravity;
    }
    else
    {
        TakeoffZ = Z;
        bKnowTakeoff = true;
    }
    if (!bFalling && Speed > 1)
    {
        Want = Feature->Clips[static_cast<int32>(Horse->Gait)];
        const float Stride = AHorseRunner::GaitSpeed(Horse->Gait) * Want->GetPlayLength();
        Phase = FMath::Frac(Phase + Speed * Delta / Stride);
        Position = Phase * Want->GetPlayLength();
    }
    if (Want != Clip)
    {
        // Crossfade gaits. Short blends around the jump keep takeoff and landing crisp.
        FadeLength = Want == Jump || Clip == Jump ? .12f : .3f;
        Previous = Clip;
        PreviousTime = Time;
        Clip = Want;
        Fade = 0;
    }
    Fade = FMath::Min(1.f, Fade + Delta / FadeLength);
    Time = Position;
    // Keep a fading gait in step with the one replacing it.
    if (Previous && Previous != Jump)
        PreviousTime = Phase * Previous->GetPlayLength();
    Feel(*Horse, Delta, bFalling, Speed);
    SetRelativeLocation(FVector(0, 0, -Horse->GetCapsuleComponent()->GetUnscaledCapsuleHalfHeight() - Height));
    if (auto* Anim = Cast<UNaqeebAnim>(GetAnimInstance()))
        Anim->Pose = {Previous, PreviousTime, Clip, Time, FMath::SmoothStep(0.f, 1.f, Fade), Swing, Lift, HeadSpin};
    Super::TickComponent(Delta, TickType, Tick);
}

void UNaqeebMesh::Feel(AHorseRunner& Horse, float Delta, bool bFalling, float Speed)
{
    const auto* Movement = Horse.GetCharacterMovement();
    const float Yaw = Horse.GetActorRotation().Yaw;
    if (bFirstTick)
    {
        LastYaw = Yaw;
        bFirstTick = false;
    }
    const float YawRate = FMath::FindDeltaAngleDegrees(LastYaw, Yaw) / FMath::Max(Delta, 1e-3f);
    LastYaw = Yaw;
    const float Pace = FMath::Clamp(Speed / AHorseRunner::GaitSpeed(EHorseGait::Gallop), 0.f, 1.f);

    // Lean into turns, more at speed, and follow the slope underfoot.
    Roll = FMath::FInterpTo(Roll, bFalling ? 0 : FMath::Clamp(YawRate * Pace * 0.1f, -13.f, 13.f), Delta, 5);
    float Ground = 0;
    if (!bFalling && Movement->CurrentFloor.IsWalkableFloor())
    {
        const float Rise = FVector::DotProduct(Movement->CurrentFloor.HitResult.ImpactNormal, Horse.GetActorForwardVector());
        Ground = FMath::RadiansToDegrees(FMath::Asin(FMath::Clamp(Rise, -1.f, 1.f)));
    }
    Pitch = FMath::FInterpTo(Pitch, Ground, Delta, 6);

    // Stretch on takeoff, squash on landing, then settle.
    const bool bLanded = !bFalling && bWasFalling;
    if (bFalling && !bWasFalling)
        SquashSpeed += 0.9f;
    if (bLanded)
    {
        SquashSpeed -= 1.4f;
        DipSpeed -= 170;
    }
    bWasFalling = bFalling;
    SquashSpeed += (-170.f * Squash - 14.f * SquashSpeed) * Delta;
    Squash = FMath::Clamp(Squash + SquashSpeed * Delta, -0.12f, 0.1f);
    SetRelativeScale3D(FVector(1 - Squash * .5f, 1 - Squash * .5f, 1 + Squash));
    const FQuat Lean = FQuat(FVector::ForwardVector, FMath::DegreesToRadians(-Roll)) *
                       FQuat(FVector::RightVector, FMath::DegreesToRadians(Pitch));
    SetRelativeRotation(Lean * FRotator(0, 180, 0).Quaternion());

    // The tail trails turns, lifts with speed and swishes while standing.
    const float Seconds = GetWorld()->GetTimeSeconds();
    const float SwingTarget = FMath::Clamp(-YawRate * 0.12f, -25.f, 25.f) + 7 * (1 - Pace) * FMath::Sin(Seconds * 1.7f);
    SwingSpeed += (-60.f * (Swing - SwingTarget) - 8.f * SwingSpeed) * Delta;
    Swing += SwingSpeed * Delta;
    const float Bounce = 5 * Pace * FMath::Sin(Phase * 4 * UE_PI);
    Lift = FMath::FInterpTo(Lift, bFalling ? 26 : 22 * Pace * Pace + Bounce, Delta, 4);

    if (!Horse.IsLocallyControlled())
        return;
    // Widen the view at a gallop and dip the camera on landing.
    DipSpeed += (-60.f * Dip - 10.f * DipSpeed) * Delta;
    Dip += DipSpeed * Delta;
    Horse.GetBoom()->TargetOffset.Z = BoomHeight + Dip;
    Fov = FMath::FInterpTo(Fov, 90 + 9 * FMath::SmoothStep(0.55f, 1.f, Pace), Delta, 2.5f);
    if (auto* Camera = Horse.FindComponentByClass<UCameraComponent>())
        Camera->SetFieldOfView(Fov);
}
