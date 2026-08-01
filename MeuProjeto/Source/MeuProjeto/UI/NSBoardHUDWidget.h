#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "UI/NSBoardScreenLayout.h"
#include "NSBoardHUDWidget.generated.h"

class ANSBoardPlayerController;
class ANSMatchGameState;
class UBorder;
class UCanvasPanel;
class UImage;
class UProgressBar;
class UTextBlock;
class UNSCardWidget;
class UNSDeckOptionWidget;
class UNSUnitVisualWidget;
class UNSFieldVisualWidget;
class ANSBoardUnit;
class ANSBoardField;
class UNSEntityInspectionPanel;
class UNSSynergyPanelWidget;

UCLASS()
class MEUPROJETO_API UNSBoardHUDWidget : public UUserWidget
{
    GENERATED_BODY()

public:
    void Refresh(const FNSBoardScreenLayout& Layout, ANSBoardPlayerController* Controller,
        const ANSMatchGameState* MatchState);
    bool IsVisualTreeReady() const { return RootCanvas != nullptr && ArenaImage != nullptr; }
    bool IsMatchHudFactionPanelRemoved() const;

protected:
    virtual void NativeOnInitialized() override;

private:
    void BuildGameLayer();
    void BuildDeckSelectionLayer();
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
    static FText PhaseText(const ANSMatchGameState* MatchState);

    UPROPERTY(Transient) TObjectPtr<UCanvasPanel> RootCanvas;
    UPROPERTY(Transient) TObjectPtr<UBorder> ScreenBackground;
    UPROPERTY(Transient) TObjectPtr<UCanvasPanel> GameLayer;
    UPROPERTY(Transient) TObjectPtr<UImage> ArenaImage;
    UPROPERTY(Transient) TObjectPtr<UBorder> ArenaFrame;
    UPROPERTY(Transient) TObjectPtr<UBorder> TopBar;
    UPROPERTY(Transient) TObjectPtr<UTextBlock> RoundText;
    UPROPERTY(Transient) TObjectPtr<UTextBlock> PhaseTimerText;
    UPROPERTY(Transient) TObjectPtr<UTextBlock> EconomyText;
    UPROPERTY(Transient) TObjectPtr<UTextBlock> OpponentText;
    UPROPERTY(Transient) TObjectPtr<UBorder> StandingsPanel;
    UPROPERTY(Transient) TObjectPtr<UTextBlock> StandingsTitle;
    UPROPERTY(Transient) TArray<TObjectPtr<UBorder>> StandingRows;
    UPROPERTY(Transient) TArray<TObjectPtr<UTextBlock>> StandingNames;
    UPROPERTY(Transient) TArray<TObjectPtr<UProgressBar>> StandingHealth;
    UPROPERTY(Transient) TObjectPtr<UBorder> HandPanel;
    UPROPERTY(Transient) TObjectPtr<UTextBlock> HandHeader;
    UPROPERTY(Transient) TArray<TObjectPtr<UNSCardWidget>> CardWidgets;
    UPROPERTY(Transient) TObjectPtr<UBorder> DeckPile;
    UPROPERTY(Transient) TObjectPtr<UTextBlock> DeckPileText;
    UPROPERTY(Transient) TObjectPtr<UBorder> ChampionToken;
    UPROPERTY(Transient) TObjectPtr<UTextBlock> ChampionTokenText;
    UPROPERTY(Transient) TObjectPtr<UNSSynergyPanelWidget> SynergyPanel;
    UPROPERTY(Transient) TObjectPtr<UNSEntityInspectionPanel> InspectionPanel;
    UPROPERTY(Transient) TObjectPtr<UBorder> BasePanel;
    UPROPERTY(Transient) TObjectPtr<UImage> BaseImage;
    UPROPERTY(Transient) TObjectPtr<UTextBlock> BaseText;
    UPROPERTY(Transient) TObjectPtr<UTextBlock> InteractionText;
    UPROPERTY(Transient) TObjectPtr<UTextBlock> RoundBanner;
    UPROPERTY(Transient) TArray<TObjectPtr<UBorder>> CellHighlights;
    UPROPERTY(Transient) TObjectPtr<UImage> PlacementPreview;
    UPROPERTY(Transient) TObjectPtr<UBorder> AreaPreview;
    UPROPERTY(Transient) TObjectPtr<UImage> DragGhost;
    UPROPERTY(Transient) TObjectPtr<UTextBlock> DragGhostText;
    TMap<TWeakObjectPtr<ANSBoardUnit>, TObjectPtr<UNSUnitVisualWidget>> UnitPresentations;
    TMap<TWeakObjectPtr<ANSBoardField>, TObjectPtr<UNSFieldVisualWidget>> FieldPresentations;
    UPROPERTY(Transient) TArray<TObjectPtr<UBorder>> EffectLines;
    UPROPERTY(Transient) TArray<TObjectPtr<UBorder>> EffectBursts;
    UPROPERTY(Transient) TArray<TObjectPtr<UTextBlock>> EffectLabels;
    UPROPERTY(Transient) TObjectPtr<UBorder> SpriteArtifactDebugPanel;
    UPROPERTY(Transient) TObjectPtr<UTextBlock> SpriteArtifactDebugText;

    UPROPERTY(Transient) TObjectPtr<UCanvasPanel> DeckSelectionLayer;
    UPROPERTY(Transient) TObjectPtr<UTextBlock> DeckSelectionTitle;
    UPROPERTY(Transient) TObjectPtr<UTextBlock> DeckSelectionSubtitle;
    UPROPERTY(Transient) TObjectPtr<UNSDeckOptionWidget> PharaohOption;
    UPROPERTY(Transient) TObjectPtr<UNSDeckOptionWidget> SteamOption;

    int32 LastBaseLevel = INDEX_NONE;
    float BasePulseRemaining = 0.0f;
    float CurrentViewportScale = 1.0f;
};
