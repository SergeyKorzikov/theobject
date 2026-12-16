#include "TOBuilders.h"

#include "Dom/JsonObject.h"
#include "Engine/Texture2D.h"
#include "Engine/TextureCube.h"
#include "MaterialShared.h"
#include "Materials/Material.h"
#include "Materials/MaterialExpressionCollectionParameter.h"
#include "Materials/MaterialExpressionCustom.h"
#include "Materials/MaterialExpressionScalarParameter.h"
#include "Materials/MaterialExpressionTextureCoordinate.h"
#include "Materials/MaterialExpressionTextureObjectParameter.h"
#include "Materials/MaterialExpressionVectorParameter.h"
#include "Materials/MaterialExpressionVertexColor.h"
#include "Materials/MaterialInstanceConstant.h"
#include "Materials/MaterialParameterCollection.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"

using namespace TOContent;

namespace
{

const TCHAR* Folder = TEXT("/Game/TheObject/Materials");

UMaterialParameterCollection* Globals = nullptr;

UTexture* Sheet(const FString& Name)
{
	UTexture* Texture = LoadObject<UTexture>(nullptr, *FString::Printf(TEXT("/Game/TheObject/Textures/T_%s.T_%s"), *Name, *Name));
	if (!Texture)
	{
		UE_LOG(LogTOContent, Error, TEXT("texture %s is missing"), *Name);
		++Errors;
	}
	return Texture;
}

// Everything that shapes the masters: the text of this builder and the numbers of the exterior.
FString Recipe;

void ReadRecipe()
{
	FString Builder, Site;
	FFileHelper::LoadFileToString(Builder, *(FPaths::GameSourceDir() / TEXT("TheObjectEditor/TOMaterialBuilder.cpp")));
	FFileHelper::LoadFileToString(Site, *(SourceDir() / TEXT("epilogue.json")));
	Recipe = Builder + Site;
}

void BuildGlobals()
{
	Globals = NewAsset<UMaterialParameterCollection>(Folder, TEXT("MPC_Section"));
	Globals->PreEditChange(nullptr);
	FCollectionScalarParameter Scalar;
	Scalar.ParameterName = TEXT("Exposure");
	Scalar.DefaultValue = 1.f;
	Scalar.Id = StableId(TEXT("Exposure"));
	Globals->ScalarParameters.Add(Scalar);
	FCollectionScalarParameter Clock;
	Clock.ParameterName = TEXT("Clock");
	Clock.DefaultValue = 0.f;
	Clock.Id = StableId(TEXT("Clock"));
	Globals->ScalarParameters.Add(Clock);
	FCollectionVectorParameter Fog;
	Fog.ParameterName = TEXT("Fog");
	Fog.DefaultValue = FLinearColor(0, 0, 0, 0);
	Fog.Id = StableId(TEXT("Fog"));
	Globals->VectorParameters.Add(Fog);
	Globals->PostEditChange();
	Globals->StateId = StableId(TEXT("MPC_Section") + Recipe);
	Save(Globals);
}

// One master material: a single Custom node that calls an entry point of Shaders/TOMain.ush.
struct FMaster
{
	UMaterial* M;
	UMaterialExpressionCustom* Node;
	int32 Row;
	FString Arguments;

	explicit FMaster(const TCHAR* Name)
		: Row(0)
	{
		M = NewAsset<UMaterial>(Folder, Name);
		M->PreEditChange(nullptr);
		M->bTangentSpaceNormal = false;
		M->bUsedWithStaticLighting = false;
		Node = Add<UMaterialExpressionCustom>(-200, 0);
		Node->Inputs.Empty();
		Node->OutputType = CMOT_Float3;
		Node->IncludeFilePaths.Add(TEXT("/TheObject/TOMain.ush"));
	}
	template <class T> T* Add(int32 X, int32 Y, UClass* Class = T::StaticClass())
	{
		T* Expression = NewObject<T>(M, Class);
		Expression->Material = M;
		Expression->MaterialExpressionEditorX = X;
		Expression->MaterialExpressionEditorY = Y;
		M->Expressions.Add(Expression);
		return Expression;
	}
	void Input(const TCHAR* Name, UMaterialExpression* From, int32 Output = 0)
	{
		FCustomInput Item;
		Item.InputName = Name;
		Item.Input.Connect(Output, From);
		Node->Inputs.Add(Item);
	}
	// Interpolated data of the section: four coordinate pairs and the stored light.
	void Section()
	{
		for (int32 i = 0; i < 4; ++i)
		{
			UMaterialExpressionTextureCoordinate* Uv = Add<UMaterialExpressionTextureCoordinate>(-900, 80 * i);
			Uv->CoordinateIndex = i;
			Input(*FString::Printf(TEXT("UV%d"), i), Uv);
		}
		UMaterialExpressionVertexColor* Color = Add<UMaterialExpressionVertexColor>(-900, 340);
		Input(TEXT("LightColor"), Color, 0);
		Input(TEXT("LightScale"), Color, 4);
	}
	void Global(const TCHAR* Name)
	{
		UMaterialExpressionCollectionParameter* P = Add<UMaterialExpressionCollectionParameter>(-900, 480 + 60 * Row++);
		P->Collection = Globals;
		P->ParameterName = Name;
		P->ParameterId = Globals->GetParameterId(Name);
		Input(Name, P);
	}
	// rgb and alpha arrive as separate inputs because a vector parameter is cut to three components
	void Vector(const TCHAR* Name, const FLinearColor& Default)
	{
		UMaterialExpressionVectorParameter* P = Add<UMaterialExpressionVectorParameter>(-600, 60 * Row++);
		P->ParameterName = Name;
		P->DefaultValue = Default;
		P->ExpressionGUID = FGuid::NewGuid();
		Input(Name, P, 0);
		Input(*(FString(Name) + TEXT("W")), P, 4);
	}
	void Texture(const TCHAR* Name, UTexture* Default)
	{
		UMaterialExpressionTextureObjectParameter* P = Add<UMaterialExpressionTextureObjectParameter>(-600, 60 * Row++);
		P->ParameterName = Name;
		P->Texture = Default;
		P->ExpressionGUID = FGuid::NewGuid();
		P->AutoSetSampleType();
		Input(Name, P);
	}
	void Output(const TCHAR* Name, ECustomMaterialOutputType Type)
	{
		FCustomOutput Item;
		Item.OutputName = Name;
		Item.OutputType = Type;
		Node->AdditionalOutputs.Add(Item);
	}
	// The node publishes its additional outputs only after a property change event.
	void Rebuild()
	{
		FProperty* Changed = UMaterialExpressionCustom::StaticClass()->FindPropertyByName(GET_MEMBER_NAME_CHECKED(UMaterialExpressionCustom, AdditionalOutputs));
		FPropertyChangedEvent Event(Changed);
		Node->PostEditChangeProperty(Event);
	}
	// Slow movement in the wind; the weight is the alpha of the vertex colour (Power > 0) or constant.
	// A picture of a tree is first turned around its foot towards the camera.
	void Sway(float Reach, float Power, bool bPicture = false)
	{
		UMaterialExpressionCustom* Wind = Add<UMaterialExpressionCustom>(-200, 400);
		Wind->Inputs.Empty();
		Wind->OutputType = CMOT_Float3;
		FCustomInput Weight, Clock;
		Weight.InputName = TEXT("Weight");
		Weight.Input.Connect(4, Add<UMaterialExpressionVertexColor>(-500, 400));
		Wind->Inputs.Add(Weight);
		UMaterialExpressionCollectionParameter* P = Add<UMaterialExpressionCollectionParameter>(-500, 480);
		P->Collection = Globals;
		P->ParameterName = TEXT("Clock");
		P->ParameterId = Globals->GetParameterId(TEXT("Clock"));
		Clock.InputName = TEXT("Clock");
		Clock.Input.Connect(0, P);
		Wind->Inputs.Add(Clock);
		FString Turn;
		if (bPicture)
		{
			for (int32 i = 0; i < 2; ++i)
			{
				UMaterialExpressionTextureCoordinate* Uv = Add<UMaterialExpressionTextureCoordinate>(-700, 400 + 80 * i);
				Uv->CoordinateIndex = i;
				FCustomInput Item;
				Item.InputName = i ? TEXT("Foot") : TEXT("Cell");
				Item.Input.Connect(0, Uv);
				Wind->Inputs.Add(Item);
			}
			Turn = TEXT("const float2 Here = GetWorldPosition(Parameters).xy, Base = Foot.yx * 100.0f;\n")
				TEXT("const float2 ToEye = normalize(ResolvedView.WorldCameraOrigin.xy - Base + float2(0.01f, 0.0f));\n")
				TEXT("const float Side = length(Here - Base) * (frac(Cell.x * 4.0f + 0.001f) < 0.5f ? -1.0f : 1.0f);\n")
				TEXT("const float3 Turned = float3(Base + float2(ToEye.y, -ToEye.x) * Side - Here, 0.0f);\n");
		}
		Wind->Code = Turn + FString::Printf(TEXT("const float2 At = GetWorldPosition(Parameters).xy * 0.01f;\nconst float A = Clock * 1.3f + dot(At, float2(0.31f, 0.17f)), B = Clock * 2.7f + dot(At, float2(0.9f, 1.7f));\n")
			TEXT("const float3 Wave = float3(sin(A) * 0.8f + sin(B) * 0.35f, cos(A * 0.83f) * 0.7f + sin(B * 1.1f) * 0.3f, 0.0f) * (pow(saturate(Weight), %f) * %f);\n"), Power, Reach)
			+ (bPicture ? TEXT("return Wave + Turned;") : TEXT("return Wave;"));
		M->WorldPositionOffset.Connect(0, Wind);
	}
	void Finish(const FString& Code)
	{
		Node->Code = Code;
		M->PostEditChange();
		M->StateId = StableId(M->GetName() + Recipe);
		Save(M);
	}
	void Lit(const FString& Code)
	{
		Output(TEXT("Base"), CMOT_Float3);
		Output(TEXT("Normal"), CMOT_Float3);
		Output(TEXT("Rough"), CMOT_Float1);
		Output(TEXT("Metal"), CMOT_Float1);
		Output(TEXT("Occlusion"), CMOT_Float1);
		Rebuild();
		M->EmissiveColor.Connect(0, Node);
		M->BaseColor.Connect(1, Node);
		M->Normal.Connect(2, Node);
		M->Roughness.Connect(3, Node);
		M->Metallic.Connect(4, Node);
		M->AmbientOcclusion.Connect(5, Node);
		Finish(TEXT("float3 Rma = float3(0, 0, 0);\nBase = float3(0, 0, 0);\nNormal = float3(0, 0, 1);\nconst float3 Result = ") + Code + TEXT(";\nRough = Rma.x;\nMetal = Rma.y;\nOcclusion = Rma.z;\nreturn Result;"));
	}
};

const TCHAR* Common = TEXT("Parameters.WorldPosition_CamRelative, Parameters.TangentToWorld[2], UV0, UV1, UV2, UV3, float4(LightColor, LightScale)");
const TCHAR* Tail = TEXT("Fog, Exposure, Base, Normal, Rma)");
const TCHAR* Wrap = TEXT("View.MaterialTextureBilinearWrapedSampler");

void BuildMasters()
{
	{
		FMaster A(TEXT("M_Surface"));
		A.Section();
		A.Texture(TEXT("Color"), Sheet(TEXT("ConcreteLight_BC")));
		A.Texture(TEXT("Relief"), Sheet(TEXT("ConcreteLight_N")));
		A.Texture(TEXT("Matter"), Sheet(TEXT("ConcreteLight_ORM")));
		A.Vector(TEXT("Tint"), FLinearColor(1, 1, 1, 1));
		A.Vector(TEXT("Props"), FLinearColor(2, .7f, 0, 1));
		A.Global(TEXT("Fog"));
		A.Global(TEXT("Exposure"));
		A.Lit(FString::Printf(TEXT("TOMainSurface(%s, Color, Relief, Matter, %s, float4(Tint, TintW), float4(Props, PropsW), %s"), Common, Wrap, Tail));
	}
	{
		FMaster A(TEXT("M_SurfaceOverlay"));
		A.Section();
		A.Texture(TEXT("Color"), Sheet(TEXT("ConcreteWall_BC")));
		A.Texture(TEXT("Relief"), Sheet(TEXT("ConcreteWall_N")));
		A.Texture(TEXT("Matter"), Sheet(TEXT("ConcreteWall_ORM")));
		A.Texture(TEXT("MarkColor"), Sheet(TEXT("Formwork_BC")));
		A.Texture(TEXT("MarkRelief"), Sheet(TEXT("Formwork_N")));
		A.Texture(TEXT("MarkMatter"), Sheet(TEXT("Formwork_ORM")));
		A.Vector(TEXT("Tint"), FLinearColor(1, 1, 1, 1));
		A.Vector(TEXT("Props"), FLinearColor(2, .7f, 0, 1));
		A.Global(TEXT("Fog"));
		A.Global(TEXT("Exposure"));
		A.Lit(FString::Printf(TEXT("TOMainOverlay(%s, Color, Relief, Matter, MarkColor, MarkRelief, MarkMatter, %s, float4(Tint, TintW), float4(Props, PropsW), %s"), Common, Wrap, Tail));
	}
	{
		FMaster A(TEXT("M_Tile"));
		A.Section();
		A.Vector(TEXT("Glaze"), FLinearColor(.5f, .5f, .5f, .05f));
		A.Vector(TEXT("Joint"), FLinearColor(.1f, .1f, .1f, .005f));
		A.Vector(TEXT("Props"), FLinearColor(.125f, .3f, .6f, 1));
		A.Global(TEXT("Fog"));
		A.Global(TEXT("Exposure"));
		A.Lit(FString::Printf(TEXT("TOMainTile(%s, float4(Glaze, GlazeW), float4(Joint, JointW), float4(Props, PropsW), %s"), Common, Tail));
	}
	{
		FMaster A(TEXT("M_Water"));
		A.Section();
		A.Vector(TEXT("Floor"), FLinearColor(.26f, .48f, .5f, 2.f));
		A.Vector(TEXT("Deep"), FLinearColor(.01f, .08f, .09f, .06f));
		A.Vector(TEXT("Absorb"), FLinearColor(1, .3f, .3f, .4f));
		A.Global(TEXT("Clock"));
		A.Global(TEXT("Fog"));
		A.Global(TEXT("Exposure"));
		A.Lit(FString::Printf(TEXT("TOMainWater(%s, float4(Floor, FloorW), float4(Deep, DeepW), float4(Absorb, AbsorbW), Fog, Exposure, Clock, Base, Normal, Rma)"), Common));
	}
	{
		FMaster A(TEXT("M_Mirror"));
		A.Section();
		A.Texture(TEXT("Surroundings"), LoadObject<UTexture>(nullptr, TEXT("/Engine/EngineResources/DefaultTextureCube.DefaultTextureCube")));
		A.Vector(TEXT("Glaze"), FLinearColor(.7f, .7f, .7f, 1));
		A.Vector(TEXT("Props"), FLinearColor(.05f, 1, 0, 0));
		A.Global(TEXT("Fog"));
		A.Global(TEXT("Exposure"));
		A.Lit(FString::Printf(TEXT("TOMainMirror(%s, Surroundings, SurroundingsSampler, float4(Glaze, GlazeW), float4(Props, PropsW), Fog, Exposure, Parameters.SvPosition.xy, Base, Normal, Rma)"), Common));
	}
	{
		FMaster A(TEXT("M_Emissive"));
		A.M->SetShadingModel(MSM_Unlit);
		A.Vector(TEXT("Glow"), FLinearColor(1, 1, 1, 1));
		A.Global(TEXT("Fog"));
		A.Global(TEXT("Exposure"));
		A.M->EmissiveColor.Connect(0, A.Node);
		A.Finish(TEXT("return TOMainEmissive(Parameters.WorldPosition_CamRelative, Glow, Fog, Exposure);"));
	}
	{
		FMaster A(TEXT("M_Glass"));
		A.M->SetShadingModel(MSM_Unlit);
		A.M->BlendMode = BLEND_Translucent;
		A.Section();
		A.Vector(TEXT("Glaze"), FLinearColor(.016f, .02f, .02f, .08f));
		A.Global(TEXT("Fog"));
		A.Global(TEXT("Exposure"));
		A.Output(TEXT("Cover"), CMOT_Float1);
		A.Rebuild();
		A.M->EmissiveColor.Connect(0, A.Node);
		A.M->Opacity.Connect(1, A.Node);
		A.Finish(FString::Printf(TEXT("Cover = 0;\nreturn TOMainGlass(%s, float4(Glaze, GlazeW), Fog, Exposure, Cover);"), Common));
	}
}

FLinearColor ReadColor(const TSharedPtr<FJsonObject>& J, const TCHAR* Name, const FLinearColor& Default, float W)
{
	const TArray<TSharedPtr<FJsonValue>>* A = nullptr;
	if (!J->TryGetArrayField(Name, A) || A->Num() < 3)
	{
		return FLinearColor(Default.R, Default.G, Default.B, W);
	}
	return FLinearColor((float)(*A)[0]->AsNumber(), (float)(*A)[1]->AsNumber(), (float)(*A)[2]->AsNumber(), W);
}

float Number(const TSharedPtr<FJsonObject>& J, const TCHAR* Name, float Default)
{
	double V = 0;
	return J->TryGetNumberField(Name, V) ? (float)V : Default;
}

UMaterial* Master(const TCHAR* Name)
{
	UMaterial* M = LoadObject<UMaterial>(nullptr, *FString::Printf(TEXT("%s/%s.%s"), Folder, Name, Name));
	check(M);
	return M;
}

void BuildInstances()
{
	FString Text;
	TSharedPtr<FJsonObject> Root;
	if (!FFileHelper::LoadFileToString(Text, *(SourceDir() / TEXT("materials.json"))) || !FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Text), Root) || !Root.IsValid())
	{
		UE_LOG(LogTOContent, Error, TEXT("materials.json cannot be read"));
		++Errors;
		return;
	}
	for (const TPair<FString, TSharedPtr<FJsonValue>>& Pair : Root->GetObjectField(TEXT("materials"))->Values)
	{
		const TSharedPtr<FJsonObject> J = Pair.Value->AsObject();
		const FString Kind = J->GetStringField(TEXT("kind"));
		UMaterialInstanceConstant* I = NewAsset<UMaterialInstanceConstant>(Folder, TEXT("MI_") + Pair.Key);
		const bool bMirror = J->HasField(TEXT("mirror")), bGloss = J->HasField(TEXT("gloss"));
		const float Rough = Number(J, TEXT("rough"), .7f), Keep = bGloss ? .45f : 1.f;
		auto Set = [I](const TCHAR* Name, const FLinearColor& V) { I->SetVectorParameterValueEditorOnly(FMaterialParameterInfo(Name), V); };
		if (Kind == TEXT("emissive") || Kind == TEXT("void"))
		{
			I->SetParentEditorOnly(Master(TEXT("M_Emissive")));
			Set(TEXT("Glow"), ReadColor(J, TEXT("emissive"), FLinearColor::Black, 1));
		}
		else if (Kind == TEXT("glass"))
		{
			I->SetParentEditorOnly(Master(TEXT("M_Glass")));
			Set(TEXT("Glaze"), FLinearColor(.016f, .020f, .020f, Pair.Key == TEXT("GlassVeil") ? .02f : .08f));
		}
		else if (Kind == TEXT("water"))
		{
			I->SetParentEditorOnly(Master(TEXT("M_Water")));
			const FString Floor = J->GetStringField(TEXT("floorTile"));
			const FLinearColor C = Floor == TEXT("TileWhite") ? FLinearColor(.64f, .665f, .60f) : (Floor == TEXT("TileTeal") ? FLinearColor(.075f, .205f, .225f) : FLinearColor(.262f, .48f, .497f));
			Set(TEXT("Floor"), FLinearColor(C.R, C.G, C.B, Number(J, TEXT("depth"), 2)));
			Set(TEXT("Deep"), ReadColor(J, TEXT("deep"), FLinearColor::Black, Rough));
			Set(TEXT("Absorb"), ReadColor(J, TEXT("absorb"), FLinearColor::White, .40f));
		}
		else if (Kind == TEXT("tile"))
		{
			I->SetParentEditorOnly(Master(TEXT("M_Tile")));
			Set(TEXT("Glaze"), ReadColor(J, TEXT("albedo"), FLinearColor::White, Number(J, TEXT("var"), .05f)));
			Set(TEXT("Joint"), ReadColor(J, TEXT("groutColor"), FLinearColor::Black, Number(J, TEXT("grout"), .005f)));
			Set(TEXT("Props"), FLinearColor(Number(J, TEXT("tile"), .125f), Rough, Number(J, TEXT("groutRough"), .6f), .9f));
		}
		else if (bMirror)
		{
			I->SetParentEditorOnly(Master(TEXT("M_Mirror")));
			Set(TEXT("Glaze"), ReadColor(J, TEXT("albedo"), FLinearColor::White, 1));
			Set(TEXT("Props"), FLinearColor(Rough, Number(J, TEXT("metal"), 0), 0, 0));
		}
		else
		{
			const bool bOverlay = J->HasField(TEXT("overlay"));
			const FString Tex = J->GetStringField(TEXT("tex"));
			I->SetParentEditorOnly(Master(bOverlay ? TEXT("M_SurfaceOverlay") : TEXT("M_Surface")));
			Set(TEXT("Tint"), ReadColor(J, TEXT("tint"), FLinearColor::White, Number(J, TEXT("normal"), 1)));
			Set(TEXT("Props"), FLinearColor(Number(J, TEXT("tile"), 1), Rough, Number(J, TEXT("metal"), 0), Keep));
			I->SetTextureParameterValueEditorOnly(FMaterialParameterInfo(TEXT("Color")), Sheet(Tex + TEXT("_BC")));
			I->SetTextureParameterValueEditorOnly(FMaterialParameterInfo(TEXT("Relief")), Sheet(Tex + TEXT("_N")));
			I->SetTextureParameterValueEditorOnly(FMaterialParameterInfo(TEXT("Matter")), Sheet(Tex + TEXT("_ORM")));
		}
		I->PostEditChange();
		Save(I);
	}
}

// ------------------------------------------------------------------------------------------------ exterior of the epilogue

FString Triple(const TArray<TSharedPtr<FJsonValue>>& A)
{
	return FString::Printf(TEXT("float3(%f, %f, %f)"), A[0]->AsNumber(), A[1]->AsNumber(), A[2]->AsNumber());
}

void Unlit(FMaster& A)
{
	A.M->SetShadingModel(MSM_Unlit);
	A.M->TwoSided = true;
	A.M->bUsedWithInstancedStaticMeshes = true;
	A.Node->IncludeFilePaths.Add(TEXT("/TheObject/TOSite.ush"));
}

void BuildSite()
{
	FString Text;
	TSharedPtr<FJsonObject> Root;
	if (!FFileHelper::LoadFileToString(Text, *(SourceDir() / TEXT("epilogue.json"))) || !FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Text), Root) || !Root.IsValid())
	{
		UE_LOG(LogTOContent, Error, TEXT("epilogue.json cannot be read"));
		++Errors;
		return;
	}
	const float LightMax = Number(Root, TEXT("lightMax"), 1.8f);
	const TArray<TSharedPtr<FJsonValue>>& Ground2 = Root->GetArrayField(TEXT("ground2"));
	auto Uv = [](FMaster& A)
	{
		UMaterialExpressionTextureCoordinate* Coordinate = A.Add<UMaterialExpressionTextureCoordinate>(-900, 0);
		A.Input(TEXT("UV0"), Coordinate);
	};
	auto Light = [](FMaster& A)
	{
		UMaterialExpressionVertexColor* Color = A.Add<UMaterialExpressionVertexColor>(-900, 340);
		A.Input(TEXT("LightColor"), Color, 0);
		A.Input(TEXT("Weight"), Color, 4);
	};
	{
		FMaster A(TEXT("M_Site"));
		Unlit(A);
		Uv(A);
		Light(A);
		A.Texture(TEXT("Color"), Sheet(TEXT("ConcreteLight_BC")));
		A.Vector(TEXT("Tint"), FLinearColor(1, 1, 1, .4f));
		A.Vector(TEXT("Props"), FLinearColor(1, LightMax, 0, 0));
		A.Global(TEXT("Exposure"));
		A.M->EmissiveColor.Connect(0, A.Node);
		A.Finish(TEXT("return TOMainSite(Parameters.WorldPosition_CamRelative, UV0, LightColor, Color, ColorSampler, float4(Tint, TintW), Props.x, Props.y, Exposure);"));
	}
	{
		FMaster A(TEXT("M_SiteGround"));
		Unlit(A);
		Uv(A);
		Light(A);
		A.Texture(TEXT("Color"), Sheet(TEXT("SiteSoil_BC")));
		A.Texture(TEXT("Second"), Sheet(Ground2[0]->AsString() + TEXT("_BC")));
		A.Vector(TEXT("Props"), FLinearColor(1.f / 2.6f, 1.f / (float)Ground2[1]->AsNumber(), LightMax, 0));
		A.Global(TEXT("Exposure"));
		A.M->EmissiveColor.Connect(0, A.Node);
		A.Finish(TEXT("return TOMainGround(Parameters.WorldPosition_CamRelative, UV0, LightColor, Weight, Color, ColorSampler, Second, SecondSampler, Props.xy, Props.z, Exposure);"));
	}
	{
		const TArray<TSharedPtr<FJsonValue>>& Blade = Root->GetArrayField(TEXT("grass"));
		FMaster A(TEXT("M_SiteGrass"));
		Unlit(A);
		Light(A);
		// this expression is not exported by the engine, its class is found by name
		UClass* PerInstance = FindObjectChecked<UClass>(ANY_PACKAGE, TEXT("MaterialExpressionPerInstanceRandom"));
		A.Input(TEXT("Random"), A.Add<UMaterialExpression>(-900, 200, PerInstance));
		A.Global(TEXT("Exposure"));
		A.M->EmissiveColor.Connect(0, A.Node);
		A.Sway(3.f, 1.6f);
		A.Finish(FString::Printf(TEXT("return TOMainBlade(Parameters.WorldPosition_CamRelative, LightColor, Weight, %s, %s, Random, %f, Exposure);"), *Triple(Blade[0]->AsArray()), *Triple(Blade[1]->AsArray()), LightMax));
	}
	{
		FMaster A(TEXT("M_SiteTrees"));
		Unlit(A);
		A.M->BlendMode = BLEND_Masked;
		A.M->OpacityMaskClipValue = 0.0001f;
		Uv(A);
		A.Texture(TEXT("Color"), Sheet(TEXT("SiteTrees_BCA")));
		A.Global(TEXT("Exposure"));
		A.Output(TEXT("Cover"), CMOT_Float1);
		A.Rebuild();
		A.M->EmissiveColor.Connect(0, A.Node);
		A.M->OpacityMask.Connect(1, A.Node);
		Light(A);
		A.Sway(7.f, 1.f, true);
		A.Finish(FString::Printf(TEXT("Cover = 0;\nreturn TOMainTree(Parameters.WorldPosition_CamRelative, UV0, LightColor * LightColor * %f, Color, ColorSampler, Parameters.SvPosition, View.StateFrameIndexMod8, Exposure, Cover);"), Number(Root, TEXT("treeGain"), 1) * LightMax));
	}
	{
		FMaster A(TEXT("M_SiteLeaves"));
		Unlit(A);
		A.M->BlendMode = BLEND_Masked;
		A.M->OpacityMaskClipValue = 0.0001f;
		Uv(A);
		Light(A);
		A.Texture(TEXT("Color"), Sheet(TEXT("SiteLeaves_BCA")));
		A.Vector(TEXT("Tint"), FLinearColor(1, 1, 1, 1));
		A.Vector(TEXT("Tint2"), FLinearColor(1, 1, 1, 1));
		UClass* PerInstance = FindObjectChecked<UClass>(ANY_PACKAGE, TEXT("MaterialExpressionPerInstanceRandom"));
		A.Input(TEXT("Random"), A.Add<UMaterialExpression>(-900, 200, PerInstance));
		A.Global(TEXT("Exposure"));
		A.Output(TEXT("Cover"), CMOT_Float1);
		A.Rebuild();
		A.M->EmissiveColor.Connect(0, A.Node);
		A.M->OpacityMask.Connect(1, A.Node);
		A.Sway(2.6f, 0.f);
		A.Finish(FString::Printf(TEXT("Cover = 0;\nreturn TOMainLeaves(Parameters.WorldPosition_CamRelative, UV0, LightColor * LightColor * %f, Weight, Random, Tint, Tint2, Color, ColorSampler, Parameters.SvPosition, View.StateFrameIndexMod8, Exposure, Cover);"), LightMax));
	}
	{
		// the sky depends only on the direction
		const TArray<TSharedPtr<FJsonValue>>& Nodes = Root->GetArrayField(TEXT("sky"));
		FString Code = TEXT("const float E = saturate(normalize(Parameters.WorldPosition_CamRelative).z);\nfloat3 Sky = ") + Triple(Nodes[0]->AsArray()[1]->AsArray()) + TEXT(";\n");
		for (int32 i = 1; i < Nodes.Num(); ++i)
		{
			const double E0 = Nodes[i - 1]->AsArray()[0]->AsNumber(), E1 = Nodes[i]->AsArray()[0]->AsNumber();
			Code += FString::Printf(TEXT("Sky = lerp(Sky, %s, saturate((E - %f) / %f));\n"), *Triple(Nodes[i]->AsArray()[1]->AsArray()), E0, E1 - E0);
		}
		FMaster A(TEXT("M_SiteSky"));
		Unlit(A);
		A.Global(TEXT("Exposure"));
		A.M->EmissiveColor.Connect(0, A.Node);
		A.Finish(Code + TEXT("return Sky * Exposure;"));
	}
	for (const TPair<FString, TSharedPtr<FJsonValue>>& Pair : Root->GetObjectField(TEXT("materials"))->Values)
	{
		const TSharedPtr<FJsonObject> J = Pair.Value->AsObject();
		UMaterialInstanceConstant* I = NewAsset<UMaterialInstanceConstant>(Folder, TEXT("MI_Site_") + Pair.Key);
		const FString Parent = Pair.Key == TEXT("SiteGround") ? TEXT("M_SiteGround") : (Pair.Key == TEXT("GrassBlade") ? TEXT("M_SiteGrass") : (Pair.Key == TEXT("Trees") ? TEXT("M_SiteTrees") : (Pair.Key.StartsWith(TEXT("Leaf")) ? TEXT("M_SiteLeaves") : TEXT("M_Site"))));
		I->SetParentEditorOnly(Master(*Parent));
		if (Parent == TEXT("M_SiteLeaves"))
		{
			I->SetVectorParameterValueEditorOnly(FMaterialParameterInfo(TEXT("Tint")), ReadColor(J, TEXT("tint"), FLinearColor::White, 1));
			I->SetVectorParameterValueEditorOnly(FMaterialParameterInfo(TEXT("Tint2")), ReadColor(J, TEXT("tint2"), FLinearColor::White, 1));
		}
		if (Parent == TEXT("M_Site"))
		{
			FString Tex;
			const bool bSheet = J->TryGetStringField(TEXT("tex"), Tex) && !Tex.IsEmpty();
			I->SetVectorParameterValueEditorOnly(FMaterialParameterInfo(TEXT("Tint")), ReadColor(J, TEXT("tint"), FLinearColor::White, 1.f / Number(J, TEXT("period"), 1)));
			I->SetVectorParameterValueEditorOnly(FMaterialParameterInfo(TEXT("Props")), FLinearColor(bSheet ? 1.f : 0.f, LightMax, 0, 0));
			if (bSheet)
			{
				I->SetTextureParameterValueEditorOnly(FMaterialParameterInfo(TEXT("Color")), Sheet(Tex + TEXT("_BC")));
			}
		}
		I->PostEditChange();
		Save(I);
	}
	UMaterialInstanceConstant* Sky = NewAsset<UMaterialInstanceConstant>(Folder, TEXT("MI_Site_Sky"));
	Sky->SetParentEditorOnly(Master(TEXT("M_SiteSky")));
	Sky->PostEditChange();
	Save(Sky);
}

} // namespace

void TOContent::BuildMaterials()
{
	ReadRecipe();
	BuildGlobals();
	BuildMasters();
	BuildInstances();
	BuildSite();
}
