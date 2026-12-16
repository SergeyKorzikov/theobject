#include "TOSound.h"

#include "TheObject.h"
#include "TOConvert.h"

#include "AudioDevice.h"
#include "Components/AudioComponent.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "Sound/ReverbEffect.h"
#include "Sound/SoundAttenuation.h"
#include "Sound/SoundWave.h"

static const int32 NumShots = 24;

FTOSound::FTOSound()
	: Owner(nullptr), Keep(nullptr), NextShot(0), Room(-1), E(FVector::ZeroVector), R(FVector::RightVector), U(FVector::UpVector), F(FVector::ForwardVector)
{
}

void FTOSound::Init(AActor* InOwner, TArray<UObject*>* InKeep)
{
	Owner = InOwner;
	Keep = InKeep;
	for (int32 i = 0; i < NumShots; ++i)
	{
		Shots.Add(Make(true, false));
	}
	for (FVoice& Voice : Music)
	{
		Voice.Component = Make(false, true);
	}
}

USoundBase* FTOSound::Find(const FString& Name)
{
	if (USoundBase** Known = Bank.Find(Name))
	{
		return *Known;
	}
	const FString Path = FString::Printf(TEXT("/Game/TheObject/Sounds/%s.%s"), *Name, *Name);
	USoundBase* Sound = LoadObject<USoundBase>(nullptr, *Path, nullptr, LOAD_NoWarn | LOAD_Quiet);
	if (Sound)
	{
		Keep->Add(Sound);
	}
	else if (!Absent.Contains(Name))
	{
		Absent.Add(Name);
		UE_LOG(LogTheObject, Warning, TEXT("sound %s is missing"), *Name);
	}
	Bank.Add(Name, Sound);
	return Sound;
}

UAudioComponent* FTOSound::Make(bool bSpatial, bool bMusic)
{
	UAudioComponent* Component = NewObject<UAudioComponent>(Owner);
	Component->bAutoActivate = false;
	Component->bAutoDestroy = false;
	Component->bStopWhenOwnerDestroyed = true;
	Component->bIsUISound = bMusic;
	Component->bIsMusic = bMusic;
	Component->bReverb = !bMusic;
	Component->bAllowSpatialization = bSpatial;
	Component->bOverrideAttenuation = bSpatial;
	if (bSpatial)
	{
		// distance is already part of the gains, the engine only pans and sends to the room
		FSoundAttenuationSettings& A = Component->AttenuationOverrides;
		A.bAttenuate = false;
		A.bSpatialize = true;
		A.bAttenuateWithLPF = false;
		A.bEnableReverbSend = true;
		A.ReverbSendMethod = EReverbSendMethod::Manual;
		A.ManualReverbSendLevel = 0.2f;
	}
	if (Owner->GetRootComponent())
	{
		Component->SetupAttachment(Owner->GetRootComponent());
	}
	Component->RegisterComponent();
	Keep->Add(Component);
	return Component;
}

void FTOSound::Place(UAudioComponent* Component, bool bSpatial, const to4::Vec3& Dir, double LowPass, double Send)
{
	const FVector Offset = bSpatial ? R * (float)Dir.x + U * (float)Dir.y + F * (float)Dir.z : F * 0.1f;
	Component->SetWorldLocation(E + Offset * 200.f);
	const bool bFilter = LowPass < 18000.0;
	Component->SetLowPassFilterEnabled(bFilter);
	if (bFilter)
	{
		Component->SetLowPassFilterFrequency((float)FMath::Max(80.0, LowPass));
	}
	Component->AttenuationOverrides.ManualReverbSendLevel = (float)FMath::Clamp(Send, 0.0, 1.0);
}

void FTOSound::Update(const to4::AudioFrame& Frame, const FVector& Eye, const FVector& Right, const FVector& Up, const FVector& Forward)
{
	if (!Owner || !Owner->GetWorld())
	{
		return;
	}
	E = Eye;
	R = Right;
	U = Up;
	F = Forward;
	const to4::ReverbPreset& Preset = to4::GetReverb(Frame.reverb);

	FAudioDeviceHandle Device = Owner->GetWorld()->GetAudioDevice();
	if (Device && Frame.reverb != Room)
	{
		while (Rooms.Num() <= Frame.reverb)
		{
			const to4::ReverbPreset& P = to4::GetReverb(Rooms.Num());
			UReverbEffect* Effect = NewObject<UReverbEffect>(Owner);
			Effect->Density = 1.f;
			Effect->Diffusion = (float)P.diffusion;
			Effect->Gain = (float)P.gain;
			Effect->GainHF = (float)P.highFrequency;
			Effect->DecayTime = (float)FMath::Clamp(P.decay, 0.1, 20.0);
			Effect->DecayHFRatio = (float)FMath::Clamp(0.35 + 0.6 * P.highFrequency, 0.1, 2.0);
			Effect->ReflectionsGain = (float)P.reflections;
			Effect->LateGain = 1.f;
			Keep->Add(Effect);
			Rooms.Add(Effect);
		}
		if (Room >= 0)
		{
			Device->DeactivateReverbEffect(*FString::Printf(TEXT("TORoom%d"), Room));
		}
		Room = Frame.reverb;
		Device->ActivateReverbEffect(Rooms[Room], *FString::Printf(TEXT("TORoom%d"), Room), 1.f, 1.f, 0.8f);
	}

	// loops keep their slot while they are audible
	TSet<int32> Used;
	for (size_t i = 0; i < Frame.loops.size(); ++i)
	{
		const to4::AudioLoop& Loop = Frame.loops[i];
		const FString Name = TOConvert::Text(Loop.sound);
		FVoice& Voice = Loops.FindOrAdd(Loop.slot);
		if (!Voice.Component)
		{
			Voice.Component = Make(Loop.spatial, false);
		}
		if (Voice.Sound != Name)
		{
			Voice.Sound = Name;
			Voice.Component->Stop();
			USoundBase* Sound = Find(Name);
			if (USoundWave* Wave = Cast<USoundWave>(Sound))
			{
				Wave->bLooping = true;
			}
			Voice.Component->SetSound(Sound);
		}
		Used.Add(Loop.slot);
		if (!Voice.Component->Sound)
		{
			continue;
		}
		Place(Voice.Component, Loop.spatial, Loop.dir, Loop.lowpass, Preset.send);
		Voice.Component->SetVolumeMultiplier((float)Loop.gain);
		if (!Voice.Component->IsPlaying() && Loop.gain > 0.001)
		{
			Voice.Component->Play();
		}
		Voice.Component->SetPaused(Frame.paused);
	}
	for (TPair<int32, FVoice>& Pair : Loops)
	{
		if (!Used.Contains(Pair.Key) && Pair.Value.Component && Pair.Value.Component->IsPlaying())
		{
			Pair.Value.Component->FadeOut(0.3f, 0.f);
		}
	}

	for (int32 i = 0; i < 2; ++i)
	{
		const to4::MusicVoice& Wanted = Frame.music[i];
		FVoice& Voice = Music[i];
		const FString Name = TOConvert::Text(Wanted.track);
		if (Voice.Serial != Wanted.serial || Voice.Sound != Name)
		{
			Voice.Serial = Wanted.serial;
			Voice.Sound = Name;
			Voice.Component->Stop();
			Voice.Component->SetSound(Name.IsEmpty() ? nullptr : Find(Name));
			Voice.bStarted = false;
			if (USoundWave* Wave = Cast<USoundWave>(Voice.Component->Sound))
			{
				// the engine ends a silent sound for good; a track has to survive a volume of zero
				Wave->VirtualizationMode = EVirtualizationMode::PlayWhenSilent;
			}
		}
		if (Voice.Component->Sound)
		{
			// The files are very quiet; this brings the track to about -36 LUFS with the initial settings.
			Voice.Component->SetVolumeMultiplier((float)Wanted.gain * 2.5f);
			if (!Voice.bStarted && Wanted.gain > 0.0005)
			{
				// never start at zero: the fade would have nothing left to raise
				Voice.bStarted = true;
				Voice.Component->Play();
			}
		}
	}

	for (size_t i = 0; i < Frame.shots.size(); ++i)
	{
		const to4::AudioShot& Shot = Frame.shots[i];
		USoundBase* Sound = Find(TOConvert::Text(Shot.sound));
		if (!Sound || Shot.gain <= 0.001)
		{
			continue;
		}
		UAudioComponent* Component = Shots[NextShot];
		NextShot = (NextShot + 1) % Shots.Num();
		Component->Stop();
		Component->SetSound(Sound);
		Place(Component, Shot.spatial, Shot.dir, Shot.lowpass, Preset.send);
		Component->SetVolumeMultiplier((float)Shot.gain);
		Component->SetPitchMultiplier((float)Shot.pitch);
		Component->Play();
	}
}

void FTOSound::Stop()
{
	for (UAudioComponent* Component : Shots)
	{
		if (Component) Component->Stop();
	}
	for (TPair<int32, FVoice>& Pair : Loops)
	{
		if (Pair.Value.Component) Pair.Value.Component->Stop();
	}
	for (FVoice& Voice : Music)
	{
		if (Voice.Component) Voice.Component->Stop();
	}
}

FString FTOSound::Report() const
{
	FString Text;
	for (const FVoice& Voice : Music)
	{
		if (Voice.Component && Voice.Component->Sound)
		{
			Text += FString::Printf(TEXT(" [%s %s volume %.3f]"), *Voice.Sound, Voice.Component->IsPlaying() ? TEXT("playing") : TEXT("stopped"), Voice.Component->VolumeMultiplier);
		}
	}
	return Text.IsEmpty() ? FString(TEXT(" none")) : Text;
}
