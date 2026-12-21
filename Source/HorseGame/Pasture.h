#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/GameStateBase.h"
#include "Pasture.generated.h"

class USpringArmComponent;
class UStaticMeshComponent;

UCLASS()
class APastureState : public AGameStateBase
{
    GENERATED_BODY()
public:
    APastureState();
    virtual void BeginPlay() override;

    // The built-in arena belongs to the default Entry map. Other levels bring their own ground.
    static bool UsesBuiltInArena(const FString& MapName);
};

UCLASS()
class APastureMode : public AGameModeBase
{
    GENERATED_BODY()
public:
    APastureMode();
    virtual void InitGame(const FString& MapName, const FString& Options, FString& Error) override;
};

UENUM(BlueprintType)
enum class EHorseGait : uint8 { Walk, Trot, Canter, Gallop };

struct FRidingJumpBuffer
{
    float Remaining = 0;
    bool Consume(bool Pressed, bool Grounded, float Dt)
    {
        if (Pressed)
            Remaining = .15f;
        else if (!Grounded)
            Remaining = FMath::Max(0.f, Remaining - Dt);
        if (!Grounded || Remaining <= 0)
            return false;
        Remaining = 0;
        return true;
    }
};

UCLASS()
class HORSEGAME_API AHorseRunner : public ACharacter
{
    GENERATED_BODY()
public:
    AHorseRunner(const FObjectInitializer& Initializer);
    virtual void BeginPlay() override;
    virtual void Tick(float DeltaSeconds) override;
    virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

    UPROPERTY(ReplicatedUsing=ApplyGait, BlueprintReadOnly)
    EHorseGait Gait = EHorseGait::Walk;

    // Asks the server for a gait, as the 1-4 keys do. Call on the owning client.
    void RequestGait(EHorseGait Requested);

    // Maximum ground speed of a gait in Unreal units per second.
    static float GaitSpeed(EHorseGait Gait);

    // Visual integration points for Ride Naqeeb. Gameplay never reads these.
    USpringArmComponent* GetBoom() const { return Boom; }
    UStaticMeshComponent* GetPlaceholder() const { return Placeholder; }

private:
    FRidingJumpBuffer JumpBuffer;
    bool bReleaseBufferedJump = false;

    UFUNCTION()
    void ApplyGait();

    UPROPERTY()
    TObjectPtr<USpringArmComponent> Boom;

    UPROPERTY()
    TObjectPtr<UStaticMeshComponent> Placeholder;
};
