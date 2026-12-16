#include "TOContentCommandlet.h"

#include "TOBuilders.h"

#include "AssetRegistryModule.h"
#include "Misc/PackageName.h"
#include "Misc/Paths.h"
#include "Misc/SecureHash.h"
#include "UObject/Package.h"

namespace TOContent
{
	DEFINE_LOG_CATEGORY(LogTOContent);
	int32 Errors = 0;

	FString SourceDir()
	{
		return FPaths::ProjectDir() / TEXT("SourceAssets");
	}

	FGuid StableId(const void* Data, int64 Size, const FString& Name)
	{
		FMD5 Digest;
		const FTCHARToUTF8 Utf8(*Name);
		Digest.Update((const uint8*)Utf8.Get(), Utf8.Length());
		Digest.Update((const uint8*)Data, Size);
		uint8 Bytes[16];
		Digest.Final(Bytes);
		uint32 Words[4];
		FMemory::Memcpy(Words, Bytes, 16);
		return FGuid(Words[0], Words[1], Words[2], Words[3]);
	}

	FGuid StableId(const FString& Text)
	{
		return StableId("", 0, Text);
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
