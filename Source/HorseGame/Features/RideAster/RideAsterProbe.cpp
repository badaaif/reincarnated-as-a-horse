#include "Features/RideAster/RideAsterProbe.h"
#include "Features/RideAster/RideAster.h"
#include "Animation/AnimSequence.h"
#include "Animation/AnimSingleNodeInstance.h"
#include "Components/StaticMeshComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Pasture.h"

void URideAsterProbe::Drive(AHorseRunner& Self, float DeltaTime)
{
    const int32 Index = FMath::Min(3, int32(Elapsed / 1.5f));
    if (Requested != Index)
    {
        Self.RequestGait(static_cast<EHorseGait>(Index));
        Requested = Index;
    }
    if (Elapsed < 7)
        Self.AddMovementInput(FVector::ForwardVector);
    if (Elapsed > 5.6f && Elapsed < 5.8f)
        Self.Jump();
    else
        Self.StopJumping();
}

void URideAsterProbe::Watch(AHorseRunner& Peer, float DeltaTime)
{
    auto* Mesh = Peer.FindComponentByClass<UAsterMesh>();
    if (!Mesh || !Mesh->GetSingleNodeInstance() || Peer.GetPlaceholder()->IsVisible())
    {
        Fail(TEXT("missing animated mesh or visible cone"));
        return;
    }
    // Headless clients normally skip bone refresh when nothing is rendered.
    Mesh->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
    auto* Player = Mesh->GetSingleNodeInstance();
    if (Peer.GetVelocity().Size2D() > 1)
    {
        const int32 Index = Peer.GetCharacterMovement()->IsFalling() ? 4 : static_cast<int32>(Peer.Gait);
        if (Player->GetCurrentAsset() == Mesh->Feature->Clips[Index])
        {
            const FVector Pelvis = Mesh->GetSocketTransform(TEXT("Pelvis"), RTS_Component).GetLocation();
            const FVector Hoof = Mesh->GetSocketTransform(TEXT("Hoof_F_L"), RTS_Component).GetLocation();
            if (!FMath::IsWithinInclusive(Pelvis.Z, 90., 260.))
            {
                Fail(FString::Printf(TEXT("unexpected pelvis height %.2f cm"), Pelvis.Z));
                return;
            }
            if (FirstPosition[Index] < 0)
            {
                FirstHoof[Index] = Hoof;
                FirstPosition[Index] = Player->GetCurrentTime();
            }
            else if (FVector::Dist(FirstHoof[Index], Hoof) > 5 &&
                     FMath::Abs(FirstPosition[Index] - Player->GetCurrentTime()) > .05f)
                Observed |= 1 << Index;
        }
    }
    else if (Observed == 31 && !Player->GetCurrentAsset())
        Pass(TEXT("all five peer animations advanced and returned to standing"));
    if (Elapsed > 10)
        Fail(FString::Printf(TEXT("animation mask %d, expected 31 and a return to standing"), Observed));
}
