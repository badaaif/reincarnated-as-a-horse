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

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBufferHitch, "HorseGame.Foundation.JumpBufferHitch",
                                EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FBufferHitch::RunTest(const FString&)
{
    FRidingJumpBuffer Buffer;
    Buffer.Consume(true, false, .01f);
    TestFalse(TEXT("Stale on the first grounded poll"), Buffer.Consume(false, true, .5f));
    Buffer.Consume(true, false, .25f);
    TestFalse(TEXT("Stall between airborne press and touchdown consumes the window"), Buffer.Consume(false, true, .01f));
    Buffer.Consume(true, false, .01f);
    Buffer.Consume(false, false, .14f);
    TestFalse(TEXT("Expired before the grounded poll"), Buffer.Consume(false, true, .03f));
    Buffer.Consume(true, false, .03f);
    TestTrue(TEXT("Recent press fires once"), Buffer.Consume(false, true, .03f) && !Buffer.Consume(false, true, .03f));
    return true;
}
#endif
