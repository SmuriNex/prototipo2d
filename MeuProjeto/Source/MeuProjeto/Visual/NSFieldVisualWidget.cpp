#include "Visual/NSFieldVisualWidget.h"

#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/Image.h"
#include "Components/ProgressBar.h"
#include "Components/ScaleBox.h"
#include "Components/TextBlock.h"
#include "Engine/Texture2D.h"
#include "Visual/NSVisualBrush.h"
#include "Styling/CoreStyle.h"

namespace NSFieldWidget
{
    template <typename T>
    T* Add(UWidgetTree* Tree, UCanvasPanel* Canvas, const FName Name,
        const FVector2D Position, const FVector2D Size, const int32 Z)
    {
        T* Widget = Tree->ConstructWidget<T>(T::StaticClass(), Name);
        UCanvasPanelSlot* Slot = Canvas->AddChildToCanvas(Widget);
        Slot->SetPosition(Position);
        Slot->SetSize(Size);
        Slot->SetZOrder(Z);
        return Widget;
    }
}

void UNSFieldVisualWidget::NativeOnInitialized()
{
    Super::NativeOnInitialized();
    if (!WidgetTree || WidgetTree->RootWidget) return;
    RootScaleBox = WidgetTree->ConstructWidget<UScaleBox>(UScaleBox::StaticClass(), TEXT("FieldScale"));
    RootScaleBox->SetStretch(EStretch::ScaleToFit);
    RootScaleBox->SetStretchDirection(EStretchDirection::Both);
    WidgetTree->RootWidget = RootScaleBox;
    RootCanvas = WidgetTree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), TEXT("FieldRoot"));
    RootCanvas->SetVisibility(ESlateVisibility::HitTestInvisible);
    RootScaleBox->AddChild(RootCanvas);

    GlowBorder = NSFieldWidget::Add<UBorder>(WidgetTree, RootCanvas, TEXT("Glow"),
        FVector2D(8.0f, 8.0f), FVector2D(144.0f, 144.0f), 0);
    GlowBorder->SetBrushColor(FLinearColor(0.0f, 0.0f, 0.0f, 0.28f));
    GlowBorder->SetPadding(FMargin(4.0f));
    GlowBorder->SetVisibility(ESlateVisibility::Collapsed);

    // Os atlas de campo usam celulas 416x512; preservar a proporcao evita
    // deformar a silhueta entre faccoes (especialmente estruturas altas).
    StructureImage = NSFieldWidget::Add<UImage>(WidgetTree, RootCanvas, TEXT("Structure"),
        FVector2D(19.0f, 3.0f), FVector2D(122.0f, 150.0f), 1);
    HealthBar = NSFieldWidget::Add<UProgressBar>(WidgetTree, RootCanvas, TEXT("Health"),
        FVector2D(24.0f, 1.0f), FVector2D(112.0f, 7.0f), 4);
    HealthBar->SetFillColorAndOpacity(FLinearColor(0.22f, 0.80f, 0.34f));
    HealthBar->SetPercent(1.0f);

    NameLevelText = NSFieldWidget::Add<UTextBlock>(WidgetTree, RootCanvas, TEXT("NameLevel"),
        FVector2D(4.0f, 148.0f), FVector2D(152.0f, 20.0f), 4);
    NameLevelText->SetJustification(ETextJustify::Center);
    NameLevelText->SetColorAndOpacity(FSlateColor(FLinearColor(0.96f, 0.92f, 0.76f)));
    NameLevelText->SetShadowOffset(FVector2D(1.0f, 1.0f));
    NameLevelText->SetFont(FSlateFontInfo(FCoreStyle::GetDefaultFont(), 8));

    ActiveText = NSFieldWidget::Add<UTextBlock>(WidgetTree, RootCanvas, TEXT("Active"),
        FVector2D(15.0f, 122.0f), FVector2D(130.0f, 20.0f), 5);
    ActiveText->SetText(NSLOCTEXT("NSVisual", "FieldActive", "ATIVO"));
    ActiveText->SetJustification(ETextJustify::Center);
    ActiveText->SetVisibility(ESlateVisibility::Collapsed);
    ActiveText->SetFont(FSlateFontInfo(FCoreStyle::GetDefaultFont(), 9));

    AuraText = NSFieldWidget::Add<UTextBlock>(WidgetTree, RootCanvas, TEXT("Aura"),
        FVector2D(20.0f, 105.0f), FVector2D(120.0f, 18.0f), 5);
    AuraText->SetJustification(ETextJustify::Center);
    AuraText->SetColorAndOpacity(FSlateColor(FLinearColor(0.38f, 0.90f, 1.0f)));
    AuraText->SetFont(FSlateFontInfo(FCoreStyle::GetDefaultFont(), 7));
    AuraText->SetVisibility(ESlateVisibility::Collapsed);
}

void UNSFieldVisualWidget::SetAuraRadius(const float Radius)
{
    if (!AuraText) return;
    AuraText->SetText(FText::FromString(FString::Printf(TEXT("AURA %.1f"), Radius)));
    AuraText->SetVisibility(Radius > 0.0f
        ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
}

void UNSFieldVisualWidget::Configure(const FNSVisualRegion& Region, const FText& Name,
    const int32 Level)
{
    CurrentRegion = Region;
    Accent = Region.Accent;
    if (StructureImage && Region.Texture)
    {
        NSVisualBrush::ApplyRegion(StructureImage, Region);
    }
    if (GlowBorder)
        GlowBorder->SetBrushColor(FLinearColor(Accent.R, Accent.G, Accent.B, 0.18f));
    if (NameLevelText)
        NameLevelText->SetText(FText::Format(NSLOCTEXT("NSVisual", "FieldNameLevel", "{0} • NV{1}"),
            Name, FText::AsNumber(Level)));
    if (ActiveText)
    {
        ActiveText->SetText(NSLOCTEXT("NSVisual", "FieldActive", "ATIVO"));
        ActiveText->SetColorAndOpacity(FSlateColor(Accent));
    }
}

FString UNSFieldVisualWidget::BuildSpriteArtifactDiagnostic() const
{
    const UTexture2D* Texture = CurrentRegion.Texture;
    const FVector2D TextureSize(Texture ? Texture->GetSizeX() : 0,
        Texture ? Texture->GetSizeY() : 0);
    const FVector2D SourceMin(CurrentRegion.UVMin.X * TextureSize.X,
        CurrentRegion.UVMin.Y * TextureSize.Y);
    const FVector2D SourceMax(CurrentRegion.UVMax.X * TextureSize.X,
        CurrentRegion.UVMax.Y * TextureSize.Y);
    int32 VisibleChildren = 0;
    const int32 ChildCount = RootCanvas ? RootCanvas->GetChildrenCount() : 0;
    for (int32 Index = 0; RootCanvas && Index < ChildCount; ++Index)
    {
        const UWidget* Child = RootCanvas->GetChildAt(Index);
        VisibleChildren += Child && Child->GetVisibility() != ESlateVisibility::Collapsed;
    }
    return FString::Printf(
        TEXT("Texture=%s Presentation=UMGAtlasRegion Frame=0 SourceRect=(%.0f,%.0f)-(%.0f,%.0f) TextureSize=%.0fx%.0f Pivot=(0.50,0.82) Scale=(1.00,1.00) Direction=None Material=SlateTextureBrush WidgetChildren=%d VisibleChildren=%d BodyVisible=%s Fallback=%s"),
        Texture ? *Texture->GetName() : TEXT("None"), SourceMin.X, SourceMin.Y,
        SourceMax.X, SourceMax.Y, TextureSize.X, TextureSize.Y, ChildCount,
        VisibleChildren, StructureImage &&
            StructureImage->GetVisibility() != ESlateVisibility::Collapsed
                ? TEXT("true") : TEXT("false"),
        CurrentRegion.bFallback ? TEXT("true") : TEXT("false"));
}

void UNSFieldVisualWidget::SetHealth(const float Ratio)
{
    const float SafeRatio = FMath::Clamp(Ratio, 0.0f, 1.0f);
    if (HealthBar) HealthBar->SetPercent(SafeRatio);
    if (StructureImage)
    {
        StructureImage->SetRenderOpacity(SafeRatio > 0.0f ? 1.0f : 0.32f);
        StructureImage->SetColorAndOpacity(SafeRatio > 0.0f
            ? FLinearColor::White : FLinearColor(0.18f, 0.18f, 0.18f, 1.0f));
    }
    if (ActiveText && SafeRatio > 0.0f && ActiveText->GetText().ToString() == TEXT("DESTRUIDO"))
    {
        ActiveText->SetText(NSLOCTEXT("NSVisual", "FieldActive", "ATIVO"));
        ActiveText->SetColorAndOpacity(FSlateColor(Accent));
        ActiveText->SetVisibility(ESlateVisibility::Collapsed);
    }
    if (ActiveText && SafeRatio <= 0.0f)
    {
        ActiveText->SetText(NSLOCTEXT("NSVisual", "FieldDestroyed", "DESTRUIDO"));
        ActiveText->SetColorAndOpacity(FSlateColor(FLinearColor(0.95f, 0.22f, 0.12f)));
        ActiveText->SetVisibility(ESlateVisibility::HitTestInvisible);
    }
}

void UNSFieldVisualWidget::SetStructural(const bool bStructural)
{
    if (HealthBar)
        HealthBar->SetVisibility(bStructural
            ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
}

void UNSFieldVisualWidget::SetActive(const bool bActive, const float DeltaSeconds)
{
    Elapsed += DeltaSeconds;
    if (ActiveText && ActiveText->GetText().ToString() != TEXT("DESTRUIDO"))
        ActiveText->SetVisibility(bActive ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
    if (PulseTime > 0.0f) PulseTime = FMath::Max(0.0f, PulseTime - DeltaSeconds);
    const float Pulse = PulseTime > 0.0f
        ? 1.0f + FMath::Sin((1.0f - PulseTime / 0.45f) * PI) * 0.18f
        : (bActive ? 1.0f + FMath::Sin(Elapsed * 4.0f) * 0.025f : 1.0f);
    if (StructureImage) StructureImage->SetRenderScale(FVector2D(Pulse, Pulse));
    if (GlowBorder)
    {
        const float Alpha = bSelected ? 0.55f
            : (bActive ? 0.20f + 0.12f * FMath::Sin(Elapsed * 4.0f) : 0.12f);
        GlowBorder->SetBrushColor(bSelected
            ? FLinearColor(1.0f, 0.78f, 0.18f, Alpha)
            : FLinearColor(Accent.R, Accent.G, Accent.B, Alpha));
        GlowBorder->SetVisibility((bSelected || bActive || PulseTime > 0.0f)
            ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
    }
}

void UNSFieldVisualWidget::SetSelected(const bool bNewSelected)
{
    bSelected = bNewSelected;
}

void UNSFieldVisualWidget::TriggerPulse()
{
    PulseTime = 0.45f;
}
