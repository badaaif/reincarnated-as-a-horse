#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Features/MeadowReview/MeadowReview.h"
#include "Foundation/PastureFeature.h"
#include "MeadowReviewFeature.generated.h"

// The Unreal side of MeadowReview. MeadowReview.h owns every number; this file only hands them to
// the slices that already draw them. See Tools/MeadowReview/README.md for commands.
namespace MeadowReviewArt
{
struct FOptions
{
    bool bStage = false;   // -MeadowReviewStage, server: place the lineup and dress it. Nothing is saved.
    bool bCapture = false; // -MeadowReviewCapture, client: the capture framing on the local horse's camera.
    bool bLate = false;    // -MeadowReviewLate, client: MeadowReviewProbe checks a rejoin instead of riding.
    bool bBare = false;    // -MeadowReviewBare, every process: the bare field only, for the profile comparison.
};
HORSEGAME_API FOptions FromCommandLine(const TCHAR* CommandLine);

// Features that spawn the actors MeadowReview spawns itself. The review refuses to run beside them.
HORSEGAME_API TArray<FString> Conflicts(const TCHAR* CommandLine);

// BiomeRecipes' definition of review::recipe(): the preset by index, no blend and no fixture
// sightline; the clearings travel separately through ABiomeRecipes::ConfigureOverrides.
HORSEGAME_API uint8 BiomePresetIndex();

// Where the n-th horse of the review stands: a start, or a lineup pose when staging. Z is the
// capsule centre on the field's built surface.
HORSEGAME_API FTransform SlotTransform(int32 Slot, bool bStage);
} // namespace MeadowReviewArt

// Opt-in: -PastureFeatures=MeadowReview,MeadowLight,MeadowBackdrop,HorseStyles on the server and
// every client. The server spawns the generation field with review::field(), the biome with
// review::recipe() and the farm at review::farmPlace(). Do not list GenerationField, BiomeRecipes
// or MeadowFarm as well; MeadowReview logs an error and stays off if they are.
UCLASS()
class UMeadowReviewFeature : public UPastureFeature
{
    GENERATED_BODY()
public:
    virtual void OnWorldBeginPlay(UWorld& World) override;
    virtual void HorseReady(AHorseRunner& Horse) override;

    bool IsActive() const { return bActive; }
    const MeadowReviewArt::FOptions& Options() const { return Flags; }

private:
    // Server: the slot each horse took, so a rejoin takes the slot its predecessor left.
    int32 ClaimSlot(AHorseRunner& Horse);

    TMap<TWeakObjectPtr<AHorseRunner>, int32> Slots;
    MeadowReviewArt::FOptions Flags;
    bool bActive = false;
    bool bChecked = false;
};

// Server, staging only: waits for HorseStyles' wardrobe on one horse and puts the lineup outfit on
// it once. The outfit replicates like any other; nothing reads or writes a save.
UCLASS()
class UMeadowReviewDresser : public UActorComponent
{
    GENERATED_BODY()
public:
    UMeadowReviewDresser();
    virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

    uint16 Outfit = 0;

private:
    float Waited = 0;
};

// Client, -MeadowReviewCapture only: moves the local horse's boom to the capture framing once,
// after Ride Naqeeb has set up its chase camera. Shared camera defaults never change.
UCLASS()
class UMeadowReviewCamera : public UActorComponent
{
    GENERATED_BODY()
public:
    UMeadowReviewCamera();
    virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

private:
    float Waited = 0;
};
