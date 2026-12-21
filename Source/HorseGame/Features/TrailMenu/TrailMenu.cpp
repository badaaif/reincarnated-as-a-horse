#include "Features/TrailMenu/TrailMenu.h"
#include "Camera/CameraActor.h"
#include "Features/RideNaqeeb/RidingFeel.h"
#include "Camera/CameraComponent.h"
#include "Components/InputComponent.h"
#include "Engine/GameViewportClient.h"
#include "Engine/Engine.h"
#include "Misc/AutomationTest.h"
#include "Engine/World.h"
#include "Features/HorseStyles/HorseStyles.h"
#include "Features/HorseStyles/RebirthOffice.h"
#include "Features/OnlinePlay/OnlinePlay.h"
#include "Fonts/CompositeFont.h"
#include "Framework/Application/SlateApplication.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerState.h"
#include "GameFramework/GameUserSettings.h"
#include "HAL/PlatformApplicationMisc.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Rendering/DrawElements.h"
#include "TimerManager.h"
#include "UnrealClient.h"
#include "Widgets/SLeafWidget.h"

namespace TrailMenu
{
enum class EPage
{
    Title,
    Session,
    Join,
    Host,
    Friends,
    Settings,
    Controls
};
const FLinearColor Lime(.63f, 1.f, .003f);
constexpr float Start = 314, Step = 88, Width = 425;
const TCHAR *Map = TEXT("/Game/Features/PineValley/PineTrail");

// A friend's ride code, or a trusted server's IPv4 address with an optional port.
bool ValidAddress(const FString &Address)
{
    if (OnlinePlay::IsCode(Address))
        return true;
    FString Host = Address, Port;
    if (Address.Contains(TEXT(":")))
    {
        Address.Split(TEXT(":"), &Host, &Port);
        if (Port.IsEmpty() || Port.Len() > 5 || !Port.IsNumeric() || FCString::Atoi(*Port) < 1 ||
            FCString::Atoi(*Port) > 65535)
            return false;
    }
    for (TCHAR C : Host)
        if (!FChar::IsDigit(C) && C != '.')
            return false;
    TArray<FString> Parts;
    Host.ParseIntoArray(Parts, TEXT("."), false);
    if (Parts.Num() != 4)
        return false;
    for (const auto &Part : Parts)
        if (Part.IsEmpty() || Part.Len() > 3 || FCString::Atoi(*Part) > 255)
            return false;
    for (TCHAR C : Port)
        if (!FChar::IsDigit(C))
            return false;
    return true;
}
UOnlinePlaySubsystem *Online(const APlayerController *PC)
{
    const UGameInstance *Game = PC ? PC->GetGameInstance() : nullptr;
    return Game ? Game->GetSubsystem<UOnlinePlaySubsystem>() : nullptr;
}
} // namespace TrailMenu

class STrailMenu final : public SLeafWidget
{
    using EPage = TrailMenu::EPage;

  public:
    SLATE_BEGIN_ARGS(STrailMenu)
    {
    }
    SLATE_END_ARGS()
    void Construct(const FArguments &, UTrailMenuFeature *Owner, APlayerController *PC, bool Title)
    {
        Feature = Owner;
        Player = PC;
        // The viewport survives client travel and may still be in the title screen input mode.
        PC->SetShowMouseCursor(false);
        PC->SetInputMode(FInputModeGameOnly());
        Root = Title ? EPage::Title : EPage::Session;
        Font = MakeShared<FStandaloneCompositeFont>(NAME_None,
                                                    FPaths::ProjectContentDir() / TEXT("Features/TrailMenu/Anton.ttf"),
                                                    EFontHinting::Default, EFontLoadingPolicy::LazyLoad);
        Show(Root);
        if (auto *Online = TrailMenu::Online(PC))
        {
            // A ride that failed or ended brings the player back here with the reason.
            if (Title && Online->GetStatus() == OnlinePlay::EStatus::Failed)
                Show(Online->IsHostAttempt() ? EPage::Host : EPage::Join);
            // A host arrives on the trail with the code to share.
            else if (!Title && Online->IsHosting())
                Show(EPage::Host);
        }
    }
    void ConnectionFailed()
    {
        Show(EPage::Join);
        // A code join shows its own status; an IP join gets the address hint.
        auto *Online = TrailMenu::Online(Player.Get());
        if (!Online || Online->GetStatus() == OnlinePlay::EStatus::Idle)
            Message = TEXT("COULD NOT JOIN. CHECK ADDRESS AND SERVER.");
    }
    bool SupportsKeyboardFocus() const override
    {
        return true;
    }
    FVector2D ComputeDesiredSize(float) const override
    {
        return FVector2D(1600, 900);
    }
    bool RejectedAddress() const
    {
        return Page == EPage::Join && !Message.IsEmpty() && Address.IsEmpty();
    }
    bool IsTitle() const
    {
        return Root == EPage::Title;
    }
    void Show(EPage Next)
    {
        Page = Next;
        Selected = 0;
        Message.Empty();
        switch (Page)
        {
        case EPage::Title:
            Rows = {TEXT("PLAY"), TEXT("HOST"), TEXT("JOIN FRIENDS"), TEXT("SETTINGS"), TEXT("QUIT")};
            break;
        case EPage::Session:
            Rows = {TEXT("RESUME"), TEXT("FRIENDS"), TEXT("SETTINGS"), TEXT("CONTROLS"), TEXT("LEAVE GAME")};
            break;
        case EPage::Join:
            Rows = {TEXT(""), TEXT("CONNECT"), TEXT("BACK")};
            break;
        case EPage::Host:
            if (Hosting())
                Rows = {TEXT("RIDE"), TEXT("LEAVE")};
            else
                Rows = {TEXT("BACK")};
            break;
        case EPage::Friends:
        case EPage::Controls:
            Rows = {TEXT("BACK")};
            break;
        case EPage::Settings:
            Rows = {TEXT(""), TEXT(""), TEXT(""), TEXT("BACK")};
            break;
        }
        if ((Page == EPage::Title || Page == EPage::Session) && Feature.IsValid() && Feature->CanReincarnate())
            Rows.Insert(FString(TEXT("REINCARNATE")), Rows.IndexOfByKey(FString(TEXT("SETTINGS"))));
        Invalidate(EInvalidateWidgetReason::Paint);
    }
    // An online host with a code to share, as opposed to one still signing in.
    bool Hosting() const
    {
        const auto *Online = TrailMenu::Online(Player.Get());
        return Online && Online->IsHosting();
    }
    void Back()
    {
        // Backing out of the title's host page abandons a ride that is still opening.
        if (Page == EPage::Host && IsTitle())
            if (auto *Online = TrailMenu::Online(Player.Get()))
                Online->Leave();
        if (Page != Root)
            Show(Root);
        else if (!IsTitle())
            Feature->Ride();
    }
    void Activate()
    {
        if (!Player.IsValid() || !Feature.IsValid())
            return;
        switch (Page)
        {
        case EPage::Title:
        case EPage::Session:
        {
            const FString Row = Rows[Selected];
            if (Row == TEXT("PLAY"))
                Feature->FirstLook([Owner = Feature]() {
                    if (Owner.IsValid())
                        Owner->Ride();
                });
            else if (Row == TEXT("RESUME"))
                Feature->Ride();
            else if (Row == TEXT("HOST"))
                // A first-time rider fills in the Rebirth Office before friends arrive.
                Feature->FirstLook([Weak = TWeakPtr<STrailMenu>(SharedThis(this))]() {
                    if (const TSharedPtr<STrailMenu> Self = Weak.Pin(); Self && Self->Player.IsValid())
                    {
                        Self->Show(EPage::Host);
                        if (auto *Online = TrailMenu::Online(Self->Player.Get()))
                            Online->Host();
                    }
                });
            else if (Row == TEXT("JOIN FRIENDS"))
                Show(EPage::Join);
            else if (Row == TEXT("FRIENDS"))
                Show(Hosting() ? EPage::Host : EPage::Friends);
            else if (Row == TEXT("REINCARNATE"))
                Feature->Reincarnate(IsTitle());
            else if (Row == TEXT("SETTINGS"))
                Show(EPage::Settings);
            else if (Row == TEXT("CONTROLS"))
                Show(EPage::Controls);
            else if (Row == TEXT("QUIT"))
                UKismetSystemLibrary::QuitGame(Player.Get(), Player.Get(), EQuitPreference::Quit, false);
            else if (Row == TEXT("LEAVE GAME"))
                LeaveGame();
            break;
        }
        case EPage::Host:
            if (Rows[Selected] == TEXT("RIDE"))
                Feature->Ride();
            else if (Rows[Selected] == TEXT("LEAVE"))
                LeaveGame();
            else
                Back();
            break;
        case EPage::Settings:
            if (Selected == 2)
            {
                GConfig->SetBool(TEXT("Riding"), TEXT("ReducedMotion"), !Riding::ReducedMotion(), GGameUserSettingsIni);
                GConfig->Flush(false, GGameUserSettingsIni);
                break;
            }
            if (Selected == 3)
            {
                Back();
                break;
            }
            if (auto *Settings = UGameUserSettings::GetGameUserSettings())
            {
                if (Selected == 0)
                    Settings->SetVSyncEnabled(!Settings->IsVSyncEnabled());
                else
                    Settings->SetShadowQuality((Settings->GetShadowQuality() + 1) % 5);
                Settings->ApplyNonResolutionSettings();
                Settings->SaveSettings();
            }
            break;
        case EPage::Join:
            if (Selected == 2)
                Back();
            else if (!TrailMenu::ValidAddress(Address))
                Message = TEXT("ENTER A 6-CHARACTER RIDE CODE OR AN IPV4 ADDRESS");
            else
            {
                // A first-time rider fills in the Rebirth Office before meeting friends.
                Feature->FirstLook([Weak = TWeakPtr<STrailMenu>(SharedThis(this))]() {
                    if (const TSharedPtr<STrailMenu> Self = Weak.Pin(); Self && Self->Player.IsValid())
                    {
                        auto *Online = TrailMenu::Online(Self->Player.Get());
                        if (OnlinePlay::IsCode(Self->Address) && Online)
                        {
                            Self->Message.Empty();
                            Online->Join(Self->Address);
                            return;
                        }
                        if (Online)
                            Online->Leave();
                        Self->Message = TEXT("CONNECTING…");
                        Self->Player->ClientTravel(Self->Address, TRAVEL_Absolute);
                    }
                });
            }
            break;
        default:
            Back();
            break;
        }
    }
    FReply OnKeyDown(const FGeometry &, const FKeyEvent &Event) override
    {
        const auto Key = Event.GetKey();
        if (Key == EKeys::Escape)
            Back();
        else if (Key == EKeys::Up || Key == EKeys::Down)
            Selected = (Selected + (Key == EKeys::Down ? 1 : Rows.Num() - 1)) % Rows.Num();
        else if (Key == EKeys::Enter && !Event.IsRepeat())
            Activate();
        else if (Page == EPage::Join && Selected == 0)
        {
            if (Key == EKeys::BackSpace && !Address.IsEmpty())
                Address.LeftChopInline(1);
            if (Key == EKeys::Delete)
                Address.Empty();
            if (Key == EKeys::V && Event.IsControlDown())
            {
                FString Paste;
                FPlatformApplicationMisc::ClipboardPaste(Paste);
                Paste.TrimStartAndEndInline();
                Address = (OnlinePlay::IsCode(OnlinePlay::NormalizeCode(Paste)) ? OnlinePlay::NormalizeCode(Paste)
                                                                                 : Paste.ToUpper())
                              .Left(21);
            }
        }
        return FReply::Handled();
    }
    FReply OnKeyChar(const FGeometry &, const FCharacterEvent &Event) override
    {
        // Digits, dots and a colon for an address; letters for a ride code, shown as typed capitals.
        const TCHAR C = FChar::ToUpper(Event.GetCharacter());
        if (Page == EPage::Join && Selected == 0 && Address.Len() < 21 &&
            (FChar::IsDigit(C) || (C >= 'A' && C <= 'Z') || C == '.' || C == ':'))
        {
            Message.Empty();
            if (auto *Online = TrailMenu::Online(Player.Get()); Online && !Online->IsBusy())
                Online->Leave();
            Address.AppendChar(C);
        }
        return FReply::Handled();
    }
    float Scale(const FGeometry &G) const
    {
        return FMath::Min(G.GetLocalSize().X / 1250.f, G.GetLocalSize().Y / 900.f);
    }
    float FirstRow() const
    {
        if (Page == EPage::Controls || Page == EPage::Friends)
            return 705;
        if (Page == EPage::Host)
            return 490;
        // Six session rows need the room under the heading.
        if (Page == EPage::Session && Rows.Num() > 5)
            return 250;
        // Six title rows (with Reincarnate) start higher to stay clear of the bottom edge.
        if (Page == EPage::Title)
            return Rows.Num() > 5 ? 330 : 345;
        return TrailMenu::Start;
    }
    int Hit(const FGeometry &G, const FPointerEvent &E) const
    {
        const auto P = G.AbsoluteToLocal(E.GetScreenSpacePosition()) / Scale(G);
        float Y = P.Y - FirstRow();
        int I = FMath::FloorToInt(Y / TrailMenu::Step);
        return P.X >= 48 && P.X < 48 + TrailMenu::Width && Rows.IsValidIndex(I) && Y - I * TrailMenu::Step < 76 ? I
                                                                                                                : INDEX_NONE;
    }
    FReply OnMouseMove(const FGeometry &G, const FPointerEvent &E) override
    {
        int I = Hit(G, E);
        if (I != INDEX_NONE && !E.GetCursorDelta().IsNearlyZero())
            Selected = I;
        return FReply::Handled();
    }
    FReply OnMouseButtonDown(const FGeometry &G, const FPointerEvent &E) override
    {
        int I = Hit(G, E);
        if (I != INDEX_NONE && E.GetEffectingButton() == EKeys::LeftMouseButton)
        {
            Selected = I;
            if (Page != EPage::Join || I != 0)
                Activate();
        }
        return FReply::Handled();
    }
    int32 OnPaint(const FPaintArgs &, const FGeometry &G, const FSlateRect &, FSlateWindowElementList &Out, int32 Layer,
                  const FWidgetStyle &, bool) const override;

  private:
    void LeaveGame()
    {
        if (auto *Online = TrailMenu::Online(Player.Get()))
            Online->Leave();
        UGameplayStatics::OpenLevel(Player.Get(), FName(TrailMenu::Map));
    }
    TWeakObjectPtr<UTrailMenuFeature> Feature;
    TWeakObjectPtr<APlayerController> Player;
    TSharedPtr<FStandaloneCompositeFont> Font;
    TArray<FString> Rows;
    EPage Root, Page;
    int Selected = 0;
    FString Address, Message;
};

int32 STrailMenu::OnPaint(const FPaintArgs &, const FGeometry &G, const FSlateRect &, FSlateWindowElementList &Out,
                          int32 Layer, const FWidgetStyle &, bool) const
{
    using namespace TrailMenu;
    if (!Player.IsValid())
        return Layer;
    const float S = Scale(G);
    if (S <= 0)
        return Layer;
    auto Geo = [&](float X, float Y, float W, float H)
    { return G.ToPaintGeometry(FVector2f(W * S, H * S), FSlateLayoutTransform(FVector2f(X * S, Y * S))); };
    const FLinearColor Dark(.001f, .005f, .004f, .86f);
    FSlateDrawElement::MakeGradient(Out, Layer, Geo(0, 0, 840, G.GetLocalSize().Y / S),
                                    {FSlateGradientStop(FVector2f::ZeroVector, Dark),
                                     FSlateGradientStop(FVector2f(315 * S, 0), FLinearColor(.002, .006, .005, .64)),
                                     FSlateGradientStop(FVector2f(840 * S, 0), FLinearColor::Transparent)},
                                    Orient_Vertical);
    auto Box = [&](float X, float Y, float W, float H, FLinearColor Color)
    {
        FSlateDrawElement::MakeBox(Out, Layer + 1, Geo(X, Y, W, H), FCoreStyle::Get().GetBrush("WhiteBrush"),
                                   ESlateDrawEffect::None, Color);
    };
    auto Label = [&](float X, float Y, float Size, const FString &Value, FLinearColor Color = FLinearColor::White)
    {
        FSlateDrawElement::MakeText(Out, Layer + 2, Geo(X, Y, 1000, 170), Value, FSlateFontInfo(Font, Size * S),
                                    ESlateDrawEffect::None, Color);
    };
    auto *State = Player->GetWorld()->GetGameState();
    if (Page == EPage::Title)
    {
        Label(51, 57, 50, TEXT("REINCARNATED"));
        Label(47, 121, 101, TEXT("AS A HORSE"));
    }
    else
    {
        Box(57, 84, 15, 15, Lime);
        Label(87, 67, 23,
              Player->GetNetMode() == NM_Standalone
                  ? TEXT("SOLO")
                  : FString::Printf(TEXT("%d ONLINE"), State ? State->PlayerArray.Num() : 1));
        FString Heading = Player->GetWorld()->GetMapName() == TEXT("PineTrail") ? TEXT("PINE VALLEY") : TEXT("ARENA");
        if (Page == EPage::Join)
            Heading = TEXT("JOIN FRIENDS");
        if (Page == EPage::Host)
            Heading = IsTitle() ? TEXT("HOST A RIDE") : TEXT("YOUR RIDE");
        if (Page == EPage::Controls)
            Heading = TEXT("CONTROLS");
        if (Page == EPage::Friends)
            Heading = TEXT("FRIENDS");
        if (Page == EPage::Settings)
            Heading = TEXT("SETTINGS");
        Label(54, 105, 53, Heading);
        Label(55, 816, 20, TEXT("[ ESC ]    BACK"));
    }
    const UOnlinePlaySubsystem *Online = TrailMenu::Online(Player.Get());
    const FString OnlineStatus = Online ? Online->StatusText() : FString();
    if (Page == EPage::Join)
    {
        Label(57, 257, 21, TEXT("RIDE CODE OR ADDRESS     e.g. H7K3QX"));
        Label(57, 603, 19, Message.IsEmpty() ? OnlineStatus : Message, Lime);
    }
    if (Page == EPage::Host)
    {
        const bool bCode = Online && Online->IsHosting() && !Online->GetCode().IsEmpty();
        Label(57, 222, 21, TEXT("RIDE CODE"));
        // Grey placeholders hold the code's place while the ride opens.
        Label(53, 232, 96, bCode ? OnlinePlay::SpacedCode(Online->GetCode()) : TEXT("--- ---"),
              bCode ? FLinearColor::White : FLinearColor(.16f, .18f, .17f));
        if (bCode)
        {
            const int32 Friends = Online->FriendCount();
            Label(57, 392, 23,
                  Friends == 0   ? FString(TEXT("WAITING FOR FRIENDS"))
                  : Friends == 1 ? FString(TEXT("1 FRIEND JOINED"))
                                 : FString::Printf(TEXT("%d FRIENDS JOINED"), Friends));
            Label(57, 432, 19, TEXT("FRIENDS TYPE IT UNDER JOIN FRIENDS"), FLinearColor(.72f, .76f, .73f));
        }
        Label(57, 690, 19, OnlineStatus, Lime);
        if (Online && Online->GetFailure() == OnlinePlay::EFailure::NotSetUp)
            Label(57, 722, 19, TEXT("ADD .ENV.EOS AND RESTART. SEE THE README."), FLinearColor(.72f, .76f, .73f));
    }
    if (Page == EPage::Controls)
    {
        int I = 0;
        for (const TCHAR *Line : {TEXT("W    MOVE FORWARD"), TEXT("A / D    STEER"), TEXT("S    BRAKE"),
                                  TEXT("1 / 2    WALK / TROT"), TEXT("3 / 4    CANTER / GALLOP"), TEXT("SPACE    JUMP")})
            Label(57, 245 + I++ * 63, 26, Line);
    }
    if (Page == EPage::Friends && State)
    {
        int I = 0;
        for (const auto &Rider : State->PlayerArray)
            if (Rider && I < 9)
                Label(57, 235 + I++ * 48, 22, Rider->GetPlayerName().Left(30),
                      Rider == Player->PlayerState ? Lime : FLinearColor::White);
    }
    for (int I = 0; I < Rows.Num(); ++I)
    {
        const float Y = FirstRow() + I * Step;
        FString Text = Rows[I];
        if (Page == EPage::Join && I == 0)
            Text = Address + (Selected == 0 ? TEXT("|") : TEXT(""));
        if (Page == EPage::Settings)
        {
            auto *Settings = UGameUserSettings::GetGameUserSettings();
            if (I == 0)
                Text = Settings->IsVSyncEnabled() ? TEXT("VSYNC     ON") : TEXT("VSYNC     OFF");
            if (I == 2)
                Text = Riding::ReducedMotion() ? TEXT("REDUCED MOTION     ON") : TEXT("REDUCED MOTION     OFF");
            if (I == 1)
            {
                const TCHAR *Levels[] = {TEXT("LOW"), TEXT("MEDIUM"), TEXT("HIGH"), TEXT("EPIC"), TEXT("CINEMATIC")};
                Text = FString(TEXT("SHADOWS     ")) + Levels[FMath::Clamp(Settings->GetShadowQuality(), 0, 4)];
            }
        }
        if (I == Selected)
        {
            Box(48, Y, Width - 25, 76, Lime);
            for (int J = 0; J < 25; ++J)
                Box(48 + Width - 25 + J, Y, 1, 76 - J, Lime);
            if (Page == EPage::Title || Page == EPage::Session)
                for (int J = 0; J < 24; ++J)
                    Box(48 + Width - 65 + J, Y + 22 + J * .66f, 1, 32 - J * 1.32f, FLinearColor::Black);
        }
        Label(75, Y + 9, Page == EPage::Join || Page == EPage::Settings || Page == EPage::Host ? 23 : 32, Text,
              I == Selected ? FLinearColor::Black : FLinearColor::White);
    }
    return Layer + 2;
}

UTrailMenuFeature::UTrailMenuFeature()
{
    bEnabledByDefault = true;
}

void UTrailMenuFeature::OnWorldBeginPlay(UWorld &World)
{
    Super::OnWorldBeginPlay(World);
    if (World.GetNetMode() != NM_DedicatedServer && FApp::CanEverRender() && World.WorldType == EWorldType::Game)
        World.GetTimerManager().SetTimer(Retry, this, &UTrailMenuFeature::Attach, .1f, true);
}

void UTrailMenuFeature::Attach()
{
    auto *PC = GetWorld()->GetFirstPlayerController();
    if (!PC || !PC->IsLocalController() || !PC->GetPawn() || !PC->InputComponent || !GetWorld()->GetGameViewport())
        return;
    Player = PC;
    // The viewport survives client travel and may still be in the title screen input mode.
    PC->SetShowMouseCursor(false);
    PC->SetInputMode(FInputModeGameOnly());
    GetWorld()->GetTimerManager().ClearTimer(Retry);
    PC->InputComponent->BindKey(EKeys::Escape, IE_Pressed, this, &UTrailMenuFeature::Open);
    GEngine->OnNetworkFailure().AddWeakLambda(this,
                                              [this](UWorld *World, UNetDriver *, ENetworkFailure::Type, const FString &)
                                              {
                                                  if (Menu && Menu->IsTitle() && (!World || World == GetWorld()))
                                                      Menu->ConnectionFailed();
                                              });
#if !UE_BUILD_SHIPPING
    if (FParse::Param(FCommandLine::Get(), TEXT("TrailMenuReview")))
    {
        FTimerHandle Review;
        GetWorld()->GetTimerManager().SetTimer(
            Review,
            FTimerDelegate::CreateWeakLambda(
                this,
                [this, Step = -8]() mutable
                {
                    auto *Online = Player.IsValid() ? TrailMenu::Online(Player.Get()) : nullptr;
                    switch (Step++)
                    {
                    // Online pages first, from the title: hosting without EOS set up, a code join
                    // without EOS set up and a previewed ride with two friends.
                    case -8:
                        if (Menu && Online)
                        {
                            Menu->Show(TrailMenu::EPage::Host);
                            Online->Host();
                        }
                        break;
                    case -7:
                        FScreenshotRequest::RequestScreenshot(TEXT("TrailHostNotSetUp"), true, true);
                        break;
                    case -6:
                        if (Menu)
                        {
                            Menu->Back();
                            Menu->Show(TrailMenu::EPage::Join);
                            for (TCHAR C : FString(TEXT("h7k3qx")))
                                FSlateApplication::Get().ProcessKeyCharEvent(FCharacterEvent(C, FModifierKeysState(), 0, false));
                            FKeyEvent Enter(EKeys::Enter, FModifierKeysState(), 0, false, 0, 0);
                            FSlateApplication::Get().ProcessKeyDownEvent(Enter);
                            FSlateApplication::Get().ProcessKeyUpEvent(Enter);
                        }
                        break;
                    case -5:
                        FScreenshotRequest::RequestScreenshot(TEXT("TrailJoinCode"), true, true);
                        break;
                    case -4:
                        if (Menu && Online)
                        {
                            Menu->Back();
                            Online->PreviewHosting(TEXT("H7K3QX"), 3);
                            Menu->Show(TrailMenu::EPage::Host);
                        }
                        break;
                    case -3:
                        FScreenshotRequest::RequestScreenshot(TEXT("TrailHostCode"), true, true);
                        break;
                    case -2:
                        if (Menu && Online)
                        {
                            Online->Leave();
                            Menu->Show(TrailMenu::EPage::Title);
                        }
                        break;
                    case -1:
                        FScreenshotRequest::RequestScreenshot(TEXT("TrailTitle"), true, true);
                        break;
                    case 0:
                        if (!Menu)
                            Open();
                        break;
                    case 1:
                        FScreenshotRequest::RequestScreenshot(TEXT("TrailStart"), true, true);
                        break;
                    case 2:
                        if (Menu)
                        {
                            auto KeepAlive = Menu;
                            KeepAlive->Activate();
                        }
                        break;
                    case 3:
                        Open();
                        break;
                    case 4:
                        FScreenshotRequest::RequestScreenshot(TEXT("TrailEscape"), true, true);
                        break;
                    case 5:
                        if (Menu)
                            Menu->Show(TrailMenu::EPage::Controls);
                        break;
                    case 6:
                        FScreenshotRequest::RequestScreenshot(TEXT("TrailControls"), true, true);
                        break;
                    case 7:
                        if (Menu)
                            Menu->Show(TrailMenu::EPage::Settings);
                        break;
                    case 8:
                        FScreenshotRequest::RequestScreenshot(TEXT("TrailSettings"), true, true);
                        break;
                    case 9:
                        if (!CanReincarnate())
                            Step = 15;
                        else if (Menu)
                            Reincarnate(true);
                        break;
                    case 11:
                        FScreenshotRequest::RequestScreenshot(TEXT("RebirthOffice"), true, true);
                        break;
                    case 12:
                        if (auto *Styles = GetWorld()->GetSubsystem<UHorseStylesFeature>(); Styles && Styles->GetOffice())
                            Styles->GetOffice()->SurpriseMe();
                        break;
                    case 13:
                        FScreenshotRequest::RequestScreenshot(TEXT("RebirthOfficeSurprise"), true, true);
                        break;
                    case 14:
                        // Back out, so the review leaves the player's saved look alone.
                        if (auto *Styles = GetWorld()->GetSubsystem<UHorseStylesFeature>(); Styles && Styles->GetOffice())
                            Styles->GetOffice()->Cancel();
                        break;
                    case 15:
                        FPlatformMisc::RequestExit(false);
                        break;
                    }
                }),
            .42f, true, 2.f);
    }
#endif
    if (GetWorld()->GetNetMode() == NM_Standalone && GetWorld()->GetMapName() == TEXT("PineTrail"))
    {
        APawn *Horse = PC->GetPawn();
        Horse->SetActorRotation(FRotator(0, -130, 0));
        const FVector Origin = Horse->GetActorLocation() + FVector(-415, 0, 45);
        auto *Camera = GetWorld()->SpawnActor<ACameraActor>(Origin, FRotator(-3, -17, 0));
        Camera->GetCameraComponent()->SetFieldOfView(76);
        TitleCamera = Camera;
        PC->SetViewTarget(Camera);
        Open();
    }
    // An online host arrives on its listen server with the code to share.
    if (auto *Online = TrailMenu::Online(PC); Online && Online->IsHosting() && GetWorld()->GetNetMode() == NM_ListenServer)
        Open();
#if !UE_BUILD_SHIPPING
    if (FParse::Param(FCommandLine::Get(), TEXT("TrailMenuJoinProbe")))
        RunJoinProbe();
#endif
}

void UTrailMenuFeature::Open()
{
    if (Menu || !Player.IsValid())
        return;
    Menu = SNew(STrailMenu, this, Player.Get(), TitleCamera.IsValid());
    GetWorld()->GetGameViewport()->AddViewportWidgetContent(Menu.ToSharedRef(), 100);
    Player->FlushPressedKeys();
    Player->SetShowMouseCursor(true);
    Player->SetInputMode(
        FInputModeUIOnly().SetWidgetToFocus(Menu).SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock));
}

void UTrailMenuFeature::Ride()
{
    if (!Player.IsValid() || !Player->GetPawn())
        return;
    if (TitleCamera.IsValid())
    {
        Player->GetPawn()->SetActorRotation(FRotator::ZeroRotator);
        Player->SetViewTarget(Player->GetPawn());
        TitleCamera->Destroy();
        TitleCamera.Reset();
    }
    if (Menu)
        GetWorld()->GetGameViewport()->RemoveViewportWidgetContent(Menu.ToSharedRef());
    Menu.Reset();
    Player->SetShowMouseCursor(false);
    Player->SetInputMode(FInputModeGameOnly());
}

bool UTrailMenuFeature::CanReincarnate() const
{
    return GetWorld() && GetWorld()->GetSubsystem<UHorseStylesFeature>() != nullptr;
}

bool UTrailMenuFeature::Restyle(TFunction<void(bool bStamped)> Done)
{
    auto *Styles = GetWorld()->GetSubsystem<UHorseStylesFeature>();
    if (!Styles || !Player.IsValid() || !Menu)
        return false;
    // The office takes the left of the screen. Keep the menu, and anything typed in it, for later.
    Menu->SetVisibility(EVisibility::Collapsed);
    if (Styles->OpenOffice(*Player, MoveTemp(Done)))
        return true;
    Menu->SetVisibility(EVisibility::Visible);
    return false;
}

void UTrailMenuFeature::ShowMenu()
{
    if (!Menu || !Player.IsValid())
        return;
    Menu->SetVisibility(EVisibility::Visible);
    Player->SetShowMouseCursor(true);
    Player->SetInputMode(
        FInputModeUIOnly().SetWidgetToFocus(Menu).SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock));
}

void UTrailMenuFeature::FirstLook(TFunction<void()> Then)
{
    bool bSkip = UHorseStylesFeature::HasSavedLook();
#if !UE_BUILD_SHIPPING
    // Scripted runs must not wait on a form.
    bSkip = bSkip || FParse::Param(FCommandLine::Get(), TEXT("TrailMenuJoinProbe")) ||
            FParse::Param(FCommandLine::Get(), TEXT("TrailMenuReview"));
#endif
    if (bSkip || !Restyle([this, Then](bool bStamped) {
            ShowMenu();
            if (bStamped)
                Then();
        }))
        Then();
}

void UTrailMenuFeature::Reincarnate(bool bBackToMenu)
{
    Restyle([this, bBackToMenu](bool) {
        if (bBackToMenu)
            ShowMenu();
        else
            Ride();
    });
}

void UTrailMenuFeature::Deinitialize()
{
    if (GEngine)
        GEngine->OnNetworkFailure().RemoveAll(this);
    if (Menu && GetWorld()->GetGameViewport())
        GetWorld()->GetGameViewport()->RemoveViewportWidgetContent(Menu.ToSharedRef());
    Menu.Reset();
    Super::Deinitialize();
}

#if !UE_BUILD_SHIPPING
void UTrailMenuFeature::RunJoinProbe()
{
    // A fresh subsystem is created on every travel. Advance only after possession.
    static int Stage = 0;
    FTimerHandle Timer;
    GetWorld()->GetTimerManager().SetTimer(
        Timer,
        FTimerDelegate::CreateWeakLambda(
            this,
            [this, Frame = 0]() mutable
            {
                auto Key = [](FKey K)
                {
                    FKeyEvent E(K, FModifierKeysState(), 0, false, 0, 0);
                    FSlateApplication::Get().ProcessKeyDownEvent(E);
                    FSlateApplication::Get().ProcessKeyUpEvent(E);
                };
                if (++Frame == 16)
                {
                    UE_LOG(LogTemp, Error, TEXT("TrailMenuJoinProbe FAIL at stage %d"), Stage);
                    FPlatformMisc::RequestExit(false);
                    return;
                }
                if (Stage == 0 && Menu && Menu->IsTitle())
                {
                    // PLAY, HOST, JOIN FRIENDS.
                    Key(EKeys::Down);
                    Key(EKeys::Down);
                    Key(EKeys::Enter);
                    Key(EKeys::Enter); // reject the empty address
                    if (!Menu || !Menu->RejectedAddress())
                        return;
                    for (TCHAR C : FString(TEXT("127.0.0.1:19846")))
                        FSlateApplication::Get().ProcessKeyCharEvent(FCharacterEvent(C, FModifierKeysState(), 0, false));
                    ++Stage;
                    Key(EKeys::Enter);
                }
                else if (Stage == 1 && GetWorld()->GetNetMode() == NM_Client && !Menu)
                {
                    ++Stage;
                    Key(EKeys::Escape);
                }
                else if (Stage == 2 && Menu && !Menu->IsTitle())
                {
                    FScreenshotRequest::RequestScreenshot(TEXT("TrailOnline"), true, true);
                    ++Stage;
                }
                else if (Stage == 3 && Menu)
                {
                    // LEAVE GAME is the last row.
                    Key(EKeys::Up);
                    ++Stage;
                    Key(EKeys::Enter);
                }
                else if (Stage == 4 && Menu && Menu->IsTitle() && GetWorld()->GetNetMode() == NM_Standalone)
                {
                    UE_LOG(LogTemp, Display, TEXT("TrailMenuJoinProbe PASS: joined, opened the session menu and left"));
                    FPlatformMisc::RequestExit(false);
                }
            }),
        .6f, true, 1.2f);
}
#endif

#if WITH_DEV_AUTOMATION_TESTS
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTrailAddressTest, "HorseGame.TrailMenu.Address",
                                 EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FTrailAddressTest::RunTest(const FString &)
{
    for (const TCHAR *Value : {TEXT("127.0.0.1"), TEXT("192.168.1.4:7777"), TEXT("H7K3QX"), TEXT("ABCDEF")})
        TestTrue(Value, TrailMenu::ValidAddress(Value));
    for (const TCHAR *Value : {TEXT(""), TEXT("1..2.3"), TEXT("256.0.0.1"), TEXT("127.0.0.1:0"), TEXT("127.0.0.1:65536"),
                               TEXT("127.0.0.1?listen"), TEXT("H7K3Q"), TEXT("H7K3QXA"), TEXT("H0K3QX"), TEXT("EOS:H7K3QX")})
        TestFalse(Value, TrailMenu::ValidAddress(Value));
    return true;
}
#endif
