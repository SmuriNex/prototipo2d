#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "UI/NSBoardScreenLayout.h"
#include "NSStandingsWidget.generated.h"

class UBorder;
class UCanvasPanel;
class UProgressBar;
class UTextBlock;
class ANSMatchGameState;

/**
 * Trilha compacta dos oito jogadores. Recebe somente o estado público já
 * replicado; o HUD pode opcionalmente informar quem está sendo observado.
 */
UCLASS()
class MEUPROJETO_API UNSStandingsWidget : public UUserWidget
{
    GENERATED_BODY()

public:
    void Refresh(const FNSBoardScreenLayout& Layout, const ANSMatchGameState* MatchState,
        int32 ObservedPlayerIndex = INDEX_NONE);
    int32 GetRenderedAliveCount() const { return RenderedAliveCount; }

protected:
    virtual void NativeOnInitialized() override;
    virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

private:
    void BuildVisualTree();
    void PlaceSelf(const FBox2D& Box);
    void SetRowStyle(int32 Row, const FLinearColor& Fill, const FLinearColor& Border);
    void SetRowVisibility(int32 Row, ESlateVisibility RowVisibility);

    UPROPERTY(Transient) TObjectPtr<UCanvasPanel> RootCanvas;
    UPROPERTY(Transient) TObjectPtr<UBorder> Background;
    UPROPERTY(Transient) TObjectPtr<UTextBlock> Title;
    UPROPERTY(Transient) TArray<TObjectPtr<UBorder>> Rows;
    UPROPERTY(Transient) TArray<TObjectPtr<UBorder>> Portraits;
    UPROPERTY(Transient) TArray<TObjectPtr<UTextBlock>> PositionTexts;
    UPROPERTY(Transient) TArray<TObjectPtr<UTextBlock>> PortraitTexts;
    UPROPERTY(Transient) TArray<TObjectPtr<UTextBlock>> NameTexts;
    UPROPERTY(Transient) TArray<TObjectPtr<UTextBlock>> StateTexts;
    UPROPERTY(Transient) TArray<TObjectPtr<UTextBlock>> HealthTexts;
    UPROPERTY(Transient) TArray<TObjectPtr<UProgressBar>> HealthBars;
    UPROPERTY(Transient) TArray<TObjectPtr<UBorder>> DoctrineBadges;
    UPROPERTY(Transient) TArray<TObjectPtr<UTextBlock>> DoctrineTexts;
    TMap<int32, int32> LastHealthByPlayer;
    TMap<int32, float> PulseByPlayer;
    TArray<int32> PlayerAtVisualRow;
    int32 RenderedAliveCount = 0;
};
