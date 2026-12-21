#include "Features/HorseStyles/HorseStyles.h"
#include "Features/RideNaqeeb/RideNaqeeb.h"
#include "Engine/SkeletalMesh.h"
#include "GameFramework/PlayerController.h"
#include "Net/UnrealNetwork.h"
#include "Pasture.h"

namespace
{
const TCHAR* const StyleNames[] = {
    TEXT("Crown"), TEXT("Sombrero"), TEXT("Bowler"), TEXT("Headphones"), TEXT("FlowerCrown"),
    TEXT("Shades"), TEXT("ShutterShades"), TEXT("PixelShades"),
    TEXT("Bandana"), TEXT("BellCollar"), TEXT("Saddlebags"), TEXT("Bedroll")
};
constexpr int32 StyleCount = UE_ARRAY_COUNT(StyleNames);
// Bits within each slot form a cycle. Only the back permits both pieces at once.
constexpr uint16 WardrobeSlots[] = {0x01f, 0x0e0, 0x300, 0xc00};

uint16 CycleStyle(uint16 Current, uint8 Slot)
{
    if (Slot >= UE_ARRAY_COUNT(WardrobeSlots))
        return Current;
    const uint16 Mask = WardrobeSlots[Slot];
    const uint16 Worn = Current & Mask;
    const uint16 First = Mask & -Mask;
    const uint16 Next = Slot == 3 ? Worn + First : (Worn ? Worn << 1 : First);
    return (Current & ~Mask) | (Next & Mask);
}

USkeletalMesh* LoadStyle(int32 Index)
{
    const FString Path = FString::Printf(TEXT("/Game/Features/HorseStyles/SK_Style_%s.SK_Style_%s"), StyleNames[Index], StyleNames[Index]);
    return LoadObject<USkeletalMesh>(nullptr, *Path);
}
}

void UHorseStylesFeature::Initialize(FSubsystemCollectionBase& Collection)
{
    Super::Initialize(Collection);
    if (GetWorld()->GetNetMode() != NM_DedicatedServer)
        for (int32 Index = 0; Index < StyleCount; ++Index)
            Models.Add(LoadStyle(Index));
}

void UHorseStylesFeature::HorseReady(AHorseRunner& Horse)
{
    AddReplicatedComponent<UHorseWardrobe>(Horse);
}

UHorseWardrobe::UHorseWardrobe()
{
    PrimaryComponentTick.bCanEverTick = true;
    PrimaryComponentTick.bAllowTickOnDedicatedServer = false;
}

void UHorseWardrobe::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);
    DOREPLIFETIME(UHorseWardrobe, Outfit);
}

void UHorseWardrobe::ServerCycle_Implementation(uint8 Slot)
{
    if (Slot >= UE_ARRAY_COUNT(WardrobeSlots))
    {
        ClientInvalidSlot();
        return;
    }
    Outfit = CycleStyle(Outfit, Slot);
    GetOwner()->ForceNetUpdate();
}

void UHorseWardrobe::ClientInvalidSlot_Implementation()
{
    bRejected = true;
    UE_LOG(LogTemp, Display, TEXT("HorseStyles rejected unknown slot"));
}

void UHorseWardrobe::TickComponent(float Delta, ELevelTick Type, FActorComponentTickFunction* Tick)
{
    Super::TickComponent(Delta, Type, Tick);
    auto* Horse = CastChecked<AHorseRunner>(GetOwner());
    if (Horse->IsLocallyControlled())
        if (auto* PC = Cast<APlayerController>(Horse->GetController()); PC && !PC->bShowMouseCursor)
        {
            const FKey Keys[] = {EKeys::H, EKeys::J, EKeys::K, EKeys::L};
            for (uint8 Slot = 0; Slot < UE_ARRAY_COUNT(Keys); ++Slot)
                if (PC->WasInputKeyJustPressed(Keys[Slot]))
                    ServerCycle(Slot);
        }

    if (Displayed == Outfit)
        return;
    // A replicated outfit may arrive before RideNaqeeb has registered its mesh.
    auto* Leader = Horse->FindComponentByClass<UNaqeebMesh>();
    auto* Styles = GetWorld()->GetSubsystem<UHorseStylesFeature>();
    if (!Leader || !Styles || Styles->Models.Num() != StyleCount)
        return;
    Pieces.SetNum(StyleCount);
    for (int32 Index = 0; Index < StyleCount; ++Index)
    {
        auto& Piece = Pieces[Index];
        if (!(Outfit & (1 << Index)))
        {
            if (Piece)
                Piece->DestroyComponent();
            Piece = nullptr;
        }
        else if (!Piece && Styles->Models[Index])
        {
            Piece = NewObject<USkeletalMeshComponent>(Horse);
            Piece->SetupAttachment(Leader);
            Piece->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Piece->SetSkeletalMesh(Styles->Models[Index]);
            Piece->SetLeaderPoseComponent(Leader);
            Piece->RegisterComponent();
        }
    }
    Displayed = Outfit;
    UE_LOG(LogTemp, Display, TEXT("HorseStyles %s outfit %x"), *Horse->GetName(), Outfit);
}

bool UHorseWardrobe::Wearing(uint16 Expected) const
{
    if (Displayed != Expected || Outfit != Expected || Pieces.Num() != StyleCount)
        return false;
    auto* Leader = GetOwner()->FindComponentByClass<UNaqeebMesh>();
    for (int32 Index = 0; Index < StyleCount; ++Index)
    {
        auto* Piece = Pieces[Index].Get();
        if (!!Piece != !!(Expected & (1 << Index)))
            return false;
        if (Piece && (!Piece->IsRegistered() || Piece->LeaderPoseComponent.Get() != Leader ||
                      !Piece->GetSkeletalMeshAsset() || Piece->GetAttachParent() != Leader))
            return false;
    }
    return true;
}

void UHorseStylesProbe::Drive(AHorseRunner& Self, float Delta)
{
    auto* Wardrobe = Self.FindComponentByClass<UHorseWardrobe>();
    if (Wardrobe && !bSent && Elapsed > .3f)
    {
        bSent = true;
        for (int32 Slot : {0, 1, 2, 3, 3, 3, 255})
            Wardrobe->ServerCycle(Slot);
    }
}

void UHorseStylesProbe::Watch(AHorseRunner& Peer, float Delta)
{
    auto* Wardrobe = Peer.FindComponentByClass<UHorseWardrobe>();
    auto* PC = GetWorld()->GetFirstPlayerController();
    APawn* Local = PC ? PC->GetPawn().Get() : nullptr;
    auto* Own = Local ? Local->FindComponentByClass<UHorseWardrobe>() : nullptr;
    if (Wardrobe && Own && Own->bRejected && Own->Wearing(0xd21) && Wardrobe->Wearing(0xd21))
        Pass(TEXT("five fitted pieces on both riders and invalid slot rejected"));
    else if (Elapsed > 10)
        Fail(TEXT("outfit replication or pose attachment failed"));
}

#if WITH_DEV_AUTOMATION_TESTS
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHorseStylesTest, "HorseGame.HorseStyles.Wardrobe",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FHorseStylesTest::RunTest(const FString&)
{
    auto* Naqeeb = LoadObject<USkeletalMesh>(nullptr, TEXT("/Game/Features/RideNaqeeb/Naqeeb.Naqeeb"));
    if (!TestNotNull(TEXT("Naqeeb"), Naqeeb))
        return false;
    for (int32 Index = 0; Index < StyleCount; ++Index)
    {
        auto* Model = LoadStyle(Index);
        if (TestNotNull(StyleNames[Index], Model))
            TestTrue(TEXT("Shares Naqeeb skeleton"), Model->GetSkeleton() == Naqeeb->GetSkeleton());
    }
    for (uint8 Slot = 0; Slot < UE_ARRAY_COUNT(WardrobeSlots); ++Slot)
    {
        uint16 Other = 0xd21 & ~WardrobeSlots[Slot], Outfit = Other, Seen = 0;
        for (int32 Step = 0; Step < 6; ++Step)
        {
            Outfit = CycleStyle(Outfit, Slot);
            TestTrue(TEXT("Independent slots"), (Outfit & ~WardrobeSlots[Slot]) == Other);
            Seen |= Outfit & WardrobeSlots[Slot];
            if (Outfit == Other)
                break;
        }
        TestEqual(TEXT("All choices reachable"), Seen, WardrobeSlots[Slot]);
        TestEqual(TEXT("Can remove"), Outfit, Other);
    }
    TestTrue(TEXT("Unknown slot ignored"), CycleStyle(0xd21, 255) == 0xd21);
    return true;
}
#endif
