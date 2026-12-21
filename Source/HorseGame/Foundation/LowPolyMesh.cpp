#include "Foundation/LowPolyMesh.h"

#include "Components/TextRenderComponent.h"
#include "Materials/MaterialInterface.h"
#include "ProceduralMeshComponent.h"

FVector LowPolyMesh::ToUnreal(const lowpoly::Vec& V)
{
    return FVector(V.x, V.y, V.z);
}

FQuat LowPolyMesh::ToUnreal(const lowpoly::Quat& Q)
{
    return FQuat(Q.x, Q.y, Q.z, Q.w);
}

UMaterialInterface* LowPolyMesh::Paint()
{
    if (auto* Valley = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Features/PineValley/Paint.Paint")))
        return Valley;
    return LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/EngineDebugMaterials/VertexColorMaterial.VertexColorMaterial"));
}

void LowPolyMesh::SetCaptionMaterial(UTextRenderComponent& Text)
{
    if (auto* Caption = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Foundation/Caption.Caption")))
        Text.SetTextMaterial(Caption);
}

void LowPolyMesh::AddSection(UProceduralMeshComponent& Mesh, int32 Section, const lowpoly::Shape& Shape, UMaterialInterface* Paint)
{
    TArray<FVector> Vertices, Normals;
    TArray<int32> Triangles;
    TArray<FColor> Colours;
    for (const lowpoly::Corner& Corner : Shape)
    {
        Triangles.Add(Vertices.Num());
        Vertices.Add(ToUnreal(Corner.at));
        Normals.Add(ToUnreal(Corner.normal));
        Colours.Add(FColor(Corner.colour.r, Corner.colour.g, Corner.colour.b, 0)); // alpha 0: nothing glows
    }
    Mesh.CreateMeshSection(Section, Vertices, Triangles, Normals, TArray<FVector2D>(), Colours, TArray<FProcMeshTangent>(), false);
    if (Paint)
        Mesh.SetMaterial(Section, Paint);
}
