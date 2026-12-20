#include "Features/PineValley/PinePostcard.h"
#include "Engine/World.h"
#include "TimerManager.h"
#include "UnrealClient.h"

void UPinePostcardFeature::OnWorldBeginPlay(UWorld& World)
{
    Super::OnWorldBeginPlay(World);
    if (!FApp::CanEverRender() || World.GetNetMode() != NM_Client || World.GetMapName() != TEXT("PineTrail"))
        return;

    FTimerHandle Timer;
    if (FParse::Param(FCommandLine::Get(), TEXT("PineFilm")))
    {
        // Capture only on explicit request. Keep disk writes out of performance runs.
        World.GetTimerManager().SetTimer(Timer, [this, Frame = 0]() mutable {
            FScreenshotRequest::RequestScreenshot(TEXT("PineFilm"), false, true);
            if (++Frame == 180)
                GetWorld()->GetTimerManager().ClearTimer(FilmTimer);
        }, 1.f / 30.f, true, 3.f);
        FilmTimer = Timer;
        return;
    }
    World.GetTimerManager().SetTimer(Timer, [] {
        FScreenshotRequest::RequestScreenshot(TEXT("PineTrail"), false, true);
    }, 5.f, false);
}
