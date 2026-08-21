#include "UI/Strategy/NSCouncilRewardCardWidget.h"

#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/Button.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/ScaleBox.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "UI/Style/NSUIStyle.h"

namespace NSCouncilCardUMG
{
    template <typename T>
    T* Add(UWidgetTree* Tree, UCanvasPanel* Canvas, const FName Name,
        const FVector2D Position, const FVector2D Size, const int32 Z = 0)
    {
        T* Widget = Tree->ConstructWidget<T>(T::StaticClass(), Name);
        UCanvasPanelSlot* Slot = Canvas->AddChildToCanvas(Widget);
        Slot->SetPosition(Position);
        Slot->SetSize(Size);
        Slot->SetZOrder(Z);
        return Widget;
    }
}

void UNSCouncilRewardCardWidget::NativeOnInitialized()
{
    Super::NativeOnInitialized();
    if (!WidgetTree || WidgetTree->RootWidget) return;

    UScaleBox* Scale = WidgetTree->ConstructWidget<UScaleBox>(UScaleBox::StaticClass(), TEXT("CouncilCardScale"));
    Scale->SetStretch(EStretch::ScaleToFit);
    Scale->SetStretchDirection(EStretchDirection::Both);
    WidgetTree->RootWidget = Scale;
    USizeBox* Size = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass(), TEXT("CouncilCardSize"));
    Size->SetWidthOverride(270.0f);
    Size->SetHeightOverride(186.0f);
    Scale->AddChild(Size);
    ActionButton = WidgetTree->ConstructWidget<UButton>(UButton::StaticClass(), TEXT("CouncilCardAction"));
    ActionButton->OnClicked.AddDynamic(this, &UNSCouncilRewardCardWidget::HandleClicked);
    Size->AddChild(ActionButton);
    UCanvasPanel* Canvas = WidgetTree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), TEXT("CouncilCardCanvas"));
    ActionButton->SetContent(Canvas);

    Frame = NSCouncilCardUMG::Add<UBorder>(WidgetTree, Canvas, TEXT("CouncilCardFrame"),
        FVector2D::ZeroVector, FVector2D(270.0f, 186.0f));
    CategoryBadge = NSCouncilCardUMG::Add<UBorder>(WidgetTree, Canvas, TEXT("CouncilCategoryBadge"),
        FVector2D(12.0f, 12.0f), FVector2D(126.0f, 22.0f), 2);
    CategoryText = NSCouncilCardUMG::Add<UTextBlock>(WidgetTree, Canvas, TEXT("CouncilCategoryText"),
        FVector2D(18.0f, 15.0f), FVector2D(114.0f, 16.0f), 3);
    NameText = NSCouncilCardUMG::Add<UTextBlock>(WidgetTree, Canvas, TEXT("CouncilName"),
        FVector2D(13.0f, 42.0f), FVector2D(244.0f, 34.0f), 3);
    DescriptionText = NSCouncilCardUMG::Add<UTextBlock>(WidgetTree, Canvas, TEXT("CouncilDescription"),
        FVector2D(14.0f, 79.0f), FVector2D(242.0f, 48.0f), 3);
    SynergyBadge = NSCouncilCardUMG::Add<UBorder>(WidgetTree, Canvas, TEXT("CouncilSynergyBadge"),
        FVector2D(13.0f, 133.0f), FVector2D(150.0f, 20.0f), 2);
    SynergyText = NSCouncilCardUMG::Add<UTextBlock>(WidgetTree, Canvas, TEXT("CouncilSynergyText"),
        FVector2D(19.0f, 136.0f), FVector2D(138.0f, 14.0f), 3);
    StateText = NSCouncilCardUMG::Add<UTextBlock>(WidgetTree, Canvas, TEXT("CouncilState"),
        FVector2D(13.0f, 159.0f), FVector2D(244.0f, 18.0f), 3);
    NSUIStyle::SetTextStyle(CategoryText, 9, NSUIStyle::Text(), ETextJustify::Center);
    NSUIStyle::SetTextStyle(NameText, 14, NSUIStyle::Gold(), ETextJustify::Center);
    NSUIStyle::SetTextStyle(DescriptionText, 9, NSUIStyle::Text());
    NSUIStyle::SetTextStyle(SynergyText, 8, NSUIStyle::Teal(), ETextJustify::Center);
    NSUIStyle::SetTextStyle(StateText, 9, NSUIStyle::MutedText(), ETextJustify::Center);
    NameText->SetAutoWrapText(true);
    DescriptionText->SetAutoWrapText(true);
}

void UNSCouncilRewardCardWidget::Configure(const FNSCouncilRewardOption* Option,
    const bool bSelectable, const bool bArmed, const bool bSynergizes,
    const FString& ChosenByLabel, const float PixelScale)
{
    if (!Option)
    {
        SetVisibility(ESlateVisibility::Collapsed);
        return;
    }
    SetVisibility(ESlateVisibility::Visible);
    OptionIndex = Option->OptionIndex;
    bIsSelectable = bSelectable && !Option->bConsumed;
    bIsArmed = bArmed && bIsSelectable;
    const FLinearColor Accent = NSUIStyle::CategoryColor(Option->CategoryId);
    const FLinearColor Fill = Option->bConsumed
        ? FLinearColor(0.04f, 0.05f, 0.06f, 0.94f)
        : (bIsArmed ? FLinearColor(Accent.R * 0.24f, Accent.G * 0.24f, Accent.B * 0.24f, 1.0f)
            : NSUIStyle::PanelRaised());
    Frame->SetBrush(NSUIStyle::MakePanelBrush(Fill, 8.0f,
        Option->bConsumed ? NSUIStyle::MutedText() : Accent, bIsArmed ? 2.5f : 1.1f));
    CategoryBadge->SetBrush(NSUIStyle::MakePanelBrush(
        FLinearColor(Accent.R * 0.28f, Accent.G * 0.28f, Accent.B * 0.28f, 1.0f), 4.0f, Accent, 0.8f));
    CategoryText->SetText(FText::FromString(NSUIStyle::HumanizeCategory(Option->CategoryId).ToUpper()));
    CategoryText->SetColorAndOpacity(FSlateColor(Accent));
    NameText->SetText(FText::FromString(Option->DisplayName));
    DescriptionText->SetText(FText::FromString(Option->Description));
    SynergyBadge->SetVisibility(bSynergizes ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
    SynergyText->SetVisibility(bSynergizes ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
    if (bSynergizes)
    {
        SynergyBadge->SetBrush(NSUIStyle::MakePanelBrush(FLinearColor(0.04f, 0.20f, 0.16f, 1.0f),
            4.0f, NSUIStyle::Teal(), 0.8f));
        SynergyText->SetText(FText::FromString(TEXT("COMBINA COM SUA DOUTRINA")));
    }
    const FString State = Option->bConsumed
        ? FString::Printf(TEXT("ESCOLHIDA POR %s"), *ChosenByLabel)
        : (!bIsSelectable ? TEXT("AGUARDANDO A VEZ DO JOGADOR")
            : (bIsArmed ? TEXT("CLIQUE NOVAMENTE PARA CONFIRMAR") : TEXT("DISPONIVEL PARA SUA ESCOLHA")));
    StateText->SetText(FText::FromString(State));
    StateText->SetColorAndOpacity(FSlateColor(Option->bConsumed ? NSUIStyle::MutedText()
        : (bIsSelectable ? NSUIStyle::Success() : NSUIStyle::Warning())));
    ActionButton->SetIsEnabled(bIsSelectable);
    ActionButton->SetBackgroundColor(FLinearColor::Transparent);
    SetRenderOpacity(Option->bConsumed ? 0.55f : 1.0f);
    FWidgetTransform Transform;
    Transform.Translation.Y = bIsArmed ? -5.0f * FMath::Clamp(PixelScale, 0.85f, 1.25f) : 0.0f;
    Transform.Scale = FVector2D(1.0f, 1.0f);
    SetRenderTransform(Transform);
    SetRenderTransformPivot(FVector2D(0.5f, 0.5f));
}

void UNSCouncilRewardCardWidget::HandleClicked()
{
    if (!bIsSelectable || OptionIndex == INDEX_NONE) return;
    if (bIsArmed)
    {
        OnConfirmed.Broadcast(OptionIndex);
        return;
    }
    bIsArmed = true;
    OnArmed.Broadcast(OptionIndex);
}
