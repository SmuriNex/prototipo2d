#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Cards/NSCardTypes.h"
#include "NSCardWidget.generated.h"

class UBorder;
class UCanvasPanel;
class UImage;
class UTextBlock;
class UScaleBox;
class UNSVisualCatalogSubsystem;

UCLASS()
class MEUPROJETO_API UNSCardWidget : public UUserWidget
{
    GENERATED_BODY()

public:
    void Configure(const FNSCardInstance* Card, const FNSCardDefinition* Definition,
        ENSDeckTheme Theme, const UNSVisualCatalogSubsystem* VisualCatalog,
        bool bHovered, bool bDragged, bool bMergePossible);

protected:
    virtual void NativeOnInitialized() override;

private:
    static FLinearColor TypeColor(ENSCardType Type, ENSDeckTheme Theme);
    static FText TypeLabel(ENSCardType Type);
    static FText SupportGlyph(ENSCardAbility Ability);
    static FText RarityLabel(ENSCardRarity Rarity);
    static FLinearColor RarityColor(ENSCardRarity Rarity);
    static FString SynergyHint(ENSCardAbility Ability);

    UPROPERTY(Transient) TObjectPtr<UCanvasPanel> RootCanvas;
    UPROPERTY(Transient) TObjectPtr<UScaleBox> RootScaleBox;
    UPROPERTY(Transient) TObjectPtr<UBorder> OuterFrame;
    UPROPERTY(Transient) TObjectPtr<UBorder> InnerFrame;
    UPROPERTY(Transient) TObjectPtr<UImage> Portrait;
    UPROPERTY(Transient) TObjectPtr<UTextBlock> FallbackGlyph;
    UPROPERTY(Transient) TObjectPtr<UTextBlock> NameText;
    UPROPERTY(Transient) TObjectPtr<UTextBlock> TypeText;
    // A evolução precisa ser lida antes mesmo de abrir os detalhes da carta.
    // Estes elementos são geométricos para não introduzir uma segunda linguagem
    // de ilustração no protótipo: selo + cinco pips para NV 1 até NV 5.
    UPROPERTY(Transient) TObjectPtr<UBorder> LevelBadgeOuter;
    UPROPERTY(Transient) TObjectPtr<UBorder> LevelBadgeFill;
    UPROPERTY(Transient) TObjectPtr<UTextBlock> LevelText;
    UPROPERTY(Transient) TArray<TObjectPtr<UBorder>> LevelPips;
    UPROPERTY(Transient) TObjectPtr<UTextBlock> CostText;
    UPROPERTY(Transient) TObjectPtr<UTextBlock> DescriptionText;
    UPROPERTY(Transient) TObjectPtr<UTextBlock> MergeText;
};
