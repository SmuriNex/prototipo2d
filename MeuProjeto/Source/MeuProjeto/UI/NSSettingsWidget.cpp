#include "UI/NSSettingsWidget.h"

#include "Audio/NSPrototypeAudioSubsystem.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/Button.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/CheckBox.h"
#include "Components/ComboBoxString.h"
#include "Components/Slider.h"
#include "Components/TextBlock.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "Settings/NSGameSettingsSubsystem.h"
#include "Styling/CoreStyle.h"

namespace NSSettingsUI
{
    template <typename T>
    T* Add(UWidgetTree* Tree, UCanvasPanel* Parent, const FName Name,
        const FAnchors Anchors, const int32 Z = 0)
    {
        T* Widget = Tree->ConstructWidget<T>(T::StaticClass(), Name);
        UCanvasPanelSlot* Slot = Parent->AddChildToCanvas(Widget);
        Slot->SetAnchors(Anchors);
        Slot->SetOffsets(FMargin(0.0f));
        Slot->SetZOrder(Z);
        return Widget;
    }

    UTextBlock* AddText(UWidgetTree* Tree, UCanvasPanel* Parent, const FName Name,
        const FAnchors Anchors, const int32 FontSize, const ETextJustify::Type Justification,
        const FLinearColor Color, const int32 Z = 2)
    {
        UTextBlock* Text = Add<UTextBlock>(Tree, Parent, Name, Anchors, Z);
        Text->SetFont(FSlateFontInfo(FCoreStyle::GetDefaultFont(), FontSize));
        Text->SetJustification(Justification);
        Text->SetColorAndOpacity(FSlateColor(Color));
        Text->SetAutoWrapText(true);
        return Text;
    }

    UButton* AddButton(UWidgetTree* Tree, UCanvasPanel* Parent, const FName Name,
        const FAnchors Anchors, UTextBlock*& OutText, const int32 Z = 3)
    {
        UButton* Button = Add<UButton>(Tree, Parent, Name, Anchors, Z);
        Button->SetBackgroundColor(FLinearColor(0.08f, 0.18f, 0.23f, 1.0f));
        OutText = Tree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(),
            *FString::Printf(TEXT("%sText"), *Name.ToString()));
        OutText->SetJustification(ETextJustify::Center);
        OutText->SetColorAndOpacity(FSlateColor(FLinearColor(0.96f, 0.93f, 0.82f)));
        OutText->SetFont(FSlateFontInfo(FCoreStyle::GetDefaultFont(), 13));
        Button->SetContent(OutText);
        return Button;
    }
}

void UNSSettingsWidget::NativeOnInitialized()
{
    Super::NativeOnInitialized();
    if (!WidgetTree || WidgetTree->RootWidget) return;
    BuildInterface();
    SetVisibility(ESlateVisibility::Collapsed);
}

void UNSSettingsWidget::BuildInterface()
{
    RootCanvas = WidgetTree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(),
        TEXT("SettingsRoot"));
    WidgetTree->RootWidget = RootCanvas;

    Backdrop = NSSettingsUI::Add<UBorder>(WidgetTree, RootCanvas, TEXT("SettingsBackdrop"),
        FAnchors(0.06f, 0.07f, 0.94f, 0.93f), 0);
    Backdrop->SetBrushColor(FLinearColor(0.012f, 0.030f, 0.043f, 0.985f));
    Backdrop->SetPadding(FMargin(8.0f));

    TitleText = NSSettingsUI::AddText(WidgetTree, RootCanvas, TEXT("SettingsTitle"),
        FAnchors(0.12f, 0.10f, 0.88f, 0.18f), 27, ETextJustify::Center,
        FLinearColor(0.98f, 0.82f, 0.43f));

    const FAnchors TabAnchors[] = {
        FAnchors(0.17f, 0.205f, 0.37f, 0.265f),
        FAnchors(0.40f, 0.205f, 0.60f, 0.265f),
        FAnchors(0.63f, 0.205f, 0.83f, 0.265f) };
    for (int32 Index = 0; Index < 3; ++Index)
    {
        UTextBlock* Label = nullptr;
        UButton* Button = NSSettingsUI::AddButton(WidgetTree, RootCanvas,
            *FString::Printf(TEXT("SettingsTab%d"), Index), TabAnchors[Index], Label);
        TabButtons.Add(Button);
        TabButtonTexts.Add(Label);
    }
    TabButtons[0]->OnClicked.AddDynamic(this, &UNSSettingsWidget::HandleAudioTab);
    TabButtons[1]->OnClicked.AddDynamic(this, &UNSSettingsWidget::HandleGraphicsTab);
    TabButtons[2]->OnClicked.AddDynamic(this, &UNSSettingsWidget::HandleLanguageTab);

    UTextBlock* AudioIntro = NSSettingsUI::AddText(WidgetTree, RootCanvas,
        TEXT("AudioIntro"), FAnchors(0.18f, 0.29f, 0.82f, 0.35f), 12,
        ETextJustify::Center, FLinearColor(0.68f, 0.80f, 0.83f));
    AudioWidgets.Add(AudioIntro);
    const float AudioRows[] = {0.39f, 0.54f, 0.69f};
    for (int32 Index = 0; Index < 3; ++Index)
    {
        UTextBlock* Label = NSSettingsUI::AddText(WidgetTree, RootCanvas,
            *FString::Printf(TEXT("AudioLabel%d"), Index),
            FAnchors(0.20f, AudioRows[Index], 0.39f, AudioRows[Index] + 0.055f),
            14, ETextJustify::Left, FLinearColor(0.92f, 0.91f, 0.84f));
        AudioLabels.Add(Label);
        AudioWidgets.Add(Label);
        USlider* Slider = NSSettingsUI::Add<USlider>(WidgetTree, RootCanvas,
            *FString::Printf(TEXT("AudioSlider%d"), Index),
            FAnchors(0.40f, AudioRows[Index] + 0.005f, 0.72f, AudioRows[Index] + 0.05f), 3);
        Slider->SetMinValue(0.0f);
        Slider->SetMaxValue(1.0f);
        Slider->SetStepSize(0.05f);
        Slider->SetSliderBarColor(FLinearColor(0.17f, 0.55f, 0.63f));
        Slider->SetSliderHandleColor(FLinearColor(0.98f, 0.78f, 0.30f));
        if (Index == 0) MasterSlider = Slider;
        else if (Index == 1) MusicSlider = Slider;
        else EffectsSlider = Slider;
        AudioWidgets.Add(Slider);
        UTextBlock* Value = NSSettingsUI::AddText(WidgetTree, RootCanvas,
            *FString::Printf(TEXT("AudioValue%d"), Index),
            FAnchors(0.74f, AudioRows[Index], 0.82f, AudioRows[Index] + 0.055f),
            13, ETextJustify::Right, FLinearColor(0.98f, 0.78f, 0.30f));
        AudioValueTexts.Add(Value);
        AudioWidgets.Add(Value);
    }
    MasterSlider->OnValueChanged.AddDynamic(this, &UNSSettingsWidget::HandleMasterVolume);
    MusicSlider->OnValueChanged.AddDynamic(this, &UNSSettingsWidget::HandleMusicVolume);
    EffectsSlider->OnValueChanged.AddDynamic(this, &UNSSettingsWidget::HandleEffectsVolume);

    const float GraphicsRows[] = {0.32f, 0.43f, 0.54f, 0.65f};
    for (int32 Index = 0; Index < 4; ++Index)
    {
        UTextBlock* Label = NSSettingsUI::AddText(WidgetTree, RootCanvas,
            *FString::Printf(TEXT("GraphicsLabel%d"), Index),
            FAnchors(0.13f, GraphicsRows[Index], 0.31f, GraphicsRows[Index] + 0.04f),
            11, ETextJustify::Left, FLinearColor(0.86f, 0.88f, 0.84f));
        GraphicsLabels.Add(Label);
        GraphicsWidgets.Add(Label);
        UComboBoxString* Combo = NSSettingsUI::Add<UComboBoxString>(WidgetTree, RootCanvas,
            *FString::Printf(TEXT("GraphicsCombo%d"), Index),
            FAnchors(0.13f, GraphicsRows[Index] + 0.045f, 0.43f,
                GraphicsRows[Index] + 0.095f), 3);
        if (Index == 0) ResolutionCombo = Combo;
        else if (Index == 1) WindowModeCombo = Combo;
        else if (Index == 2) OverallQualityCombo = Combo;
        else ShadowQualityCombo = Combo;
        GraphicsWidgets.Add(Combo);
    }
    for (int32 Index = 0; Index < 3; ++Index)
    {
        UTextBlock* Label = NSSettingsUI::AddText(WidgetTree, RootCanvas,
            *FString::Printf(TEXT("GraphicsLabel%d"), Index + 4),
            FAnchors(0.57f, GraphicsRows[Index], 0.83f, GraphicsRows[Index] + 0.04f),
            11, ETextJustify::Left, FLinearColor(0.86f, 0.88f, 0.84f));
        GraphicsLabels.Add(Label);
        GraphicsWidgets.Add(Label);
        UComboBoxString* Combo = NSSettingsUI::Add<UComboBoxString>(WidgetTree, RootCanvas,
            *FString::Printf(TEXT("GraphicsCombo%d"), Index + 4),
            FAnchors(0.57f, GraphicsRows[Index] + 0.045f, 0.87f,
                GraphicsRows[Index] + 0.095f), 3);
        if (Index == 0) EffectsQualityCombo = Combo;
        else if (Index == 1) AntiAliasingQualityCombo = Combo;
        else FrameRateCombo = Combo;
        GraphicsWidgets.Add(Combo);
    }
    UTextBlock* VSyncLabel = NSSettingsUI::AddText(WidgetTree, RootCanvas,
        TEXT("GraphicsLabel7"), FAnchors(0.57f, GraphicsRows[3], 0.76f,
            GraphicsRows[3] + 0.055f), 12, ETextJustify::Left,
        FLinearColor(0.86f, 0.88f, 0.84f));
    GraphicsLabels.Add(VSyncLabel);
    GraphicsWidgets.Add(VSyncLabel);
    VSyncCheckBox = NSSettingsUI::Add<UCheckBox>(WidgetTree, RootCanvas,
        TEXT("VSyncCheckBox"), FAnchors(0.80f, GraphicsRows[3], 0.84f,
            GraphicsRows[3] + 0.055f), 3);
    GraphicsWidgets.Add(VSyncCheckBox);

    ResolutionCombo->OnSelectionChanged.AddDynamic(this, &UNSSettingsWidget::HandleResolution);
    WindowModeCombo->OnSelectionChanged.AddDynamic(this, &UNSSettingsWidget::HandleWindowMode);
    OverallQualityCombo->OnSelectionChanged.AddDynamic(this, &UNSSettingsWidget::HandleOverallQuality);
    ShadowQualityCombo->OnSelectionChanged.AddDynamic(this, &UNSSettingsWidget::HandleShadowQuality);
    EffectsQualityCombo->OnSelectionChanged.AddDynamic(this, &UNSSettingsWidget::HandleEffectsQuality);
    AntiAliasingQualityCombo->OnSelectionChanged.AddDynamic(this, &UNSSettingsWidget::HandleAntiAliasingQuality);
    FrameRateCombo->OnSelectionChanged.AddDynamic(this, &UNSSettingsWidget::HandleFrameRate);
    VSyncCheckBox->OnCheckStateChanged.AddDynamic(this, &UNSSettingsWidget::HandleVSync);

    LanguageDescription = NSSettingsUI::AddText(WidgetTree, RootCanvas,
        TEXT("LanguageDescription"), FAnchors(0.18f, 0.34f, 0.82f, 0.46f),
        14, ETextJustify::Center, FLinearColor(0.74f, 0.82f, 0.83f));
    LanguageWidgets.Add(LanguageDescription);
    UTextBlock* PortugueseText = nullptr;
    PortugueseButton = NSSettingsUI::AddButton(WidgetTree, RootCanvas,
        TEXT("PortugueseButton"), FAnchors(0.24f, 0.53f, 0.47f, 0.63f),
        PortugueseText);
    PortugueseButtonText = PortugueseText;
    UTextBlock* EnglishText = nullptr;
    EnglishButton = NSSettingsUI::AddButton(WidgetTree, RootCanvas,
        TEXT("EnglishButton"), FAnchors(0.53f, 0.53f, 0.76f, 0.63f),
        EnglishText);
    EnglishButtonText = EnglishText;
    LanguageWidgets.Add(PortugueseButton);
    LanguageWidgets.Add(EnglishButton);
    PortugueseButton->OnClicked.AddDynamic(this, &UNSSettingsWidget::HandlePortuguese);
    EnglishButton->OnClicked.AddDynamic(this, &UNSSettingsWidget::HandleEnglish);

    UTextBlock* BackText = nullptr;
    BackButton = NSSettingsUI::AddButton(WidgetTree, RootCanvas, TEXT("SettingsBack"),
        FAnchors(0.37f, 0.83f, 0.63f, 0.89f), BackText, 5);
    BackButtonText = BackText;
    BackButton->OnClicked.AddDynamic(this, &UNSSettingsWidget::HandleBack);
    RefreshAll();
}

bool UNSSettingsWidget::IsSettingsReady() const
{
    return RootCanvas && Backdrop && TabButtons.Num() == 3 && MasterSlider &&
        MusicSlider && EffectsSlider && ResolutionCombo && WindowModeCombo &&
        OverallQualityCombo && ShadowQualityCombo && EffectsQualityCombo &&
        AntiAliasingQualityCombo && FrameRateCombo && VSyncCheckBox &&
        PortugueseButton && EnglishButton && BackButton;
}

FText UNSSettingsWidget::Localized(const TCHAR* Portuguese, const TCHAR* English) const
{
    const UNSGameSettingsSubsystem* Settings = GetGameInstance()
        ? GetGameInstance()->GetSubsystem<UNSGameSettingsSubsystem>() : nullptr;
    return FText::FromString(Settings && Settings->IsEnglish() ? English : Portuguese);
}

void UNSSettingsWidget::Open(const FName InitialTab)
{
    if (InitialTab == TEXT("Graphics")) ActiveTab = ESettingsTab::Graphics;
    else if (InitialTab == TEXT("Language")) ActiveTab = ESettingsTab::Language;
    else ActiveTab = ESettingsTab::Audio;
    RefreshAll();
    SetVisibility(ESlateVisibility::Visible);
}

FName UNSSettingsWidget::GetActiveTabName() const
{
    switch (ActiveTab)
    {
    case ESettingsTab::Graphics: return TEXT("Graphics");
    case ESettingsTab::Language: return TEXT("Language");
    default: return TEXT("Audio");
    }
}

void UNSSettingsWidget::RefreshAll()
{
    bRefreshing = true;
    RefreshLocalizedText();
    RefreshAudioValues();
    PopulateGraphicsOptions();
    bRefreshing = false;
    ShowTab(ActiveTab);
}

void UNSSettingsWidget::RefreshLocalizedText()
{
    if (!TitleText || TabButtonTexts.Num() != 3 || AudioLabels.Num() != 3 ||
        GraphicsLabels.Num() != 8) return;
    TitleText->SetText(Localized(TEXT("CONFIGURAÇÕES"), TEXT("SETTINGS")));
    TabButtonTexts[0]->SetText(Localized(TEXT("ÁUDIO"), TEXT("AUDIO")));
    TabButtonTexts[1]->SetText(Localized(TEXT("GRÁFICOS"), TEXT("GRAPHICS")));
    TabButtonTexts[2]->SetText(Localized(TEXT("IDIOMA"), TEXT("LANGUAGE")));
    BackButtonText->SetText(Localized(TEXT("VOLTAR AO MENU"), TEXT("BACK TO MENU")));
    AudioLabels[0]->SetText(Localized(TEXT("VOLUME MESTRE"), TEXT("MASTER VOLUME")));
    AudioLabels[1]->SetText(Localized(TEXT("MÚSICA"), TEXT("MUSIC")));
    AudioLabels[2]->SetText(Localized(TEXT("EFEITOS SONOROS"), TEXT("SOUND EFFECTS")));
    GraphicsLabels[0]->SetText(Localized(TEXT("RESOLUÇÃO"), TEXT("RESOLUTION")));
    GraphicsLabels[1]->SetText(Localized(TEXT("MODO DE EXIBIÇÃO"), TEXT("DISPLAY MODE")));
    GraphicsLabels[2]->SetText(Localized(TEXT("QUALIDADE GERAL"), TEXT("OVERALL QUALITY")));
    GraphicsLabels[3]->SetText(Localized(TEXT("SOMBRAS"), TEXT("SHADOWS")));
    GraphicsLabels[4]->SetText(Localized(TEXT("EFEITOS"), TEXT("EFFECTS")));
    GraphicsLabels[5]->SetText(Localized(TEXT("ANTI-ALIASING"), TEXT("ANTI-ALIASING")));
    GraphicsLabels[6]->SetText(Localized(TEXT("LIMITE DE FPS"), TEXT("FPS LIMIT")));
    GraphicsLabels[7]->SetText(Localized(TEXT("VSYNC"), TEXT("VSYNC")));
    LanguageDescription->SetText(Localized(
        TEXT("Escolha o idioma da interface. A infraestrutura inicial preserva a escolha para futuras traduções."),
        TEXT("Choose the interface language. The initial infrastructure preserves this choice for future translations.")));
    PortugueseButtonText->SetText(FText::FromString(TEXT("PORTUGUÊS")));
    EnglishButtonText->SetText(FText::FromString(TEXT("ENGLISH")));
    if (!AudioWidgets.IsEmpty())
    {
        if (UTextBlock* Intro = Cast<UTextBlock>(AudioWidgets[0]))
            Intro->SetText(Localized(TEXT("As alterações são aplicadas e salvas imediatamente."),
                TEXT("Changes are applied and saved immediately.")));
    }
}

void UNSSettingsWidget::RefreshAudioValues()
{
    const UNSGameSettingsSubsystem* Settings = GetGameInstance()
        ? GetGameInstance()->GetSubsystem<UNSGameSettingsSubsystem>() : nullptr;
    if (!Settings || AudioValueTexts.Num() != 3) return;
    MasterSlider->SetValue(Settings->GetMasterVolume());
    MusicSlider->SetValue(Settings->GetMusicVolume());
    EffectsSlider->SetValue(Settings->GetEffectsVolume());
    const float Values[] = {Settings->GetMasterVolume(), Settings->GetMusicVolume(),
        Settings->GetEffectsVolume()};
    for (int32 Index = 0; Index < 3; ++Index)
        AudioValueTexts[Index]->SetText(FText::FromString(
            FString::Printf(TEXT("%d%%"), FMath::RoundToInt(Values[Index] * 100.0f))));
}

void UNSSettingsWidget::PopulateGraphicsOptions()
{
    UNSGameSettingsSubsystem* Settings = GetGameInstance()
        ? GetGameInstance()->GetSubsystem<UNSGameSettingsSubsystem>() : nullptr;
    if (!Settings) return;
    const FIntPoint Current = Settings->GetResolution();
    TArray<FIntPoint> Resolutions = {FIntPoint(1280, 720), FIntPoint(1600, 900),
        FIntPoint(1920, 1080), FIntPoint(2560, 1440)};
    if (!Resolutions.Contains(Current)) Resolutions.Add(Current);
    Resolutions.Sort([](const FIntPoint& A, const FIntPoint& B)
    { return A.X != B.X ? A.X < B.X : A.Y < B.Y; });
    ResolutionCombo->ClearOptions();
    for (const FIntPoint Value : Resolutions)
        ResolutionCombo->AddOption(FString::Printf(TEXT("%d x %d"), Value.X, Value.Y));
    ResolutionCombo->SetSelectedOption(FString::Printf(TEXT("%d x %d"), Current.X, Current.Y));

    WindowModeCombo->ClearOptions();
    WindowModeCombo->AddOption(Localized(TEXT("JANELA"), TEXT("WINDOWED")).ToString());
    WindowModeCombo->AddOption(Localized(TEXT("SEM BORDAS"), TEXT("BORDERLESS")).ToString());
    WindowModeCombo->AddOption(Localized(TEXT("TELA CHEIA"), TEXT("FULLSCREEN")).ToString());
    const int32 WindowIndex = Settings->GetWindowMode() == EWindowMode::Windowed ? 0 :
        Settings->GetWindowMode() == EWindowMode::Fullscreen ? 2 : 1;
    WindowModeCombo->SetSelectedIndex(WindowIndex);

    const TArray<FString> Qualities = {
        Localized(TEXT("BAIXA"), TEXT("LOW")).ToString(),
        Localized(TEXT("MÉDIA"), TEXT("MEDIUM")).ToString(),
        Localized(TEXT("ALTA"), TEXT("HIGH")).ToString(),
        Localized(TEXT("ÉPICA"), TEXT("EPIC")).ToString() };
    OverallQualityCombo->ClearOptions();
    for (const FString& Quality : Qualities)
        OverallQualityCombo->AddOption(Quality);
    OverallQualityCombo->AddOption(
        Localized(TEXT("PERSONALIZADA"), TEXT("CUSTOM")).ToString());
    for (UComboBoxString* Combo : {ShadowQualityCombo.Get(),
        EffectsQualityCombo.Get(), AntiAliasingQualityCombo.Get()})
    {
        Combo->ClearOptions();
        for (const FString& Quality : Qualities) Combo->AddOption(Quality);
    }
    RefreshGraphicsSelections();

    FrameRateCombo->ClearOptions();
    FrameRateCombo->AddOption(TEXT("30 FPS"));
    FrameRateCombo->AddOption(TEXT("60 FPS"));
    FrameRateCombo->AddOption(TEXT("120 FPS"));
    FrameRateCombo->AddOption(Localized(TEXT("SEM LIMITE"), TEXT("UNLIMITED")).ToString());
    const float Limit = Settings->GetFrameRateLimit();
    FrameRateCombo->SetSelectedIndex(Limit <= 0.0f ? 3 : Limit <= 30.0f ? 0 :
        Limit <= 60.0f ? 1 : 2);
    VSyncCheckBox->SetIsChecked(Settings->IsVSyncEnabled());

    PortugueseButton->SetBackgroundColor(Settings->IsEnglish()
        ? FLinearColor(0.08f, 0.18f, 0.23f, 1.0f)
        : FLinearColor(0.62f, 0.40f, 0.10f, 1.0f));
    EnglishButton->SetBackgroundColor(Settings->IsEnglish()
        ? FLinearColor(0.62f, 0.40f, 0.10f, 1.0f)
        : FLinearColor(0.08f, 0.18f, 0.23f, 1.0f));
}

void UNSSettingsWidget::RefreshGraphicsSelections()
{
    const UNSGameSettingsSubsystem* Settings = GetGameInstance()
        ? GetGameInstance()->GetSubsystem<UNSGameSettingsSubsystem>() : nullptr;
    if (!Settings || !OverallQualityCombo || !ShadowQualityCombo ||
        !EffectsQualityCombo || !AntiAliasingQualityCombo) return;

    const bool bWasRefreshing = bRefreshing;
    bRefreshing = true;
    const int32 Overall = Settings->GetOverallQuality();
    OverallQualityCombo->SetSelectedIndex(Overall >= 0 && Overall <= 3
        ? Overall : 4);
    ShadowQualityCombo->SetSelectedIndex(
        FMath::Clamp(Settings->GetShadowQuality(), 0, 3));
    EffectsQualityCombo->SetSelectedIndex(
        FMath::Clamp(Settings->GetEffectsQuality(), 0, 3));
    AntiAliasingQualityCombo->SetSelectedIndex(
        FMath::Clamp(Settings->GetAntiAliasingQuality(), 0, 3));
    bRefreshing = bWasRefreshing;
}

void UNSSettingsWidget::ShowTab(const ESettingsTab Tab)
{
    ActiveTab = Tab;
    const auto SetGroup = [](const TArray<TObjectPtr<UWidget>>& Widgets, const bool bShow)
    {
        for (UWidget* Widget : Widgets)
            if (Widget) Widget->SetVisibility(bShow ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
    };
    SetGroup(AudioWidgets, Tab == ESettingsTab::Audio);
    SetGroup(GraphicsWidgets, Tab == ESettingsTab::Graphics);
    SetGroup(LanguageWidgets, Tab == ESettingsTab::Language);
    for (int32 Index = 0; Index < TabButtons.Num(); ++Index)
        TabButtons[Index]->SetBackgroundColor(Index == static_cast<int32>(Tab)
            ? FLinearColor(0.62f, 0.40f, 0.10f, 1.0f)
            : FLinearColor(0.08f, 0.18f, 0.23f, 1.0f));
}

void UNSSettingsWidget::PlayAudioPreview(const bool bMusicChannel)
{
    if (UNSPrototypeAudioSubsystem* Audio = GetWorld()
        ? GetWorld()->GetSubsystem<UNSPrototypeAudioSubsystem>() : nullptr)
        Audio->PlaySettingsPreview(bMusicChannel);
}

void UNSSettingsWidget::HandleAudioTab() { ShowTab(ESettingsTab::Audio); }
void UNSSettingsWidget::HandleGraphicsTab() { ShowTab(ESettingsTab::Graphics); }
void UNSSettingsWidget::HandleLanguageTab() { ShowTab(ESettingsTab::Language); }
void UNSSettingsWidget::HandleBack()
{
    SetVisibility(ESlateVisibility::Collapsed);
    OnClosed.Broadcast();
}

void UNSSettingsWidget::HandleMasterVolume(const float Value)
{
    if (bRefreshing) return;
    if (UNSGameSettingsSubsystem* Settings = GetGameInstance()
        ? GetGameInstance()->GetSubsystem<UNSGameSettingsSubsystem>() : nullptr)
        Settings->SetMasterVolume(Value);
    RefreshAudioValues();
    PlayAudioPreview(false);
}

void UNSSettingsWidget::HandleMusicVolume(const float Value)
{
    if (bRefreshing) return;
    if (UNSGameSettingsSubsystem* Settings = GetGameInstance()
        ? GetGameInstance()->GetSubsystem<UNSGameSettingsSubsystem>() : nullptr)
        Settings->SetMusicVolume(Value);
    RefreshAudioValues();
    PlayAudioPreview(true);
}

void UNSSettingsWidget::HandleEffectsVolume(const float Value)
{
    if (bRefreshing) return;
    if (UNSGameSettingsSubsystem* Settings = GetGameInstance()
        ? GetGameInstance()->GetSubsystem<UNSGameSettingsSubsystem>() : nullptr)
        Settings->SetEffectsVolume(Value);
    RefreshAudioValues();
    PlayAudioPreview(false);
}

void UNSSettingsWidget::HandleResolution(FString Item, ESelectInfo::Type)
{
    if (bRefreshing) return;
    FString Left, Right;
    if (Item.Split(TEXT(" x "), &Left, &Right))
        if (UNSGameSettingsSubsystem* Settings = GetGameInstance()
            ? GetGameInstance()->GetSubsystem<UNSGameSettingsSubsystem>() : nullptr)
            Settings->SetResolution(FIntPoint(FCString::Atoi(*Left), FCString::Atoi(*Right)));
}

void UNSSettingsWidget::HandleWindowMode(FString, ESelectInfo::Type)
{
    if (bRefreshing) return;
    const int32 Index = WindowModeCombo->GetSelectedIndex();
    if (UNSGameSettingsSubsystem* Settings = GetGameInstance()
        ? GetGameInstance()->GetSubsystem<UNSGameSettingsSubsystem>() : nullptr)
        Settings->SetWindowMode(Index == 0 ? EWindowMode::Windowed :
            Index == 2 ? EWindowMode::Fullscreen : EWindowMode::WindowedFullscreen);
}

void UNSSettingsWidget::HandleOverallQuality(FString, ESelectInfo::Type)
{
    if (bRefreshing) return;
    UNSGameSettingsSubsystem* Settings = GetGameInstance()
        ? GetGameInstance()->GetSubsystem<UNSGameSettingsSubsystem>() : nullptr;
    const int32 Index = OverallQualityCombo ? OverallQualityCombo->GetSelectedIndex() : INDEX_NONE;
    // CUSTOM is descriptive. Individual controls establish the custom state.
    if (Settings && Index >= 0 && Index <= 3) Settings->SetOverallQuality(Index);
    RefreshGraphicsSelections();
}
void UNSSettingsWidget::HandleShadowQuality(FString, ESelectInfo::Type)
{
    if (bRefreshing) return;
    if (UNSGameSettingsSubsystem* Settings = GetGameInstance()
        ? GetGameInstance()->GetSubsystem<UNSGameSettingsSubsystem>() : nullptr)
        Settings->SetShadowQuality(ShadowQualityCombo->GetSelectedIndex());
    RefreshGraphicsSelections();
}
void UNSSettingsWidget::HandleEffectsQuality(FString, ESelectInfo::Type)
{
    if (bRefreshing) return;
    if (UNSGameSettingsSubsystem* Settings = GetGameInstance()
        ? GetGameInstance()->GetSubsystem<UNSGameSettingsSubsystem>() : nullptr)
        Settings->SetEffectsQuality(EffectsQualityCombo->GetSelectedIndex());
    RefreshGraphicsSelections();
}
void UNSSettingsWidget::HandleAntiAliasingQuality(FString, ESelectInfo::Type)
{
    if (bRefreshing) return;
    if (UNSGameSettingsSubsystem* Settings = GetGameInstance()
        ? GetGameInstance()->GetSubsystem<UNSGameSettingsSubsystem>() : nullptr)
        Settings->SetAntiAliasingQuality(AntiAliasingQualityCombo->GetSelectedIndex());
    RefreshGraphicsSelections();
}
void UNSSettingsWidget::HandleFrameRate(FString, ESelectInfo::Type)
{
    if (bRefreshing) return;
    const float Limits[] = {30.0f, 60.0f, 120.0f, 0.0f};
    const int32 Index = FMath::Clamp(FrameRateCombo->GetSelectedIndex(), 0, 3);
    if (UNSGameSettingsSubsystem* S = GetGameInstance()->GetSubsystem<UNSGameSettingsSubsystem>())
        S->SetFrameRateLimit(Limits[Index]);
}
void UNSSettingsWidget::HandleVSync(const bool bChecked)
{ if (!bRefreshing) if (UNSGameSettingsSubsystem* S = GetGameInstance()->GetSubsystem<UNSGameSettingsSubsystem>()) S->SetVSyncEnabled(bChecked); }

void UNSSettingsWidget::HandlePortuguese()
{
    if (UNSGameSettingsSubsystem* Settings = GetGameInstance()->GetSubsystem<UNSGameSettingsSubsystem>())
        if (Settings->SetCultureCode(TEXT("pt-BR"))) RefreshAll();
}

void UNSSettingsWidget::HandleEnglish()
{
    if (UNSGameSettingsSubsystem* Settings = GetGameInstance()->GetSubsystem<UNSGameSettingsSubsystem>())
        if (Settings->SetCultureCode(TEXT("en"))) RefreshAll();
}
