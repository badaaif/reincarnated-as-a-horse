#include "Features/RideNaqeeb/MouseRideProbe.h"
#include "Camera/PlayerCameraManager.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "InputKeyEventArgs.h"
#include "Pasture.h"
#include "UnrealClient.h"

void UMouseRideProbe::Drive(AHorseRunner& Self, float Dt)
{
    auto* PC = CastChecked<APlayerController>(Self.GetController());
    auto Edge = [&](float At) { return Elapsed < At && Elapsed + Dt >= At; };
    auto Hold = [&](FKey Key, float At, float Until)
    {
        if (Edge(At))
            PC->InputKey(FInputKeyEventArgs::CreateSimulated(Key, IE_Pressed, 1));
        if (Edge(Until))
            PC->InputKey(FInputKeyEventArgs::CreateSimulated(Key, IE_Released, 0));
    };
    if (FParse::Param(FCommandLine::Get(), TEXT("RidingViews")) && FApp::CanEverRender())
    {
        auto Capture = [&](float At, const TCHAR* Name)
        {
            if (Edge(At))
                FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(
                    FPaths::ProjectDir() / TEXT("ValidationCaptures/Local") / Name), false, false);
        };
        Capture(1.f, TEXT("Chase.png"));
        Capture(2.f, TEXT("Eyes.png"));
        Capture(3.f, TEXT("Front.png"));
        Capture(4.32f, TEXT("Strafe.png"));
        Capture(10.5f, TEXT("Turn.png"));
    }
    Hold(EKeys::F5, 1.3f, 1.45f);
    Hold(EKeys::F5, 2.3f, 2.45f);
    Hold(EKeys::F5, 3.3f, 3.45f);
    const auto* Camera = PC->PlayerCameraManager.Get();
    if (Camera && Edge(2.f))
        Eyes = FVector::Dist(Camera->GetCameraLocation(), Self.GetActorLocation()) < 220;
    if (Camera && Edge(3.f))
        Front = Camera->GetCameraRotation().Vector().Dot(Self.GetActorForwardVector()) < -.8;
    Hold(EKeys::Two, 3.6f, 3.7f);
    // Stay within the narrow bridge approach, then return to the lane.
    Hold(EKeys::D, 4, 4.42f);
    Hold(EKeys::A, 4.55f, 4.97f);
    Hold(EKeys::S, 5.5f, 6.6f);
    Hold(EKeys::W, 7, 9);
    Hold(EKeys::LeftControl, 7, 8);
    Hold(EKeys::LeftShift, 8, 9);
    if (Edge(9.4f))
    {
        PC->InputKey(FInputKeyEventArgs::CreateSimulated(EKeys::MouseX, IE_Axis, 250, 1));
        PC->InputKey(FInputKeyEventArgs::CreateSimulated(EKeys::MouseWheelAxis, IE_Axis, 1, 1));
    }
    for (TActorIterator<AHorseRunner> It(GetWorld()); It; ++It)
    {
        if (*It == &Self)
            continue;
        const FVector V = It->GetActorRotation().UnrotateVector(It->GetVelocity());
        Side |= V.Y > 260 && FMath::Abs(V.X) < 40;
        Back |= V.X < -260;
        Sprint |= It->Gait == EHorseGait::Gallop && V.X > 600;
        Walk |= Sprint && It->Gait == EHorseGait::Walk && V.X > 100 && V.X < 180;
    }
    if (Edge(11.f))
    {
        const FString Result = FString::Printf(TEXT("peer side %d back %d gallop %d walk %d, views %d %d, restored gait %d, yaw %.1f, distance %.1f"),
            Side, Back, Sprint, Walk, Eyes, Front, int(Self.Gait), Self.GetActorRotation().Yaw, Self.RidingInput.Distance);
        if (Side && Back && Sprint && Walk && Eyes && Front && Self.Gait == EHorseGait::Trot &&
            Self.RidingInput.View == FRidingInput::EView::Chase && Self.RidingInput.Distance < 550 &&
            FMath::Abs(Self.GetActorRotation().Yaw) > 5)
            Pass(Result);
        else
            Fail(Result);
    }
}
