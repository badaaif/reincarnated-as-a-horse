#include "Features/TrailMenu/TrailField.h"
#include "EngineUtils.h"
#include "Features/HorseStyles/HorseLookComponent.h"
#include "Features/HorseStyles/HorseStyles.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/GameSession.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerState.h"
#include "Net/UnrealNetwork.h"
#include "TimerManager.h"

ATrailField::ATrailField()
{
    bReplicates = true;
    bAlwaysRelevant = true;
    SetNetUpdateFrequency(2);
}

void ATrailField::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);
    DOREPLIFETIME(ATrailField, FieldName);
    DOREPLIFETIME(ATrailField, HostId);
    DOREPLIFETIME(ATrailField, SentHome);
    DOREPLIFETIME(ATrailField, bClosing);
}

ATrailField* ATrailField::Find(const UWorld* World)
{
    if (!World)
        return nullptr;
    for (TActorIterator<ATrailField> It(const_cast<UWorld*>(World)); It; ++It)
        if (IsValid(*It))
            return *It;
    return nullptr;
}

void ATrailField::SendHome(APlayerState* Rider)
{
    if (!HasAuthority() || !Rider || Rider->GetPlayerId() == HostId || SentHome.Contains(Rider->GetPlayerId()))
        return;
    SentHome.Add(Rider->GetPlayerId());
    ForceNetUpdate();
    FTimerHandle Kick;
    GetWorldTimerManager().SetTimer(
        Kick,
        FTimerDelegate::CreateWeakLambda(this,
                                         [this, Weak = TWeakObjectPtr<APlayerState>(Rider)]()
                                         {
                                             APlayerState* State = Weak.Get();
                                             APlayerController* PC = State ? State->GetPlayerController() : nullptr;
                                             AGameModeBase* Mode = GetWorld()->GetAuthGameMode();
                                             if (PC && Mode && Mode->GameSession)
                                                 Mode->GameSession->KickPlayer(
                                                     PC, FText::FromString(TEXT("THE HOST SENT YOU HOME.")));
                                         }),
        .6f, false);
}

void ATrailField::Close(TFunction<void()> Then)
{
    if (!HasAuthority())
        return;
    bClosing = true;
    ForceNetUpdate();
    FTimerHandle Wait;
    GetWorldTimerManager().SetTimer(Wait, FTimerDelegate::CreateWeakLambda(this, [Then]() { Then(); }), .6f, false);
}

namespace TrailMenu
{
TArray<FRider> Herd(const UWorld& World)
{
    TArray<FRider> Riders;
    const AGameStateBase* State = World.GetGameState();
    if (!State)
        return Riders;
    const ATrailField* Field = ATrailField::Find(&World);
    const APlayerController* Local = World.GetFirstPlayerController();
    for (APlayerState* PS : State->PlayerArray)
    {
        if (!PS || PS->IsOnlyASpectator())
            continue;
        FRider& R = Riders.AddDefaulted_GetRef();
        R.State = PS;
        R.Id = PS->GetPlayerId();
        R.bYou = Local && Local->PlayerState == PS;
        R.bHost = Field && Field->HostId == R.Id;
        R.Ping = FMath::RoundToInt(PS->GetPingInMilliseconds());
        R.bArrived = PS->GetPawn() != nullptr;
        if (const UHorseLookComponent* Look = UHorseStylesFeature::LookOf(PS->GetPawn()))
        {
            const FHorseLook& Shown = Look->Displayed();
            R.Name = Shown.Name;
            R.Title = HorseLook::Title(Shown);
            if (HorseLook::Coats().IsValidIndex(Shown.Coat))
                R.Coat = HorseLook::Coats()[Shown.Coat].Body;
        }
        if (R.Name.IsEmpty())
            R.Name = PS->GetPlayerName().ToUpper().Left(16).TrimEnd();
        if (R.Name.IsEmpty())
            R.Name = TEXT("A HORSE");
    }
    Riders.StableSort([](const FRider& A, const FRider& B)
                      { return A.bHost != B.bHost ? A.bHost : A.Id < B.Id; });
    return Riders;
}

void FHerdWatch::Update(const UWorld& World, TArray<FString>& Notices)
{
    const ATrailField* Field = ATrailField::Find(&World);
    const APlayerController* Local = World.GetFirstPlayerController();
    if (!Field || !Local || !Local->PlayerState || Field->FieldName.IsEmpty())
        return;
    const TArray<FRider> Riders = Herd(World);
    TMap<int32, FString> Next;
    for (const FRider& R : Riders)
    {
        if (R.bArrived || R.bYou)
        {
            if (bPrimed && !R.bYou && !Known.Contains(R.Id))
                Notices.Add(R.Name + TEXT(" TROTTED IN"));
            Next.Add(R.Id, R.Name);
        }
        else if (const FString* Old = Known.Find(R.Id))
            Next.Add(R.Id, *Old);
    }
    if (!bPrimed)
    {
        if (World.GetNetMode() == NM_Client)
            Notices.Add(TEXT("YOU TROTTED INTO ") + Field->FieldName);
    }
    else
        for (const auto& [Id, Name] : Known)
            if (!Next.Contains(Id))
                Notices.Add(Name + (Field->SentHome.Contains(Id) ? TEXT(" WAS SENT HOME") : TEXT(" WANDERED OFF")));
    bPrimed = true;
    Known = MoveTemp(Next);
}
} // namespace TrailMenu
