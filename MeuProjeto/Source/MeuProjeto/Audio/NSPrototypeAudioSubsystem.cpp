#include "Audio/NSPrototypeAudioSubsystem.h"

#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "Settings/NSGameSettingsSubsystem.h"
#include "Sound/SoundWaveProcedural.h"

namespace
{
    constexpr int32 SampleRate = 22050;
    constexpr int32 MaxRetainedWaves = 48;

    FName MakeEffectKey(const TCHAR* Prefix, const int32 Value)
    {
        return FName(*FString::Printf(TEXT("%s_%d"), Prefix, Value));
    }
}

void UNSPrototypeAudioSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
    Super::Initialize(Collection);
    UE_LOG(LogTemp, Display, TEXT("PROTOTYPE_AUDIO_READY: ProceduralPCM=true SampleRate=%d"),
        SampleRate);
}

void UNSPrototypeAudioSubsystem::Deinitialize()
{
    RetainedWaves.Reset();
    LastPlayedTimes.Reset();
    Super::Deinitialize();
}

bool UNSPrototypeAudioSubsystem::CanPlay(const FName& CooldownKey, const float CooldownSeconds)
{
    const UWorld* World = GetWorld();
    if (!World) return false;
    const float Now = World->GetTimeSeconds();
    if (const float* Last = LastPlayedTimes.Find(CooldownKey);
        Last && Now - *Last < CooldownSeconds)
    {
        ++RateLimitedSoundCount;
        return false;
    }
    LastPlayedTimes.Add(CooldownKey, Now);
    return true;
}

bool UNSPrototypeAudioSubsystem::HasProfileForEffect(const ENSVisualEffectType EffectType) const
{
    switch (EffectType)
    {
    case ENSVisualEffectType::MeleeSlash:
    case ENSVisualEffectType::Arrow:
    case ENSVisualEffectType::FireArrow:
    case ENSVisualEffectType::Lightning:
    case ENSVisualEffectType::Mortar:
    case ENSVisualEffectType::Area:
    case ENSVisualEffectType::Sand:
    case ENSVisualEffectType::PillarWave:
    case ENSVisualEffectType::RailBeam:
    case ENSVisualEffectType::Shield:
    case ENSVisualEffectType::Steam:
    case ENSVisualEffectType::Buff:
    case ENSVisualEffectType::Heal:
    case ENSVisualEffectType::Critical:
    case ENSVisualEffectType::Death:
    case ENSVisualEffectType::Impact:
        return true;
    default:
        return false;
    }
}

void UNSPrototypeAudioSubsystem::PlayEffect(const ENSVisualEffectType EffectType,
    const float Intensity, const bool bCritical)
{
    if (!HasProfileForEffect(EffectType)) return;

    float StartFrequency = 180.0f;
    float EndFrequency = 90.0f;
    float Duration = 0.11f;
    float Volume = 0.18f;
    float Noise = 0.18f;
    float Decay = 2.2f;
    float Cooldown = 0.055f;
    switch (EffectType)
    {
    case ENSVisualEffectType::MeleeSlash:
        StartFrequency = 380.0f; EndFrequency = 140.0f; Duration = 0.12f; Volume = 0.16f;
        Noise = 0.24f; break;
    case ENSVisualEffectType::Arrow:
        StartFrequency = 760.0f; EndFrequency = 280.0f; Duration = 0.10f; Volume = 0.12f;
        Noise = 0.06f; break;
    case ENSVisualEffectType::FireArrow:
        StartFrequency = 480.0f; EndFrequency = 170.0f; Duration = 0.14f; Volume = 0.16f;
        Noise = 0.30f; break;
    case ENSVisualEffectType::Lightning:
        StartFrequency = 980.0f; EndFrequency = 170.0f; Duration = 0.16f; Volume = 0.17f;
        Noise = 0.36f; break;
    case ENSVisualEffectType::Mortar:
        StartFrequency = 130.0f; EndFrequency = 46.0f; Duration = 0.26f; Volume = 0.28f;
        Noise = 0.48f; Decay = 1.6f; Cooldown = 0.13f; break;
    case ENSVisualEffectType::Sand:
    case ENSVisualEffectType::Area:
        StartFrequency = 180.0f; EndFrequency = 95.0f; Duration = 0.18f; Volume = 0.06f;
        Noise = 0.48f; Cooldown = 0.42f; break;
    case ENSVisualEffectType::PillarWave:
        StartFrequency = 150.0f; EndFrequency = 230.0f; Duration = 0.18f; Volume = 0.12f;
        Noise = 0.25f; Cooldown = 0.22f; break;
    case ENSVisualEffectType::RailBeam:
        StartFrequency = 760.0f; EndFrequency = 120.0f; Duration = 0.20f; Volume = 0.25f;
        Noise = 0.18f; Cooldown = 0.14f; break;
    case ENSVisualEffectType::Steam:
        StartFrequency = 240.0f; EndFrequency = 95.0f; Duration = 0.20f; Volume = 0.12f;
        Noise = 0.52f; break;
    case ENSVisualEffectType::Shield:
        StartFrequency = 340.0f; EndFrequency = 570.0f; Duration = 0.16f; Volume = 0.13f;
        Noise = 0.03f; break;
    case ENSVisualEffectType::Heal:
    case ENSVisualEffectType::Buff:
        StartFrequency = 430.0f; EndFrequency = 720.0f; Duration = 0.20f; Volume = 0.12f;
        Noise = 0.02f; break;
    case ENSVisualEffectType::Death:
        StartFrequency = 170.0f; EndFrequency = 55.0f; Duration = 0.22f; Volume = 0.18f;
        Noise = 0.32f; break;
    case ENSVisualEffectType::Critical:
        StartFrequency = 610.0f; EndFrequency = 900.0f; Duration = 0.15f; Volume = 0.22f;
        Noise = 0.12f; break;
    default:
        break;
    }
    PlayTone(MakeEffectKey(TEXT("FX"), static_cast<int32>(EffectType)), StartFrequency,
        EndFrequency, Duration, Volume * FMath::Clamp(Intensity, 0.45f, 1.5f), Noise,
        Decay, Cooldown, bCritical);
}

void UNSPrototypeAudioSubsystem::PlayGameplayEvent(const ENSVisualGameplayEventType EventType,
    const float Intensity)
{
    switch (EventType)
    {
    case ENSVisualGameplayEventType::EntitySelected:
        PlayTone(MakeEffectKey(TEXT("UI"), static_cast<int32>(EventType)), 520.0f, 680.0f,
            0.07f, 0.08f * FMath::Clamp(Intensity, 0.5f, 1.3f), 0.01f, 2.0f, 0.06f);
        break;
    case ENSVisualGameplayEventType::Evolved:
        PlayTone(MakeEffectKey(TEXT("UI"), static_cast<int32>(EventType)), 440.0f, 880.0f,
            0.28f, 0.20f, 0.02f, 1.4f, 0.12f, true);
        break;
    case ENSVisualGameplayEventType::Healed:
    case ENSVisualGameplayEventType::PermanentBuffApplied:
    case ENSVisualGameplayEventType::TemporaryBuffApplied:
    case ENSVisualGameplayEventType::SynergyActivated:
        PlayTone(MakeEffectKey(TEXT("UI"), static_cast<int32>(EventType)), 400.0f, 680.0f,
            0.18f, 0.11f, 0.02f, 1.8f, 0.10f);
        break;
    default:
        break;
    }
}

void UNSPrototypeAudioSubsystem::PlaySettingsPreview(const bool bMusicChannel)
{
    if (bMusicChannel)
    {
        PlayTone(TEXT("SETTINGS_MUSIC"), 220.0f, 330.0f, 0.42f,
            0.15f, 0.01f, 1.15f, 0.12f, false, true);
    }
    else
    {
        PlayTone(TEXT("SETTINGS_EFFECTS"), 620.0f, 420.0f, 0.10f,
            0.18f, 0.04f, 2.0f, 0.08f, false, false);
    }
}

void UNSPrototypeAudioSubsystem::PlayTone(const FName& CooldownKey, const float StartFrequency,
    const float EndFrequency, const float DurationSeconds, const float Volume,
    const float NoiseAmount, const float DecayPower, const float CooldownSeconds,
    const bool bCritical, const bool bMusicChannel)
{
    if (!CanPlay(CooldownKey, CooldownSeconds)) return;
    const int32 SampleCount = FMath::Clamp(FMath::RoundToInt(DurationSeconds * SampleRate), 256,
        SampleRate);
    TArray<int16> Pcm;
    Pcm.SetNumUninitialized(SampleCount);
    FRandomStream Random(static_cast<int32>(ToneSerial++));
    float Phase = 0.0f;
    const float TwoPi = 2.0f * PI;
    float CategoryVolume = 1.0f;
    if (const UGameInstance* GameInstance = GetWorld() ? GetWorld()->GetGameInstance() : nullptr)
    {
        if (const UNSGameSettingsSubsystem* Settings =
            GameInstance->GetSubsystem<UNSGameSettingsSubsystem>())
        {
            CategoryVolume = bMusicChannel
                ? Settings->GetMusicVolume() : Settings->GetEffectsVolume();
        }
    }
    const float Gain = FMath::Clamp(Volume * CategoryVolume *
        (bCritical ? 1.20f : 1.0f), 0.0f, 0.45f);
    for (int32 Index = 0; Index < SampleCount; ++Index)
    {
        const float T = static_cast<float>(Index) / static_cast<float>(SampleCount - 1);
        const float Frequency = FMath::Lerp(StartFrequency, EndFrequency, T);
        Phase += TwoPi * Frequency / static_cast<float>(SampleRate);
        const float Envelope = FMath::Pow(1.0f - T, FMath::Max(0.4f, DecayPower));
        const float Noise = (Random.FRand() * 2.0f - 1.0f) * NoiseAmount;
        const float Sample = FMath::Clamp((FMath::Sin(Phase) + Noise) * Envelope * Gain,
            -0.98f, 0.98f);
        Pcm[Index] = static_cast<int16>(Sample * 32767.0f);
    }

    USoundWaveProcedural* Wave = NewObject<USoundWaveProcedural>(this);
    if (!Wave) return;
    Wave->NumChannels = 1;
    Wave->bLooping = false;
    Wave->SetSampleRate(SampleRate);
    Wave->SetNumFrames(SampleCount);
    Wave->QueueAudio(reinterpret_cast<const uint8*>(Pcm.GetData()), Pcm.Num() * sizeof(int16));
    UGameplayStatics::PlaySound2D(this, Wave, 1.0f, 1.0f, 0.0f, nullptr, nullptr, true);
    RetainedWaves.Add(Wave);
    if (RetainedWaves.Num() > MaxRetainedWaves)
        RetainedWaves.RemoveAt(0, RetainedWaves.Num() - MaxRetainedWaves, EAllowShrinking::No);
    ++GeneratedSoundCount;
}
