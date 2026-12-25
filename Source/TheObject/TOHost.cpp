#include "TOHost.h"

#include "TheObject.h"
#include "TOConvert.h"
#include "TOOverlay.h"

#include "DynamicRHI.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "GameFramework/GameUserSettings.h"
#include "GenericPlatform/GenericApplication.h"
#include "HAL/FileManager.h"
#include "HAL/IConsoleManager.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "Widgets/SWindow.h"

FTOHost::FTOHost()
	: bQuit(false)
	, PictureShare(0.f)
{
	Folder = FPaths::ProjectSavedDir() / TEXT("TheObject");
}

bool FTOHost::ReadUser(const std::string& Name, std::string& Out)
{
	TArray<uint8> Bytes;
	if (!FFileHelper::LoadFileToArray(Bytes, *(Folder / TOConvert::Text(Name)), FILEREAD_Silent))
	{
		return false;
	}
	Out.assign((const char*)Bytes.GetData(), (size_t)Bytes.Num());
	return true;
}

bool FTOHost::WriteUser(const std::string& Name, const std::string& Data)
{
	const FString Path = Folder / TOConvert::Text(Name);
	const FString Temporary = Path + TEXT(".tmp");
	IFileManager& Files = IFileManager::Get();
	Files.MakeDirectory(*Folder, true);
	if (!FFileHelper::SaveArrayToFile(TArrayView<const uint8>((const uint8*)Data.data(), (int32)Data.size()), *Temporary))
	{
		UE_LOG(LogTheObject, Warning, TEXT("cannot write %s"), *Temporary);
		return false;
	}
	// the old file stays valid until the new one is complete
	return Files.Move(*Path, *Temporary, true, true, false, true);
}

static void SetCVar(const TCHAR* Name, float Value)
{
	if (IConsoleVariable* Variable = IConsoleManager::Get().FindConsoleVariable(Name))
	{
		Variable->Set(Value, ECVF_SetByGameSetting);
	}
}

// A borderless window always covers the desktop: the chosen resolution is then the one of the picture inside it,
// the interface stays sharp. In the other modes the window itself has the chosen size.
void FTOHost::FitPicture(const to4::DisplaySettings& Display, const FVector2D& Viewport)
{
	double Share = FMath::Clamp(Display.resScale, 50, 100) / 100.0;
	if (Display.window == 1 && Viewport.X > 0 && Viewport.Y > 0)
	{
		Share *= FMath::Min(1.0, (double)FMath::Sqrt((float)Display.res.w * Display.res.h / (Viewport.X * Viewport.Y)));
	}
	const float Wanted = FMath::RoundToFloat(float(FMath::Clamp(Share, 0.35, 1.0) * 200.0)) / 2.f;
	if (Wanted != PictureShare)
	{
		PictureShare = Wanted;
		SetCVar(TEXT("r.ScreenPercentage"), Wanted);
	}
}

void FTOHost::ApplyDisplay(const to4::DisplaySettings& Display)
{
	// Low keeps every mechanic and only removes expensive screen effects.
	static const struct { const TCHAR* Name; float Value[3]; } Table[] =
	{
		{ TEXT("r.SSR.Quality"), { 0.f, 1.f, 3.f } },
		{ TEXT("r.SSR.HalfResSceneColor"), { 1.f, 1.f, 0.f } },
		{ TEXT("r.AmbientOcclusionLevels"), { 0.f, 1.f, 2.f } },
		{ TEXT("r.AmbientOcclusionMaxQuality"), { 0.f, 40.f, 80.f } },
		{ TEXT("r.PostProcessAAQuality"), { 3.f, 4.f, 6.f } },
		{ TEXT("r.BloomQuality"), { 3.f, 4.f, 5.f } },
		{ TEXT("r.Tonemapper.Quality"), { 2.f, 5.f, 5.f } },
		{ TEXT("r.MaxAnisotropy"), { 2.f, 4.f, 8.f } },
		{ TEXT("r.Shadow.MaxResolution"), { 512.f, 1024.f, 2048.f } },
		{ TEXT("r.ShadowQuality"), { 2.f, 3.f, 5.f } },
		{ TEXT("r.LightShaftQuality"), { 0.f, 0.f, 0.f } },
		{ TEXT("r.RefractionQuality"), { 0.f, 1.f, 2.f } },
	};
	const int32 Quality = FMath::Clamp(Display.quality, 0, 2);
	for (const auto& Row : Table)
	{
		SetCVar(Row.Name, Row.Value[Quality]);
	}

	UGameUserSettings* User = GEngine ? GEngine->GetGameUserSettings() : nullptr;
	if (!User)
	{
		return;
	}
	User->SetVSyncEnabled(Display.vsync);
	User->SetFrameRateLimit(Display.fpsLimit > 0 ? (float)Display.fpsLimit : 0.f);
	FString Unused;
	if (!FParse::Param(FCommandLine::Get(), TEXT("TOKeepWindow")) && !GIsEditor)
	{
		const EWindowMode::Type Modes[3] = { EWindowMode::Fullscreen, EWindowMode::WindowedFullscreen, EWindowMode::Windowed };
		User->SetFullscreenMode(Modes[FMath::Clamp(Display.window, 0, 2)]);
		User->SetScreenResolution(FIntPoint(Display.res.w, Display.res.h));
		User->ApplyResolutionSettings(false);
	}
	if (GEngine->GameViewport && GEngine->GameViewport->GetWindow().IsValid())
	{
		GEngine->GameViewport->GetWindow()->SetTitle(FText::FromString(TEXT("The Object")));
	}
	User->ApplyNonResolutionSettings();
}

std::vector<to4::Resolution> FTOHost::Resolutions()
{
	std::vector<to4::Resolution> Result;
	TArray<FIntPoint> List;
	if (UKismetSystemLibrary::GetSupportedFullscreenResolutions(List))
	{
		for (const FIntPoint& P : List)
		{
			if (P.X >= 960 && P.Y >= 540)
			{
				Result.push_back(to4::Resolution(P.X, P.Y));
			}
		}
	}
	if (Result.empty())
	{
		Result.push_back(to4::Resolution(1280, 720));
		Result.push_back(to4::Resolution(1920, 1080));
	}
	return Result;
}

// The game starts with a small picture. On Windows a graphics card with memory of its own gets the one of the screen,
// up to 1920 x 1080.
to4::Resolution FTOHost::FirstPicture()
{
#if PLATFORM_WINDOWS
	FTextureMemoryStats Memory;
	if (GDynamicRHI)
	{
		RHIGetTextureMemoryStats(Memory);
	}
	FDisplayMetrics Screen;
	FDisplayMetrics::RebuildDisplayMetrics(Screen);
	UE_LOG(LogTheObject, Display, TEXT("first start: video memory %lld MB, screen %d x %d"), Memory.DedicatedVideoMemory / (1024 * 1024), Screen.PrimaryDisplayWidth, Screen.PrimaryDisplayHeight);
	if (Memory.DedicatedVideoMemory >= 1800ll * 1024 * 1024 && Screen.PrimaryDisplayWidth >= 1280 && Screen.PrimaryDisplayHeight >= 720)
	{
		if (Screen.PrimaryDisplayWidth > 1920 || Screen.PrimaryDisplayHeight > 1200)
		{
			return to4::Resolution(1920, 1080);
		}
		return to4::Resolution(Screen.PrimaryDisplayWidth, Screen.PrimaryDisplayHeight);
	}
#endif
	return to4::Resolution();
}

std::string FTOHost::FirstLanguage()
{
	return FPlatformMisc::GetDefaultLanguage().StartsWith(TEXT("ru")) ? "ru" : "en";
}

void FTOHost::Quit()
{
	bQuit = true;
}

double FTOHost::TextWidth(const std::string& Text, double Size, int Weight)
{
	return FTOFonts::Get().Width(TOConvert::Text(Text), Size, Weight);
}
