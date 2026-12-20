#include "Features/PineValley/ValleyMotion.h"
#include "Engine/StaticMeshActor.h"
#include "EngineUtils.h"
#include "GameFramework/GameStateBase.h"

UValleyMotionFeature::UValleyMotionFeature()
{
    bEnabledByDefault = true;
}

void UValleyMotionFeature::OnWorldBeginPlay(UWorld& World)
{
    Super::OnWorldBeginPlay(World);
    if (World.GetNetMode() == NM_DedicatedServer || !FApp::CanEverRender() ||
        UWorld::RemovePIEPrefix(World.GetMapName()) != TEXT("PineTrail"))
        return;

    auto* Motion = NewObject<UValleyMotion>(World.GetWorldSettings());
    for (TActorIterator<AStaticMeshActor> It(&World); It; ++It)
    {
        if (It->ActorHasTag(TEXT("ValleySails")))
        {
            Motion->Sails = *It;
            // The four identical blades have a symmetric bounding box about the axle.
            Motion->Hub = It->GetComponentsBoundingBox(true).GetCenter();
        }
        else if (It->ActorHasTag(TEXT("ValleyClouds")))
            Motion->Clouds = *It;
        else if (It->ActorHasTag(TEXT("ValleyCurrent")))
            Motion->Current = *It;
    }
    if (ensure(Motion->Sails.IsValid() && Motion->Clouds.IsValid() && Motion->Current.IsValid()))
        Motion->RegisterComponent();
}

UValleyMotion::UValleyMotion()
{
    PrimaryComponentTick.bCanEverTick = true;
}

void UValleyMotion::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* Tick)
{
    Super::TickComponent(DeltaTime, TickType, Tick);
    const auto* State = GetWorld()->GetGameState();
    if (!State)
        return;

    // Derive poses from server time so late arrivals see the same scenery without transform traffic.
    const double Time = State->GetServerWorldTimeSeconds();
    if (auto* Rotor = Sails.Get())
    {
        const FQuat Rotation(FVector::ForwardVector, Time * UE_DOUBLE_PI / 8.);
        Rotor->SetActorLocationAndRotation(Hub - Rotation.RotateVector(Hub), Rotation);
    }
    if (auto* Sky = Clouds.Get())
        Sky->SetActorRotation(FRotator(0, Time * 0.85, 0));
    if (auto* Water = Current.Get())
        Water->SetActorLocation(FVector(0, FMath::Fmod(Time * 135., 1000.), 0));
}
