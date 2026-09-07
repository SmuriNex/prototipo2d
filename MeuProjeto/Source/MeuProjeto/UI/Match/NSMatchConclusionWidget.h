#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "NSMatchConclusionWidget.generated.h"

class ANSBoardGameMode;
class ANSMatchGameState;
class UBorder;
class UButton;
class UCanvasPanel;
class UTextBlock;

/**
 * Camada de apresentacao para eliminacao, spectator e resultado final.
 * O widget envia somente intents; ranking, estatisticas e permissoes continuam
 * pertencendo ao GameMode/MatchGameState.
 */
UCLASS()
class MEUPROJETO_API UNSMatchConclusionWidget : public UUserWidget
{
    GENERATED_BODY()

public:
    void Refresh(ANSBoardGameMode* GameMode, const ANSMatchGameState* MatchState);

    bool IsEliminationChoiceVisible() const;
    bool IsSpectatorBarVisible() const;
    bool IsFinalResultVisible() const;
    bool IsResultContentReady() const;
    FString GetRenderedResultText() const;

    bool TriggerSpectateForAutomation();
    bool TriggerExitForAutomation();
    bool TriggerReplayForAutomation();
    bool TriggerMenuForAutomation();

protected:
    virtual void NativeOnInitialized() override;

private:
    void BuildInterface();
    void HideAll();
    void ShowEliminationChoice(const ANSMatchGameState* MatchState);
    void ShowSpectatorBar(const ANSMatchGameState* MatchState);
    void ShowFinalResult(const ANSMatchGameState* MatchState);
    static FString FormatFaction(FName FactionId);
    static FString FormatDuration(float Seconds);

    UFUNCTION() void HandleSpectate();
    UFUNCTION() void HandleExit();
    UFUNCTION() void HandlePreviousArena();
    UFUNCTION() void HandleNextArena();
    UFUNCTION() void HandleReturnToMenu();
    UFUNCTION() void HandlePlayAgain();

    UPROPERTY(Transient) TObjectPtr<UCanvasPanel> RootCanvas;
    UPROPERTY(Transient) TObjectPtr<UBorder> FullscreenBackdrop;
    UPROPERTY(Transient) TObjectPtr<UBorder> ModalPanel;
    UPROPERTY(Transient) TObjectPtr<UTextBlock> TitleText;
    UPROPERTY(Transient) TObjectPtr<UTextBlock> SubtitleText;
    UPROPERTY(Transient) TObjectPtr<UTextBlock> RankingText;
    UPROPERTY(Transient) TObjectPtr<UTextBlock> StatisticsText;
    UPROPERTY(Transient) TObjectPtr<UTextBlock> HistoryText;

    UPROPERTY(Transient) TObjectPtr<UButton> SpectateButton;
    UPROPERTY(Transient) TObjectPtr<UTextBlock> SpectateButtonText;
    UPROPERTY(Transient) TObjectPtr<UButton> ExitButton;
    UPROPERTY(Transient) TObjectPtr<UTextBlock> ExitButtonText;
    UPROPERTY(Transient) TObjectPtr<UButton> MenuButton;
    UPROPERTY(Transient) TObjectPtr<UTextBlock> MenuButtonText;
    UPROPERTY(Transient) TObjectPtr<UButton> ReplayButton;
    UPROPERTY(Transient) TObjectPtr<UTextBlock> ReplayButtonText;

    UPROPERTY(Transient) TObjectPtr<UBorder> SpectatorBar;
    UPROPERTY(Transient) TObjectPtr<UTextBlock> SpectatorText;
    UPROPERTY(Transient) TObjectPtr<UButton> PreviousButton;
    UPROPERTY(Transient) TObjectPtr<UTextBlock> PreviousButtonText;
    UPROPERTY(Transient) TObjectPtr<UButton> NextButton;
    UPROPERTY(Transient) TObjectPtr<UTextBlock> NextButtonText;
    UPROPERTY(Transient) TObjectPtr<UButton> SpectatorExitButton;
    UPROPERTY(Transient) TObjectPtr<UTextBlock> SpectatorExitButtonText;

    TWeakObjectPtr<ANSBoardGameMode> CurrentGameMode;
};
