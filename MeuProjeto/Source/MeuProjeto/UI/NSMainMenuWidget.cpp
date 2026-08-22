#include "UI/NSMainMenuWidget.h"

#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/Button.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/TextBlock.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Styling/CoreStyle.h"

namespace NSMainMenu
{
    template <typename T>
    T* Add(UWidgetTree* Tree, UCanvasPanel* Parent, const FName Name,
        const FAnchors Anchors, const FMargin Offsets, const int32 Z)
    {
        T* Widget = Tree->ConstructWidget<T>(T::StaticClass(), Name);
        UCanvasPanelSlot* Slot = Parent->AddChildToCanvas(Widget);
        Slot->SetAnchors(Anchors);
        Slot->SetOffsets(Offsets);
        Slot->SetZOrder(Z);
        return Widget;
    }
}

void UNSMainMenuWidget::NativeOnInitialized()
{
    Super::NativeOnInitialized();
    if (!WidgetTree || WidgetTree->RootWidget) return;
    RootCanvas = WidgetTree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), TEXT("MainMenuRoot"));
    WidgetTree->RootWidget = RootCanvas;

    UBorder* Background = NSMainMenu::Add<UBorder>(WidgetTree, RootCanvas, TEXT("Background"),
        FAnchors(0, 0, 1, 1), FMargin(0), 0);
    Background->SetBrushColor(FLinearColor(0.008f, 0.018f, 0.030f, 1.0f));
    const FLinearColor FactionColors[4] = {
        FLinearColor(0.84f, 0.57f, 0.18f, 0.75f), FLinearColor(0.16f, 0.72f, 0.84f, 0.75f),
        FLinearColor(0.23f, 0.45f, 0.82f, 0.75f), FLinearColor(0.66f, 0.15f, 0.22f, 0.75f) };
    for (int32 Index = 0; Index < 4; ++Index)
    {
        UBorder* Stripe = NSMainMenu::Add<UBorder>(WidgetTree, RootCanvas,
            *FString::Printf(TEXT("FactionStripe%d"), Index),
            FAnchors(Index * 0.25f, 0.0f, (Index + 1) * 0.25f, 0.0f), FMargin(0, 0, 0, 5), 1);
        Stripe->SetBrushColor(FactionColors[Index]);
    }
    TitleText = NSMainMenu::Add<UTextBlock>(WidgetTree, RootCanvas, TEXT("GameTitle"),
        FAnchors(0.08f, 0.10f, 0.92f, 0.22f), FMargin(0), 2);
    TitleText->SetText(FText::FromString(TEXT("DIMENSIONAL COLLISION")));
    TitleText->SetJustification(ETextJustify::Center);
    TitleText->SetColorAndOpacity(FSlateColor(FLinearColor(0.98f, 0.88f, 0.60f)));
    TitleText->SetFont(FSlateFontInfo(FCoreStyle::GetDefaultFont(), 38));
    UTextBlock* Subtitle = NSMainMenu::Add<UTextBlock>(WidgetTree, RootCanvas, TEXT("Subtitle"),
        FAnchors(0.16f, 0.225f, 0.84f, 0.28f), FMargin(0), 2);
    Subtitle->SetText(FText::FromString(TEXT("QUATRO ERAS. UMA ARENA. UM ÚLTIMO SOBREVIVENTE.")));
    Subtitle->SetJustification(ETextJustify::Center);
    Subtitle->SetColorAndOpacity(FSlateColor(FLinearColor(0.55f, 0.72f, 0.78f)));
    Subtitle->SetFont(FSlateFontInfo(FCoreStyle::GetDefaultFont(), 13));

    const TCHAR* Labels[] = { TEXT("JOGAR"), TEXT("TUTORIAL"), TEXT("ESTATÍSTICAS"),
        TEXT("CONFIGURAÇÕES"), TEXT("CRÉDITOS"), TEXT("SAIR") };
    for (int32 Index = 0; Index < 6; ++Index)
    {
        const float Top = 0.34f + Index * 0.075f;
        UButton* Button = NSMainMenu::Add<UButton>(WidgetTree, RootCanvas,
            *FString::Printf(TEXT("MenuButton%d"), Index),
            FAnchors(0.11f, Top, 0.39f, Top + 0.058f), FMargin(0), 3);
        Button->SetBackgroundColor(Index == 0
            ? FLinearColor(0.72f, 0.47f, 0.12f, 1.0f) : FLinearColor(0.09f, 0.16f, 0.20f, 1.0f));
        UTextBlock* Label = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
        Label->SetText(FText::FromString(Labels[Index]));
        Label->SetJustification(ETextJustify::Center);
        Label->SetColorAndOpacity(FSlateColor(FLinearColor::White));
        Label->SetFont(FSlateFontInfo(FCoreStyle::GetDefaultFont(), 14));
        Button->AddChild(Label);
        MenuButtons.Add(Button);
    }
    MenuButtons[0]->OnClicked.AddDynamic(this, &UNSMainMenuWidget::HandlePlay);
    MenuButtons[1]->OnClicked.AddDynamic(this, &UNSMainMenuWidget::HandleTutorial);
    MenuButtons[2]->OnClicked.AddDynamic(this, &UNSMainMenuWidget::HandleStatistics);
    MenuButtons[3]->OnClicked.AddDynamic(this, &UNSMainMenuWidget::HandleSettings);
    MenuButtons[4]->OnClicked.AddDynamic(this, &UNSMainMenuWidget::HandleCredits);
    MenuButtons[5]->OnClicked.AddDynamic(this, &UNSMainMenuWidget::HandleExit);

    UBorder* InfoPanel = NSMainMenu::Add<UBorder>(WidgetTree, RootCanvas, TEXT("InfoPanel"),
        FAnchors(0.48f, 0.34f, 0.89f, 0.785f), FMargin(0), 2);
    InfoPanel->SetBrushColor(FLinearColor(0.035f, 0.075f, 0.10f, 0.96f));
    PageHeading = NSMainMenu::Add<UTextBlock>(WidgetTree, RootCanvas, TEXT("PageHeading"),
        FAnchors(0.52f, 0.39f, 0.85f, 0.45f), FMargin(0), 3);
    PageHeading->SetJustification(ETextJustify::Center);
    PageHeading->SetFont(FSlateFontInfo(FCoreStyle::GetDefaultFont(), 18));
    PageHeading->SetColorAndOpacity(FSlateColor(FLinearColor(0.98f, 0.84f, 0.50f)));
    PageBody = NSMainMenu::Add<UTextBlock>(WidgetTree, RootCanvas, TEXT("PageBody"),
        FAnchors(0.525f, 0.48f, 0.845f, 0.72f), FMargin(0), 3);
    PageBody->SetJustification(ETextJustify::Center);
    PageBody->SetAutoWrapText(true);
    PageBody->SetFont(FSlateFontInfo(FCoreStyle::GetDefaultFont(), 13));
    PageBody->SetColorAndOpacity(FSlateColor(FLinearColor(0.78f, 0.84f, 0.85f)));
    ShowInformation(FText::FromString(TEXT("COLISÃO IMINENTE")),
        FText::FromString(TEXT("Escolha uma Facção, construa sua formação e sobreviva a sete rivais.")));
}

bool UNSMainMenuWidget::IsProductMenuReady() const
{
    return RootCanvas && TitleText && PageHeading && PageBody && MenuButtons.Num() == 6 &&
        MenuButtons.ContainsByPredicate([](const UButton* Button) { return Button != nullptr; });
}

void UNSMainMenuWidget::ShowInformation(const FText& Heading, const FText& Body)
{
    if (PageHeading) PageHeading->SetText(Heading);
    if (PageBody) PageBody->SetText(Body);
}

void UNSMainMenuWidget::HandlePlay()
{ UGameplayStatics::OpenLevel(this, TEXT("/Game/Core/L_Board25D_Prototype")); }

void UNSMainMenuWidget::HandleTutorial()
{ UGameplayStatics::OpenLevel(this, TEXT("/Game/Core/L_Board25D_Prototype"), true, TEXT("Tutorial=1")); }

bool UNSMainMenuWidget::TriggerPlayForAutomation()
{
    if (!IsProductMenuReady()) return false;
    HandlePlay();
    return true;
}

void UNSMainMenuWidget::HandleStatistics()
{ ShowInformation(FText::FromString(TEXT("ESTATÍSTICAS")), FText::FromString(TEXT("Histórico local de partidas e desempenho. Esta área será conectada à telemetria no Marco M."))); }

void UNSMainMenuWidget::HandleSettings()
{ ShowInformation(FText::FromString(TEXT("CONFIGURAÇÕES")), FText::FromString(TEXT("Áudio, vídeo, interface e gameplay serão persistidos no Marco I."))); }

void UNSMainMenuWidget::HandleCredits()
{ ShowInformation(FText::FromString(TEXT("CRÉDITOS")), FText::FromString(TEXT("DIMENSIONAL COLLISION\nDesenvolvimento NexPoint\nProtótipo Unreal Engine 5"))); }

void UNSMainMenuWidget::HandleExit()
{ UKismetSystemLibrary::QuitGame(this, GetOwningPlayer(), EQuitPreference::Quit, false); }
