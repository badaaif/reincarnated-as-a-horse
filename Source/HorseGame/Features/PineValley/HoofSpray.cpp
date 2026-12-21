#include "Features/PineValley/HoofSpray.h"
#include "Features/PineValley/ValleyMotion.h"
#include "Components/CapsuleComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Pasture.h"

namespace
{
constexpr int32 PoolSize[] = {72, 36, 12};
const FTransform Hidden(FQuat::Identity, FVector(0, 0, -100000), FVector(0.001));
// The stream surface, just above the translucent water sheet.
constexpr float StreamSurfaceZ = -9;
} // namespace

UHoofSpray::UHoofSpray()
{
    PrimaryComponentTick.bCanEverTick = true;
}

void UHoofSpray::Setup(UStaticMesh* Droplet, UStaticMesh* Puff, UStaticMesh* Ring)
{
    Meshes = {Droplet, Puff, Ring};
}

void UHoofSpray::OnRegister()
{
    Super::OnRegister();
    if (Pools.Num() || Meshes.Num() != Kinds)
        return;
    for (int32 Kind = 0; Kind < Kinds; ++Kind)
    {
        auto* Pool = NewObject<UInstancedStaticMeshComponent>(GetOwner());
        Pool->SetMobility(EComponentMobility::Movable);
        Pool->SetStaticMesh(Meshes[Kind]);
        Pool->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Pool->SetCastShadow(false);
        Pool->bAffectDistanceFieldLighting = false;
        Pool->RegisterComponent();
        TArray<FTransform> Start;
        Start.Init(Hidden, PoolSize[Kind]);
        Pool->AddInstances(Start, false, true);
        Bits[Kind].SetNum(PoolSize[Kind]);
        Pools.Add(Pool);
    }
}

float UHoofSpray::BeatRate(uint8 Gait, float Speed)
{
    // Seconds per stride and audible beats per stride: walk, trot, canter, gallop.
    constexpr float Cycle[] = {1.f, 20.f / 30, 18.f / 30, 15.f / 30};
    constexpr float Beats[] = {4, 2, 3, 4};
    const int32 I = FMath::Min<int32>(Gait, 3);
    const float Fraction = FMath::Clamp(Speed / AHorseRunner::GaitSpeed(static_cast<EHorseGait>(I)), 0.f, 1.2f);
    return Beats[I] / Cycle[I] * Fraction;
}

void UHoofSpray::Emit(EKind Kind, const FVector& Location, const FVector& Velocity, float Life, float Size)
{
    FBit& Bit = Bits[Kind][Next[Kind]];
    Next[Kind] = (Next[Kind] + 1) % Bits[Kind].Num();
    Bit = {Location, Velocity, 0, Life, Size, Random.FRandRange(0, 360)};
}

void UHoofSpray::Footfall(const AHorseRunner& Horse, int32 Burst)
{
    const FVector Feet = Horse.GetActorLocation() - FVector(0, 0, Horse.GetCapsuleComponent()->GetScaledCapsuleHalfHeight());
    const FVector Hoof = Feet + Horse.GetActorForwardVector() * Random.FRandRange(-90, 90) +
                         Horse.GetActorRightVector() * (Random.FRand() < .5f ? -18 : 18);
    const FVector Velocity = Horse.GetVelocity();
    const float Speed = Velocity.Size2D();
    if (PineValley::InStream(Feet) && Feet.Z < -12)
    {
        const FVector Splash(Hoof.X, Hoof.Y, StreamSurfaceZ);
        Emit(Ring, Splash, FVector::ZeroVector, 0.9f, Random.FRandRange(0.8f, 1.1f) * Burst);
        for (int32 I = 0; I < 6 * Burst; ++I)
        {
            const FVector Out = FRotator(0, Random.FRandRange(0, 360), 0).Vector() * Random.FRandRange(50, 170);
            Emit(Droplet, Splash, Out + FVector(0, 0, Random.FRandRange(170, 330)) + Velocity * 0.35f, 1.2f,
                 Random.FRandRange(0.6f, 1.4f));
        }
        return;
    }
    // Trotting and faster horses kick up dust from the trail. Landings always do.
    const bool bTrail = FMath::Abs(Hoof.Y - PineValley::TrailY(Hoof.X)) < 260;
    if (!bTrail || (Burst == 1 && Speed < 300))
        return;
    const int32 Count = Burst > 1 ? 2 * Burst : Speed > 600 ? 2 : 1;
    for (int32 I = 0; I < Count; ++I)
    {
        const FVector Drift(Random.FRandRange(-25, 25), Random.FRandRange(-25, 25), Random.FRandRange(18, 45));
        Emit(Puff, Hoof + FVector(Random.FRandRange(-15, 15), Random.FRandRange(-15, 15), 3), Drift - Velocity * 0.1f,
             Random.FRandRange(0.8f, 1.15f), Random.FRandRange(0.6f, 1.2f));
    }
}

void UHoofSpray::Advance(EKind Kind, FVector& Location, FVector& Velocity, double Dt)
{
    if (Kind == Droplet)
    {
        Location += Velocity * Dt;
        Location.Z -= 490 * Dt * Dt;
        Velocity.Z -= 980 * Dt;
    }
    else if (Kind == Puff)
    {
        const double Decay = FMath::Exp(-1.6 * Dt);
        Location += Velocity * ((1 - Decay) / 1.6);
        Velocity *= Decay;
    }
}

void UHoofSpray::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* Tick)
{
    Super::TickComponent(DeltaTime, TickType, Tick);
    if (Pools.Num() != Kinds)
        return;
    for (TActorIterator<AHorseRunner> It(GetWorld()); It; ++It)
    {
        FRider& Rider = Riders.FindOrAdd(*It);
        const bool bFalling = It->GetCharacterMovement()->IsFalling();
        if (Rider.bFalling && !bFalling)
            Footfall(**It, 3);
        Rider.bFalling = bFalling;
        const float Speed = It->GetVelocity().Size2D();
        if (bFalling || Speed < 40)
            continue;
        Rider.Beat += DeltaTime * BeatRate(static_cast<uint8>(It->Gait), Speed);
        for (; Rider.Beat >= 1; Rider.Beat -= 1)
            Footfall(**It, 1);
    }
    for (auto It = Riders.CreateIterator(); It; ++It)
        if (!It.Key().IsValid())
            It.RemoveCurrent();

    TArray<FTransform> Transforms;
    for (int32 Kind = 0; Kind < Kinds; ++Kind)
    {
        bool bActive = false;
        Transforms.Reset();
        for (FBit& Bit : Bits[Kind])
        {
            if (Bit.Life <= 0)
            {
                Transforms.Add(Hidden);
                continue;
            }
            // The new burst was observed at this frame boundary, after any hitch.
            const float Dt = Bit.Age == 0 ? FMath::Min(DeltaTime, 1.f / 60) : DeltaTime;
            Bit.Age += Dt;
            const float T = Bit.Age / Bit.Life;
            FVector Scale(Bit.Size);
            if (Kind == Droplet)
            {
                Advance(Droplet, Bit.Location, Bit.Velocity, Dt);
                if (Bit.Location.Z < StreamSurfaceZ && Bit.Velocity.Z < 0)
                    Bit.Age = Bit.Life;
                Scale *= 1 - 0.5f * T;
            }
            else if (Kind == Puff)
            {
                Advance(Puff, Bit.Location, Bit.Velocity, Dt);
                Scale *= 1.5f * FMath::Sin(UE_PI * FMath::Pow(T, 0.6f));
            }
            else
                Scale = FVector(Bit.Size * (0.3f + 1.5f * FMath::Sqrt(T)), Bit.Size * (0.3f + 1.5f * FMath::Sqrt(T)), 1);
            if (Bit.Age >= Bit.Life)
            {
                Bit.Life = 0;
                Transforms.Add(Hidden);
                bActive = true; // hide it this frame
                continue;
            }
            bActive = true;
            Transforms.Emplace(FRotator(0, Bit.Yaw, 0), Bit.Location, Scale);
        }
        if (bActive)
            Pools[Kind]->BatchUpdateInstancesTransforms(0, Transforms, true, true, true);
    }
}
