#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "TOEpilogue.generated.h"

// The ordinary world behind the last threshold: the tower, its yard and the forest.
UCLASS(NotPlaceable, Transient)
class THEOBJECT_API ATOEpilogue : public AActor
{
	GENERATED_BODY()

public:
	ATOEpilogue();
	void Reveal(bool bShow);

private:
	UPROPERTY(Transient) USceneComponent* Origin;
};
