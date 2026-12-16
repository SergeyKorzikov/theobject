#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "TOPlayerController.generated.h"

class ATOStage;

// Passes raw keys and raw mouse counts to the stage. Nothing is interpreted here.
UCLASS()
class THEOBJECT_API ATOPlayerController : public APlayerController
{
	GENERATED_BODY()

public:
	ATOPlayerController();
	virtual bool InputKey(FKey Key, EInputEvent EventType, float AmountDepressed, bool bGamepad) override;
	virtual bool InputAxis(FKey Key, float Delta, float DeltaTime, int32 NumSamples, bool bGamepad) override;

	// Cursor and capture for menus or for walking.
	void UseCursor(bool bCursor);

	UPROPERTY(Transient)
	ATOStage* Stage;

private:
	int32 CursorState;
	bool bClickWithControl;
};
