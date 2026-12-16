#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "InputCoreTypes.h"
#include "TOStage.generated.h"

class ATOPlayerController;
class UCameraComponent;
class UMaterialInstanceDynamic;
class UMaterialInterface;
class UMaterialParameterCollection;
class UPostProcessComponent;
class USceneCaptureComponentCube;
class USpotLightComponent;
class UTextureRenderTargetCube;
class UTOMeshComponent;
class ATOEpilogue;

// Owns the application core and turns its description of one frame into engine objects.
UCLASS(NotPlaceable, Transient)
class THEOBJECT_API ATOStage : public AActor
{
	GENERATED_BODY()

public:
	ATOStage();
	virtual ~ATOStage();

	void Attach(ATOPlayerController* InPlayer);
	void HandleKey(const FKey& Key, EInputEvent Event);
	void HandleMouse(float Dx, float Dy);

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;

private:
	struct FImpl;

	void Frame(double Seconds);
	void PumpChapters(bool bWait);
	void PumpSections(bool bWait);
	void ShowScene();
	ATOEpilogue* Outside();
	void ShowLights();
	void ShowLoose();
	void ShowMirrors();
	void ShowLook();
	void UseLibrary();
	void RunScript(float DeltaSeconds);
	void OnActivation(bool bActive);

	TSharedPtr<FImpl> D;

	UPROPERTY(Transient) USceneComponent* Origin;
	UPROPERTY(Transient) UCameraComponent* Camera;
	UPROPERTY(Transient) UTOMeshComponent* Section;
	UPROPERTY(Transient) UTOMeshComponent* Loose;
	UPROPERTY(Transient) UTOMeshComponent* Balls;
	UPROPERTY(Transient) TArray<USpotLightComponent*> Lamps;
	UPROPERTY(Transient) USceneCaptureComponentCube* Mirror;
	UPROPERTY(Transient) UTextureRenderTargetCube* MirrorTarget;
	UPROPERTY(Transient) UMaterialParameterCollection* Globals;
	UPROPERTY(Transient) TArray<UMaterialInterface*> Library;
	UPROPERTY(Transient) TArray<UMaterialInstanceDynamic*> Polished;
	UPROPERTY(Transient) TArray<UObject*> Keep;
	UPROPERTY(Transient) ATOPlayerController* Player;
	UPROPERTY(Transient) ATOEpilogue* Epilogue;
};
