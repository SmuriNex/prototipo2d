#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "NSSynergyPanelWidget.generated.h"

class UNSCombatCoordinatorComponent;
class UNSGameplayV2CoordinatorComponent;
class UBorder;
class UTextBlock;

UCLASS()
class MEUPROJETO_API UNSSynergyPanelWidget : public UUserWidget
{
    GENERATED_BODY()
public:
    void RefreshFrom(const UNSCombatCoordinatorComponent* Coordinator,
        const UNSGameplayV2CoordinatorComponent* GameplayV2Coordinator = nullptr);
    FString GetRenderedText() const;
    int32 GetActiveCount() const { return ActiveCount; }
    FString GetSummaryText() const;
    FString GetRenderedFactionPowerText() const;
    bool HasFactionPowerSection() const
    { return FactionPowerSection && FactionPowerHeading && FactionPowerText; }
protected:
    virtual void NativeOnInitialized() override;
private:
    UPROPERTY(Transient) TObjectPtr<UBorder> Background;
    UPROPERTY(Transient) TObjectPtr<UTextBlock> Title;
    UPROPERTY(Transient) TObjectPtr<UBorder> ActiveBadge;
    UPROPERTY(Transient) TObjectPtr<UTextBlock> ActiveBadgeText;
    UPROPERTY(Transient) TObjectPtr<UTextBlock> Text;
    UPROPERTY(Transient) TObjectPtr<UBorder> FactionPowerSection;
    UPROPERTY(Transient) TObjectPtr<UTextBlock> FactionPowerHeading;
    UPROPERTY(Transient) TObjectPtr<UTextBlock> FactionPowerText;
    UPROPERTY(Transient) TObjectPtr<UTextBlock> Footer;
    int32 ActiveCount = 0;
};
