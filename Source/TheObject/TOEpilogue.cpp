#include "TOEpilogue.h"

#include "Components/SceneComponent.h"

ATOEpilogue::ATOEpilogue()
{
	Origin = CreateDefaultSubobject<USceneComponent>(TEXT("Origin"));
	SetRootComponent(Origin);
}

void ATOEpilogue::Reveal(bool bShow)
{
	SetActorHiddenInGame(!bShow);
}
