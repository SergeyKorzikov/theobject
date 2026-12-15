#include "TOBuilders.h"

#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Sound/SoundWave.h"

// SourceAssets/Sounds/*.wav, 16 bit PCM.
void TOContent::BuildSounds()
{
	const FString Folder = SourceDir() / TEXT("Sounds");
	TArray<FString> Files;
	IFileManager::Get().FindFiles(Files, *(Folder / TEXT("*.wav")), true, false);
	for (const FString& File : Files)
	{
		TArray<uint8> Bytes;
		FWaveModInfo Info;
		FString Why;
		if (!FFileHelper::LoadFileToArray(Bytes, *(Folder / File)) || !Info.ReadWaveInfo(Bytes.GetData(), Bytes.Num(), &Why) || *Info.pBitsPerSample != 16)
		{
			UE_LOG(LogTOContent, Error, TEXT("%s is not a 16 bit wave file %s"), *File, *Why);
			++Errors;
			continue;
		}
		const FString Name = FPaths::GetBaseFilename(File);
		USoundWave* Wave = NewAsset<USoundWave>(TEXT("/Game/TheObject/Sounds"), Name);
		Wave->RawData.Lock(LOCK_READ_WRITE);
		FMemory::Memcpy(Wave->RawData.Realloc(Bytes.Num()), Bytes.GetData(), Bytes.Num());
		Wave->RawData.Unlock();
		const int32 Channels = *Info.pChannels, Rate = *Info.pSamplesPerSec;
		Wave->NumChannels = Channels;
		Wave->SetSampleRate(Rate);
		Wave->Duration = (float)Info.SampleDataSize / (float)(Rate * Channels * sizeof(int16));
		Wave->RawPCMDataSize = Info.SampleDataSize;
		Wave->CompressionQuality = Wave->Duration > 60.f ? 55 : 70;
		Wave->bLooping = Name.Contains(TEXT("loop")) || Name.Contains(TEXT("roomtone")) || Name.Contains(TEXT("water_low")) || Name.Contains(TEXT("wind")) || Name.Contains(TEXT("traffic"));
		Wave->InvalidateCompressedData();
		Wave->PostEditChange();
		Save(Wave);
	}
}

void TOContent::BuildMeshes()
{
}
