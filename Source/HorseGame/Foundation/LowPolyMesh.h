#pragma once

#include "CoreMinimal.h"
#include "Foundation/LowPoly.h"

class UMaterialInterface;
class UProceduralMeshComponent;
class UTextRenderComponent;

// Carries the plain C++ shapes and turns of LowPoly.h into Unreal.
namespace LowPolyMesh
{
FVector ToUnreal(const lowpoly::Vec& V);
FQuat ToUnreal(const lowpoly::Quat& Q);

// Pine Valley's matte vertex-colour material, with an engine fallback for stripped builds.
UMaterialInterface* Paint();

// Keep text and its drop shadow legible on the unlit side of an actor.
void SetCaptionMaterial(UTextRenderComponent& Text);

// Uploads flat-shaded triangles as one section without collision.
void AddSection(UProceduralMeshComponent& Mesh, int32 Section, const lowpoly::Shape& Shape, UMaterialInterface* Paint);
} // namespace LowPolyMesh
