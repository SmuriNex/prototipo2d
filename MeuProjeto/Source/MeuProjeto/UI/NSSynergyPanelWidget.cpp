#include "UI/NSSynergyPanelWidget.h"

#include "Blueprint/WidgetTree.h"
#include "Combat/NSCombatCoordinatorComponent.h"
#include "Components/Border.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "GameplayV2/NSGameplayV2CoordinatorComponent.h"
#include "Styling/CoreStyle.h"
#include "Brushes/SlateRoundedBoxBrush.h"

namespace
{
    constexpr FLinearColor SynergyPanelInk(0.028f, 0.055f, 0.066f, 0.985f);
    constexpr FLinearColor SynergyTeal(0.38f, 0.94f, 0.82f, 1.0f);
    constexpr FLinearColor SynergyReady(0.30f, 0.92f, 0.60f, 1.0f);
    constexpr FLinearColor SynergyQuiet(0.67f, 0.77f, 0.77f, 1.0f);
    constexpr FLinearColor FactionPowerGold(1.0f, 0.79f, 0.31f, 1.0f);

    UTextBlock* AddLine(UWidgetTree* Tree, UVerticalBox* Box, const FName Name,
        const int32 Size, const FLinearColor& Color, const FMargin& Padding = FMargin())
    {
        UTextBlock* Line = Tree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), Name);
        Line->SetAutoWrapText(true);
        Line->SetFont(FSlateFontInfo(FCoreStyle::GetDefaultFont(), Size));
        Line->SetColorAndOpacity(FSlateColor(Color));
        if (UVerticalBoxSlot* Slot = Box->AddChildToVerticalBox(Line))
            Slot->SetPadding(Padding);
        return Line;
    }

    FString StatusLine(const FNSSynergyStatus& Status)
    {
        const FString State = Status.bActive ? TEXT("ATIVA") :
            FString::Printf(TEXT("FALTA %d"), FMath::Max(0, Status.Required - Status.Current));
        FString Line = FString::Printf(TEXT("%s  %d/%d  |  %s"), *Status.DisplayName,
            Status.Current, Status.Required, *State);
        if (!Status.Description.IsEmpty())
            Line += FString::Printf(TEXT("\n%s"), *Status.Description);
        return Line;
    }
}

void UNSSynergyPanelWidget::NativeOnInitialized()
{
    Super::NativeOnInitialized();
    if (!WidgetTree || WidgetTree->RootWidget) return;
    Background = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("SynergyBackground"));
    Background->SetBrush(FSlateRoundedBoxBrush(SynergyPanelInk, 6.0f,
        FLinearColor(0.22f, 0.70f, 0.68f, 0.82f), 1.0f));
    Background->SetPadding(FMargin(8.0f, 6.0f));
    WidgetTree->RootWidget = Background;

    UVerticalBox* Box = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("SynergyLines"));
    Background->SetContent(Box);
    UHorizontalBox* Header = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(), TEXT("SynergyHeader"));
    Box->AddChildToVerticalBox(Header);
    Title = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("SynergyTitle"));
    Title->SetFont(FSlateFontInfo(FCoreStyle::GetDefaultFont(), 10));
    Title->SetColorAndOpacity(FSlateColor(SynergyTeal));
    if (UHorizontalBoxSlot* TitleSlot = Header->AddChildToHorizontalBox(Title))
        TitleSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
    ActiveBadge = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("SynergyActiveBadge"));
    ActiveBadge->SetBrush(FSlateRoundedBoxBrush(FLinearColor(0.08f, 0.20f, 0.16f, 1.0f),
        4.0f, FLinearColor(SynergyReady.R, SynergyReady.G, SynergyReady.B, 0.72f), 0.8f));
    ActiveBadge->SetPadding(FMargin(5.0f, 1.0f));
    ActiveBadgeText = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("SynergyActiveBadgeText"));
    ActiveBadgeText->SetJustification(ETextJustify::Center);
    ActiveBadgeText->SetFont(FSlateFontInfo(FCoreStyle::GetDefaultFont(), 9));
    ActiveBadgeText->SetColorAndOpacity(FSlateColor(SynergyReady));
    ActiveBadge->SetContent(ActiveBadgeText);
    Header->AddChildToHorizontalBox(ActiveBadge);

    Text = AddLine(WidgetTree, Box, TEXT("SynergyText"), 9,
        FLinearColor(0.86f, 0.92f, 0.88f), FMargin(0.0f, 4.0f, 0.0f, 0.0f));
    FactionPowerSection = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(),
        TEXT("FactionPowerSection"));
    FactionPowerSection->SetBrush(FSlateRoundedBoxBrush(
        FLinearColor(0.075f, 0.060f, 0.030f, 0.96f), 4.0f,
        FLinearColor(FactionPowerGold.R, FactionPowerGold.G, FactionPowerGold.B, 0.62f), 0.8f));
    FactionPowerSection->SetPadding(FMargin(5.0f, 3.0f));
    if (UVerticalBoxSlot* PowerSlot = Box->AddChildToVerticalBox(FactionPowerSection))
        PowerSlot->SetPadding(FMargin(0.0f, 5.0f, 0.0f, 0.0f));
    UVerticalBox* PowerBox = WidgetTree->ConstructWidget<UVerticalBox>(
        UVerticalBox::StaticClass(), TEXT("FactionPowerLines"));
    FactionPowerSection->SetContent(PowerBox);
    FactionPowerHeading = AddLine(WidgetTree, PowerBox, TEXT("FactionPowerHeading"), 8,
        FactionPowerGold);
    FactionPowerHeading->SetText(FText::FromString(TEXT("PODER DE FACCAO — GAMEPLAY V2")));
    FactionPowerText = AddLine(WidgetTree, PowerBox, TEXT("FactionPowerText"), 8,
        FLinearColor(0.88f, 0.89f, 0.80f), FMargin(0.0f, 1.0f, 0.0f, 0.0f));
    Footer = AddLine(WidgetTree, Box, TEXT("SynergyFooter"), 8,
        SynergyQuiet, FMargin(0.0f, 4.0f, 0.0f, 0.0f));
}

void UNSSynergyPanelWidget::RefreshFrom(const UNSCombatCoordinatorComponent* Coordinator,
    const UNSGameplayV2CoordinatorComponent* GameplayV2Coordinator)
{
    if (!Title || !ActiveBadge || !ActiveBadgeText || !Text || !Footer) return;
    Title->SetText(FText::FromString(TEXT("SINERGIAS DA EQUIPE")));
    ActiveCount = 0;
    TArray<FNSSynergyStatus> Relevant;
    const FNSSynergyStatus* ClosestInactive = nullptr;
    FString NextName;
    int32 BestMissing = MAX_int32;
    if (Coordinator)
    {
        for (const FNSSynergyStatus& Status : Coordinator->GetSynergyStatuses())
        {
            if (Status.bActive)
            {
                ++ActiveCount;
                Relevant.Add(Status);
                continue;
            }
            const int32 Missing = FMath::Max(0, Status.Required - Status.Current);
            if (Status.Current > 0 && Missing < BestMissing)
            {
                BestMissing = Missing;
                NextName = Status.DisplayName;
                ClosestInactive = &Status;
            }
        }
    }

    if (ClosestInactive)
        Relevant.Add(*ClosestInactive);

    Relevant.Sort([](const FNSSynergyStatus& A, const FNSSynergyStatus& B)
    {
        if (A.bActive != B.bActive) return A.bActive;
        const int32 AMissing = FMath::Max(0, A.Required - A.Current);
        const int32 BMissing = FMath::Max(0, B.Required - B.Current);
        return AMissing < BMissing;
    });
    // O painel do HUD e uma leitura rapida. A ficha completa continua na
    // inspecao; aqui mostramos bonus ativos e, no maximo, dois proximos.
    const int32 VisibleCount = FMath::Min(3, Relevant.Num());
    TArray<FString> Lines;
    for (int32 Index = 0; Index < VisibleCount; ++Index)
        Lines.Add(StatusLine(Relevant[Index]));
    if (Relevant.Num() > VisibleCount)
        Lines.Add(FString::Printf(TEXT("+%d sinergias adicionais"), Relevant.Num() - VisibleCount));
    const bool bEmptyState = Lines.IsEmpty();
    if (bEmptyState)
        Lines.Add(TEXT("Nenhuma sinergia em formacao."));
    Text->SetText(FText::FromString(FString::Join(Lines, TEXT("\n\n"))));

    const bool bHasActive = ActiveCount > 0;
    ActiveBadgeText->SetText(FText::FromString(bHasActive
        ? FString::Printf(TEXT("%d ATIVAS"), ActiveCount) : TEXT("0 ATIVAS")));
    ActiveBadgeText->SetColorAndOpacity(FSlateColor(bHasActive ? SynergyReady : SynergyTeal));
    ActiveBadge->SetBrush(FSlateRoundedBoxBrush(bHasActive
        ? FLinearColor(0.07f, 0.19f, 0.13f, 1.0f) : FLinearColor(0.05f, 0.12f, 0.14f, 1.0f),
        4.0f, bHasActive
            ? FLinearColor(SynergyReady.R, SynergyReady.G, SynergyReady.B, 0.72f)
            : FLinearColor(SynergyTeal.R, SynergyTeal.G, SynergyTeal.B, 0.58f), 0.8f));
    Footer->SetText(FText::FromString(bHasActive
        ? (NextName.IsEmpty() ? TEXT("Bonus em vigor nesta rodada")
            : FString::Printf(TEXT("Proxima: %s"), *NextName))
        : (bEmptyState ? TEXT("Combine guerreiros compativeis.")
            : TEXT("Posicione mais guerreiros para formar uma combinacao."))));
    Background->SetBrush(FSlateRoundedBoxBrush(bHasActive
        ? FLinearColor(0.030f, 0.092f, 0.075f, 0.985f) : SynergyPanelInk, 6.0f,
        bHasActive ? FLinearColor(0.30f, 0.92f, 0.60f, 0.90f)
            : FLinearColor(0.22f, 0.70f, 0.68f, 0.82f), 1.0f));
    if (FactionPowerText)
    {
        if (FactionPowerSection) FactionPowerSection->SetVisibility(GameplayV2Coordinator
            ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
        const FString PowerDebug = GameplayV2Coordinator
            ? GameplayV2Coordinator->GetDebugText(0)
            : TEXT("Infraestrutura de poder indisponivel");
        FactionPowerText->SetText(FText::FromString(PowerDebug +
            TEXT("\nF: definir a unidade selecionada como alvo, quando aplicavel")));
    }
}

FString UNSSynergyPanelWidget::GetRenderedText() const
{
    return Text ? Text->GetText().ToString() : FString();
}

FString UNSSynergyPanelWidget::GetSummaryText() const
{
    return FString::Printf(TEXT("%s\n%s"), Title ? *Title->GetText().ToString() : TEXT(""),
        Footer ? *Footer->GetText().ToString() : TEXT(""));
}

FString UNSSynergyPanelWidget::GetRenderedFactionPowerText() const
{
    return FactionPowerText ? FactionPowerText->GetText().ToString() : FString();
}
