#pragma once

#include "GameFramework/CharacterMovementComponent.h"
#include "RidingMovement.generated.h"

// Relative steering and gait are inputs to each predicted move, including server replay.
UCLASS()
class URidingMovement : public UCharacterMovementComponent
{
    GENERATED_BODY()
public:
    URidingMovement();
    int8 Steering = 0;
    virtual FNetworkPredictionData_Client* GetPredictionData_Client() const override;
    virtual void UpdateFromCompressedFlags(uint8 Flags) override;
    virtual void PhysWalking(float Delta, int32 Iterations) override;
    virtual void PhysicsRotation(float Delta) override;
    virtual bool MoveUpdatedComponentImpl(const FVector& Delta, const FQuat& Rotation, bool Sweep,
                                          FHitResult* Hit, ETeleportType Teleport) override;
};
