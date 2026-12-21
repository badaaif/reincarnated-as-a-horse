#include "Features/RideNaqeeb/RideNaqeeb.h"
#include "Features/RideNaqeeb/NaqeebAnim.h"
#include "Animation/AnimSequence.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/World.h"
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
    Mesh->AddTickPrerequisiteComponent(Horse.GetCharacterMovement());
    Boom->AddTickPrerequisiteComponent(Mesh);
    Boom->ProbeSize = 22;
    // We sweep the final socket (including lag and dip) using complex scenery.
    Boom->bDoCollisionTest = false;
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
    if (bFalling)
    {
        // Match the authored airborne frames to the capsule's vertical velocity,
        // including peers that first become visible partway through a jump.
        const float Launch = Movement->JumpZVelocity;
        const float T = FMath::Clamp((Launch - Velocity.Z) / (2 * Launch), 0., 1.);
        Want = Jump;
        Position = (4 + 23 * T) / 30;
        // The Blender pelvis already follows a ballistic arc.
        Height = 2 * Launch * Launch * T * (1 - T) / FMath::Max(1.f, -Movement->GetGravityZ());
    }
    else if (Speed > 1)
    {
        Want = Feature->Clips[static_cast<int32>(Horse->Gait)];
        const float Rate = Riding::FBlend::PlayRate(Speed, AHorseRunner::GaitSpeed(Horse->Gait));
        Phase = FMath::Frac(Phase + Rate * Delta / Want->GetPlayLength());
        Position = Phase * Want->GetPlayLength();
    }
    Clip = Want;
    Time = Position;
    Blend.Step(bFalling ? 4 : Want ? int32(Horse->Gait) : 5, Delta, Time, Height);
    Feel(*Horse, Delta, bFalling, Speed);
    const float Feet = Horse->GetCapsuleComponent()->GetUnscaledCapsuleHalfHeight();
    SetRelativeLocation(FVector(0, 0, -Feet - Blend.Offset() * GetRelativeScale3D().Z));
    if (auto* Anim = Cast<UNaqeebAnim>(GetAnimInstance()))
    {
        auto& Pose = Anim->Pose;
        for (int32 I = 0; I < 5; ++I)
        {
            Pose.Clips[I] = Feature->Clips[I];
            Pose.Times[I] = I == 4 ? Blend.JumpTime : Phase * Pose.Clips[I]->GetPlayLength();
        }
        FMemory::Memcpy(Pose.Weights, Blend.Weights, sizeof(Pose.Weights));
        Pose.TailSwing = Swing.Value;
        Pose.TailLift = Lift + Cue;
    }
    Super::TickComponent(Delta, TickType, Tick);
}

void UNaqeebMesh::Feel(AHorseRunner& Horse, float Delta, bool bFalling, float Speed)
{
    const auto* Movement = Horse.GetCharacterMovement();
    const double Yaw = Horse.GetActorRotation().Yaw;
    const double Turn = FMath::FindDeltaAngleDegrees(Follow.LastYaw, Yaw);
    const bool Reduced = Riding::ReducedMotion();
    const bool Cut = Follow.Step(Horse.GetActorLocation(), Yaw, Delta, Reduced);
    if (Cut)
    {
        Swing = {};
        Impact = {};
        Impact.Air = bFalling;
        Roll = Pitch = Lift = Cue = 0;
        Fov = 90;
    }
    const float YawRate = Cut ? 0 : Turn / FMath::Max(Delta, 1.e-5f);
    const float Pace = FMath::Clamp(Speed / AHorseRunner::GaitSpeed(EHorseGait::Gallop), 0.f, 1.f);
    Roll = Riding::Ease(Roll, bFalling ? 0 : FMath::Clamp(YawRate * Pace * .1f, -13.f, 13.f), 5, Delta);
    float Ground = 0;
    if (!bFalling && Movement->CurrentFloor.IsWalkableFloor())
    {
        const float Rise = FVector::DotProduct(Movement->CurrentFloor.HitResult.ImpactNormal, Horse.GetActorForwardVector());
        Ground = FMath::RadiansToDegrees(FMath::Asin(FMath::Clamp(Rise, -1.f, 1.f)));
    }
    Pitch = Riding::Ease(Pitch, Ground, 6, Delta);
    Impact.Step(Delta, bFalling, Horse.GetVelocity().Z);
    const float Squash = Impact.Squash.Value;
    SetRelativeScale3D(FVector(1 - Squash * .5f, 1 - Squash * .5f, 1 + Squash));
    const FQuat Lean = FQuat(FVector::ForwardVector, FMath::DegreesToRadians(-Roll)) *
                       FQuat(FVector::RightVector, FMath::DegreesToRadians(Pitch));
    SetRelativeRotation(Lean * FRotator(0, 180, 0).Quaternion());

    // A single swish on returning to idle, then leave the tail at exact rest.
    if (!Cut && bMoving && Speed <= 1 && !bFalling)
        Swing.Velocity = 110;
    bMoving = Speed > 1;
    Swing.Step(Delta, FMath::Clamp(-YawRate * .12f, -25.f, 25.f), 60, 8);
    const float Bounce = 5 * Pace * FMath::Sin(Phase * 4 * UE_PI);
    Lift = Riding::Ease(Lift, bFalling ? 26 : 22 * Pace * Pace + Bounce, 4, Delta);
    Cue = Riding::GaitCue(LastGait, int32(Horse.Gait), Cue, Delta);
    LastGait = int32(Horse.Gait);

    if (!Horse.IsLocallyControlled())
        return;
    Fov = Reduced ? 90 : Riding::Ease(Fov, 90 + 9 * FMath::SmoothStep(.55f, 1.f, Pace), 2.5f, Delta);
    if (auto* Camera = Horse.FindComponentByClass<UCameraComponent>())
        Camera->SetFieldOfView(Fov);

    PositionCamera(Horse, Follow, Reduced ? 0 : Impact.Dip.Value, Delta);
}

void UNaqeebMesh::PositionCamera(AHorseRunner& Horse, Riding::FFollow& State, float Dip, float Delta)
{
    auto* Boom = Horse.GetBoom();
    Boom->SetRelativeRotation(FRotator(-16, 28 + State.YawOffset, 0));
    const FQuat Rotation = Boom->GetComponentQuat();
    const FVector Origin = Boom->GetComponentLocation() + Boom->TargetOffset;
    const FVector Arm = -Rotation.GetForwardVector() * Boom->TargetArmLength;
    const FVector Ray = Arm + State.Offset + FVector(0, 0, Dip);
    // A wider sweep anticipates the edge of a trunk or a cabin. Never
    // interpolate through the inner safety sphere, even on a camera cut.
    auto Sweep = [&](float Radius)
    {
        FHitResult Hit;
        Horse.GetWorld()->SweepSingleByChannel(Hit, Origin, Origin + Ray, FQuat::Identity, ECC_Camera,
            FCollisionShape::MakeSphere(Radius), FCollisionQueryParams(SCENE_QUERY_STAT(RidingCamera), true, &Horse));
        return Hit.bBlockingHit ? Hit.Time : 1.f;
    };
    const float Safe = Sweep(Boom->ProbeSize);
    const float Approach = FMath::Max(.3f, Sweep(Boom->ProbeSize + 30));
    const float Reach = State.Limit(Safe, Delta, Approach);
    Boom->SocketOffset = Rotation.UnrotateVector(Ray * Reach - Arm);
}
