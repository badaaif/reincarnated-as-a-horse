#include "Features/HorseStyles/HorseLookComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/TextRenderComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/World.h"
#include "Features/HorseStyles/HorseLookSave.h"
#include "Features/HorseStyles/HorseStyles.h"
#include "Features/RideNaqeeb/RideNaqeeb.h"
#include "Foundation/PastureProbe.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Net/UnrealNetwork.h"

namespace LookTags
{
// Above Naqeeb's poll, measured from the capsule centre. Hats lift the tag clear of the brim.
constexpr float NameHeight = 196, TitleHeight = 176, HatLift = 28;
// Tags fade from view beyond this distance so a crowd does not cover the trail.
constexpr float TagRange = 4500;
const FColor Lime(161, 255, 1);
} // namespace LookTags

UHorseLookComponent::UHorseLookComponent()
{
    PrimaryComponentTick.bCanEverTick = true;
}

void UHorseLookComponent::BeginPlay()
{
    Super::BeginPlay();
    // Nothing to paint on a dedicated server.
    if (GetNetMode() == NM_DedicatedServer)
        SetComponentTickEnabled(false);
}

void UHorseLookComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);
    DOREPLIFETIME(UHorseLookComponent, Look);
}

void UHorseLookComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
    Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
    auto* Horse = Cast<APawn>(GetOwner());
    if (!Horse)
        return;
    if (!bSentSaved && Horse->IsLocallyControlled())
    {
        bSentSaved = true;
        // Probes start from Naqeeb's default look so their checks do not depend on this machine.
        bool bProbe = false;
        GetWorld()->ForEachSubsystem<UPastureProbeFeature>([&bProbe](UPastureProbeFeature*) { bProbe = true; });
        if (!bProbe)
            if (const TOptional<FHorseLook> Saved = UHorseLookSave::Load(); Saved && *Saved != Look)
                Request(*Saved);
    }
    if (bAwaiting && Look == Requested)
    {
        // The server agreed. Show the replicated look from now on.
        bAwaiting = false;
        bDirty = true;
        bOutfitPending = true;
        OutfitWait = 0;
    }
    if (bOutfitPending && !bAwaiting && !bPreviewing)
    {
        // The wardrobe replicates separately. Give up after a moment, in case H, J, K or L moved on.
        UHorseWardrobe* Clothes = Wardrobe();
        OutfitWait += DeltaTime;
        if (!Clothes || Clothes->Outfit == HorseLook::OutfitOf(Requested) || OutfitWait > 2)
        {
            bOutfitPending = false;
            if (Clothes)
                Clothes->EndPreview();
        }
    }
    if (bDirty)
        bDirty = !Paint(Displayed());
    UpdateTags();
}

void UHorseLookComponent::Request(const FHorseLook& Wanted)
{
    Requested = Wanted;
    bAwaiting = true;
    bOutfitPending = false;
    bPreviewing = false;
    bDirty = true;
    PreviewOutfit(Wanted);
    ServerSetLook(Wanted);
}

void UHorseLookComponent::ServerSetLook_Implementation(const FHorseLook& Wanted)
{
    FString Why;
    if (!HorseLook::Check(Wanted, Why))
    {
        UE_LOG(LogTemp, Display, TEXT("HorseStyles refused a look from %s: %s"), *GetOwner()->GetName(), *Why);
        ClientRefused(Why);
        return;
    }
    Look = Wanted;
    bDirty = true;
    // The wardrobe owns what the horse wears, including later changes with H, J, K and L.
    if (UHorseWardrobe* Clothes = Wardrobe())
        Clothes->Outfit = HorseLook::OutfitOf(Wanted);
    GetOwner()->ForceNetUpdate();
}

void UHorseLookComponent::ClientRefused_Implementation(const FString& Why)
{
    LastRefusal = Why;
    ++Refusals;
    // An office draft stays on screen. Only the refused request is dropped.
    bAwaiting = false;
    bDirty = true;
    if (UHorseWardrobe* Clothes = Wardrobe(); Clothes && !bPreviewing)
        Clothes->EndPreview();
    UE_LOG(LogTemp, Display, TEXT("HorseStyles refusal: %s"), *Why);
}

void UHorseLookComponent::OnRep_Look()
{
    bDirty = true;
}

void UHorseLookComponent::Preview(const FHorseLook& Candidate)
{
    Draft = Candidate;
    bPreviewing = true;
    bDirty = !Paint(Draft);
    PreviewOutfit(Draft);
}

void UHorseLookComponent::EndPreview()
{
    bPreviewing = false;
    bDirty = !Paint(Displayed());
    if (UHorseWardrobe* Clothes = Wardrobe())
    {
        if (bAwaiting || bOutfitPending)
            Clothes->Preview(HorseLook::OutfitOf(Requested));
        else
            Clothes->EndPreview();
    }
}

void UHorseLookComponent::PreviewOutfit(const FHorseLook& Next)
{
    if (UHorseWardrobe* Clothes = Wardrobe())
        Clothes->Preview(HorseLook::OutfitOf(Next));
}

UHorseWardrobe* UHorseLookComponent::Wardrobe() const
{
    return GetOwner()->FindComponentByClass<UHorseWardrobe>();
}

bool UHorseLookComponent::Paint(const FHorseLook& Next)
{
    auto* Naqeeb = GetOwner()->FindComponentByClass<UNaqeebMesh>();
    if (!Naqeeb || !Naqeeb->Feature)
        return false;
    FString Why;
    const FHorseLook Safe = HorseLook::Check(Next, Why) ? Next : FHorseLook();
    USkeletalMesh* Model = Safe.bClassic ? Naqeeb->Feature->ClassicModel.Get() : Naqeeb->Feature->Model.Get();
    if (!Model)
        return false;
    if (Body.Get() != Naqeeb || Naqeeb->GetSkeletalMeshAsset() != Model)
    {
        Body = Naqeeb;
        if (Naqeeb->GetSkeletalMeshAsset() != Model)
        {
            Naqeeb->EmptyOverrideMaterials();
            Naqeeb->SetSkeletalMesh(Model, false);
        }
        Paints.Reset();
        for (int32& Slot : Slots)
            Slot = INDEX_NONE;
        // Find the slots by name so a reordered import still paints the right parts.
        const TCHAR* Keys[] = {TEXT("Copper"), TEXT("Espresso"), TEXT("Ivory"), TEXT("Velvet")};
        const TArray<FSkeletalMaterial>& Materials = Naqeeb->GetSkeletalMeshAsset()->GetMaterials();
        for (int32 I = 0; I < Materials.Num(); ++I)
        {
            const FString SlotName = Materials[I].MaterialSlotName.ToString();
            const FString Asset = Materials[I].MaterialInterface ? Materials[I].MaterialInterface->GetName() : FString();
            for (int32 K = 0; K < UE_ARRAY_COUNT(Keys); ++K)
                if (SlotName.Contains(Keys[K]) || Asset.Contains(Keys[K]))
                    Slots[K] = I;
        }
    }
    const HorseLook::FCoat& Coat = HorseLook::Coats()[Safe.Coat];
    // Unchanged parts keep Naqeeb's imported materials, so the default look costs nothing extra.
    if (!Safe.bClassic && Safe.Coat != 0 && Slots[0] != INDEX_NONE && Slots[3] != INDEX_NONE)
    {
        // Both sides of the muzzle seam use the same gradient, even after a coat change.
        TObjectPtr<UMaterialInstanceDynamic>& Bay = Paints.FindOrAdd(Slots[0]);
        if (!Bay)
            Bay = UMaterialInstanceDynamic::Create(Model->GetMaterials()[Slots[0]].MaterialInterface, this);
        Bay->SetScalarParameterValue(TEXT("UseCoat"), 1.f);
        Bay->SetVectorParameterValue(TEXT("CoatColor"), Coat.Body);
        Bay->SetVectorParameterValue(TEXT("MuzzleColor"), Coat.Muzzle);
        Body->SetMaterial(Slots[0], Bay);
        Body->SetMaterial(Slots[3], Bay);
    }
    else
    {
        Tint(Slots[0], Coat.Body, Safe.Coat == 0);
        Tint(Slots[3], Coat.Muzzle, Safe.Coat == 0);
    }
    Tint(Slots[1], HorseLook::Manes()[Safe.Mane].Color, Safe.Mane == 0);
    Tint(Slots[2], HorseLook::MarkingColor(Safe), Safe.Markings == 0);
    Showing = Safe;
    bPainted = true;
    return true;
}

void UHorseLookComponent::Tint(int32 Material, const FLinearColor& Color, bool bOriginal)
{
    if (Material == INDEX_NONE)
        return;
    if (bOriginal)
    {
        Body->SetMaterial(Material, nullptr);
        return;
    }
    TObjectPtr<UMaterialInstanceDynamic>& Mid = Paints.FindOrAdd(Material);
    if (!Mid)
    {
        auto* Feature = GetWorld()->GetSubsystem<UHorseStylesFeature>();
        UMaterialInterface* Parent = Feature ? Feature->CoatMaterial() : nullptr;
        if (!Parent)
            Parent = Body->GetSkeletalMeshAsset()->GetMaterials()[Material].MaterialInterface;
        if (!Parent)
            return;
        Mid = UMaterialInstanceDynamic::Create(Parent, this);
    }
    // Coat names its colour Color. Before it is imported, try the names an FBX import uses.
    for (const TCHAR* Parameter : {TEXT("Color"), TEXT("BaseColor"), TEXT("DiffuseColor")})
        Mid->SetVectorParameterValue(Parameter, Color);
    Body->SetMaterial(Material, Mid);
}

bool UHorseLookComponent::IsCoatTinted() const
{
    return Body.IsValid() && Slots[0] != INDEX_NONE && Paints.Contains(Slots[0]) &&
           Body->GetMaterial(Slots[0]) == Paints[Slots[0]].Get();
}

FString UHorseLookComponent::TagText() const
{
    return NameTag ? TagName : FString();
}

bool UHorseLookComponent::IsTagVisible() const
{
    return NameTag && NameTag->IsVisible();
}

void UHorseLookComponent::UpdateTags()
{
    using namespace LookTags;
    auto* Horse = Cast<APawn>(GetOwner());
    if (!NameTag)
    {
        auto Make = [Horse](float Size, FColor Color)
        {
            auto* Tag = NewObject<UTextRenderComponent>(Horse);
            Tag->SetupAttachment(Horse->GetRootComponent());
            Tag->SetHorizontalAlignment(EHTA_Center);
            Tag->SetVerticalAlignment(EVRTA_TextBottom);
            Tag->SetWorldSize(Size);
            Tag->SetTextRenderColor(Color);
            Tag->SetCastShadow(false);
            Tag->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Tag->SetVisibility(false);
            Tag->RegisterComponent();
            return Tag;
        };
        NameTag = Make(36, FColor::White);
        TitleTag = Make(17, Lime);
    }
    // Tags follow the painted look, so a look the server will refuse never shows its name.
    FString Unused;
    const FHorseLook& Wished = Displayed();
    const FHorseLook Current = HorseLook::Check(Wished, Unused) ? Wished : FHorseLook();
    const FString Title = HorseLook::Title(Current);
    if (TagName != Current.Name)
    {
        TagName = Current.Name;
        NameTag->SetText(FText::FromString(TagName));
    }
    if (TagTitle != Title)
    {
        TagTitle = Title;
        TitleTag->SetText(FText::FromString(TagTitle));
    }
    const UHorseWardrobe* Clothes = Wardrobe();
    const bool bHat = Clothes ? (Clothes->ShownOutfit() & 0x1f) != 0 : Current.Head != 0;
    const float Lift = bHat ? HatLift : 0;
    NameTag->SetRelativeLocation(FVector(0, 0, NameHeight + Lift));
    TitleTag->SetRelativeLocation(FVector(0, 0, TitleHeight + Lift));

    // Riders see each other's tags. Your own stays hidden so it never covers the trail ahead.
    const auto* Viewer = GetWorld()->GetFirstPlayerController();
    const FVector Eye = Viewer && Viewer->PlayerCameraManager ? Viewer->PlayerCameraManager->GetCameraLocation()
                                                                : NameTag->GetComponentLocation();
    const bool bShow = !TagName.IsEmpty() && (!Horse->IsLocallyControlled() || bOwnTag) && Viewer &&
                       FVector::DistSquared(Eye, NameTag->GetComponentLocation()) < FMath::Square(TagRange);
    NameTag->SetVisibility(bShow);
    TitleTag->SetVisibility(bShow && !TagTitle.IsEmpty());
    if (!bShow)
        return;
    // Text faces its +X axis. Turn both tags toward the camera, upright.
    FRotator Face = (Eye - NameTag->GetComponentLocation()).Rotation();
    Face.Pitch = 0;
    Face.Roll = 0;
    NameTag->SetWorldRotation(Face);
    TitleTag->SetWorldRotation(Face);
}
