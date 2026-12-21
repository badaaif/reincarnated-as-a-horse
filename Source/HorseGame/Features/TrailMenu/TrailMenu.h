#pragma once
#include "Foundation/PastureFeature.h"
#include "TrailMenu.generated.h"

class STrailMenu;
UCLASS()
class UTrailMenuFeature : public UPastureFeature
{
    GENERATED_BODY()
  public:
    UTrailMenuFeature();
    void OnWorldBeginPlay(UWorld &World) override;
    void Deinitialize() override;
    void Ride();

    // Rebirth Office hooks. Each works only while the HorseStyles feature is enabled.
    bool CanReincarnate() const;
    // Runs Then at once for a player with a saved look. Otherwise opens the office first and runs
    // Then only if they stamp a look. Backing out returns to the menu.
    void FirstLook(TFunction<void()> Then);
    // Opens the office from the menu. Afterwards, returns to the menu or resumes riding.
    void Reincarnate(bool bBackToMenu);

  private:
    void Attach();
    void RunJoinProbe();
    void Open();
    bool Restyle(TFunction<void(bool bStamped)> Done);
    void ShowMenu();
    TSharedPtr<STrailMenu> Menu;
    TWeakObjectPtr<APlayerController> Player;
    TWeakObjectPtr<AActor> TitleCamera;
    FTimerHandle Retry;
};
