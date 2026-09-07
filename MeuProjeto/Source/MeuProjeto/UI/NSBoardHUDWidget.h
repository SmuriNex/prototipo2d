#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "UI/NSBoardScreenLayout.h"
#include "NSBoardHUDWidget.generated.h"

class ANSBoardPlayerController;
class ANSMatchGameState;
class UBorder;
class UButton;
class UCanvasPanel;
class UImage;
class USizeBox;
class UProgressBar;
class UTextBlock;
class UNSCardWidget;
class UNSDeckOptionWidget;
class UNSUnitVisualWidget;
class ANSBoardUnit;
class UNSEntityInspectionPanel;
class UNSSynergyPanelWidget;
class UNSDoctrineRouletteWidget;
class UNSWarCouncilWidget;
class UNSCombatResultWidget;
class UNSMatchTopBarWidget;
class UNSStandingsWidget;
class UNSBaseInfoWidget;
class UNSMatchConclusionWidget;

UCLASS()
class MEUPROJETO_API UNSBoardHUDWidget : public UUserWidget
{
    GENERATED_BODY()

public:
    void Refresh(const FNSBoardScreenLayout& Layout, ANSBoardPlayerController* Controller,
        const ANSMatchGameState* MatchState);
    bool IsVisualTreeReady() const { return RootCanvas != nullptr && ArenaImage != nullptr; }
    bool IsMatchHudFactionPanelRemoved() const;
    bool IsRichInspectionVisible() const;
    bool IsFullscreenArenaOverlayActive() const { return bFullscreenArenaOverlayActive; }
    bool IsWorldBackdropHiddenForTest() const;
    bool HasPhase2OverlayWidgetsForTest() const;
    // Compatibilidade com testes/UI antigos: especializacoes NV3 nao possuem
    // mais painel ou estado interativo.
    bool IsSpecializationChoiceVisible() const { return false; }
    void PrepareCouncilTargetPreviewForTest(FName DirectiveId)
    { PendingCouncilDirectiveId = DirectiveId; }
    UNSMatchConclusionWidget* GetMatchConclusionWidgetForTest() const
        { return MatchConclusionWidget; }

protected:
    virtual void NativeOnInitialized() override;
    virtual void NativeConstruct() override;

private:
    void BuildGameLayer();
    void BuildDeckSelectionLayer();
    void EnsureDeckOptionWidgets(int32 RequiredCount);
    void RefreshDeckSelection(const FNSBoardScreenLayout& Layout,
        ANSBoardPlayerController* Controller);
    void RefreshTopBar(const FNSBoardScreenLayout& Layout,
        ANSBoardPlayerController* Controller, const ANSMatchGameState* MatchState);
    void RefreshStandings(const FNSBoardScreenLayout& Layout, const ANSMatchGameState* MatchState);
    void RefreshHand(const FNSBoardScreenLayout& Layout, ANSBoardPlayerController* Controller);
    void RefreshBase(const FNSBoardScreenLayout& Layout, ANSBoardPlayerController* Controller);
    void RefreshInteraction(const FNSBoardScreenLayout& Layout,
        ANSBoardPlayerController* Controller);
    void RefreshWorldPresentations(const FNSBoardScreenLayout& Layout);
    void RefreshInformationRail(const FNSBoardScreenLayout& Layout,
        ANSBoardPlayerController* Controller);
    void RefreshVisualEffects(const FNSBoardScreenLayout& Layout);
    void RefreshSpriteArtifactDebug(const FNSBoardScreenLayout& Layout,
        ANSBoardPlayerController* Controller);
    FVector2D ResolveBoardScreenPosition(const FNSBoardScreenLayout& Layout,
        const FVector2D& BoardPosition) const;
    FBox2D ResolveBoardCellBox(const FNSBoardScreenLayout& Layout,
        int32 Row, int32 Column) const;
    void RefreshStrategicOverlay(const FNSBoardScreenLayout& Layout,
        ANSBoardPlayerController* Controller, const ANSMatchGameState* MatchState);
    void RefreshExtractedStrategyWidgets(const FNSBoardScreenLayout& Layout,
        ANSBoardPlayerController* Controller, const ANSMatchGameState* MatchState);
    bool RefreshArsenalChoiceOverlay(const FNSBoardScreenLayout& Layout,
        ANSBoardPlayerController* Controller, const ANSMatchGameState* MatchState);
    void HandleStrategicChoice(int32 Index);
    UFUNCTION() void HandleOfferRefreshClicked();
    UFUNCTION() void HandleDoctrineConfirmed(FName DoctrineId);
    UFUNCTION() void HandleCouncilRewardConfirmed(int32 OptionIndex);
    UFUNCTION() void OnStrategicChoice0();
    UFUNCTION() void OnStrategicChoice1();
    UFUNCTION() void OnStrategicChoice2();
    UFUNCTION() void OnStrategicChoice3();
    UFUNCTION() void OnStrategicChoice4();
    UFUNCTION() void OnStrategicChoice5();
    UFUNCTION() void OnStrategicChoice6();
    UFUNCTION() void OnStrategicChoice7();
    static FText PhaseText(const ANSMatchGameState* MatchState);

    UPROPERTY(Transient) TObjectPtr<UCanvasPanel> RootCanvas;
    UPROPERTY(Transient) TObjectPtr<UBorder> ScreenBackground;
    UPROPERTY(Transient) TObjectPtr<UCanvasPanel> GameLayer;
    UPROPERTY(Transient) TObjectPtr<UImage> ArenaImage;
    UPROPERTY(Transient) TObjectPtr<UBorder> ArenaFrame;
    UPROPERTY(Transient) TObjectPtr<UBorder> TopBar;
    UPROPERTY(Transient) TObjectPtr<UBorder> RoundStatusBlock;
    UPROPERTY(Transient) TObjectPtr<UBorder> PhaseStatusBlock;
    UPROPERTY(Transient) TObjectPtr<UBorder> EconomyStatusBlock;
    UPROPERTY(Transient) TObjectPtr<UBorder> OpponentStatusBlock;
    UPROPERTY(Transient) TObjectPtr<UTextBlock> RoundText;
    UPROPERTY(Transient) TObjectPtr<UTextBlock> PhaseTimerText;
    UPROPERTY(Transient) TObjectPtr<UTextBlock> EconomyText;
    UPROPERTY(Transient) TObjectPtr<UTextBlock> OpponentText;
    UPROPERTY(Transient) TObjectPtr<UBorder> StandingsPanel;
    UPROPERTY(Transient) TObjectPtr<UTextBlock> StandingsTitle;
    UPROPERTY(Transient) TArray<TObjectPtr<UBorder>> StandingRows;
    UPROPERTY(Transient) TArray<TObjectPtr<UBorder>> StandingSigils;
    UPROPERTY(Transient) TArray<TObjectPtr<UTextBlock>> StandingSigilLabels;
    UPROPERTY(Transient) TArray<TObjectPtr<UTextBlock>> StandingNames;
    UPROPERTY(Transient) TArray<TObjectPtr<UTextBlock>> StandingHealthValues;
    UPROPERTY(Transient) TArray<TObjectPtr<UTextBlock>> StandingStates;
    UPROPERTY(Transient) TArray<TObjectPtr<UProgressBar>> StandingHealth;
    UPROPERTY(Transient) TObjectPtr<UBorder> HandPanel;
    UPROPERTY(Transient) TObjectPtr<UTextBlock> HandHeader;
    UPROPERTY(Transient) TObjectPtr<UButton> OfferRefreshButton;
    UPROPERTY(Transient) TObjectPtr<UTextBlock> OfferRefreshText;
    UPROPERTY(Transient) TArray<TObjectPtr<UNSCardWidget>> CardWidgets;
    UPROPERTY(Transient) TObjectPtr<UBorder> DeckPile;
    UPROPERTY(Transient) TObjectPtr<UTextBlock> DeckPileText;
    UPROPERTY(Transient) TObjectPtr<UNSSynergyPanelWidget> SynergyPanel;
    UPROPERTY(Transient) TObjectPtr<UNSEntityInspectionPanel> InspectionPanel;
    // Componentes de apresentacao extraidos: recebem apenas snapshots e
    // devolvem intents. Nenhum deles possui autoridade de regra/RNG.
    UPROPERTY(Transient) TObjectPtr<UNSMatchTopBarWidget> MatchTopBarWidget;
    UPROPERTY(Transient) TObjectPtr<UNSStandingsWidget> StandingsWidget;
    UPROPERTY(Transient) TObjectPtr<UNSBaseInfoWidget> BaseInfoWidget;
    UPROPERTY(Transient) TObjectPtr<UNSDoctrineRouletteWidget> DoctrineRouletteWidget;
    UPROPERTY(Transient) TObjectPtr<UNSWarCouncilWidget> WarCouncilWidget;
    UPROPERTY(Transient) TObjectPtr<UNSCombatResultWidget> CombatResultWidget;
    UPROPERTY(Transient) TObjectPtr<UNSMatchConclusionWidget> MatchConclusionWidget;
    UPROPERTY(Transient) TObjectPtr<UBorder> BasePanel;
    UPROPERTY(Transient) TObjectPtr<UImage> BaseImage;
    UPROPERTY(Transient) TObjectPtr<UTextBlock> BaseText;
    UPROPERTY(Transient) TObjectPtr<UTextBlock> InteractionText;
    UPROPERTY(Transient) TObjectPtr<UBorder> RoundBannerPanel;
    UPROPERTY(Transient) TObjectPtr<UTextBlock> RoundBanner;
    UPROPERTY(Transient) TObjectPtr<UBorder> FractureLegendPanel;
    UPROPERTY(Transient) TObjectPtr<UTextBlock> FractureLegendText;
    UPROPERTY(Transient) TArray<TObjectPtr<UBorder>> CellHighlights;
    UPROPERTY(Transient) TObjectPtr<UImage> PlacementPreview;
    UPROPERTY(Transient) TObjectPtr<UBorder> AreaPreview;
    UPROPERTY(Transient) TObjectPtr<UImage> DragGhost;
    UPROPERTY(Transient) TObjectPtr<UTextBlock> DragGhostText;
    TMap<TWeakObjectPtr<ANSBoardUnit>, TObjectPtr<UNSUnitVisualWidget>> UnitPresentations;
    UPROPERTY(Transient) TArray<TObjectPtr<UBorder>> EffectLines;
    UPROPERTY(Transient) TArray<TObjectPtr<UBorder>> EffectBursts;
    UPROPERTY(Transient) TArray<TObjectPtr<UTextBlock>> EffectLabels;
    UPROPERTY(Transient) TObjectPtr<UBorder> SpriteArtifactDebugPanel;
    UPROPERTY(Transient) TObjectPtr<UTextBlock> SpriteArtifactDebugText;
    UPROPERTY(Transient) TObjectPtr<UBorder> StrategicBackdrop;
    // Painel interno do Conselho. O Backdrop cobre a viewport e intercepta os
    // cliques; este painel concentra o conteudo estrategico sem apagar a
    // leitura visual do tabuleiro por completo.
    UPROPERTY(Transient) TObjectPtr<UBorder> StrategicModalPanel;
    UPROPERTY(Transient) TObjectPtr<UTextBlock> StrategicTitle;
    UPROPERTY(Transient) TObjectPtr<UTextBlock> StrategicSubtitle;
    UPROPERTY(Transient) TArray<TObjectPtr<UButton>> StrategicButtons;
    UPROPERTY(Transient) TArray<TObjectPtr<UTextBlock>> StrategicButtonTexts;
    UPROPERTY(Transient) TArray<TObjectPtr<USizeBox>> StrategicIconSizes;
    UPROPERTY(Transient) TArray<TObjectPtr<UBorder>> StrategicIconFrames;
    UPROPERTY(Transient) TArray<TObjectPtr<UImage>> StrategicIcons;
    UPROPERTY(Transient) TArray<TObjectPtr<UTextBlock>> StrategicIconLabels;

    UPROPERTY(Transient) TObjectPtr<UCanvasPanel> DeckSelectionLayer;
    UPROPERTY(Transient) TObjectPtr<UTextBlock> DeckSelectionTitle;
    UPROPERTY(Transient) TObjectPtr<UTextBlock> DeckSelectionSubtitle;
    // Criados sob demanda a partir do catalogo. A selecao deixa de assumir
    // que so existem Farao e Vapor.
    UPROPERTY(Transient) TArray<TObjectPtr<UNSDeckOptionWidget>> DeckOptions;

    int32 LastBaseLevel = INDEX_NONE;
    float BasePulseRemaining = 0.0f;
    float CurrentViewportScale = 1.0f;
    TWeakObjectPtr<ANSBoardPlayerController> CurrentController;
    int32 DisplayedCombatSummaryRound = INDEX_NONE;
    FName LoggedDoctrineCategoryId = NAME_None;
    int32 LoggedCouncilIndex = INDEX_NONE;
    bool bCombatSummaryExpanded = false;
    bool bFullscreenArenaOverlayActive = false;
    // Escolha local temporaria: a diretiva so e enviada ao GameMode depois
    // que um alvo valido for clicado. A fonte de verdade continua sendo o
    // UNSWarCouncilComponent no GameMode.
    FName PendingCouncilDirectiveId = NAME_None;
    TArray<FGuid> PendingCouncilTargets;
    FString CouncilStatusMessage;
    FString OfferRefreshStatusMessage;
    // Mantido somente como rota de compatibilidade para os widgets estrategicos
    // de versoes anteriores; a apresentacao ativa fica nos widgets extraidos.
    bool bUseLegacyStrategicPresentation = false;
};
