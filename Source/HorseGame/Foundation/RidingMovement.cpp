#include "Foundation/RidingMovement.h"
#include "Pasture.h"
#include "Engine/World.h"

namespace
{
class FRidingMove final : public FSavedMove_Character
{
    using Super = FSavedMove_Character;
    uint8 Inputs = 0;
public:
    virtual void SetMoveFor(ACharacter* Character, float Delta, const FVector& Accel,
                            FNetworkPredictionData_Client_Character& Data) override
    {
        Super::SetMoveFor(Character, Delta, Accel, Data);
        const auto* Horse = CastChecked<AHorseRunner>(Character);
        const int8 Turn = CastChecked<URidingMovement>(Horse->GetCharacterMovement())->Steering;
        Inputs = (uint8(Horse->Gait) << 4) | (Turn < 0 ? FLAG_Custom_2 : Turn > 0 ? FLAG_Custom_3 : 0);
    }
    virtual uint8 GetCompressedFlags() const override { return Super::GetCompressedFlags() | Inputs; }
};

class FRidingPrediction final : public FNetworkPredictionData_Client_Character
{
public:
    using FNetworkPredictionData_Client_Character::FNetworkPredictionData_Client_Character;
    virtual FSavedMovePtr AllocateNewMove() override { return FSavedMovePtr(new FRidingMove); }
};
}

URidingMovement::URidingMovement()
{
    bTickBeforeOwner = false;
}

FNetworkPredictionData_Client* URidingMovement::GetPredictionData_Client() const
{
    if (!ClientPredictionData)
        const_cast<URidingMovement*>(this)->ClientPredictionData = new FRidingPrediction(*this);
    return ClientPredictionData;
}

void URidingMovement::UpdateFromCompressedFlags(uint8 Flags)
{
    Super::UpdateFromCompressedFlags(Flags);
    Steering = int8(!!(Flags & FSavedMove_Character::FLAG_Custom_3)) - int8(!!(Flags & FSavedMove_Character::FLAG_Custom_2));
    CastChecked<AHorseRunner>(CharacterOwner)->RequestGait(EHorseGait((Flags >> 4) & 3));
}

void URidingMovement::PhysWalking(float Delta, int32 Iterations)
{
    // Rotate the control direction WITH the body inside each swept step. Absolute
    // world inputs (AI and probes) retain their heading throughout the move.
    const FVector Input = Acceleration;
    const int32 Steps = FMath::Clamp(FMath::CeilToInt(Delta * 240.f - 1.e-4f), 1, 120);
    const float Dt = Delta / Steps;
    for (int32 I = 0; I < Steps; ++I)
    {
        if (Steering && !Input.IsNearlyZero())
            Acceleration = FRotator(0, UpdatedComponent->GetComponentRotation().Yaw + Steering * 45., 0).Vector() * Input.Size();
        Super::PhysWalking(Dt, Iterations);
        if (!IsMovingOnGround())
        {
            StartNewPhysics((Steps - I - 1) * Dt, Iterations + 1);
            break;
        }
        Super::PhysicsRotation(Dt);
    }
    Acceleration = Input;
}

void URidingMovement::PhysicsRotation(float Delta)
{
    if (!IsMovingOnGround())
        Super::PhysicsRotation(Delta);
}

bool URidingMovement::MoveUpdatedComponentImpl(const FVector& Delta, const FQuat& Rotation, bool Sweep,
                                               FHitResult* Hit, ETeleportType Teleport)
{
    if (!Sweep || !UpdatedComponent || (Delta.IsNearlyZero() && Rotation.Equals(UpdatedComponent->GetComponentQuat())))
        return Super::MoveUpdatedComponentImpl(Delta, Rotation, Sweep, Hit, Teleport);

    // The capsule handles floor, stairs and jump clearance. Sweep the long torso
    // above the 60 cm rail, plus the shorter stance of the legs below it.
    const FQuat Current = UpdatedComponent->GetComponentQuat();
    FCollisionQueryParams Query(SCENE_QUERY_STAT(HorseBody), true, GetOwner());
    FCollisionResponseParams Response;
    Response.CollisionResponse.SetAllChannels(ECR_Ignore);
    Response.CollisionResponse.SetResponse(ECC_WorldStatic, ECR_Block);
    Response.CollisionResponse.SetResponse(ECC_WorldDynamic, ECR_Block);
    struct FBodyPart
    {
        FVector Offset;
        FCollisionShape Shape;
    };
    const FBodyPart Parts[] = {
        {{0, 0, 46}, FCollisionShape::MakeBox(FVector{156, 42, 66})},
        {{0, 0, -32}, FCollisionShape::MakeBox(FVector{85, 28, 10})}
    };
    // A square-ended proxy gains a few millimetres of reach as it begins
    // turning at a wall. Let the horse pivot back off the contact, otherwise
    // every subsequent steering request can be rejected at the same point.
    if (Delta.IsNearlyZero() && !Current.Equals(Rotation))
    {
        const double Arc = FMath::Min(4., Current.AngularDistance(Rotation) * 165.);
        for (const FBodyPart& Part : Parts)
        {
            const FVector Center = UpdatedComponent->GetComponentLocation() + Part.Offset;
            const auto& Shape = Part.Shape;
            FHitResult Contact;
            if (GetWorld()->SweepSingleByChannel(Contact, Center, Center, Rotation, ECC_Pawn, Shape, Query, Response)
                && Contact.bStartPenetrating && Contact.Normal.SizeSquared2D() > .5)
            {
                const FVector Retreat = Contact.Normal.GetSafeNormal2D() * FMath::Min(Arc, Contact.PenetrationDepth + .1);
                MoveUpdatedComponent(Retreat, Current, true);
            }
        }
    }
    double Fraction = 1;
    FQuat Facing = Rotation;
    for (const FBodyPart& Part : Parts)
    {
        const FVector Center = UpdatedComponent->GetComponentLocation() + Part.Offset;
        const auto& Shape = Part.Shape;
        if (!Rotation.Equals(Current) && GetWorld()->OverlapBlockingTestByChannel(
                Center, Rotation, ECC_Pawn, Shape, Query, Response))
            Facing = Current;
        if (Delta.SizeSquared2D() < UE_SMALL_NUMBER)
            continue;
        FHitResult Body;
        if (GetWorld()->SweepSingleByChannel(Body, Center, Center + Delta, Facing, ECC_Pawn, Shape, Query, Response)
            && Body.Normal.Z < GetWalkableFloorZ() && FVector::DotProduct(Body.Normal, Delta) < 0)
            Fraction = FMath::Min(Fraction, double(Body.Time));
    }
    return Super::MoveUpdatedComponentImpl(Delta * Fraction, Facing, Sweep, Hit, Teleport);
}
