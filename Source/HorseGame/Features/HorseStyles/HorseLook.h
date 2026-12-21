#pragma once

#include "CoreMinimal.h"
#include "HorseLook.generated.h"

// Everything another rider can see of your horse. Each number indexes a catalog in HorseLook.cpp.
// Zero everywhere is Naqeeb as imported: a bay with white socks, nothing to wear and no name.
USTRUCT()
struct FHorseLook
{
    GENERATED_BODY()

    UPROPERTY()
    uint8 PastLife = 0;

    UPROPERTY()
    uint8 Coat = 0;

    UPROPERTY()
    bool bClassic = false;

    // Mane, tail and lower legs share one paint, like the points of a bay.
    UPROPERTY()
    uint8 Mane = 0;

    UPROPERTY()
    uint8 Markings = 0;

    UPROPERTY()
    uint8 Head = 0;

    UPROPERTY()
    uint8 Face = 0;

    UPROPERTY()
    uint8 Neck = 0;

    UPROPERTY()
    uint8 Back = 0;

    // Upper case, at most HorseLook::MaxName characters. Empty shows no name tag.
    UPROPERTY()
    FString Name;

    bool operator==(const FHorseLook& Other) const
    {
        return bClassic == Other.bClassic && PastLife == Other.PastLife && Coat == Other.Coat && Mane == Other.Mane && Markings == Other.Markings &&
               Head == Other.Head && Face == Other.Face && Neck == Other.Neck && Back == Other.Back &&
               Name.Equals(Other.Name, ESearchCase::CaseSensitive);
    }
    bool operator!=(const FHorseLook& Other) const { return !(*this == Other); }
};

// The four places a horse can wear something. Each holds at most one choice.
enum class EHorseSlot : uint8
{
    Head,
    Face,
    Neck,
    Back,
    Num
};

namespace HorseLook
{
constexpr int32 MaxName = 16;

struct FCoat
{
    const TCHAR* Name;
    FLinearColor Body;
    FLinearColor Muzzle;
    uint8 Mane; // the mane this coat usually comes with
    const TCHAR* Quip;
};

struct FMane
{
    const TCHAR* Name;
    FLinearColor Color;
    const TCHAR* Quip;
};

enum class EMarkingPaint : uint8
{
    Fixed,
    Coat,
    Mane
};

// The blaze and socks share one material on Naqeeb.
struct FMarking
{
    const TCHAR* Name;
    EMarkingPaint Paint;
    FLinearColor Color; // for Fixed
    const TCHAR* Quip;
};

struct FPastLife
{
    const TCHAR* Name;
    const TCHAR* Title; // shown under the name tag, empty for none
    const TCHAR* Quip;
};

// Something to wear. Assets name SK_Style_<Asset> meshes in Content/Features/HorseStyles; the
// saddlebags and bedroll fit together, so one choice may wear two. The wardrobe stores the same
// choices as outfit bits: see OutfitOf.
struct FWear
{
    const TCHAR* Name;
    const TCHAR* Assets[2];
    const TCHAR* Quip;
};

TConstArrayView<FCoat> Coats();
TConstArrayView<FMane> Manes();
TConstArrayView<FMarking> Markings();
TConstArrayView<FPastLife> PastLives();
// Choice 0 of every slot is "NONE".
TConstArrayView<FWear> Wear(EHorseSlot Slot);
// Names the office suggests.
TConstArrayView<const TCHAR*> Names();
const TCHAR* SlotName(EHorseSlot Slot);

uint8 Get(const FHorseLook& Look, EHorseSlot Slot);
void Set(FHorseLook& Look, EHorseSlot Slot, uint8 Choice);

// Letters A-Z, digits, spaces and . - '
bool IsNameChar(TCHAR C);
// Upper case, allowed characters only, trimmed and at most MaxName long.
FString CleanName(const FString& Raw);

// The server's rule for a look it will show to everyone. Why explains a refusal to the player.
bool Check(const FHorseLook& Look, FString& Why);

FLinearColor MarkingColor(const FHorseLook& Look);
FString Title(const FHorseLook& Look);

// A complete, valid look. Coats keep their usual mane more often than not.
FHorseLook Random(FRandomStream& Dice);

// The wardrobe's outfit bits for a look's four slots: head choices are bits 0-4, face 5-7,
// neck 8-9 and back 10-11, in catalog order. The back choice is its two bits as a number, so
// FULL CAMPER sets both.
uint16 OutfitOf(const FHorseLook& Look);
// Reads an outfit into a look's slots. Bits outside the catalog leave a slot empty.
void WearOutfit(FHorseLook& Look, uint16 Outfit);
} // namespace HorseLook
