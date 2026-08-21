#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "UI/NSBoardScreenLayout.h"
#include "NSBaseInfoWidget.generated.h"

class UBorder;
class UCanvasPanel;
class UTextBlock;
class UNSBaseProgressionComponent;
class ANSBoardPlayerState;

/** Dados de apresentação da Base. Nenhum campo desta estrutura altera regras. */
struct MEUPROJETO_API FNSBaseInfoData
{
    FString DisplayName = TEXT("BASE");
    int32 Level = 1;
    int32 SoldierCount = 5;
    float SoldierMultiplier = 1.0f;
    int32 Gold = 0;
    int32 UpgradeCost = INDEX_NONE;
    float CommonWeight = 0.0f;
    float UncommonWeight = 0.0f;
    float RareWeight = 0.0f;
    float EpicWeight = 0.0f;
    FLinearColor Accent = FLinearColor(0.95f, 0.76f, 0.29f, 1.0f);
    bool bVisible = false;
    bool bHovered = false;
    bool bConfirmationPending = false;
    bool bReadOnly = false;
    FString ContextNote;
};

/** Tooltip contextual da Base; não duplica a arte cenográfica da arena. */
UCLASS()
class MEUPROJETO_API UNSBaseInfoWidget : public UUserWidget
{
    GENERATED_BODY()

public:
    void Refresh(const FNSBoardScreenLayout& Layout, const FNSBaseInfoData& Data);
    void RefreshFromComponents(const FNSBoardScreenLayout& Layout,
        const UNSBaseProgressionComponent* Base, const ANSBoardPlayerState* PlayerState,
        FNSBaseInfoData PresentationData);
    FString GetRenderedText() const { return RenderedText; }

protected:
    virtual void NativeOnInitialized() override;
    virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

private:
    void BuildVisualTree();
    void PlaceSelf(const FBox2D& Box);
    FBox2D CalculateTooltipBox(const FNSBoardScreenLayout& Layout) const;

    UPROPERTY(Transient) TObjectPtr<UCanvasPanel> RootCanvas;
    UPROPERTY(Transient) TObjectPtr<UBorder> Background;
    UPROPERTY(Transient) TObjectPtr<UBorder> HeaderBand;
    UPROPERTY(Transient) TObjectPtr<UTextBlock> Title;
    UPROPERTY(Transient) TObjectPtr<UTextBlock> LevelText;
    UPROPERTY(Transient) TObjectPtr<UTextBlock> ForceText;
    UPROPERTY(Transient) TObjectPtr<UTextBlock> RarityText;
    UPROPERTY(Transient) TObjectPtr<UTextBlock> UpgradeText;
    UPROPERTY(Transient) TObjectPtr<UTextBlock> HintText;
    int32 LastLevel = INDEX_NONE;
    float LevelPulseRemaining = 0.0f;
    FString RenderedText;
};
