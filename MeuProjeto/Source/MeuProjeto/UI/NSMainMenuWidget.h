#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "NSMainMenuWidget.generated.h"

class UBorder;
class UButton;
class UCanvasPanel;
class UTextBlock;
class UNSSettingsWidget;

UCLASS()
class MEUPROJETO_API UNSMainMenuWidget : public UUserWidget
{
    GENERATED_BODY()

public:
    bool IsProductMenuReady() const;
    int32 GetPrimaryActionCount() const { return MenuButtons.Num(); }
    bool TriggerPlayForAutomation();
    bool TriggerSettingsForAutomation(FName InitialTab = TEXT("Graphics"));
    bool IsSettingsVisibleForAutomation() const;

protected:
    virtual void NativeOnInitialized() override;

private:
    void ShowInformation(const FText& Heading, const FText& Body);
    void RefreshLocalizedMenu();
    UFUNCTION() void HandleCampaign();
    UFUNCTION() void HandleMultiplayer();
    UFUNCTION() void HandlePlay();
    UFUNCTION() void HandleSettings();
    UFUNCTION() void HandleSettingsClosed();
    UFUNCTION() void HandleExit();

    UPROPERTY(Transient) TObjectPtr<UCanvasPanel> RootCanvas;
    UPROPERTY(Transient) TObjectPtr<UTextBlock> TitleText;
    UPROPERTY(Transient) TObjectPtr<UTextBlock> PageHeading;
    UPROPERTY(Transient) TObjectPtr<UTextBlock> PageBody;
    UPROPERTY(Transient) TArray<TObjectPtr<UButton>> MenuButtons;
    UPROPERTY(Transient) TArray<TObjectPtr<UTextBlock>> MenuButtonTexts;
    UPROPERTY(Transient) TObjectPtr<UButton> PlayLocalButton;
    UPROPERTY(Transient) TObjectPtr<UTextBlock> PlayLocalButtonText;
    UPROPERTY(Transient) TObjectPtr<UNSSettingsWidget> SettingsWidget;
};
