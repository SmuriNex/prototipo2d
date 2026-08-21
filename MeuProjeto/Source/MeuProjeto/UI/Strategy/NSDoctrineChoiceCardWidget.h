#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Strategy/NSStrategicGameplayTypes.h"
#include "NSDoctrineChoiceCardWidget.generated.h"

class UBorder;
class UButton;
class UTextBlock;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FNSDoctrineChoiceArmed, FName, DoctrineId);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FNSDoctrineChoiceConfirmed, FName, DoctrineId);

/**
 * Carta puramente visual para uma das duas variantes ja escolhidas pelo
 * backend de Doutrina. O primeiro clique confirma a intencao visualmente; o
 * segundo delega a decisao ao HUD, que por sua vez usa o GameMode autoritativo.
 */
UCLASS()
class MEUPROJETO_API UNSDoctrineChoiceCardWidget : public UUserWidget
{
    GENERATED_BODY()

public:
    void Configure(const FNSDoctrineDefinition* Definition, bool bSelectable,
        bool bArmed, float PixelScale);
    void SetArmed(bool bInArmed);
    FName GetDoctrineId() const { return DoctrineId; }
    bool IsArmed() const { return bIsArmed; }

    UPROPERTY(BlueprintAssignable) FNSDoctrineChoiceArmed OnArmed;
    UPROPERTY(BlueprintAssignable) FNSDoctrineChoiceConfirmed OnConfirmed;

protected:
    virtual void NativeOnInitialized() override;

private:
    UFUNCTION() void HandleClicked();
    static FString DurationLabel(ENSStrategicEffectDuration Duration);

    UPROPERTY(Transient) TObjectPtr<UButton> ActionButton;
    UPROPERTY(Transient) TObjectPtr<UBorder> Frame;
    UPROPERTY(Transient) TObjectPtr<UBorder> CategoryBadge;
    UPROPERTY(Transient) TObjectPtr<UTextBlock> CategoryText;
    UPROPERTY(Transient) TObjectPtr<UTextBlock> NameText;
    UPROPERTY(Transient) TObjectPtr<UTextBlock> DescriptionText;
    UPROPERTY(Transient) TObjectPtr<UTextBlock> DurationText;
    UPROPERTY(Transient) TObjectPtr<UTextBlock> ActionText;
    FName DoctrineId = NAME_None;
    FName CategoryId = NAME_None;
    bool bIsSelectable = false;
    bool bIsArmed = false;
};
