#include "Features/OnlinePlay/ListenHostProbe.h"
#include "Engine/World.h"
#include "GameFramework/GameStateBase.h"
#include "Pasture.h"
#include "ProfilingDebugging/CsvProfiler.h"

void UListenHostProbe::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction *ThisTickFunction)
{
    // UPastureProbe drives and watches only on clients. A listen host is a player as well.
    UActorComponent::TickComponent(DeltaTime, TickType, ThisTickFunction);
    auto *Horse = Cast<AHorseRunner>(GetOwner());
    const auto *State = GetWorld()->GetGameState();
    const ENetMode Mode = GetNetMode();
    // Wait for the entire test herd. A late guest cannot observe a jump
    // that the host already finished while only two riders were connected.
    static const int32 Expected = [] {
        int32 Count = 2;
        FParse::Value(FCommandLine::Get(), TEXT("ListenRiders="), Count);
        return FMath::Clamp(Count, 2, 4);
    }();
    if (!Horse || (Mode != NM_Client && Mode != NM_ListenServer) || !State)
        return;
    if (State->PlayerArray.Num() < Expected)
    {
        if (Elapsed > 0 && Horse->IsLocallyControlled())
            Fail(TEXT("a rider disconnected during the test"));
        return;
    }
    if (Elapsed == 0 && Horse->IsLocallyControlled())
        UE_LOG(LogTemp, Display, TEXT("ListenHostProbe starting with %d riders"), State->PlayerArray.Num());
    if (Horse->IsLocallyControlled())
        Drive(*Horse, DeltaTime);
    else
        Watch(*Horse, DeltaTime);
    Elapsed += DeltaTime;
}

void UListenHostProbe::Drive(AHorseRunner &Self, float DeltaTime)
{
    if (Elapsed == 0)
    {
        Self.RequestGait(EHorseGait::Gallop);
#if CSV_PROFILER
        if (GetNetMode() == NM_ListenServer && FParse::Param(FCommandLine::Get(), TEXT("ListenHostCSV")))
            FCsvProfiler::Get()->BeginCapture(6000);
#endif
    }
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
