#include "TOStage.h"

#include "TheObject.h"
#include "TOConvert.h"
#include "TOEpilogue.h"
#include "TOHost.h"
#include "TOMeshComponent.h"
#include "TOOverlay.h"
#include "TOPlayerController.h"
#include "TOSound.h"

#include "Async/Async.h"
#include "Camera/CameraComponent.h"
#include "Components/SceneCaptureComponentCube.h"
#include "Components/SpotLightComponent.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Engine/TextureRenderTargetCube.h"
#include "Engine/World.h"
#include "Framework/Application/SlateApplication.h"
#include "HAL/PlatformMisc.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialParameterCollection.h"
#include "Materials/MaterialParameterCollectionInstance.h"
#include "Misc/App.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"
#include "UObject/UObjectIterator.h"
#include "Widgets/Layout/SBackgroundBlur.h"
#include "Widgets/SOverlay.h"
#if WITH_EDITOR
#include "ShaderCompiler.h"
#endif

using namespace to4;

namespace
{

struct FLoaded
{
	int32 Index;
	std::shared_ptr<const World> Chapter;
	std::string Error;
	EpilogueSite Site;
	bool bSite;
	FLoaded() : Index(-1), bSite(false) {}
};

struct FSliced
{
	uint64 Id;
	FTOMeshPtr Mesh;
	double Milliseconds;
	FSliced() : Id(0), Milliseconds(0) {}
};

std::string ReadContent(const FString& Relative)
{
	TArray<uint8> Bytes;
	const FString Path = FPaths::ProjectContentDir() / Relative;
	if (!FFileHelper::LoadFileToArray(Bytes, *Path))
	{
		UE_LOG(LogTheObject, Error, TEXT("cannot read %s"), *Path);
		return std::string();
	}
	return std::string((const char*)Bytes.GetData(), (size_t)Bytes.Num());
}

// Unit sphere in section coordinates with the irradiance of the eight directional probes of the hypersphere.
void AppendBall(const SceneBall& Ball, const SphereDef& Def, const Mat4& M, MeshSection& Out)
{
	const int32 Rings = 24, Segments = 48;
	const uint32 Base = (uint32)Out.v.size();
	for (int32 r = 0; r <= Rings; ++r)
	{
		const double A = PI * r / Rings;
		for (int32 s = 0; s <= Segments; ++s)
		{
			const double B = 2.0 * PI * s / Segments;
			const Vec3 N(std::sin(A) * std::cos(B), std::cos(A), std::sin(A) * std::sin(B));
			MeshVertex V;
			FMemory::Memzero(V);
			const double Nn[3] = { N.x, N.y, N.z }, P[3] = { Ball.p.x, Ball.p.y, Ball.p.z };
			for (int32 k = 0; k < 3; ++k)
			{
				V.n[k] = (float)Nn[k];
				V.p[k] = (float)(P[k] + Nn[k] * Ball.r);
			}
			V.uv[0] = (float)(s * 0.1);
			V.uv[1] = (float)(r * 0.1);
			V.uv[6] = 1.f;
			const Vec3 E = ProbeIrradiance(Def.probe, M.c[0] * N.x + M.c[1] * N.y + M.c[2] * N.z);
			const float Rgb[3] = { (float)E.x, (float)E.y, (float)E.z };
			EncodeLight(Rgb, V.c);
			Out.v.push_back(V);
		}
	}
	for (int32 r = 0; r < Rings; ++r)
	{
		for (int32 s = 0; s < Segments; ++s)
		{
			const uint32 A = Base + r * (Segments + 1) + s, B = A + 1, C = A + Segments + 1, E = C + 1;
			const uint32 Tri[6] = { A, B, C, B, E, C };
			for (uint32 Id : Tri) Out.i.push_back(Id);
		}
	}
}

double NowSeconds() { return FPlatformTime::Seconds(); }

} // namespace

struct ATOStage::FImpl
{
	FTOHost Host;
	App Core;
	FTOSound Sound;
	TSharedPtr<STOOverlay> Overlay;
	TSharedPtr<SWidget> Root;
	TSharedPtr<SBackgroundBlur> Blur;

	TFuture<FLoaded> Loading;
	bool bLoading;
	TFuture<FSliced> Slicing;
	bool bSlicing;
	FDelegateHandle Activation;

	std::shared_ptr<const World> LibraryOf;
	std::shared_ptr<const World> PendingLibrary;
	uint64 ShownSlice;
	uint32 LooseHash, BallHash;
	double MirrorTime;
	uint64 MirrorSlice;
	int32 MirrorIndex;
	bool bEpilogue;
	FVector2D Viewport;
	// Frame times of the last half minute, written to the local log only.
	TArray<float> FrameTimes;
	float FrameSum = 0.f;

	// statistics for automatic runs
	int32 Slices;
	double SliceSum, SliceMax;
	int32 TriangleMax;

	// automatic runs: -TORun=views|play
	FString Script, OutDir;
	TArray<int32> Levels;
	int32 Step, View, Wait, Quiet;
	double Clock;
	int32 LastChapter;
	int32 Speed;

	FImpl()
		: Core(Host), bLoading(false), bSlicing(false), ShownSlice(0), LooseHash(0), BallHash(0), MirrorTime(-1), MirrorSlice(0), MirrorIndex(-1), bEpilogue(false), Viewport(1280, 720),
		  Slices(0), SliceSum(0), SliceMax(0), TriangleMax(0), Step(0), View(0), Wait(0), Quiet(0), Clock(0), LastChapter(-2), Speed(1)
	{
	}
};

ATOStage::ATOStage()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.TickGroup = TG_PrePhysics;
	Player = nullptr;
	Epilogue = nullptr;
	MirrorTarget = nullptr;
	Globals = nullptr;

	Origin = CreateDefaultSubobject<USceneComponent>(TEXT("Origin"));
	SetRootComponent(Origin);
	Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("Camera"));
	Camera->SetupAttachment(Origin);
	Camera->bConstrainAspectRatio = false;
	Section = CreateDefaultSubobject<UTOMeshComponent>(TEXT("Section"));
	Section->SetupAttachment(Origin);
	Loose = CreateDefaultSubobject<UTOMeshComponent>(TEXT("Loose"));
	Loose->SetupAttachment(Origin);
	Balls = CreateDefaultSubobject<UTOMeshComponent>(TEXT("Balls"));
	Balls->SetupAttachment(Origin);
	for (int32 i = 0; i < 3; ++i)
	{
		USpotLightComponent* Lamp = CreateDefaultSubobject<USpotLightComponent>(*FString::Printf(TEXT("Lamp%d"), i));
		Lamp->SetupAttachment(Origin);
		Lamp->SetMobility(EComponentMobility::Movable);
		Lamp->SetVisibility(false);
		Lamps.Add(Lamp);
	}
	Mirror = CreateDefaultSubobject<USceneCaptureComponentCube>(TEXT("Mirror"));
	Mirror->SetupAttachment(Origin);
	Mirror->bCaptureEveryFrame = false;
	Mirror->bCaptureOnMovement = false;
}

ATOStage::~ATOStage() {}

void ATOStage::BeginPlay()
{
	Super::BeginPlay();
	D = MakeShared<FImpl>();

	FParse::Value(FCommandLine::Get(), TEXT("TORun="), D->Script);
	if (!D->Script.IsEmpty())
	{
		D->Host.Folder = FPaths::ProjectSavedDir() / TEXT("TheObjectTest");
		IFileManager::Get().DeleteDirectory(*D->Host.Folder, false, true);
		D->OutDir = FPaths::ProjectSavedDir() / TEXT("Review");
		FParse::Value(FCommandLine::Get(), TEXT("TOOut="), D->OutDir);
		FParse::Value(FCommandLine::Get(), TEXT("TOSpeed="), D->Speed);
		FString List;
		if (FParse::Value(FCommandLine::Get(), TEXT("TOLevels="), List, false))
		{
			TArray<FString> Parts;
			List.ParseIntoArray(Parts, TEXT(","));
			for (const FString& Part : Parts) D->Levels.Add(FCString::Atoi(*Part));
		}
		if (D->Levels.Num() == 0)
		{
			for (int32 i = 0; i < kChapters; ++i) D->Levels.Add(i);
		}
	}

	Globals = LoadObject<UMaterialParameterCollection>(nullptr, TEXT("/Game/TheObject/Materials/MPC_Section.MPC_Section"));
	if (!Globals)
	{
		UE_LOG(LogTheObject, Error, TEXT("material parameters are missing, run the TOContent commandlet"));
	}
	D->Sound.Init(this, &Keep);

	MirrorTarget = NewObject<UTextureRenderTargetCube>(this);
	MirrorTarget->bHDR = true;
	MirrorTarget->ClearColor = FLinearColor::Black;
	MirrorTarget->InitAutoFormat(256);
	Mirror->TextureTarget = MirrorTarget;
	Mirror->HideComponent(Balls);
	Mirror->HideComponent(Loose);
	Mirror->ShowFlags.SetAmbientOcclusion(false);
	Mirror->ShowFlags.SetScreenSpaceReflections(false);
	Mirror->ShowFlags.SetBloom(false);
	Mirror->ShowFlags.SetTemporalAA(false);

	if (!D->Script.IsEmpty())
	{
		for (TObjectIterator<UPrimitiveComponent> It; It; ++It)
		{
			if (It->GetWorld() == GetWorld() && It->IsRegistered() && It->GetOwner() != this)
			{
				UE_LOG(LogTheObject, Display, TEXT("TORUN foreign component %s at %s, size %s, visible %d"), *It->GetPathName(), *It->Bounds.Origin.ToString(), *It->Bounds.BoxExtent.ToString(), It->IsVisible() ? 1 : 0);
			}
		}
	}
	D->Core.Start();
	if (D->Script == TEXT("play"))
	{
		D->Core.SetAutopilot(true);
	}
	if (FSlateApplication::IsInitialized())
	{
		D->Activation = FSlateApplication::Get().OnApplicationActivationStateChanged().AddUObject(this, &ATOStage::OnActivation);
	}
}

void ATOStage::EndPlay(const EEndPlayReason::Type Reason)
{
	if (D.IsValid())
	{
		if (D->bLoading) D->Loading.Wait();
		if (D->bSlicing) D->Slicing.Wait();
		D->Sound.Stop();
		if (FSlateApplication::IsInitialized() && D->Activation.IsValid())
		{
			FSlateApplication::Get().OnApplicationActivationStateChanged().Remove(D->Activation);
		}
		if (D->Root.IsValid() && GEngine && GEngine->GameViewport)
		{
			GEngine->GameViewport->RemoveViewportWidgetContent(D->Root.ToSharedRef());
		}
		D.Reset();
	}
	Super::EndPlay(Reason);
}

void ATOStage::Attach(ATOPlayerController* InPlayer)
{
	Player = InPlayer;
	Player->Stage = this;
	Player->SetViewTarget(this);
	if (D.IsValid() && GEngine && GEngine->GameViewport && !D->Root.IsValid())
	{
		D->Root = SNew(SOverlay)
			.Visibility(EVisibility::HitTestInvisible)
			+ SOverlay::Slot()
			[
				SAssignNew(D->Blur, SBackgroundBlur)
				.BlurStrength(0.f)
			]
			+ SOverlay::Slot()
			[
				SAssignNew(D->Overlay, STOOverlay)
			];
		GEngine->GameViewport->AddViewportWidgetContent(D->Root.ToSharedRef(), 10);
	}
}

void ATOStage::OnActivation(bool bActive)
{
	if (D.IsValid() && D->Script.IsEmpty())
	{
		D->Core.OnFocus(bActive);
	}
}

void ATOStage::HandleKey(const FKey& Key, EInputEvent Event)
{
	if (!D.IsValid() || !D->Script.IsEmpty() || (Event != IE_Pressed && Event != IE_Released && Event != IE_DoubleClick))
	{
		return;
	}
	if (Key == EKeys::MouseScrollUp || Key == EKeys::MouseScrollDown)
	{
		if (Event == IE_Pressed) D->Core.OnWheel(Key == EKeys::MouseScrollUp ? 1.0 : -1.0);
		return;
	}
	D->Core.OnKey(TOConvert::Narrow(Key.GetFName().ToString()), Event != IE_Released);
}

void ATOStage::HandleMouse(float Dx, float Dy)
{
	if (D.IsValid() && D->Script.IsEmpty())
	{
		D->Core.OnMouse(Dx, Dy);
	}
}

// ------------------------------------------------------------------------------------------------ streaming

void ATOStage::PumpChapters(bool bWait)
{
	if (D->bLoading && (bWait || D->Loading.IsReady()))
	{
		const FLoaded Done = D->Loading.Get();
		D->bLoading = false;
		if (Done.bSite)
		{
			D->Core.GiveSite(Done.Site);
		}
		if (Done.Chapter)
		{
			D->Core.GiveChapter(Done.Index, Done.Chapter);
			UE_LOG(LogTheObject, Log, TEXT("chapter %d ready: %d pieces"), Done.Index, (int32)Done.Chapter->pieces.size());
		}
		else
		{
			UE_LOG(LogTheObject, Error, TEXT("chapter %d: %s"), Done.Index, *TOConvert::Text(Done.Error));
			D->Core.ChapterFailed(Done.Index, Done.Error);
		}
	}
	const int32 Wanted = D->Core.WantedChapter();
	if (Wanted >= 0 && !D->bLoading)
	{
		D->bLoading = true;
		D->Loading = Async(EAsyncExecution::ThreadPool, [Wanted]()
		{
			FLoaded Result;
			Result.Index = Wanted;
			const FString Base = FString::Printf(TEXT("TheObject/Worlds/L%02d"), Wanted);
			const std::string Manifest = ReadContent(Base + TEXT(".json")), Binary = ReadContent(Base + TEXT(".o4w"));
			if (!Manifest.empty() && !Binary.empty())
			{
				Result.Chapter = LoadChapter(Manifest, Binary, Result.Error, ReadContent(Base + TEXT(".nav")));
			}
			else
			{
				Result.Error = "files are missing";
			}
			if (Wanted == 0 || Wanted == kChapters - 1)
			{
				const std::string Site = ReadContent(TEXT("TheObject/Worlds/EPILOGUE.json"));
				Result.bSite = !Site.empty() && Result.Site.Load(Site);
			}
			return Result;
		});
	}
}

void ATOStage::PumpSections(bool bWait)
{
	if (D->bSlicing && (bWait || D->Slicing.IsReady()))
	{
		const FSliced Done = D->Slicing.Get();
		D->bSlicing = false;
		UseLibrary();
		Section->Show(Done.Mesh, Library);
		D->ShownSlice = Done.Id;
		D->Core.SliceDone(Done.Id);
		++D->Slices;
		D->SliceSum += Done.Milliseconds;
		D->SliceMax = FMath::Max(D->SliceMax, Done.Milliseconds);
		D->TriangleMax = FMath::Max(D->TriangleMax, UTOMeshComponent::Triangles(Done.Mesh));
	}
	if (!D->bSlicing)
	{
		const SliceJob Job = D->Core.NextSlice();
		if (Job.id)
		{
			D->PendingLibrary = Job.world;
			D->bSlicing = true;
			D->Slicing = Async(EAsyncExecution::ThreadPool, [Job]()
			{
				const double Start = NowSeconds();
				std::vector<MeshSection> Sections;
				Slicer(*Job.world).Build(Job.rq, Sections);
				FSliced Result;
				Result.Id = Job.id;
				Result.Mesh = UTOMeshComponent::Prepare(Sections);
				Result.Milliseconds = (NowSeconds() - Start) * 1000.0;
				return Result;
			});
		}
	}
}

// Materials of a chapter, in the order of its table; the last entry is the luminous mark of the stations.
void ATOStage::UseLibrary()
{
	if (!D->PendingLibrary || D->LibraryOf == D->PendingLibrary)
	{
		return;
	}
	D->LibraryOf = D->PendingLibrary;
	Library.Reset();
	Polished.Reset();
	const World& W = *D->LibraryOf;
	for (size_t i = 0; i <= W.m.materials.size(); ++i)
	{
		const FString Id = i < W.m.materials.size() ? TOConvert::Text(W.m.materials[i].id) : FString(TEXT("LightMark"));
		UMaterialInterface* Material = LoadObject<UMaterialInterface>(nullptr, *FString::Printf(TEXT("/Game/TheObject/Materials/MI_%s.MI_%s"), *Id, *Id));
		if (!Material)
		{
			UE_LOG(LogTheObject, Error, TEXT("material %s is missing"), *Id);
		}
		else if (Id == TEXT("Chrome") || Id == TEXT("CeramicWhite") || Id == TEXT("KeyMetal"))
		{
			UMaterialInstanceDynamic* Body = UMaterialInstanceDynamic::Create(Material, this);
			Body->SetTextureParameterValue(TEXT("Surroundings"), MirrorTarget);
			Polished.Add(Body);
			Material = Body;
		}
		Library.Add(Material);
	}
	D->LooseHash = D->BallHash = 0;
	D->MirrorIndex = -1;
}

// ------------------------------------------------------------------------------------------------ presentation

ATOEpilogue* ATOStage::Outside()
{
	if (!Epilogue)
	{
		Epilogue = GetWorld()->SpawnActor<ATOEpilogue>(ATOEpilogue::StaticClass());
	}
	return Epilogue;
}

void ATOStage::ShowScene()
{
	const SceneFrame& S = D->Core.Scene();
	if (S.epilogue != D->bEpilogue)
	{
		D->bEpilogue = S.epilogue;
		Outside()->Reveal(S.epilogue);
	}
	else if (!Epilogue && D->Core.Chapter() == kChapters - 1)
	{
		// the exterior is loaded while the last chapter fades in
		Outside()->Reveal(false);
	}
	const bool bInside = S.active && !S.epilogue;
	Section->SetVisibility(bInside);
	Loose->SetVisibility(bInside);
	Balls->SetVisibility(bInside);
	if (S.active || S.epilogue)
	{
		const FVector Eye = TOConvert::Point(S.eye) + (S.epilogue && Epilogue ? Epilogue->GetActorLocation() : FVector::ZeroVector);
		Camera->SetWorldLocationAndRotation(Eye, FRotationMatrix::MakeFromXZ(TOConvert::Dir(S.forward), TOConvert::Dir(S.up)).ToQuat());
		Camera->SetFieldOfView((float)S.hfov);
	}
	if (bInside)
	{
		ShowLoose();
		ShowLights();
		ShowMirrors();
	}
	else
	{
		for (USpotLightComponent* Lamp : Lamps) Lamp->SetVisibility(false);
	}
	ShowLook();
}

static uint32 HashOf(const std::vector<MeshSection>& Sections)
{
	uint32 Hash = 17;
	for (size_t i = 0; i < Sections.size(); ++i)
	{
		Hash = FCrc::MemCrc32(Sections[i].v.data(), (int32)(Sections[i].v.size() * sizeof(MeshVertex)), Hash + Sections[i].mat);
	}
	return Hash;
}

void ATOStage::ShowLoose()
{
	const SceneFrame& S = D->Core.Scene();
	const uint32 Hash = HashOf(S.loose);
	if (Hash != D->LooseHash)
	{
		D->LooseHash = Hash;
		Loose->Show(UTOMeshComponent::Prepare(S.loose), Library);
	}
	std::vector<MeshSection> Bodies;
	if (D->LibraryOf)
	{
		for (size_t i = 0; i < S.balls.size(); ++i)
		{
			MeshSection Body;
			Body.mat = S.balls[i].mat;
			Body.group = 0;
			AppendBall(S.balls[i], D->LibraryOf->m.spheres[S.balls[i].index], S.m, Body);
			Bodies.push_back(Body);
		}
	}
	const uint32 BallHash = HashOf(Bodies);
	if (BallHash != D->BallHash)
	{
		D->BallHash = BallHash;
		Balls->Show(UTOMeshComponent::Prepare(Bodies), Library);
	}
}

void ATOStage::ShowLights()
{
	const SceneFrame& S = D->Core.Scene();
	int32 Used = 0;
	for (size_t i = 0; i < S.lights.size() && Used < Lamps.Num(); ++i)
	{
		const SceneLight& L = S.lights[i];
		if (!L.spot)
		{
			continue;
		}
		USpotLightComponent* Lamp = Lamps[Used++];
		const FVector Dir = TOConvert::Dir(L.dir);
		Lamp->SetWorldLocationAndRotation(TOConvert::Point(L.p), FRotationMatrix::MakeFromX(Dir).ToQuat());
		Lamp->SetIntensityUnits(ELightUnits::Candelas);
		Lamp->SetIntensity((float)(L.candela * S.exposure));
		Lamp->SetLightColor(TOConvert::Color(L.color), false);
		Lamp->SetAttenuationRadius((float)(L.radius * 100.0));
		Lamp->SetInnerConeAngle((float)L.inner);
		Lamp->SetOuterConeAngle((float)L.outer);
		Lamp->SetSourceRadius(5.f);
		Lamp->SetCastShadows(L.shadow);
		Lamp->SetVisibility(true);
	}
	for (int32 i = Used; i < Lamps.Num(); ++i)
	{
		Lamps[i]->SetVisibility(false);
	}
}

// Polished bodies reflect the section around them.  One cube follows the nearest body and is refreshed when the section changes.
void ATOStage::ShowMirrors()
{
	if (Polished.Num() == 0 || D->Core.Config().display.quality == 0)
	{
		return;
	}
	const SceneFrame& S = D->Core.Scene();
	double Best = 24.0;
	int32 Index = -1;
	FVector Center = FVector::ZeroVector;
	auto Consider = [&](int32 Id, const Vec3& P, int32 Material)
	{
		const double Distance = (P - S.eye).Len();
		if (Material >= 0 && Library.IsValidIndex(Material) && Polished.Contains(Library[Material]) && Distance < Best)
		{
			Best = Distance;
			Index = Id;
			Center = TOConvert::Point(P);
		}
	};
	for (size_t i = 0; i < S.balls.size(); ++i)
	{
		Consider((int32)i, S.balls[i].p, S.balls[i].mat);
	}
	for (size_t i = 0; i < S.loose.size(); ++i)
	{
		if (S.loose[i].mat < 0 || S.loose[i].v.empty()) continue;
		Vec3 Sum;
		for (size_t k = 0; k < S.loose[i].v.size(); ++k) Sum = Sum + Vec3(S.loose[i].v[k].p[0], S.loose[i].v[k].p[1], S.loose[i].v[k].p[2]);
		Consider(100 + (int32)i, Sum * (1.0 / S.loose[i].v.size()), S.loose[i].mat);
	}
	if (Index < 0)
	{
		return;
	}
	const double Now = NowSeconds();
	const bool bMoved = FVector::DistSquared(Center, Mirror->GetComponentLocation()) > 1.f;
	if ((Index != D->MirrorIndex || D->MirrorSlice != D->ShownSlice || bMoved) && Now - D->MirrorTime > 0.12)
	{
		D->MirrorIndex = Index;
		D->MirrorSlice = D->ShownSlice;
		D->MirrorTime = Now;
		Mirror->SetWorldLocation(Center);
		Mirror->CaptureScene();
	}
}

void ATOStage::ShowLook()
{
	const SceneFrame& S = D->Core.Scene();
	if (Globals && GetWorld())
	{
		if (UMaterialParameterCollectionInstance* Set = GetWorld()->GetParameterCollectionInstance(Globals))
		{
			Set->SetScalarParameterValue(TEXT("Exposure"), (float)S.exposure);
			Set->SetScalarParameterValue(TEXT("Clock"), (float)FMath::Fmod(S.time, 3600.0));
			Set->SetVectorParameterValue(TEXT("Fog"), FLinearColor((float)S.fogColor.x, (float)S.fogColor.y, (float)S.fogColor.z, (float)S.fogDensity));
		}
	}
	FPostProcessSettings& P = Camera->PostProcessSettings;
	Camera->PostProcessBlendWeight = 1.f;
	P.bOverride_AutoExposureMethod = true;
	P.AutoExposureMethod = AEM_Histogram;
	P.bOverride_AutoExposureMinBrightness = P.bOverride_AutoExposureMaxBrightness = P.bOverride_AutoExposureBias = true;
	P.AutoExposureMinBrightness = P.AutoExposureMaxBrightness = 1.f;
	P.AutoExposureBias = 0.f;
	P.bOverride_BloomIntensity = P.bOverride_BloomThreshold = true;
	P.BloomIntensity = (float)(0.20 * S.bloom);
	P.BloomThreshold = -1.f;
	P.bOverride_VignetteIntensity = true;
	P.VignetteIntensity = (float)(0.22 + 0.7 * S.vignette);
	P.bOverride_SceneColorTint = true;
	P.SceneColorTint = TOConvert::Color(S.tint);
	P.bOverride_MotionBlurAmount = true;
	P.MotionBlurAmount = 0.f;
	P.bOverride_LensFlareIntensity = true;
	P.LensFlareIntensity = 0.f;
	P.bOverride_SceneFringeIntensity = true;
	P.SceneFringeIntensity = 0.f;
	P.bOverride_GrainIntensity = true;
	P.GrainIntensity = 0.f;
	P.bOverride_ScreenSpaceReflectionIntensity = P.bOverride_ScreenSpaceReflectionQuality = P.bOverride_ScreenSpaceReflectionMaxRoughness = true;
	P.ScreenSpaceReflectionIntensity = 100.f;
	P.ScreenSpaceReflectionQuality = 60.f;
	P.ScreenSpaceReflectionMaxRoughness = 0.5f;
	P.bOverride_AmbientOcclusionIntensity = P.bOverride_AmbientOcclusionRadius = P.bOverride_AmbientOcclusionStaticFraction = P.bOverride_AmbientOcclusionRadiusInWS = P.bOverride_AmbientOcclusionPower = P.bOverride_AmbientOcclusionBias = true;
	P.AmbientOcclusionIntensity = 0.32f;
	P.AmbientOcclusionRadius = 55.f;
	P.AmbientOcclusionRadiusInWS = 1;
	P.AmbientOcclusionStaticFraction = 1.f;
	P.AmbientOcclusionPower = 1.2f;
	P.AmbientOcclusionBias = 3.f;

	if (D->Overlay.IsValid())
	{
		D->Overlay->Present(D->Core.Ui(), S.fade, S.fadeColor);
	}
	if (D->Blur.IsValid())
	{
		const float Strength = (float)(14.0 * D->Core.Ui().blur * D->Viewport.Y / 1080.0);
		D->Blur->SetBlurStrength(Strength);
		D->Blur->SetVisibility(Strength > 0.05f ? EVisibility::HitTestInvisible : EVisibility::Collapsed);
	}
}

// ------------------------------------------------------------------------------------------------ frame

void ATOStage::Frame(double Seconds)
{
	PumpChapters(false);
	PumpSections(false);
	D->Core.Advance(Seconds, D->Viewport.X, D->Viewport.Y);
	PumpSections(false);
}

void ATOStage::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (!D.IsValid())
	{
		return;
	}
	if (GEngine && GEngine->GameViewport)
	{
		GEngine->GameViewport->GetViewportSize(D->Viewport);
		if (D->Viewport.X < 16 || D->Viewport.Y < 16) D->Viewport = FVector2D(1280, 720);
	}
	D->Host.FitPicture(D->Core.Config().display, D->Viewport);
	if (D->Core.Screen() == ScrPlay || D->Core.Screen() == ScrEpilogue)
	{
		D->FrameTimes.Add(DeltaSeconds);
		D->FrameSum += DeltaSeconds;
		if (D->FrameSum >= 30.f)
		{
			D->FrameTimes.Sort();
			const int32 N = D->FrameTimes.Num();
			UE_LOG(LogTheObject, Display, TEXT("speed %s: mean %.1f ms, 95%% below %.1f ms, longest %.0f ms, window %.0fx%.0f, picture %.0fx%.0f, quality %d"),
				D->Core.Screen() == ScrEpilogue ? TEXT("epilogue") : *TOConvert::Text(ChapterId(FMath::Max(0, D->Core.Chapter()))), 1000.f * D->FrameSum / N, 1000.f * D->FrameTimes[N * 95 / 100], 1000.f * D->FrameTimes.Last(),
				D->Viewport.X, D->Viewport.Y, D->Viewport.X * D->Host.Share() / 100.f, D->Viewport.Y * D->Host.Share() / 100.f, D->Core.Config().display.quality);
			UE_LOG(LogTheObject, Display, TEXT("music:%s, audio device %s"), *D->Sound.Report(), GetWorld()->GetAudioDevice() ? TEXT("yes") : TEXT("no"));
			D->FrameTimes.Reset();
			D->FrameSum = 0.f;
		}
	}
	const bool bCursor = D->Core.WantsCursor() && D->Script.IsEmpty();
	if (Player)
	{
		Player->UseCursor(bCursor);
		if (bCursor)
		{
			float X = 0, Y = 0;
			if (Player->GetMousePosition(X, Y))
			{
				const double K = 1080.0 / D->Viewport.Y;
				D->Core.OnPointer(X * K, Y * K);
			}
		}
	}
	FApp::SetUnfocusedVolumeMultiplier(D->Core.Config().audio.muteUnfocused ? 0.f : 1.f);

	if (!D->Script.IsEmpty())
	{
		RunScript(DeltaSeconds);
	}
	else
	{
		Frame(DeltaSeconds);
	}
	ShowScene();
	const FRotationMatrix View(Camera->GetComponentRotation());
	D->Sound.Update(D->Core.Audio(), Camera->GetComponentLocation(), View.GetScaledAxis(EAxis::Y), View.GetScaledAxis(EAxis::Z), View.GetScaledAxis(EAxis::X));

	if (D->Host.bQuit)
	{
		D->Host.bQuit = false;
		UKismetSystemLibrary::QuitGame(this, Player, EQuitPreference::Quit, false);
	}
}

// Automatic runs for the build machine: pictures of every authored view, or the whole campaign played by the autopilot.
void ATOStage::RunScript(float DeltaSeconds)
{
	auto Finish = [this](bool bOk)
	{
		UE_LOG(LogTheObject, Display, TEXT("TORUN %s: %s; sections %d, mean %.1f ms, max %.1f ms, triangles up to %d, missing sounds %d"), *D->Script, bOk ? TEXT("PASSED") : TEXT("FAILED"),
			D->Slices, D->Slices ? D->SliceSum / D->Slices : 0.0, D->SliceMax, D->TriangleMax, D->Sound.Missing());
		D->Script = TEXT("done");
		FPlatformMisc::RequestExitWithStatus(false, bOk ? 0 : 1);
	};
	if (D->Script == TEXT("done"))
	{
		return;
	}
	D->Clock += DeltaSeconds;
	if (D->Script == TEXT("play"))
	{
		for (int32 i = 0; i < FMath::Max(1, D->Speed); ++i)
		{
			Frame(1.0 / 60.0);
			if (D->Step == 0 && D->Core.Screen() == ScrTitle && D->Core.Scene().fade < 0.01)
			{
				UE_LOG(LogTheObject, Display, TEXT("TORUN title reached"));
				D->Step = 1;
				D->Core.OnKey("Enter", true);
				D->Core.OnKey("Enter", false);
			}
			const int32 Now = D->Core.Screen() == ScrEpilogue ? 100 : (D->Core.Screen() == ScrPlay ? D->Core.Chapter() : D->LastChapter);
			if (D->Step > 0 && Now != D->LastChapter)
			{
				D->LastChapter = Now;
				UE_LOG(LogTheObject, Display, TEXT("TORUN %7.1f s  %s"), D->Clock, Now == 100 ? TEXT("epilogue") : *TOConvert::Text(ChapterId(Now)));
			}
			if (D->LastChapter == 100 && D->Core.Screen() == ScrTitle)
			{
				Finish(D->Core.Finale());
				return;
			}
		}
		if (D->Clock > 3600.0)
		{
			Finish(false);
		}
		return;
	}
	// views
	Frame(1.0 / 60.0);
#if WITH_EDITOR
	// pictures are taken only with finished shaders
	if (GShaderCompilingManager && GShaderCompilingManager->IsCompiling())
	{
		D->Quiet = 0;
		return;
	}
	if (++D->Quiet < 12)
	{
		return;
	}
#endif
	if (D->Step >= D->Levels.Num())
	{
		Finish(true);
		return;
	}
	const int32 Level = D->Levels[D->Step];
	if (Level >= kChapters)
	{
		// the exterior: four directions from the place of arrival
		static const TCHAR* Names[4] = { TEXT("tower"), TEXT("left"), TEXT("right"), TEXT("back") };
		static const double Turns[4] = { 0.0, -68.0, 150.0, 118.0 };
		if (D->Core.Screen() != ScrEpilogue)
		{
			if (D->Wait == 0)
			{
				D->Core.JumpOutside();
				D->Wait = 1;
				D->View = 0;
			}
			else if (D->View > 0)
			{
				D->View = D->Wait = 0;
				++D->Step;
			}
			return;
		}
		if (D->Core.Scene().fade > 0.002)
		{
			return;
		}
		++D->Wait;
		if (D->View < 4 && D->Wait == 24)
		{
			FScreenshotRequest::RequestScreenshot(D->OutDir / FString::Printf(TEXT("EPILOGUE_%s.png"), Names[D->View]), false, false);
		}
		if (D->Wait > 28)
		{
			D->Wait = 2;
			++D->View;
			if (D->View < 4)
			{
				D->Core.OnMouse(Turns[D->View] / FMath::Max(1e-6, D->Core.Config().sim.mouseSensitivity), 0);
			}
			else
			{
				D->View = D->Wait = 0;
				++D->Step;
			}
		}
		return;
	}
	if (D->Core.Chapter() != Level || D->Core.Screen() != ScrPlay)
	{
		if (D->Wait == 0)
		{
			D->Core.JumpTo(Level);
			D->Wait = 1;
		}
		return;
	}
	if (D->View == 0 && D->Wait == 1)
	{
		D->Wait = 2;
		D->Core.Review(0);
		return;
	}
	if (D->bSlicing || D->bLoading)
	{
		return;
	}
	++D->Wait;
	const std::shared_ptr<const World> W = D->LibraryOf;
	if (D->Wait == 24 && W)
	{
		const FString File = D->OutDir / FString::Printf(TEXT("L%02d_%s.png"), Level, *TOConvert::Text(W->m.views[D->View].id));
		FScreenshotRequest::RequestScreenshot(File, false, false);
	}
	if (D->Wait > 28 && W)
	{
		++D->View;
		D->Wait = 2;
		if (D->View >= (int32)W->m.views.size())
		{
			D->Core.Review(-1);
			D->View = 0;
			D->Wait = 0;
			++D->Step;
		}
		else
		{
			D->Core.Review(D->View);
		}
	}
}
