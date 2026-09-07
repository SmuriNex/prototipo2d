#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "NSGameSettingsSubsystem.generated.h"

/**
 * Preferências locais do jogador. O subsystem persiste apenas apresentação;
 * nenhuma opção aqui possui autoridade sobre o estado da partida.
 */
UCLASS(Config=GameUserSettings)
class MEUPROJETO_API UNSGameSettingsSubsystem : public UGameInstanceSubsystem
{
    GENERATED_BODY()

public:
    virtual void Initialize(FSubsystemCollectionBase& Collection) override;

    float GetMasterVolume() const { return MasterVolume; }
    float GetMusicVolume() const { return MusicVolume; }
    float GetEffectsVolume() const { return EffectsVolume; }
    const FString& GetCultureCode() const { return CultureCode; }

    void SetMasterVolume(float Value);
    void SetMusicVolume(float Value);
    void SetEffectsVolume(float Value);

    FIntPoint GetResolution() const;
    EWindowMode::Type GetWindowMode() const;
    int32 GetOverallQuality() const;
    int32 GetShadowQuality() const;
    int32 GetEffectsQuality() const;
    int32 GetAntiAliasingQuality() const;
    bool IsVSyncEnabled() const;
    float GetFrameRateLimit() const;

    void SetResolution(FIntPoint Resolution);
    void SetWindowMode(EWindowMode::Type Mode);
    void SetOverallQuality(int32 Quality);
    void SetShadowQuality(int32 Quality);
    void SetEffectsQuality(int32 Quality);
    void SetAntiAliasingQuality(int32 Quality);
    void SetVSyncEnabled(bool bEnabled);
    void SetFrameRateLimit(float Limit);

    bool SetCultureCode(const FString& NewCultureCode);
    bool IsEnglish() const { return CultureCode.StartsWith(TEXT("en")); }

private:
    void ApplyAudio() const;
    void ApplyAndSaveGraphics() const;
    void SavePresentationConfig();

    UPROPERTY(Config)
    float MasterVolume = 0.85f;

    UPROPERTY(Config)
    float MusicVolume = 0.55f;

    UPROPERTY(Config)
    float EffectsVolume = 0.80f;

    UPROPERTY(Config)
    FString CultureCode = TEXT("pt-BR");
};
