#include "Settings/NSGameSettingsSubsystem.h"

#include "Engine/Engine.h"
#include "GameFramework/GameUserSettings.h"
#include "Internationalization/Internationalization.h"
#include "Misc/App.h"
#include "Misc/ConfigCacheIni.h"

namespace
{
    UGameUserSettings* ResolveUserSettings()
    {
        return GEngine ? GEngine->GetGameUserSettings() : nullptr;
    }
}

void UNSGameSettingsSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
    Super::Initialize(Collection);
    ReloadConfig();
    MasterVolume = FMath::Clamp(MasterVolume, 0.0f, 1.0f);
    MusicVolume = FMath::Clamp(MusicVolume, 0.0f, 1.0f);
    EffectsVolume = FMath::Clamp(EffectsVolume, 0.0f, 1.0f);
    if (!CultureCode.Equals(TEXT("pt-BR"), ESearchCase::IgnoreCase) &&
        !CultureCode.Equals(TEXT("en"), ESearchCase::IgnoreCase))
    {
        CultureCode = TEXT("pt-BR");
    }
    ApplyAudio();
    FInternationalization::Get().SetCurrentCulture(CultureCode);
    if (UGameUserSettings* Settings = ResolveUserSettings())
    {
        Settings->LoadSettings(false);
        Settings->ApplySettings(false);
    }
    UE_LOG(LogTemp, Display,
        TEXT("GAME_SETTINGS_READY: Master=%.2f Music=%.2f Effects=%.2f Culture=%s NativeGraphics=true"),
        MasterVolume, MusicVolume, EffectsVolume, *CultureCode);
}

void UNSGameSettingsSubsystem::SavePresentationConfig()
{
    SaveConfig(CPF_Config, *GGameUserSettingsIni);
}

void UNSGameSettingsSubsystem::ApplyAudio() const
{
    FApp::SetVolumeMultiplier(MasterVolume);
}

void UNSGameSettingsSubsystem::SetMasterVolume(const float Value)
{
    MasterVolume = FMath::Clamp(Value, 0.0f, 1.0f);
    ApplyAudio();
    SavePresentationConfig();
}

void UNSGameSettingsSubsystem::SetMusicVolume(const float Value)
{
    MusicVolume = FMath::Clamp(Value, 0.0f, 1.0f);
    SavePresentationConfig();
}

void UNSGameSettingsSubsystem::SetEffectsVolume(const float Value)
{
    EffectsVolume = FMath::Clamp(Value, 0.0f, 1.0f);
    SavePresentationConfig();
}

FIntPoint UNSGameSettingsSubsystem::GetResolution() const
{
    const UGameUserSettings* Settings = ResolveUserSettings();
    return Settings ? Settings->GetScreenResolution() : FIntPoint(1600, 900);
}

EWindowMode::Type UNSGameSettingsSubsystem::GetWindowMode() const
{
    const UGameUserSettings* Settings = ResolveUserSettings();
    return Settings ? Settings->GetFullscreenMode() : EWindowMode::WindowedFullscreen;
}

int32 UNSGameSettingsSubsystem::GetOverallQuality() const
{
    const UGameUserSettings* Settings = ResolveUserSettings();
    return Settings ? Settings->GetOverallScalabilityLevel() : 2;
}

int32 UNSGameSettingsSubsystem::GetShadowQuality() const
{
    const UGameUserSettings* Settings = ResolveUserSettings();
    return Settings ? Settings->GetShadowQuality() : 2;
}

int32 UNSGameSettingsSubsystem::GetEffectsQuality() const
{
    const UGameUserSettings* Settings = ResolveUserSettings();
    return Settings ? Settings->GetVisualEffectQuality() : 2;
}

int32 UNSGameSettingsSubsystem::GetAntiAliasingQuality() const
{
    const UGameUserSettings* Settings = ResolveUserSettings();
    return Settings ? Settings->GetAntiAliasingQuality() : 2;
}

bool UNSGameSettingsSubsystem::IsVSyncEnabled() const
{
    const UGameUserSettings* Settings = ResolveUserSettings();
    return Settings && Settings->IsVSyncEnabled();
}

float UNSGameSettingsSubsystem::GetFrameRateLimit() const
{
    const UGameUserSettings* Settings = ResolveUserSettings();
    return Settings ? Settings->GetFrameRateLimit() : 0.0f;
}

void UNSGameSettingsSubsystem::ApplyAndSaveGraphics() const
{
    if (UGameUserSettings* Settings = ResolveUserSettings())
    {
        Settings->ApplySettings(false);
        Settings->SaveSettings();
    }
}

void UNSGameSettingsSubsystem::SetResolution(const FIntPoint Resolution)
{
    if (UGameUserSettings* Settings = ResolveUserSettings())
    {
        Settings->SetScreenResolution(FIntPoint(
            FMath::Clamp(Resolution.X, 1024, 7680),
            FMath::Clamp(Resolution.Y, 576, 4320)));
        ApplyAndSaveGraphics();
    }
}

void UNSGameSettingsSubsystem::SetWindowMode(const EWindowMode::Type Mode)
{
    if (UGameUserSettings* Settings = ResolveUserSettings())
    {
        Settings->SetFullscreenMode(Mode);
        ApplyAndSaveGraphics();
    }
}

void UNSGameSettingsSubsystem::SetOverallQuality(const int32 Quality)
{
    if (UGameUserSettings* Settings = ResolveUserSettings())
    {
        Settings->SetOverallScalabilityLevel(FMath::Clamp(Quality, 0, 3));
        ApplyAndSaveGraphics();
    }
}

void UNSGameSettingsSubsystem::SetShadowQuality(const int32 Quality)
{
    if (UGameUserSettings* Settings = ResolveUserSettings())
    {
        Settings->SetShadowQuality(FMath::Clamp(Quality, 0, 3));
        ApplyAndSaveGraphics();
    }
}

void UNSGameSettingsSubsystem::SetEffectsQuality(const int32 Quality)
{
    if (UGameUserSettings* Settings = ResolveUserSettings())
    {
        Settings->SetVisualEffectQuality(FMath::Clamp(Quality, 0, 3));
        ApplyAndSaveGraphics();
    }
}

void UNSGameSettingsSubsystem::SetAntiAliasingQuality(const int32 Quality)
{
    if (UGameUserSettings* Settings = ResolveUserSettings())
    {
        Settings->SetAntiAliasingQuality(FMath::Clamp(Quality, 0, 3));
        ApplyAndSaveGraphics();
    }
}

void UNSGameSettingsSubsystem::SetVSyncEnabled(const bool bEnabled)
{
    if (UGameUserSettings* Settings = ResolveUserSettings())
    {
        Settings->SetVSyncEnabled(bEnabled);
        ApplyAndSaveGraphics();
    }
}

void UNSGameSettingsSubsystem::SetFrameRateLimit(const float Limit)
{
    if (UGameUserSettings* Settings = ResolveUserSettings())
    {
        Settings->SetFrameRateLimit(FMath::Clamp(Limit, 0.0f, 240.0f));
        ApplyAndSaveGraphics();
    }
}

bool UNSGameSettingsSubsystem::SetCultureCode(const FString& NewCultureCode)
{
    const FString Normalized = NewCultureCode.StartsWith(TEXT("en"),
        ESearchCase::IgnoreCase) ? TEXT("en") : TEXT("pt-BR");
    if (!FInternationalization::Get().SetCurrentCulture(Normalized))
    {
        return false;
    }
    CultureCode = Normalized;
    SavePresentationConfig();
    UE_LOG(LogTemp, Display, TEXT("GAME_LANGUAGE_CHANGED: Culture=%s"), *CultureCode);
    return true;
}
