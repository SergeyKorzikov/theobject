#include "TOGameMode.h"

#include "TOPlayerController.h"
#include "TOStage.h"

#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"

ATOGameMode::ATOGameMode()
{
	Stage = nullptr;
	DefaultPawnClass = nullptr;
	HUDClass = nullptr;
	PlayerControllerClass = ATOPlayerController::StaticClass();
}

void ATOGameMode::StartPlay()
{
	Super::StartPlay();
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	Stage = GetWorld()->SpawnActor<ATOStage>(ATOStage::StaticClass(), FVector::ZeroVector, FRotator::ZeroRotator, Params);
	ATOPlayerController* Player = Cast<ATOPlayerController>(UGameplayStatics::GetPlayerController(this, 0));
	if (Stage && Player)
	{
		Stage->Attach(Player);
	}
}
