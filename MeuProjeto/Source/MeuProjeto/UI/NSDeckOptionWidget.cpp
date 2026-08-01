#include "UI/NSDeckOptionWidget.h"

#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/Image.h"
#include "Components/TextBlock.h"
#include "Styling/CoreStyle.h"

namespace NSDeckOption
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

void UNSDeckOptionWidget::NativeOnInitialized()
{
    Super::NativeOnInitialized();
    if (!WidgetTree || WidgetTree->RootWidget) return;
    RootCanvas = WidgetTree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), TEXT("DeckOptionRoot"));
    RootCanvas->SetVisibility(ESlateVisibility::HitTestInvisible);
    WidgetTree->RootWidget = RootCanvas;
    Frame = NSDeckOption::Add<UBorder>(WidgetTree, RootCanvas, TEXT("Frame"),
        FVector2D(0.0f, 0.0f), FVector2D(600.0f, 540.0f), 0);
    Frame->SetPadding(FMargin(5.0f));
    Preview = NSDeckOption::Add<UImage>(WidgetTree, RootCanvas, TEXT("Preview"),
        FVector2D(5.0f, 5.0f), FVector2D(590.0f, 530.0f), 1);
    Shade = NSDeckOption::Add<UBorder>(WidgetTree, RootCanvas, TEXT("Shade"),
        FVector2D(5.0f, 5.0f), FVector2D(590.0f, 530.0f), 2);
    Shade->SetBrushColor(FLinearColor(0.01f, 0.015f, 0.02f, 0.56f));

    Title = NSDeckOption::Add<UTextBlock>(WidgetTree, RootCanvas, TEXT("Title"),
        FVector2D(25.0f, 24.0f), FVector2D(550.0f, 48.0f), 3);
    Title->SetJustification(ETextJustify::Center);
    Title->SetColorAndOpacity(FSlateColor(FLinearColor(1.0f, 0.94f, 0.76f)));
    Title->SetFont(FSlateFontInfo(FCoreStyle::GetDefaultFont(), 18));
    Style = NSDeckOption::Add<UTextBlock>(WidgetTree, RootCanvas, TEXT("Style"),
        FVector2D(25.0f, 75.0f), FVector2D(550.0f, 30.0f), 3);
    Style->SetJustification(ETextJustify::Center);
    Style->SetFont(FSlateFontInfo(FCoreStyle::GetDefaultFont(), 12));
    BaseName = NSDeckOption::Add<UTextBlock>(WidgetTree, RootCanvas, TEXT("BaseName"),
        FVector2D(25.0f, 315.0f), FVector2D(550.0f, 34.0f), 3);
    BaseName->SetJustification(ETextJustify::Center);
    BaseName->SetFont(FSlateFontInfo(FCoreStyle::GetDefaultFont(), 12));
    Contents = NSDeckOption::Add<UTextBlock>(WidgetTree, RootCanvas, TEXT("Contents"),
        FVector2D(60.0f, 350.0f), FVector2D(480.0f, 92.0f), 3);
    Contents->SetAutoWrapText(true);
    Contents->SetJustification(ETextJustify::Center);
    Contents->SetColorAndOpacity(FSlateColor(FLinearColor(0.86f, 0.87f, 0.82f)));
    Contents->SetFont(FSlateFontInfo(FCoreStyle::GetDefaultFont(), 10));

    ChooseButton = NSDeckOption::Add<UBorder>(WidgetTree, RootCanvas, TEXT("ChooseButton"),
        FVector2D(120.0f, 458.0f), FVector2D(360.0f, 54.0f), 4);
    ChooseButton->SetPadding(FMargin(4.0f));
    ChooseText = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("ChooseText"));
    ChooseText->SetText(NSLOCTEXT("NSVisual", "ChooseFaction", "ESCOLHER ESTA FACÇÃO"));
    ChooseText->SetJustification(ETextJustify::Center);
    ChooseText->SetColorAndOpacity(FSlateColor(FLinearColor(1.0f, 0.96f, 0.84f)));
    ChooseText->SetFont(FSlateFontInfo(FCoreStyle::GetDefaultFont(), 11));
    ChooseButton->SetContent(ChooseText);
}

void UNSDeckOptionWidget::Configure(const ENSDeckTheme Theme, UTexture2D* ArenaTexture,
    const bool bHovered)
{
    const bool bSteam = Theme == ENSDeckTheme::SteamAge;
    const FLinearColor Accent = bSteam
        ? FLinearColor(0.18f, 0.78f, 0.90f)
        : FLinearColor(0.96f, 0.68f, 0.16f);
    if (Frame) Frame->SetBrushColor(bHovered ? FLinearColor::White : Accent);
    if (Preview && ArenaTexture) Preview->SetBrushFromTexture(ArenaTexture, true);
    if (Title) Title->SetText(bSteam
        ? NSLOCTEXT("NSVisual", "SteamDeck", "ERA DO VAPOR")
        : NSLOCTEXT("NSVisual", "PharaohDeck", "TERRAS DO FARAÓ"));
    if (Style)
    {
        Style->SetText(bSteam
            ? NSLOCTEXT("NSVisual", "SteamStyle", "ARMADURA • PRESSÃO • ARTILHARIA")
            : NSLOCTEXT("NSVisual", "PharaohStyle", "VELOCIDADE • MAGIA • CONTROLE"));
        Style->SetColorAndOpacity(FSlateColor(Accent));
    }
    if (BaseName) BaseName->SetText(bSteam
        ? NSLOCTEXT("NSVisual", "SteamBase", "BASE: CASA DE MÁQUINAS")
        : NSLOCTEXT("NSVisual", "PharaohBase", "BASE: PIRÂMIDE INCOMPLETA"));
    if (Contents) Contents->SetText(bSteam
        ? NSLOCTEXT("NSVisual", "SteamContents",
            "Operário • Fuzileiro • Soldador • Guarda-Chaves • Colosso\nPool temático com raridades ponderadas")
        : NSLOCTEXT("NSVisual", "PharaohContents",
            "Bastet • Medjay • Sacerdote de Rá • Carruagem • Arqueiro\nPool temático com raridades ponderadas"));
    if (ChooseButton) ChooseButton->SetBrushColor(bHovered
        ? Accent : FLinearColor(0.035f, 0.045f, 0.052f, 0.94f));
    FWidgetTransform Transform;
    Transform.Scale = bHovered ? FVector2D(1.025f, 1.025f) : FVector2D(1.0f, 1.0f);
    SetRenderTransformPivot(FVector2D(0.5f, 0.5f));
    SetRenderTransform(Transform);
}
