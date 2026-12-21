#include "Engine/EngineBaseTypes.h"
#include "Features/OnlinePlay/OnlinePlay.h"
#include "Features/TrailMenu/FieldRides.h"
#include "Engine/GameInstance.h"
#include "Kismet/GameplayStatics.h"
#include "UObject/Package.h"
#include "Misc/AutomationTest.h"
#include "Online/OnlineErrorDefinitions.h"

#if WITH_DEV_AUTOMATION_TESTS
using namespace OnlinePlay;

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FOnlinePlayCodeTest, "HorseGame.OnlinePlay.Code",
                                 EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FOnlinePlayCodeTest::RunTest(const FString &)
{
    FRandomStream Random(7);
    TSet<FString> Seen;
    for (int32 I = 0; I < 500; ++I)
    {
        const FString Code = MakeCode(Random);
        Seen.Add(Code);
        if (!TestTrue(Code, IsCode(Code)))
            return false;
        for (TCHAR Lookalike : {TCHAR('0'), TCHAR('O'), TCHAR('1'), TCHAR('I')})
            TestFalse(FString::Printf(TEXT("%s has no %c"), *Code, Lookalike), Code.Contains(FString(1, &Lookalike)));
    }
    TestTrue(TEXT("codes vary"), Seen.Num() > 490);
    TestEqual(TEXT("normalized"), NormalizeCode(TEXT(" h7k-3qx ")), FString(TEXT("H7K3QX")));
    // The TrailMenu slice drops only spaces and dashes; anything else stays and fails IsCode.
    TestFalse(TEXT("tabs are not dropped"), IsCode(NormalizeCode(TEXT("H7K\t3QX"))));
    TestEqual(TEXT("spaced"), SpacedCode(TEXT("H7K3QX")), FString(TEXT("H7K 3QX")));
    TestTrue(TEXT("spaced code still finds the ride"), IsCode(NormalizeCode(SpacedCode(TEXT("H7K3QX")))));
    for (const TCHAR *Bad : {TEXT(""), TEXT("H7K3Q"), TEXT("H7K3QXA"), TEXT("h7k3qx"), TEXT("H7K3Q0"), TEXT("HIK3QX"),
                             TEXT("H7K 3Q"), TEXT("127.0.0.1")})
        TestFalse(Bad, IsCode(Bad));
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FOnlinePlayTravelTest, "HorseGame.OnlinePlay.TravelUrl",
                                 EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FOnlinePlayTravelTest::RunTest(const FString &)
{
    const FString Host = TEXT("EOS:0002a1b2c3d4e5f60718293a4b5c6d7e");
    TestTrue(TEXT("host address"), IsHostAddress(Host));
    const FString Url = TravelUrl(Host);
    TestEqual(TEXT("bracketed"), Url, TEXT("[") + Host + TEXT("]"));
    // NetDriverEOS takes the P2P path only when the parsed host still starts with "EOS".
    const FURL Parsed(nullptr, *Url, TRAVEL_Absolute);
    TestTrue(TEXT("parses"), Parsed.Valid != 0);
    TestEqual(TEXT("host survives parsing"), Parsed.Host, Host);
    for (const TCHAR *Bad : {TEXT(""), TEXT("EOS:"), TEXT("127.0.0.1:7777"), TEXT("EOS:0002a1b2c3d4e5f60718293a4b5c6d7"),
                             TEXT("EOS:0002a1b2c3d4e5f60718293a4b5c6dzz"), TEXT("eos:0002a1b2c3d4e5f60718293a4b5c6d7e")})
    {
        TestFalse(Bad, IsHostAddress(Bad));
        TestTrue(FString(Bad) + TEXT(" gives no URL"), TravelUrl(Bad).IsEmpty());
    }
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FOnlinePlayHostOptionsTest, "HorseGame.OnlinePlay.HostOptions",
                                 EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FOnlinePlayHostOptionsTest::RunTest(const FString &)
{
    const FString Options = TEXT("MaxPlayers=3?FieldName=BAYLEY'S FIELD");
    TestEqual(TEXT("lobby size from options"), LobbySize(Options), 3);
    TestEqual(TEXT("default size"), LobbySize(FString()), MaxRiders);
    TestEqual(TEXT("size without MaxPlayers"), LobbySize(TEXT("FieldName=X")), MaxRiders);
    TestEqual(TEXT("at least two"), LobbySize(TEXT("MaxPlayers=1")), 2);
    TestEqual(TEXT("EOS lobby limit"), LobbySize(TEXT("MaxPlayers=500")), 64);
    TestEqual(TEXT("listen options"), ListenOptions(Options), TEXT("listen?") + Options);
    TestEqual(TEXT("bare listen"), ListenOptions(FString()), FString(TEXT("listen")));
    // The listen URL must carry both options through travel.
    const FURL Url(nullptr, *(TEXT("/Game/Features/PineValley/PineTrail?") + ListenOptions(Options)), TRAVEL_Absolute);
    TestTrue(TEXT("listens"), Url.HasOption(TEXT("listen")));
    TestEqual(TEXT("max players survives"), FString(Url.GetOption(TEXT("MaxPlayers="), TEXT(""))), FString(TEXT("3")));
    TestEqual(TEXT("field name survives"), FString(Url.GetOption(TEXT("FieldName="), TEXT(""))),
              FString(TEXT("BAYLEY'S FIELD")));
    // The game mode and Trail Menu read the server's options string, rebuilt from the parsed URL.
    FString ServerOptions;
    for (const FString &Op : Url.Op)
        ServerOptions += TEXT("?") + Op;
    TestEqual(TEXT("game session reads MaxPlayers"), UGameplayStatics::ParseOption(ServerOptions, TEXT("MaxPlayers")),
              FString(TEXT("3")));
    TestEqual(TEXT("menu reads FieldName with its space and apostrophe"),
              UGameplayStatics::ParseOption(ServerOptions, TEXT("FieldName")), FString(TEXT("BAYLEY'S FIELD")));
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FOnlinePlayFieldRidesTest, "HorseGame.OnlinePlay.FieldRides",
                                 EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FOnlinePlayFieldRidesTest::RunTest(const FString &)
{
    FFieldRides &Rides = FFieldRides::Get();
    const FFieldRides Saved = Rides;
    Rides.Reset();

    // A game-instance subsystem must live inside a game instance.
    UGameInstance *Game = NewObject<UGameInstance>(GetTransientPackage());
    UOnlinePlaySubsystem *Online = NewObject<UOnlinePlaySubsystem>(Game);
    Online->Register();
    TestTrue(TEXT("registered"), Rides.Registered());
    TestTrue(TEXT("IsConfigured"), (bool)Rides.IsConfigured);
    TestTrue(TEXT("Host"), (bool)Rides.Host);
    TestTrue(TEXT("Join"), (bool)Rides.Join);
    TestTrue(TEXT("Leave"), (bool)Rides.Leave);
    TestTrue(TEXT("Code"), (bool)Rides.Code);
    TestTrue(TEXT("Status"), (bool)Rides.Status);
    TestTrue(TEXT("Busy"), (bool)Rides.Busy);
    TestTrue(TEXT("Failed"), (bool)Rides.Failed);
    TestTrue(TEXT("idle: no code"), Rides.Code().IsEmpty());
    TestTrue(TEXT("idle: no status"), Rides.Status().IsEmpty());
    TestFalse(TEXT("idle: not busy"), Rides.Busy());
    TestFalse(TEXT("idle: not failed"), Rides.Failed());

    if (!UOnlinePlaySubsystem::HasCredentials())
    {
        // Without .env.eos the menu falls back to IP play and shows its own set-up hint.
        TestFalse(TEXT("not configured without keys"), Rides.IsConfigured());
        TestFalse(TEXT("menu stays on IP"), Rides.Online());
        Rides.Join(TEXT("H7K3QX"));
        TestTrue(TEXT("join without keys fails"), Rides.Failed());
        TestEqual(TEXT("and says why"), Rides.Status(), FString(TEXT("ONLINE PLAY NOT SET UP")));
        TestFalse(TEXT("not busy after failing"), Rides.Busy());
        TestTrue(TEXT("no code after failing"), Rides.Code().IsEmpty());
        Rides.Leave();
        TestFalse(TEXT("leave clears the failure"), Rides.Failed());
        TestTrue(TEXT("leave clears the status"), Rides.Status().IsEmpty());
    }

    // Another instance shutting down leaves this registration alone.
    NewObject<UOnlinePlaySubsystem>(NewObject<UGameInstance>(GetTransientPackage()))->Unregister();
    TestTrue(TEXT("still registered"), Rides.Registered());

    Online->Unregister();
    TestFalse(TEXT("reset after Deinitialize"), Rides.Registered());
    TestFalse(TEXT("Host cleared"), (bool)Rides.Host);
    TestFalse(TEXT("Join cleared"), (bool)Rides.Join);
    TestFalse(TEXT("Leave cleared"), (bool)Rides.Leave);
    TestFalse(TEXT("Code cleared"), (bool)Rides.Code);
    TestFalse(TEXT("Status cleared"), (bool)Rides.Status);
    TestFalse(TEXT("Busy cleared"), (bool)Rides.Busy);
    TestFalse(TEXT("Failed cleared"), (bool)Rides.Failed);

    Rides = Saved;
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FOnlinePlayFailureTest, "HorseGame.OnlinePlay.Failures",
                                 EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FOnlinePlayFailureTest::RunTest(const FString &)
{
    namespace Errors = UE::Online::Errors;
    auto Maps = [this](const TCHAR *What, EFailure Actual, EFailure Expected)
    { TestEqual(What, int32(Actual), int32(Expected)); };
    Maps(TEXT("no connection"), FailureFromError(Errors::NoConnection(), EFailure::SignIn), EFailure::Unreachable);
    Maps(TEXT("timeout"), FailureFromError(Errors::Timeout(), EFailure::SignIn), EFailure::Unreachable);
    Maps(TEXT("not configured"), FailureFromError(Errors::NotConfigured(), EFailure::SignIn), EFailure::NotSetUp);
    Maps(TEXT("bad credentials"), FailureFromError(Errors::InvalidCreds(), EFailure::HostFailed), EFailure::SignIn);
    Maps(TEXT("other build"), FailureFromError(Errors::IncompatibleVersion(), EFailure::JoinFailed),
              EFailure::OtherVersion);
    Maps(TEXT("not found"), FailureFromError(Errors::NotFound(), EFailure::JoinFailed), EFailure::NoRide);
    Maps(TEXT("full"), FailureFromError(Errors::SessionFull(), EFailure::JoinFailed), EFailure::RideFull);
    Maps(TEXT("anything else"), FailureFromError(Errors::Unknown(), EFailure::JoinFailed), EFailure::JoinFailed);

    TestEqual(TEXT("not set up"), FailureText(EFailure::NotSetUp), FString(TEXT("ONLINE PLAY NOT SET UP")));
    TestEqual(TEXT("no ride"), FailureText(EFailure::NoRide), FString(TEXT("NO RIDE WITH THAT CODE")));
    TestEqual(TEXT("signing in"), StatusText(EStatus::SigningIn), FString(TEXT("SIGNING IN…")));
    TestEqual(TEXT("finding"), StatusText(EStatus::FindingRide), FString(TEXT("FINDING RIDE…")));
    TestEqual(TEXT("connecting"), StatusText(EStatus::Connecting), FString(TEXT("CONNECTING…")));
    TestTrue(TEXT("idle is silent"), StatusText(EStatus::Idle).IsEmpty());
    for (uint8 F = uint8(EFailure::NotSetUp); F <= uint8(EFailure::Lost); ++F)
    {
        const FString Text = FailureText(EFailure(F));
        TestFalse(FString::Printf(TEXT("failure %d has text"), F), Text.IsEmpty());
        // Keep every message to one short line beside the menu rows.
        TestTrue(Text + TEXT(" fits"), Text.Len() <= 42);
        TestEqual(Text + TEXT(" is shouted"), Text, Text.ToUpper());
    }
    return true;
}
#endif
