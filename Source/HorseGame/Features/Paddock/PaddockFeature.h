#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Engine/EngineTypes.h"
#include "Features/Paddock/Paddock.h"
#include "Foundation/PastureFeature.h"
#include "PaddockFeature.generated.h"

// The Unreal side of the Paddock. Paddock.h owns the layout and rules; this file builds the scene
// through MeadowReview and applies the rules on the server. See Tools/Paddock/README.md.
namespace PaddockArt
{
struct FOptions
{
    bool bBare = false; // -PaddockBare, every process: the ground only, for physics tests.
};
HORSEGAME_API FOptions FromCommandLine(const TCHAR* CommandLine);

// Features that build ground, biome or farm of their own, or the review of the same scene. The
// Paddock stays off beside them.
HORSEGAME_API TArray<FString> Conflicts(const TCHAR* CommandLine);

// A Paddock spot as a capsule-centre transform on the field's built surface.
HORSEGAME_API FTransform SpotTransform(int32 Spot);
} // namespace PaddockArt

class AHorseRunner;

// One per horse in the Paddock, added by the server. Every peer can read which start the horse
// holds; the server turns the owning rider to face where it put the horse.
UCLASS()
class HORSEGAME_API UPaddockRider : public UActorComponent
{
    GENERATED_BODY()
public:
    virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

    // The start this horse holds, or paddock::kNone when it stands on a return spot.
    UPROPERTY(Replicated)
    int32 Start = -1;

    UPaddockRider();
    virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

    // Owning client. Character corrections carry position but not facing, so a returned horse
    // would keep facing the way it was going on its rider's screen. The position correction can
    // arrive after this call and replay the old facing, so the facing holds until the horse
    // has stood at At for a moment.
    UFUNCTION(Client, Reliable)
    void ClientFace(FRotator NewFacing, FVector_NetQuantize At);

private:
    void Face();
    FRotator HeldFacing = FRotator::ZeroRotator;
    FVector Target = FVector::ZeroVector;
    float Waited = 0;
    float Held = 0;
};

// Opt-in: -PastureFeatures=Paddock,MeadowLight,MeadowBackdrop on the server and every client, on
// the default Entry map. Add -PaddockBare everywhere (and drop the light and backdrop) for the bare
// field. The server builds the review meadow into the built-in arena, places each joining horse on
// a free, unoccupied safe spot and returns any horse that gets past a wall or under the ground.
// Nothing here dresses a horse or takes input; later slices (#5-#7) attach their own features and
// ask the Paddock where horses may stand.
UCLASS()
class HORSEGAME_API UPaddockFeature : public UPastureFeature
{
    GENERATED_BODY()
public:
    virtual void OnWorldBeginPlay(UWorld& World) override;
    virtual void HorseReady(AHorseRunner& Horse) override;
    virtual void Deinitialize() override;

    // The Paddock running in this world, or null when it is not listed or stayed off.
    static UPaddockFeature* Find(const UWorld* World);

    bool IsActive() const { return bActive; }
    bool IsEnabledByDefault() const { return bEnabledByDefault; }
    const PaddockArt::FOptions& Options() const { return Flags; }

    // Server only. Puts the horse on a safe spot (its own start if clear, else the first free,
    // unoccupied one), stopped and facing the cart. Returns the spot, or paddock::kNone on a client.
    // Get-free, reset and recovery slices call this instead of picking positions themselves.
    int32 ReturnHorse(AHorseRunner& Horse, const TCHAR* Why);

    // Server only. The start the horse holds, or paddock::kNone.
    int32 StartOf(const AHorseRunner& Horse) const;

    // Server only. How many times a horse has been returned by the limits since the session began.
    int32 Returns() const { return ReturnCount; }

private:
    void CheckLimits();
    int32 Place(AHorseRunner& Horse, int32 Own);

    // Server: the start each horse holds. A rider who leaves frees it.
    TMap<TWeakObjectPtr<AHorseRunner>, int32> Starts;
    FTimerHandle LimitTimer;
    PaddockArt::FOptions Flags;
    int32 ReturnCount = 0;
    bool bActive = false;
    bool bChecked = false;
};
