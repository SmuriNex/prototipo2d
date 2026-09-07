#include "UI/Match/NSStandingsWidget.h"

#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/ProgressBar.h"
#include "Components/TextBlock.h"
#include "Core/NSMatchGameState.h"
#include "UI/Style/NSUIStyle.h"

namespace NSStandingsPrivate
{
    template <typename T>
    T* Add(UWidgetTree* Tree, UCanvasPanel* Canvas, const FName Name, const int32 ZOrder = 0)
    {
        T* Widget = Tree->ConstructWidget<T>(T::StaticClass(), Name);
        UCanvasPanelSlot* Slot = Canvas->AddChildToCanvas(Widget);
        Slot->SetZOrder(ZOrder);
        return Widget;
    }

    void Place(UWidget* Widget, const FVector2D& Position, const FVector2D& Size)
    {
        if (!Widget) return;
        if (UCanvasPanelSlot* CanvasSlot = Cast<UCanvasPanelSlot>(Widget->Slot))
        {
            CanvasSlot->SetPosition(Position);
            CanvasSlot->SetSize(Size);
        }
    }

    FString CompactDoctrineLabel(const FName CategoryId)
    {
        if (CategoryId == TEXT("base_development")) return TEXT("BASE");
        return FNSUIStyle::HumanizeCategory(CategoryId).ToUpper();
    }
}

void UNSStandingsWidget::NativeOnInitialized()
{
    Super::NativeOnInitialized();
    BuildVisualTree();
}

void UNSStandingsWidget::BuildVisualTree()
{
    if (!WidgetTree || WidgetTree->RootWidget) return;
    RootCanvas = WidgetTree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), TEXT("StandingsRoot"));
    RootCanvas->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
    WidgetTree->RootWidget = RootCanvas;

    Background = NSStandingsPrivate::Add<UBorder>(WidgetTree, RootCanvas, TEXT("StandingsBackground"));
    Background->SetPadding(FMargin(4.0f));
    Background->SetVisibility(ESlateVisibility::HitTestInvisible);
    Background->SetBrush(FNSUIStyle::MakePanelBrush(FNSUIStyle::Panel(), 8.0f,
        FLinearColor(0.19f, 0.31f, 0.33f, 0.92f), 1.0f));
    Title = NSStandingsPrivate::Add<UTextBlock>(WidgetTree, RootCanvas, TEXT("StandingsTitle"), 2);
    Title->SetVisibility(ESlateVisibility::HitTestInvisible);

    Rows.Reserve(8);
    Portraits.Reserve(8);
    PositionTexts.Reserve(8);
    PortraitTexts.Reserve(8);
    NameTexts.Reserve(8);
    StateTexts.Reserve(8);
    HealthTexts.Reserve(8);
    HealthBars.Reserve(8);
    DoctrineBadges.Reserve(8);
    DoctrineTexts.Reserve(8);
    for (int32 Index = 0; Index < 8; ++Index)
    {
        UBorder* Row = NSStandingsPrivate::Add<UBorder>(WidgetTree, RootCanvas,
            *FString::Printf(TEXT("StandingRow_%d"), Index), 1);
        Row->SetVisibility(ESlateVisibility::HitTestInvisible);
        Rows.Add(Row);
        UBorder* Portrait = NSStandingsPrivate::Add<UBorder>(WidgetTree, RootCanvas,
            *FString::Printf(TEXT("StandingPortrait_%d"), Index), 2);
        Portrait->SetVisibility(ESlateVisibility::HitTestInvisible);
        Portraits.Add(Portrait);
        UTextBlock* Position = NSStandingsPrivate::Add<UTextBlock>(WidgetTree, RootCanvas,
            *FString::Printf(TEXT("StandingPosition_%d"), Index), 4);
        UTextBlock* PortraitText = NSStandingsPrivate::Add<UTextBlock>(WidgetTree, RootCanvas,
            *FString::Printf(TEXT("StandingPortraitText_%d"), Index), 4);
        UTextBlock* Name = NSStandingsPrivate::Add<UTextBlock>(WidgetTree, RootCanvas,
            *FString::Printf(TEXT("StandingName_%d"), Index), 3);
        UTextBlock* State = NSStandingsPrivate::Add<UTextBlock>(WidgetTree, RootCanvas,
            *FString::Printf(TEXT("StandingState_%d"), Index), 3);
        UTextBlock* Health = NSStandingsPrivate::Add<UTextBlock>(WidgetTree, RootCanvas,
            *FString::Printf(TEXT("StandingHealthText_%d"), Index), 3);
        UProgressBar* HealthBar = NSStandingsPrivate::Add<UProgressBar>(WidgetTree, RootCanvas,
            *FString::Printf(TEXT("StandingHealthBar_%d"), Index), 3);
        UBorder* DoctrineBadge = NSStandingsPrivate::Add<UBorder>(WidgetTree, RootCanvas,
            *FString::Printf(TEXT("StandingDoctrineBadge_%d"), Index), 3);
        UTextBlock* DoctrineText = NSStandingsPrivate::Add<UTextBlock>(WidgetTree, RootCanvas,
            *FString::Printf(TEXT("StandingDoctrineText_%d"), Index), 4);
        for (UTextBlock* Text : { Position, PortraitText, Name, State, Health, DoctrineText })
        {
            Text->SetAutoWrapText(false);
            Text->SetVisibility(ESlateVisibility::HitTestInvisible);
        }
        HealthBar->SetVisibility(ESlateVisibility::HitTestInvisible);
        DoctrineBadge->SetVisibility(ESlateVisibility::Collapsed);
        PositionTexts.Add(Position);
        PortraitTexts.Add(PortraitText);
        NameTexts.Add(Name);
        StateTexts.Add(State);
        HealthTexts.Add(Health);
        HealthBars.Add(HealthBar);
        DoctrineBadges.Add(DoctrineBadge);
        DoctrineTexts.Add(DoctrineText);
    }
}

void UNSStandingsWidget::Refresh(const FNSBoardScreenLayout& Layout,
    const ANSMatchGameState* MatchState, const int32 ObservedPlayerIndex)
{
    if (!RootCanvas) BuildVisualTree();
    if (!RootCanvas) return;
    PlaceSelf(Layout.StandingsBox);

    const FVector2D Size = Layout.StandingsBox.GetSize();
    const float Scale = Layout.PixelScale;
    const float InnerPadding = 4.0f * Scale;
    const float TitleHeight = 23.0f * Scale;
    NSStandingsPrivate::Place(Background, FVector2D::ZeroVector, Size);
    NSStandingsPrivate::Place(Title, FVector2D(InnerPadding, 1.0f * Scale),
        FVector2D(Size.X - InnerPadding * 2.0f, TitleHeight - 1.0f * Scale));

    TArray<const FNSMatchPlayerData*> OrderedPlayers;
    if (MatchState)
    {
        for (const FNSMatchPlayerData& Player : MatchState->GetMatchPlayers()) OrderedPlayers.Add(&Player);
        OrderedPlayers.Sort([](const FNSMatchPlayerData& A, const FNSMatchPlayerData& B)
        {
            if (A.bEliminated != B.bEliminated) return !A.bEliminated;
            if (A.RankingPosition != B.RankingPosition) return A.RankingPosition < B.RankingPosition;
            if (A.Health != B.Health) return A.Health > B.Health;
            return A.PlayerIndex < B.PlayerIndex;
        });
    }
    RenderedAliveCount = MatchState ? MatchState->CountAlivePlayers() : 0;
    Title->SetText(FText::FromString(FString::Printf(TEXT("REDE  |  %d EM JOGO"), RenderedAliveCount)));
    FNSUIStyle::SetTextStyle(Title, FMath::RoundToInt(FNSUIStyle::ScaledFont(9.0f, Scale)),
        FNSUIStyle::MutedText(), ETextJustify::Center);

    const float RowGap = 2.0f * Scale;
    const float AvailableHeight = FMath::Max(1.0f, Size.Y - TitleHeight - InnerPadding * 2.0f);
    const float RowHeight = FMath::Max(24.0f * Scale, (AvailableHeight - RowGap * 7.0f) / 8.0f);
    PlayerAtVisualRow.SetNum(8);
    const FNSCouncilPublicState* Council = MatchState ? &MatchState->GetCouncilPublicState() : nullptr;
    const int32 CurrentCouncilPlayer = Council && Council->PickPhase == ENSCouncilPickPhase::Picking
        ? Council->GetCurrentPlayerIndex() : INDEX_NONE;
    const int32 CurrentOpponent = MatchState ? MatchState->GetCurrentOpponentIndex() : INDEX_NONE;
    const bool bOpponentRevealed = MatchState && MatchState->IsCurrentOpponentRevealed();
    const bool bOpponentGhost = MatchState && MatchState->IsCurrentOpponentGhost();
    const bool bHasObservedArena = ObservedPlayerIndex != INDEX_NONE;

    for (int32 RowIndex = 0; RowIndex < 8; ++RowIndex)
    {
        const FVector2D RowPos(InnerPadding, TitleHeight + InnerPadding + RowIndex * (RowHeight + RowGap));
        const FVector2D RowSize(FMath::Max(1.0f, Size.X - InnerPadding * 2.0f), RowHeight);
        NSStandingsPrivate::Place(Rows[RowIndex], RowPos, RowSize);
        if (!OrderedPlayers.IsValidIndex(RowIndex))
        {
            SetRowVisibility(RowIndex, ESlateVisibility::Collapsed);
            PlayerAtVisualRow[RowIndex] = INDEX_NONE;
            continue;
        }
        SetRowVisibility(RowIndex, ESlateVisibility::HitTestInvisible);
        const FNSMatchPlayerData& Player = *OrderedPlayers[RowIndex];
        PlayerAtVisualRow[RowIndex] = Player.PlayerIndex;
        const bool bLocal = Player.bLocalPlayer;
        const bool bOpponent = bOpponentRevealed && !bOpponentGhost &&
            Player.PlayerIndex == CurrentOpponent;
        const bool bObserved = Player.PlayerIndex == ObservedPlayerIndex && !bLocal;
        const bool bReturnToOwnArena = bLocal && bHasObservedArena;
        const bool bCouncilPicking = Player.PlayerIndex == CurrentCouncilPlayer;
        FString State = TEXT("AGUARDA");
        FLinearColor StateColor = FNSUIStyle::MutedText();
        FLinearColor RowFill = FNSUIStyle::PanelRaised();
        FLinearColor RowBorder(0.16f, 0.23f, 0.25f, 0.88f);
        if (Player.bEliminated)
        {
            State = TEXT("ELIMINADO");
            StateColor = FLinearColor(0.50f, 0.53f, 0.55f, 1.0f);
            RowFill = FLinearColor(0.055f, 0.065f, 0.072f, 0.92f);
            RowBorder = FLinearColor(0.20f, 0.22f, 0.23f, 0.80f);
        }
        else if (bReturnToOwnArena)
        {
            State = TEXT("VOLTAR PARA\nMINHA ARENA");
            StateColor = FLinearColor(0.45f, 0.74f, 0.98f, 1.0f);
            RowFill = FLinearColor(0.055f, 0.16f, 0.155f, 0.98f);
            RowBorder = StateColor;
        }
        else if (bCouncilPicking)
        {
            State = TEXT("ESCOLHENDO");
            StateColor = FNSUIStyle::Gold();
            RowFill = FLinearColor(0.18f, 0.145f, 0.065f, 0.98f);
            RowBorder = FNSUIStyle::Gold();
        }
        else if (bLocal)
        {
            State = TEXT("VOCÊ");
            StateColor = FNSUIStyle::Teal();
            RowFill = FLinearColor(0.055f, 0.16f, 0.155f, 0.98f);
            RowBorder = FNSUIStyle::Teal();
        }
        else if (bOpponent)
        {
            State = MatchState && MatchState->GetMatchPhase() == ENSMatchPhase::Combat
                ? TEXT("EM COMBATE") : TEXT("ADVERSÁRIO");
            StateColor = FNSUIStyle::Danger();
            RowFill = FLinearColor(0.18f, 0.070f, 0.070f, 0.98f);
            RowBorder = FNSUIStyle::Danger();
        }
        else if (bObserved)
        {
            State = TEXT("OBSERVADO");
            StateColor = FLinearColor(0.45f, 0.74f, 0.98f, 1.0f);
            RowFill = FLinearColor(0.055f, 0.105f, 0.18f, 0.98f);
            RowBorder = FLinearColor(0.45f, 0.74f, 0.98f, 1.0f);
        }
        SetRowStyle(RowIndex, RowFill, RowBorder);

        const float PortraitSize = FMath::Clamp(RowHeight - 7.0f * Scale, 18.0f * Scale, 30.0f * Scale);
        const FVector2D PortraitPos = RowPos + FVector2D(13.0f * Scale, (RowHeight - PortraitSize) * 0.5f);
        NSStandingsPrivate::Place(Portraits[RowIndex], PortraitPos, FVector2D(PortraitSize, PortraitSize));
        NSStandingsPrivate::Place(PositionTexts[RowIndex], RowPos + FVector2D(1.0f * Scale, 3.0f * Scale),
            FVector2D(13.0f * Scale, RowHeight - 6.0f * Scale));
        NSStandingsPrivate::Place(PortraitTexts[RowIndex], PortraitPos, FVector2D(PortraitSize, PortraitSize));
        const float ContentLeft = 18.0f * Scale + PortraitSize;
        const float HealthWidth = 27.0f * Scale;
        const float ContentRight = 3.0f * Scale + HealthWidth;
        const float ContentWidth = FMath::Max(30.0f * Scale, RowSize.X - ContentLeft - ContentRight);
        NSStandingsPrivate::Place(NameTexts[RowIndex], RowPos + FVector2D(ContentLeft, 2.0f * Scale),
            FVector2D(ContentWidth, RowHeight * 0.30f));
        const float SecondaryTop = RowHeight * 0.34f;
        const float SecondaryHeight = RowHeight * 0.20f;
        const float DoctrineTop = RowHeight * 0.57f;
        const float DoctrineHeight = RowHeight * 0.22f;
        NSStandingsPrivate::Place(StateTexts[RowIndex],
            RowPos + FVector2D(ContentLeft, SecondaryTop),
            FVector2D(ContentWidth, bReturnToOwnArena
                ? RowHeight * 0.42f : SecondaryHeight));
        NSStandingsPrivate::Place(HealthTexts[RowIndex], RowPos + FVector2D(RowSize.X - HealthWidth - 2.0f * Scale, 2.0f * Scale),
            FVector2D(HealthWidth, RowHeight * 0.30f));
        NSStandingsPrivate::Place(HealthBars[RowIndex], RowPos + FVector2D(ContentLeft, RowHeight - 6.0f * Scale),
            FVector2D(ContentWidth, FMath::Max(3.0f * Scale, RowHeight * 0.10f)));

        const bool bHasDoctrine = !Player.DoctrineDisplayName.IsEmpty();
        const float BadgeWidth = ContentWidth;
        const FVector2D BadgePos = RowPos + FVector2D(ContentLeft, DoctrineTop);
        NSStandingsPrivate::Place(DoctrineBadges[RowIndex], BadgePos,
            FVector2D(BadgeWidth, DoctrineHeight));
        NSStandingsPrivate::Place(DoctrineTexts[RowIndex], BadgePos + FVector2D(2.0f * Scale, 0.0f),
            FVector2D(BadgeWidth - 4.0f * Scale, DoctrineHeight));
        const bool bShowDoctrine = bHasDoctrine && !bReturnToOwnArena;
        DoctrineBadges[RowIndex]->SetVisibility(bShowDoctrine ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
        DoctrineTexts[RowIndex]->SetVisibility(bShowDoctrine ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);

        const FLinearColor PortraitColor = Player.bEliminated ? FLinearColor(0.16f, 0.18f, 0.19f, 1.0f)
            : FLinearColor(Player.PortraitColor);
        Portraits[RowIndex]->SetBrush(FNSUIStyle::MakePanelBrush(PortraitColor, PortraitSize * 0.5f,
            Player.bEliminated ? FLinearColor(0.32f, 0.34f, 0.35f, 1.0f) : RowBorder, 1.0f));
        const FLinearColor HealthColor = Player.Health > 45 ? FNSUIStyle::HealthGood() :
            (Player.Health > 20 ? FNSUIStyle::Warning() : FNSUIStyle::HealthLow());
        HealthBars[RowIndex]->SetPercent(FMath::Clamp(Player.Health / 100.0f, 0.0f, 1.0f));
        HealthBars[RowIndex]->SetFillColorAndOpacity(Player.bEliminated ? FLinearColor(0.26f, 0.28f, 0.29f, 1.0f) : HealthColor);
        const FLinearColor DoctrineColor = FNSUIStyle::CategoryColor(Player.DoctrineCategoryId);
        DoctrineBadges[RowIndex]->SetBrush(FNSUIStyle::MakePanelBrush(
            FLinearColor(DoctrineColor.R * 0.18f, DoctrineColor.G * 0.18f, DoctrineColor.B * 0.18f, 0.96f),
            3.0f, DoctrineColor, 0.8f));
        PositionTexts[RowIndex]->SetText(FText::FromString(Player.RankingPosition > 0
            ? FString::FromInt(Player.RankingPosition) : TEXT("—")));
        PortraitTexts[RowIndex]->SetText(FText::FromString(bLocal ? TEXT("EU") : FString::FromInt(Player.PlayerIndex + 1)));
        NameTexts[RowIndex]->SetText(FText::FromString(bLocal ? TEXT("VOCÊ") : Player.DisplayName.ToString().ToUpper()));
        StateTexts[RowIndex]->SetText(FText::FromString(State));
        HealthTexts[RowIndex]->SetText(FText::FromString(FString::FromInt(FMath::Max(0, Player.Health))));
        DoctrineTexts[RowIndex]->SetText(FText::FromString(bHasDoctrine
            ? NSStandingsPrivate::CompactDoctrineLabel(Player.DoctrineCategoryId) : FString()));
        const int32 CaptionSize = FMath::RoundToInt(FNSUIStyle::ScaledFont(7.5f, Scale));
        FNSUIStyle::SetTextStyle(PositionTexts[RowIndex], CaptionSize, FNSUIStyle::MutedText(), ETextJustify::Center);
        FNSUIStyle::SetTextStyle(PortraitTexts[RowIndex], CaptionSize, FLinearColor(0.03f, 0.04f, 0.05f, 1.0f), ETextJustify::Center);
        FNSUIStyle::SetTextStyle(NameTexts[RowIndex], FMath::RoundToInt(FNSUIStyle::ScaledFont(9.0f, Scale)),
            Player.bEliminated ? FNSUIStyle::MutedText() : FNSUIStyle::Text(), ETextJustify::Left);
        const int32 StateSize = bReturnToOwnArena
            ? FMath::RoundToInt(FNSUIStyle::ScaledFont(7.0f, Scale)) : CaptionSize;
        FNSUIStyle::SetTextStyle(StateTexts[RowIndex], StateSize, StateColor, ETextJustify::Left);
        FNSUIStyle::SetTextStyle(HealthTexts[RowIndex], FMath::RoundToInt(FNSUIStyle::ScaledFont(9.0f, Scale)),
            HealthColor, ETextJustify::Right);
        FNSUIStyle::SetTextStyle(DoctrineTexts[RowIndex], FMath::RoundToInt(FNSUIStyle::ScaledFont(7.5f, Scale)),
            DoctrineColor, ETextJustify::Center);

        const int32* PreviousHealth = LastHealthByPlayer.Find(Player.PlayerIndex);
        if (PreviousHealth && *PreviousHealth != Player.Health) PulseByPlayer.FindOrAdd(Player.PlayerIndex) = 0.45f;
        LastHealthByPlayer.FindOrAdd(Player.PlayerIndex) = Player.Health;
    }
}

void UNSStandingsWidget::PlaceSelf(const FBox2D& Box)
{
    if (!Box.bIsValid) return;
    if (UCanvasPanelSlot* CanvasSlot = Cast<UCanvasPanelSlot>(this->Slot))
    {
        CanvasSlot->SetPosition(Box.Min);
        CanvasSlot->SetSize(Box.GetSize());
    }
}

void UNSStandingsWidget::SetRowStyle(const int32 Row, const FLinearColor& Fill, const FLinearColor& Border)
{
    if (Rows.IsValidIndex(Row) && Rows[Row])
        Rows[Row]->SetBrush(FNSUIStyle::MakePanelBrush(Fill, 4.0f, Border, 1.0f));
}

void UNSStandingsWidget::SetRowVisibility(const int32 Row, const ESlateVisibility RowVisibility)
{
    const auto Set = [Row, RowVisibility](const auto& Widgets)
    {
        if (Widgets.IsValidIndex(Row) && Widgets[Row]) Widgets[Row]->SetVisibility(RowVisibility);
    };
    Set(Rows); Set(Portraits); Set(PositionTexts); Set(PortraitTexts); Set(NameTexts); Set(StateTexts);
    Set(HealthTexts); Set(HealthBars); Set(DoctrineBadges); Set(DoctrineTexts);
}

void UNSStandingsWidget::NativeTick(const FGeometry& MyGeometry, const float InDeltaTime)
{
    Super::NativeTick(MyGeometry, InDeltaTime);
    for (int32 Row = 0; Row < PlayerAtVisualRow.Num(); ++Row)
    {
        if (!Rows.IsValidIndex(Row) || !Rows[Row]) continue;
        float* Remaining = PulseByPlayer.Find(PlayerAtVisualRow[Row]);
        const float Value = Remaining ? FMath::Max(0.0f, *Remaining - InDeltaTime) : 0.0f;
        if (Remaining) *Remaining = Value;
        const float Amount = Value > 0.0f ? FMath::Sin((1.0f - Value / 0.45f) * PI) * 0.035f : 0.0f;
        Rows[Row]->SetRenderTransformPivot(FVector2D(0.5f, 0.5f));
        Rows[Row]->SetRenderScale(FVector2D(1.0f + Amount, 1.0f + Amount));
    }
}
