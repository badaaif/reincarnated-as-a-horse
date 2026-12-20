#include "Features/RideAster/RideAster.h"
#include "Animation/AnimSingleNodeInstance.h"
#include "Animation/AnimSequence.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "Pasture.h"
#include "UObject/ConstructorHelpers.h"

URideAsterFeature::URideAsterFeature()
{
    bEnabledByDefault = true;
    static ConstructorHelpers::FObjectFinder<USkeletalMesh> Aster(TEXT("/Game/Features/RideAster/Aster.Aster"));
    Model = Aster.Object;
    for (const TCHAR* Name : {TEXT("Walk"), TEXT("Trot"), TEXT("Canter"), TEXT("Gallop"), TEXT("Jump")})
    {
        const FString Path = FString::Printf(TEXT("/Game/Features/RideAster/%s.%s"), Name, Name);
        ConstructorHelpers::FObjectFinder<UAnimSequence> Clip(*Path);
        Clips.Add(Clip.Object);
    }
}

void URideAsterFeature::HorseReady(AHorseRunner& Horse)
{
    if (Horse.GetNetMode() == NM_DedicatedServer || !Model || Clips.Contains(nullptr))
        return;

    auto* Mesh = NewObject<UAsterMesh>(&Horse);
    Mesh->Feature = this;
    Mesh->SetupAttachment(Horse.GetMesh()); // inherit network smoothing
    Mesh->SetRelativeLocation(FVector(0, 0, -Horse.GetCapsuleComponent()->GetUnscaledCapsuleHalfHeight()));
    Mesh->SetRelativeRotation(FRotator(0, 180, 0));
    Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Mesh->SetSkeletalMesh(Model);
    Mesh->SetAnimationMode(EAnimationMode::AnimationSingleNode);
    Mesh->RegisterComponent();
    Horse.GetPlaceholder()->SetVisibility(false);
    Horse.GetBoom()->TargetArmLength = 570;
    Horse.GetBoom()->TargetOffset.Z = 38;
    Horse.GetBoom()->SetRelativeRotation(FRotator(-16, 28, 0));
}

void UAsterMesh::TickComponent(float Delta, ELevelTick TickType, FActorComponentTickFunction* Tick)
{
    const auto* Horse = CastChecked<AHorseRunner>(GetOwner());
    const auto* Movement = Horse->GetCharacterMovement();
    const FVector Velocity = Horse->GetVelocity();
    const float Speed = Velocity.Size2D();
    UAnimSequence* Clip = nullptr;
    float Position = 0;
    float Height = 0;
    if (Movement->IsFalling() && Movement->JumpZVelocity > 0)
    {
        // Match the authored airborne frames to the capsule's vertical velocity,
        // including peers that first become visible partway through a jump.
        const float Launch = Movement->JumpZVelocity;
        const float T = FMath::Clamp((Launch - Velocity.Z) / (2 * Launch), 0., 1.);
        Clip = Feature->Clips.Last();
        Position = (4 + 23 * T) / 30;
        // The Blender pelvis already follows a ballistic arc.
        Height = 2 * Launch * Launch * T * (1 - T) / FMath::Max(1.f, -Movement->GetGravityZ());
    }
    else if (Speed > 1)
    {
        Clip = Feature->Clips[static_cast<int32>(Horse->Gait)];
        const float Stride = AHorseRunner::GaitSpeed(Horse->Gait) * Clip->GetPlayLength();
        Phase = FMath::Frac(Phase + Speed * Delta / Stride);
        Position = Phase * Clip->GetPlayLength();
    }
    SetRelativeLocation(FVector(0, 0, -Horse->GetCapsuleComponent()->GetUnscaledCapsuleHalfHeight() - Height));
    auto* Player = GetSingleNodeInstance();
    if (Player && Player->GetCurrentAsset() != Clip)
    {
        Player->SetAnimationAsset(Clip);
        Player->SetPlaying(false);
    }
    if (Clip)
        SetPosition(Position, false);
    Super::TickComponent(Delta, TickType, Tick);
}
