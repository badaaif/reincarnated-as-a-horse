#include "Features/Paddock/PaddockFeature.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS
// The engine build runs the same layout checks as Tools/Paddock/tests.cpp through the module that
// ships them, plus what only the adapter does: reading flags, refusing conflicts and placing horses.

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPaddockLayoutTest, "HorseGame.Paddock.LayoutIsSafeInBothSettings",
                                 EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FPaddockLayoutTest::RunTest(const FString& Parameters)
{
    const review::Scene Dressed = review::plan();
    if (!TestTrue(TEXT("The meadow plans"), Dressed.ok()))
        return false;
    for (const review::Scene& Scene : {Dressed, paddock::bare()})
        for (const std::string& Problem : paddock::inspect(Scene).problems)
            AddError(UTF8_TO_TCHAR(Problem.c_str()));
    TestEqual(TEXT("The dressed meadow is MeadowReview v1's"), uint64(biome::digest(Dressed.solids, Dressed.field.seed)), uint64(0x1b16afd41e90ec56ull));
    TestTrue(TEXT("The bare setting has no solids"), paddock::bare().solids.empty());
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPaddockPlacementTest, "HorseGame.Paddock.PlacementAvoidsOccupiedSpots",
                                 EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FPaddockPlacementTest::RunTest(const FString& Parameters)
{
    const auto All = paddock::spots();
    std::array<bool, paddock::kStarts> Claimed{};
    std::vector<paddock::Point> Horses;
    for (int32 I = 0; I < int32(paddock::kStarts); ++I)
    {
        const int32 Spot = paddock::choose(Horses, Claimed);
        TestEqual(TEXT("Joins fill the starts in order"), Spot, I);
        Claimed[size_t(Spot)] = true;
        Horses.push_back({All[size_t(Spot)].x, All[size_t(Spot)].y});
    }
    // The fourth rider leaves and the first stands on its start.
    Claimed[3] = false;
    Horses.pop_back();
    Horses[0] = {All[3].x, All[3].y};
    const int32 Rejoin = paddock::choose(Horses, Claimed);
    TestNotEqual(TEXT("A rejoin avoids the free start someone stands on"), Rejoin, 3);
    TestEqual(TEXT("It takes the first return spot"), Rejoin, int32(paddock::kStarts));
    TestEqual(TEXT("A returned horse goes home when it is clear"), paddock::choose({}, {true, true, true, true}, 2), 2);
    // Spots stand on the field, a little above it, facing the cart.
    const genfield::Field Field = paddock::field();
    for (int32 Spot = 0; Spot < int32(paddock::kSpots); ++Spot)
    {
        const FTransform At = PaddockArt::SpotTransform(Spot);
        const double Ground = genfield::surfaceHeight(Field, At.GetLocation().X, At.GetLocation().Y);
        TestTrue(TEXT("Capsule just above the ground"), FMath::IsNearlyEqual(At.GetLocation().Z - Ground, paddock::kCapsuleHalfHeight + 5, 0.01));
        TestTrue(TEXT("Facing the spot's yaw"), FMath::IsNearlyEqual(double(At.Rotator().Yaw), All[size_t(Spot)].yaw, 0.01));
        TestEqual(TEXT("spotAt finds it"), paddock::spotAt(At.GetLocation().X, At.GetLocation().Y), Spot);
    }
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPaddockLimitsTest, "HorseGame.Paddock.LimitsReturnEscapedHorses",
                                 EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FPaddockLimitsTest::RunTest(const FString& Parameters)
{
    const genfield::Field Field = paddock::field();
    const FVector Start = PaddockArt::SpotTransform(0).GetLocation();
    TestTrue(TEXT("A horse on its start is inside"), paddock::breach(Field, Start.X, Start.Y, Start.Z) == paddock::Breach::None);
    TestTrue(TEXT("Against the west wall is inside"), paddock::breach(Field, -paddock::kWallInner + paddock::kHorseRadius, 0, 90) == paddock::Breach::None);
    TestTrue(TEXT("Past the east wall"), paddock::breach(Field, paddock::kWallInner + 250, 1500, 300) == paddock::Breach::Outside);
    TestTrue(TEXT("Over the north wall"), paddock::breach(Field, 0, paddock::kWallInner + 40, 500) == paddock::Breach::Outside);
    TestTrue(TEXT("Three metres under the ground"), paddock::breach(Field, Start.X, Start.Y, Start.Z - 300) == paddock::Breach::Below);
    TestTrue(TEXT("A jump is inside"), paddock::breach(Field, Start.X, Start.Y, Start.Z + 90) == paddock::Breach::None);
    // Ground within jumping reach of a wall stays low enough that the wall holds.
    const review::Scene Bare = paddock::bare();
    const paddock::Report Report = paddock::inspect(Bare);
    TestTrue(TEXT("The walls are out of jumping reach"), Report.nearWallHeight + paddock::kJumpApex < paddock::kWallTop);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPaddockFlagsTest, "HorseGame.Paddock.OptInAndConflicts",
                                 EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FPaddockFlagsTest::RunTest(const FString& Parameters)
{
    TestFalse(TEXT("Dressed by default"), PaddockArt::FromCommandLine(TEXT("-PastureFeatures=Paddock")).bBare);
    TestTrue(TEXT("-PaddockBare reads"), PaddockArt::FromCommandLine(TEXT("-PastureFeatures=Paddock -PaddockBare")).bBare);
    TestEqual(TEXT("The dressed launch has no conflicts"), PaddockArt::Conflicts(TEXT("-PastureFeatures=Paddock,MeadowLight,MeadowBackdrop")).Num(), 0);
    TestEqual(TEXT("Riding features compose"), PaddockArt::Conflicts(TEXT("-PastureFeatures=Paddock,RideNaqeeb,HorseStyles,SpinJump")).Num(), 0);
    TestEqual(TEXT("Refuses a second meadow and its review"),
              PaddockArt::Conflicts(TEXT("-PastureFeatures=Paddock,MeadowReview,GenerationField,BiomeRecipes")).Num(), 3);
    TestEqual(TEXT("Refuses other ground"), PaddockArt::Conflicts(TEXT("-PastureFeatures=Paddock,PlanetGround,StreamFord")).Num(), 2);
    const UPaddockFeature* Feature = GetDefault<UPaddockFeature>();
    TestFalse(TEXT("Opt-in"), Feature->IsEnabledByDefault());
    TestEqual(TEXT("Listed by its own name"), Feature->FeatureName(), FString(TEXT("Paddock")));
    TestFalse(TEXT("Normal play does not list it"), UPastureFeature::IsListed(TEXT("RideNaqeeb,HorseStyles,MeadowLight"), Feature->FeatureName()));
    return true;
}

#endif
