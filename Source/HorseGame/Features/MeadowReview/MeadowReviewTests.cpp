#include "Features/BiomeRecipes/BiomeRecipesActor.h"
#include "Features/GenerationField/GenerationField.h"
#include "Features/MeadowReview/MeadowReviewFeature.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS
// The engine build runs the same calls as Tools/MeadowReview/tests.cpp through the module that ships
// them, plus what only the adapter does: packing the layout and clearings for replication, reading
// its flags and placing horses.

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMeadowReviewSafe, "HorseGame.MeadowReview.StartsLineupAndRouteAreClear",
                                 EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FMeadowReviewSafe::RunTest(const FString& Parameters)
{
    const review::Scene Scene = review::plan();
    if (!TestTrue(TEXT("Plans"), Scene.ok()))
        return false;
    for (const std::string& Problem : review::checkStarts(Scene))
        AddError(UTF8_TO_TCHAR(Problem.c_str()));
    for (const std::string& Problem : review::checkLineup(Scene))
        AddError(UTF8_TO_TCHAR(Problem.c_str()));
    for (const std::string& Problem : review::checkRoute(Scene).problems)
        AddError(UTF8_TO_TCHAR(Problem.c_str()));
    TestTrue(TEXT("Some solids at the edges"), Scene.solids.size() > 20);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMeadowReviewReplicates, "HorseGame.MeadowReview.LayoutAndClearingsReplicate",
                                 EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FMeadowReviewReplicates::RunTest(const FString& Parameters)
{
    // What a client rebuilds from the replicated arrays must be the server's field and recipe.
    const genfield::Field Server = review::field();
    genfield::Field Client;
    Client.seed = Server.seed;
    Client.preset = Server.preset;
    TestTrue(TEXT("Layout unpacks"), GenerationFieldMesh::UnpackLayout(GenerationFieldMesh::PackLayout(Server.layout), Client.layout));
    Client.layout.patchesX = Server.layout.patchesX, Client.layout.patchesY = Server.layout.patchesY;
    const genfield::Region Patch = genfield::patchRegion(Server, 3, 4);
    TestTrue(TEXT("Same ground"), genfield::checksum(genfield::build(Client, Patch)) == genfield::checksum(genfield::build(Server, Patch)));

    BiomeRecipesArt::FDefinition Definition;
    Definition.From = MeadowReviewArt::BiomePresetIndex();
    Definition.To = BiomeRecipesArt::NoPreset;
    Definition.bVista = false;
    biome::Recipe Rebuilt = BiomeRecipesArt::ToRecipe(Definition);
    TestTrue(TEXT("Clearings unpack"), BiomeRecipesArt::UnpackOverrides(BiomeRecipesArt::PackOverrides(review::recipe().overrides), Rebuilt.overrides));
    const biome::PatchPlan A = biome::plan(Server, review::recipe(Server), {2, 4});
    const biome::PatchPlan B = biome::plan(Client, Rebuilt, {2, 4});
    TestTrue(TEXT("Same solids from the replicated recipe"), A.ok() && B.ok() && A.solids == B.solids);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMeadowReviewOptIn, "HorseGame.MeadowReview.OptInOnly",
                                 EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FMeadowReviewOptIn::RunTest(const FString& Parameters)
{
    // Normal play: nothing staged, no capture framing, no conflicts.
    const MeadowReviewArt::FOptions None = MeadowReviewArt::FromCommandLine(TEXT("-PastureFeatures=RideNaqeeb,HorseStyles"));
    TestFalse(TEXT("No staging by default"), None.bStage);
    TestFalse(TEXT("No capture framing by default"), None.bCapture);
    TestFalse(TEXT("No rejoin check by default"), None.bLate);
    const MeadowReviewArt::FOptions All = MeadowReviewArt::FromCommandLine(TEXT("-MeadowReviewStage -MeadowReviewCapture -MeadowReviewLate"));
    TestTrue(TEXT("Each flag reads"), All.bStage && All.bCapture && All.bLate);
    TestEqual(TEXT("Review alone"), MeadowReviewArt::Conflicts(TEXT("-PastureFeatures=MeadowReview,MeadowLight,HorseStyles")).Num(), 0);
    TestEqual(TEXT("Refuses a second field and farm"),
              MeadowReviewArt::Conflicts(TEXT("-PastureFeatures=MeadowReview,GenerationField,MeadowFarm")).Num(), 2);
    TestEqual(TEXT("Refuses to run beside the Paddock, which builds the same scene"),
              MeadowReviewArt::Conflicts(TEXT("-PastureFeatures=MeadowReview,Paddock")).Num(), 1);
    // UPastureFeature::ShouldCreateSubsystem creates a feature when it is on by default or listed.
    const UMeadowReviewFeature* Feature = GetDefault<UMeadowReviewFeature>();
    TestFalse(TEXT("The review is not on by default"), Feature->IsEnabledByDefault());
    TestEqual(TEXT("Listed by its own name"), Feature->FeatureName(), FString(TEXT("MeadowReview")));
    TestFalse(TEXT("Normal play does not list it"), UPastureFeature::IsListed(TEXT("RideNaqeeb,HorseStyles,MeadowLight"), Feature->FeatureName()));
    TestTrue(TEXT("A review session lists it"), UPastureFeature::IsListed(TEXT("RideNaqeeb, meadowreview"), Feature->FeatureName()));
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMeadowReviewSlots, "HorseGame.MeadowReview.SlotsStandOnTheField",
                                 EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FMeadowReviewSlots::RunTest(const FString& Parameters)
{
    const genfield::Field Field = review::field();
    for (int32 Slot = 0; Slot < int32(review::starts().size()); ++Slot)
        for (const bool bStage : {false, true})
        {
            const FTransform At = MeadowReviewArt::SlotTransform(Slot, bStage);
            const double Ground = genfield::surfaceHeight(Field, At.GetLocation().X, At.GetLocation().Y);
            TestTrue(TEXT("Capsule just above the ground"), FMath::IsNearlyEqual(At.GetLocation().Z - Ground, review::kCapsuleHalfHeight + 5, 0.01));
        }
    TestTrue(TEXT("Staged first slot is the reference horse"),
             FMath::IsNearlyEqual(double(MeadowReviewArt::SlotTransform(0, true).Rotator().Yaw), review::lineup()[0].yaw, 0.01));
    const review::Camera Capture = review::captureCamera();
    const review::Framing Frame = review::frame(Capture);
    TestTrue(TEXT("Capture framing hits the reference lines"),
             FMath::Abs(Frame.ears - review::kEarsLine) < 0.005 && FMath::Abs(Frame.hoof - review::kHoofLine) < 0.005);
    return true;
}

#endif
