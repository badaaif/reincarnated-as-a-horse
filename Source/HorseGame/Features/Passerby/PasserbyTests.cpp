#include "Engine/SkeletalMesh.h"
#include "Features/Passerby/Passerby.h"
#include "Features/RideNaqeeb/RideNaqeeb.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS
// Tools/Passerby/tests.cpp covers the manners, poses and shapes offline. These tests cover what
// only Unreal knows: the imported skeletons, the maps and the replicated classes.

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPasserbySkeletons, "HorseGame.Passerby.KicksOnBothHorses",
                                 EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FPasserbySkeletons::RunTest(const FString& Parameters)
{
    for (const TCHAR* Path : {TEXT("/Game/Features/RideNaqeeb/Naqeeb.Naqeeb"), TEXT("/Game/Features/RideNaqeeb/NaqeebBay.NaqeebBay")})
    {
        const auto* Model = LoadObject<USkeletalMesh>(nullptr, Path);
        if (!TestNotNull(Path, Model))
            return false;
        const std::vector<lowpoly::Joint> Rest = UNaqeebMesh::RestJoints(*Model);
        passerby::Kicker Kicker;
        if (!TestTrue(TEXT("Every joint the kick needs exists"), Kicker.setup(Rest)))
            return false;
        // The offline results hold for a hip where Tools/DateGrove/rest-pose.txt has one.
        for (const lowpoly::Joint& Joint : Rest)
            if (Joint.name == "Thigh_L")
                TestEqual(TEXT("Left hip"), FVector(Joint.at.x, Joint.at.y, Joint.at.z), FVector(68.444, 17.333, 142.222), .5);
        TestTrue(TEXT("A calm horse keeps its gait"), Kicker.kick(-1, 0).empty());
        TestFalse(TEXT("A proud one does not"), Kicker.kick(passerby::kStrike, 20).empty());
    }
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPasserbySetup, "HorseGame.Passerby.Setup",
                                 EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FPasserbySetup::RunTest(const FString& Parameters)
{
    TestTrue(TEXT("The arena has a walk"), APasserby::RouteOn(TEXT("UEDPIE_0_Entry")).IsSet());
    TestTrue(TEXT("Pine Valley has a walk"), APasserby::RouteOn(TEXT("PineTrail")).IsSet());
    TestFalse(TEXT("Unchecked maps have none"), APasserby::RouteOn(TEXT("TrailTest")).IsSet());
    TestTrue(TEXT("The tourist replicates"), GetDefault<APasserby>()->GetIsReplicated());
    TestTrue(TEXT("The tourist starts with a phone out"), GetDefault<APasserby>()->GetState().ignoring());
    return true;
}
#endif
