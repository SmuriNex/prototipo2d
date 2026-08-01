#include "UI/NSSynergyPanelWidget.h"

#include "Blueprint/WidgetTree.h"
#include "Combat/NSCombatCoordinatorComponent.h"
#include "Components/Border.h"
#include "Components/TextBlock.h"
#include "Styling/CoreStyle.h"

void UNSSynergyPanelWidget::NativeOnInitialized()
{
    Super::NativeOnInitialized();
    if (!WidgetTree || WidgetTree->RootWidget) return;
    UBorder* Background = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("SynergyBackground"));
    Background->SetBrushColor(FLinearColor(0.025f, 0.038f, 0.045f, 0.96f));
    Background->SetPadding(FMargin(8.0f));
    WidgetTree->RootWidget = Background;
    Text = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("SynergyText"));
    Text->SetAutoWrapText(true);
    Text->SetColorAndOpacity(FSlateColor(FLinearColor(0.76f, 0.90f, 0.82f)));
    Text->SetFont(FSlateFontInfo(FCoreStyle::GetDefaultFont(), 8));
    Background->SetContent(Text);
}

void UNSSynergyPanelWidget::RefreshFrom(const UNSCombatCoordinatorComponent* Coordinator)
{
    FString Lines = TEXT("SINERGIAS");
    if (Coordinator)
        for (const FNSSynergyStatus& Status : Coordinator->GetSynergyStatuses())
            Lines += FString::Printf(TEXT("\n%s  %d/%d%s"), *Status.DisplayName,
                Status.Current, Status.Required, Status.bActive ? TEXT("  ATIVA") : TEXT(""));
    if (!Coordinator || Coordinator->GetSynergyStatuses().IsEmpty()) Lines += TEXT("\nNenhuma combinação relevante");
    Text->SetText(FText::FromString(Lines));
}

FString UNSSynergyPanelWidget::GetRenderedText() const
{
    return Text ? Text->GetText().ToString() : FString();
}
