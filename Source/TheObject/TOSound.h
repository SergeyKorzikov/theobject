// Plays what the application core describes: music, loops, single sounds and the acoustics of the current space.
#pragma once

#include "CoreMinimal.h"
#include "TO4View.h"

class AActor;
class UAudioComponent;
class USoundBase;
class UReverbEffect;

class FTOSound
{
public:
	FTOSound();
	// Every created object is appended to Keep, which belongs to the garbage collected owner.
	void Init(AActor* InOwner, TArray<UObject*>* InKeep);
	void Update(const to4::AudioFrame& Frame, const FVector& Eye, const FVector& Right, const FVector& Up, const FVector& Forward);
	void Stop();
	int32 Missing() const { return Absent.Num(); }
	// State of the music for the local log.
	FString Report() const;

private:
	struct FVoice
	{
		UAudioComponent* Component;
		FString Sound;
		int32 Serial;
		bool bStarted;
		FVoice() : Component(nullptr), Serial(-1), bStarted(false) {}
	};
	USoundBase* Find(const FString& Name);
	UAudioComponent* Make(bool bSpatial, bool bMusic);
	void Place(UAudioComponent* Component, bool bSpatial, const to4::Vec3& Dir, double LowPass, double Send);

	AActor* Owner;
	TArray<UObject*>* Keep;
	TMap<FString, USoundBase*> Bank;
	TSet<FString> Absent;
	TMap<int32, FVoice> Loops;
	FVoice Music[2];
	TArray<UAudioComponent*> Shots;
	int32 NextShot;
	TArray<UReverbEffect*> Rooms;
	int32 Room;
	FVector E, R, U, F;
};
