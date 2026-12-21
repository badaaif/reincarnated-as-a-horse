#include "Features/HorseStyles/HorseLook.h"

namespace HorseLook
{
namespace
{
// Linear colours. Coats stay out of the meadow's greens so a horse reads against the grass.
// Tools/HorseStyles/coats.py reads these rows to render the palette, so keep one per line.
const FCoat GCoats[] = {
    {TEXT("BAY"), {0.47f, 0.128f, 0.044f}, {0.148f, 0.055f, 0.042f}, 0, TEXT("A CLASSIC. THE OFFICE APPROVES QUIETLY.")},
    {TEXT("CHESTNUT"), {0.56f, 0.16f, 0.035f}, {0.2f, 0.07f, 0.04f}, 2, TEXT("WARM, SHINY AND SLIGHTLY ROASTED.")},
    {TEXT("PALOMINO"), {0.8f, 0.5f, 0.16f}, {0.35f, 0.2f, 0.1f}, 3, TEXT("GOLDEN. PLEASE DO NOT BITE YOURSELF.")},
    {TEXT("BUCKSKIN"), {0.55f, 0.36f, 0.14f}, {0.1f, 0.06f, 0.05f}, 1, TEXT("RUGGED. SMELLS FAINTLY OF ADVENTURE.")},
    {TEXT("DAPPLE GREY"), {0.34f, 0.35f, 0.38f}, {0.1f, 0.1f, 0.11f}, 4, TEXT("DISTINGUISHED. THE GREY IS NOT FROM STRESS.")},
    {TEXT("MIDNIGHT"), {0.03f, 0.027f, 0.03f}, {0.02f, 0.018f, 0.02f}, 1, TEXT("MYSTERIOUS. HARD TO FIND AFTER DINNER.")},
    {TEXT("CREMELLO"), {0.88f, 0.78f, 0.6f}, {0.6f, 0.35f, 0.3f}, 3, TEXT("LIKE A HORSE MADE OF CUSTARD.")},
    {TEXT("STRAWBERRY ROAN"), {0.55f, 0.28f, 0.24f}, {0.18f, 0.08f, 0.07f}, 0, TEXT("NOT EDIBLE. WE CHECKED.")},
    {TEXT("MOUSE DUN"), {0.2f, 0.19f, 0.18f}, {0.05f, 0.045f, 0.045f}, 1, TEXT("NO MICE WERE HARMED IN THIS COAT.")},
    {TEXT("TUESDAY PURPLE"), {0.3f, 0.08f, 0.55f}, {0.1f, 0.03f, 0.2f}, 6, TEXT("THE HAY VOTED. THE HAY WAS RIGHT.")},
    {TEXT("TRAFFIC CONE"), {1.f, 0.22f, 0.01f}, {0.3f, 0.06f, 0.01f}, 5, TEXT("VISIBLE FROM SPACE. AND FROM THE REAR.")},
    {TEXT("SUSPICIOUS BLUE"), {0.03f, 0.12f, 0.5f}, {0.01f, 0.04f, 0.15f}, 5, TEXT("HORSES ARE NOT BLUE. CARRY ON.")},
};

const FMane GManes[] = {
    {TEXT("ESPRESSO"), {0.038f, 0.018f, 0.027f}, TEXT("DARK ROAST. NO SUGAR.")},
    {TEXT("JET"), {0.01f, 0.01f, 0.012f}, TEXT("BLACKER THAN THE OFFICE COFFEE.")},
    {TEXT("GINGER"), {0.42f, 0.1f, 0.02f}, TEXT("SPICY. WARN THE WIND.")},
    {TEXT("FLAXEN"), {0.92f, 0.8f, 0.55f}, TEXT("SHAMPOO COMMERCIAL ENERGY.")},
    {TEXT("SILVER"), {0.75f, 0.76f, 0.8f}, TEXT("WISE. OR JUST VERY SHINY.")},
    {TEXT("SNOW"), {0.95f, 0.95f, 0.95f}, TEXT("BRIGHT ENOUGH TO READ BY.")},
    {TEXT("BUBBLEGUM"), {0.95f, 0.2f, 0.45f}, TEXT("THE LEGS MATCH. THAT IS THE POINT.")},
    {TEXT("OFFICE LIME"), {0.63f, 1.f, 0.003f}, TEXT("OUR HOUSE COLOUR. YOU HAVE TASTE.")},
};

const FMarking GMarkings[] = {
    {TEXT("WHITE SOCKS & BLAZE"), EMarkingPaint::Fixed, {0.98f, 0.83f, 0.58f}, TEXT("FOUR SOCKS. NONE MISSING. A MIRACLE.")},
    {TEXT("PLAIN"), EMarkingPaint::Coat, {}, TEXT("NO SOCKS. VERY BRAVE IN WINTER.")},
    {TEXT("MATCHING SOCKS"), EMarkingPaint::Mane, {}, TEXT("COORDINATED. YOUR MANE AGREES.")},
    {TEXT("GOLDEN SOCKS"), EMarkingPaint::Fixed, {1.f, 0.55f, 0.08f}, TEXT("FANCY FEET. PLEASE WIPE THEM.")},
};

const FPastLife GPastLives[] = {
    {TEXT("PAPERWORK LOST"), TEXT(""), TEXT("A GOAT ATE YOUR FILE. VERY RELAXING.")},
    {TEXT("ACCOUNTANT"), TEXT("FORMER ACCOUNTANT"), TEXT("HOOVES CANNOT HOLD A PEN. AUDITS ARE NOW EMOTIONAL.")},
    {TEXT("CHEF"), TEXT("FORMER CHEF"), TEXT("YOU WILL BE JUDGED BY HAY. HARSHLY.")},
    {TEXT("PROJECT MANAGER"), TEXT("FORMER PROJECT MANAGER"), TEXT("YOU MAY STILL CALL MEETINGS. NOBODY CAN DECLINE.")},
    {TEXT("WIZARD"), TEXT("FORMER WIZARD"), TEXT("STAFF CONFISCATED. FOUR LEGS ISSUED INSTEAD.")},
    {TEXT("PIGEON"), TEXT("FORMER PIGEON"), TEXT("CONGRATULATIONS ON THE PROMOTION.")},
    {TEXT("INFLUENCER"), TEXT("FORMER INFLUENCER"), TEXT("YOUR FOLLOWERS ARE NOW LITERAL. MOSTLY FLIES.")},
    {TEXT("MAYOR"), TEXT("FORMER MAYOR"), TEXT("DOORWAYS REMAIN NARROW. CAMPAIGN ACCORDINGLY.")},
    {TEXT("FOOD CRITIC"), TEXT("FORMER FOOD CRITIC"), TEXT("ONE-STAR REVIEWS OF HAY ARE NOT ACCEPTED HERE.")},
    {TEXT("DELIVERY DRIVER"), TEXT("FORMER DELIVERY DRIVER"), TEXT("GOOD NEWS: YOU ARE NOW THE VEHICLE.")},
    {TEXT("CAT"), TEXT("FORMER CAT"), TEXT("YOU WILL STILL KNOCK THINGS OVER. BIGGER THINGS.")},
};

const FWear GHead[] = {
    {TEXT("NONE"), {nullptr, nullptr}, TEXT("THE NATURAL LOOK. BOLD.")},
    {TEXT("CROWN"), {TEXT("Crown"), nullptr}, TEXT("ROYALTY. THE OFFICE WILL NEED TO SEE SOME ID.")},
    {TEXT("SOMBRERO"), {TEXT("Sombrero"), nullptr}, TEXT("SHADE FOR ONE HORSE OR TWO SMALL GOATS.")},
    {TEXT("BOWLER"), {TEXT("Bowler"), nullptr}, TEXT("DAPPER. EXTREMELY ACCOUNTING.")},
    {TEXT("DJ HEADPHONES"), {TEXT("Headphones"), nullptr}, TEXT("THE HAY HITS HARDER WITH A BASS LINE.")},
    {TEXT("FLOWER CROWN"), {TEXT("FlowerCrown"), nullptr}, TEXT("SPRING HAS APPROVED THIS REQUEST.")},
};

const FWear GFace[] = {
    {TEXT("NONE"), {nullptr, nullptr}, TEXT("EYES OPEN. SEE EVERYTHING.")},
    {TEXT("GOLD AVIATORS"), {TEXT("Shades"), nullptr}, TEXT("COOL HORSES DO NOT LOOK AT EXPLOSIONS.")},
    {TEXT("SHUTTER SHADES"), {TEXT("ShutterShades"), nullptr}, TEXT("PARTY MODE CANNOT BE DISABLED.")},
    {TEXT("PIXEL SHADES"), {TEXT("PixelShades"), nullptr}, TEXT("DEAL WITH IT.")},
};

const FWear GNeck[] = {
    {TEXT("NONE"), {nullptr, nullptr}, TEXT("A FREE NECK. LONG AND UNBOTHERED.")},
    {TEXT("COWBOY BANDANA"), {TEXT("Bandana"), nullptr}, TEXT("YEEHAW IS NOW YOUR OFFICIAL GREETING.")},
    {TEXT("BELL COLLAR"), {TEXT("BellCollar"), nullptr}, TEXT("EVERYONE WILL KNOW WHERE YOU ARE. ALWAYS.")},
};

const FWear GBack[] = {
    {TEXT("NONE"), {nullptr, nullptr}, TEXT("TRAVELLING LIGHT. NO SNACKS THOUGH.")},
    {TEXT("SADDLEBAGS"), {TEXT("Saddlebags"), nullptr}, TEXT("STORAGE FOR SNACKS AND REGRETS.")},
    {TEXT("BEDROLL"), {TEXT("Bedroll"), nullptr}, TEXT("NAP ANYWHERE. YOU ALREADY DID.")},
    {TEXT("FULL CAMPER"), {TEXT("Saddlebags"), TEXT("Bedroll")}, TEXT("YOU ARE NOW TECHNICALLY A HOUSE.")},
};

const TCHAR* GNames[] = {
    TEXT("BISCUIT"),  TEXT("GERALD"),    TEXT("TURBO OATS"), TEXT("MOONBEAM"),  TEXT("CLOPSWORTH"),
    TEXT("DUCHESS"),  TEXT("NOODLE"),    TEXT("BARLEY"),     TEXT("PEBBLE"),    TEXT("SIR TROTS"),
    TEXT("HAYLEY"),   TEXT("DOUGHNUT"),  TEXT("PICKLES"),    TEXT("THUNDER JR"), TEXT("MARGARET"),
    TEXT("CHAIRMAN NEIGH"), TEXT("WAFFLES"), TEXT("DAVE"),   TEXT("PRINCESS HOOF"), TEXT("CARROT CAKE"),
};

uint8* Field(FHorseLook& Look, EHorseSlot Slot)
{
    switch (Slot)
    {
    case EHorseSlot::Head:
        return &Look.Head;
    case EHorseSlot::Face:
        return &Look.Face;
    case EHorseSlot::Neck:
        return &Look.Neck;
    default:
        return &Look.Back;
    }
}

int32 Pick(FRandomStream& Dice, int32 Count)
{
    return Dice.RandRange(0, Count - 1);
}
} // namespace

TConstArrayView<FCoat> Coats() { return GCoats; }
TConstArrayView<FMane> Manes() { return GManes; }
TConstArrayView<FMarking> Markings() { return GMarkings; }
TConstArrayView<FPastLife> PastLives() { return GPastLives; }
TConstArrayView<const TCHAR*> Names() { return GNames; }

TConstArrayView<FWear> Wear(EHorseSlot Slot)
{
    switch (Slot)
    {
    case EHorseSlot::Head:
        return GHead;
    case EHorseSlot::Face:
        return GFace;
    case EHorseSlot::Neck:
        return GNeck;
    default:
        return GBack;
    }
}

const TCHAR* SlotName(EHorseSlot Slot)
{
    const TCHAR* Labels[] = {TEXT("HEAD"), TEXT("FACE"), TEXT("NECK"), TEXT("BACK")};
    return Labels[FMath::Min<uint8>(static_cast<uint8>(Slot), 3)];
}

uint8 Get(const FHorseLook& Look, EHorseSlot Slot)
{
    return *Field(const_cast<FHorseLook&>(Look), Slot);
}

void Set(FHorseLook& Look, EHorseSlot Slot, uint8 Choice)
{
    *Field(Look, Slot) = Choice;
}

bool IsNameChar(TCHAR C)
{
    return (C >= 'A' && C <= 'Z') || (C >= 'a' && C <= 'z') || (C >= '0' && C <= '9') || C == ' ' || C == '.' ||
           C == '-' || C == '\'';
}

FString CleanName(const FString& Raw)
{
    FString Name;
    for (TCHAR C : Raw)
        if (IsNameChar(C))
            Name.AppendChar(FChar::ToUpper(C));
    Name.TrimStartAndEndInline();
    return Name.Left(MaxName).TrimEnd();
}

bool Check(const FHorseLook& Look, FString& Why)
{
    auto Over = [&Why](int32 Value, int32 Count, const TCHAR* What)
    {
        if (Value < Count)
            return false;
        Why = FString::Printf(TEXT("THE OFFICE HAS NO %s NUMBER %d."), What, Value);
        return true;
    };
    if (Over(Look.PastLife, PastLives().Num(), TEXT("PAST LIFE")) || Over(Look.Coat, Coats().Num(), TEXT("COAT")) ||
        Over(Look.Mane, Manes().Num(), TEXT("MANE")) || Over(Look.Markings, Markings().Num(), TEXT("MARKING")))
        return false;
    for (uint8 Slot = 0; Slot < static_cast<uint8>(EHorseSlot::Num); ++Slot)
    {
        const auto Which = static_cast<EHorseSlot>(Slot);
        if (Over(Get(Look, Which), Wear(Which).Num(), SlotName(Which)))
            return false;
    }
    if (!Look.Name.Equals(CleanName(Look.Name), ESearchCase::CaseSensitive))
    {
        Why = FString::Printf(TEXT("NAMES USE LETTERS, NUMBERS, SPACES AND . - ' UP TO %d."), MaxName);
        return false;
    }
    return true;
}

FLinearColor MarkingColor(const FHorseLook& Look)
{
    const FMarking& Marking = Markings()[FMath::Min<int32>(Look.Markings, Markings().Num() - 1)];
    switch (Marking.Paint)
    {
    case EMarkingPaint::Coat:
        return Coats()[FMath::Min<int32>(Look.Coat, Coats().Num() - 1)].Body;
    case EMarkingPaint::Mane:
        return Manes()[FMath::Min<int32>(Look.Mane, Manes().Num() - 1)].Color;
    default:
        return Marking.Color;
    }
}

FString Title(const FHorseLook& Look)
{
    return PastLives()[FMath::Min<int32>(Look.PastLife, PastLives().Num() - 1)].Title;
}

namespace
{
// First bit and width of each slot in the wardrobe's outfit.
constexpr int32 SlotBits[][2] = {{0, 5}, {5, 3}, {8, 2}, {10, 2}};
} // namespace

uint16 OutfitOf(const FHorseLook& Look)
{
    uint16 Outfit = 0;
    for (uint8 Slot = 0; Slot < static_cast<uint8>(EHorseSlot::Num); ++Slot)
    {
        const int32 Choice = Get(Look, static_cast<EHorseSlot>(Slot));
        if (Choice == 0)
            continue;
        if (static_cast<EHorseSlot>(Slot) == EHorseSlot::Back)
            Outfit |= static_cast<uint16>(Choice << SlotBits[Slot][0]);
        else
            Outfit |= static_cast<uint16>(1 << (SlotBits[Slot][0] + Choice - 1));
    }
    return Outfit;
}

void WearOutfit(FHorseLook& Look, uint16 Outfit)
{
    for (uint8 Slot = 0; Slot < static_cast<uint8>(EHorseSlot::Num); ++Slot)
    {
        const auto Which = static_cast<EHorseSlot>(Slot);
        const int32 Bits = (Outfit >> SlotBits[Slot][0]) & ((1 << SlotBits[Slot][1]) - 1);
        int32 Choice = 0;
        if (Which == EHorseSlot::Back)
            Choice = Bits;
        else if (Bits && !(Bits & (Bits - 1)))
            Choice = 1 + FMath::FloorLog2(Bits);
        Set(Look, Which, Choice < Wear(Which).Num() ? Choice : 0);
    }
}

FHorseLook Random(FRandomStream& Dice)
{
    FHorseLook Look;
    Look.PastLife = Pick(Dice, PastLives().Num());
    Look.Coat = Pick(Dice, Coats().Num());
    Look.Mane = Dice.FRand() < .6f ? Coats()[Look.Coat].Mane : Pick(Dice, Manes().Num());
    Look.Markings = Pick(Dice, Markings().Num());
    for (uint8 Slot = 0; Slot < static_cast<uint8>(EHorseSlot::Num); ++Slot)
    {
        const auto Which = static_cast<EHorseSlot>(Slot);
        // About half the slots stay empty, so a surprise rarely looks like a jumble sale.
        Set(Look, Which, Dice.FRand() < .5f ? 0 : 1 + Pick(Dice, Wear(Which).Num() - 1));
    }
    Look.Name = Names()[Pick(Dice, Names().Num())];
    return Look;
}
} // namespace HorseLook
