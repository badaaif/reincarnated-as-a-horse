#pragma once

#include "CoreMinimal.h"
#include "Features/HorseStyles/HorseLook.h"
#include "Widgets/SLeafWidget.h"

struct FStandaloneCompositeFont;
class UHorseLookComponent;
class UHorseStylesFeature;

// Form H-1, the Rebirth Office: a left-hand form over a slowly orbiting view of the horse.
// Up and Down choose a line, Left and Right change it, typing fills in the name, R surprises,
// Escape backs out without changing anything and STAMP & RIDE sends the look to the server.
class SRebirthOffice final : public SLeafWidget
{
  public:
    enum ERow : uint8
    {
        PastLife,
        Name,
        Model,
        Coat,
        Mane,
        Markings,
        Head,
        Face,
        Neck,
        Back,
        Surprise,
        Stamp,
        Count
    };

    SLATE_BEGIN_ARGS(SRebirthOffice)
    {
    }
    SLATE_END_ARGS()

    void Construct(const FArguments&, UHorseStylesFeature* Owner, UHorseLookComponent* Horse, bool bFirstVisit);

    // The same actions the keys and mouse use, for reviews and probes.
    void Select(ERow Row);
    void Change(int32 Delta);
    void SurpriseMe();
    void StampIt();
    void Cancel();
    const FHorseLook& Current() const { return Draft; }
    bool IsStamping() const { return StampTime >= 0; }

    virtual bool SupportsKeyboardFocus() const override { return true; }
    virtual FVector2D ComputeDesiredSize(float) const override { return FVector2D(1600, 900); }
    virtual FReply OnKeyDown(const FGeometry& Geometry, const FKeyEvent& Event) override;
    virtual FReply OnKeyChar(const FGeometry& Geometry, const FCharacterEvent& Event) override;
    virtual FReply OnMouseButtonDown(const FGeometry& Geometry, const FPointerEvent& Event) override;
    virtual FReply OnMouseButtonUp(const FGeometry& Geometry, const FPointerEvent& Event) override;
    virtual FReply OnMouseMove(const FGeometry& Geometry, const FPointerEvent& Event) override;
    virtual FReply OnMouseWheel(const FGeometry& Geometry, const FPointerEvent& Event) override;
    virtual int32 OnPaint(const FPaintArgs& Args, const FGeometry& Geometry, const FSlateRect& Culling,
                          FSlateWindowElementList& Out, int32 Layer, const FWidgetStyle& Style,
                          bool bParentEnabled) const override;

  private:
    EActiveTimerReturnType Animate(double Now, float DeltaTime);
    void Show();
    void Say(const FString& Line);
    FString Value(ERow Row) const;
    TOptional<FLinearColor> Swatch(ERow Row) const;
    float Scale(const FGeometry& Geometry) const;
    int32 Hit(const FGeometry& Geometry, const FPointerEvent& Event) const;

    TWeakObjectPtr<UHorseStylesFeature> Feature;
    TWeakObjectPtr<UHorseLookComponent> Horse;
    TSharedPtr<FStandaloneCompositeFont> Font;
    FHorseLook Draft;
    FRandomStream Dice;
    FString Quip;
    ERow Selected = PastLife;
    bool bFirst = false;
    bool bDragging = false;
    bool bTyped = false;
    int32 Suggestion = INDEX_NONE;
    int32 SeenRefusals = 0;
    float Turn = 0;
    float Clock = 0;
    float StampTime = -1;
};
