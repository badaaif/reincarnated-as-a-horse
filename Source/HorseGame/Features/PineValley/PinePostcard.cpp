#include "Features/PineValley/PinePostcard.h"
#include "Engine/World.h"
#include "TimerManager.h"
#include "UnrealClient.h"

void UPinePostcardFeature::OnWorldBeginPlay(UWorld& World)
{
    Super::OnWorldBeginPlay(World);
    if (World.GetNetMode() != NM_Client || World.GetMapName() != TEXT("PineTrail"))
        return;

    FTimerHandle Timer;
    World.GetTimerManager().SetTimer(Timer, [] {
        FScreenshotRequest::RequestScreenshot(TEXT("PineTrail"), false, true);
    }, 5.f, false);
}
