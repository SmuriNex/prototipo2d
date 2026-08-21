#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Strategy/NSStrategicGameplayTypes.h"
#include "UI/NSBoardScreenLayout.h"
#include "NSDoctrineRouletteWidget.generated.h"

class UBorder;
class UCanvasPanel;
class UTextBlock;
class UNSDoctrineChoiceCardWidget;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FNSDoctrineSelectionConfirmed, FName, DoctrineId);

/**
 * Apresentacao da Doutrina: a roleta e uma animacao de revelacao do resultado
 * que ja existe no UNSDoctrineComponent. Ela nao sorteia, nao persiste e nao
 * resolve escolhas por conta propria.
 */
UCLASS()
class MEUPROJETO_API UNSDoctrineRouletteWidget : public UUserWidget
{
    GENERATED_BODY()

public:
    void Refresh(const FNSBoardScreenLayout& Layout, const FNSDoctrinePlayerState& PlayerState,
        const TArray<FNSDoctrineDefinition>& Options, float SecondsRemaining, bool bCanChoose);
    void SetStatusMessage(const FString& InMessage);
    bool IsRevealed() const { return RevealElapsed >= RevealDuration; }

    UPROPERTY(BlueprintAssignable) FNSDoctrineSelectionConfirmed OnDoctrineConfirmed;

protected:
    virtual void NativeOnInitialized() override;

private:
    UFUNCTION() void HandleChoiceArmed(FName DoctrineId);
    UFUNCTION() void HandleChoiceConfirmed(FName DoctrineId);
    static int32 FindCategoryIndex(FName CategoryId);
    void Place(UWidget* Widget, const FVector2D& Position, const FVector2D& Size) const;

    UPROPERTY(Transient) TObjectPtr<UCanvasPanel> RootCanvas;
    UPROPERTY(Transient) TObjectPtr<UBorder> Backdrop;
    UPROPERTY(Transient) TObjectPtr<UBorder> Modal;
    UPROPERTY(Transient) TObjectPtr<UCanvasPanel> WheelGroup;
    UPROPERTY(Transient) TObjectPtr<UBorder> WheelCenter;
    UPROPERTY(Transient) TObjectPtr<UTextBlock> WheelCenterText;
    UPROPERTY(Transient) TObjectPtr<UTextBlock> PointerText;
    UPROPERTY(Transient) TObjectPtr<UTextBlock> TitleText;
    UPROPERTY(Transient) TObjectPtr<UTextBlock> InstructionText;
    UPROPERTY(Transient) TObjectPtr<UTextBlock> TimerText;
    UPROPERTY(Transient) TObjectPtr<UTextBlock> StatusText;
    UPROPERTY(Transient) TArray<TObjectPtr<UBorder>> SliceFrames;
    UPROPERTY(Transient) TArray<TObjectPtr<UTextBlock>> SliceLabels;
    UPROPERTY(Transient) TArray<TObjectPtr<UNSDoctrineChoiceCardWidget>> ChoiceCards;

    FName RevealedCategoryId = NAME_None;
    FName ArmedDoctrineId = NAME_None;
    FString StatusMessage;
    float RevealElapsed = 0.0f;
    static constexpr float RevealDuration = 2.35f;
};
