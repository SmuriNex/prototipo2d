#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Core/NSMatchTypes.h"
#include "Strategy/NSStrategicGameplayTypes.h"
#include "UI/NSBoardScreenLayout.h"
#include "NSWarCouncilWidget.generated.h"

class UBorder;
class UCanvasPanel;
class UTextBlock;
class UNSCouncilRewardCardWidget;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FNSCouncilRewardSelectionConfirmed, int32, OptionIndex);

/**
 * Janela do Conselho V2. Ela apresenta o estado compartilhado replicado e
 * emite somente o OptionIndex que deve ser validado pelo GameMode.
 */
UCLASS()
class MEUPROJETO_API UNSWarCouncilWidget : public UUserWidget
{
    GENERATED_BODY()

public:
    void Refresh(const FNSBoardScreenLayout& Layout, const FNSCouncilPublicState& PublicState,
        const TArray<FNSMatchPlayerData>& Players, float SecondsRemaining);
    void SetStatusMessage(const FString& InMessage);

    UPROPERTY(BlueprintAssignable) FNSCouncilRewardSelectionConfirmed OnRewardConfirmed;

protected:
    virtual void NativeOnInitialized() override;

private:
    UFUNCTION() void HandleRewardArmed(int32 OptionIndex);
    UFUNCTION() void HandleRewardConfirmed(int32 OptionIndex);
    void Place(UWidget* Widget, const FVector2D& Position, const FVector2D& Size) const;
    static const FNSMatchPlayerData* FindPlayer(const TArray<FNSMatchPlayerData>& Players, int32 PlayerIndex);
    static FString PlayerLabel(const FNSMatchPlayerData* Player);
    static bool HasDoctrineSynergy(const FNSCouncilRewardOption& Option,
        const FNSMatchPlayerData* LocalPlayer);

    UPROPERTY(Transient) TObjectPtr<UCanvasPanel> RootCanvas;
    UPROPERTY(Transient) TObjectPtr<UBorder> Backdrop;
    UPROPERTY(Transient) TObjectPtr<UBorder> Modal;
    UPROPERTY(Transient) TObjectPtr<UBorder> PickOrderPanel;
    UPROPERTY(Transient) TObjectPtr<UTextBlock> TitleText;
    UPROPERTY(Transient) TObjectPtr<UTextBlock> SubtitleText;
    UPROPERTY(Transient) TObjectPtr<UTextBlock> TimerText;
    UPROPERTY(Transient) TObjectPtr<UTextBlock> StatusText;
    UPROPERTY(Transient) TObjectPtr<UTextBlock> PickOrderTitle;
    UPROPERTY(Transient) TObjectPtr<UTextBlock> ToastText;
    UPROPERTY(Transient) TArray<TObjectPtr<UBorder>> PickRows;
    UPROPERTY(Transient) TArray<TObjectPtr<UTextBlock>> PickRowTexts;
    UPROPERTY(Transient) TArray<TObjectPtr<UNSCouncilRewardCardWidget>> RewardCards;

    int32 ArmedOptionIndex = INDEX_NONE;
    int32 LastCouncilIndex = INDEX_NONE;
    int32 LastCouncilRound = INDEX_NONE;
    int32 LastPickCount = 0;
    float ToastRemaining = 0.0f;
    FString ToastMessage;
    FString StatusMessage;
};
