#include "TOBuilders.h"

#include "AssetRegistryModule.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Materials/MaterialInterface.h"
#include "MeshDescription.h"
#include "Misc/FileHelper.h"
#include "Misc/PackageName.h"
#include "Misc/Paths.h"
#include "PhysicsEngine/BodySetup.h"
#include "StaticMeshAttributes.h"
#include "UObject/Package.h"

namespace
{

// Little endian reader of SourceAssets/epilogue.tom, written by Tools/epilogue/bake.py.
struct FReader
{
	const uint8* At;
	const uint8* End;
	bool bOk;
	explicit FReader(const TArray<uint8>& Bytes) : At(Bytes.GetData()), End(Bytes.GetData() + Bytes.Num()), bOk(true) {}
	const uint8* Take(int64 Size)
	{
		if (!bOk || Size < 0 || End - At < Size) { bOk = false; return nullptr; }
		const uint8* Result = At;
		At += Size;
		return Result;
	}
	uint32 Word()
	{
		uint32 V = 0;
		if (const uint8* P = Take(4)) FMemory::Memcpy(&V, P, 4);
		return V;
	}
	FString Name()
	{
		const uint32 Length = Word();
		const uint8* P = Length < 256 ? Take(Length) : nullptr;
		if (!P) { bOk = false; return FString(); }
		return FString(Length, (const ANSICHAR*)P);
	}
	void Floats(TArray<float>& Out, int64 Count)
	{
		if (const uint8* P = Take(Count * 4))
		{
			Out.SetNumUninitialized((int32)Count);
			FMemory::Memcpy(Out.GetData(), P, Count * 4);
		}
	}
};

// The static mesh builder encodes colours as sRGB; the shader reads the bytes as they are.
float Undo(float Byte)
{
	return Byte <= 0.04045f ? Byte / 12.92f : FMath::Pow((Byte + 0.055f) / 1.055f, 2.4f);
}

} // namespace

void TOContent::BuildMeshes()
{
	TArray<uint8> Bytes;
	if (!FFileHelper::LoadFileToArray(Bytes, *(SourceDir() / TEXT("epilogue.tom"))))
	{
		UE_LOG(LogTOContent, Error, TEXT("epilogue.tom cannot be read"));
		++Errors;
		return;
	}
	const float LightMax = 1.8f;
	FReader In(Bytes);
	const uint8* Magic = In.Take(4);
	if (!Magic || FMemory::Memcmp(Magic, "TOM2", 4) != 0)
	{
		UE_LOG(LogTOContent, Error, TEXT("epilogue.tom has a wrong format"));
		++Errors;
		return;
	}
	const uint32 Count = In.Word();
	for (uint32 m = 0; m < Count && In.bOk; ++m)
	{
		const FString Name = In.Name();
		const uint32 Parts = In.Word();
		UStaticMesh* Mesh = NewAsset<UStaticMesh>(TEXT("/Game/TheObject/Meshes"), TEXT("SM_") + Name);
		Mesh->SetNumSourceModels(1);
		FMeshDescription* Body = Mesh->CreateMeshDescription(0);
		FStaticMeshAttributes Attributes(*Body);
		Attributes.Register();
		TVertexAttributesRef<FVector> Positions = Attributes.GetVertexPositions();
		TVertexInstanceAttributesRef<FVector> Normals = Attributes.GetVertexInstanceNormals();
		TVertexInstanceAttributesRef<FVector2D> Uvs = Attributes.GetVertexInstanceUVs();
		TVertexInstanceAttributesRef<FVector4> Colors = Attributes.GetVertexInstanceColors();
		TPolygonGroupAttributesRef<FName> Slots = Attributes.GetPolygonGroupMaterialSlotNames();
		TArray<FStaticMaterial> Materials;
		for (uint32 p = 0; p < Parts && In.bOk; ++p)
		{
			const FString Slot = In.Name();
			const uint32 Vertices = In.Word(), Triangles = In.Word();
			TArray<float> P, N, U, L, W, U2;
			In.Floats(P, Vertices * 3);
			In.Floats(N, Vertices * 3);
			In.Floats(U, Vertices * 2);
			In.Floats(L, Vertices * 3);
			In.Floats(W, Vertices);
			if (In.Word())
			{
				In.Floats(U2, Vertices * 2);
			}
			const uint8* Index = In.Take((int64)Triangles * 12);
			if (!In.bOk)
			{
				break;
			}
			if (U2.Num() && Uvs.GetNumIndices() < 2)
			{
				Uvs.SetNumIndices(2);
			}
			const FString Short = Slot.StartsWith(TEXT("Rock")) ? FString(TEXT("Rock")) : Slot;
			UMaterialInterface* Material = LoadObject<UMaterialInterface>(nullptr, *FString::Printf(TEXT("/Game/TheObject/Materials/MI_Site_%s.MI_Site_%s"), *Short, *Short));
			if (!Material)
			{
				UE_LOG(LogTOContent, Error, TEXT("material MI_Site_%s is missing"), *Short);
				++Errors;
			}
			const FPolygonGroupID Group = Body->CreatePolygonGroup();
			Slots[Group] = *Slot;
			Materials.Add(FStaticMaterial(Material, *Slot, *Slot));
			TArray<FVertexInstanceID> Corners;
			Corners.Reserve(Vertices);
			for (uint32 i = 0; i < Vertices; ++i)
			{
				// x right, y up, z forward in metres -> X forward, Y right, Z up in centimetres
				const FVertexID Vertex = Body->CreateVertex();
				Positions[Vertex] = FVector(P[i * 3 + 2], P[i * 3], P[i * 3 + 1]) * 100.f;
				const FVertexInstanceID Corner = Body->CreateVertexInstance(Vertex);
				Normals[Corner] = FVector(N[i * 3 + 2], N[i * 3], N[i * 3 + 1]);
				Uvs.Set(Corner, 0, FVector2D(U[i * 2], U[i * 2 + 1]));
				if (U2.Num())
				{
					Uvs.Set(Corner, 1, FVector2D(U2[i * 2], U2[i * 2 + 1]));
				}
				FVector4 C(0, 0, 0, FMath::Clamp(W[i], 0.f, 1.f));
				for (int32 k = 0; k < 3; ++k)
				{
					C[k] = Undo(FMath::Sqrt(FMath::Clamp(L[i * 3 + k] / LightMax, 0.f, 1.f)));
				}
				Colors[Corner] = C;
				Corners.Add(Corner);
			}
			for (uint32 t = 0; t < Triangles; ++t)
			{
				uint32 T[3];
				FMemory::Memcpy(T, Index + t * 12, 12);
				if (T[0] >= Vertices || T[1] >= Vertices || T[2] >= Vertices || T[0] == T[1] || T[1] == T[2] || T[0] == T[2])
				{
					continue;
				}
				TArray<FVertexInstanceID> Triangle;
				Triangle.Add(Corners[T[0]]);
				Triangle.Add(Corners[T[1]]);
				Triangle.Add(Corners[T[2]]);
				Body->CreatePolygon(Group, Triangle);
			}
		}
		Mesh->SetStaticMaterials(Materials);
		FMeshBuildSettings& Settings = Mesh->GetSourceModel(0).BuildSettings;
		Settings.bRecomputeNormals = false;
		Settings.bRecomputeTangents = true;
		Settings.bGenerateLightmapUVs = false;
		Settings.bUseFullPrecisionUVs = true;
		Settings.bRemoveDegenerates = true;
		Settings.bBuildAdjacencyBuffer = false;
		Settings.bBuildReversedIndexBuffer = false;
		Mesh->CommitMeshDescription(0);
		Mesh->ImportVersion = EImportStaticMeshVersion::LastVersion;
		Mesh->bAllowCPUAccess = false;
		Mesh->Build(true);
		Mesh->CreateBodySetup();
		Mesh->GetBodySetup()->CollisionTraceFlag = CTF_UseSimpleAsComplex;
		UE_LOG(LogTOContent, Display, TEXT("mesh %s: %d triangles"), *Name, Mesh->GetRenderData() && Mesh->GetRenderData()->LODResources.Num() ? Mesh->GetRenderData()->LODResources[0].GetNumTriangles() : -1);
		Save(Mesh);
	}
	if (!In.bOk)
	{
		UE_LOG(LogTOContent, Error, TEXT("epilogue.tom is damaged"));
		++Errors;
	}
}

// The game draws everything itself: its map is an empty world.
void TOContent::BuildMap()
{
	UPackage* Package = NewPackage(TEXT("/Game/TheObject/Maps/Stage"));
	UWorld* World = UWorld::CreateWorld(EWorldType::Inactive, false, TEXT("Stage"), Package, false);
	World->SetFlags(RF_Public | RF_Standalone);
	Package->ThisContainsMap();
	Package->MarkPackageDirty();
	FAssetRegistryModule::AssetCreated(World);
	const FString File = FPackageName::LongPackageNameToFilename(Package->GetName(), FPackageName::GetMapPackageExtension());
	if (!UPackage::SavePackage(Package, World, RF_Public | RF_Standalone, *File, GError, nullptr, false, true, SAVE_NoError))
	{
		UE_LOG(LogTOContent, Error, TEXT("cannot save %s"), *File);
		++Errors;
		return;
	}
	UE_LOG(LogTOContent, Display, TEXT("saved %s"), *Package->GetName());
}
