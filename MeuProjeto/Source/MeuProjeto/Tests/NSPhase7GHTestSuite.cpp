#include "Tests/NSPhase7GHTestSuite.h"

#include "Board/NSBoardGameMode.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "Settings/NSGameSettingsSubsystem.h"

bool FNSPhase7GHTestSuite::Run(UWorld* World, FString& OutDetails)
{
    ANSBoardGameMode* Mode = World
        ? World->GetAuthGameMode<ANSBoardGameMode>() : nullptr;
    UGameInstance* GameInstance = World ? World->GetGameInstance() : nullptr;
    UNSGameSettingsSubsystem* Settings = GameInstance
        ? GameInstance->GetSubsystem<UNSGameSettingsSubsystem>() : nullptr;
    if (!Mode || !Settings)
    {
        OutDetails = TEXT("Phase 7G/7H services unavailable");
        return false;
    }

    const float OriginalMaster = Settings->GetMasterVolume();
    const float OriginalMusic = Settings->GetMusicVolume();
    const float OriginalEffects = Settings->GetEffectsVolume();
    const FString OriginalCulture = Settings->GetCultureCode();
    Settings->SetMasterVolume(0.35f);
    Settings->SetMusicVolume(0.45f);
    Settings->SetEffectsVolume(0.55f);
    const bool bAudio = FMath::IsNearlyEqual(Settings->GetMasterVolume(), 0.35f) &&
        FMath::IsNearlyEqual(Settings->GetMusicVolume(), 0.45f) &&
        FMath::IsNearlyEqual(Settings->GetEffectsVolume(), 0.55f);
    const bool bEnglish = Settings->SetCultureCode(TEXT("en")) &&
        Settings->IsEnglish();
    const bool bPortuguese = Settings->SetCultureCode(TEXT("pt-BR")) &&
        !Settings->IsEnglish();
    const FIntPoint Resolution = Settings->GetResolution();
    const bool bGraphics = Resolution.X > 0 && Resolution.Y > 0 &&
        // -1 e o valor nativo do Unreal quando os grupos possuem niveis mistos.
        Settings->GetOverallQuality() >= -1 && Settings->GetOverallQuality() <= 4 &&
        Settings->GetShadowQuality() >= 0 && Settings->GetShadowQuality() <= 4 &&
        Settings->GetEffectsQuality() >= 0 && Settings->GetEffectsQuality() <= 4 &&
        Settings->GetAntiAliasingQuality() >= 0 &&
        Settings->GetAntiAliasingQuality() <= 4;

    Settings->SetMasterVolume(OriginalMaster);
    Settings->SetMusicVolume(OriginalMusic);
    Settings->SetEffectsVolume(OriginalEffects);
    Settings->SetCultureCode(OriginalCulture);

    FString FlowDetails;
    const bool bFlow = Mode->RunPhase7GHContractTest(FlowDetails);
    const bool bSuccess = bAudio && bEnglish && bPortuguese && bGraphics && bFlow;
    OutDetails = FString::Printf(
        TEXT("Audio=%s GraphicsNative=%s Localization=pt-BR,en Flow={%s}"),
        bAudio ? TEXT("true") : TEXT("false"),
        bGraphics ? TEXT("true") : TEXT("false"), *FlowDetails);
    return bSuccess;
}
