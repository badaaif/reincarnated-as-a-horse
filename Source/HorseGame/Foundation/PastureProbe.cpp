#include "Foundation/PastureProbe.h"
#include "Engine/World.h"
#include "GameFramework/GameStateBase.h"
#include "Pasture.h"

UPastureProbe::UPastureProbe()
{
    PrimaryComponentTick.bCanEverTick = true;
}

void UPastureProbe::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
    Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
    auto* Horse = Cast<AHorseRunner>(GetOwner());
    const auto* State = GetWorld()->GetGameState();
    if (!Horse || GetNetMode() != NM_Client || !State || State->PlayerArray.Num() < 2)
        return;
    if (Horse->IsLocallyControlled())
        Drive(*Horse, DeltaTime);
    else
        Watch(*Horse, DeltaTime);
    Elapsed += DeltaTime;
}

void UPastureProbe::Pass(const FString& What)
{
    Report(TEXT("PASS"), What);
}

void UPastureProbe::Fail(const FString& What)
{
    Report(TEXT("FAIL"), What);
}

void UPastureProbe::Report(const TCHAR* Result, const FString& What)
{
    if (bReported)
        return;
    bReported = true;
    UE_LOG(LogTemp, Display, TEXT("PastureProbe %s %s: %s (%s)"), Result, *GetClass()->GetName(), *What, *GetOwner()->GetName());
}

void UPastureProbeFeature::HorseReady(AHorseRunner& Horse)
{
    AddReplicatedComponent(Horse, ProbeClass);
}

void UGallopProbe::Drive(AHorseRunner& Self, float DeltaTime)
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

void UGallopProbe::Watch(AHorseRunner& Peer, float DeltaTime)
{
    const FVector Velocity = Peer.GetVelocity();
    if (Peer.Gait == EHorseGait::Gallop && Velocity.X > 600 && Velocity.Z > 50 && Peer.GetActorLocation().Z > 120)
        Pass(TEXT("observed galloping jump"));
}
