#include "TOPlayerController.h"

#include "TOStage.h"

#include "Engine/LocalPlayer.h"
#include "InputCoreTypes.h"

ATOPlayerController::ATOPlayerController()
{
	Stage = nullptr;
	CursorState = -1;
	bAutoManageActiveCameraTarget = false;
	bShowMouseCursor = false;
	PrimaryActorTick.bCanEverTick = true;
	bShouldPerformFullTickWhenPaused = true;
}

bool ATOPlayerController::InputKey(FKey Key, EInputEvent EventType, float AmountDepressed, bool bGamepad)
{
	const bool bHandled = Super::InputKey(Key, EventType, AmountDepressed, bGamepad);
	if (Stage && !bGamepad)
	{
		Stage->HandleKey(Key, EventType);
	}
	return bHandled;
}

bool ATOPlayerController::InputAxis(FKey Key, float Delta, float DeltaTime, int32 NumSamples, bool bGamepad)
{
	const bool bHandled = Super::InputAxis(Key, Delta, DeltaTime, NumSamples, bGamepad);
	if (Stage && !bGamepad)
	{
		if (Key == EKeys::MouseX)
		{
			Stage->HandleMouse(Delta, 0.0f);
		}
		else if (Key == EKeys::MouseY)
		{
			Stage->HandleMouse(0.0f, Delta);
		}
	}
	return bHandled;
}

void ATOPlayerController::UseCursor(bool bCursor)
{
	const int32 Wanted = bCursor ? 1 : 0;
	if (CursorState == Wanted)
	{
		return;
	}
	CursorState = Wanted;
	bShowMouseCursor = bCursor;
	if (bCursor)
	{
		FInputModeGameAndUI Mode;
		Mode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
		Mode.SetHideCursorDuringCapture(false);
		SetInputMode(Mode);
	}
	else
	{
		FInputModeGameOnly Mode;
		SetInputMode(Mode);
	}
}
