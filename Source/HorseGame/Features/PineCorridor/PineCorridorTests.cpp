#include "Features/BiomeRecipes/BiomeRecipesActor.h"
#include "Features/PineCorridor/PineCorridorFeature.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS
// The same interface as Tools/PineCorridor/tests.cpp, through the module that ships it.

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPineCorridorGate, "HorseGame.PineCorridor.GateAndGap",
                                 EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FPineCorridorGate::RunTest(const FString& Parameters)
{
    genfield::Field Field;
    Field.layout.patchesX = 3, Field.layout.patchesY = 2;
    const corridor::Corridor Built = corridor::build(Field);
    if (!TestTrue(TEXT("Corridor builds on 3x2"), Built.ok()))
        return false;
    const corridor::Design& D = Built.design;
    int32 OldFirs = 0, InGap = 0;
    for (const biome::PatchPlan& Plan : corridor::plan(Built))
        for (const biome::Batch& Batch : Plan.batches)
            for (const biome::Placed& Item : Batch.items)
            {
                const double U = Item.x - Field.layout.originX;
                OldFirs += Batch.source == biome::Source::Woods && Batch.kind == woods::OldFir;
                InGap += Batch.layer == biome::Trees && FMath::Abs(U - D.gapU) <= D.gapHalfWidth;
            }
    TestEqual(TEXT("Two old firs at the gate"), OldFirs, 2);
    TestEqual(TEXT("No tree in the forest gap"), InGap, 0);
    TestFalse(TEXT("The default 2x1 field is refused"), corridor::build(genfield::Field()).ok());
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPineCorridorPresets, "HorseGame.PineCorridor.RegisteredPresets",
                                 EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FPineCorridorPresets::RunTest(const FString& Parameters)
{
    BiomeRecipesArt::RegisterPreset(PineCorridorArt::FirsIndex, corridor::firs());
    BiomeRecipesArt::RegisterPreset(PineCorridorArt::MixedIndex, corridor::mixed());
    TestTrue(TEXT("Firs preset by index"), BiomeRecipesArt::PresetByIndex(PineCorridorArt::FirsIndex).name == "CorridorFirs");
    TestTrue(TEXT("Mixed preset by index"), BiomeRecipesArt::PresetByIndex(PineCorridorArt::MixedIndex).name == "CorridorMixed");
    TestTrue(TEXT("Stock presets unchanged"), BiomeRecipesArt::PresetByIndex(1).name == "PineForest");
    return true;
}
#endif
