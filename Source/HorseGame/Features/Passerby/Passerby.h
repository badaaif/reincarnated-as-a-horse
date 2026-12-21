#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Features/Passerby/Kick.h"
#include "Features/Passerby/Respect.h"
#include "Foundation/PastureFeature.h"
#include "GameFramework/Actor.h"
#include "Passerby.generated.h"

class UNaqeebMesh;
class UProceduralMeshComponent;
class USkeletalMesh;
class UTextRenderComponent;

// passerby::State on the wire. Every peer works out the rest from this and the server's clock.
USTRUCT()
struct FPasserbyNews
{
    GENERATED_BODY()

    UPROPERTY()
    uint8 Mode = 0;

    UPROPERTY()
    double Since = 0;

    UPROPERTY()
    double Along = 0;

    UPROPERTY()
    int32 Way = 1;

    UPROPERTY()
    FVector From = FVector::ZeroVector;

    UPROPERTY()
    FVector To = FVector::ZeroVector;

    UPROPERTY()
    int32 Respect = 0;

    UPROPERTY()
    int32 Lessons = 0;

    UPROPERTY()
    TObjectPtr<AHorseRunner> Horse;
};

// A tourist who strolls beside the trail. The server spawns one and decides who gets a kick, a bow
// or a pat. Horses pass straight through, so the tourist can never block or trap a rider.
UCLASS()
class HORSEGAME_API APasserby : public AActor
{
    GENERATED_BODY()
public:
    APasserby();
    virtual void BeginPlay() override;
    virtual void Tick(float DeltaSeconds) override;
    virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

    // The walk on a map. Unset where no route has been checked for level, clear ground.
    static TOptional<passerby::Route> RouteOn(const FString& MapName);
    static APasserby* Find(const UWorld* World);

    // The latest news on this machine.
    passerby::State GetState() const;
    const AHorseRunner* GetHorse() const { return News.Horse; }

    // Height of the hips above the ground as drawn on this client.
    double GetHipHeight() const { return HipHeight; }

    static double ServerNow(const UWorld& World);

    // Turns a caption towards this client's camera. False when there is nobody to read it.
    static bool ShowLine(UTextRenderComponent& Text, const char* Line);
    static UTextRenderComponent* MakeLine(AActor& Owner, float Size, const FColor& Colour);

private:
    void Decide(double Now, const std::vector<passerby::Horse>& Horses);
    void Build();
    void Draw(double Now, const std::vector<passerby::Horse>& Horses);

    UPROPERTY(Replicated)
    FPasserbyNews News;

    UPROPERTY()
    TArray<TObjectPtr<UProceduralMeshComponent>> Parts; // one for each passerby::Part

    UPROPERTY()
    TObjectPtr<UTextRenderComponent> Caption;

    passerby::Route Route;
    passerby::Manners Manners; // server
    passerby::Footing Footing;
    double HipHeight = 0;
};

USTRUCT()
struct FHorseKick
{
    GENERATED_BODY()

    UPROPERTY()
    double At = -1; // server time, or negative before the first kick

    UPROPERTY()
    float Yaw = 0; // degrees about Z in the Naqeeb mesh's component space, from straight behind
};

// Gives a horse its kick, its say and its pleasure at a pat. It only moves bones. The rider keeps
// full control, at full speed, throughout.
UCLASS()
class HORSEGAME_API UHorsePride : public UActorComponent
{
    GENERATED_BODY()
public:
    UHorsePride();
    virtual void TickComponent(float Delta, ELevelTick Type, FActorComponentTickFunction* Tick) override;
    virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

    // Server only.
    void Kick(double At, double Yaw);
    double GetKickedAt() const { return Kicked.At; }

private:
    UPROPERTY(Replicated)
    FHorseKick Kicked;

    UPROPERTY()
    TObjectPtr<UNaqeebMesh> Naqeeb;

    UPROPERTY()
    TObjectPtr<USkeletalMesh> Model; // the one that Kicker was set up for

    UPROPERTY()
    TObjectPtr<UTextRenderComponent> Caption;

    passerby::Kicker Kicker;
    float Petted = 0; // eases the pleasure in and out
};

// Opt-in: -PastureFeatures=Passerby on the server and every client.
UCLASS()
class HORSEGAME_API UPasserbyFeature : public UPastureFeature
{
    GENERATED_BODY()
public:
    virtual void OnWorldBeginPlay(UWorld& World) override;
    virtual void HorseReady(AHorseRunner& Horse) override;
};
