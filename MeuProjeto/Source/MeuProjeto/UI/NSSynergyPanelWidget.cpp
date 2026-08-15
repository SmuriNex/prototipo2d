#include "UI/NSSynergyPanelWidget.h"

#include "Blueprint/WidgetTree.h"
#include "Combat/NSCombatCoordinatorComponent.h"
#include "Components/Border.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Styling/CoreStyle.h"
#include "Brushes/SlateRoundedBoxBrush.h"

namespace
{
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
}

void UNSSynergyPanelWidget::NativeOnInitialized()
{
    Super::NativeOnInitialized();
    if (!WidgetTree || WidgetTree->RootWidget) return;
    Background = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("SynergyBackground"));
    Background->SetBrush(FSlateRoundedBoxBrush(FLinearColor(0.024f, 0.050f, 0.054f, 0.98f),
        6.0f, FLinearColor(0.22f, 0.70f, 0.68f, 0.82f), 1.0f));
    Background->SetPadding(FMargin(7.0f, 5.0f));
    WidgetTree->RootWidget = Background;
    UVerticalBox* Box = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("SynergyLines"));
    Background->SetContent(Box);
    Title = AddLine(WidgetTree, Box, TEXT("SynergyTitle"), 9,
        FLinearColor(0.48f, 0.96f, 0.82f));
    Text = AddLine(WidgetTree, Box, TEXT("SynergyText"), 8,
        FLinearColor(0.82f, 0.91f, 0.86f), FMargin(0.0f, 3.0f));
    Footer = AddLine(WidgetTree, Box, TEXT("SynergyFooter"), 7,
        FLinearColor(0.54f, 0.70f, 0.69f), FMargin(0.0f, 4.0f, 0.0f, 0.0f));
}

void UNSSynergyPanelWidget::RefreshFrom(const UNSCombatCoordinatorComponent* Coordinator)
{
    if (!Title || !Text || !Footer) return;
    Title->SetText(FText::FromString(TEXT("SINERGIAS DA EQUIPE")));
    FString Lines;
    int32 ActiveCount = 0;
    if (Coordinator)
    {
        for (const FNSSynergyStatus& Status : Coordinator->GetSynergyStatuses())
        {
            if (Status.bActive) ++ActiveCount;
            const FString State = Status.bActive ? TEXT("ATIVA") :
                FString::Printf(TEXT("FALTA %d"), FMath::Max(0, Status.Required - Status.Current));
            Lines += FString::Printf(TEXT("%s  %d/%d  -  %s"), *Status.DisplayName,
                Status.Current, Status.Required, *State);
            if (!Status.Description.IsEmpty())
                Lines += FString::Printf(TEXT("\n%s"), *Status.Description);
            Lines += TEXT("\n");
        }
    }
    if (Lines.IsEmpty())
        Lines = TEXT("Combine Guerreiros no tabuleiro para ativar bonus.");
    Text->SetText(FText::FromString(Lines.TrimEnd()));
    Footer->SetText(FText::FromString(ActiveCount > 0
        ? FString::Printf(TEXT("%d bonus em vigor"), ActiveCount)
        : TEXT("Posicione Guerreiros compativeis")));
    Background->SetBrush(FSlateRoundedBoxBrush(ActiveCount > 0
        ? FLinearColor(0.035f, 0.090f, 0.075f, 0.98f)
        : FLinearColor(0.024f, 0.050f, 0.054f, 0.98f), 6.0f,
        ActiveCount > 0 ? FLinearColor(0.30f, 0.92f, 0.60f, 0.90f)
            : FLinearColor(0.22f, 0.70f, 0.68f, 0.82f), 1.0f));
}

FString UNSSynergyPanelWidget::GetRenderedText() const
{
    return Text ? Text->GetText().ToString() : FString();
}
