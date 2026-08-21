#include "UI/Strategy/NSDoctrineChoiceCardWidget.h"

#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/Button.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/SizeBox.h"
#include "Components/ScaleBox.h"
#include "Components/TextBlock.h"
#include "Styling/CoreStyle.h"
#include "UI/Style/NSUIStyle.h"

namespace NSDoctrineCardUMG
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

void UNSDoctrineChoiceCardWidget::NativeOnInitialized()
{
    Super::NativeOnInitialized();
    if (!WidgetTree || WidgetTree->RootWidget) return;

    UScaleBox* Scale = WidgetTree->ConstructWidget<UScaleBox>(UScaleBox::StaticClass(), TEXT("DoctrineCardScale"));
    Scale->SetStretch(EStretch::ScaleToFit);
    Scale->SetStretchDirection(EStretchDirection::Both);
    WidgetTree->RootWidget = Scale;
    USizeBox* Size = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass(), TEXT("DoctrineCardSize"));
    Size->SetWidthOverride(360.0f);
    Size->SetHeightOverride(254.0f);
    Scale->AddChild(Size);
    ActionButton = WidgetTree->ConstructWidget<UButton>(UButton::StaticClass(), TEXT("DoctrineCardAction"));
    ActionButton->OnClicked.AddDynamic(this, &UNSDoctrineChoiceCardWidget::HandleClicked);
    Size->AddChild(ActionButton);
    UCanvasPanel* Canvas = WidgetTree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), TEXT("DoctrineCardCanvas"));
    ActionButton->SetContent(Canvas);

    Frame = NSDoctrineCardUMG::Add<UBorder>(WidgetTree, Canvas, TEXT("DoctrineFrame"),
        FVector2D::ZeroVector, FVector2D(360.0f, 254.0f));
    Frame->SetPadding(FMargin(15.0f, 12.0f));
    CategoryBadge = NSDoctrineCardUMG::Add<UBorder>(WidgetTree, Canvas, TEXT("DoctrineCategoryBadge"),
        FVector2D(17.0f, 16.0f), FVector2D(172.0f, 28.0f), 2);
    CategoryBadge->SetPadding(FMargin(8.0f, 3.0f));
    CategoryText = NSDoctrineCardUMG::Add<UTextBlock>(WidgetTree, Canvas, TEXT("DoctrineCategoryText"),
        FVector2D(25.0f, 20.0f), FVector2D(155.0f, 18.0f), 3);
    NameText = NSDoctrineCardUMG::Add<UTextBlock>(WidgetTree, Canvas, TEXT("DoctrineName"),
        FVector2D(18.0f, 53.0f), FVector2D(324.0f, 48.0f), 3);
    DescriptionText = NSDoctrineCardUMG::Add<UTextBlock>(WidgetTree, Canvas, TEXT("DoctrineDescription"),
        FVector2D(19.0f, 107.0f), FVector2D(322.0f, 64.0f), 3);
    DurationText = NSDoctrineCardUMG::Add<UTextBlock>(WidgetTree, Canvas, TEXT("DoctrineDuration"),
        FVector2D(19.0f, 177.0f), FVector2D(322.0f, 25.0f), 3);
    ActionText = NSDoctrineCardUMG::Add<UTextBlock>(WidgetTree, Canvas, TEXT("DoctrineAction"),
        FVector2D(19.0f, 212.0f), FVector2D(322.0f, 24.0f), 3);

    NSUIStyle::SetTextStyle(CategoryText, 9, NSUIStyle::Text(), ETextJustify::Center);
    NSUIStyle::SetTextStyle(NameText, 16, NSUIStyle::Gold(), ETextJustify::Center);
    NSUIStyle::SetTextStyle(DescriptionText, 10, NSUIStyle::Text());
    NSUIStyle::SetTextStyle(DurationText, 9, NSUIStyle::MutedText());
    NSUIStyle::SetTextStyle(ActionText, 10, NSUIStyle::Teal(), ETextJustify::Center);
    NameText->SetAutoWrapText(true);
    DescriptionText->SetAutoWrapText(true);
    DurationText->SetAutoWrapText(true);
}

void UNSDoctrineChoiceCardWidget::Configure(const FNSDoctrineDefinition* Definition,
    const bool bSelectable, const bool bArmed, const float PixelScale)
{
    if (!Definition)
    {
        SetVisibility(ESlateVisibility::Collapsed);
        return;
    }

    DoctrineId = Definition->DoctrineId;
    CategoryId = Definition->CategoryId;
    bIsSelectable = bSelectable;
    bIsArmed = bArmed && bSelectable;
    SetVisibility(ESlateVisibility::Visible);

    const FLinearColor CategoryColor = NSUIStyle::CategoryColor(CategoryId);
    const FLinearColor Fill = bIsArmed
        ? FLinearColor(CategoryColor.R * 0.24f, CategoryColor.G * 0.24f, CategoryColor.B * 0.24f, 1.0f)
        : NSUIStyle::PanelRaised();
    Frame->SetBrush(NSUIStyle::MakePanelBrush(Fill, 10.0f, bIsArmed ? CategoryColor :
        FLinearColor(CategoryColor.R * 0.50f, CategoryColor.G * 0.50f, CategoryColor.B * 0.50f, 1.0f),
        bIsArmed ? 2.6f : 1.2f));
    CategoryBadge->SetBrush(NSUIStyle::MakePanelBrush(
        FLinearColor(CategoryColor.R * 0.30f, CategoryColor.G * 0.30f, CategoryColor.B * 0.30f, 1.0f),
        5.0f, CategoryColor, 1.0f));
    CategoryText->SetText(FText::FromString(NSUIStyle::HumanizeCategory(CategoryId).ToUpper()));
    CategoryText->SetColorAndOpacity(FSlateColor(CategoryColor));
    NameText->SetText(FText::FromString(Definition->DisplayName));
    DescriptionText->SetText(FText::FromString(Definition->Description));
    const FNSStrategicEffectDefinition* Effect = Definition->Effects.IsEmpty() ? nullptr : &Definition->Effects[0];
    DurationText->SetText(FText::FromString(Effect
        ? FString::Printf(TEXT("EFEITO: %s"), *DurationLabel(Effect->Duration))
        : TEXT("EFEITO ESTRATEGICO PARA A PARTIDA")));
    ActionText->SetText(FText::FromString(!bIsSelectable
        ? TEXT("AGUARDANDO A CONFIRMACAO DA PARTIDA")
        : (bIsArmed ? TEXT("CLIQUE NOVAMENTE PARA CONFIRMAR") : TEXT("CLIQUE PARA ANALISAR ESTA ESCOLHA"))));
    ActionButton->SetIsEnabled(bIsSelectable);
    ActionButton->SetBackgroundColor(FLinearColor::Transparent);
    const float Lift = bIsArmed ? -7.0f * FMath::Clamp(PixelScale, 0.85f, 1.25f) : 0.0f;
    FWidgetTransform Transform;
    Transform.Translation = FVector2D(0.0f, Lift);
    Transform.Scale = FVector2D(1.0f, 1.0f);
    SetRenderTransform(Transform);
    SetRenderTransformPivot(FVector2D(0.5f, 0.5f));
}

void UNSDoctrineChoiceCardWidget::SetArmed(const bool bInArmed)
{
    bIsArmed = bInArmed && bIsSelectable;
}

void UNSDoctrineChoiceCardWidget::HandleClicked()
{
    if (!bIsSelectable || DoctrineId.IsNone()) return;
    if (bIsArmed)
    {
        OnConfirmed.Broadcast(DoctrineId);
        return;
    }
    bIsArmed = true;
    OnArmed.Broadcast(DoctrineId);
}

FString UNSDoctrineChoiceCardWidget::DurationLabel(const ENSStrategicEffectDuration Duration)
{
    switch (Duration)
    {
    case ENSStrategicEffectDuration::Immediate: return TEXT("AGORA");
    case ENSStrategicEffectDuration::NextCombat: return TEXT("NO PROXIMO COMBATE");
    case ENSStrategicEffectDuration::NextRound: return TEXT("NAS PROXIMAS RODADAS");
    case ENSStrategicEffectDuration::NumCombats: return TEXT("POR COMBATES LIMITADOS");
    case ENSStrategicEffectDuration::PermanentMatch: return TEXT("ATE O FIM DA PARTIDA");
    case ENSStrategicEffectDuration::Conditional: return TEXT("QUANDO A CONDICAO FOR ATENDIDA");
    default: return TEXT("ESTRATEGICO");
    }
}
