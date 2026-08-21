#include "UI/Combat/NSCombatResultWidget.h"

#include "Blueprint/WidgetTree.h"
#include "Cards/NSCardCatalogSubsystem.h"
#include "Combat/NSCombatSummaryComponent.h"
#include "Components/Border.h"
#include "Components/Button.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Styling/CoreStyle.h"
#include "Brushes/SlateRoundedBoxBrush.h"

namespace
{
    constexpr FLinearColor CombatPanelInk(0.025f, 0.043f, 0.056f, 0.975f);
    constexpr FLinearColor CombatNeutralLine(0.24f, 0.38f, 0.43f, 0.95f);
    constexpr FLinearColor CombatVictory(0.30f, 0.92f, 0.56f, 1.0f);
    constexpr FLinearColor CombatDefeat(1.0f, 0.43f, 0.35f, 1.0f);
    constexpr FLinearColor CombatGold(1.0f, 0.79f, 0.30f, 1.0f);
    constexpr FLinearColor CombatMainText(0.90f, 0.94f, 0.91f, 1.0f);
    constexpr FLinearColor CombatQuietText(0.66f, 0.76f, 0.78f, 1.0f);

    UTextBlock* MakeText(UWidgetTree* Tree, const FName Name, const int32 Size,
        const FLinearColor& Color, const ETextJustify::Type Justify = ETextJustify::Left)
    {
        UTextBlock* Text = Tree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), Name);
        Text->SetAutoWrapText(true);
        Text->SetJustification(Justify);
        Text->SetFont(FSlateFontInfo(FCoreStyle::GetDefaultFont(), Size));
        Text->SetColorAndOpacity(FSlateColor(Color));
        return Text;
    }

    UBorder* MakeMetric(UWidgetTree* Tree, UHorizontalBox* Parent, const FName Name,
        TObjectPtr<UTextBlock>& OutText)
    {
        UBorder* Metric = Tree->ConstructWidget<UBorder>(UBorder::StaticClass(), Name);
        Metric->SetBrush(FSlateRoundedBoxBrush(FLinearColor(0.055f, 0.086f, 0.101f, 0.98f),
            4.0f, FLinearColor(0.22f, 0.36f, 0.41f, 0.82f), 0.8f));
        Metric->SetPadding(FMargin(6.0f, 3.0f));
        OutText = MakeText(Tree, *FString::Printf(TEXT("%sText"), *Name.ToString()), 9,
            CombatMainText, ETextJustify::Center);
        Metric->SetContent(OutText);
        if (UHorizontalBoxSlot* Slot = Parent->AddChildToHorizontalBox(Metric))
        {
            Slot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
            Slot->SetPadding(FMargin(2.0f, 0.0f));
        }
        return Metric;
    }

    FString ReadableFallback(FName CardId)
    {
        if (CardId.IsNone()) return TEXT("GUERREIRO SEM REGISTRO");
        FString Result = CardId.ToString();
        Result.ReplaceInline(TEXT("_"), TEXT(" "));
        return Result.ToUpper();
    }
}

void UNSCombatResultWidget::NativeOnInitialized()
{
    Super::NativeOnInitialized();
    if (!WidgetTree || WidgetTree->RootWidget) return;

    Background = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("CombatResultBackground"));
    Background->SetBrush(FSlateRoundedBoxBrush(CombatPanelInk, 8.0f,
        CombatNeutralLine, 1.25f));
    Background->SetPadding(FMargin(8.0f));
    WidgetTree->RootWidget = Background;
    UVerticalBox* Root = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("CombatResultRoot"));
    Background->SetContent(Root);

    Header = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("CombatResultHeader"));
    Header->SetPadding(FMargin(7.0f, 5.0f));
    Header->SetBrush(FSlateRoundedBoxBrush(FLinearColor(0.060f, 0.090f, 0.105f, 0.98f),
        5.0f, CombatNeutralLine, 0.8f));
    Root->AddChildToVerticalBox(Header);
    UVerticalBox* HeaderBox = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("CombatResultHeaderBox"));
    Header->SetContent(HeaderBox);
    Title = MakeText(WidgetTree, TEXT("CombatResultTitle"), 13, CombatGold,
        ETextJustify::Center);
    HeaderBox->AddChildToVerticalBox(Title);
    Subtitle = MakeText(WidgetTree, TEXT("CombatResultSubtitle"), 9, CombatQuietText,
        ETextJustify::Center);
    if (UVerticalBoxSlot* SubtitleSlot = HeaderBox->AddChildToVerticalBox(Subtitle))
        SubtitleSlot->SetPadding(FMargin(0.0f, 2.0f, 0.0f, 0.0f));

    UHorizontalBox* Metrics = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(), TEXT("CombatResultMetrics"));
    if (UVerticalBoxSlot* MetricsSlot = Root->AddChildToVerticalBox(Metrics))
        MetricsSlot->SetPadding(FMargin(0.0f, 5.0f, 0.0f, 0.0f));
    LifeMetric = MakeMetric(WidgetTree, Metrics, TEXT("CombatResultLifeMetric"), LifeMetricText);
    DamageMetric = MakeMetric(WidgetTree, Metrics, TEXT("CombatResultDamageMetric"), DamageMetricText);
    EliminationMetric = MakeMetric(WidgetTree, Metrics, TEXT("CombatResultEliminationMetric"), EliminationMetricText);

    RowsBackground = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("CombatResultRowsBackground"));
    RowsBackground->SetPadding(FMargin(5.0f));
    RowsBackground->SetBrush(FSlateRoundedBoxBrush(FLinearColor(0.030f, 0.057f, 0.068f, 0.98f),
        5.0f, FLinearColor(0.20f, 0.36f, 0.40f, 0.65f), 0.8f));
    if (UVerticalBoxSlot* RowsSlot = Root->AddChildToVerticalBox(RowsBackground))
        RowsSlot->SetPadding(FMargin(0.0f, 5.0f, 0.0f, 0.0f));
    PerformanceRows = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("CombatResultRows"));
    RowsBackground->SetContent(PerformanceRows);

    DetailButton = WidgetTree->ConstructWidget<UButton>(UButton::StaticClass(), TEXT("CombatResultDetailButton"));
    DetailButton->SetBackgroundColor(FLinearColor(0.10f, 0.22f, 0.25f, 1.0f));
    DetailButton->OnClicked.AddDynamic(this, &UNSCombatResultWidget::HandleDetailButtonClicked);
    DetailButtonText = MakeText(WidgetTree, TEXT("CombatResultDetailButtonText"), 9,
        CombatMainText,
        ETextJustify::Center);
    DetailButton->SetContent(DetailButtonText);
    if (UVerticalBoxSlot* DetailSlot = Root->AddChildToVerticalBox(DetailButton))
        DetailSlot->SetPadding(FMargin(52.0f, 5.0f, 52.0f, 0.0f));

    Footer = MakeText(WidgetTree, TEXT("CombatResultFooter"), 8, CombatQuietText,
        ETextJustify::Center);
    if (UVerticalBoxSlot* FooterSlot = Root->AddChildToVerticalBox(Footer))
        FooterSlot->SetPadding(FMargin(0.0f, 4.0f, 0.0f, 0.0f));
    ClearSummary();
}

void UNSCombatResultWidget::PresentSummary(const FNSCombatSummary& Summary,
    const UNSCardCatalogSubsystem* Catalog)
{
    CurrentSummary = Summary;
    bHasSummary = Summary.Round > 0;
    bExpanded = false;
    PerformanceNames.Reset();
    PerformanceNames.Reserve(CurrentSummary.Units.Num());
    for (const FNSCombatantPerformance& Performance : CurrentSummary.Units)
        PerformanceNames.Add(ResolveCardName(Performance.CardId, Catalog));
    RefreshPresentation();
}

void UNSCombatResultWidget::PresentFromComponent(const UNSCombatSummaryComponent* SummaryComponent,
    const UNSCardCatalogSubsystem* Catalog)
{
    if (!SummaryComponent || !SummaryComponent->HasSummary())
    {
        ClearSummary();
        return;
    }
    PresentSummary(SummaryComponent->GetLastSummary(), Catalog);
}

void UNSCombatResultWidget::ClearSummary()
{
    CurrentSummary = FNSCombatSummary();
    PerformanceNames.Reset();
    bHasSummary = false;
    bExpanded = false;
    if (Title) Title->SetText(FText::GetEmpty());
    if (Subtitle) Subtitle->SetText(FText::GetEmpty());
    if (LifeMetricText) LifeMetricText->SetText(FText::GetEmpty());
    if (DamageMetricText) DamageMetricText->SetText(FText::GetEmpty());
    if (EliminationMetricText) EliminationMetricText->SetText(FText::GetEmpty());
    if (PerformanceRows) PerformanceRows->ClearChildren();
    if (DetailButton) DetailButton->SetVisibility(ESlateVisibility::Collapsed);
    if (Footer) Footer->SetText(FText::GetEmpty());
    SetVisibility(ESlateVisibility::Collapsed);
}

void UNSCombatResultWidget::SetExpanded(const bool bInExpanded)
{
    if (!bHasSummary || bExpanded == bInExpanded) return;
    bExpanded = bInExpanded;
    RefreshPresentation();
    ExpansionChanged.Broadcast(bExpanded);
}

void UNSCombatResultWidget::SetFooterHint(const FString& InHint)
{
    if (FooterHint == InHint) return;
    FooterHint = InHint;
    if (!bHasSummary) return;
    if (Footer && !FooterHint.IsEmpty())
        Footer->SetText(FText::FromString(FooterHint));
    else
        RefreshPresentation();
}

void UNSCombatResultWidget::HandleDetailButtonClicked()
{
    SetExpanded(!bExpanded);
}

void UNSCombatResultWidget::RefreshPresentation()
{
    if (!bHasSummary || !Title || !Subtitle || !LifeMetricText || !DamageMetricText ||
        !EliminationMetricText || !Footer || !Background || !Header) return;

    const FLinearColor Accent = CurrentSummary.bPlayerWon ? CombatVictory : CombatDefeat;
    const FLinearColor Ink = CurrentSummary.bPlayerWon
        ? FLinearColor(0.022f, 0.083f, 0.060f, 0.975f)
        : FLinearColor(0.105f, 0.035f, 0.043f, 0.975f);
    Background->SetBrush(FSlateRoundedBoxBrush(Ink, 8.0f, Accent, 1.25f));
    Header->SetBrush(FSlateRoundedBoxBrush(FLinearColor(Accent.R * 0.13f,
        Accent.G * 0.13f, Accent.B * 0.13f, 0.99f), 5.0f, Accent, 0.95f));
    Title->SetColorAndOpacity(FSlateColor(Accent));
    Title->SetText(FText::FromString(FString::Printf(TEXT("RODADA %02d  |  %s"),
        CurrentSummary.Round, CurrentSummary.bPlayerWon ? TEXT("VITORIA") : TEXT("DERROTA"))));

    TArray<int32> RankedIndices;
    RankedIndices.Reserve(CurrentSummary.Units.Num());
    float HighestDamage = 0.0f;
    int32 TotalEliminations = 0;
    for (int32 Index = 0; Index < CurrentSummary.Units.Num(); ++Index)
    {
        RankedIndices.Add(Index);
        HighestDamage = FMath::Max(HighestDamage, CurrentSummary.Units[Index].DamageDealt);
        TotalEliminations += CurrentSummary.Units[Index].Eliminations;
    }
    RankedIndices.Sort([this](const int32 A, const int32 B)
    {
        return CurrentSummary.Units[A].DamageDealt > CurrentSummary.Units[B].DamageDealt;
    });
    const FString MvpName = RankedIndices.IsEmpty() ? TEXT("SEM DESTAQUE")
        : PerformanceNames.IsValidIndex(RankedIndices[0]) ? PerformanceNames[RankedIndices[0]]
            : TEXT("GUERREIRO");
    Subtitle->SetText(FText::FromString(FString::Printf(TEXT("MVP: %s  |  %d destaque%s"),
        *MvpName, CurrentSummary.Units.Num(), CurrentSummary.Units.Num() == 1 ? TEXT("") : TEXT("s"))));
    LifeMetricText->SetText(FText::FromString(FString::Printf(TEXT("%s\n%d"),
        CurrentSummary.bPlayerWon ? TEXT("DANO A VIDA") : TEXT("VIDA PERDIDA"),
        CurrentSummary.HealthDamage)));
    DamageMetricText->SetText(FText::FromString(FString::Printf(TEXT("MAIOR DANO\n%.0f"), HighestDamage)));
    EliminationMetricText->SetText(FText::FromString(FString::Printf(TEXT("ELIMINACOES\n%d"), TotalEliminations)));
    RebuildPerformanceRows();

    const bool bCanExpand = CurrentSummary.Units.Num() > 1;
    DetailButton->SetVisibility(bCanExpand ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
    if (bCanExpand)
    {
        DetailButtonText->SetText(FText::FromString(bExpanded
            ? TEXT("RECOLHER DETALHES")
            : FString::Printf(TEXT("VER %d DESTAQUES"), FMath::Min(4, CurrentSummary.Units.Num()))));
        DetailButton->SetBackgroundColor(FLinearColor(Accent.R * 0.28f, Accent.G * 0.28f,
            Accent.B * 0.28f, 1.0f));
    }
    FString SynergyHint;
    if (!CurrentSummary.RelevantSynergies.IsEmpty())
    {
        SynergyHint = CurrentSummary.RelevantSynergies[0].ToString();
        SynergyHint.ReplaceInline(TEXT("_"), TEXT(" "));
        SynergyHint = FString::Printf(TEXT("Sinergia em campo: %s"), *SynergyHint.ToUpper());
    }
    Footer->SetText(FText::FromString(!FooterHint.IsEmpty() ? FooterHint
        : (!SynergyHint.IsEmpty() ? SynergyHint : TEXT("O tabuleiro permanece visivel durante o resultado."))));
    SetVisibility(ESlateVisibility::Visible);
}

void UNSCombatResultWidget::RebuildPerformanceRows()
{
    if (!PerformanceRows) return;
    PerformanceRows->ClearChildren();
    TArray<int32> RankedIndices;
    RankedIndices.Reserve(CurrentSummary.Units.Num());
    for (int32 Index = 0; Index < CurrentSummary.Units.Num(); ++Index)
        RankedIndices.Add(Index);
    RankedIndices.Sort([this](const int32 A, const int32 B)
    {
        return CurrentSummary.Units[A].DamageDealt > CurrentSummary.Units[B].DamageDealt;
    });

    if (RankedIndices.IsEmpty())
    {
        UTextBlock* Empty = MakeText(WidgetTree, TEXT("CombatResultNoWarrior"), 9,
            CombatQuietText,
            ETextJustify::Center);
        Empty->SetText(FText::FromString(TEXT("Nenhum guerreiro do jogador participou deste combate.")));
        PerformanceRows->AddChildToVerticalBox(Empty);
        return;
    }

    const int32 VisibleCount = FMath::Min(bExpanded ? 4 : 1, RankedIndices.Num());
    for (int32 DisplayIndex = 0; DisplayIndex < VisibleCount; ++DisplayIndex)
    {
        const int32 UnitIndex = RankedIndices[DisplayIndex];
        const FNSCombatantPerformance& Performance = CurrentSummary.Units[UnitIndex];
        UBorder* Row = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(),
            *FString::Printf(TEXT("CombatResultRow%d"), DisplayIndex));
        const FLinearColor RowAccent = DisplayIndex == 0 ? CombatGold : CombatNeutralLine;
        Row->SetBrush(FSlateRoundedBoxBrush(DisplayIndex == 0
            ? FLinearColor(0.16f, 0.125f, 0.050f, 0.98f) : FLinearColor(0.045f, 0.072f, 0.083f, 0.98f),
            4.0f, RowAccent, DisplayIndex == 0 ? 1.0f : 0.65f));
        Row->SetPadding(FMargin(6.0f, 3.0f));
        if (UVerticalBoxSlot* RowSlot = PerformanceRows->AddChildToVerticalBox(Row))
            RowSlot->SetPadding(FMargin(0.0f, DisplayIndex == 0 ? 0.0f : 3.0f, 0.0f, 0.0f));
        UVerticalBox* RowBox = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(),
            *FString::Printf(TEXT("CombatResultRowBox%d"), DisplayIndex));
        Row->SetContent(RowBox);
        const FString Name = PerformanceNames.IsValidIndex(UnitIndex)
            ? PerformanceNames[UnitIndex] : ReadableFallback(Performance.CardId);
        UTextBlock* RowTitle = MakeText(WidgetTree, *FString::Printf(TEXT("CombatResultRowTitle%d"), DisplayIndex),
            10, DisplayIndex == 0 ? CombatGold : CombatMainText);
        RowTitle->SetText(FText::FromString(FString::Printf(TEXT("%s%s"),
            DisplayIndex == 0 ? TEXT("MVP  |  ") : TEXT(""), *Name)));
        RowBox->AddChildToVerticalBox(RowTitle);
        UTextBlock* RowStats = MakeText(WidgetTree, *FString::Printf(TEXT("CombatResultRowStats%d"), DisplayIndex),
            9, CombatQuietText);
        RowStats->SetText(FText::FromString(FString::Printf(
            TEXT("DANO %.0f  |  RECEBIDO %.0f  |  CURA %.0f  |  ELIM. %d"),
            Performance.DamageDealt, Performance.DamageReceived, Performance.HealingDone,
            Performance.Eliminations)));
        RowBox->AddChildToVerticalBox(RowStats);
    }
}

FString UNSCombatResultWidget::ResolveCardName(const FName CardId,
    const UNSCardCatalogSubsystem* Catalog) const
{
    if (Catalog)
    {
        if (const FNSCardDefinition* Definition = Catalog->FindCard(CardId))
            return Definition->DisplayName;
    }
    return ReadableFallback(CardId);
}

FString UNSCombatResultWidget::GetRenderedTitle() const
{
    return Title ? Title->GetText().ToString() : FString();
}

FString UNSCombatResultWidget::GetRenderedDetails() const
{
    if (!PerformanceRows) return FString();
    FString Result;
    for (int32 Index = 0; Index < PerformanceRows->GetChildrenCount(); ++Index)
    {
        const UBorder* Row = Cast<UBorder>(PerformanceRows->GetChildAt(Index));
        const UVerticalBox* Box = Row ? Cast<UVerticalBox>(Row->GetContent()) : nullptr;
        if (!Box) continue;
        for (int32 TextIndex = 0; TextIndex < Box->GetChildrenCount(); ++TextIndex)
        {
            const UTextBlock* Text = Cast<UTextBlock>(Box->GetChildAt(TextIndex));
            if (Text && !Result.IsEmpty()) Result += TEXT("\n");
            if (Text) Result += Text->GetText().ToString();
        }
    }
    return Result;
}

FString UNSCombatResultWidget::GetRenderedMetrics() const
{
    return FString::Printf(TEXT("%s\n%s\n%s"),
        LifeMetricText ? *LifeMetricText->GetText().ToString() : TEXT(""),
        DamageMetricText ? *DamageMetricText->GetText().ToString() : TEXT(""),
        EliminationMetricText ? *EliminationMetricText->GetText().ToString() : TEXT(""));
}
