#pragma once

#include "Features/HorseStyles/HorseLook.h"
#include "Foundation/PastureProbe.h"
#include "HorseStyles.generated.h"

class ACameraActor;
class APlayerController;
class SRebirthOffice;
class UHorseLookComponent;
class UMaterialInterface;
class USkeletalMesh;
class USkeletalMeshComponent;

// Dresses every horse and opens the Rebirth Office, where a player chooses a past life, name, coat,
// mane, markings and outfit before riding. On by default: a horse that never visits the office or
// presses H, J, K or L looks exactly like Naqeeb.
UCLASS()
class UHorseStylesFeature : public UPastureFeature
{
    GENERATED_BODY()
public:
    UHorseStylesFeature();
    virtual void Initialize(FSubsystemCollectionBase& Collection) override;
    virtual void Deinitialize() override;
    virtual void HorseReady(AHorseRunner& Horse) override;

    // The wardrobe's twelve styles, in outfit bit order. Null entries were not imported.
    UPROPERTY()
    TArray<TObjectPtr<USkeletalMesh>> Models;

    static constexpr int32 StyleCount = 12;
    // The mesh name of an outfit bit, such as "Crown" for bit 0.
    static const TCHAR* StyleName(int32 Bit);

    static UHorseLookComponent* LookOf(const AActor* Horse);

    // True once this machine has stamped a look in the office.
    static bool HasSavedLook();

    // Opens the office for the player's horse. Done runs after the office closes, with true when the
    // player stamped a new look and false when they backed out. Returns false, without calling Done,
    // when there is no horse to dress yet.
    bool OpenOffice(APlayerController& Player, TFunction<void(bool bStamped)> Done);
    bool IsOfficeOpen() const { return Office.IsValid(); }
    // The open office, for scripted reviews.
    TSharedPtr<SRebirthOffice> GetOffice() const { return Office; }

    // Paint for coats, manes and markings, from Tools/HorseStyles/import_styles.py. Null until imported.
    UMaterialInterface* CoatMaterial();

private:
    friend class SRebirthOffice;
    void Frame(float DeltaTime, float Turn);
    void CloseOffice(bool bStamp, const FHorseLook& Draft);

    UPROPERTY()
    TObjectPtr<UMaterialInterface> Coat;

    UPROPERTY()
    TObjectPtr<ACameraActor> OfficeCamera;

    TSharedPtr<SRebirthOffice> Office;
    TWeakObjectPtr<APlayerController> Visitor;
    TWeakObjectPtr<AActor> PreviousView;
    TFunction<void(bool)> OnClosed;
    bool bLoadedCoat = false;
    float Orbit = 0;
    float OfficeTime = 0;
};

UCLASS()
class UHorseWardrobe : public UActorComponent
{
    GENERATED_BODY()
public:
    UHorseWardrobe();
    virtual void TickComponent(float Delta, ELevelTick Type, FActorComponentTickFunction* Tick) override;
    UFUNCTION(Server, Reliable)
    void ServerCycle(uint8 Slot);
    UFUNCTION(Client, Reliable)
    void ClientInvalidSlot();

    UPROPERTY(Replicated)
    uint16 Outfit = 0;
    bool bRejected = false;
    bool Wearing(uint16 Expected) const;

    // This peer only: show another outfit until EndPreview, as the Rebirth Office does while choosing.
    void Preview(uint16 Wanted);
    void EndPreview();
    // The outfit on screen: a preview, or else the replicated outfit.
    uint16 ShownOutfit() const { return bPreviewing ? PreviewOutfit : Outfit; }

private:
    UPROPERTY()
    TArray<TObjectPtr<USkeletalMeshComponent>> Pieces;
    uint16 Displayed = 0;
    uint16 PreviewOutfit = 0;
    bool bPreviewing = false;
};

UCLASS()
class UHorseStylesProbe : public UPastureProbe
{
    GENERATED_BODY()
    virtual void Drive(AHorseRunner& Self, float Delta) override;
    virtual void Watch(AHorseRunner& Peer, float Delta) override;
    bool bSent = false;
};

UCLASS()
class UHorseStylesProbeFeature : public UPastureProbeFeature
{
    GENERATED_BODY()
public:
    UHorseStylesProbeFeature() { ProbeClass = UHorseStylesProbe::StaticClass(); }
};
