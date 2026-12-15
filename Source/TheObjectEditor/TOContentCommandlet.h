#pragma once

#include "CoreMinimal.h"
#include "Commandlets/Commandlet.h"
#include "TOContentCommandlet.generated.h"

// Builds every engine asset of the game from the sources in SourceAssets:
// UE4Editor-Cmd TheObject.uproject -run=TOContent [-only=textures,materials,sounds,meshes]
UCLASS()
class UTOContentCommandlet : public UCommandlet
{
	GENERATED_BODY()

public:
	UTOContentCommandlet();
	virtual int32 Main(const FString& Params) override;
};
