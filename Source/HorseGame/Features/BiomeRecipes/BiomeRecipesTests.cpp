#include "Features/BiomeRecipes/BiomeRecipesActor.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS
// The same calls as Tools/BiomeRecipes/tests.cpp, through the module that ships them, plus the
// adapter's command line and mesh names.

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBiomeRecipesOrder, "HorseGame.BiomeRecipes.PatchesMatchTheArea",
                                 EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FBiomeRecipesOrder::RunTest(const FString& Parameters)
{
    genfield::Field Field;
    const biome::Recipe Recipe = biome::transect(biome::alpineMeadow(), biome::pineForest(), 300, 1700, {biome::vista()});
    const std::vector<biome::PatchPlan> Area = biome::planArea(Field, Recipe, {0, 0}, {1, 0});
    const biome::PatchPlan Second = biome::plan(Field, Recipe, {1, 0}), First = biome::plan(Field, Recipe, {0, 0});
    if (!TestTrue(TEXT("Planned"), Area.size() == 2 && Area[0].ok() && Area[1].ok() && First.ok() && Second.ok()))
        return false;
    TestTrue(TEXT("Patch 0 alone matches the area"), Area[0].solids == First.solids && Area[0].batches == First.batches);
    TestTrue(TEXT("Patch 1 alone matches the area"), Area[1].solids == Second.solids && Area[1].batches == Second.batches);
    for (const biome::PatchPlan& Plan : Area)
        for (size_t I = 0; I < Plan.solids.size(); ++I)
            for (size_t K = I + 1; K < Plan.solids.size(); ++K)
                TestFalse(TEXT("Solids overlap"), biome::detail::overlaps(Plan.solids[I].footprint, Plan.solids[K].footprint, 0));
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBiomeRecipesFlowers, "HorseGame.BiomeRecipes.FlowersKeepSolids",
                                 EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FBiomeRecipesFlowers::RunTest(const FString& Parameters)
{
    genfield::Field Field;
    biome::Preset Many = biome::pineForest(), None = biome::pineForest();
    Many.flowers = 2;
    None.layers[biome::Flowers] = false;
    for (int32 X = 1; X >= 0; --X)
    {
        const biome::PatchPlan A = biome::plan(Field, biome::single(Many), {X, 0}), B = biome::plan(Field, biome::single(None), {X, 0});
        TestTrue(TEXT("Same solids"), A.solids == B.solids);
        TestEqual(TEXT("No flowers when the layer is missing"), int32(B.count(biome::Flowers)), 0);
    }
    biome::Preset Bad = biome::alpineMeadow();
    Bad.grass = 5;
    const biome::PatchPlan Refused = biome::plan(Field, biome::single(Bad), {0, 0});
    TestTrue(TEXT("Invalid weight refused by name"), !Refused.ok() && Refused.error.find("grass") != std::string::npos);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBiomeRecipesFlags, "HorseGame.BiomeRecipes.CommandLineAndMeshes",
                                 EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FBiomeRecipesFlags::RunTest(const FString& Parameters)
{
    const BiomeRecipesArt::FDefinition D =
        BiomeRecipesArt::FromCommandLine(TEXT("-BiomePreset=dryGrassland -BiomeBlendTo=PineForest -BiomeBlend=500:1500 -BiomeVista=0"));
    TestEqual(TEXT("From"), D.From, uint8(2));
    TestEqual(TEXT("To"), D.To, uint8(1));
    TestEqual(TEXT("Blend from"), D.BlendFrom, 500.f);
    TestEqual(TEXT("Blend to"), D.BlendTo, 1500.f);
    TestFalse(TEXT("No vista"), D.bVista);
    const BiomeRecipesArt::FDefinition Plain = BiomeRecipesArt::FromCommandLine(TEXT(""));
    TestEqual(TEXT("Default preset"), Plain.From, uint8(0));
    TestEqual(TEXT("No blend by default"), Plain.To, BiomeRecipesArt::NoPreset);
    TestTrue(TEXT("Recipe with the sightline"), BiomeRecipesArt::ToRecipe(Plain).overrides.size() == 1);
    biome::Batch Log;
    Log.source = biome::Source::Woods, Log.kind = woods::FallenLog, Log.variant = uint8(woods::Tint::Snow);
    TestEqual(TEXT("Woods mesh"), BiomeRecipesArt::MeshPath(Log),
              FString(TEXT("/Game/Features/WoodlandCover/SM_Woods_FallenLog_Snow.SM_Woods_FallenLog_Snow")));
    biome::Batch Grass;
    Grass.source = biome::Source::Meadow, Grass.kind = meadow::SeedGrass, Grass.variant = 1;
    TestEqual(TEXT("Meadow mesh"), BiomeRecipesArt::MeshPath(Grass),
              FString(TEXT("/Game/Features/MeadowCover/SM_Meadow_SeedGrass_Dry.SM_Meadow_SeedGrass_Dry")));
    return true;
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBiomeRecipesCallerOverrides, "HorseGame.BiomeRecipes.CallerOverridesRoundTrip",
                                 EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FBiomeRecipesCallerOverrides::RunTest(const FString& Parameters)
{
    const std::vector<biome::Override> Mine = {{"A", 100, 200, 900, 250, 320, true, true, false}, {"B", 50, 50, 50, 50, 150, true, false, true}};
    std::vector<biome::Override> Back;
    TestTrue(TEXT("Unpacks its own packing"), BiomeRecipesArt::UnpackOverrides(BiomeRecipesArt::PackOverrides(Mine), Back));
    if (!TestEqual(TEXT("Same count"), int32(Back.size()), int32(Mine.size())))
        return false;
    for (size_t I = 0; I < Mine.size(); ++I)
    {
        const biome::Override &A = Mine[I], &B = Back[I];
        TestTrue(TEXT("Same corridor and classes"), A.u0 == B.u0 && A.v0 == B.v0 && A.u1 == B.u1 && A.v1 == B.v1 && A.halfWidth == B.halfWidth &&
                                                         A.solids == B.solids && A.understory == B.understory && A.groundCover == B.groundCover);
    }
    std::vector<biome::Override> None;
    TestFalse(TEXT("Refuses a partial override"), BiomeRecipesArt::UnpackOverrides(TArray<double>{1, 2, 3}, None));
    return true;
}

#endif
