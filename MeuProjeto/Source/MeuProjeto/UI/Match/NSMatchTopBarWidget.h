#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Core/NSMatchTypes.h"
#include "UI/NSBoardScreenLayout.h"
#include "NSMatchTopBarWidget.generated.h"

class UBorder;
class UCanvasPanel;
class UProgressBar;
class UTextBlock;
class ANSBoardPlayerController;
class ANSMatchGameState;

/** Snapshot visual sem autoridade; útil para testes e telas observadas. */
struct MEUPROJETO_API FNSMatchTopBarData
{
    int32 Round = 1;
    int32 AlivePlayers = 8;
    int32 Gold = 0;
    int32 Life = 100;
    ENSMatchPhase Phase = ENSMatchPhase::Preparation;
    float RemainingSeconds = 0.0f;
    bool bOpponentRevealed = false;
    bool bOpponentGhost = false;
    FString OpponentName;
};

/** HUD persistente da partida: rodada, fase, vida, ouro e próximo confronto. */
UCLASS()
class MEUPROJETO_API UNSMatchTopBarWidget : public UUserWidget
{
    GENERATED_BODY()

public:
    void Refresh(const FNSBoardScreenLayout& Layout, const ANSBoardPlayerController* Controller,
        const ANSMatchGameState* MatchState);
    void RefreshFromData(const FNSBoardScreenLayout& Layout, const FNSMatchTopBarData& Data);
    FString GetRenderedSummary() const;

protected:
    virtual void NativeOnInitialized() override;
    virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

private:
    void BuildVisualTree();
    void PlaceSelf(const FBox2D& Box);
    void PlaceChildren(const FVector2D& Size, float PixelScale);
    void SetBlockAppearance(UBorder* Block, const FLinearColor& Fill,
        const FLinearColor& Border) const;

    UPROPERTY(Transient) TObjectPtr<UCanvasPanel> RootCanvas;
    UPROPERTY(Transient) TObjectPtr<UBorder> Background;
    UPROPERTY(Transient) TObjectPtr<UBorder> RoundBlock;
    UPROPERTY(Transient) TObjectPtr<UBorder> PhaseBlock;
    UPROPERTY(Transient) TObjectPtr<UBorder> LifeBlock;
    UPROPERTY(Transient) TObjectPtr<UBorder> GoldBlock;
    UPROPERTY(Transient) TObjectPtr<UBorder> OpponentBlock;
    UPROPERTY(Transient) TObjectPtr<UTextBlock> RoundLabel;
    UPROPERTY(Transient) TObjectPtr<UTextBlock> RoundValue;
    UPROPERTY(Transient) TObjectPtr<UTextBlock> AliveLabel;
    UPROPERTY(Transient) TObjectPtr<UTextBlock> AliveValue;
    UPROPERTY(Transient) TObjectPtr<UTextBlock> PhaseLabel;
    UPROPERTY(Transient) TObjectPtr<UTextBlock> PhaseTimer;
    UPROPERTY(Transient) TObjectPtr<UTextBlock> LifeLabel;
    UPROPERTY(Transient) TObjectPtr<UTextBlock> LifeValue;
    UPROPERTY(Transient) TObjectPtr<UProgressBar> LifeBar;
    UPROPERTY(Transient) TObjectPtr<UTextBlock> GoldLabel;
    UPROPERTY(Transient) TObjectPtr<UTextBlock> GoldValue;
    UPROPERTY(Transient) TObjectPtr<UTextBlock> OpponentLabel;
    UPROPERTY(Transient) TObjectPtr<UTextBlock> OpponentValue;

    int32 LastGold = INDEX_NONE;
    int32 LastLife = INDEX_NONE;
    float GoldPulseRemaining = 0.0f;
    float LifePulseRemaining = 0.0f;
    bool bUrgentTimer = false;
    FString RenderedSummary;
};
