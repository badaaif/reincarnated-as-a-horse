#include "Features/MeadowVista/MeadowVistaActor.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS
// The same calls as Tools/MeadowVista/tests.cpp, through the module that ships them, plus the
// adapter's collision boxes and command-line inputs.

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMeadowVistaLight, "HorseGame.MeadowVista.LightIsAfternoon",
                                 EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FMeadowVistaLight::RunTest(const FString& Parameters)
{
    const vista::Light Early = vista::afternoon(13), Late = vista::afternoon(18);
    TestTrue(TEXT("Exposure fixed"), Early.exposureEV100 == Late.exposureEV100);
    TestTrue(TEXT("Sun sinks"), Late.sunElevation < Early.sunElevation);
    TestTrue(TEXT("Sun ahead and left"), FMath::Cos(FMath::DegreesToRadians(Late.sunAzimuth)) > 0 && Late.sunAzimuth < 0);
    TestEqual(TEXT("Hour from the command line"), MeadowVistaArt::HourFrom(TEXT("-MeadowHour=17.5")), 17.5);
    TestEqual(TEXT("Hour clamped"), MeadowVistaArt::HourFrom(TEXT("-MeadowHour=23")), 18.0);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMeadowVistaFarm, "HorseGame.MeadowVista.FarmBoxesMatchFootprints",
                                 EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FMeadowVistaFarm::RunTest(const FString& Parameters)
{
    const vista::Place Moved = MeadowVistaArt::PlaceFrom(TEXT("-FarmAt=-2600,2800,135"));
    TestTrue(TEXT("Parsed placement"), Moved.x == -2600 && Moved.y == 2800 && Moved.yaw == 135);
    TestTrue(TEXT("Both placements fit"), vista::validatePlace(vista::Place()).empty() && vista::validatePlace(Moved).empty());
    TestFalse(TEXT("On the field is refused"), vista::validatePlace({1800, 400, 0}).empty());
    const TArray<MeadowVistaArt::FSolidBox> Home = MeadowVistaArt::SolidBoxes({}), Away = MeadowVistaArt::SolidBoxes(Moved);
    TestEqual(TEXT("Stable, seven fence segments and four legs"), Home.Num(), 12);
    TestEqual(TEXT("Same boxes after moving"), Away.Num(), Home.Num());
    for (int32 I = 0; I < Home.Num(); ++I)
        TestTrue(TEXT("Extents unchanged by moving"), Home[I].Extent.Equals(Away[I].Extent));
    // The fence box is exactly the visible rail line: 3 m long, 20 cm thick, 1.2 m tall.
    TestTrue(TEXT("Fence box"), Home[1].Extent.Equals(FVector(150, 10, 60)));
    // 0.5 wind turns the fan at 42 degrees per second: 10 s is 420 degrees, or 60 after one turn.
    const vista::Wind Half{0, 0.5};
    TestEqual(TEXT("Fan angle at a known time"), vista::fanDegrees(10, Half), 60.0, 1e-9);
    TestTrue(TEXT("Fan turns between two server times"), FMath::Abs(vista::fanDegrees(10, Half) - vista::fanDegrees(11, Half)) > 1);
    TestEqual(TEXT("Same server time, same angle"), vista::fanDegrees(123.25, Half), vista::fanDegrees(123.25, Half));
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMeadowVistaBackdrop, "HorseGame.MeadowVista.BackdropOutsideTheWalls",
                                 EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FMeadowVistaBackdrop::RunTest(const FString& Parameters)
{
    int32 Inside = 0;
    const std::vector<vista::Tri> Tris = vista::backdrop();
    for (const vista::Tri& T : Tris)
        for (const auto& P : T.p)
            Inside += FMath::Max(FMath::Abs(P[0]), FMath::Abs(P[1])) <= vista::kArenaHalf;
    TestEqual(TEXT("Backdrop vertices inside the arena"), Inside, 0);
    TestTrue(TEXT("Backdrop budget"), Tris.size() > 500 && Tris.size() < 1500);
    return true;
}
#endif
