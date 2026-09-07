#include "UI/Strategy/NSWarCouncilWidget.h"

#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/TextBlock.h"
#include "UI/Strategy/NSCouncilRewardCardWidget.h"
#include "UI/Style/NSUIStyle.h"

namespace NSCouncilUMG
{
    template <typename T>
    T* Add(UWidgetTree* Tree, UCanvasPanel* Canvas, const FName Name, const int32 Z = 0)
    {
        T* Widget = Tree->ConstructWidget<T>(T::StaticClass(), Name);
        Canvas->AddChildToCanvas(Widget)->SetZOrder(Z);
        return Widget;
    }
}

void UNSWarCouncilWidget::NativeOnInitialized()
{
    Super::NativeOnInitialized();
    if (!WidgetTree || WidgetTree->RootWidget) return;

    RootCanvas = WidgetTree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), TEXT("WarCouncilRoot"));
    WidgetTree->RootWidget = RootCanvas;
    Backdrop = NSCouncilUMG::Add<UBorder>(WidgetTree, RootCanvas, TEXT("WarCouncilBackdrop"), 0);
    Backdrop->SetBrush(NSUIStyle::MakePanelBrush(FLinearColor(0.006f, 0.010f, 0.018f, 0.80f), 0.0f));
    Modal = NSCouncilUMG::Add<UBorder>(WidgetTree, RootCanvas, TEXT("WarCouncilModal"), 1);
    PickOrderPanel = NSCouncilUMG::Add<UBorder>(WidgetTree, RootCanvas, TEXT("WarCouncilPickOrder"), 2);
    TitleText = NSCouncilUMG::Add<UTextBlock>(WidgetTree, RootCanvas, TEXT("WarCouncilTitle"), 3);
    SubtitleText = NSCouncilUMG::Add<UTextBlock>(WidgetTree, RootCanvas, TEXT("WarCouncilSubtitle"), 3);
    TimerText = NSCouncilUMG::Add<UTextBlock>(WidgetTree, RootCanvas, TEXT("WarCouncilTimer"), 3);
    StatusText = NSCouncilUMG::Add<UTextBlock>(WidgetTree, RootCanvas, TEXT("WarCouncilStatus"), 4);
    PickOrderTitle = NSCouncilUMG::Add<UTextBlock>(WidgetTree, RootCanvas, TEXT("WarCouncilPickOrderTitle"), 4);
    ToastText = NSCouncilUMG::Add<UTextBlock>(WidgetTree, RootCanvas, TEXT("WarCouncilToast"), 9);
    NSUIStyle::SetTextStyle(TitleText, 21, NSUIStyle::Gold(), ETextJustify::Center);
    NSUIStyle::SetTextStyle(SubtitleText, 11, NSUIStyle::Text(), ETextJustify::Center);
    NSUIStyle::SetTextStyle(TimerText, 13, NSUIStyle::Teal(), ETextJustify::Right);
    NSUIStyle::SetTextStyle(StatusText, 10, NSUIStyle::MutedText(), ETextJustify::Center);
    NSUIStyle::SetTextStyle(PickOrderTitle, 10, NSUIStyle::Gold(), ETextJustify::Center);
    NSUIStyle::SetTextStyle(ToastText, 10, NSUIStyle::Success(), ETextJustify::Center);
    StatusText->SetAutoWrapText(true);
    ToastText->SetAutoWrapText(true);
    for (int32 Index = 0; Index < 8; ++Index)
    {
        UBorder* Row = NSCouncilUMG::Add<UBorder>(WidgetTree, RootCanvas,
            *FString::Printf(TEXT("CouncilPickRow%d"), Index), 4);
        UTextBlock* Text = NSCouncilUMG::Add<UTextBlock>(WidgetTree, RootCanvas,
            *FString::Printf(TEXT("CouncilPickText%d"), Index), 5);
        NSUIStyle::SetTextStyle(Text, 9, NSUIStyle::Text());
        Text->SetAutoWrapText(true);
        PickRows.Add(Row);
        PickRowTexts.Add(Text);
    }
    for (int32 Index = 0; Index < 10; ++Index)
    {
        UNSCouncilRewardCardWidget* Card = NSCouncilUMG::Add<UNSCouncilRewardCardWidget>(WidgetTree,
            RootCanvas, *FString::Printf(TEXT("CouncilReward%d"), Index), 6);
        Card->OnArmed.AddDynamic(this, &UNSWarCouncilWidget::HandleRewardArmed);
        Card->OnConfirmed.AddDynamic(this, &UNSWarCouncilWidget::HandleRewardConfirmed);
        RewardCards.Add(Card);
    }
    SetVisibility(ESlateVisibility::Collapsed);
}

void UNSWarCouncilWidget::Refresh(const FNSBoardScreenLayout& Layout,
    const FNSCouncilPublicState& PublicState, const TArray<FNSMatchPlayerData>& Players,
    const float SecondsRemaining)
{
    if (PublicState.PickPhase == ENSCouncilPickPhase::None)
    {
        SetVisibility(ESlateVisibility::Collapsed);
        return;
    }
    SetVisibility(ESlateVisibility::Visible);
    if (LastCouncilIndex != PublicState.CouncilIndex || LastCouncilRound != PublicState.Round)
    {
        LastCouncilIndex = PublicState.CouncilIndex;
        LastCouncilRound = PublicState.Round;
        LastPickCount = 0;
        ArmedOptionIndex = INDEX_NONE;
        ToastRemaining = 0.0f;
        ToastMessage.Empty();
        StatusMessage.Empty();
    }
    const float Delta = GetWorld() ? GetWorld()->GetDeltaSeconds() : 0.016f;
    ToastRemaining = FMath::Max(0.0f, ToastRemaining - FMath::Max(0.0f, Delta));
    if (PublicState.Picks.Num() > LastPickCount)
    {
        const FNSCouncilPickRecord& Pick = PublicState.Picks.Last();
        const FNSMatchPlayerData* Picker = FindPlayer(Players, PublicState.PickOrder.IsValidIndex(Pick.PickOrder)
            ? PublicState.PickOrder[Pick.PickOrder] : INDEX_NONE);
        ToastMessage = FString::Printf(TEXT("%s recebeu uma recompensa do Conselho"), *PlayerLabel(Picker));
        ToastRemaining = 2.5f;
        ArmedOptionIndex = INDEX_NONE;
    }
    LastPickCount = PublicState.Picks.Num();

    const float Scale = FMath::Max(0.85f, Layout.PixelScale);
    const float Margin = 12.0f * Scale;
    const FVector2D ModalSize(FMath::Clamp(Layout.ViewWidth * 0.975f, 1040.0f * Scale, 1500.0f * Scale),
        FMath::Clamp(Layout.ViewHeight * 0.92f, 600.0f * Scale, 920.0f * Scale));
    const FVector2D ModalOrigin((Layout.ViewWidth - ModalSize.X) * 0.5f,
        (Layout.ViewHeight - ModalSize.Y) * 0.5f);
    Place(Backdrop, FVector2D::ZeroVector, FVector2D(Layout.ViewWidth, Layout.ViewHeight));
    Modal->SetBrush(NSUIStyle::MakePanelBrush(NSUIStyle::Ink(), 14.0f, NSUIStyle::Gold(), 1.8f));
    Place(Modal, ModalOrigin, ModalSize);
    Place(TitleText, ModalOrigin + FVector2D(26.0f * Scale, 14.0f * Scale),
        FVector2D(ModalSize.X - 52.0f * Scale, 28.0f * Scale));
    Place(SubtitleText, ModalOrigin + FVector2D(32.0f * Scale, 45.0f * Scale),
        FVector2D(ModalSize.X - 64.0f * Scale, 22.0f * Scale));
    Place(TimerText, ModalOrigin + FVector2D(ModalSize.X - 108.0f * Scale, 15.0f * Scale),
        FVector2D(78.0f * Scale, 22.0f * Scale));
    TitleText->SetText(FText::FromString(FString::Printf(TEXT("CONSELHO DE GUERRA  —  RODADA %d"), PublicState.Round)));
    const int32 CurrentPlayerIndex = PublicState.GetCurrentPlayerIndex();
    const FNSMatchPlayerData* CurrentPlayer = FindPlayer(Players, CurrentPlayerIndex);
    const FString PhaseLine = PublicState.PickPhase == ENSCouncilPickPhase::Analysis
        ? TEXT("ANALISE AS 10 OPÇÕES • MENOR VIDA, MELHOR COLOCAÇÃO, DESEMPATE PELA SEED")
        : (PublicState.PickPhase == ENSCouncilPickPhase::Picking
            ? (CurrentPlayerIndex == 0 ? TEXT("SUA VEZ DE ESCOLHER UMA RECOMPENSA")
                : FString::Printf(TEXT("AGUARDANDO A ESCOLHA DE %s"), *PlayerLabel(CurrentPlayer)))
            : TEXT("CONSELHO CONCLUIDO • RETORNANDO À PARTIDA"));
    SubtitleText->SetText(FText::FromString(PhaseLine));
    TimerText->SetText(FText::FromString(FString::Printf(TEXT("%02ds"),
        FMath::Max(0, FMath::CeilToInt(SecondsRemaining)))));
    TimerText->SetColorAndOpacity(FSlateColor(SecondsRemaining <= 5.0f ? NSUIStyle::Danger()
        : (SecondsRemaining <= 10.0f ? NSUIStyle::Warning() : NSUIStyle::Teal())));

    const float OrderWidth = FMath::Clamp(192.0f * Scale, 178.0f, 266.0f);
    const FVector2D OrderOrigin = ModalOrigin + FVector2D(16.0f * Scale, 82.0f * Scale);
    const float FooterHeight = 34.0f * Scale;
    const float OrderHeight = ModalSize.Y - 100.0f * Scale - FooterHeight;
    PickOrderPanel->SetBrush(NSUIStyle::MakePanelBrush(NSUIStyle::PanelSoft(), 8.0f,
        NSUIStyle::PanelRaised(), 1.0f));
    Place(PickOrderPanel, OrderOrigin, FVector2D(OrderWidth, OrderHeight));
    Place(PickOrderTitle, OrderOrigin + FVector2D(7.0f * Scale, 9.0f * Scale),
        FVector2D(OrderWidth - 14.0f * Scale, 18.0f * Scale));
    PickOrderTitle->SetText(FText::FromString(TEXT("ORDEM DE ESCOLHA")));
    const float RowGap = 4.0f * Scale;
    const float RowHeight = FMath::Max(25.0f * Scale,
        (OrderHeight - 38.0f * Scale - RowGap * 7.0f) / 8.0f);
    for (int32 Index = 0; Index < PickRows.Num(); ++Index)
    {
        const bool bHasPlayer = PublicState.PickOrder.IsValidIndex(Index);
        const int32 PlayerIndex = bHasPlayer ? PublicState.PickOrder[Index] : INDEX_NONE;
        const FNSMatchPlayerData* Player = FindPlayer(Players, PlayerIndex);
        const bool bCurrent = PlayerIndex == CurrentPlayerIndex && PublicState.PickPhase == ENSCouncilPickPhase::Picking;
        const bool bCompleted = Index < PublicState.CurrentPickIndex || PublicState.IsComplete();
        PickRows[Index]->SetVisibility(bHasPlayer ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
        PickRowTexts[Index]->SetVisibility(bHasPlayer ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
        if (!bHasPlayer) continue;
        const FLinearColor Fill = bCurrent ? FLinearColor(0.11f, 0.26f, 0.22f, 1.0f)
            : (bCompleted ? FLinearColor(0.045f, 0.075f, 0.07f, 1.0f) : NSUIStyle::Panel());
        PickRows[Index]->SetBrush(NSUIStyle::MakePanelBrush(Fill, 4.0f,
            bCurrent ? NSUIStyle::Teal() : (bCompleted ? NSUIStyle::Success() : NSUIStyle::PanelRaised()),
            bCurrent ? 1.5f : 0.7f));
        const FString State = bCurrent ? (PlayerIndex == 0 ? TEXT("SUA VEZ") : TEXT("ESCOLHENDO"))
            : (bCompleted ? TEXT("CONCLUIDO") : TEXT("AGUARDA"));
        PickRowTexts[Index]->SetText(FText::FromString(FString::Printf(TEXT("%d. %s\n%d VIDA  •  %s"),
            Index + 1, *PlayerLabel(Player), Player ? Player->Health : 0, *State)));
        PickRowTexts[Index]->SetColorAndOpacity(FSlateColor(bCurrent ? NSUIStyle::Teal()
            : (bCompleted ? NSUIStyle::MutedText() : NSUIStyle::Text())));
        const FVector2D RowPosition = OrderOrigin + FVector2D(8.0f * Scale,
            33.0f * Scale + Index * (RowHeight + RowGap));
        Place(PickRows[Index], RowPosition, FVector2D(OrderWidth - 16.0f * Scale, RowHeight));
        Place(PickRowTexts[Index], RowPosition + FVector2D(6.0f * Scale, 3.0f * Scale),
            FVector2D(OrderWidth - 28.0f * Scale, RowHeight - 6.0f * Scale));
    }

    const FVector2D CardsOrigin(OrderOrigin.X + OrderWidth + 14.0f * Scale, OrderOrigin.Y);
    const float CardsWidth = ModalOrigin.X + ModalSize.X - CardsOrigin.X - 16.0f * Scale;
    const float CardGap = 8.0f * Scale;
    constexpr int32 CardColumns = 5;
    const float CardWidth = (CardsWidth - CardGap * (CardColumns - 1)) /
        static_cast<float>(CardColumns);
    const float CardHeight = (OrderHeight - CardGap) * 0.5f;
    const FNSMatchPlayerData* LocalPlayer = FindPlayer(Players, 0);
    const bool bLocalTurn = PublicState.PickPhase == ENSCouncilPickPhase::Picking && CurrentPlayerIndex == 0;
    for (int32 Index = 0; Index < RewardCards.Num(); ++Index)
    {
        const FNSCouncilRewardOption* Option = PublicState.Options.IsValidIndex(Index) ? &PublicState.Options[Index] : nullptr;
        const FNSMatchPlayerData* ChosenBy = Option && Option->bConsumed
            ? FindPlayer(Players, Option->ChosenByPlayerIndex) : nullptr;
        const bool bSelectable = bLocalTurn && Option && !Option->bConsumed;
        RewardCards[Index]->Configure(Option, bSelectable, Option && Option->OptionIndex == ArmedOptionIndex,
            Option && HasDoctrineSynergy(*Option, LocalPlayer), PlayerLabel(ChosenBy), Scale);
        const FVector2D Position = CardsOrigin + FVector2D(
            (Index % CardColumns) * (CardWidth + CardGap),
            (Index / CardColumns) * (CardHeight + CardGap));
        Place(RewardCards[Index], Position, FVector2D(CardWidth, CardHeight));
    }
    const FString DefaultStatus = PublicState.PickPhase == ENSCouncilPickPhase::Analysis
        ? TEXT("O pool é público. A ordem considera Vida, colocação e desempate determinístico.")
        : (bLocalTurn ? TEXT("Primeiro clique destaca; o segundo confirma sua recompensa.")
            : TEXT("O tabuleiro permanece bloqueado enquanto o Conselho resolve as escolhas."));
    StatusText->SetText(FText::FromString(StatusMessage.IsEmpty() ? DefaultStatus : StatusMessage));
    Place(StatusText, ModalOrigin + FVector2D(OrderWidth + 34.0f * Scale, ModalSize.Y - 30.0f * Scale),
        FVector2D(ModalSize.X - OrderWidth - 52.0f * Scale, 18.0f * Scale));
    ToastText->SetText(FText::FromString(ToastMessage));
    ToastText->SetRenderOpacity(ToastRemaining > 0.0f ? FMath::Min(1.0f, ToastRemaining * 2.0f) : 0.0f);
    // O aviso pertence ao modal. Acima dele podia ficar rente ao limite da
    // viewport ou parcialmente encoberto pela barra superior em resolucoes
    // menores; a faixa livre do rodape preserva a leitura das recompensas.
    Place(ToastText, FVector2D(ModalOrigin.X + ModalSize.X * 0.27f,
        ModalOrigin.Y + ModalSize.Y - 57.0f * Scale),
        FVector2D(ModalSize.X * 0.46f, 22.0f * Scale));
}

void UNSWarCouncilWidget::SetStatusMessage(const FString& InMessage)
{
    StatusMessage = InMessage;
}

void UNSWarCouncilWidget::HandleRewardArmed(const int32 OptionIndex)
{
    ArmedOptionIndex = OptionIndex;
    StatusMessage = TEXT("Recompensa destacada. Clique novamente nela para confirmar.");
}

void UNSWarCouncilWidget::HandleRewardConfirmed(const int32 OptionIndex)
{
    if (OptionIndex == INDEX_NONE) return;
    OnRewardConfirmed.Broadcast(OptionIndex);
}

void UNSWarCouncilWidget::Place(UWidget* Widget, const FVector2D& Position,
    const FVector2D& Size) const
{
    if (UCanvasPanelSlot* CanvasSlot = Widget ? Cast<UCanvasPanelSlot>(Widget->Slot) : nullptr)
    {
        CanvasSlot->SetPosition(Position);
        CanvasSlot->SetSize(Size);
    }
}

const FNSMatchPlayerData* UNSWarCouncilWidget::FindPlayer(const TArray<FNSMatchPlayerData>& Players,
    const int32 PlayerIndex)
{
    return Players.FindByPredicate([PlayerIndex](const FNSMatchPlayerData& Player)
        { return Player.PlayerIndex == PlayerIndex; });
}

FString UNSWarCouncilWidget::PlayerLabel(const FNSMatchPlayerData* Player)
{
    if (!Player) return TEXT("JOGADOR");
    if (Player->bLocalPlayer) return TEXT("VOCE");
    const FString Name = Player->DisplayName.ToString();
    return Name.IsEmpty() ? FString::Printf(TEXT("JOGADOR %d"), Player->PlayerIndex + 1) : Name.ToUpper();
}

bool UNSWarCouncilWidget::HasDoctrineSynergy(const FNSCouncilRewardOption& Option,
    const FNSMatchPlayerData* LocalPlayer)
{
    if (!LocalPlayer || LocalPlayer->DoctrineCategoryId.IsNone()) return false;
    FString Category = LocalPlayer->DoctrineCategoryId.ToString();
    if (Category.Equals(TEXT("base_development"), ESearchCase::IgnoreCase))
        Category = TEXT("base");
    return Option.DoctrineSynergyTags.ContainsByPredicate([&Category](const FName Tag)
        { return Tag.ToString().Contains(Category, ESearchCase::IgnoreCase); });
}
