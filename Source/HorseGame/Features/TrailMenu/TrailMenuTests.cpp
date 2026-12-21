#include "Features/TrailMenu/FieldRides.h"
#include "Features/TrailMenu/TrailRules.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS
using namespace TrailMenu;

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTrailAddressTest, "HorseGame.TrailMenu.Address",
                                 EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FTrailAddressTest::RunTest(const FString&)
{
    for (const TCHAR* Value : {TEXT("127.0.0.1"), TEXT("192.168.1.4:7777")})
        TestTrue(Value, ValidAddress(Value));
    for (const TCHAR* Value : {TEXT(""), TEXT("1..2.3"), TEXT("256.0.0.1"), TEXT("127.0.0.1:0"), TEXT("127.0.0.1:65536"),
                               TEXT("127.0.0.1?listen")})
        TestFalse(Value, ValidAddress(Value));
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTrailCodeTest, "HorseGame.TrailMenu.Code",
                                 EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FTrailCodeTest::RunTest(const FString&)
{
    TestEqual(TEXT("spaces and case"), NormalizeCode(TEXT(" h7k 3qx ")), FString(TEXT("H7K3QX")));
    TestEqual(TEXT("dashes"), NormalizeCode(TEXT("H7K-3QX")), FString(TEXT("H7K3QX")));
    TestTrue(TEXT("six from the alphabet"), ValidCode(TEXT("H7K3QX")));
    for (const TCHAR* Bad : {TEXT("H7K3Q"), TEXT("H7K3QXY"), TEXT("H0K3QX"), TEXT("HOK3QX"), TEXT("H1K3QX"),
                             TEXT("HIK3QX"), TEXT("H7K3Q!")})
        TestFalse(Bad, ValidCode(Bad));
    TestEqual(TEXT("formatted"), FormatCode(TEXT("h7k3qx")), FString(TEXT("H7K 3QX")));
    TestEqual(TEXT("an address stays itself"), FormatCode(TEXT("10.0.0.2:7777")), FString(TEXT("10.0.0.2:7777")));
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTrailTargetTest, "HorseGame.TrailMenu.Target",
                                 EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FTrailTargetTest::RunTest(const FString&)
{
    FString Out;
    TestEqual(TEXT("address"), ParseTarget(TEXT(" 192.168.1.20:7777 "), Out), ETarget::Address);
    TestEqual(TEXT("address kept"), Out, FString(TEXT("192.168.1.20:7777")));
    TestEqual(TEXT("code"), ParseTarget(TEXT("h7k-3qx"), Out), ETarget::Code);
    TestEqual(TEXT("code normalized"), Out, FString(TEXT("H7K3QX")));
    for (const TCHAR* Bad : {TEXT(""), TEXT("HAY-4KX-7QM"), TEXT("300.1.1.1"), TEXT("H7K 3Q0")})
        TestEqual(Bad, ParseTarget(Bad, Out), ETarget::Invalid);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTrailOptionsTest, "HorseGame.TrailMenu.Options",
                                 EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FTrailOptionsTest::RunTest(const FString&)
{
    TestEqual(TEXT("room and name"), FieldOptions(4, TEXT("Bayley's  field?")),
              FString(TEXT("MaxPlayers=4?FieldName=BAYLEY'S FIELD")));
    TestEqual(TEXT("room clamps low"), FieldOptions(1, TEXT("A")), FString(TEXT("MaxPlayers=2?FieldName=A")));
    TestEqual(TEXT("room clamps high"), FieldOptions(9, TEXT("A")), FString(TEXT("MaxPlayers=4?FieldName=A")));
    TestEqual(TEXT("no name"), FieldOptions(3, TEXT("?#=")), FString(TEXT("MaxPlayers=3")));
    TestEqual(TEXT("long names stop"), CleanFieldName(TEXT("THE VERY LONG FIELD OF MANY HORSES")).Len(), MaxFieldName);
    TestEqual(TEXT("read back"), FieldNameFrom(TEXT("?listen?MaxPlayers=3?FieldName=SAMI'S FIELD"), TEXT("PineTrail")),
              FString(TEXT("SAMI'S FIELD")));
    TestEqual(TEXT("place by default"), FieldNameFrom(TEXT("?listen"), TEXT("PineTrail")), FString(TEXT("PINE VALLEY")));
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTrailFailureTest, "HorseGame.TrailMenu.Failure",
                                 EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FTrailFailureTest::RunTest(const FString&)
{
    TestEqual(TEXT("full"), ClassifyFailure(ENetworkFailure::PendingConnectionFailure, TEXT("Server full.")),
              EFailure::Full);
    TestEqual(TEXT("old client"), ClassifyFailure(ENetworkFailure::OutdatedClient, TEXT("")), EFailure::OldClient);
    TestEqual(TEXT("old server"), ClassifyFailure(ENetworkFailure::OutdatedServer, TEXT("")), EFailure::OldServer);
    TestEqual(TEXT("upgrade text"),
              ClassifyFailure(ENetworkFailure::PendingConnectionFailure,
                              TEXT("The match you are trying to join is running an incompatible version of the game.")),
              EFailure::OldClient);
    TestEqual(TEXT("timeout"), ClassifyFailure(ENetworkFailure::ConnectionTimeout, TEXT("")), EFailure::NobodyCame);
    TestEqual(TEXT("lost"), ClassifyFailure(ENetworkFailure::ConnectionLost, TEXT("")), EFailure::NobodyCame);
    TestEqual(TEXT("refused"), ClassifyFailure(ENetworkFailure::PendingConnectionFailure, TEXT("Banned.")),
              EFailure::Refused);

    TestEqual(TEXT("full copy"), FailureCopy(EFailure::Full, TEXT("H7K3QX")).Line,
              FString(TEXT("THE FIELD AT H7K 3QX HAS NO ROOM LEFT.")));
    TestEqual(TEXT("not set up"), FailureCopy(EFailure::NotSetUp, TEXT("H7K3QX")).Line,
              FString(TEXT("ONLINE PLAY NOT SET UP. USE AN ADDRESS.")));
    TestFalse(TEXT("a version mismatch cannot be retried"), FailureCopy(EFailure::OldServer, TEXT("")).bRetry);
    TestTrue(TEXT("nobody came can be retried"), FailureCopy(EFailure::NobodyCame, TEXT("1.2.3.4")).bRetry);
    TestEqual(TEXT("backend status, verbatim"), FailureCopy(EFailure::Refused, TEXT(""), TEXT("NO RIDE WITH THAT CODE…")).Line,
              FString(TEXT("NO RIDE WITH THAT CODE…")));
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTrailExitTest, "HorseGame.TrailMenu.Exit",
                                 EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FTrailExitTest::RunTest(const FString&)
{
    TestEqual(TEXT("sent home"), ExitLine({EExit::SentHome, TEXT("X")}), FString(TEXT("THE HOST SENT YOU HOME.")));
    TestEqual(TEXT("host closed"), ExitLine({EExit::HostClosed, TEXT("X"), TEXT("SAMI")}),
              FString(TEXT("SAMI CLOSED THE FIELD. EVERYONE WAS SENT HOME.")));
    TestEqual(TEXT("lost"), ExitLine({EExit::Lost, TEXT("SAMI'S FIELD")}),
              FString(TEXT("LOST THE CONNECTION TO SAMI'S FIELD.")));
    TestTrue(TEXT("ride back after leaving"), CanRideBack({EExit::Left, TEXT("X"), TEXT(""), TEXT("1.2.3.4")}));
    TestTrue(TEXT("ride back after a drop"), CanRideBack({EExit::Lost, TEXT("X"), TEXT(""), TEXT("H7K3QX")}));
    TestFalse(TEXT("no ride back when sent home"), CanRideBack({EExit::SentHome, TEXT("X"), TEXT(""), TEXT("1.2.3.4")}));
    TestFalse(TEXT("no ride back to a closed field"), CanRideBack({EExit::HostClosed, TEXT("X"), TEXT(""), TEXT("1.2.3.4")}));
    TestFalse(TEXT("nothing to ride back to"), CanRideBack({EExit::Left, TEXT("X")}));
    TestEqual(TEXT("none"), ExitLine({}), FString());
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTrailRidesTest, "HorseGame.TrailMenu.FieldRides",
                                 EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FTrailRidesTest::RunTest(const FString&)
{
    FFieldRides& Rides = FFieldRides::Get();
    const FFieldRides Saved = Rides;
    Rides.Reset();
    TestFalse(TEXT("nothing registered"), Rides.Online());
    TestTrue(TEXT("no code while offline"), Rides.CodeNow().IsEmpty());
    Rides.IsConfigured = [] { return true; };
    Rides.Code = [] { return FString(TEXT("H7K3QX")); };
    TestTrue(TEXT("registered"), Rides.Online());
    TestEqual(TEXT("code"), Rides.CodeNow(), FString(TEXT("H7K3QX")));
    TestFalse(TEXT("missing functions are idle"), Rides.IsBusy() || Rides.HasFailed());
    Rides = Saved;
    return true;
}
#endif
