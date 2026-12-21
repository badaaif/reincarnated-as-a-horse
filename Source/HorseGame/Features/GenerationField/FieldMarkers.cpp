#include "Features/GenerationField/FieldMarkers.h"

#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Features/GenerationField/GenerationField.h"
#include "Materials/MaterialInstanceDynamic.h"

AFieldMarkers::AFieldMarkers()
{
    bReplicates = false;
    PrimaryActorTick.bCanEverTick = true;
    PrimaryActorTick.TickInterval = 0.25f;
    SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Origin")));
}

void AFieldMarkers::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    // On a client the field arrives by replication some time after this actor begins play.
    if (bWaiting)
        return;
    if (AGenerationField* Field = AGenerationField::Find(GetWorld()))
    {
        bWaiting = true;
        SetActorTickEnabled(false);
        TWeakObjectPtr<AFieldMarkers> Self(this);
        Field->WhenBuilt([Self](AGenerationField& Built) {
            if (Self.IsValid())
                Self->Populate(Built);
        });
    }
}

void AFieldMarkers::Populate(AGenerationField& Field)
{
    const genfield::Field& Definition = Field.Definition();
    // The sample call every layer makes: its own layer id and spacing, one patch at a time.
    const genfield::Layer Markers{genfield::layerId("Markers"), Spacing};
    UStaticMesh* Cube = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
    UMaterialInterface* Base = LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
    int32 Total = 0;
    for (int32 PY = 0; PY < Definition.layout.patchesY; ++PY)
        for (int32 PX = 0; PX < Definition.layout.patchesX; ++PX)
        {
            const genfield::Placement Placement = genfield::candidates(Definition, Markers, {PX, PY});
            if (!Placement.ok())
            {
                UE_LOG(LogTemp, Error, TEXT("FieldMarkers patch %d,%d: %s"), PX, PY, UTF8_TO_TCHAR(Placement.error.c_str()));
                continue;
            }
            auto* Cubes = NewObject<UInstancedStaticMeshComponent>(this);
            Cubes->SetupAttachment(GetRootComponent());
            Cubes->SetStaticMesh(Cube);
            Cubes->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Cubes->SetCastShadow(false);
            if (auto* Tint = UMaterialInstanceDynamic::Create(Base, this))
            {
                Tint->SetVectorParameterValue(TEXT("Color"), (PX + PY) % 2 ? FLinearColor(0.05f, 0.08f, 0.5f) : FLinearColor(0.5f, 0.03f, 0.03f));
                Cubes->SetMaterial(0, Tint);
            }
            Cubes->RegisterComponent();
            for (const genfield::Candidate& C : Placement.items)
                // The engine cube is 100 cm and centred, so lift it by half its 12 cm height.
                Cubes->AddInstance(FTransform(FRotator(0, double(C.id % 90), 0), FVector(C.x, C.y, C.z + 6), FVector(0.12)), true);
            Total += static_cast<int32>(Placement.items.size());
        }
    UE_LOG(LogTemp, Display, TEXT("FieldMarkers placed %d markers for field checksum %016llx"), Total, Field.Checksum());
}

void UFieldMarkersFeature::OnWorldBeginPlay(UWorld& World)
{
    Super::OnWorldBeginPlay(World);
    // Client-only visuals on every peer except a dedicated server.
    if (World.GetNetMode() != NM_DedicatedServer)
        World.SpawnActor<AFieldMarkers>();
}
