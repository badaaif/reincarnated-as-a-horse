#include "Features/PlanetGround/PlanetGroundActor.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS
// The engine build runs the same calls as Tools/PlanetGround/tests.cpp through the module that
// ships them. Depth 3 keeps each test well under a second.

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPlanetGroundSameSnapshot, "HorseGame.PlanetGround.SameSnapshotSameGround",
                                 EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FPlanetGroundSameSnapshot::RunTest(const FString& Parameters)
{
    // Two peers simulate the same request independently, as server and client do.
    const planetground::Snapshot A = planetground::simulate(73, 3, 120), B = planetground::simulate(73, 3, 120);
    TestTrue(TEXT("World digests match"), planetground::digest(A) == planetground::digest(B));
    const planetground::Anchor Where = planetground::temperate(A);
    const planetground::Placed PA = planetground::place(A, Where), PB = planetground::place(B, Where);
    if (!TestTrue(TEXT("Placed"), PA.ok() && PB.ok()))
        return false;
    const genfield::Field FA = planetground::toArena(PA.field), FB = planetground::toArena(PB.field);
    const uint64 SumA = genfield::checksum(genfield::build(FA, genfield::fixtureRegion(FA)));
    const uint64 SumB = genfield::checksum(genfield::build(FB, genfield::fixtureRegion(FB)));
    TestTrue(TEXT("Arena field checksums match"), SumA == SumB);
    TestTrue(TEXT("Arena seeds match"), FA.seed == FB.seed);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPlanetGroundArena, "HorseGame.PlanetGround.ArenaMeetsTheFloor",
                                 EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FPlanetGroundArena::RunTest(const FString& Parameters)
{
    const planetground::Snapshot Snap = planetground::simulate(73, 3, 120);
    const planetground::Placed Placed = planetground::place(Snap, planetground::temperate(Snap));
    if (!TestTrue(TEXT("Placed"), Placed.ok()))
        return false;
    const genfield::Field Field = planetground::toArena(Placed.field);
    const genfield::Surface Surface = genfield::build(Field, genfield::fixtureRegion(Field));
    if (!TestTrue(TEXT("Built"), Surface.ok()))
        return false;
    const int64 W = genfield::cellsPerPatch(Field.layout) * Field.layout.patchesX, D = genfield::cellsPerPatch(Field.layout) * Field.layout.patchesY;
    double Low = 1e18, Rim = 0;
    for (const double H : Surface.heights)
        Low = FMath::Min(Low, H);
    for (int64 I = 0; I <= W; ++I)
        Rim = FMath::Max(Rim, FMath::Max(FMath::Abs(Surface.corner(I, 0) - Field.layout.baseZ), FMath::Abs(Surface.corner(I, D) - Field.layout.baseZ)));
    TestTrue(TEXT("Never below the arena's base height"), Low >= Field.layout.baseZ - 1e-9);
    TestTrue(TEXT("Meets the floor at the rim"), Rim < 1e-6);
    // The arena framing reads the planet's own weights.
    const auto& Framed = static_cast<const planetground::ArenaGround&>(*Field.ground);
    genfield::Sample Direct;
    const double X = Field.layout.originX + 1100, Y = Field.layout.originY + 400;
    Framed.planet().weights(Framed.planetX(X), Framed.planetY(Y), Direct);
    const genfield::Sample Seen = genfield::sample(Field, X, Y);
    TestEqual(TEXT("Soil"), Seen.soil, Direct.soil);
    TestEqual(TEXT("Wetness"), Seen.wetness, Direct.wetness);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPlanetGroundRefuses, "HorseGame.PlanetGround.RefusesBadInput",
                                 EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FPlanetGroundRefuses::RunTest(const FString& Parameters)
{
    const planetground::Snapshot Snap = planetground::simulate(73, 3, 60);
    TestFalse(TEXT("No world"), planetground::place({}, {0, 0, 0}).ok());
    TestFalse(TEXT("Face 7"), planetground::place(Snap, {7, 0, 0}).ok());
    TestFalse(TEXT("Off the face"), planetground::place(Snap, {0, 1.5, 0}).ok());
    int32 Sea = INDEX_NONE;
    for (int32 I = 0; I < Snap.world->size() && Sea == INDEX_NONE; ++I)
        if (Snap.world->cells[size_t(I)].h < -1500)
            Sea = I;
    if (Sea != INDEX_NONE)
    {
        const planetground::Placed Wet = planetground::place(Snap, planetground::surfaceOf(Snap.world->grid.points[size_t(Sea)]));
        TestFalse(TEXT("Deep sea"), Wet.ok());
    }
    const PlanetGroundArt::FRequest Request = PlanetGroundArt::FromCommandLine(TEXT("-PlanetSeed=9 -PlanetStep=50 -PlanetAnchor=2,0.25,-0.5"));
    TestTrue(TEXT("Seed"), Request.Seed == 9u);
    TestTrue(TEXT("Step"), Request.Step == 50);
    TestTrue(TEXT("Anchor"), Request.bHasAnchor && Request.Anchor.face == 2 && Request.Anchor.u == 0.25 && Request.Anchor.v == -0.5);
    return true;
}
#endif
