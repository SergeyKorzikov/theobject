#include "TOBuilders.h"

#include "Engine/Texture2D.h"
#include "HAL/FileManager.h"
#include "IImageWrapper.h"
#include "IImageWrapperModule.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Modules/ModuleManager.h"

// T_Name_BC.jpg colour, T_Name_N.jpg normal with green down, T_Name_ORM.jpg occlusion, roughness, metalness.
void TOContent::BuildTextures()
{
	IImageWrapperModule& Images = FModuleManager::LoadModuleChecked<IImageWrapperModule>(TEXT("ImageWrapper"));
	const FString Folder = SourceDir() / TEXT("Textures");
	TArray<FString> Files;
	IFileManager::Get().FindFiles(Files, *(Folder / TEXT("*.*")), true, false);
	for (const FString& File : Files)
	{
		const FString Extension = FPaths::GetExtension(File).ToLower();
		if (Extension != TEXT("jpg") && Extension != TEXT("png"))
		{
			continue;
		}
		const FString Name = FPaths::GetBaseFilename(File);
		TArray<uint8> Bytes;
		TArray64<uint8> Pixels;
		TSharedPtr<IImageWrapper> Image = Images.CreateImageWrapper(Extension == TEXT("jpg") ? EImageFormat::JPEG : EImageFormat::PNG);
		if (!FFileHelper::LoadFileToArray(Bytes, *(Folder / File)) || !Image.IsValid() || !Image->SetCompressed(Bytes.GetData(), Bytes.Num()) || !Image->GetRaw(ERGBFormat::BGRA, 8, Pixels))
		{
			UE_LOG(LogTOContent, Error, TEXT("cannot read %s"), *File);
			++Errors;
			continue;
		}
		UTexture2D* Texture = NewAsset<UTexture2D>(TEXT("/Game/TheObject/Textures"), Name);
		Texture->PreEditChange(nullptr);
		Texture->Source.Init(Image->GetWidth(), Image->GetHeight(), 1, 1, TSF_BGRA8, Pixels.GetData());
		Texture->Source.UseHashAsGuid();
		Texture->LODGroup = TEXTUREGROUP_World;
		Texture->MipGenSettings = TMGS_FromTextureGroup;
		const bool bOverlay = Name.Contains(TEXT("Formwork"));
		if (Name.EndsWith(TEXT("_N")))
		{
			Texture->SRGB = false;
			Texture->CompressionSettings = TC_Normalmap;
			Texture->LODGroup = TEXTUREGROUP_WorldNormalMap;
		}
		else if (Name.EndsWith(TEXT("_ORM")) || (bOverlay && Name.EndsWith(TEXT("_BC"))))
		{
			// the overlay multiplies the colour below it and is stored as plain numbers
			Texture->SRGB = false;
			Texture->CompressionSettings = TC_Masks;
		}
		else
		{
			Texture->SRGB = true;
			Texture->CompressionSettings = TC_Default;
			// the exterior appears at once behind the white light
			Texture->NeverStream = Name.StartsWith(TEXT("T_Site"));
		}
		Texture->PostEditChange();
		Save(Texture);
	}
}
