#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "TOEpilogue.generated.h"

// The ordinary world behind the last threshold: the tower, its yard, the road and the forest.
UCLASS(NotPlaceable, Transient)
class THEOBJECT_API ATOEpilogue : public AActor
{
	GENERATED_BODY()

public:
	ATOEpilogue();
	void Reveal(bool bShow);

private:
	void Build();

	bool bBuilt;
	UPROPERTY(Transient) USceneComponent* Origin;
	UPROPERTY(Transient) TArray<UActorComponent*> Parts;
};
