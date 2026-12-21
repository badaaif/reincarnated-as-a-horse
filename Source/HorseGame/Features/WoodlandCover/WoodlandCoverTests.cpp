#include "Features/WoodlandCover/WoodlandCoverActor.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS
// The same planner calls as Tools/WoodlandCover/tests.cpp, through the module that ships them.

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWoodlandCoverStable, "HorseGame.WoodlandCover.TintKeepsTrunks",
                                 EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FWoodlandCoverStable::RunTest(const FString& Parameters)
{
    genfield::Field Field;
    Field.layout.patchesY = 2;
    woods::Preset Snow = woods::showcase();
    Snow.tint = woods::Tint::Snow;
    Snow.crownDetailDistance = 900;
    int32 Solid = 0, Firs = 0;
    for (int32 Index = 3; Index >= 0; --Index)
    {
        const genfield::PatchId Patch{Index % 2, Index / 2};
        const woods::PatchWoods A = woods::plan(Field, woods::showcase(), Patch), B = woods::plan(Field, Snow, Patch);
        if (!TestTrue(TEXT("Planned"), A.ok() && B.ok()))
            return false;
        TestTrue(TEXT("Same items and footprints in any tint"), A.items == B.items);
        for (const woods::Item& Item : A.items)
        {
            Solid += Item.footprint.solid != woods::Solid::None;
            Firs += Item.kind == woods::OldFir;
            TestEqual(TEXT("Clear of the keep-out"), genfield::sample(Field, Item.x, Item.y).exclusion, 0.0);
        }
    }
    TestEqual(TEXT("The open pair of old firs"), Firs, 2);
    TestTrue(TEXT("Solid trunks and logs"), Solid > 10);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWoodlandCoverDensity, "HorseGame.WoodlandCover.PresetsControlDensity",
                                 EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FWoodlandCoverDensity::RunTest(const FString& Parameters)
{
    // A candidate yields only to trees that stand, so the grove grows more trees than the open pair.
    int32 Open = 0, Grove = 0;
    for (uint64 Seed = 0; Seed < 6; ++Seed)
    {
        genfield::Field Field;
        Field.seed = Seed;
        Field.layout.patchesY = 2;
        for (int32 Index = 0; Index < 4; ++Index)
        {
            const genfield::PatchId Patch{Index % 2, Index / 2};
            for (const woods::Item& Item : woods::plan(Field, woods::openPair(), Patch).items)
                Open += Item.kind < woods::kTreeKinds && Item.kind != woods::OldFir && Item.footprint.solid != woods::Solid::None;
            for (const woods::Item& Item : woods::plan(Field, woods::grove(), Patch).items)
                Grove += Item.kind < woods::kTreeKinds && Item.kind != woods::OldFir && Item.footprint.solid != woods::Solid::None;
        }
    }
    TestTrue(FString::Printf(TEXT("Grove %d trees against open pair %d"), Grove, Open), Grove > Open);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWoodlandCoverFlags, "HorseGame.WoodlandCover.MeshesAndFlags",
                                 EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FWoodlandCoverFlags::RunTest(const FString& Parameters)
{
    TestEqual(TEXT("Mesh path"), WoodlandCoverArt::MeshPath(woods::FallenLog, woods::Tint::Snow),
              FString(TEXT("/Game/Features/WoodlandCover/SM_Woods_FallenLog_Snow.SM_Woods_FallenLog_Snow")));
    TestEqual(TEXT("Grove"), WoodlandCoverArt::PresetFromCommandLine(TEXT("-WoodlandPreset=grove")), uint8(2));
    TestEqual(TEXT("Autumn"), WoodlandCoverArt::TintFromCommandLine(TEXT("-WoodlandTint=Autumn")), uint8(1));
    TestEqual(TEXT("Defaults"), WoodlandCoverArt::PresetFromCommandLine(TEXT("")), uint8(0));
    return true;
}
#endif
