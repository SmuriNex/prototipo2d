#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Strategy/NSStrategicGameplayTypes.h"
#include "NSCouncilRewardCardWidget.generated.h"

class UBorder;
class UButton;
class UTextBlock;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FNSCouncilRewardArmed, int32, OptionIndex);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FNSCouncilRewardConfirmed, int32, OptionIndex);

/** A carta visual de uma recompensa do pool compartilhado do Conselho V2. */
UCLASS()
class MEUPROJETO_API UNSCouncilRewardCardWidget : public UUserWidget
{
    GENERATED_BODY()

public:
    void Configure(const FNSCouncilRewardOption* Option, bool bSelectable, bool bArmed,
        bool bSynergizes, const FString& ChosenByLabel, float PixelScale);
    int32 GetOptionIndex() const { return OptionIndex; }

    UPROPERTY(BlueprintAssignable) FNSCouncilRewardArmed OnArmed;
    UPROPERTY(BlueprintAssignable) FNSCouncilRewardConfirmed OnConfirmed;

protected:
    virtual void NativeOnInitialized() override;

private:
    UFUNCTION() void HandleClicked();

    UPROPERTY(Transient) TObjectPtr<UButton> ActionButton;
    UPROPERTY(Transient) TObjectPtr<UBorder> Frame;
    UPROPERTY(Transient) TObjectPtr<UBorder> CategoryBadge;
    UPROPERTY(Transient) TObjectPtr<UBorder> SynergyBadge;
    UPROPERTY(Transient) TObjectPtr<UTextBlock> CategoryText;
    UPROPERTY(Transient) TObjectPtr<UTextBlock> NameText;
    UPROPERTY(Transient) TObjectPtr<UTextBlock> DescriptionText;
    UPROPERTY(Transient) TObjectPtr<UTextBlock> SynergyText;
    UPROPERTY(Transient) TObjectPtr<UTextBlock> StateText;
    int32 OptionIndex = INDEX_NONE;
    bool bIsSelectable = false;
    bool bIsArmed = false;
};
