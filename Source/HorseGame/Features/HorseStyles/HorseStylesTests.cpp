#include "Features/HorseStyles/HorseLook.h"
#include "Features/HorseStyles/HorseLookSave.h"
#include "Features/HorseStyles/HorseStyles.h"
#include "Features/RideNaqeeb/RideNaqeeb.h"
#include "Engine/SkeletalMesh.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInterface.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHorseLookCatalog, "HorseGame.HorseStyles.Catalog",
                                 EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHorseLookCatalog::RunTest(const FString&)
{
    using namespace HorseLook;
    FString Why;
    TestTrue(TEXT("Naqeeb's own look is valid"), Check(FHorseLook(), Why));
    TestTrue(TEXT("Twelve coats"), Coats().Num() >= 12);
    for (const FCoat& Coat : Coats())
        TestTrue(FString::Printf(TEXT("%s has a known mane"), Coat.Name), Coat.Mane < Manes().Num());
    // Every option fits in a byte and every slot starts with nothing to wear.
    for (uint8 Slot = 0; Slot < static_cast<uint8>(EHorseSlot::Num); ++Slot)
    {
        const auto Choices = HorseLook::Wear(static_cast<EHorseSlot>(Slot));
        TestTrue(TEXT("Slot has choices"), Choices.Num() > 1 && Choices.Num() < 256);
        TestEqual(TEXT("First choice is none"), FString(Choices[0].Name), FString(TEXT("NONE")));
        TestTrue(TEXT("None wears nothing"), !Choices[0].Assets[0] && !Choices[0].Assets[1]);
        for (int32 I = 1; I < Choices.Num(); ++I)
            TestNotNull(Choices[I].Name, Choices[I].Assets[0]);
    }
    for (const FPastLife& Life : PastLives())
        TestTrue(FString::Printf(TEXT("%s title fits"), Life.Name), FCString::Strlen(Life.Title) <= 30);
    for (const TCHAR* Name : Names())
        TestEqual(FString::Printf(TEXT("%s is a clean name"), Name), CleanName(Name), FString(Name));
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHorseLookRules, "HorseGame.HorseStyles.Rules",
                                 EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHorseLookRules::RunTest(const FString&)
{
    using namespace HorseLook;
    FString Why;
    auto Refused = [&](FHorseLook Look, const TCHAR* What)
    {
        Why.Empty();
        TestFalse(What, Check(Look, Why));
        TestFalse(FString::Printf(TEXT("%s explains itself"), What), Why.IsEmpty());
    };
    FHorseLook Look;
    Look.Coat = Coats().Num();
    Refused(Look, TEXT("Unknown coat"));
    Look = FHorseLook();
    Look.Mane = 255;
    Refused(Look, TEXT("Unknown mane"));
    Look = FHorseLook();
    Look.Markings = Markings().Num();
    Refused(Look, TEXT("Unknown marking"));
    Look = FHorseLook();
    Look.PastLife = PastLives().Num();
    Refused(Look, TEXT("Unknown past life"));
    for (uint8 Slot = 0; Slot < static_cast<uint8>(EHorseSlot::Num); ++Slot)
    {
        Look = FHorseLook();
        Set(Look, static_cast<EHorseSlot>(Slot), Wear(static_cast<EHorseSlot>(Slot)).Num());
        Refused(Look, SlotName(static_cast<EHorseSlot>(Slot)));
    }
    Look = FHorseLook();
    Look.Name = TEXT("biscuit");
    Refused(Look, TEXT("Lower case name"));
    Look.Name = TEXT("ABCDEFGHIJKLMNOPQ");
    Refused(Look, TEXT("Seventeen letters"));
    Look.Name = TEXT("<B>HAY</B>");
    Refused(Look, TEXT("Markup"));
    Look.Name = TEXT(" GERALD");
    Refused(Look, TEXT("Leading space"));
    Look.Name = TEXT("SIR TROTS-A-LOT'S");
    Refused(Look, TEXT("Seventeen with an apostrophe"));
    Look.Name = TEXT("SIR TROTS-A-LOT");
    TestTrue(TEXT("Spaces, dashes and apostrophes"), Check(Look, Why));

    TestEqual(TEXT("Clean name"), CleanName(TEXT("  sir <b>trots</b>  ")), FString(TEXT("SIR BTROTSB")));
    TestEqual(TEXT("Clean long name"), CleanName(TEXT("abcdefghijklmnop qrs")), FString(TEXT("ABCDEFGHIJKLMNOP")));
    TestEqual(TEXT("Clean trailing space at the limit"), CleanName(TEXT("ABCDEFGHIJKLMNO PQ")),
              FString(TEXT("ABCDEFGHIJKLMNO")));

    // Plain markings follow the coat. Matching socks follow the mane.
    Look = FHorseLook();
    Look.Coat = 9;
    Look.Mane = 6;
    Look.Markings = 1;
    TestEqual(TEXT("Plain"), MarkingColor(Look), Coats()[9].Body);
    Look.Markings = 2;
    TestEqual(TEXT("Matching"), MarkingColor(Look), Manes()[6].Color);
    TestEqual(TEXT("No past life, no title"), Title(FHorseLook()), FString());
    Look.PastLife = 1;
    TestEqual(TEXT("Accountant title"), Title(Look), FString(TEXT("FORMER ACCOUNTANT")));

    // Surprises are always valid and repeatable from a seed.
    for (int32 Seed = 0; Seed < 300; ++Seed)
    {
        FRandomStream A(Seed), B(Seed);
        const FHorseLook Surprise = Random(A);
        if (!TestTrue(FString::Printf(TEXT("Surprise %d is valid"), Seed), Check(Surprise, Why)))
            break;
        TestTrue(TEXT("Same seed, same surprise"), Surprise == Random(B));
    }
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHorseLookSaveRoundTrip, "HorseGame.HorseStyles.Save",
                                 EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHorseLookSaveRoundTrip::RunTest(const FString&)
{
    // In memory, so a player's real save is untouched.
    FRandomStream Dice(7);
    auto* Save = Cast<UHorseLookSave>(UGameplayStatics::CreateSaveGameObject(UHorseLookSave::StaticClass()));
    Save->Look = HorseLook::Random(Dice);
    Save->Look.bClassic = true;
    TArray<uint8> Bytes;
    if (!TestTrue(TEXT("Saved"), UGameplayStatics::SaveGameToMemory(Save, Bytes)))
        return false;
    const auto* Loaded = Cast<UHorseLookSave>(UGameplayStatics::LoadGameFromMemory(Bytes));
    return TestNotNull(TEXT("Loaded"), Loaded) && TestTrue(TEXT("Same look"), Loaded->Look == Save->Look);
}

// The office's slots must name the same meshes as the wardrobe's outfit bits.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHorseLookOutfit, "HorseGame.HorseStyles.Outfit",
                                 EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHorseLookOutfit::RunTest(const FString&)
{
    using namespace HorseLook;
    TestEqual(TEXT("Naqeeb wears nothing"), static_cast<int32>(OutfitOf(FHorseLook())), 0);
    for (uint8 Slot = 0; Slot < static_cast<uint8>(EHorseSlot::Num); ++Slot)
    {
        const auto Which = static_cast<EHorseSlot>(Slot);
        for (int32 Choice = 0; Choice < Wear(Which).Num(); ++Choice)
        {
            FHorseLook Look;
            Set(Look, Which, Choice);
            const uint16 Outfit = OutfitOf(Look);
            TArray<FString> Bits, Assets;
            for (int32 Bit = 0; Bit < UHorseStylesFeature::StyleCount; ++Bit)
                if (Outfit & (1 << Bit))
                    Bits.Add(UHorseStylesFeature::StyleName(Bit));
            for (const TCHAR* Asset : Wear(Which)[Choice].Assets)
                if (Asset)
                    Assets.Add(Asset);
            TestEqual(Wear(Which)[Choice].Name, FString::Join(Bits, TEXT(",")), FString::Join(Assets, TEXT(",")));
            FHorseLook Back;
            WearOutfit(Back, Outfit);
            TestEqual(TEXT("Outfit reads back"), static_cast<int32>(Get(Back, Which)), Choice);
        }
    }
    FHorseLook Probe;
    WearOutfit(Probe, 0xd21);
    TestTrue(TEXT("The wardrobe probe's outfit"), Probe.Head == 1 && Probe.Face == 1 && Probe.Neck == 1 && Probe.Back == 3);
    return true;
}

// Checks Naqeeb's paintable materials and the Coat import. Coat fails until import_styles.py has run.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHorseLookPaint, "HorseGame.HorseStyles.Paint",
                                 EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHorseLookPaint::RunTest(const FString&)
{
    const USkeletalMesh* Naqeeb = GetDefault<URideNaqeebFeature>()->Model.Get();
    if (!TestNotNull(TEXT("Naqeeb"), Naqeeb))
        return false;
    for (const TCHAR* Key : {TEXT("Copper"), TEXT("Espresso"), TEXT("Ivory"), TEXT("Velvet")})
        TestTrue(Key, Naqeeb->GetMaterials().ContainsByPredicate(
                          [Key](const FSkeletalMaterial& Slot)
                          {
                              return Slot.MaterialSlotName.ToString().Contains(Key) ||
                                     (Slot.MaterialInterface && Slot.MaterialInterface->GetName().Contains(Key));
                          }));
    auto* Feature = NewObject<UHorseStylesFeature>(GetTransientPackage());
    const auto* Classic = GetDefault<URideNaqeebFeature>()->ClassicModel.Get();
    if (TestNotNull(TEXT("Classic model"), Classic))
    {
        TestTrue(TEXT("Distinct silhouettes"), Classic != Naqeeb);
        TestTrue(TEXT("Same wardrobe rig"), Classic->GetSkeleton() == Naqeeb->GetSkeleton());
    }
    TestNotNull(TEXT("Coat material"), Feature->CoatMaterial());
    return true;
}

#endif
