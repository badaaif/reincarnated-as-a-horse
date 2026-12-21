#include "Features/StreamFord/StreamFordActor.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS
// The engine build runs the same calls as Tools/StreamFord/tests.cpp through the module that ships
// them, plus the adapter's own translation.

namespace
{
genfield::Field StreamTestField(int32 X, int32 Y)
{
    genfield::Field F;
    F.layout.patchesX = X, F.layout.patchesY = Y;
    return F;
}
} // namespace

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FStreamFordFits, "HorseGame.StreamFord.AuthoredStreamFits",
                                 EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FStreamFordFits::RunTest(const FString& Parameters)
{
    const genfield::Field Field = StreamTestField(3, 2);
    const stream::Built Built = stream::build(Field, StreamFordArt::DesignFor(Field, {}, nullptr));
    if (!TestTrue(TEXT("3 x 2 builds"), Built.ok()))
        return false;
    TestTrue(TEXT("The bed stays above the arena floor"), Built.ground->lowestBed() >= 5);
    const genfield::Field Small = StreamTestField(2, 1);
    TestFalse(TEXT("2 x 1 is refused"), stream::build(Small, StreamFordArt::DesignFor(Small, {}, nullptr)).ok());
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FStreamFordWade, "HorseGame.StreamFord.FordIsWadeableUnlessClosed",
                                 EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FStreamFordWade::RunTest(const FString& Parameters)
{
    const genfield::Field Field = StreamTestField(3, 2);
    for (int32 Closed = 0; Closed < 2; ++Closed)
    {
        StreamFordArt::FRequest Request;
        Request.bClosed = Closed == 1;
        const stream::Built Built = stream::build(Field, StreamFordArt::DesignFor(Field, Request, nullptr));
        if (!TestTrue(TEXT("Built"), Built.ok()))
            return false;
        const stream::Ground& G = *Built.ground;
        double Deepest = 0;
        for (double K = -200; K <= 200; K += 5)
        {
            const stream::Water W = G.water(G.fordX() + G.acrossX() * K, G.fordY() + G.acrossY() * K);
            if (W.wet)
                Deepest = FMath::Max(Deepest, W.depth);
        }
        if (Closed)
            TestTrue(TEXT("A closed ford is too deep to wade"), Deepest > G.design().wadeLimit);
        else
            TestTrue(TEXT("The open ford is wadeable"), Deepest > 5 && Deepest <= G.design().wadeLimit);
    }
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FStreamFordSections, "HorseGame.StreamFord.WaterSectionsMatchTheSheet",
                                 EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FStreamFordSections::RunTest(const FString& Parameters)
{
    const genfield::Field Field = StreamTestField(3, 2);
    const stream::Built Built = stream::build(Field, StreamFordArt::DesignFor(Field, {}, nullptr));
    if (!TestTrue(TEXT("Built"), Built.ok()))
        return false;
    size_t PerPatch = 0;
    for (int32 J = 0; J < 2; ++J)
        for (int32 I = 0; I < 3; ++I)
        {
            const auto Sheet = stream::waterSheet(*Built.ground, genfield::patchRegion(Built.field, I, J));
            TArray<FVector> Vertices, Normals;
            TArray<int32> Triangles;
            TArray<FColor> Colours;
            StreamFordArt::ToSection(Sheet, Vertices, Triangles, Normals, Colours);
            TestEqual(TEXT("One vertex per sheet vertex"), Vertices.Num(), int32(Sheet.size()));
            TestEqual(TEXT("Every vertex in a triangle"), Triangles.Num(), int32(Sheet.size()));
            PerPatch += Sheet.size();
        }
    TestEqual(TEXT("Patches add up to the whole sheet"), int64(PerPatch), int64(stream::waterSheet(*Built.ground, genfield::fixtureRegion(Built.field)).size()));
    TestTrue(TEXT("Same inputs, same digest"), stream::digest(*Built.ground) ==
                                                  stream::digest(*stream::build(Field, StreamFordArt::DesignFor(Field, {}, nullptr)).ground));
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FStreamFordCommandLine, "HorseGame.StreamFord.CommandLine",
                                 EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FStreamFordCommandLine::RunTest(const FString& Parameters)
{
    const StreamFordArt::FRequest R = StreamFordArt::FromCommandLine(TEXT("-StreamSeed=9 -StreamFordShift=-50 -StreamClosed -StreamFlood=90"));
    TestEqual(TEXT("Seed"), R.Seed, uint32(9));
    TestEqual(TEXT("Ford shift"), R.FordShift, -50.f);
    TestTrue(TEXT("Closed"), R.bClosed);
    TestEqual(TEXT("Flood clamps to the containable maximum"), R.Flood, float(stream::kFloodMax));
    const StreamFordArt::FRequest Plain = StreamFordArt::FromCommandLine(TEXT("-PastureFeatures=StreamFord"));
    TestFalse(TEXT("Open by default"), Plain.bClosed);
    return true;
}
#endif
