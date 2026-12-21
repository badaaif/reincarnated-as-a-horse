#include "Features/TrailMenu/TrailFieldProbe.h"
#include "Engine/World.h"
#include "Features/TrailMenu/TrailMenu.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerState.h"
#include "TimerManager.h"

namespace
{
bool bReported = false, bWasInField = false;
void Report(bool bPass, const FString& What)
{
    if (bReported)
        return;
    bReported = true;
    UE_LOG(LogTemp, Display, TEXT("PastureProbe %s TrailFieldProbe: %s"), bPass ? TEXT("PASS") : TEXT("FAIL"), *What);
}
} // namespace

void UTrailFieldProbe::ServerSendHome_Implementation(int32 PlayerId)
{
    ATrailField* Field = ATrailField::Find(GetWorld());
    const AGameStateBase* State = GetWorld()->GetGameState();
    if (!Field || !State)
        return;
    for (APlayerState* Rider : State->PlayerArray)
        if (Rider && Rider->GetPlayerId() == PlayerId)
            Field->SendHome(Rider);
}

void UTrailFieldProbeFeature::OnWorldBeginPlay(UWorld& World)
{
    Super::OnWorldBeginPlay(World);
    if (World.GetNetMode() == NM_Client || (World.GetNetMode() == NM_Standalone && bWasInField))
        World.GetTimerManager().SetTimer(Timer, this, &UTrailFieldProbeFeature::Check, .25f, true);
}

void UTrailFieldProbeFeature::Check()
{
    UWorld* World = GetWorld();
    Elapsed += .25f;
    if (bReported)
        return;
    if (World->GetNetMode() == NM_Standalone)
    {
        // Back on the title after being sent home.
        const FString Why = TrailMenu::ExitLine(TrailMenu::LastExit());
        if (TrailMenu::LastExit().Kind == TrailMenu::EExit::SentHome && World->GetFirstPlayerController())
            Report(true, FString::Printf(TEXT("back at the title, which says '%s'"), *Why));
        else if (Elapsed > 30)
            Report(false, FString::Printf(TEXT("back at the title without being sent home ('%s')"), *Why));
        return;
    }
    if (Elapsed > 60)
        return Report(false, TEXT("no rider was sent home within a minute"));
    const ATrailField* Field = ATrailField::Find(World);
    const APlayerController* Local = World->GetFirstPlayerController();
    if (!Field || !Local || !Local->PlayerState || !Local->GetPawn())
        return;
    bWasInField = true;
    TArray<FString> Notices;
    Herd.Update(*World, Notices);
    for (const FString& N : Notices)
        if (N.EndsWith(TEXT(" WAS SENT HOME")))
            return Report(true, FString::Printf(TEXT("saw '%s' in %s"), *N, *Field->FieldName));
    const TArray<TrailMenu::FRider> Riders = TrailMenu::Herd(*World);
    if (Riders.Num() != 2 || bAsked)
        return;
    if (Field->FieldName != TEXT("THE ARENA"))
        return Report(false, FString::Printf(TEXT("the field is called '%s'"), *Field->FieldName));
    const TrailMenu::FRider* Me = Riders.FindByPredicate([](const TrailMenu::FRider& R) { return R.bYou; });
    const TrailMenu::FRider* Other = Riders.FindByPredicate([](const TrailMenu::FRider& R) { return !R.bYou; });
    if (!Me || !Other || Riders.ContainsByPredicate([](const TrailMenu::FRider& R) { return R.bHost; }))
        return Report(false, TEXT("the herd should list this rider once, the other once and no host"));
    if (Me->Id > Other->Id || !Other->bArrived)
        return;
    if (auto* Probe = Local->GetPawn()->FindComponentByClass<UTrailFieldProbe>())
    {
        bAsked = true;
        UE_LOG(LogTemp, Display, TEXT("TrailFieldProbe asking the server to send %s home"), *Other->Name);
        Probe->ServerSendHome(Other->Id);
    }
}
