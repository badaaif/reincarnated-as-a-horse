#include "Features/OnlinePlay/ListenHostProbe.h"
#include "Engine/World.h"
#include "GameFramework/GameStateBase.h"
#include "Pasture.h"

void UListenHostProbe::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction *ThisTickFunction)
{
    // UPastureProbe drives and watches only on clients. A listen host is a player as well.
    UActorComponent::TickComponent(DeltaTime, TickType, ThisTickFunction);
    auto *Horse = Cast<AHorseRunner>(GetOwner());
    const auto *State = GetWorld()->GetGameState();
    const ENetMode Mode = GetNetMode();
    if (!Horse || (Mode != NM_Client && Mode != NM_ListenServer) || !State || State->PlayerArray.Num() < 2)
        return;
    if (Horse->IsLocallyControlled())
        Drive(*Horse, DeltaTime);
    else
        Watch(*Horse, DeltaTime);
    Elapsed += DeltaTime;
}

void UListenHostProbe::Drive(AHorseRunner &Self, float DeltaTime)
{
    if (Elapsed == 0)
        Self.RequestGait(EHorseGait::Gallop);
    if (Elapsed < 4)
        Self.AddMovementInput(FVector::ForwardVector);
    if (Elapsed > 2 && Elapsed < 2.2)
        Self.Jump();
    else
        Self.StopJumping();
}

void UListenHostProbe::Watch(AHorseRunner &Peer, float DeltaTime)
{
    const FVector Velocity = Peer.GetVelocity();
    if (Peer.Gait == EHorseGait::Gallop && Velocity.X > 600 && Velocity.Z > 50 && Peer.GetActorLocation().Z > 120)
        Pass(GetNetMode() == NM_ListenServer ? TEXT("host saw the client gallop and jump")
                                             : TEXT("client saw the host gallop and jump"));
    else if (Elapsed > 20)
        Fail(GetNetMode() == NM_ListenServer ? TEXT("host never saw the client jump")
                                             : TEXT("client never saw the host jump"));
}
