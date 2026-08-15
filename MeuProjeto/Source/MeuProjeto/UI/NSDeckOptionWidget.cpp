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

    FString RoleLabel(const ENSCombatRole Role)
    {
        switch (Role)
        {
        case ENSCombatRole::Tank: return TEXT("TANQUE");
        case ENSCombatRole::Assassin: return TEXT("ASSASSINO");
        case ENSCombatRole::Ranged: return TEXT("DISTÂNCIA");
        case ENSCombatRole::Bruiser: return TEXT("BRIGA");
        case ENSCombatRole::Support: return TEXT("SUPORTE");
        case ENSCombatRole::Disruptor: return TEXT("CONTROLE");
        case ENSCombatRole::AntiTank: return TEXT("ANTITANQUE");
        default: return FString();
        }
    }

    FString RoleLabelV2(const ENSWarriorRole Role)
    {
        switch (Role)
        {
        case ENSWarriorRole::Tank: return TEXT("TANQUE");
        case ENSWarriorRole::Duelist: return TEXT("DUELISTA");
        case ENSWarriorRole::Assassin: return TEXT("ASSASSINO");
        case ENSWarriorRole::Support: return TEXT("SUPORTE");
        case ENSWarriorRole::Marksman: return TEXT("ATIRADOR");
        default: return FString();
        }
    }

    void DescribeDeckCards(const TArray<const FNSCardDefinition*>& Cards, FString& OutStyle,
        FString& OutContents)
    {
        int32 WarriorCount = 0;
        TArray<FString> RoleLabels;
        TArray<FString> WarriorNames;
        for (const FNSCardDefinition* Card : Cards)
        {
            if (!Card) continue;
            if (Card->Type == ENSCardType::Warrior)
            {
                ++WarriorCount;
                if (WarriorNames.Num() < 5) WarriorNames.Add(Card->DisplayName);
                const FString V2Label = RoleLabelV2(Card->PrimaryRole);
                const FString LegacyLabel = RoleLabel(Card->CombatRole);
                const FString& Label = !V2Label.IsEmpty() ? V2Label : LegacyLabel;
                if (!Label.IsEmpty() && !RoleLabels.Contains(Label) && RoleLabels.Num() < 3)
                    RoleLabels.Add(Label);
            }
        }
        OutStyle = RoleLabels.IsEmpty()
            ? TEXT("ESTRATÉGIA • ADAPTAÇÃO • PRESSÃO")
            : FString::Join(RoleLabels, TEXT(" • "));
        const FString Names = WarriorNames.IsEmpty()
            ? TEXT("Pool em configuração") : FString::Join(WarriorNames, TEXT(" • "));
        OutContents = FString::Printf(TEXT("%d GUERREIROS\n%s"), WarriorCount, *Names);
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

void UNSDeckOptionWidget::Configure(const FNSDeckDefinition& Deck,
    const TArray<const FNSCardDefinition*>& Cards, UTexture2D* ArenaTexture,
    const FLinearColor& InAccent, const bool bHovered)
{
    const FLinearColor Accent = InAccent.A > KINDA_SMALL_NUMBER
        ? InAccent : FLinearColor(0.66f, 0.76f, 0.78f);
    FString StyleText;
    FString ContentsText;
    NSDeckOption::DescribeDeckCards(Cards, StyleText, ContentsText);
    if (Deck.Theme == ENSDeckTheme::PowerfulFamily)
    {
        // Identidade obrigatoria da faccao: a selecao deve avisar antes da
        // partida que Poderosa Familia e a Mafia dos Ratos, e nao humanos.
        StyleText = TEXT("MÁFIA DOS RATOS • HIERARQUIA • EMBOSCADA");
    }

    // O painel e reutilizado por uma selecao dinamica (1 a 4 faccoes). Ajustar
    // os filhos ao retangulo real evita que o quarto card seja cortado ou que
    // textos de uma opcao invadam a vizinha em 16:9.
    FVector2D PanelSize(600.0f, 320.0f);
    if (const UCanvasPanelSlot* HostSlot = Cast<UCanvasPanelSlot>(Slot))
    {
        PanelSize = HostSlot->GetSize();
    }
    const auto PlaceInPanel = [PanelSize](UWidget* Widget, const FVector2D& MinRatio,
        const FVector2D& SizeRatio)
    {
        if (UCanvasPanelSlot* ChildSlot = Widget
            ? Cast<UCanvasPanelSlot>(Widget->Slot) : nullptr)
        {
            ChildSlot->SetPosition(PanelSize * MinRatio);
            ChildSlot->SetSize(PanelSize * SizeRatio);
        }
    };
    PlaceInPanel(Frame, FVector2D::ZeroVector, FVector2D(1.0f, 1.0f));
    PlaceInPanel(Preview, FVector2D(0.008f, 0.012f), FVector2D(0.984f, 0.976f));
    PlaceInPanel(Shade, FVector2D(0.008f, 0.012f), FVector2D(0.984f, 0.976f));
    PlaceInPanel(Title, FVector2D(0.05f, 0.045f), FVector2D(0.90f, 0.12f));
    PlaceInPanel(Style, FVector2D(0.05f, 0.16f), FVector2D(0.90f, 0.09f));
    PlaceInPanel(BaseName, FVector2D(0.05f, 0.59f), FVector2D(0.90f, 0.09f));
    PlaceInPanel(Contents, FVector2D(0.08f, 0.68f), FVector2D(0.84f, 0.15f));
    PlaceInPanel(ChooseButton, FVector2D(0.20f, 0.86f), FVector2D(0.60f, 0.11f));

    if (Frame) Frame->SetBrushColor(bHovered ? FLinearColor::White : Accent);
    if (Preview && ArenaTexture) Preview->SetBrushFromTexture(ArenaTexture, true);
    if (Title) Title->SetText(FText::FromString(Deck.DisplayName.ToUpper()));
    if (Style)
    {
        Style->SetText(FText::FromString(StyleText));
        Style->SetColorAndOpacity(FSlateColor(Accent));
    }
    if (BaseName) BaseName->SetText(FText::FromString(TEXT("BASE: ") + Deck.BaseName));
    if (Contents) Contents->SetText(FText::FromString(ContentsText));
    if (ChooseButton) ChooseButton->SetBrushColor(bHovered
        ? Accent : FLinearColor(0.035f, 0.045f, 0.052f, 0.94f));
    FWidgetTransform Transform;
    Transform.Scale = bHovered ? FVector2D(1.025f, 1.025f) : FVector2D(1.0f, 1.0f);
    SetRenderTransformPivot(FVector2D(0.5f, 0.5f));
    SetRenderTransform(Transform);
}
