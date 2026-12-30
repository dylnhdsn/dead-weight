#include "DWSound.h"

#include "Audio.h"
#include "Components/AudioComponent.h"
#include "HAL/PlatformTime.h"
#include "Kismet/GameplayStatics.h"
#include "Math/RandomStream.h"
#include "Misc/CoreMisc.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Sound/SoundWaveProcedural.h"

namespace DWSound
{
    struct FCue
    {
        const TCHAR* Name;
        int32 Takes;
        float Gain;
        float PitchSpread;
        int32 LastTake = 0;
    };

    struct FClip
    {
        TArray<uint8> PCM;
        int32 SampleRate = 0;

        void Load(const FString& Filename)
        {
            const FString Path = FPaths::ProjectContentDir() / TEXT("Sounds") / Filename;
            TArray<uint8> File;
            FWaveModInfo Wave;
            if (!FFileHelper::LoadFileToArray(File, *Path) || File.Num() < 44 ||
                !Wave.ReadWaveInfo(File.GetData(), File.Num()) ||
                *Wave.pFormatTag != FWaveModInfo::WAVE_INFO_FORMAT_PCM ||
                *Wave.pBitsPerSample != 16 || *Wave.pChannels != 1 ||
                *Wave.pSamplesPerSec != 48000 || !Wave.SampleDataSize || Wave.SampleDataSize % 2)
            {
                UE_LOG(LogTemp, Warning, TEXT("Cannot load 48 kHz mono PCM16 cue %s"), *Path);
                return;
            }

            SampleRate = *Wave.pSamplesPerSec;
            PCM.Append(Wave.SampleDataStart, static_cast<int32>(Wave.SampleDataSize));
        }
    };
}

void DWPlaySound(UObject* Context, int32 Cue)
{
    static DWSound::FCue Cues[] = {
        { TEXT("KnifeHit"),        3, 0.82f, 0.045f },
        { TEXT("ShieldBlock"),     3, 0.76f, 0.035f },
        { TEXT("MagicProjectile"), 3, 0.72f, 0.040f },
        { TEXT("LootPickup"),      2, 0.65f, 0.025f },
        { TEXT("Death"),           2, 0.82f, 0.030f },
        { TEXT("Extract"),         1, 0.82f, 0.000f },
        { TEXT("HeavySwoosh"),     3, 0.74f, 0.055f },
        { TEXT("Burst"),           3, 0.82f, 0.040f },
        { TEXT("MenuConfirm"),     1, 0.60f, 0.012f }
    };
    if (!IsValid(Context) || Cue < 1 || Cue > static_cast<int32>(UE_ARRAY_COUNT(Cues)) || IsRunningDedicatedServer())
    {
        return;
    }

    // Keep cosmetic variation independent of the simulation's random sequence.
    static FRandomStream Random(static_cast<int32>(FPlatformTime::Cycles()));
    DWSound::FCue& Entry = Cues[Cue - 1];
    const bool bSkipPrevious = Entry.Takes > 1 && Entry.LastTake != 0;
    int32 Take = Random.RandRange(1, Entry.Takes - int32(bSkipPrevious));
    if (bSkipPrevious && Take >= Entry.LastTake)
    {
        ++Take;
    }
    Entry.LastTake = Take;

    // Cache bytes only. Overlapping plays must each have their own consumable queue.
    static TMap<FString, DWSound::FClip> Clips;
    const FString Filename = FString::Printf(TEXT("%s_%02d.wav"), Entry.Name, Take);
    DWSound::FClip* Clip = Clips.Find(Filename);
    if (!Clip)
    {
        Clip = &Clips.Add(Filename);
        Clip->Load(Filename);
    }
    if (Clip->PCM.IsEmpty())
    {
        return;
    }

    USoundWaveProcedural* Wave = NewObject<USoundWaveProcedural>();
    const int32 Frames = Clip->PCM.Num() / static_cast<int32>(sizeof(int16));
    Wave->NumChannels = 1;
    Wave->SetSampleRate(Clip->SampleRate);
    Wave->SetNumFrames(Frames);
    Wave->Duration = static_cast<float>(Frames) / Clip->SampleRate;
    Wave->bLooping = false;
    Wave->QueueAudio(Clip->PCM.GetData(), Clip->PCM.Num());

    const float Pitch = 1.f + static_cast<float>(Random.FRandRange(-Entry.PitchSpread, Entry.PitchSpread));
    if (UAudioComponent* Voice = UGameplayStatics::SpawnSound2D(Context, Wave, Entry.Gain, Pitch))
    {
        // Procedural waves emit silence indefinitely on underflow. Allow a mixer buffer for startup.
        Voice->StopDelayed(Wave->Duration / Pitch + 0.05f);
    }
}
