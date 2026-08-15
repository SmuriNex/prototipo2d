#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "NSMainMenuWidget.generated.h"

class UBorder;
class UButton;
class UCanvasPanel;
class UTextBlock;

UCLASS()
class MEUPROJETO_API UNSMainMenuWidget : public UUserWidget
{
    GENERATED_BODY()

public:
    bool IsProductMenuReady() const;
    int32 GetPrimaryActionCount() const { return MenuButtons.Num(); }
    bool TriggerPlayForAutomation();

protected:
    virtual void NativeOnInitialized() override;

private:
    void ShowInformation(const FText& Heading, const FText& Body);
    UFUNCTION() void HandlePlay();
    UFUNCTION() void HandleTutorial();
    UFUNCTION() void HandleStatistics();
    UFUNCTION() void HandleSettings();
    UFUNCTION() void HandleCredits();
    UFUNCTION() void HandleExit();

    UPROPERTY(Transient) TObjectPtr<UCanvasPanel> RootCanvas;
    UPROPERTY(Transient) TObjectPtr<UTextBlock> TitleText;
    UPROPERTY(Transient) TObjectPtr<UTextBlock> PageHeading;
    UPROPERTY(Transient) TObjectPtr<UTextBlock> PageBody;
    UPROPERTY(Transient) TArray<TObjectPtr<UButton>> MenuButtons;
};
