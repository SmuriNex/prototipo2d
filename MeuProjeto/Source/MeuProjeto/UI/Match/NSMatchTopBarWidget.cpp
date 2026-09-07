#include "UI/Match/NSMatchTopBarWidget.h"

#include "Blueprint/WidgetTree.h"
#include "Board/NSBoardPlayerController.h"
#include "Components/Border.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/ProgressBar.h"
#include "Components/TextBlock.h"
#include "Core/NSBoardPlayerState.h"
#include "Core/NSMatchGameState.h"
#include "UI/Style/NSUIStyle.h"
#include "Misc/ConfigCacheIni.h"

namespace NSMatchTopBarPrivate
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
        if (UCanvasPanelSlot* Slot = Cast<UCanvasPanelSlot>(Widget->Slot))
        {
            Slot->SetPosition(Position);
            Slot->SetSize(Size);
        }
    }
}

void UNSMatchTopBarWidget::NativeOnInitialized()
{
    Super::NativeOnInitialized();
    BuildVisualTree();
}

void UNSMatchTopBarWidget::BuildVisualTree()
{
    if (!WidgetTree || WidgetTree->RootWidget) return;

    RootCanvas = WidgetTree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), TEXT("MatchTopBarRoot"));
    RootCanvas->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
    WidgetTree->RootWidget = RootCanvas;

    Background = NSMatchTopBarPrivate::Add<UBorder>(WidgetTree, RootCanvas, TEXT("MatchTopBarBackground"));
    Background->SetPadding(FMargin(3.0f));
    Background->SetVisibility(ESlateVisibility::HitTestInvisible);

    RoundBlock = NSMatchTopBarPrivate::Add<UBorder>(WidgetTree, RootCanvas, TEXT("MatchRoundBlock"), 1);
    PhaseBlock = NSMatchTopBarPrivate::Add<UBorder>(WidgetTree, RootCanvas, TEXT("MatchPhaseBlock"), 1);
    LifeBlock = NSMatchTopBarPrivate::Add<UBorder>(WidgetTree, RootCanvas, TEXT("MatchLifeBlock"), 1);
    GoldBlock = NSMatchTopBarPrivate::Add<UBorder>(WidgetTree, RootCanvas, TEXT("MatchGoldBlock"), 1);
    OpponentBlock = NSMatchTopBarPrivate::Add<UBorder>(WidgetTree, RootCanvas, TEXT("MatchOpponentBlock"), 1);
    for (UBorder* Block : { RoundBlock.Get(), PhaseBlock.Get(), LifeBlock.Get(), GoldBlock.Get(), OpponentBlock.Get() })
    {
        Block->SetPadding(FMargin(3.0f, 1.0f));
        Block->SetVisibility(ESlateVisibility::HitTestInvisible);
        SetBlockAppearance(Block, FNSUIStyle::PanelRaised(), FLinearColor(0.19f, 0.28f, 0.30f, 0.92f));
    }

    RoundLabel = NSMatchTopBarPrivate::Add<UTextBlock>(WidgetTree, RootCanvas, TEXT("MatchRoundLabel"), 2);
    RoundValue = NSMatchTopBarPrivate::Add<UTextBlock>(WidgetTree, RootCanvas, TEXT("MatchRoundValue"), 2);
    AliveLabel = NSMatchTopBarPrivate::Add<UTextBlock>(WidgetTree, RootCanvas, TEXT("MatchAliveLabel"), 2);
    AliveValue = NSMatchTopBarPrivate::Add<UTextBlock>(WidgetTree, RootCanvas, TEXT("MatchAliveValue"), 2);
    PhaseLabel = NSMatchTopBarPrivate::Add<UTextBlock>(WidgetTree, RootCanvas, TEXT("MatchPhaseLabel"), 2);
    PhaseTimer = NSMatchTopBarPrivate::Add<UTextBlock>(WidgetTree, RootCanvas, TEXT("MatchPhaseTimer"), 2);
    LifeLabel = NSMatchTopBarPrivate::Add<UTextBlock>(WidgetTree, RootCanvas, TEXT("MatchLifeLabel"), 2);
    LifeValue = NSMatchTopBarPrivate::Add<UTextBlock>(WidgetTree, RootCanvas, TEXT("MatchLifeValue"), 2);
    LifeBar = NSMatchTopBarPrivate::Add<UProgressBar>(WidgetTree, RootCanvas, TEXT("MatchLifeBar"), 2);
    GoldLabel = NSMatchTopBarPrivate::Add<UTextBlock>(WidgetTree, RootCanvas, TEXT("MatchGoldLabel"), 2);
    GoldValue = NSMatchTopBarPrivate::Add<UTextBlock>(WidgetTree, RootCanvas, TEXT("MatchGoldValue"), 2);
    OpponentLabel = NSMatchTopBarPrivate::Add<UTextBlock>(WidgetTree, RootCanvas, TEXT("MatchOpponentLabel"), 2);
    OpponentValue = NSMatchTopBarPrivate::Add<UTextBlock>(WidgetTree, RootCanvas, TEXT("MatchOpponentValue"), 2);
    for (UTextBlock* Text : { RoundLabel.Get(), RoundValue.Get(), AliveLabel.Get(), AliveValue.Get(),
        PhaseLabel.Get(), PhaseTimer.Get(), LifeLabel.Get(), LifeValue.Get(), GoldLabel.Get(),
        GoldValue.Get(), OpponentLabel.Get(), OpponentValue.Get() })
    {
        Text->SetVisibility(ESlateVisibility::HitTestInvisible);
        Text->SetAutoWrapText(false);
    }

    LifeBar->SetVisibility(ESlateVisibility::HitTestInvisible);
    LifeBar->SetFillColorAndOpacity(FNSUIStyle::HealthGood());
    LifeBar->SetPercent(1.0f);
}

void UNSMatchTopBarWidget::Refresh(const FNSBoardScreenLayout& Layout,
    const ANSBoardPlayerController* Controller, const ANSMatchGameState* MatchState)
{
    FNSMatchTopBarData Data;
    if (MatchState)
    {
        Data.Round = MatchState->GetRoundNumber();
        Data.AlivePlayers = MatchState->CountAlivePlayers();
        Data.Phase = MatchState->GetMatchPhase();
        Data.RemainingSeconds = MatchState->GetRemainingPhaseTime();
        Data.bOpponentRevealed = MatchState->IsCurrentOpponentRevealed();
        Data.bOpponentGhost = MatchState->IsCurrentOpponentGhost();
        for (const FNSMatchPlayerData& Player : MatchState->GetMatchPlayers())
        {
            if (Player.bLocalPlayer)
            {
                Data.Life = Player.Health;
                break;
            }
        }
        const int32 OpponentIndex = MatchState->GetCurrentOpponentIndex();
        if (Data.bOpponentRevealed && MatchState->GetMatchPlayers().IsValidIndex(OpponentIndex))
            Data.OpponentName = MatchState->GetMatchPlayers()[OpponentIndex].DisplayName.ToString();
    }
    if (const ANSBoardPlayerState* PlayerState = Controller ? Controller->GetPlayerState<ANSBoardPlayerState>() : nullptr)
        Data.Gold = PlayerState->GetGold();
    RefreshFromData(Layout, Data);
}

void UNSMatchTopBarWidget::RefreshFromData(const FNSBoardScreenLayout& Layout,
    const FNSMatchTopBarData& Data)
{
    if (!RootCanvas) BuildVisualTree();
    if (!RootCanvas) return;

    PlaceSelf(Layout.StatusBox);
    PlaceChildren(Layout.StatusBox.GetSize(), Layout.PixelScale);

    const int32 Remaining = FMath::Max(0, FMath::CeilToInt(Data.RemainingSeconds));
    const bool bCountdownPhase = Data.Phase == ENSMatchPhase::Preparation ||
        Data.Phase == ENSMatchPhase::Combat || Data.Phase == ENSMatchPhase::Doctrine ||
        Data.Phase == ENSMatchPhase::WarCouncil;
    bUrgentTimer = bCountdownPhase && Remaining <= 5;
    const bool bWarningTimer = bCountdownPhase && Remaining <= 10;
    FLinearColor PhaseColor = FNSUIStyle::Teal();
    if (Data.Phase == ENSMatchPhase::Combat) PhaseColor = FNSUIStyle::Danger();
    else if (Data.Phase == ENSMatchPhase::Doctrine || Data.Phase == ENSMatchPhase::WarCouncil) PhaseColor = FNSUIStyle::Gold();
    if (bUrgentTimer) PhaseColor = FNSUIStyle::Danger();
    else if (bWarningTimer) PhaseColor = FNSUIStyle::Warning();

    RoundLabel->SetText(FText::FromString(TEXT("RODADA")));
    RoundValue->SetText(FText::FromString(FString::Printf(TEXT("%02d"), FMath::Max(1, Data.Round))));
    AliveLabel->SetText(FText::FromString(TEXT("VIVOS")));
    AliveValue->SetText(FText::FromString(FString::FromInt(FMath::Max(0, Data.AlivePlayers))));
    PhaseLabel->SetText(FText::FromString(FNSUIStyle::HumanizePhase(Data.Phase)));
    PhaseTimer->SetText(FText::FromString(bCountdownPhase ? FString::Printf(TEXT("%02ds"), Remaining) : TEXT("—")));
    LifeLabel->SetText(FText::FromString(TEXT("VIDA")));
    LifeValue->SetText(FText::FromString(FString::FromInt(FMath::Max(0, Data.Life))));
    GoldLabel->SetText(FText::FromString(TEXT("OURO")));
    GoldValue->SetText(FText::FromString(FString::FromInt(FMath::Max(0, Data.Gold))));
    OpponentLabel->SetText(FText::FromString(Data.Phase == ENSMatchPhase::Combat
        ? TEXT("CONFRONTO ATUAL") : Data.bOpponentRevealed
            ? TEXT("PRÓXIMO ADVERSÁRIO") : TEXT("PRÓXIMO CONFRONTO")));
    FString OpponentText = TEXT("OCULTO");
    if (Data.bOpponentRevealed)
    {
        OpponentText = Data.bOpponentGhost
            ? TEXT("CÓPIA DE COMBATE")
            : (Data.OpponentName.IsEmpty() ? TEXT("AGUARDANDO") : Data.OpponentName.ToUpper());
        if (Data.bOpponentGhost && GConfig)
        {
            FString ConfiguredName;
            if (GConfig->GetString(TEXT("DimensionalCollision.Presentation"),
                TEXT("GhostDisplayName"), ConfiguredName, GGameIni) && !ConfiguredName.IsEmpty())
                OpponentText = ConfiguredName.ToUpper();
        }
    }
    OpponentValue->SetText(FText::FromString(OpponentText));
    if (Data.Phase == ENSMatchPhase::MatchEnded)
    {
        OpponentLabel->SetText(FText::FromString(TEXT("PARTIDA FINALIZADA")));
        OpponentValue->SetText(FText::FromString(TEXT("SEM NOVO CONFRONTO")));
    }

    const FLinearColor HealthColor = Data.Life > 45 ? FNSUIStyle::HealthGood() :
        (Data.Life > 20 ? FNSUIStyle::Warning() : FNSUIStyle::HealthLow());
    LifeBar->SetPercent(FMath::Clamp(static_cast<float>(Data.Life) / 100.0f, 0.0f, 1.0f));
    LifeBar->SetFillColorAndOpacity(HealthColor);
    SetBlockAppearance(PhaseBlock, FLinearColor(PhaseColor.R * 0.18f, PhaseColor.G * 0.18f,
        PhaseColor.B * 0.18f, 0.98f), PhaseColor);
    SetBlockAppearance(LifeBlock, FLinearColor(HealthColor.R * 0.13f, HealthColor.G * 0.13f,
        HealthColor.B * 0.13f, 0.98f), HealthColor);
    SetBlockAppearance(GoldBlock, FLinearColor(FNSUIStyle::Gold().R * 0.14f,
        FNSUIStyle::Gold().G * 0.14f, FNSUIStyle::Gold().B * 0.14f, 0.98f), FNSUIStyle::Gold());

    if (LastGold != INDEX_NONE && LastGold != Data.Gold) GoldPulseRemaining = 0.38f;
    if (LastLife != INDEX_NONE && LastLife != Data.Life) LifePulseRemaining = 0.52f;
    LastGold = Data.Gold;
    LastLife = Data.Life;
    RenderedSummary = FString::Printf(TEXT("RODADA %02d | %s | VIDA %d | OURO %d | %s"),
        Data.Round, *FNSUIStyle::HumanizePhase(Data.Phase), Data.Life, Data.Gold,
        *OpponentValue->GetText().ToString());
}

void UNSMatchTopBarWidget::PlaceSelf(const FBox2D& Box)
{
    if (!Box.bIsValid) return;
    if (UCanvasPanelSlot* CanvasSlot = Cast<UCanvasPanelSlot>(this->Slot))
    {
        CanvasSlot->SetPosition(Box.Min);
        CanvasSlot->SetSize(Box.GetSize());
    }
}

void UNSMatchTopBarWidget::PlaceChildren(const FVector2D& Size, const float PixelScale)
{
    const float InnerPadding = 4.0f * PixelScale;
    const float Gap = 4.0f * PixelScale;
    const float Height = FMath::Max(1.0f, Size.Y - InnerPadding * 2.0f);
    const float Available = FMath::Max(1.0f, Size.X - InnerPadding * 2.0f - Gap * 4.0f);
    const float RoundWidth = Available * 0.145f;
    const float PhaseWidth = Available * 0.260f;
    const float LifeWidth = Available * 0.175f;
    const float GoldWidth = Available * 0.125f;
    const float OpponentWidth = FMath::Max(105.0f * PixelScale,
        Available - RoundWidth - PhaseWidth - LifeWidth - GoldWidth);
    float X = InnerPadding;
    const FVector2D RoundPos(X, InnerPadding); X += RoundWidth + Gap;
    const FVector2D PhasePos(X, InnerPadding); X += PhaseWidth + Gap;
    const FVector2D LifePos(X, InnerPadding); X += LifeWidth + Gap;
    const FVector2D GoldPos(X, InnerPadding); X += GoldWidth + Gap;
    const FVector2D OpponentPos(X, InnerPadding);
    NSMatchTopBarPrivate::Place(Background, FVector2D::ZeroVector, Size);
    NSMatchTopBarPrivate::Place(RoundBlock, RoundPos, FVector2D(RoundWidth, Height));
    NSMatchTopBarPrivate::Place(PhaseBlock, PhasePos, FVector2D(PhaseWidth, Height));
    NSMatchTopBarPrivate::Place(LifeBlock, LifePos, FVector2D(LifeWidth, Height));
    NSMatchTopBarPrivate::Place(GoldBlock, GoldPos, FVector2D(GoldWidth, Height));
    NSMatchTopBarPrivate::Place(OpponentBlock, OpponentPos, FVector2D(OpponentWidth, Height));

    const float CaptionHeight = FMath::Max(9.0f * PixelScale, Height * 0.34f);
    const float ValueHeight = Height - CaptionHeight - 2.0f * PixelScale;
    const float SmallGap = 2.0f * PixelScale;
    const float LabelInset = 5.0f * PixelScale;
    const float RoundSplit = RoundWidth * 0.52f;
    NSMatchTopBarPrivate::Place(RoundLabel, RoundPos + FVector2D(LabelInset, 1.0f),
        FVector2D(FMath::Max(1.0f, RoundSplit - LabelInset), CaptionHeight));
    NSMatchTopBarPrivate::Place(RoundValue, RoundPos + FVector2D(LabelInset, CaptionHeight - 1.0f),
        FVector2D(FMath::Max(1.0f, RoundSplit - LabelInset), ValueHeight));
    NSMatchTopBarPrivate::Place(AliveLabel, RoundPos + FVector2D(RoundSplit, 1.0f),
        FVector2D(FMath::Max(1.0f, RoundWidth - RoundSplit - LabelInset), CaptionHeight));
    NSMatchTopBarPrivate::Place(AliveValue, RoundPos + FVector2D(RoundSplit, CaptionHeight - 1.0f),
        FVector2D(FMath::Max(1.0f, RoundWidth - RoundSplit - LabelInset), ValueHeight));
    NSMatchTopBarPrivate::Place(PhaseLabel, PhasePos + FVector2D(LabelInset, 1.0f), FVector2D(PhaseWidth - LabelInset * 2.0f, CaptionHeight));
    NSMatchTopBarPrivate::Place(PhaseTimer, PhasePos + FVector2D(LabelInset, CaptionHeight - 1.0f), FVector2D(PhaseWidth - LabelInset * 2.0f, ValueHeight));
    NSMatchTopBarPrivate::Place(LifeLabel, LifePos + FVector2D(LabelInset, 1.0f), FVector2D(LifeWidth * 0.45f, CaptionHeight));
    NSMatchTopBarPrivate::Place(LifeValue, LifePos + FVector2D(LifeWidth * 0.50f, 1.0f), FVector2D(LifeWidth * 0.44f, CaptionHeight));
    NSMatchTopBarPrivate::Place(LifeBar, LifePos + FVector2D(LabelInset, CaptionHeight + SmallGap), FVector2D(LifeWidth - LabelInset * 2.0f, FMath::Max(4.0f * PixelScale, ValueHeight * 0.42f)));
    NSMatchTopBarPrivate::Place(GoldLabel, GoldPos + FVector2D(LabelInset, 1.0f), FVector2D(GoldWidth - LabelInset * 2.0f, CaptionHeight));
    NSMatchTopBarPrivate::Place(GoldValue, GoldPos + FVector2D(LabelInset, CaptionHeight - 1.0f), FVector2D(GoldWidth - LabelInset * 2.0f, ValueHeight));
    NSMatchTopBarPrivate::Place(OpponentLabel, OpponentPos + FVector2D(LabelInset, 1.0f), FVector2D(OpponentWidth - LabelInset * 2.0f, CaptionHeight));
    NSMatchTopBarPrivate::Place(OpponentValue, OpponentPos + FVector2D(LabelInset, CaptionHeight - 1.0f), FVector2D(OpponentWidth - LabelInset * 2.0f, ValueHeight));

    const int32 CaptionSize = FMath::RoundToInt(FNSUIStyle::ScaledFont(8.5f, PixelScale));
    const int32 ValueSize = FMath::RoundToInt(FNSUIStyle::ScaledFont(12.0f, PixelScale));
    for (UTextBlock* Text : { RoundLabel.Get(), AliveLabel.Get(), PhaseLabel.Get(), LifeLabel.Get(), GoldLabel.Get(), OpponentLabel.Get() })
        FNSUIStyle::SetTextStyle(Text, CaptionSize, FNSUIStyle::MutedText(), ETextJustify::Center);
    for (UTextBlock* Text : { RoundValue.Get(), AliveValue.Get(), LifeValue.Get(), OpponentValue.Get() })
        FNSUIStyle::SetTextStyle(Text, ValueSize, FNSUIStyle::Text(), ETextJustify::Center);
    OpponentValue->SetClipping(EWidgetClipping::ClipToBounds);
    OpponentValue->SetTextOverflowPolicy(ETextOverflowPolicy::Ellipsis);
    FNSUIStyle::SetTextStyle(PhaseTimer, FMath::RoundToInt(FNSUIStyle::ScaledFont(13.0f, PixelScale)),
        bUrgentTimer ? FNSUIStyle::Danger() : FNSUIStyle::Text(), ETextJustify::Center);
    FNSUIStyle::SetTextStyle(GoldValue, ValueSize, FNSUIStyle::Gold(), ETextJustify::Center);
}

void UNSMatchTopBarWidget::SetBlockAppearance(UBorder* Block, const FLinearColor& Fill,
    const FLinearColor& Border) const
{
    if (Block) Block->SetBrush(FNSUIStyle::MakePanelBrush(Fill, 6.0f, Border, 1.0f));
}

void UNSMatchTopBarWidget::NativeTick(const FGeometry& MyGeometry, const float InDeltaTime)
{
    Super::NativeTick(MyGeometry, InDeltaTime);
    GoldPulseRemaining = FMath::Max(0.0f, GoldPulseRemaining - InDeltaTime);
    LifePulseRemaining = FMath::Max(0.0f, LifePulseRemaining - InDeltaTime);
    const auto ApplyPulse = [](UWidget* Widget, const float Remaining, const float Duration)
    {
        if (!Widget) return;
        const float Progress = Remaining > 0.0f ? Remaining / Duration : 0.0f;
        const float Amount = FMath::Sin((1.0f - Progress) * PI) * 0.055f;
        Widget->SetRenderTransformPivot(FVector2D(0.5f, 0.5f));
        Widget->SetRenderScale(FVector2D(1.0f + Amount, 1.0f + Amount));
    };
    ApplyPulse(GoldBlock, GoldPulseRemaining, 0.38f);
    ApplyPulse(LifeBlock, LifePulseRemaining, 0.52f);
    if (bUrgentTimer && PhaseTimer)
    {
        const float Time = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0f;
        PhaseTimer->SetRenderOpacity(0.70f + 0.30f * FMath::Abs(FMath::Sin(Time * 7.0f)));
    }
    else if (PhaseTimer)
        PhaseTimer->SetRenderOpacity(1.0f);
}

FString UNSMatchTopBarWidget::GetRenderedSummary() const
{
    return RenderedSummary;
}
