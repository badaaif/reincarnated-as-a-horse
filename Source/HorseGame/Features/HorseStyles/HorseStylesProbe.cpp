#include "Features/HorseStyles/HorseStylesProbe.h"
#include "Features/HorseStyles/HorseLookComponent.h"
#include "Features/HorseStyles/HorseStyles.h"
#include "Features/RideNaqeeb/RideNaqeeb.h"
#include "Pasture.h"

FHorseLook UHorseLookProbe::Wanted()
{
    FHorseLook Look;
    Look.bClassic = true;
    Look.PastLife = 1; // ACCOUNTANT
    Look.Coat = 2;     // PALOMINO
    Look.Mane = 3;     // FLAXEN
    Look.Head = 1;     // CROWN
    Look.Neck = 2;     // BELL COLLAR
    Look.Name = TEXT("PROBE");
    return Look;
}

void UHorseLookProbe::Drive(AHorseRunner& Self, float DeltaTime)
{
    if (bAsked || Elapsed < .5f)
        return;
    bAsked = true;
    if (auto* Look = UHorseStylesFeature::LookOf(&Self))
    {
        FHorseLook Draft = Wanted();
        Draft.bClassic = false;
        Look->Preview(Draft);
        auto* Mesh = Self.FindComponentByClass<UNaqeebMesh>();
        const bool bBlended = Mesh && Look->IsCoatTinted() &&
            Mesh->GetMaterial(Mesh->GetMaterialIndex(TEXT("Copper_bay"))) ==
            Mesh->GetMaterial(Mesh->GetMaterialIndex(TEXT("Velvet")));
        Look->EndPreview();
        if (!bBlended)
            return Fail(TEXT("Diorama coat and muzzle did not share the tinted material"));
        Look->Request(Wanted());
    }
    else
        Fail(TEXT("own horse has no look component"));
}

void UHorseLookProbe::Watch(AHorseRunner& Peer, float DeltaTime)
{
    const auto* Look = UHorseStylesFeature::LookOf(&Peer);
    const auto* Clothes = Peer.FindComponentByClass<UHorseWardrobe>();
    const uint16 Expected = HorseLook::OutfitOf(Wanted()); // crown and bell collar
    const bool bDressed = Clothes && Clothes->Wearing(Expected);
    const auto* Mesh = Peer.FindComponentByClass<UNaqeebMesh>();
    if (Mesh && Mesh->Feature && Mesh->GetSkeletalMeshAsset() == Mesh->Feature->ClassicModel.Get() &&
        Look && Look->IsShowing(Wanted()) && bDressed && Look->IsCoatTinted() && Look->TagText() == TEXT("PROBE") &&
        Look->IsTagVisible())
    {
        Pass(TEXT("peer wears a palomino coat, crown and bell collar under a PROBE tag"));
        return;
    }
    if (Elapsed > 10)
        Fail(Look ? FString::Printf(TEXT("replicated %d, painted %d, dressed %d, coat tinted %d, tag '%s' visible %d"),
                                    Look->Look == Wanted(), Look->IsShowing(Wanted()), bDressed, Look->IsCoatTinted(),
                                    *Look->TagText(), Look->IsTagVisible())
                  : FString(TEXT("peer has no look component")));
}

void UHorseLookRefusalProbe::Drive(AHorseRunner& Self, float DeltaTime)
{
    auto* Look = UHorseStylesFeature::LookOf(&Self);
    if (!Look)
    {
        Fail(TEXT("own horse has no look component"));
        return;
    }
    if (!bAsked && Elapsed > .5f)
    {
        bAsked = true;
        FHorseLook Bad;
        Bad.Coat = 200;
        Bad.Name = TEXT("PROBE");
        Look->Request(Bad);
    }
    if (Look->RefusalCount() > 0 && Look->Look == FHorseLook() && Look->IsShowing(FHorseLook()))
        Pass(FString::Printf(TEXT("server refused coat 200 (%s) and the rider returned to Naqeeb"), *Look->Refusal()));
    else if (Elapsed > 6)
        Fail(FString::Printf(TEXT("refusals %d, look restored %d"), Look->RefusalCount(), Look->IsShowing(FHorseLook())));
}

void UHorseLookRefusalProbe::Watch(AHorseRunner& Peer, float DeltaTime)
{
    const auto* Look = UHorseStylesFeature::LookOf(&Peer);
    if (!Look)
        Fail(TEXT("peer has no look component"));
    else if (Look->Look != FHorseLook())
        Fail(TEXT("peer replicated a refused look"));
    else if (Elapsed > 4)
        Pass(TEXT("peer kept Naqeeb's look"));
}
