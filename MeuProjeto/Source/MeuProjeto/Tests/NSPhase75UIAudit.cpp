#include "Tests/NSPhase75AuditTestSuite.h"

#include "Blueprint/WidgetTree.h"
#include "Components/Button.h"
#include "Components/ComboBoxString.h"
#include "Components/Slider.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "GameFramework/GameUserSettings.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "Settings/NSGameSettingsSubsystem.h"
#include "UI/NSMainMenuWidget.h"
#include "UI/NSSettingsWidget.h"
#include "UnrealClient.h"
#include "TimerManager.h"

bool FNSPhase75AuditTestSuite::RunUI(UWorld* World, FString& OutDetails)
{
    auto* Preferences = World && World->GetGameInstance()
        ? World->GetGameInstance()->GetSubsystem<UNSGameSettingsSubsystem>() : nullptr;
    auto* Native = GEngine ? GEngine->GetGameUserSettings() : nullptr;
    auto* Controller = World ? World->GetFirstPlayerController() : nullptr;
    if (!Preferences || !Native || !Controller) return false;
    const auto OriginalQuality = Native->ScalabilityQuality;
    const float OriginalMaster = Preferences->GetMasterVolume();
    const float OriginalMusic = Preferences->GetMusicVolume();
    const float OriginalEffects = Preferences->GetEffectsVolume();
    const FString OriginalCulture = Preferences->GetCultureCode();
    const float OriginalFPS = Preferences->GetFrameRateLimit();
    const bool OriginalVSync = Preferences->IsVSyncEnabled();
    int32 Total = 0, Failed = 0;
    const auto Check = [&](const FString& Name, bool Pass, const FString& Evidence)
    {
        ++Total; if (!Pass) ++Failed;
        UE_LOG(LogTemp, Display, TEXT("PHASE75_UI_CASE: %s Result=%s %s"), *Name,
            Pass ? TEXT("PASS") : TEXT("FAIL"), *Evidence);
    };
    UNSMainMenuWidget* Menu = CreateWidget<UNSMainMenuWidget>(Controller);
    if (!Menu || !Menu->WidgetTree) return false;
    Menu->AddToViewport(500);
    auto* Settings = Cast<UNSSettingsWidget>(Menu->WidgetTree->FindWidget(TEXT("SettingsWidget")));
    if (!Settings || !Settings->WidgetTree) return false;
    auto* Back = Cast<UButton>(Settings->WidgetTree->FindWidget(TEXT("SettingsBack")));
    auto* Overall = Cast<UComboBoxString>(Settings->WidgetTree->FindWidget(TEXT("GraphicsCombo2")));
    auto* Shadows = Cast<UComboBoxString>(Settings->WidgetTree->FindWidget(TEXT("GraphicsCombo3")));
    auto* Effects = Cast<UComboBoxString>(Settings->WidgetTree->FindWidget(TEXT("GraphicsCombo4")));
    auto* AntiAliasing = Cast<UComboBoxString>(Settings->WidgetTree->FindWidget(TEXT("GraphicsCombo5")));
    auto* English = Cast<UButton>(Settings->WidgetTree->FindWidget(TEXT("EnglishButton")));
    auto* Portuguese = Cast<UButton>(Settings->WidgetTree->FindWidget(TEXT("PortugueseButton")));
    if (!Back || !Overall || !Shadows || !Effects || !AntiAliasing ||
        !English || !Portuguese) return false;
    TArray<UWidget*> InitialWidgets;
    Settings->WidgetTree->GetAllWidgets(InitialWidgets);
    for (int32 Cycle = 0; Cycle < 30; ++Cycle)
    {
        const FName Tab = Cycle % 3 == 0 ? TEXT("Audio") : Cycle % 3 == 1 ? TEXT("Graphics") : TEXT("Language");
        const bool Opened = Menu->TriggerSettingsForAutomation(Tab);
        Back->OnClicked.Broadcast();
        TArray<UWidget*> Widgets;
        Settings->WidgetTree->GetAllWidgets(Widgets);
        Check(FString::Printf(TEXT("open_close_%02d"), Cycle), Opened &&
            !Menu->IsSettingsVisibleForAutomation() && InitialWidgets.Num() == Widgets.Num(),
            FString::Printf(TEXT("Tab=%s Widgets=%d Initial=%d"), *Tab.ToString(), Widgets.Num(), InitialWidgets.Num()));
    }
    Menu->TriggerSettingsForAutomation(TEXT("Language"));
    English->OnClicked.Broadcast();
    Check(TEXT("language_english"), Preferences->IsEnglish(), TEXT("Actual language button"));
    Portuguese->OnClicked.Broadcast();
    Check(TEXT("language_portuguese"), !Preferences->IsEnglish(), TEXT("Actual language button"));
    Menu->TriggerSettingsForAutomation(TEXT("Audio"));
    const float Values[] = {0.31f, 0.42f, 0.53f};
    for (int32 Index = 0; Index < 3; ++Index)
    {
        auto* Slider = Cast<USlider>(Settings->WidgetTree->FindWidget(
            *FString::Printf(TEXT("AudioSlider%d"), Index)));
        if (Slider) Slider->OnValueChanged.Broadcast(Values[Index]);
    }
    Preferences->ReloadConfig();
    Check(TEXT("audio_persistence"), FMath::IsNearlyEqual(Preferences->GetMasterVolume(), Values[0]) &&
        FMath::IsNearlyEqual(Preferences->GetMusicVolume(), Values[1]) &&
        FMath::IsNearlyEqual(Preferences->GetEffectsVolume(), Values[2]), TEXT("Three sliders persisted, reloaded from config"));
    Preferences->SetOverallQuality(0);
    Menu->TriggerSettingsForAutomation(TEXT("Graphics"));
    Overall->SetSelectedIndex(2);
    Check(TEXT("graphics_overall_updates_consumers"),
        Preferences->GetShadowQuality() == 2 &&
        Preferences->GetEffectsQuality() == 2 &&
        Preferences->GetAntiAliasingQuality() == 2,
        TEXT("Overall High applies all native dependent qualities"));
    Check(TEXT("graphics_widgets_follow_overall"),
        Shadows->GetSelectedIndex() == Preferences->GetShadowQuality() &&
        Effects->GetSelectedIndex() == Preferences->GetEffectsQuality() &&
        AntiAliasing->GetSelectedIndex() == Preferences->GetAntiAliasingQuality(),
        FString::Printf(TEXT("Displayed=%d/%d/%d Actual=%d/%d/%d"),
            Shadows->GetSelectedIndex(),Effects->GetSelectedIndex(),AntiAliasing->GetSelectedIndex(),
            Preferences->GetShadowQuality(),Preferences->GetEffectsQuality(),
            Preferences->GetAntiAliasingQuality()));
    for (const int32 Quality : {0,1,2,3})
    {
        Overall->SetSelectedIndex(Quality);
        Check(FString::Printf(TEXT("graphics_preset_%d_synchronized"),Quality),
            Preferences->GetOverallQuality()==Quality && Overall->GetSelectedIndex()==Quality &&
            Preferences->GetShadowQuality()==Quality && Shadows->GetSelectedIndex()==Quality &&
            Preferences->GetEffectsQuality()==Quality && Effects->GetSelectedIndex()==Quality &&
            Preferences->GetAntiAliasingQuality()==Quality && AntiAliasing->GetSelectedIndex()==Quality,
            FString::Printf(TEXT("Overall=%d/%d Shadow=%d/%d Effects=%d/%d AA=%d/%d"),
                Overall->GetSelectedIndex(),Preferences->GetOverallQuality(),
                Shadows->GetSelectedIndex(),Preferences->GetShadowQuality(),
                Effects->GetSelectedIndex(),Preferences->GetEffectsQuality(),
                AntiAliasing->GetSelectedIndex(),Preferences->GetAntiAliasingQuality()));
    }
    Overall->SetSelectedIndex(2);
    Shadows->SetSelectedIndex(0);
    Check(TEXT("graphics_individual_change_sets_custom"),
        Preferences->GetOverallQuality()==-1 && Overall->GetSelectedIndex()==4 &&
        Preferences->GetShadowQuality()==0 && Shadows->GetSelectedIndex()==0 &&
        Preferences->GetEffectsQuality()==2 && Effects->GetSelectedIndex()==2 &&
        Preferences->GetAntiAliasingQuality()==2 && AntiAliasing->GetSelectedIndex()==2,
        FString::Printf(TEXT("Overall=%d/%d Shadow=%d/%d Effects=%d/%d AA=%d/%d"),
            Overall->GetSelectedIndex(),Preferences->GetOverallQuality(),
            Shadows->GetSelectedIndex(),Preferences->GetShadowQuality(),
            Effects->GetSelectedIndex(),Preferences->GetEffectsQuality(),
            AntiAliasing->GetSelectedIndex(),Preferences->GetAntiAliasingQuality()));
    Back->OnClicked.Broadcast();
    Native->LoadSettings(true);
    Menu->TriggerSettingsForAutomation(TEXT("Graphics"));
    Check(TEXT("graphics_custom_persists_after_reopen"),
        Preferences->GetOverallQuality()==-1 && Overall->GetSelectedIndex()==4 &&
        Preferences->GetShadowQuality()==0 && Shadows->GetSelectedIndex()==0,
        FString::Printf(TEXT("Overall=%d/%d Shadow=%d/%d"),
            Overall->GetSelectedIndex(),Preferences->GetOverallQuality(),
            Shadows->GetSelectedIndex(),Preferences->GetShadowQuality()));
    Preferences->SetFrameRateLimit(60.0f);
    Preferences->SetVSyncEnabled(!OriginalVSync);
    Native->LoadSettings(true);
    Check(TEXT("graphics_persistence"), FMath::IsNearlyEqual(Native->GetFrameRateLimit(), 60.0f) &&
        Native->IsVSyncEnabled() != OriginalVSync, TEXT("FPS and VSync persisted through native reload"));
    FString CaptureMode=TEXT("Custom");
    FParse::Value(FCommandLine::Get(),TEXT("Phase8SettingsCapture="),CaptureMode);
    if (CaptureMode.Equals(TEXT("Preset"),ESearchCase::IgnoreCase))
        Overall->SetSelectedIndex(2);
    else
    {
        Overall->SetSelectedIndex(2);
        Shadows->SetSelectedIndex(0);
    }
    const FString ScreenshotName = CaptureMode.Equals(TEXT("Preset"),ESearchCase::IgnoreCase)
        ? TEXT("Phase8_Settings_Preset.png") : TEXT("Phase8_Settings_Custom.png");
    const FString Screenshot = FPaths::Combine(FPaths::ProjectSavedDir(),
        TEXT("Screenshots"), ScreenshotName);
    FScreenshotRequest::RequestScreenshot(Screenshot, true, false);
    // Restore preferences after the current frame is captured; no preferences
    // are intentionally left changed by this audit.
    FTimerHandle RestoreTimer;
    World->GetTimerManager().SetTimer(RestoreTimer, FTimerDelegate::CreateWeakLambda(Preferences,
        [Preferences, Native, OriginalQuality, OriginalMaster, OriginalMusic, OriginalEffects, OriginalCulture, OriginalFPS, OriginalVSync]()
        {
            Preferences->SetMasterVolume(OriginalMaster);
            Preferences->SetMusicVolume(OriginalMusic);
            Preferences->SetEffectsVolume(OriginalEffects);
            Preferences->SetCultureCode(OriginalCulture);
            Native->ScalabilityQuality = OriginalQuality;
            Native->SetFrameRateLimit(OriginalFPS);
            Native->SetVSyncEnabled(OriginalVSync);
            Native->ApplySettings(false);
            Native->SaveSettings();
            UE_LOG(LogTemp, Display, TEXT("PHASE75_UI_PREFERENCES_RESTORED: true"));
        }), 0.4f, false);
    OutDetails = FString::Printf(TEXT("Scenarios=%d Passed=%d Failed=%d Screenshot=%s"),
        Total, Total-Failed, Failed, *Screenshot);
    return Failed == 0;
}
