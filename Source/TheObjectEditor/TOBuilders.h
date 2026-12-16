// Pieces of the content commandlet.
#pragma once

#include "CoreMinimal.h"

class UObject;
class UPackage;
class UTexture;
class UMaterialParameterCollection;

namespace TOContent
{
	DECLARE_LOG_CATEGORY_EXTERN(LogTOContent, Log, All);

	// Counts every failure; the commandlet returns it.
	extern int32 Errors;

	FString SourceDir();
	UPackage* NewPackage(const FString& Path);
	bool Save(UObject* Asset);
	template <class T> T* NewAsset(const FString& Folder, const FString& Name)
	{
		UPackage* Package = NewPackage(Folder / Name);
		return NewObject<T>(Package, *Name, RF_Public | RF_Standalone);
	}

	void BuildTextures();
	void BuildMaterials();
	void BuildSounds();
	void BuildMeshes();
	void BuildMap();
}
