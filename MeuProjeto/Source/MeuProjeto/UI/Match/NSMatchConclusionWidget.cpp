#include "UI/Match/NSMatchConclusionWidget.h"

#include "Blueprint/WidgetTree.h"
#include "Board/NSBoardGameMode.h"
#include "Components/Border.h"
#include "Components/Button.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/TextBlock.h"
#include "Core/NSMatchGameState.h"
#include "Core/NSMatchTypes.h"
#include "Styling/CoreStyle.h"
#include "Brushes/SlateRoundedBoxBrush.h"

namespace NSConclusionUI
{
    constexpr FLinearColor Gold(0.98f, 0.78f, 0.30f, 1.0f);
    constexpr FLinearColor Teal(0.27f, 0.72f, 0.76f, 1.0f);
    constexpr FLinearColor Text(0.92f, 0.94f, 0.88f, 1.0f);
    constexpr FLinearColor Quiet(0.67f, 0.77f, 0.79f, 1.0f);
    constexpr FLinearColor Danger(0.92f, 0.30f, 0.24f, 1.0f);

    template <typename T>
    T* Add(UWidgetTree* Tree, UCanvasPanel* Parent, const FName Name,
        const FAnchors& Anchors, const int32 Z)
    {
        T* Widget = Tree->ConstructWidget<T>(T::StaticClass(), Name);
        UCanvasPanelSlot* Slot = Parent->AddChildToCanvas(Widget);
        Slot->SetAnchors(Anchors);
        Slot->SetOffsets(FMargin(0.0f));
        Slot->SetZOrder(Z);
        return Widget;
    }

    void SetAnchors(UWidget* Widget, const FAnchors& Anchors)
    {
        if (UCanvasPanelSlot* Slot = Widget ? Cast<UCanvasPanelSlot>(Widget->Slot) : nullptr)
        {
            Slot->SetAnchors(Anchors);
            Slot->SetOffsets(FMargin(0.0f));
        }
    }

    UTextBlock* AddText(UWidgetTree* Tree, UCanvasPanel* Parent,
        const FName Name, const FAnchors& Anchors, const int32 FontSize,
        const ETextJustify::Type Justification, const FLinearColor& Color,
        const int32 Z = 3)
    {
        UTextBlock* Result = Add<UTextBlock>(Tree, Parent, Name, Anchors, Z);
        Result->SetFont(FSlateFontInfo(FCoreStyle::GetDefaultFont(), FontSize));
        Result->SetColorAndOpacity(FSlateColor(Color));
        Result->SetJustification(Justification);
        Result->SetAutoWrapText(true);
        return Result;
    }

    UButton* AddButton(UWidgetTree* Tree, UCanvasPanel* Parent,
        const FName Name, const FAnchors& Anchors,
        TObjectPtr<UTextBlock>& OutText, const FLinearColor& Color,
        const int32 Z = 5)
    {
        UButton* Button = Add<UButton>(Tree, Parent, Name, Anchors, Z);
        Button->SetBackgroundColor(Color);
        OutText = Tree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(),
            *FString::Printf(TEXT("%sText"), *Name.ToString()));
        OutText->SetFont(FSlateFontInfo(FCoreStyle::GetDefaultFont(), 12));
        OutText->SetColorAndOpacity(FSlateColor(Text));
        OutText->SetJustification(ETextJustify::Center);
        Button->SetContent(OutText);
        return Button;
    }
}

void UNSMatchConclusionWidget::NativeOnInitialized()
{
    Super::NativeOnInitialized();
    if (!WidgetTree || WidgetTree->RootWidget) return;
    BuildInterface();
    HideAll();
}

void UNSMatchConclusionWidget::BuildInterface()
{
    RootCanvas = WidgetTree->ConstructWidget<UCanvasPanel>(
        UCanvasPanel::StaticClass(), TEXT("MatchConclusionRoot"));
    RootCanvas->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
    WidgetTree->RootWidget = RootCanvas;

    FullscreenBackdrop = NSConclusionUI::Add<UBorder>(WidgetTree, RootCanvas,
        TEXT("ConclusionBackdrop"), FAnchors(0.0f, 0.0f, 1.0f, 1.0f), 0);
    FullscreenBackdrop->SetBrushColor(FLinearColor(0.004f, 0.010f, 0.016f, 0.92f));

    ModalPanel = NSConclusionUI::Add<UBorder>(WidgetTree, RootCanvas,
        TEXT("ConclusionPanel"), FAnchors(0.16f, 0.10f, 0.84f, 0.90f), 1);
    ModalPanel->SetBrush(FSlateRoundedBoxBrush(
        FLinearColor(0.016f, 0.038f, 0.052f, 0.995f), 12.0f,
        NSConclusionUI::Gold, 1.5f));

    TitleText = NSConclusionUI::AddText(WidgetTree, RootCanvas,
        TEXT("ConclusionTitle"), FAnchors(0.22f, 0.14f, 0.78f, 0.21f),
        25, ETextJustify::Center, NSConclusionUI::Gold);
    SubtitleText = NSConclusionUI::AddText(WidgetTree, RootCanvas,
        TEXT("ConclusionSubtitle"), FAnchors(0.22f, 0.22f, 0.78f, 0.30f),
        13, ETextJustify::Center, NSConclusionUI::Quiet);
    RankingText = NSConclusionUI::AddText(WidgetTree, RootCanvas,
        TEXT("ConclusionRanking"), FAnchors(0.20f, 0.31f, 0.47f, 0.72f),
        12, ETextJustify::Left, NSConclusionUI::Text);
    StatisticsText = NSConclusionUI::AddText(WidgetTree, RootCanvas,
        TEXT("ConclusionStatistics"), FAnchors(0.52f, 0.31f, 0.80f, 0.64f),
        11, ETextJustify::Left, NSConclusionUI::Text);
    HistoryText = NSConclusionUI::AddText(WidgetTree, RootCanvas,
        TEXT("ConclusionHistory"), FAnchors(0.52f, 0.64f, 0.80f, 0.76f),
        9, ETextJustify::Left, NSConclusionUI::Quiet);

    SpectateButton = NSConclusionUI::AddButton(WidgetTree, RootCanvas,
        TEXT("ConclusionSpectate"), FAnchors(0.25f, 0.58f, 0.49f, 0.68f),
        SpectateButtonText, FLinearColor(0.12f, 0.40f, 0.40f, 1.0f));
    ExitButton = NSConclusionUI::AddButton(WidgetTree, RootCanvas,
        TEXT("ConclusionExit"), FAnchors(0.51f, 0.58f, 0.75f, 0.68f),
        ExitButtonText, FLinearColor(0.42f, 0.12f, 0.11f, 1.0f));
    MenuButton = NSConclusionUI::AddButton(WidgetTree, RootCanvas,
        TEXT("ConclusionMenu"), FAnchors(0.25f, 0.79f, 0.49f, 0.86f),
        MenuButtonText, FLinearColor(0.10f, 0.24f, 0.29f, 1.0f));
    ReplayButton = NSConclusionUI::AddButton(WidgetTree, RootCanvas,
        TEXT("ConclusionReplay"), FAnchors(0.51f, 0.79f, 0.75f, 0.86f),
        ReplayButtonText, FLinearColor(0.43f, 0.34f, 0.12f, 1.0f));

    SpectateButtonText->SetText(FText::FromString(TEXT("ASSISTIR ATE O FIM")));
    ExitButtonText->SetText(FText::FromString(TEXT("SAIR DA PARTIDA")));
    MenuButtonText->SetText(FText::FromString(TEXT("VOLTAR AO MENU")));
    ReplayButtonText->SetText(FText::FromString(TEXT("JOGAR NOVAMENTE")));
    SpectateButton->OnClicked.AddDynamic(this,
        &UNSMatchConclusionWidget::HandleSpectate);
    ExitButton->OnClicked.AddDynamic(this, &UNSMatchConclusionWidget::HandleExit);
    MenuButton->OnClicked.AddDynamic(this,
        &UNSMatchConclusionWidget::HandleReturnToMenu);
    ReplayButton->OnClicked.AddDynamic(this,
        &UNSMatchConclusionWidget::HandlePlayAgain);

    SpectatorBar = NSConclusionUI::Add<UBorder>(WidgetTree, RootCanvas,
        TEXT("SpectatorBar"), FAnchors(0.22f, 0.015f, 0.78f, 0.085f), 10);
    SpectatorBar->SetBrush(FSlateRoundedBoxBrush(
        FLinearColor(0.015f, 0.055f, 0.068f, 0.98f), 7.0f,
        NSConclusionUI::Teal, 1.2f));
    SpectatorText = NSConclusionUI::AddText(WidgetTree, RootCanvas,
        TEXT("SpectatorText"), FAnchors(0.37f, 0.027f, 0.63f, 0.073f),
        10, ETextJustify::Center, NSConclusionUI::Text, 12);
    PreviousButton = NSConclusionUI::AddButton(WidgetTree, RootCanvas,
        TEXT("SpectatorPrevious"), FAnchors(0.235f, 0.027f, 0.35f, 0.073f),
        PreviousButtonText, FLinearColor(0.08f, 0.22f, 0.26f, 1.0f), 12);
    NextButton = NSConclusionUI::AddButton(WidgetTree, RootCanvas,
        TEXT("SpectatorNext"), FAnchors(0.65f, 0.027f, 0.765f, 0.073f),
        NextButtonText, FLinearColor(0.08f, 0.22f, 0.26f, 1.0f), 12);
    SpectatorExitButton = NSConclusionUI::AddButton(WidgetTree, RootCanvas,
        TEXT("SpectatorExit"), FAnchors(0.80f, 0.027f, 0.94f, 0.073f),
        SpectatorExitButtonText, FLinearColor(0.34f, 0.10f, 0.10f, 1.0f), 12);
    PreviousButtonText->SetText(FText::FromString(TEXT("< ARENA")));
    NextButtonText->SetText(FText::FromString(TEXT("ARENA >")));
    SpectatorExitButtonText->SetText(FText::FromString(TEXT("SAIR")));
    PreviousButton->OnClicked.AddDynamic(this,
        &UNSMatchConclusionWidget::HandlePreviousArena);
    NextButton->OnClicked.AddDynamic(this,
        &UNSMatchConclusionWidget::HandleNextArena);
    SpectatorExitButton->OnClicked.AddDynamic(this,
        &UNSMatchConclusionWidget::HandleExit);
}

void UNSMatchConclusionWidget::HideAll()
{
    const TArray<UWidget*> Widgets = {FullscreenBackdrop.Get(), ModalPanel.Get(),
        TitleText.Get(), SubtitleText.Get(), RankingText.Get(), StatisticsText.Get(),
        HistoryText.Get(), SpectateButton.Get(), ExitButton.Get(), MenuButton.Get(),
        ReplayButton.Get(), SpectatorBar.Get(), SpectatorText.Get(),
        PreviousButton.Get(), NextButton.Get(), SpectatorExitButton.Get()};
    for (UWidget* Widget : Widgets)
    {
        if (Widget) Widget->SetVisibility(ESlateVisibility::Collapsed);
    }
    SetVisibility(ESlateVisibility::SelfHitTestInvisible);
}

void UNSMatchConclusionWidget::Refresh(ANSBoardGameMode* GameMode,
    const ANSMatchGameState* MatchState)
{
    CurrentGameMode = GameMode;
    HideAll();
    if (!GameMode || !MatchState) return;
    if (MatchState->GetMatchPhase() == ENSMatchPhase::MatchEnded)
    {
        ShowFinalResult(MatchState);
    }
    else if (GameMode->IsLocalEliminationDecisionPending())
    {
        ShowEliminationChoice(MatchState);
    }
    else if (GameMode->IsSpectatorMode())
    {
        ShowSpectatorBar(MatchState);
    }
}

void UNSMatchConclusionWidget::ShowEliminationChoice(
    const ANSMatchGameState* MatchState)
{
    NSConclusionUI::SetAnchors(ModalPanel, FAnchors(0.20f, 0.24f, 0.80f, 0.73f));
    const TArray<UWidget*> Widgets = {FullscreenBackdrop.Get(), ModalPanel.Get(),
        TitleText.Get(), SubtitleText.Get(), SpectateButton.Get(), ExitButton.Get()};
    for (UWidget* Widget : Widgets)
        Widget->SetVisibility(ESlateVisibility::Visible);
    NSConclusionUI::SetAnchors(TitleText, FAnchors(0.25f, 0.31f, 0.75f, 0.39f));
    NSConclusionUI::SetAnchors(SubtitleText, FAnchors(0.25f, 0.41f, 0.75f, 0.53f));
    TitleText->SetColorAndOpacity(FSlateColor(NSConclusionUI::Danger));
    TitleText->SetText(FText::FromString(TEXT("SUA BASE FOI DESTRUIDA")));
    const FNSMatchPlayerData* Local = MatchState->FindMatchPlayer(0);
    SubtitleText->SetText(FText::FromString(FString::Printf(
        TEXT("Voce terminou em %do lugar. A colocacao ja esta preservada.\nEscolha como acompanhar o restante da partida."),
        Local ? Local->RankingPosition : 0)));
}

void UNSMatchConclusionWidget::ShowSpectatorBar(
    const ANSMatchGameState* MatchState)
{
    SpectatorBar->SetVisibility(ESlateVisibility::Visible);
    SpectatorText->SetVisibility(ESlateVisibility::HitTestInvisible);
    PreviousButton->SetVisibility(ESlateVisibility::Visible);
    NextButton->SetVisibility(ESlateVisibility::Visible);
    SpectatorExitButton->SetVisibility(ESlateVisibility::Visible);
    const int32 Target = CurrentGameMode.IsValid()
        ? CurrentGameMode->GetSpectatorPlayerIndex() : INDEX_NONE;
    SpectatorText->SetText(FText::FromString(FString::Printf(
        TEXT("MODO ESPECTADOR  |  JOGADOR %d  |  %d VIVOS"),
        Target + 1, MatchState->CountAlivePlayers())));
}

void UNSMatchConclusionWidget::ShowFinalResult(
    const ANSMatchGameState* MatchState)
{
    NSConclusionUI::SetAnchors(ModalPanel, FAnchors(0.12f, 0.07f, 0.88f, 0.92f));
    NSConclusionUI::SetAnchors(TitleText, FAnchors(0.20f, 0.11f, 0.80f, 0.18f));
    NSConclusionUI::SetAnchors(SubtitleText, FAnchors(0.20f, 0.18f, 0.80f, 0.25f));
    const TArray<UWidget*> Widgets = {FullscreenBackdrop.Get(), ModalPanel.Get(),
        TitleText.Get(), SubtitleText.Get(), RankingText.Get(), StatisticsText.Get(),
        HistoryText.Get(), MenuButton.Get(), ReplayButton.Get()};
    for (UWidget* Widget : Widgets)
        Widget->SetVisibility(ESlateVisibility::Visible);
    TitleText->SetColorAndOpacity(FSlateColor(NSConclusionUI::Gold));
    const bool bLocalChampion = MatchState->GetChampionPlayerIndex() == 0;
    TitleText->SetText(FText::FromString(bLocalChampion
        ? TEXT("VITORIA — ULTIMO SOBREVIVENTE")
        : TEXT("RESULTADO FINAL")));
    SubtitleText->SetText(FText::FromString(FString::Printf(
        TEXT("Campeao: Jogador %d  |  %d rodadas  |  %s"),
        MatchState->GetChampionPlayerIndex() + 1,
        MatchState->GetTotalRoundsResolved(),
        *FormatDuration(MatchState->GetMatchDurationSeconds()))));

    TArray<const FNSMatchPlayerData*> Ordered;
    for (const FNSMatchPlayerData& Player : MatchState->GetMatchPlayers())
        Ordered.Add(&Player);
    Ordered.Sort([](const FNSMatchPlayerData& A, const FNSMatchPlayerData& B)
    {
        return A.RankingPosition != B.RankingPosition
            ? A.RankingPosition < B.RankingPosition
            : A.PlayerIndex < B.PlayerIndex;
    });
    FString Ranking = TEXT("RANKING FINAL\n\n");
    for (const FNSMatchPlayerData* Player : Ordered)
    {
        Ranking += FString::Printf(TEXT("%do  JOGADOR %d%s  |  %s\n"),
            Player->RankingPosition, Player->PlayerIndex + 1,
            Player->bLocalPlayer ? TEXT(" (VOCE)") : TEXT(""),
            *FormatFaction(Player->FactionId));
    }
    RankingText->SetText(FText::FromString(Ranking));

    const FNSMatchPlayerData* Local = MatchState->FindMatchPlayer(0);
    int32 LocalEliminations = 0;
    for (const FNSEliminationRecord& Record : MatchState->GetEliminationHistory())
        if (Record.EliminatorPlayerIndex == 0) ++LocalEliminations;
    StatisticsText->SetText(FText::FromString(Local ? FString::Printf(
        TEXT("SEUS DADOS CONFIRMADOS\n\nPOSICAO FINAL  %do\nFACCAO  %s\nDOUTRINA  %s\nVITORIAS / DERROTAS  %d / %d\nDANO A BASES  %d\nDANO RECEBIDO NA BASE  %d\nBASE FINAL  NV%d\nMAIOR GUERREIRO  NV%d\nJOGADORES ELIMINADOS  %d"),
        Local->RankingPosition, *FormatFaction(Local->FactionId),
        Local->DoctrineDisplayName.IsEmpty()
            ? TEXT("Sem registro") : *Local->DoctrineDisplayName,
        Local->RoundVictories, Local->RoundDefeats, Local->BaseDamageDealt,
        Local->BaseDamageReceived, Local->FinalBaseLevel,
        Local->HighestWarriorLevel, LocalEliminations)
        : TEXT("DADOS DA PARTIDA INDISPONIVEIS")));

    FString History = TEXT("HISTORICO DE ELIMINACOES\n");
    for (const FNSEliminationRecord& Record : MatchState->GetEliminationHistory())
    {
        History += FString::Printf(TEXT("R%d  |  %s eliminou J%d\n"),
            Record.RoundNumber,
            Record.EliminatorPlayerIndex == INDEX_NONE
                ? TEXT("GHOST")
                : *FString::Printf(TEXT("J%d"), Record.EliminatorPlayerIndex + 1),
            Record.VictimPlayerIndex + 1);
    }
    if (MatchState->GetEliminationHistory().IsEmpty())
        History += TEXT("Nenhuma eliminacao registrada.");
    HistoryText->SetText(FText::FromString(History));
}

FString UNSMatchConclusionWidget::FormatFaction(const FName FactionId)
{
    if (FactionId == TEXT("pharaoh")) return TEXT("Terras do Farao");
    if (FactionId == TEXT("steam")) return TEXT("Era do Vapor");
    if (FactionId == TEXT("round_table")) return TEXT("Tavola Redonda");
    if (FactionId == TEXT("powerful_family")) return TEXT("Poderosa Familia");
    return TEXT("Sem registro");
}

FString UNSMatchConclusionWidget::FormatDuration(const float Seconds)
{
    const int32 Total = FMath::Max(0, FMath::RoundToInt(Seconds));
    return FString::Printf(TEXT("%02d:%02d"), Total / 60, Total % 60);
}

void UNSMatchConclusionWidget::HandleSpectate()
{
    if (CurrentGameMode.IsValid())
        CurrentGameMode->ChooseSpectateAfterElimination();
}

void UNSMatchConclusionWidget::HandleExit()
{
    if (CurrentGameMode.IsValid()) CurrentGameMode->LeaveMatchAfterElimination();
}

void UNSMatchConclusionWidget::HandlePreviousArena()
{
    if (CurrentGameMode.IsValid()) CurrentGameMode->SpectateRelativePlayer(-1);
}

void UNSMatchConclusionWidget::HandleNextArena()
{
    if (CurrentGameMode.IsValid()) CurrentGameMode->SpectateRelativePlayer(1);
}

void UNSMatchConclusionWidget::HandleReturnToMenu()
{
    if (CurrentGameMode.IsValid()) CurrentGameMode->ReturnToMainMenuFromResults();
}

void UNSMatchConclusionWidget::HandlePlayAgain()
{
    if (CurrentGameMode.IsValid()) CurrentGameMode->PlayAgainFromResults();
}

bool UNSMatchConclusionWidget::IsEliminationChoiceVisible() const
{
    return SpectateButton && SpectateButton->GetVisibility() == ESlateVisibility::Visible;
}

bool UNSMatchConclusionWidget::IsSpectatorBarVisible() const
{
    return SpectatorBar && SpectatorBar->GetVisibility() == ESlateVisibility::Visible;
}

bool UNSMatchConclusionWidget::IsFinalResultVisible() const
{
    return ReplayButton && ReplayButton->GetVisibility() == ESlateVisibility::Visible;
}

bool UNSMatchConclusionWidget::IsResultContentReady() const
{
    return IsFinalResultVisible() && RankingText && StatisticsText && HistoryText &&
        RankingText->GetText().ToString().Contains(TEXT("1o")) &&
        RankingText->GetText().ToString().Contains(TEXT("8o")) &&
        StatisticsText->GetText().ToString().Contains(TEXT("DADOS CONFIRMADOS"));
}

FString UNSMatchConclusionWidget::GetRenderedResultText() const
{
    return FString::Printf(TEXT("%s\n%s\n%s"),
        RankingText ? *RankingText->GetText().ToString() : TEXT(""),
        StatisticsText ? *StatisticsText->GetText().ToString() : TEXT(""),
        HistoryText ? *HistoryText->GetText().ToString() : TEXT(""));
}

bool UNSMatchConclusionWidget::TriggerSpectateForAutomation()
{
    if (!CurrentGameMode.IsValid()) return false;
    return CurrentGameMode->ChooseSpectateAfterElimination();
}

bool UNSMatchConclusionWidget::TriggerExitForAutomation()
{
    if (!CurrentGameMode.IsValid()) return false;
    return CurrentGameMode->LeaveMatchAfterElimination();
}

bool UNSMatchConclusionWidget::TriggerReplayForAutomation()
{
    if (!CurrentGameMode.IsValid()) return false;
    return CurrentGameMode->PlayAgainFromResults();
}

bool UNSMatchConclusionWidget::TriggerMenuForAutomation()
{
    if (!CurrentGameMode.IsValid()) return false;
    return CurrentGameMode->ReturnToMainMenuFromResults();
}
