#include "UI/NSMainMenuWidget.h"

#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/Button.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/TextBlock.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Settings/NSGameSettingsSubsystem.h"
#include "Styling/CoreStyle.h"
#include "UI/NSSettingsWidget.h"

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

    for (int32 Index = 0; Index < 4; ++Index)
    {
        const float Top = 0.36f + Index * 0.105f;
        UButton* Button = NSMainMenu::Add<UButton>(WidgetTree, RootCanvas,
            *FString::Printf(TEXT("MenuButton%d"), Index),
            FAnchors(0.11f, Top, 0.39f, Top + 0.074f), FMargin(0), 3);
        Button->SetBackgroundColor(Index == 1
            ? FLinearColor(0.72f, 0.47f, 0.12f, 1.0f)
            : FLinearColor(0.09f, 0.16f, 0.20f, 1.0f));
        UTextBlock* Label = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
        Label->SetJustification(ETextJustify::Center);
        Label->SetColorAndOpacity(FSlateColor(FLinearColor::White));
        Label->SetFont(FSlateFontInfo(FCoreStyle::GetDefaultFont(), 14));
        Button->AddChild(Label);
        MenuButtons.Add(Button);
        MenuButtonTexts.Add(Label);
    }
    MenuButtons[0]->OnClicked.AddDynamic(this, &UNSMainMenuWidget::HandleCampaign);
    MenuButtons[1]->OnClicked.AddDynamic(this, &UNSMainMenuWidget::HandleMultiplayer);
    MenuButtons[2]->OnClicked.AddDynamic(this, &UNSMainMenuWidget::HandleSettings);
    MenuButtons[3]->OnClicked.AddDynamic(this, &UNSMainMenuWidget::HandleExit);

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

    PlayLocalButton = NSMainMenu::Add<UButton>(WidgetTree, RootCanvas,
        TEXT("PlayLocalButton"), FAnchors(0.56f, 0.68f, 0.81f, 0.75f), FMargin(0), 4);
    PlayLocalButton->SetBackgroundColor(FLinearColor(0.72f, 0.47f, 0.12f, 1.0f));
    PlayLocalButtonText = WidgetTree->ConstructWidget<UTextBlock>(
        UTextBlock::StaticClass(), TEXT("PlayLocalButtonText"));
    PlayLocalButtonText->SetJustification(ETextJustify::Center);
    PlayLocalButtonText->SetColorAndOpacity(FSlateColor(FLinearColor::White));
    PlayLocalButtonText->SetFont(FSlateFontInfo(FCoreStyle::GetDefaultFont(), 14));
    PlayLocalButton->SetContent(PlayLocalButtonText);
    PlayLocalButton->OnClicked.AddDynamic(this, &UNSMainMenuWidget::HandlePlay);

    SettingsWidget = NSMainMenu::Add<UNSSettingsWidget>(WidgetTree, RootCanvas,
        TEXT("SettingsWidget"), FAnchors(0.0f, 0.0f, 1.0f, 1.0f), FMargin(0), 20);
    SettingsWidget->OnClosed.AddDynamic(this, &UNSMainMenuWidget::HandleSettingsClosed);
    RefreshLocalizedMenu();
}

bool UNSMainMenuWidget::IsProductMenuReady() const
{
    return RootCanvas && TitleText && PageHeading && PageBody && MenuButtons.Num() == 4 &&
        MenuButtons.ContainsByPredicate([](const UButton* Button) { return Button != nullptr; }) &&
        PlayLocalButton && SettingsWidget && SettingsWidget->IsSettingsReady();
}

void UNSMainMenuWidget::ShowInformation(const FText& Heading, const FText& Body)
{
    if (PageHeading) PageHeading->SetText(Heading);
    if (PageBody) PageBody->SetText(Body);
}

void UNSMainMenuWidget::HandlePlay()
{ UGameplayStatics::OpenLevel(this, TEXT("/Game/Core/L_Board25D_Prototype")); }

void UNSMainMenuWidget::HandleCampaign()
{
    const bool bEnglish = GetGameInstance() &&
        GetGameInstance()->GetSubsystem<UNSGameSettingsSubsystem>()->IsEnglish();
    ShowInformation(FText::FromString(bEnglish ? TEXT("CAMPAIGN") : TEXT("CAMPANHA")),
        FText::FromString(bEnglish
            ? TEXT("Campaign content is planned for a future phase. This option is already reserved in the main flow.")
            : TEXT("O conteúdo da Campanha está planejado para uma fase futura. Esta opção já está reservada no fluxo principal.")));
    if (PlayLocalButton) PlayLocalButton->SetVisibility(ESlateVisibility::Collapsed);
}

void UNSMainMenuWidget::HandleMultiplayer()
{
    const bool bEnglish = GetGameInstance() &&
        GetGameInstance()->GetSubsystem<UNSGameSettingsSubsystem>()->IsEnglish();
    ShowInformation(FText::FromString(bEnglish ? TEXT("MULTIPLAYER") : TEXT("MULTIPLAYER")),
        FText::FromString(bEnglish
            ? TEXT("Online multiplayer is planned. The current playable mode is a local match against seven bots.")
            : TEXT("O multiplayer online está planejado. O modo jogável atual é uma partida local contra sete bots.")));
    if (PlayLocalButton) PlayLocalButton->SetVisibility(ESlateVisibility::Visible);
}

bool UNSMainMenuWidget::TriggerPlayForAutomation()
{
    if (!IsProductMenuReady()) return false;
    // Percorre a mesma hierarquia visível usada pelo jogador: abre a área de
    // Multiplayer e dispara o botão de partida local já ligado a HandlePlay.
    HandleMultiplayer();
    if (!PlayLocalButton ||
        PlayLocalButton->GetVisibility() != ESlateVisibility::Visible)
    {
        return false;
    }
    PlayLocalButton->OnClicked.Broadcast();
    return true;
}

void UNSMainMenuWidget::HandleSettings()
{ if (SettingsWidget) SettingsWidget->Open(TEXT("Audio")); }

void UNSMainMenuWidget::HandleSettingsClosed()
{ RefreshLocalizedMenu(); }

bool UNSMainMenuWidget::TriggerSettingsForAutomation(const FName InitialTab)
{
    if (!IsProductMenuReady() || !SettingsWidget) return false;
    SettingsWidget->Open(InitialTab);
    return SettingsWidget->GetVisibility() == ESlateVisibility::Visible;
}

bool UNSMainMenuWidget::IsSettingsVisibleForAutomation() const
{
    return SettingsWidget && SettingsWidget->GetVisibility() == ESlateVisibility::Visible &&
        SettingsWidget->IsSettingsReady();
}

void UNSMainMenuWidget::RefreshLocalizedMenu()
{
    if (MenuButtonTexts.Num() != 4 || !PlayLocalButtonText) return;
    const UNSGameSettingsSubsystem* Settings = GetGameInstance()
        ? GetGameInstance()->GetSubsystem<UNSGameSettingsSubsystem>() : nullptr;
    const bool bEnglish = Settings && Settings->IsEnglish();
    const TCHAR* PortugueseLabels[] = {TEXT("CAMPANHA"), TEXT("MULTIPLAYER"),
        TEXT("CONFIGURAÇÕES"), TEXT("SAIR")};
    const TCHAR* EnglishLabels[] = {TEXT("CAMPAIGN"), TEXT("MULTIPLAYER"),
        TEXT("SETTINGS"), TEXT("EXIT")};
    for (int32 Index = 0; Index < 4; ++Index)
        MenuButtonTexts[Index]->SetText(FText::FromString(
            bEnglish ? EnglishLabels[Index] : PortugueseLabels[Index]));
    PlayLocalButtonText->SetText(FText::FromString(
        bEnglish ? TEXT("PLAY LOCAL MATCH") : TEXT("JOGAR PARTIDA LOCAL")));
    ShowInformation(FText::FromString(bEnglish ? TEXT("COLLISION IMMINENT") :
        TEXT("COLISÃO IMINENTE")), FText::FromString(bEnglish
        ? TEXT("Choose Multiplayer to enter the current local prototype, select a faction and face seven bots.")
        : TEXT("Escolha Multiplayer para entrar no protótipo local atual, selecionar uma Facção e enfrentar sete bots.")));
    PlayLocalButton->SetVisibility(ESlateVisibility::Visible);
}

void UNSMainMenuWidget::HandleExit()
{ UKismetSystemLibrary::QuitGame(this, GetOwningPlayer(), EQuitPreference::Quit, false); }
