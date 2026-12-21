#include "Features/RideNaqeeb/RideNaqeeb.h"
#include "Features/PineValley/ValleyMotion.h"
#include "Foundation/RidingMovement.h"
#include "Pasture.h"
#include "Components/BoxComponent.h"
#include "Engine/World.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/StaticMesh.h"
#if WITH_EDITOR
#include "StaticMeshCompiler.h"
#endif
#include "Components/StaticMeshComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "GameFramework/WorldSettings.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS
namespace
{
struct FRidingWorld
{
    UWorld* World = UWorld::CreateWorld(EWorldType::Game, false);
    AHorseRunner* Horse;
    URidingMovement* Move;

    FRidingWorld()
    {
        Box({0, 0, -50}, {8000, 8000, 50});
        Horse = World->SpawnActor<AHorseRunner>(FVector(0, 0, 90.15), FRotator::ZeroRotator);
        Move = CastChecked<URidingMovement>(Horse->GetCharacterMovement());
        Move->bRunPhysicsWithNoController = true;
        Horse->RequestGait(EHorseGait::Gallop);
        Move->SetMovementMode(MOVE_Walking);
    }

    ~FRidingWorld() { World->DestroyWorld(false); }

    void Box(FVector Location, FVector Extent)
    {
        auto* Shape = NewObject<UBoxComponent>(World->GetWorldSettings());
        Shape->InitBoxExtent(Extent);
        Shape->SetWorldLocation(Location);
        Shape->SetCollisionProfileName(TEXT("BlockAll"));
        Shape->RegisterComponent();
    }

    void Reset(FVector At, double Yaw)
    {
        Horse->SetActorLocationAndRotation(At, FRotator(0, Yaw, 0), false, nullptr, ETeleportType::TeleportPhysics);
        Move->StopMovementImmediately();
        Move->SetMovementMode(MOVE_Walking);
    }

    FVector Ride(int32 Rate, int32 Turn, bool Hitch)
    {
        Reset({0, 0, 90.15}, 0);
        Move->Steering = Turn;
        auto Step = [&](float Dt)
        {
            Horse->AddMovementInput(Horse->GetActorForwardVector().RotateAngleAxis(45. * Turn, FVector::UpVector));
            Move->TickComponent(Dt, LEVELTICK_All, &Move->PrimaryComponentTick);
        };
        if (Hitch)
        {
            Step(.5f);
            Step(.5f);
        }
        else
            for (int32 Frame = 0; Frame < Rate; ++Frame)
                Step(1.f / Rate);
        for (int32 I = 0; I < Rate; ++I)
            Step(1.f / Rate);
        return Horse->GetActorLocation();
    }
};

constexpr auto RidingFlags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRidingGround, "HorseGame.RideNaqeeb.Ground", RidingFlags)
bool FRidingGround::RunTest(const FString&)
{
    FRidingWorld Scene;
    for (uint8 Gait = 0; Gait < 4; ++Gait)
        for (int8 Steering : {-1, 0, 1})
        {
            Scene.Horse->RequestGait(EHorseGait(Gait));
            Scene.Move->Steering = Steering;
            auto* Data = static_cast<FNetworkPredictionData_Client_Character*>(Scene.Move->GetPredictionData_Client());
            const auto Saved = Data->AllocateNewMove();
            Saved->SetMoveFor(Scene.Horse, .01f, FVector::ForwardVector, *Data);
            Scene.Horse->RequestGait(EHorseGait::Walk);
            Scene.Move->Steering = 0;
            Scene.Move->UpdateFromCompressedFlags(Saved->GetCompressedFlags());
            TestTrue(TEXT("Gait and steering survive move replay"), uint8(Scene.Horse->Gait) == Gait &&
                Scene.Move->Steering == Steering && Scene.Move->MaxWalkSpeed == AHorseRunner::GaitSpeed(EHorseGait(Gait)));
        }
    for (int32 Turn : {0, -1, 1})
    {
        double Worst = 0;
        const FVector Reference = Scene.Ride(240, Turn, false);
        AddInfo(FString::Printf(TEXT("Steer %d: %s"), Turn, *Reference.ToString()));
        TestTrue(TEXT("Rides at full speed"), Scene.Move->Velocity.Size2D() > 760);
        TestTrue(TEXT("Completes the turn or straight run"), Turn ? Reference.Y * Turn > 180 && Reference.X < -180 : Reference.X > 1390);
        for (int32 Rate = 10; Rate <= 240; ++Rate)
            for (bool Hitch : {false, true})
            {
                const FVector End = Scene.Ride(Rate, Turn, Hitch);
                Worst = FMath::Max(Worst, FVector::Dist(End, Reference));
                if (FVector::Dist(End, Reference) > 2)
                    AddError(FString::Printf(TEXT("%d FPS steer %d hitch %d: %s vs %s"), Rate, Turn, Hitch,
                                             *End.ToString(), *Reference.ToString()));
            }
        AddInfo(FString::Printf(TEXT("Worst endpoint error %.4f cm"), Worst));
    }
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRidingBody, "HorseGame.RideNaqeeb.BodyAndEdges", RidingFlags)
bool FRidingBody::RunTest(const FString&)
{
    FRidingWorld Scene;
    AStaticMeshActor* Grove = Scene.World->SpawnActor<AStaticMeshActor>();
    auto* Rocks = Grove->GetStaticMeshComponent();
    Rocks->SetMobility(EComponentMobility::Movable);
    Rocks->UnregisterComponent();
    Rocks->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, TEXT("/Game/Features/PineValley/Grove.Grove")));
#if WITH_EDITOR
    FStaticMeshCompilingManager::Get().FinishCompilation({Rocks->GetStaticMesh()});
#endif
    Rocks->RegisterComponent();
    Rocks->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    PineValley::InstallCollision(*Scene.World);
    TestTrue(TEXT("Grove has a physics state"), Rocks->IsPhysicsStateCreated());
    // Query the imported triangle batch, not just its configured channel flags.
    for (auto Channel : {ECC_Pawn, ECC_Camera})
    {
        int32 RockHits = 0;
        for (int32 Y = 400; Y < 4400; Y += 20)
        {
            FHitResult Hit;
            Scene.World->LineTraceSingleByChannel(Hit, {-420, double(Y), 10}, {0, double(Y), 10},
                Channel, FCollisionQueryParams(SCENE_QUERY_STAT(VerifyGrove), true, Scene.Horse));
            RockHits += Hit.GetComponent() == Rocks;
        }
        TestTrue(TEXT("Stream boulders block body and camera"), RockHits > 0);
    }
    Rocks->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Scene.Box({500, 0, 150}, {5, 600, 150});
    Scene.Box({0, 500, 150}, {600, 5, 150});
    for (int32 Rate = 2; Rate <= 240; Rate = Rate == 2 ? 10 : Rate + 1)
        for (double Yaw : {0., 15., 45., 75., 90.})
        {
            Scene.Reset({0, 0, 90.15}, Yaw);
            const FVector Direction = Scene.Horse->GetActorForwardVector();
            for (int32 I = 0; I < Rate; ++I)
                Scene.Move->MoveUpdatedComponent(Direction * (772. / Rate), Scene.Horse->GetActorQuat(), true);
            const FVector At = Scene.Horse->GetActorLocation();
            TestTrue(TEXT("Approached the corner"), At.Size2D() > 300);
            for (double Sign : {-1., 1.})
            {
                const FVector End = At + Direction * 143 + Scene.Horse->GetActorRightVector() * Sign * 35;
                TestTrue(TEXT("Muzzle and shoulders on safe side"), End.X < 495 && End.Y < 495);
            }
        }
    Scene.Reset({0, 0, 90.15}, 0);
    Scene.Move->MoveUpdatedComponent(FVector(500, 0, 0), FQuat::Identity, true);
    Scene.Move->Steering = -1;
    for (int32 I = 0; I < 45; ++I)
    {
        Scene.Horse->AddMovementInput(Scene.Horse->GetActorForwardVector());
        Scene.Move->TickComponent(1.f / 60, LEVELTICK_All, &Scene.Move->PrimaryComponentTick);
        const FVector Nose = Scene.Horse->GetActorLocation() + Scene.Horse->GetActorForwardVector() * 143;
        TestTrue(TEXT("Turn without penetrating wall"), Nose.X < 495);
    }
    TestTrue(TEXT("Can turn back out after a head-on stop"), Scene.Horse->GetActorLocation().X < 300);
    for (FVector Edge : {FVector(-7100, 0, 0), FVector(6300, 0, 0), FVector(0, -6500, 0), FVector(0, 6500, 0)})
    {
        const FVector Direction = Edge.GetSafeNormal();
        Scene.Reset(Edge - Direction * 300 + FVector(0, 0, 180), Direction.Rotation().Yaw);
        Scene.Move->MoveUpdatedComponent(Direction * 386, Scene.Horse->GetActorQuat(), true);
        const double Gap = (Edge - Scene.Horse->GetActorLocation()).Dot(Direction);
        TestTrue(TEXT("Airborne 500 ms sweep at world edge"), Gap >= 143 && Gap < 160);
    }
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRidingCamera, "HorseGame.RideNaqeeb.CameraClearance", RidingFlags)
bool FRidingCamera::RunTest(const FString&)
{
    FRidingWorld Scene;
    Scene.World->GetSubsystem<URideNaqeebFeature>()->HorseReady(*Scene.Horse);
    auto* Boom = Scene.Horse->GetBoom();
    Scene.Box({0, 0, 200}, {300, 300, 200});
    Riding::FFollow State;
    for (int32 Rate = 2; Rate <= 240; Rate = Rate == 2 ? 10 : Rate + 1)
        for (int32 Yaw = -180; Yaw < 180; Yaw += 5)
            for (double Side : {0., 260., 320., 400.})
            {
                Scene.Reset({-470, Side, 90}, Yaw);
                State.Offset = FVector(100, -60, 0);
                UNaqeebMesh::PositionCamera(*Scene.Horse, State, -10, 1.f / Rate);
                Boom->TickComponent(1.f / Rate, LEVELTICK_All, &Boom->PrimaryComponentTick);
                const FTransform Socket = Boom->GetSocketTransform(USpringArmComponent::SocketName);
                const FBox Solid(FVector(-300, -300, 0), FVector(300, 300, 400));
                TestTrue(TEXT("Camera outside cabin"), !Solid.IsInside(Socket.GetLocation()));
                for (double X : {-1., 1.})
                    for (double Y : {-1., 1.})
                        TestTrue(TEXT("Ultrawide 99 degree near plane outside cabin"),
                                 !Solid.IsInside(Socket.TransformPosition(FVector(10, X * 15.4, Y * 6.6))));
            }
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRidingOrder, "HorseGame.RideNaqeeb.TickOrder", RidingFlags)
bool FRidingOrder::RunTest(const FString&)
{
    FRidingWorld Scene;
    Scene.Horse->DispatchBeginPlay();
    auto* Mesh = Scene.Horse->FindComponentByClass<UNaqeebMesh>();
    if (!TestNotNull(TEXT("Animated horse"), Mesh))
        return false;
    auto Depends = [](FTickFunction& Tick, UObject* Object)
    {
        return Tick.GetPrerequisites().ContainsByPredicate(
            [Object](const FTickPrerequisite& P) { return P.PrerequisiteObject.Get() == Object; });
    };
    auto* Boom = Scene.Horse->GetBoom();
    TestTrue(TEXT("Input before movement"), Depends(Scene.Move->PrimaryComponentTick, Scene.Horse));
    TestFalse(TEXT("No inverse dependency"), Depends(Scene.Horse->PrimaryActorTick, Scene.Move));
    TestTrue(TEXT("Movement before pose"), Depends(Mesh->PrimaryComponentTick, Scene.Move));
    TestTrue(TEXT("Pose before camera"), Depends(Boom->PrimaryComponentTick, Mesh));
    Riding::FFollow State;
    for (float Dip : {-10.f, -4.f, 0.f})
    {
        UNaqeebMesh::PositionCamera(*Scene.Horse, State, Dip, .01f);
        TestTrue(TEXT("Post-follow impulse"), FMath::Abs(Boom->GetComponentQuat().RotateVector(Boom->SocketOffset).Z - Dip) < .001);
        TestEqual(TEXT("Stable pivot"), Boom->TargetOffset.Z, 38.);
    }
    return true;
}
#endif
