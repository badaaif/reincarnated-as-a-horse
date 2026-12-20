#include "Features/PineValley/PinePostcard.h"
#include "Features/PineValley/ValleyMotion.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Pasture.h"
#include "TimerManager.h"
#include "UnrealClient.h"

void UPinePostcardFeature::OnWorldBeginPlay(UWorld& World)
{
    Super::OnWorldBeginPlay(World);
    if (World.GetNetMode() != NM_Client || World.GetMapName() != TEXT("PineTrail"))
        return;

    const TCHAR* Line = FCommandLine::Get();
    const bool bTour = FParse::Param(Line, TEXT("PineTour")), bStream = FParse::Param(Line, TEXT("PineStream"));
    const bool bRide = FParse::Param(Line, TEXT("PineRide"));
    if (bTour || bStream || bRide)
    {
        auto* Guide = NewObject<UPineGuide>(World.GetWorldSettings());
        Guide->bStream = bStream;
        Guide->bCapture = FApp::CanEverRender() && !bRide;
        Guide->bRepeat = bRide;
        Guide->RegisterComponent();
        return;
    }
    if (!FApp::CanEverRender())
        return;

    FTimerHandle Timer;
    if (FParse::Param(Line, TEXT("PineFilm")))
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

UPineGuide::UPineGuide()
{
    PrimaryComponentTick.bCanEverTick = true;
}

void UPineGuide::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* Tick)
{
    Super::TickComponent(DeltaTime, TickType, Tick);
    const auto* PC = GetWorld()->GetFirstPlayerController();
    auto* Horse = PC ? Cast<AHorseRunner>(PC->GetPawn()) : nullptr;
    if (!Horse)
        return;
    // Let shaders and the meadow settle before moving.
    Elapsed += DeltaTime;
    const float T = Elapsed - 3;
    if (T < 0)
        return;

    const FVector At = Horse->GetActorLocation();
    FVector Target;
    int32 Gait = 3;
    if (bStream)
    {
        // Leave the fenced approach before the bridge, drop into the channel and wade upstream.
        const bool bIn = PineValley::InStream(At) && At.Z < 60;
        Target = At.X < -1000 ? FVector(-850, 0, 0) : bIn ? FVector(-420, At.Y + 900, 0) : FVector(-420, 700, 0);
        Gait = bIn ? 1 : At.X < -1000 ? 2 : 1;
        if (bCapture && bIn && T >= NextShot && Shots < 5)
        {
            FScreenshotRequest::RequestScreenshot(TEXT("PineStream"), false, true);
            NextShot = T + 0.7f;
            ++Shots;
        }
    }
    else
    {
        // Gallop up the trail, then canter back toward the start.
        const float Cycle = bRepeat ? FMath::Fmod(T, 26.f) : T;
        const bool bBack = Cycle > 11;
        const float Ahead = At.X + (bBack ? -900 : 900);
        Target = FVector(Ahead, PineValley::TrailY(Ahead), 0);
        Gait = Cycle < 1.5f ? 1 : bBack ? 2 : 3;
        if (bCapture && T >= NextShot && Shots < 8)
        {
            FScreenshotRequest::RequestScreenshot(TEXT("PineTour"), false, true);
            NextShot = T + 2;
            ++Shots;
        }
    }
    if (Requested != Gait)
    {
        Horse->RequestGait(static_cast<EHorseGait>(Gait));
        Requested = Gait;
    }
    Horse->AddMovementInput((Target - At).GetSafeNormal2D());
}
