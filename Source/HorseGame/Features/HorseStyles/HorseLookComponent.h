#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Features/HorseStyles/HorseLook.h"
#include "HorseLookComponent.generated.h"

class UHorseWardrobe;
class UMaterialInstanceDynamic;
class USkeletalMeshComponent;
class UTextRenderComponent;

// One per horse. The server owns the look; every client paints Naqeeb's coat and shows a name tag over
// other riders. The horse's UHorseWardrobe wears the outfit: accepting a look also sets its outfit.
// The owning player can preview a look, outfit included, on their own screen.
UCLASS()
class UHorseLookComponent : public UActorComponent
{
    GENERATED_BODY()
public:
    UHorseLookComponent();
    virtual void BeginPlay() override;
    virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;
    virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

    // What every rider sees. Only the server changes it.
    UPROPERTY(ReplicatedUsing = OnRep_Look)
    FHorseLook Look;

    // Owning client: ask the server to wear this. This peer shows it at once and keeps showing it
    // until the server agrees. A refusal reverts it and arrives as Refusal().
    void Request(const FHorseLook& Wanted);

    // This peer only: show a draft without telling anyone, as the Rebirth Office does while choosing.
    void Preview(const FHorseLook& Candidate);
    // Stop previewing: show a request still waiting for the server, or else the replicated look.
    void EndPreview();

    // What this peer means to show: the office draft, a pending request or the replicated look.
    const FHorseLook& Displayed() const { return bPreviewing ? Draft : bAwaiting ? Requested : Look; }

    // Shows this horse's own tag to its rider, for the office.
    void ShowOwnTag(bool bShow) { bOwnTag = bShow; }

    // The look currently painted on this peer, once Naqeeb's mesh exists.
    const FHorseLook& Shown() const { return Showing; }
    bool IsShowing(const FHorseLook& Wanted) const { return bPainted && Showing == Wanted; }
    FString TagText() const;
    bool IsTagVisible() const;
    // True once the coat wears this peer's paint rather than Naqeeb's imported material.
    bool IsCoatTinted() const;

    // The server's latest explanation for a refused look, and how many refusals have arrived.
    const FString& Refusal() const { return LastRefusal; }
    int32 RefusalCount() const { return Refusals; }

private:
    UFUNCTION(Server, Reliable)
    void ServerSetLook(const FHorseLook& Wanted);

    UFUNCTION(Client, Reliable)
    void ClientRefused(const FString& Why);

    UFUNCTION()
    void OnRep_Look();

    bool Paint(const FHorseLook& Next);
    // Shows the look's outfit on this peer until the replicated outfit should take over.
    void PreviewOutfit(const FHorseLook& Next);
    UHorseWardrobe* Wardrobe() const;
    void Tint(int32 Material, const FLinearColor& Color, bool bOriginal);
    void UpdateTags();

    UPROPERTY()
    TMap<int32, TObjectPtr<UMaterialInstanceDynamic>> Paints;

    UPROPERTY()
    TObjectPtr<UTextRenderComponent> NameTag;

    UPROPERTY()
    TObjectPtr<UTextRenderComponent> TitleTag;

    TWeakObjectPtr<USkeletalMeshComponent> Body;
    // Naqeeb's material slots: coat, points (mane, tail, lower legs), markings, muzzle.
    int32 Slots[4] = {INDEX_NONE, INDEX_NONE, INDEX_NONE, INDEX_NONE};
    FHorseLook Showing;
    FHorseLook Draft;
    FHorseLook Requested;
    FString TagName, TagTitle;
    bool bPainted = false;
    bool bDirty = true;
    bool bPreviewing = false;
    bool bAwaiting = false;
    // The look arrived. The wardrobe keeps previewing its outfit until that replicates too.
    bool bOutfitPending = false;
    float OutfitWait = 0;
    bool bOwnTag = false;
    bool bSentSaved = false;
    FString LastRefusal;
    int32 Refusals = 0;
};
