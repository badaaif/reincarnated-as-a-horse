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

  private:
    void Attach();
    void RunJoinProbe();
    void Open();
    TSharedPtr<STrailMenu> Menu;
    TWeakObjectPtr<APlayerController> Player;
    TWeakObjectPtr<AActor> TitleCamera;
    FTimerHandle Retry;
};
