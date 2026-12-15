#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "TOGameMode.generated.h"

class ATOStage;

// The map is an empty engine level; everything visible is created by the stage.
UCLASS()
class THEOBJECT_API ATOGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	ATOGameMode();
	virtual void StartPlay() override;

	UPROPERTY(Transient)
	ATOStage* Stage;
};
