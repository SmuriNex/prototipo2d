#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Strategy/NSWarSystemsTypes.h"
#include "NSCombatResultWidget.generated.h"

class UNSCardCatalogSubsystem;
class UNSCombatSummaryComponent;
class UBorder;
class UButton;
class UTextBlock;
class UVerticalBox;

DECLARE_MULTICAST_DELEGATE_OneParam(FNSCombatResultExpansionChanged, bool /* bExpanded */);

/**
 * Apresentacao compacta e somente leitura do ultimo combate.
 *
 * O widget nao confirma rodadas, nao reseta o resumo e nao escolhe MVP. A
 * fonte de verdade continua sendo UNSCombatSummaryComponent; esta camada
 * apenas transforma seu snapshot em uma ficha que preserva o tabuleiro visivel.
 */
UCLASS()
class MEUPROJETO_API UNSCombatResultWidget : public UUserWidget
{
    GENERATED_BODY()

public:
    void PresentSummary(const FNSCombatSummary& Summary,
        const UNSCardCatalogSubsystem* Catalog = nullptr);
    void PresentFromComponent(const UNSCombatSummaryComponent* SummaryComponent,
        const UNSCardCatalogSubsystem* Catalog = nullptr);
    void ClearSummary();
    bool HasPresentedSummary() const { return bHasSummary; }

    void SetExpanded(bool bInExpanded);
    bool IsExpanded() const { return bExpanded; }
    FNSCombatResultExpansionChanged& OnExpansionChanged() { return ExpansionChanged; }

    // Texto facultativo, por exemplo "Preparacao em 8s". Ele e recebido da
    // camada de HUD e nao altera o temporizador de MatchGameState.
    void SetFooterHint(const FString& InHint);

    FString GetRenderedTitle() const;
    FString GetRenderedDetails() const;
    FString GetRenderedMetrics() const;

protected:
    virtual void NativeOnInitialized() override;

private:
    UFUNCTION() void HandleDetailButtonClicked();
    void RefreshPresentation();
    void RebuildPerformanceRows();
    FString ResolveCardName(FName CardId, const UNSCardCatalogSubsystem* Catalog) const;

    UPROPERTY(Transient) TObjectPtr<UBorder> Background;
    UPROPERTY(Transient) TObjectPtr<UBorder> Header;
    UPROPERTY(Transient) TObjectPtr<UTextBlock> Title;
    UPROPERTY(Transient) TObjectPtr<UTextBlock> Subtitle;
    UPROPERTY(Transient) TObjectPtr<UBorder> LifeMetric;
    UPROPERTY(Transient) TObjectPtr<UTextBlock> LifeMetricText;
    UPROPERTY(Transient) TObjectPtr<UBorder> DamageMetric;
    UPROPERTY(Transient) TObjectPtr<UTextBlock> DamageMetricText;
    UPROPERTY(Transient) TObjectPtr<UBorder> EliminationMetric;
    UPROPERTY(Transient) TObjectPtr<UTextBlock> EliminationMetricText;
    UPROPERTY(Transient) TObjectPtr<UBorder> RowsBackground;
    UPROPERTY(Transient) TObjectPtr<UVerticalBox> PerformanceRows;
    UPROPERTY(Transient) TObjectPtr<UButton> DetailButton;
    UPROPERTY(Transient) TObjectPtr<UTextBlock> DetailButtonText;
    UPROPERTY(Transient) TObjectPtr<UTextBlock> Footer;

    FNSCombatSummary CurrentSummary;
    TArray<FString> PerformanceNames;
    FString FooterHint;
    bool bHasSummary = false;
    bool bExpanded = false;
    FNSCombatResultExpansionChanged ExpansionChanged;
};
