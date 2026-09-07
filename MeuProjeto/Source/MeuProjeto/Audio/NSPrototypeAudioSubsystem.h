#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "Visual/NSVisualEffectSubsystem.h"
#include "NSPrototypeAudioSubsystem.generated.h"

class USoundWaveProcedural;

// Camada sonora procedural leve para o prototipo. Ela nao altera regras de
// combate e nao depende de assets externos; cada som e uma forma curta de PCM.
UCLASS()
class MEUPROJETO_API UNSPrototypeAudioSubsystem : public UWorldSubsystem
{
    GENERATED_BODY()

public:
    virtual void Initialize(FSubsystemCollectionBase& Collection) override;
    virtual void Deinitialize() override;

    void PlayEffect(ENSVisualEffectType EffectType, float Intensity = 1.0f,
        bool bCritical = false);
    void PlayGameplayEvent(ENSVisualGameplayEventType EventType, float Intensity = 1.0f);
    /** Feedback audível das opções; Music e Effects usam canais lógicos distintos. */
    void PlaySettingsPreview(bool bMusicChannel);

    int32 GetGeneratedSoundCount() const { return GeneratedSoundCount; }
    int32 GetRateLimitedSoundCount() const { return RateLimitedSoundCount; }
    bool HasProfileForEffect(ENSVisualEffectType EffectType) const;

private:
    bool CanPlay(const FName& CooldownKey, float CooldownSeconds);
    void PlayTone(const FName& CooldownKey, float StartFrequency, float EndFrequency,
        float DurationSeconds, float Volume, float NoiseAmount, float DecayPower,
        float CooldownSeconds, bool bCritical = false, bool bMusicChannel = false);

    UPROPERTY(Transient)
    TArray<TObjectPtr<USoundWaveProcedural>> RetainedWaves;

    TMap<FName, float> LastPlayedTimes;
    int32 GeneratedSoundCount = 0;
    int32 RateLimitedSoundCount = 0;
    uint32 ToneSerial = 1;
};
