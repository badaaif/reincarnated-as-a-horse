#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Info.h"
#include "TrailField.generated.h"

class APlayerState;

// One per shared field, spawned by the server. Tells every rider the field's name, who hosts it, who
// was sent home and whether the host is closing it, so each exit can name its reason.
UCLASS(NotPlaceable)
class ATrailField : public AInfo
{
    GENERATED_BODY()
public:
    ATrailField();
    virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

    static ATrailField* Find(const UWorld* World);

    UPROPERTY(Replicated)
    FString FieldName;

    // The hosting rider's PlayerId. None on a dedicated server.
    UPROPERTY(Replicated)
    int32 HostId = INDEX_NONE;

    // PlayerIds the host sent home.
    UPROPERTY(Replicated)
    TArray<int32> SentHome;

    UPROPERTY(Replicated)
    bool bClosing = false;

    // Server only. Marks the rider as sent home, gives the mark a moment to reach everyone, then kicks
    // them through the game session.
    void SendHome(APlayerState* Rider);
    // Server only. Tells everyone the host is closing the field, then runs Then.
    void Close(TFunction<void()> Then);
};

namespace TrailMenu
{
struct FRider
{
    TWeakObjectPtr<APlayerState> State;
    int32 Id = INDEX_NONE;
    FString Name;
    FString Title; // past life, empty for none
    FLinearColor Coat = FLinearColor(.34f, .13f, .05f);
    int32 Ping = 0;
    bool bYou = false;
    bool bHost = false;
    bool bArrived = false; // the horse is in the field
};
// Everyone in the field, host first, then by arrival.
TArray<FRider> Herd(const UWorld& World);

// Turns changes in the herd into short notices: arrivals, departures and riders sent home.
class FHerdWatch
{
  public:
    void Update(const UWorld& World, TArray<FString>& Notices);
    int32 Count() const { return Known.Num(); }

  private:
    TMap<int32, FString> Known;
    bool bPrimed = false;
};
} // namespace TrailMenu
