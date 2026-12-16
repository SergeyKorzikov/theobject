#include "TOBuilders.h"

#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Sound/SoundWave.h"

using namespace TOContent;

namespace
{

void Import(const FString& File, bool bMusic)
{
	TArray<uint8> Bytes;
	FWaveModInfo Info;
	FString Why;
	if (!FFileHelper::LoadFileToArray(Bytes, *File) || !Info.ReadWaveInfo(Bytes.GetData(), Bytes.Num(), &Why) || *Info.pBitsPerSample != 16)
	{
		UE_LOG(LogTOContent, Error, TEXT("%s is not a 16 bit wave file %s"), *File, *Why);
		++Errors;
		return;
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
	Wave->CompressionQuality = bMusic ? 60 : 75;
	Wave->bLooping = !bMusic && Wave->Duration > 20.f;
	Wave->InvalidateCompressedData();
	Wave->PostEditChange();
	Wave->CompressedDataGuid = StableId(Bytes.GetData(), Bytes.Num(), FString::Printf(TEXT("%s %d"), *Name, Wave->CompressionQuality));
	Save(Wave);
}

} // namespace

// Effects and loops are stored as waves in SourceAssets/Sounds. The music is kept in its original files and decoded to
// Intermediate/Music by Tools/audio/prepare_music.py before this step.
void TOContent::BuildSounds()
{
	const FString Folders[2] = { SourceDir() / TEXT("Sounds"), FPaths::ProjectIntermediateDir() / TEXT("Music") };
	for (int32 i = 0; i < 2; ++i)
	{
		TArray<FString> Files;
		IFileManager::Get().FindFiles(Files, *(Folders[i] / TEXT("*.wav")), true, false);
		for (const FString& File : Files)
		{
			Import(Folders[i] / File, i == 1);
		}
		if (i == 1 && Files.Num() == 0)
		{
			UE_LOG(LogTOContent, Display, TEXT("no decoded music in %s, the game will be silent between the sounds"), *Folders[1]);
		}
	}
}
