#include "TOEpilogue.h"

#include "TheObject.h"
#include "TOConvert.h"

#include "Components/HierarchicalInstancedStaticMeshComponent.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "TO4Json.h"

ATOEpilogue::ATOEpilogue()
	: bBuilt(false)
{
	Origin = CreateDefaultSubobject<USceneComponent>(TEXT("Origin"));
	SetRootComponent(Origin);
	Origin->SetMobility(EComponentMobility::Movable);
}

void ATOEpilogue::Reveal(bool bShow)
{
	if (!bBuilt)
	{
		bBuilt = true;
		Build();
	}
	SetActorHiddenInGame(!bShow);
}

// Placement written by Tools/epilogue/bake.py: name of the mesh -> list of [x, y, z, turn from x towards z in degrees, scale].
void ATOEpilogue::Build()
{
	TArray<uint8> Bytes;
	const FString Path = FPaths::ProjectContentDir() / TEXT("TheObject/Worlds/EPILOGUE.json");
	to4::JsonValue J;
	std::string Error;
	if (!FFileHelper::LoadFileToArray(Bytes, *Path) || !to4::JsonValue::Parse((const char*)Bytes.GetData(), (size_t)Bytes.Num(), J, Error))
	{
		UE_LOG(LogTheObject, Error, TEXT("exterior: %s %s"), *Path, *TOConvert::Text(Error));
		return;
	}
	const to4::JsonValue& Place = J.Get("place");
	int32 Instances = 0;
	for (size_t k = 0; k < Place.keys.size(); ++k)
	{
		const FString Name = TOConvert::Text(Place.keys[k]);
		const to4::JsonValue& List = Place.items[k];
		UStaticMesh* Mesh = LoadObject<UStaticMesh>(nullptr, *FString::Printf(TEXT("/Game/TheObject/Meshes/SM_%s.SM_%s"), *Name, *Name));
		if (!Mesh || List.Size() == 0)
		{
			UE_LOG(LogTheObject, Error, TEXT("exterior: mesh %s is missing"), *Name);
			continue;
		}
		auto Pose = [](const to4::JsonValue& V)
		{
			return FTransform(FRotator(0.f, -(float)V.At(3).Num(), 0.f), TOConvert::Point(to4::Vec3(V.At(0).Num(), V.At(1).Num(), V.At(2).Num())), FVector((float)V.At(4).Num(1.0)));
		};
		const bool bGrass = Name.StartsWith(TEXT("Grass")), bMany = bGrass || Name.StartsWith(TEXT("Bush")) || (Name.StartsWith(TEXT("Tree")) && List.Size() > 1);
		UStaticMeshComponent* Part = nullptr;
		if (List.Size() == 1)
		{
			Part = NewObject<UStaticMeshComponent>(this);
		}
		else if (bMany)
		{
			UHierarchicalInstancedStaticMeshComponent* Field = NewObject<UHierarchicalInstancedStaticMeshComponent>(this);
			Field->bAutoRebuildTreeOnInstanceChanges = false;
			if (bGrass)
			{
				Field->SetCullDistances(2600, 4200);
			}
			Part = Field;
		}
		else
		{
			Part = NewObject<UInstancedStaticMeshComponent>(this);
		}
		Part->SetMobility(EComponentMobility::Movable);
		Part->SetStaticMesh(Mesh);
		Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Part->SetCastShadow(false);
		Part->bReceivesDecals = false;
		Part->SetupAttachment(Origin);
		if (List.Size() == 1)
		{
			Part->SetRelativeTransform(Pose(List.At(0)));
		}
		Part->RegisterComponent();
		if (UInstancedStaticMeshComponent* Many = Cast<UInstancedStaticMeshComponent>(Part))
		{
			Many->PreAllocateInstancesMemory((int32)List.Size());
			for (size_t i = 0; i < List.Size(); ++i)
			{
				Many->AddInstance(Pose(List.At(i)));
				++Instances;
			}
			if (UHierarchicalInstancedStaticMeshComponent* Field = Cast<UHierarchicalInstancedStaticMeshComponent>(Part))
			{
				Field->BuildTreeIfOutdated(false, true);
			}
		}
		Parts.Add(Part);
	}
	UE_LOG(LogTheObject, Log, TEXT("exterior ready: %d parts, %d instances"), Parts.Num(), Instances);
}
