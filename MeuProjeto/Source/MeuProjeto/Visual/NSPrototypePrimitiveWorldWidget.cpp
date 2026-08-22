#include "Visual/NSPrototypePrimitiveWorldWidget.h"

#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/ProgressBar.h"
#include "Components/TextBlock.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Styling/CoreStyle.h"

namespace NSPrimitiveWorldWidget
{
    template <typename T>
    T* Add(UWidgetTree* Tree, UCanvasPanel* Canvas, const FName Name,
        const FVector2D Position, const FVector2D Size, const int32 ZOrder)
    {
        T* Widget = Tree->ConstructWidget<T>(T::StaticClass(), Name);
        UCanvasPanelSlot* Slot = Canvas->AddChildToCanvas(Widget);
        Slot->SetPosition(Position);
        Slot->SetSize(Size);
        Slot->SetZOrder(ZOrder);
        return Widget;
    }
}

void UNSPrototypePrimitiveWorldWidget::NativeOnInitialized()
{
    Super::NativeOnInitialized();
    if (!WidgetTree || WidgetTree->RootWidget) return;

    RootCanvas = WidgetTree->ConstructWidget<UCanvasPanel>(
        UCanvasPanel::StaticClass(), TEXT("PrimitiveWorldUIRoot"));
    RootCanvas->SetVisibility(ESlateVisibility::HitTestInvisible);
    WidgetTree->RootWidget = RootCanvas;

    HealthBackground = NSPrimitiveWorldWidget::Add<UBorder>(WidgetTree, RootCanvas,
        TEXT("HealthBackground"), FVector2D(8.0f, 4.0f), FVector2D(164.0f, 12.0f), 0);
    HealthBackground->SetBrushColor(FLinearColor(0.015f, 0.02f, 0.025f, 0.92f));
    HealthBar = NSPrimitiveWorldWidget::Add<UProgressBar>(WidgetTree, RootCanvas,
        TEXT("Health"), FVector2D(10.0f, 6.0f), FVector2D(160.0f, 8.0f), 1);
    HealthBar->SetFillColorAndOpacity(FLinearColor(0.16f, 0.88f, 0.34f));
    HealthBar->SetPercent(1.0f);
    ShieldBar = NSPrimitiveWorldWidget::Add<UProgressBar>(WidgetTree, RootCanvas,
        TEXT("Shield"), FVector2D(10.0f, 15.0f), FVector2D(160.0f, 4.0f), 1);
    ShieldBar->SetFillColorAndOpacity(FLinearColor(0.12f, 0.68f, 1.0f));
    ShieldBar->SetPercent(0.0f);

    LevelBadge = NSPrimitiveWorldWidget::Add<UBorder>(WidgetTree, RootCanvas,
        TEXT("LevelBadge"), FVector2D(10.0f, 21.0f), FVector2D(42.0f, 20.0f), 1);
    LevelBadge->SetBrushColor(FLinearColor(0.04f, 0.06f, 0.08f, 0.94f));
    LevelText = NSPrimitiveWorldWidget::Add<UTextBlock>(WidgetTree, RootCanvas,
        TEXT("LevelText"), FVector2D(10.0f, 22.0f), FVector2D(42.0f, 18.0f), 2);
    LevelText->SetJustification(ETextJustify::Center);
    LevelText->SetFont(FSlateFontInfo(FCoreStyle::GetDefaultFont(), 10));
    LevelText->SetShadowOffset(FVector2D(1.0f, 1.0f));
    LevelText->SetShadowColorAndOpacity(FLinearColor::Black);

    RoleText = NSPrimitiveWorldWidget::Add<UTextBlock>(WidgetTree, RootCanvas,
        TEXT("RoleText"), FVector2D(55.0f, 22.0f), FVector2D(115.0f, 18.0f), 2);
    RoleText->SetJustification(ETextJustify::Left);
    RoleText->SetFont(FSlateFontInfo(FCoreStyle::GetDefaultFont(), 9));
    RoleText->SetShadowOffset(FVector2D(1.0f, 1.0f));
    RoleText->SetShadowColorAndOpacity(FLinearColor::Black);

    DebugIdentityText = NSPrimitiveWorldWidget::Add<UTextBlock>(WidgetTree, RootCanvas,
        TEXT("DebugIdentity"), FVector2D(4.0f, 41.0f), FVector2D(172.0f, 14.0f), 2);
    DebugIdentityText->SetJustification(ETextJustify::Center);
    DebugIdentityText->SetFont(FSlateFontInfo(FCoreStyle::GetDefaultFont(), 7));
    DebugIdentityText->SetColorAndOpacity(FSlateColor(FLinearColor(0.75f, 0.88f, 0.92f)));
    DebugIdentityText->SetVisibility(ESlateVisibility::Collapsed);

    FeedbackText = NSPrimitiveWorldWidget::Add<UTextBlock>(WidgetTree, RootCanvas,
        TEXT("Feedback"), FVector2D(10.0f, -26.0f), FVector2D(160.0f, 25.0f), 4);
    FeedbackText->SetJustification(ETextJustify::Center);
    FeedbackText->SetFont(FSlateFontInfo(FCoreStyle::GetDefaultFont(), 13));
    FeedbackText->SetShadowOffset(FVector2D(2.0f, 2.0f));
    FeedbackText->SetShadowColorAndOpacity(FLinearColor::Black);
    FeedbackText->SetVisibility(ESlateVisibility::Collapsed);
}

void UNSPrototypePrimitiveWorldWidget::Configure(const int32 Level,
    const FString& RoleLabel, const FName VisualId, const FLinearColor& AccentColor,
    const bool bEnemy, const bool bSoldier)
{
    PresentedLevel = FMath::Max(1, Level);
    if (LevelText)
    {
        LevelText->SetText(FText::FromString(FString::Printf(TEXT("NV%d"), PresentedLevel)));
        LevelText->SetColorAndOpacity(FSlateColor(AccentColor));
    }
    if (RoleText)
    {
        RoleText->SetText(FText::FromString(bSoldier ? TEXT("SOLDADO") : RoleLabel.ToUpper()));
        RoleText->SetColorAndOpacity(FSlateColor(bEnemy
            ? FLinearColor(1.0f, 0.58f, 0.50f) : FLinearColor(0.82f, 0.94f, 1.0f)));
        RoleText->SetVisibility(bSoldier
            ? ESlateVisibility::Collapsed : ESlateVisibility::HitTestInvisible);
    }
    if (LevelBadge) LevelBadge->SetBrushColor(FLinearColor(
        AccentColor.R * 0.20f, AccentColor.G * 0.20f,
        AccentColor.B * 0.20f, 0.96f));
    if (DebugIdentityText)
    {
        DebugIdentityText->SetText(FText::FromName(VisualId));
        DebugIdentityText->SetVisibility(FParse::Param(FCommandLine::Get(),
            TEXT("PrimitiveDebugLabels"))
            ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
    }

    // A soldier formation can contain several bodies inside one logical cell.
    // Give each soldier a compact HUD so the formation remains readable instead
    // of drawing five full-width warrior labels on top of each other.
    auto SetCanvasGeometry = [](UWidget* Widget, const FVector2D Position,
        const FVector2D Size)
    {
        if (UCanvasPanelSlot* Slot = Widget
            ? Cast<UCanvasPanelSlot>(Widget->Slot) : nullptr)
        {
            Slot->SetPosition(Position);
            Slot->SetSize(Size);
        }
    };
    if (bSoldier)
    {
        SetCanvasGeometry(HealthBackground, FVector2D(2.0f, 2.0f),
            FVector2D(42.0f, 7.0f));
        SetCanvasGeometry(HealthBar, FVector2D(4.0f, 4.0f),
            FVector2D(38.0f, 3.0f));
        SetCanvasGeometry(ShieldBar, FVector2D(4.0f, 10.0f),
            FVector2D(38.0f, 2.0f));
        SetCanvasGeometry(LevelBadge, FVector2D(9.0f, 12.0f),
            FVector2D(28.0f, 13.0f));
        SetCanvasGeometry(LevelText, FVector2D(9.0f, 11.0f),
            FVector2D(28.0f, 13.0f));
        SetCanvasGeometry(FeedbackText, FVector2D(0.0f, -20.0f),
            FVector2D(46.0f, 18.0f));
    }
    else
    {
        SetCanvasGeometry(HealthBackground, FVector2D(8.0f, 4.0f),
            FVector2D(164.0f, 12.0f));
        SetCanvasGeometry(HealthBar, FVector2D(10.0f, 6.0f),
            FVector2D(160.0f, 8.0f));
        SetCanvasGeometry(ShieldBar, FVector2D(10.0f, 15.0f),
            FVector2D(160.0f, 4.0f));
        SetCanvasGeometry(LevelBadge, FVector2D(10.0f, 21.0f),
            FVector2D(42.0f, 20.0f));
        SetCanvasGeometry(LevelText, FVector2D(10.0f, 22.0f),
            FVector2D(42.0f, 18.0f));
        SetCanvasGeometry(FeedbackText, FVector2D(10.0f, -26.0f),
            FVector2D(160.0f, 25.0f));
    }
}

void UNSPrototypePrimitiveWorldWidget::SetVitals(const float HealthRatio,
    const float ShieldRatio)
{
    PresentedHealth = FMath::Clamp(HealthRatio, 0.0f, 1.0f);
    if (HealthBar) HealthBar->SetPercent(PresentedHealth);
    if (ShieldBar)
    {
        const float ClampedShield = FMath::Clamp(ShieldRatio, 0.0f, 1.0f);
        ShieldBar->SetPercent(ClampedShield);
        ShieldBar->SetVisibility(ClampedShield > KINDA_SMALL_NUMBER
            ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
    }
}

void UNSPrototypePrimitiveWorldWidget::ShowFeedback(const FText& Text,
    const FLinearColor& Color)
{
    if (!FeedbackText) return;
    FeedbackText->SetText(Text);
    FeedbackText->SetColorAndOpacity(FSlateColor(Color));
    FeedbackText->SetVisibility(ESlateVisibility::HitTestInvisible);
}

void UNSPrototypePrimitiveWorldWidget::ClearFeedback()
{
    if (FeedbackText) FeedbackText->SetVisibility(ESlateVisibility::Collapsed);
}
