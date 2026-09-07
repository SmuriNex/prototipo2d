#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "NSSettingsWidget.generated.h"

class UBorder;
class UButton;
class UCanvasPanel;
class UCheckBox;
class UComboBoxString;
class USlider;
class UTextBlock;
class UWidget;

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FNSSettingsClosed);

UCLASS()
class MEUPROJETO_API UNSSettingsWidget : public UUserWidget
{
    GENERATED_BODY()

public:
    UPROPERTY(BlueprintAssignable)
    FNSSettingsClosed OnClosed;

    bool IsSettingsReady() const;
    void Open(FName InitialTab = TEXT("Audio"));
    FName GetActiveTabName() const;

protected:
    virtual void NativeOnInitialized() override;

private:
    enum class ESettingsTab : uint8 { Audio, Graphics, Language };

    void BuildInterface();
    void ShowTab(ESettingsTab Tab);
    void RefreshAll();
    void RefreshLocalizedText();
    void RefreshAudioValues();
    void PopulateGraphicsOptions();
    void RefreshGraphicsSelections();
    void PlayAudioPreview(bool bMusicChannel);
    FText Localized(const TCHAR* Portuguese, const TCHAR* English) const;

    UFUNCTION() void HandleAudioTab();
    UFUNCTION() void HandleGraphicsTab();
    UFUNCTION() void HandleLanguageTab();
    UFUNCTION() void HandleBack();
    UFUNCTION() void HandleMasterVolume(float Value);
    UFUNCTION() void HandleMusicVolume(float Value);
    UFUNCTION() void HandleEffectsVolume(float Value);
    UFUNCTION() void HandleResolution(FString Item, ESelectInfo::Type SelectionType);
    UFUNCTION() void HandleWindowMode(FString Item, ESelectInfo::Type SelectionType);
    UFUNCTION() void HandleOverallQuality(FString Item, ESelectInfo::Type SelectionType);
    UFUNCTION() void HandleShadowQuality(FString Item, ESelectInfo::Type SelectionType);
    UFUNCTION() void HandleEffectsQuality(FString Item, ESelectInfo::Type SelectionType);
    UFUNCTION() void HandleAntiAliasingQuality(FString Item, ESelectInfo::Type SelectionType);
    UFUNCTION() void HandleFrameRate(FString Item, ESelectInfo::Type SelectionType);
    UFUNCTION() void HandleVSync(bool bChecked);
    UFUNCTION() void HandlePortuguese();
    UFUNCTION() void HandleEnglish();

    UPROPERTY(Transient) TObjectPtr<UCanvasPanel> RootCanvas;
    UPROPERTY(Transient) TObjectPtr<UBorder> Backdrop;
    UPROPERTY(Transient) TObjectPtr<UTextBlock> TitleText;
    UPROPERTY(Transient) TArray<TObjectPtr<UButton>> TabButtons;
    UPROPERTY(Transient) TArray<TObjectPtr<UTextBlock>> TabButtonTexts;
    UPROPERTY(Transient) TObjectPtr<UButton> BackButton;
    UPROPERTY(Transient) TObjectPtr<UTextBlock> BackButtonText;

    UPROPERTY(Transient) TArray<TObjectPtr<UWidget>> AudioWidgets;
    UPROPERTY(Transient) TArray<TObjectPtr<UTextBlock>> AudioLabels;
    UPROPERTY(Transient) TObjectPtr<USlider> MasterSlider;
    UPROPERTY(Transient) TObjectPtr<USlider> MusicSlider;
    UPROPERTY(Transient) TObjectPtr<USlider> EffectsSlider;
    UPROPERTY(Transient) TArray<TObjectPtr<UTextBlock>> AudioValueTexts;

    UPROPERTY(Transient) TArray<TObjectPtr<UWidget>> GraphicsWidgets;
    UPROPERTY(Transient) TArray<TObjectPtr<UTextBlock>> GraphicsLabels;
    UPROPERTY(Transient) TObjectPtr<UComboBoxString> ResolutionCombo;
    UPROPERTY(Transient) TObjectPtr<UComboBoxString> WindowModeCombo;
    UPROPERTY(Transient) TObjectPtr<UComboBoxString> OverallQualityCombo;
    UPROPERTY(Transient) TObjectPtr<UComboBoxString> ShadowQualityCombo;
    UPROPERTY(Transient) TObjectPtr<UComboBoxString> EffectsQualityCombo;
    UPROPERTY(Transient) TObjectPtr<UComboBoxString> AntiAliasingQualityCombo;
    UPROPERTY(Transient) TObjectPtr<UComboBoxString> FrameRateCombo;
    UPROPERTY(Transient) TObjectPtr<UCheckBox> VSyncCheckBox;

    UPROPERTY(Transient) TArray<TObjectPtr<UWidget>> LanguageWidgets;
    UPROPERTY(Transient) TObjectPtr<UTextBlock> LanguageDescription;
    UPROPERTY(Transient) TObjectPtr<UButton> PortugueseButton;
    UPROPERTY(Transient) TObjectPtr<UButton> EnglishButton;
    UPROPERTY(Transient) TObjectPtr<UTextBlock> PortugueseButtonText;
    UPROPERTY(Transient) TObjectPtr<UTextBlock> EnglishButtonText;

    ESettingsTab ActiveTab = ESettingsTab::Audio;
    bool bRefreshing = false;
};
