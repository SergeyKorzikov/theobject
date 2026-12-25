#include "TOMeshComponent.h"

#include "DynamicMeshBuilder.h"
#include "Engine/Engine.h"
#include "LocalVertexFactory.h"
#include "Materials/Material.h"
#include "PrimitiveSceneProxy.h"
#include "PrimitiveViewRelevance.h"
#include "Rendering/StaticMeshVertexBuffer.h"
#include "SceneManagement.h"
#include "StaticMeshResources.h"

struct FTOMeshPart
{
	int32 Material;
	uint32 First;
	uint32 Triangles;
	uint32 MinVertex;
	uint32 MaxVertex;
};

class FTOMeshData
{
public:
	FStaticMeshVertexBuffers Vertices;
	FDynamicMeshIndexBuffer32 Index;
	TArray<FTOMeshPart> Parts;
	FBox Box;
	bool bOnGpu;

	FTOMeshData() : Box(ForceInit), bOnGpu(false) {}

	void Upload()
	{
		check(IsInRenderingThread());
		if (!bOnGpu)
		{
			Vertices.PositionVertexBuffer.InitResource();
			Vertices.StaticMeshVertexBuffer.InitResource();
			Vertices.ColorVertexBuffer.InitResource();
			Index.InitResource();
			bOnGpu = true;
		}
	}
	void Release()
	{
		if (bOnGpu)
		{
			Vertices.PositionVertexBuffer.ReleaseResource();
			Vertices.StaticMeshVertexBuffer.ReleaseResource();
			Vertices.ColorVertexBuffer.ReleaseResource();
			Index.ReleaseResource();
			bOnGpu = false;
		}
	}
};

// The last owner may be either thread; buffers on the GPU are always released by the render thread.
static void DestroyMeshData(FTOMeshData* Data)
{
	if (!Data->bOnGpu)
	{
		delete Data;
	}
	else if (IsInRenderingThread())
	{
		Data->Release();
		delete Data;
	}
	else
	{
		ENQUEUE_RENDER_COMMAND(TOReleaseMesh)([Data](FRHICommandListImmediate& RHICmdList)
		{
			Data->Release();
			delete Data;
		});
	}
}

class FTOMeshProxy final : public FPrimitiveSceneProxy
{
public:
	SIZE_T GetTypeHash() const override
	{
		static size_t UniquePointer;
		return reinterpret_cast<size_t>(&UniquePointer);
	}

	explicit FTOMeshProxy(UTOMeshComponent* Component)
		: FPrimitiveSceneProxy(Component)
		, Data(Component->Data)
		, Factory(GetScene().GetFeatureLevel(), "FTOMeshProxy")
		, Relevance(Component->GetMaterialRelevance(GetScene().GetFeatureLevel()))
	{
		for (int32 i = 0; i < Data->Parts.Num(); ++i)
		{
			UMaterialInterface* Material = Component->GetMaterial(i);
			Materials.Add(Material ? Material : UMaterial::GetDefaultMaterial(MD_Surface));
		}
		FTOMeshData* Mesh = Data.Get();
		FLocalVertexFactory* VertexFactory = &Factory;
		ENQUEUE_RENDER_COMMAND(TOUploadMesh)([Mesh, VertexFactory](FRHICommandListImmediate& RHICmdList)
		{
			Mesh->Upload();
			FLocalVertexFactory::FDataType Streams;
			Mesh->Vertices.PositionVertexBuffer.BindPositionVertexBuffer(VertexFactory, Streams);
			Mesh->Vertices.StaticMeshVertexBuffer.BindTangentVertexBuffer(VertexFactory, Streams);
			Mesh->Vertices.StaticMeshVertexBuffer.BindPackedTexCoordVertexBuffer(VertexFactory, Streams);
			Mesh->Vertices.StaticMeshVertexBuffer.BindLightMapVertexBuffer(VertexFactory, Streams, 0);
			Mesh->Vertices.ColorVertexBuffer.BindColorVertexBuffer(VertexFactory, Streams);
			VertexFactory->SetData(Streams);
			VertexFactory->InitResource();
		});
	}

	virtual ~FTOMeshProxy()
	{
		Factory.ReleaseResource();
	}

	virtual void GetDynamicMeshElements(const TArray<const FSceneView*>& Views, const FSceneViewFamily& ViewFamily, uint32 VisibilityMap, FMeshElementCollector& Collector) const override
	{
		const bool bWireframe = AllowDebugViewmodes() && ViewFamily.EngineShowFlags.Wireframe;
		FColoredMaterialRenderProxy* Wire = nullptr;
		if (bWireframe)
		{
			Wire = new FColoredMaterialRenderProxy(GEngine->WireframeMaterial ? GEngine->WireframeMaterial->GetRenderProxy() : nullptr, FLinearColor(0.f, 0.5f, 1.f));
			Collector.RegisterOneFrameMaterialProxy(Wire);
		}
		for (int32 ViewIndex = 0; ViewIndex < Views.Num(); ++ViewIndex)
		{
			if (!(VisibilityMap & (1 << ViewIndex)))
			{
				continue;
			}
			bool bVolumetricLightmap;
			FMatrix PreviousLocalToWorld;
			int32 CaptureIndex;
			bool bVelocity;
			GetScene().GetPrimitiveUniformShaderParameters_RenderThread(GetPrimitiveSceneInfo(), bVolumetricLightmap, PreviousLocalToWorld, CaptureIndex, bVelocity);
			FDynamicPrimitiveUniformBuffer& Uniforms = Collector.AllocateOneFrameResource<FDynamicPrimitiveUniformBuffer>();
			Uniforms.Set(GetLocalToWorld(), PreviousLocalToWorld, GetBounds(), GetLocalBounds(), true, bVolumetricLightmap, DrawsVelocity(), bVelocity);
			for (int32 i = 0; i < Data->Parts.Num(); ++i)
			{
				const FTOMeshPart& Part = Data->Parts[i];
				FMeshBatch& Mesh = Collector.AllocateMesh();
				FMeshBatchElement& Element = Mesh.Elements[0];
				Element.IndexBuffer = &Data->Index;
				Element.PrimitiveUniformBufferResource = &Uniforms.UniformBuffer;
				Element.FirstIndex = Part.First;
				Element.NumPrimitives = Part.Triangles;
				Element.MinVertexIndex = Part.MinVertex;
				Element.MaxVertexIndex = Part.MaxVertex;
				Mesh.bWireframe = bWireframe;
				Mesh.VertexFactory = &Factory;
				Mesh.MaterialRenderProxy = bWireframe ? Wire : Materials[i]->GetRenderProxy();
				Mesh.ReverseCulling = IsLocalToWorldDeterminantNegative();
				Mesh.Type = PT_TriangleList;
				Mesh.DepthPriorityGroup = SDPG_World;
				Mesh.bCanApplyViewModeOverrides = false;
				Collector.AddMesh(ViewIndex, Mesh);
			}
		}
	}

	virtual FPrimitiveViewRelevance GetViewRelevance(const FSceneView* View) const override
	{
		FPrimitiveViewRelevance Result;
		Result.bDrawRelevance = IsShown(View);
		Result.bShadowRelevance = IsShadowCast(View);
		Result.bDynamicRelevance = true;
		Result.bRenderInMainPass = ShouldRenderInMainPass();
		Result.bUsesLightingChannels = GetLightingChannelMask() != GetDefaultLightingChannelMask();
		Result.bRenderCustomDepth = ShouldRenderCustomDepth();
		Relevance.SetPrimitiveViewRelevance(Result);
		Result.bVelocityRelevance = IsMovable() && Result.bOpaque && Result.bRenderInMainPass;
		return Result;
	}

	virtual bool CanBeOccluded() const override { return false; }
	virtual uint32 GetMemoryFootprint() const override { return sizeof(*this) + GetAllocatedSize(); }

private:
	FTOMeshPtr Data;
	FLocalVertexFactory Factory;
	FMaterialRelevance Relevance;
	TArray<UMaterialInterface*> Materials;
};

UTOMeshComponent::UTOMeshComponent(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	PrimaryComponentTick.bCanEverTick = false;
	SetCollisionEnabled(ECollisionEnabled::NoCollision);
	SetGenerateOverlapEvents(false);
	CanCharacterStepUpOn = ECB_No;
	bCastDynamicShadow = true;
	bCastStaticShadow = false;
	bCastFarShadow = false;
	bReceivesDecals = false;
	bUseAsOccluder = false;
	Mobility = EComponentMobility::Movable;
}

FTOMeshPtr UTOMeshComponent::Prepare(const std::vector<to4::MeshSection>& Sections)
{
	uint32 NumVertices = 0, NumIndices = 0;
	for (size_t s = 0; s < Sections.size(); ++s)
	{
		if (Sections[s].i.empty())
		{
			continue;
		}
		NumVertices += (uint32)Sections[s].v.size();
		NumIndices += (uint32)Sections[s].i.size();
	}
	if (NumIndices == 0)
	{
		return FTOMeshPtr();
	}
	FTOMeshPtr Result(new FTOMeshData(), [](FTOMeshData* Unused) { DestroyMeshData(Unused); });
	FTOMeshData& Out = *Result;
	// The Metal renderer reads these buffers as textures of at most 16384 rows. The width of a row is the largest power of
	// two that divides the number of elements, and what does not fit is cut off: with an odd number of vertices the last
	// surfaces lost their coordinates and turned black. A multiple of 64 leaves room for a million vertices.
	const uint32 NumStored = Align(NumVertices, 64u);
	Out.Vertices.PositionVertexBuffer.Init(NumStored);
	Out.Vertices.StaticMeshVertexBuffer.SetUseFullPrecisionUVs(true);
	Out.Vertices.StaticMeshVertexBuffer.Init(NumStored, 4);
	Out.Vertices.ColorVertexBuffer.Init(NumStored);
	Out.Index.Indices.Reserve(NumIndices);

	uint32 Base = 0;
	for (size_t s = 0; s < Sections.size(); ++s)
	{
		const to4::MeshSection& Source = Sections[s];
		if (Source.i.empty())
		{
			continue;
		}
		FTOMeshPart Part;
		Part.Material = Source.mat;
		Part.First = Out.Index.Indices.Num();
		Part.Triangles = (uint32)Source.i.size() / 3;
		Part.MinVertex = Base;
		Part.MaxVertex = Base + (uint32)Source.v.size() - 1;
		for (size_t k = 0; k < Source.v.size(); ++k)
		{
			const to4::MeshVertex& V = Source.v[k];
			const uint32 Id = Base + (uint32)k;
			const FVector Position(V.p[2] * 100.0f, V.p[0] * 100.0f, V.p[1] * 100.0f);
			const FVector Normal(V.n[2], V.n[0], V.n[1]);
			const FVector Side = FVector::CrossProduct(Normal, FMath::Abs(Normal.Z) < 0.9f ? FVector::UpVector : FVector::ForwardVector).GetSafeNormal();
			Out.Box += Position;
			Out.Vertices.PositionVertexBuffer.VertexPosition(Id) = Position;
			Out.Vertices.StaticMeshVertexBuffer.SetVertexTangents(Id, Side, FVector::CrossProduct(Normal, Side), Normal);
			Out.Vertices.StaticMeshVertexBuffer.SetVertexUV(Id, 0, FVector2D(V.uv[0], V.uv[1]));
			Out.Vertices.StaticMeshVertexBuffer.SetVertexUV(Id, 1, FVector2D(V.uv[3], V.uv[6]));
			Out.Vertices.StaticMeshVertexBuffer.SetVertexUV(Id, 2, FVector2D(V.t[2], V.t[0]));
			Out.Vertices.StaticMeshVertexBuffer.SetVertexUV(Id, 3, FVector2D(V.t[1], V.uv[7]));
			Out.Vertices.ColorVertexBuffer.VertexColor(Id) = FColor(V.c[0], V.c[1], V.c[2], V.c[3]);
		}
		// Unreal sees the front of a triangle in the opposite order
		for (size_t k = 0; k + 2 < Source.i.size(); k += 3)
		{
			Out.Index.Indices.Add(Base + Source.i[k]);
			Out.Index.Indices.Add(Base + Source.i[k + 2]);
			Out.Index.Indices.Add(Base + Source.i[k + 1]);
		}
		Out.Parts.Add(Part);
		Base += (uint32)Source.v.size();
	}
	// no triangle uses the added vertices
	for (uint32 Id = NumVertices; Id < NumStored; ++Id)
	{
		Out.Vertices.PositionVertexBuffer.VertexPosition(Id) = FVector::ZeroVector;
		Out.Vertices.StaticMeshVertexBuffer.SetVertexTangents(Id, FVector::ForwardVector, FVector::RightVector, FVector::UpVector);
		for (uint32 k = 0; k < 4; ++k)
		{
			Out.Vertices.StaticMeshVertexBuffer.SetVertexUV(Id, k, FVector2D::ZeroVector);
		}
		Out.Vertices.ColorVertexBuffer.VertexColor(Id) = FColor(0, 0, 0, 0);
	}
	return Result;
}

int32 UTOMeshComponent::Triangles(const FTOMeshPtr& Mesh)
{
	return Mesh.IsValid() ? Mesh->Index.Indices.Num() / 3 : 0;
}

void UTOMeshComponent::Show(const FTOMeshPtr& Mesh, const TArray<UMaterialInterface*>& Library)
{
	check(IsInGameThread());
	if (!Mesh.IsValid() && !Data.IsValid())
	{
		return;
	}
	Data = Mesh;
	OverrideMaterials.Reset();
	if (Data.IsValid())
	{
		for (const FTOMeshPart& Part : Data->Parts)
		{
			const int32 Id = Part.Material >= 0 && Part.Material < Library.Num() ? Part.Material : Library.Num() - 1;
			OverrideMaterials.Add(Library.IsValidIndex(Id) ? Library[Id] : nullptr);
		}
	}
	UpdateBounds();
	MarkRenderStateDirty();
}

FPrimitiveSceneProxy* UTOMeshComponent::CreateSceneProxy()
{
	return Data.IsValid() && Data->Parts.Num() > 0 ? new FTOMeshProxy(this) : nullptr;
}

int32 UTOMeshComponent::GetNumMaterials() const
{
	return Data.IsValid() ? Data->Parts.Num() : 0;
}

FBoxSphereBounds UTOMeshComponent::CalcBounds(const FTransform& LocalToWorld) const
{
	if (Data.IsValid() && Data->Box.IsValid)
	{
		return FBoxSphereBounds(Data->Box).TransformBy(LocalToWorld);
	}
	return FBoxSphereBounds(LocalToWorld.GetLocation(), FVector(1.f), 1.f);
}
