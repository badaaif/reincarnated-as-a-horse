#include "Foundation/PastureFeature.h"
#include "Misc/AutomationTest.h"
#include "Pasture.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFeatureList, "HorseGame.Foundation.FeatureList", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FFeatureList::RunTest(const FString&)
{
    TestTrue(TEXT("Exact"), UPastureFeature::IsListed(TEXT("RailFixture,RailJumpProbe"), TEXT("RailJumpProbe")));
    TestTrue(TEXT("Case and spaces"), UPastureFeature::IsListed(TEXT(" railfixture "), TEXT("RailFixture")));
    TestFalse(TEXT("No prefix match"), UPastureFeature::IsListed(TEXT("Rail"), TEXT("RailFixture")));
    TestFalse(TEXT("Empty"), UPastureFeature::IsListed(TEXT(""), TEXT("RailFixture")));
    TestTrue(TEXT("Entry map has the arena"), APastureState::UsesBuiltInArena(TEXT("UEDPIE_0_Entry")));
    TestFalse(TEXT("Other maps bring their own ground"), APastureState::UsesBuiltInArena(TEXT("TrailTest")));
    return true;
}

#endif
