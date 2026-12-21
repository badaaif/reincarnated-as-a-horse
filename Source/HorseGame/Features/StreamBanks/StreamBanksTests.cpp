#include "Features/BiomeRecipes/BiomeRecipesActor.h"
#include "Features/StreamBanks/StreamBanksActor.h"
#include "Features/StreamFord/StreamFordActor.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS
// The engine build runs the planner as Tools/StreamBanks/tests.cpp does, plus the adapter's path:
// overrides packed for BiomeRecipes' actor must plan the same cover as the offline recipe.

namespace
{
stream::Built StreamBanksTestStream()
{
    genfield::Field F;
    F.layout.patchesX = 3, F.layout.patchesY = 2;
    return stream::build(F, StreamFordArt::DesignFor(F, {}, nullptr));
}
} // namespace

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FStreamBanksPlans, "HorseGame.StreamBanks.BanksPlanWithALandmark",
                                 EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FStreamBanksPlans::RunTest(const FString& Parameters)
{
    const stream::Built Built = StreamBanksTestStream();
    if (!TestTrue(TEXT("the 3 x 2 stream builds"), Built.ok()))
        return false;
    const banks::BankStones Stones = banks::bankStones(Built, banks::bankPreset());
    TestTrue(TEXT("no error"), Stones.error.empty());
    TestTrue(TEXT("a landmark boulder"), Stones.landmark.has_value());
    TestTrue(TEXT("stones along the banks"), Stones.stones.size() > 20);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FStreamBanksPebbles, "HorseGame.StreamBanks.PebblesNeverMoveSolids",
                                 EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FStreamBanksPebbles::RunTest(const FString& Parameters)
{
    const stream::Built Built = StreamBanksTestStream();
    banks::Preset Without = banks::bankPreset();
    Without.pebbles = false;
    TestEqual(TEXT("solid digest with and without pebbles"), StreamBanksArt::SolidDigest(banks::bankStones(Built, banks::bankPreset())),
              StreamBanksArt::SolidDigest(banks::bankStones(Built, Without)));
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FStreamBanksCover, "HorseGame.StreamBanks.ActorCoverMatchesThePlan",
                                 EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FStreamBanksCover::RunTest(const FString& Parameters)
{
    const stream::Built Built = StreamBanksTestStream();
    const banks::Preset Preset = banks::bankPreset();
    const banks::BankStones Stones = banks::bankStones(Built, Preset);
    // What AStreamBanks hands ABiomeRecipes, unpacked the way the actor does.
    BiomeRecipesArt::FDefinition Definition;
    Definition.From = BiomeRecipesArt::PresetIndex(UTF8_TO_TCHAR(Preset.cover.c_str()));
    Definition.To = BiomeRecipesArt::NoPreset;
    Definition.bVista = false;
    biome::Recipe Actor = BiomeRecipesArt::ToRecipe(Definition);
    TestTrue(TEXT("overrides unpack"), BiomeRecipesArt::UnpackOverrides(BiomeRecipesArt::PackOverrides(banks::coverOverrides(Built, Preset, Stones)), Actor.overrides));
    const biome::Recipe Plan = banks::coverRecipe(Built, Preset, Stones);
    for (int32 X = 0; X < 3; ++X)
    {
        const biome::PatchPlan A = biome::plan(Built.field, Actor, {X, 0}), B = biome::plan(Built.field, Plan, {X, 0});
        TestTrue(*FString::Printf(TEXT("patch %d,0 solids match"), X), A.solids == B.solids);
        TestTrue(*FString::Printf(TEXT("patch %d,0 batches match"), X), A.batches == B.batches);
    }
    return true;
}
#endif
