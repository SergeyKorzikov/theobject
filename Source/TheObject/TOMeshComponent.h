#pragma once

#include "CoreMinimal.h"
#include "Components/MeshComponent.h"
#include "TO4World.h"
#include "TOMeshComponent.generated.h"

class FTOMeshData;
typedef TSharedPtr<FTOMeshData, ESPMode::ThreadSafe> FTOMeshPtr;

// Triangles of one section.  Vertex buffers are filled on a worker thread and uploaded once by the render thread.
UCLASS(ClassGroup = Rendering)
class THEOBJECT_API UTOMeshComponent : public UMeshComponent
{
	GENERATED_BODY()

public:
	UTOMeshComponent(const FObjectInitializer& ObjectInitializer);

	// Any thread.  Section coordinates in metres become world centimetres.
	static FTOMeshPtr Prepare(const std::vector<to4::MeshSection>& Sections);
	static int32 Triangles(const FTOMeshPtr& Mesh);

	// Game thread.  Library is indexed by the material number of the sections, the last entry serves negative numbers.
	void Show(const FTOMeshPtr& Mesh, const TArray<UMaterialInterface*>& Library);

	virtual FPrimitiveSceneProxy* CreateSceneProxy() override;
	virtual int32 GetNumMaterials() const override;
	virtual FBoxSphereBounds CalcBounds(const FTransform& LocalToWorld) const override;

private:
	friend class FTOMeshProxy;
	FTOMeshPtr Data;
};
