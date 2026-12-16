#include "TOContentCommandlet.h"

#include "TOBuilders.h"

#include "AssetRegistryModule.h"
#include "Misc/PackageName.h"
#include "Misc/Paths.h"
#include "UObject/Package.h"

namespace TOContent
{
	DEFINE_LOG_CATEGORY(LogTOContent);
	int32 Errors = 0;

	FString SourceDir()
	{
		return FPaths::ProjectDir() / TEXT("SourceAssets");
	}

	UPackage* NewPackage(const FString& Path)
	{
		UPackage* Package = CreatePackage(*Path);
		Package->FullyLoad();
		return Package;
	}

	bool Save(UObject* Asset)
	{
		UPackage* Package = Asset->GetOutermost();
		Package->MarkPackageDirty();
		FAssetRegistryModule::AssetCreated(Asset);
		const FString File = FPackageName::LongPackageNameToFilename(Package->GetName(), FPackageName::GetAssetPackageExtension());
		if (!UPackage::SavePackage(Package, Asset, RF_Public | RF_Standalone, *File, GError, nullptr, false, true, SAVE_NoError))
		{
			UE_LOG(LogTOContent, Error, TEXT("cannot save %s"), *File);
			++Errors;
			return false;
		}
		UE_LOG(LogTOContent, Display, TEXT("saved %s"), *Package->GetName());
		return true;
	}
}

UTOContentCommandlet::UTOContentCommandlet()
{
	IsClient = false;
	IsServer = false;
	IsEditor = true;
	LogToConsole = true;
}

int32 UTOContentCommandlet::Main(const FString& Params)
{
	using namespace TOContent;
	FString Only;
	FParse::Value(*Params, TEXT("only="), Only, false);
	auto Wanted = [&Only](const TCHAR* Part) { return Only.IsEmpty() || Only.Contains(Part); };
	if (Wanted(TEXT("textures"))) TOContent::BuildTextures();
	if (Wanted(TEXT("materials"))) TOContent::BuildMaterials();
	if (Wanted(TEXT("sounds"))) TOContent::BuildSounds();
	if (Wanted(TEXT("meshes"))) TOContent::BuildMeshes();
	if (Wanted(TEXT("map"))) TOContent::BuildMap();
	UE_LOG(LogTOContent, Display, TEXT("content finished, errors: %d"), TOContent::Errors);
	return TOContent::Errors ? 1 : 0;
}
