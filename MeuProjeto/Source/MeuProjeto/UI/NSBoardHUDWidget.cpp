#include "UI/NSBoardHUDWidget.h"

#include "MeuProjeto.h"
#include "Base/NSBaseProgressionComponent.h"
#include "Blueprint/WidgetTree.h"
#include "Blueprint/WidgetLayoutLibrary.h"
#include "Board/NSBoardGameMode.h"
#include "Board/NSBoardPlayerController.h"
#include "Board/NSBoardStateComponent.h"
#include "Cards/NSCardCatalogSubsystem.h"
#include "Cards/NSDeckComponent.h"
#include "Components/Border.h"
#include "Components/Button.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/Image.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/Overlay.h"
#include "Components/OverlaySlot.h"
#include "Components/ProgressBar.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Core/NSBoardPlayerState.h"
#include "Core/NSMatchGameState.h"
#include "Engine/GameInstance.h"
#include "UI/NSCardWidget.h"
#include "UI/NSDeckOptionWidget.h"
#include "UI/NSEntityInspectionPanel.h"
#include "UI/NSSynergyPanelWidget.h"
#include "UI/Combat/NSCombatResultWidget.h"
#include "UI/Match/NSBaseInfoWidget.h"
#include "UI/Match/NSMatchTopBarWidget.h"
#include "UI/Match/NSStandingsWidget.h"
#include "UI/Match/NSMatchConclusionWidget.h"
#include "UI/Style/NSUIStyle.h"
#include "UI/Strategy/NSDoctrineRouletteWidget.h"
#include "UI/Strategy/NSWarCouncilWidget.h"
#include "Visual/NSVisualCatalogSubsystem.h"
#include "Visual/NSBoardArenaActor.h"
#include "Visual/NSVisualBrush.h"
#include "Visual/NSBoardUnitVisualComponent.h"
#include "Visual/NSUnitVisualWidget.h"
#include "Visual/NSVisualEffectSubsystem.h"
#include "Visual/NSVisualRepresentationSubsystem.h"
#include "Combat/NSCombatCoordinatorComponent.h"
#include "Combat/NSCombatSummaryComponent.h"
#include "GameplayV2/NSGameplayV2CoordinatorComponent.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Strategy/NSDoctrineComponent.h"
#include "Strategy/NSWarCouncilComponent.h"
#include "Strategy/NSWarCouncilV2Component.h"
#include "Units/NSBoardUnit.h"
#include "Styling/CoreStyle.h"
#include "Brushes/SlateRoundedBoxBrush.h"

namespace NSBoardUMG
{
    template <typename T>
    T* Add(UWidgetTree* Tree, UCanvasPanel* Canvas, const FName Name, const int32 Z = 0)
    {
        T* Widget = Tree->ConstructWidget<T>(T::StaticClass(), Name);
        UCanvasPanelSlot* Slot = Canvas->AddChildToCanvas(Widget);
        Slot->SetZOrder(Z);
        return Widget;
    }

    void Place(UWidget* Widget, const FBox2D& Box)
    {
        if (!Widget || !Box.bIsValid) return;
        if (UCanvasPanelSlot* Slot = Cast<UCanvasPanelSlot>(Widget->Slot))
        {
            Slot->SetPosition(Box.Min);
            Slot->SetSize(Box.GetSize());
        }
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

void UNSBoardHUDWidget::NativeOnInitialized()
{
    Super::NativeOnInitialized();
    if (!WidgetTree || WidgetTree->RootWidget) return;
    RootCanvas = WidgetTree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), TEXT("BoardHUDRoot"));
    RootCanvas->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
    WidgetTree->RootWidget = RootCanvas;

    ScreenBackground = NSBoardUMG::Add<UBorder>(WidgetTree, RootCanvas, TEXT("ScreenBackground"), -20);
    ScreenBackground->SetBrushColor(FLinearColor(0.012f, 0.018f, 0.024f, 1.0f));
    ScreenBackground->SetVisibility(ESlateVisibility::HitTestInvisible);
    if (UCanvasPanelSlot* CanvasSlot = Cast<UCanvasPanelSlot>(ScreenBackground->Slot))
    {
        CanvasSlot->SetAnchors(FAnchors(0.0f, 0.0f, 1.0f, 1.0f));
        CanvasSlot->SetOffsets(FMargin(0.0f));
    }

    BuildGameLayer();
    BuildDeckSelectionLayer();
}

void UNSBoardHUDWidget::NativeConstruct()
{
    Super::NativeConstruct();
    UE_LOG(LogNSUI, Display, TEXT("[UI-V2] NSBoardHUDWidget NativeConstruct"));
}

bool UNSBoardHUDWidget::IsMatchHudFactionPanelRemoved() const
{
    return DeckPile && DeckPile->GetVisibility() == ESlateVisibility::Collapsed &&
        HandHeader && !HandHeader->GetText().ToString().Contains(TEXT("FACÇÃO"));
}

bool UNSBoardHUDWidget::IsRichInspectionVisible() const
{
    return InspectionPanel && InspectionPanel->HasEntity() && InspectionPanel->HasRichLayout() &&
        InspectionPanel->GetVisibility() != ESlateVisibility::Collapsed;
}

bool UNSBoardHUDWidget::IsWorldBackdropHiddenForTest() const
{
    return bFullscreenArenaOverlayActive && ScreenBackground && ArenaFrame && ArenaImage &&
        ScreenBackground->GetBrushColor().A <= KINDA_SMALL_NUMBER &&
        ArenaFrame->GetVisibility() == ESlateVisibility::Collapsed &&
        ArenaImage->GetVisibility() == ESlateVisibility::Collapsed && RootCanvas &&
        RootCanvas->GetVisibility() == ESlateVisibility::SelfHitTestInvisible;
}

bool UNSBoardHUDWidget::HasPhase2OverlayWidgetsForTest() const
{
    return MatchTopBarWidget && StandingsWidget && HandPanel && SynergyPanel &&
        InspectionPanel && DoctrineRouletteWidget && WarCouncilWidget &&
        CombatResultWidget && BaseInfoWidget;
}

void UNSBoardHUDWidget::BuildGameLayer()
{
    GameLayer = NSBoardUMG::Add<UCanvasPanel>(WidgetTree, RootCanvas, TEXT("GameLayer"), 0);
    if (UCanvasPanelSlot* CanvasSlot = Cast<UCanvasPanelSlot>(GameLayer->Slot))
    {
        CanvasSlot->SetAnchors(FAnchors(0.0f, 0.0f, 1.0f, 1.0f));
        CanvasSlot->SetOffsets(FMargin(0.0f));
    }
    GameLayer->SetVisibility(ESlateVisibility::SelfHitTestInvisible);

    ArenaFrame = NSBoardUMG::Add<UBorder>(WidgetTree, GameLayer, TEXT("ArenaFrame"), 0);
    ArenaFrame->SetBrushColor(FLinearColor(0.46f, 0.28f, 0.10f, 1.0f));
    ArenaFrame->SetPadding(FMargin(5.0f));
    ArenaFrame->SetVisibility(ESlateVisibility::HitTestInvisible);
    ArenaImage = NSBoardUMG::Add<UImage>(WidgetTree, GameLayer, TEXT("ArenaImage"), 1);
    ArenaImage->SetVisibility(ESlateVisibility::HitTestInvisible);

    TopBar = NSBoardUMG::Add<UBorder>(WidgetTree, GameLayer, TEXT("TopBar"), 10);
    TopBar->SetBrush(FSlateRoundedBoxBrush(FLinearColor(0.020f, 0.030f, 0.040f, 0.98f),
        8.0f, FLinearColor(0.18f, 0.24f, 0.27f, 1.0f), 1.0f));
    TopBar->SetPadding(FMargin(3.0f));
    TopBar->SetVisibility(ESlateVisibility::HitTestInvisible);
    RoundStatusBlock = NSBoardUMG::Add<UBorder>(WidgetTree, GameLayer, TEXT("RoundStatusBlock"), 11);
    PhaseStatusBlock = NSBoardUMG::Add<UBorder>(WidgetTree, GameLayer, TEXT("PhaseStatusBlock"), 11);
    EconomyStatusBlock = NSBoardUMG::Add<UBorder>(WidgetTree, GameLayer, TEXT("EconomyStatusBlock"), 11);
    OpponentStatusBlock = NSBoardUMG::Add<UBorder>(WidgetTree, GameLayer, TEXT("OpponentStatusBlock"), 11);
    for (UBorder* Block : { RoundStatusBlock.Get(), PhaseStatusBlock.Get(),
        EconomyStatusBlock.Get(), OpponentStatusBlock.Get() })
    {
        Block->SetBrush(FSlateRoundedBoxBrush(FLinearColor(0.055f, 0.075f, 0.085f, 0.95f),
            5.0f, FLinearColor(0.16f, 0.21f, 0.23f, 1.0f), 1.0f));
        Block->SetVisibility(ESlateVisibility::HitTestInvisible);
    }
    RoundText = NSBoardUMG::Add<UTextBlock>(WidgetTree, GameLayer, TEXT("RoundText"), 12);
    PhaseTimerText = NSBoardUMG::Add<UTextBlock>(WidgetTree, GameLayer, TEXT("PhaseTimerText"), 12);
    EconomyText = NSBoardUMG::Add<UTextBlock>(WidgetTree, GameLayer, TEXT("EconomyText"), 12);
    OpponentText = NSBoardUMG::Add<UTextBlock>(WidgetTree, GameLayer, TEXT("OpponentText"), 12);
    for (UTextBlock* Text : {RoundText.Get(), PhaseTimerText.Get(), EconomyText.Get(), OpponentText.Get()})
    {
        Text->SetJustification(ETextJustify::Center);
        Text->SetAutoWrapText(true);
        Text->SetColorAndOpacity(FSlateColor(FLinearColor(0.92f, 0.91f, 0.80f)));
        Text->SetShadowOffset(FVector2D(1.0f, 1.0f));
        Text->SetFont(FSlateFontInfo(FCoreStyle::GetDefaultFont(), 11));
    }
    PhaseTimerText->SetColorAndOpacity(FSlateColor(FLinearColor(0.98f, 0.73f, 0.18f)));

    StandingsPanel = NSBoardUMG::Add<UBorder>(WidgetTree, GameLayer, TEXT("StandingsPanel"), 10);
    StandingsPanel->SetBrush(FSlateRoundedBoxBrush(FLinearColor(0.025f, 0.035f, 0.043f, 0.96f),
        8.0f, FLinearColor(0.17f, 0.23f, 0.25f, 1.0f), 1.0f));
    StandingsPanel->SetVisibility(ESlateVisibility::HitTestInvisible);
    StandingsTitle = NSBoardUMG::Add<UTextBlock>(WidgetTree, GameLayer, TEXT("StandingsTitle"), 11);
    StandingsTitle->SetText(NSLOCTEXT("NSVisual", "CommanderTrail", "REDE"));
    StandingsTitle->SetJustification(ETextJustify::Center);
    StandingsTitle->SetColorAndOpacity(FSlateColor(FLinearColor(0.66f, 0.73f, 0.74f)));
    StandingsTitle->SetFont(FSlateFontInfo(FCoreStyle::GetDefaultFont(), 7));
    for (int32 Index = 0; Index < 8; ++Index)
    {
        UBorder* Row = NSBoardUMG::Add<UBorder>(WidgetTree, GameLayer,
            *FString::Printf(TEXT("StandingRow%d"), Index), 11);
        Row->SetBrush(FSlateRoundedBoxBrush(FLinearColor(0.05f, 0.065f, 0.075f, 0.92f),
            4.0f, FLinearColor(0.13f, 0.17f, 0.18f, 1.0f), 1.0f));
        Row->SetVisibility(ESlateVisibility::HitTestInvisible);
        UBorder* Sigil = NSBoardUMG::Add<UBorder>(WidgetTree, GameLayer,
            *FString::Printf(TEXT("StandingSigil%d"), Index), 12);
        Sigil->SetBrush(FSlateRoundedBoxBrush(FLinearColor(0.28f, 0.36f, 0.38f), 8.0f));
        UTextBlock* SigilLabel = NSBoardUMG::Add<UTextBlock>(WidgetTree, GameLayer,
            *FString::Printf(TEXT("StandingSigilLabel%d"), Index), 13);
        SigilLabel->SetJustification(ETextJustify::Center);
        SigilLabel->SetColorAndOpacity(FSlateColor(FLinearColor(0.05f, 0.07f, 0.07f)));
        SigilLabel->SetFont(FSlateFontInfo(FCoreStyle::GetDefaultFont(), 7));
        UTextBlock* Name = NSBoardUMG::Add<UTextBlock>(WidgetTree, GameLayer,
            *FString::Printf(TEXT("StandingName%d"), Index), 13);
        Name->SetJustification(ETextJustify::Left);
        Name->SetColorAndOpacity(FSlateColor(FLinearColor(0.88f, 0.88f, 0.80f)));
        Name->SetFont(FSlateFontInfo(FCoreStyle::GetDefaultFont(), 7));
        UTextBlock* HealthValue = NSBoardUMG::Add<UTextBlock>(WidgetTree, GameLayer,
            *FString::Printf(TEXT("StandingHealthValue%d"), Index), 13);
        HealthValue->SetJustification(ETextJustify::Right);
        HealthValue->SetColorAndOpacity(FSlateColor(FLinearColor(0.90f, 0.91f, 0.83f)));
        HealthValue->SetFont(FSlateFontInfo(FCoreStyle::GetDefaultFont(), 7));
        UTextBlock* State = NSBoardUMG::Add<UTextBlock>(WidgetTree, GameLayer,
            *FString::Printf(TEXT("StandingState%d"), Index), 13);
        State->SetJustification(ETextJustify::Right);
        State->SetColorAndOpacity(FSlateColor(FLinearColor(0.94f, 0.57f, 0.30f)));
        State->SetFont(FSlateFontInfo(FCoreStyle::GetDefaultFont(), 6));
        UProgressBar* Health = NSBoardUMG::Add<UProgressBar>(WidgetTree, GameLayer,
            *FString::Printf(TEXT("StandingHealth%d"), Index), 13);
        Health->SetPercent(1.0f);
        Health->SetFillColorAndOpacity(FLinearColor(0.20f, 0.76f, 0.30f));
        StandingRows.Add(Row);
        StandingSigils.Add(Sigil);
        StandingSigilLabels.Add(SigilLabel);
        StandingNames.Add(Name);
        StandingHealthValues.Add(HealthValue);
        StandingStates.Add(State);
        StandingHealth.Add(Health);
    }

    HandPanel = NSBoardUMG::Add<UBorder>(WidgetTree, GameLayer, TEXT("HandPanel"), 10);
    HandPanel->SetBrush(FSlateRoundedBoxBrush(FLinearColor(0.020f, 0.032f, 0.040f, 0.985f),
        8.0f, FLinearColor(0.16f, 0.31f, 0.34f, 0.95f), 1.2f));
    HandPanel->SetPadding(FMargin(4.0f));
    HandHeader = NSBoardUMG::Add<UTextBlock>(WidgetTree, GameLayer, TEXT("HandHeader"), 11);
    HandHeader->SetColorAndOpacity(FSlateColor(FLinearColor(0.76f, 0.80f, 0.77f)));
    HandHeader->SetFont(FSlateFontInfo(FCoreStyle::GetDefaultFont(), 9));
    OfferRefreshButton = NSBoardUMG::Add<UButton>(WidgetTree, GameLayer,
        TEXT("OfferRefreshButton"), 15);
    OfferRefreshButton->SetBackgroundColor(FLinearColor(0.08f, 0.30f, 0.28f, 1.0f));
    OfferRefreshText = WidgetTree->ConstructWidget<UTextBlock>(
        UTextBlock::StaticClass(), TEXT("OfferRefreshText"));
    OfferRefreshText->SetJustification(ETextJustify::Center);
    OfferRefreshText->SetColorAndOpacity(FSlateColor(FLinearColor(0.88f, 1.0f, 0.86f)));
    OfferRefreshText->SetFont(FSlateFontInfo(FCoreStyle::GetDefaultFont(), 8));
    OfferRefreshButton->SetContent(OfferRefreshText);
    OfferRefreshButton->SetVisibility(ESlateVisibility::Collapsed);
    OfferRefreshButton->OnClicked.AddDynamic(this,
        &UNSBoardHUDWidget::HandleOfferRefreshClicked);
    for (int32 Index = 0; Index < 5; ++Index)
    {
        UNSCardWidget* Card = NSBoardUMG::Add<UNSCardWidget>(WidgetTree, GameLayer,
            *FString::Printf(TEXT("Card%d"), Index), 13);
        CardWidgets.Add(Card);
    }
    DeckPile = NSBoardUMG::Add<UBorder>(WidgetTree, GameLayer, TEXT("DeckPile"), 12);
    DeckPile->SetBrushColor(FLinearColor(0.13f, 0.18f, 0.36f, 1.0f));
    DeckPile->SetPadding(FMargin(5.0f));
    DeckPileText = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("DeckPileText"));
    DeckPileText->SetJustification(ETextJustify::Center);
    DeckPileText->SetColorAndOpacity(FSlateColor(FLinearColor(0.86f, 0.89f, 1.0f)));
    DeckPileText->SetFont(FSlateFontInfo(FCoreStyle::GetDefaultFont(), 10));
    DeckPile->SetContent(DeckPileText);
    DeckPile->SetVisibility(ESlateVisibility::Collapsed);

    SynergyPanel = NSBoardUMG::Add<UNSSynergyPanelWidget>(WidgetTree, GameLayer, TEXT("SynergyPanel"), 14);
    InspectionPanel = NSBoardUMG::Add<UNSEntityInspectionPanel>(WidgetTree, GameLayer,
        TEXT("InspectionPanel"), 31);

    BasePanel = NSBoardUMG::Add<UBorder>(WidgetTree, GameLayer, TEXT("BasePanel"), 7);
    BasePanel->SetBrush(FSlateRoundedBoxBrush(FLinearColor(0.04f, 0.05f, 0.055f, 0.84f),
        6.0f, FLinearColor(0.90f, 0.68f, 0.24f, 0.95f), 1.0f));
    BasePanel->SetPadding(FMargin(3.0f));
    BaseImage = NSBoardUMG::Add<UImage>(WidgetTree, GameLayer, TEXT("BaseImage"), 8);
    // A base ja faz parte da arte da arena. Esta imagem duplicava e recortava a mesma base.
    BaseImage->SetVisibility(ESlateVisibility::Collapsed);
    BaseText = NSBoardUMG::Add<UTextBlock>(WidgetTree, GameLayer, TEXT("BaseText"), 9);
    BaseText->SetJustification(ETextJustify::Center);
    BaseText->SetAutoWrapText(true);
    BaseText->SetColorAndOpacity(FSlateColor(FLinearColor(1.0f, 0.92f, 0.68f)));
    BaseText->SetShadowOffset(FVector2D(1.0f, 1.0f));
    BaseText->SetFont(FSlateFontInfo(FCoreStyle::GetDefaultFont(), 8));

    InteractionText = NSBoardUMG::Add<UTextBlock>(WidgetTree, GameLayer, TEXT("InteractionText"), 30);
    InteractionText->SetJustification(ETextJustify::Center);
    InteractionText->SetColorAndOpacity(FSlateColor(FLinearColor(1.0f, 0.78f, 0.18f)));
    InteractionText->SetShadowOffset(FVector2D(2.0f, 2.0f));
    InteractionText->SetFont(FSlateFontInfo(FCoreStyle::GetDefaultFont(), 10));
    RoundBannerPanel = NSBoardUMG::Add<UBorder>(WidgetTree, GameLayer,
        TEXT("RoundBannerPanel"), 24);
    RoundBannerPanel->SetBrush(FSlateRoundedBoxBrush(
        FLinearColor(0.018f, 0.035f, 0.044f, 0.94f), 7.0f,
        FLinearColor(0.64f, 0.52f, 0.20f, 0.88f), 1.0f));
    RoundBannerPanel->SetPadding(FMargin(4.0f));
    RoundBannerPanel->SetVisibility(ESlateVisibility::Collapsed);
    RoundBanner = NSBoardUMG::Add<UTextBlock>(WidgetTree, GameLayer, TEXT("RoundBanner"), 25);
    RoundBanner->SetJustification(ETextJustify::Center);
    RoundBanner->SetColorAndOpacity(FSlateColor(FLinearColor(1.0f, 0.92f, 0.64f)));
    RoundBanner->SetFont(FSlateFontInfo(FCoreStyle::GetDefaultFont(), 9));
    RoundBanner->SetAutoWrapText(false);
    RoundBanner->SetVisibility(ESlateVisibility::Collapsed);

    FractureLegendPanel = NSBoardUMG::Add<UBorder>(WidgetTree, GameLayer,
        TEXT("FractureLegendPanel"), 24);
    FractureLegendPanel->SetBrush(FNSUIStyle::MakePanelBrush(
        FLinearColor(0.012f, 0.055f, 0.066f, 0.95f), 7.0f,
        FNSUIStyle::Teal(), 1.0f));
    FractureLegendPanel->SetPadding(FMargin(4.0f));
    FractureLegendPanel->SetVisibility(ESlateVisibility::Collapsed);
    FractureLegendText = NSBoardUMG::Add<UTextBlock>(WidgetTree, GameLayer,
        TEXT("FractureLegendText"), 25);
    FractureLegendText->SetJustification(ETextJustify::Center);
    FractureLegendText->SetColorAndOpacity(FSlateColor(FLinearColor(
        0.68f, 0.98f, 1.0f, 1.0f)));
    FractureLegendText->SetShadowOffset(FVector2D(1.0f, 1.0f));
    FractureLegendText->SetAutoWrapText(false);
    FractureLegendText->SetVisibility(ESlateVisibility::Collapsed);

    for (int32 Index = 0; Index < NSBoardGrid::TotalColumns * NSBoardGrid::Rows; ++Index)
    {
        UBorder* Highlight = NSBoardUMG::Add<UBorder>(WidgetTree, GameLayer,
            *FString::Printf(TEXT("CellHighlight%d"), Index), 20);
        Highlight->SetVisibility(ESlateVisibility::Collapsed);
        Highlight->SetPadding(FMargin(3.0f));
        CellHighlights.Add(Highlight);
    }
    AreaPreview = NSBoardUMG::Add<UBorder>(WidgetTree, GameLayer, TEXT("AreaPreview"), 21);
    AreaPreview->SetBrush(FSlateRoundedBoxBrush(FLinearColor::White, 96.0f));
    AreaPreview->SetBrushColor(FLinearColor(0.14f, 0.80f, 1.0f, 0.12f));
    AreaPreview->SetVisibility(ESlateVisibility::Collapsed);
    PlacementPreview = NSBoardUMG::Add<UImage>(WidgetTree, GameLayer, TEXT("PlacementPreview"), 22);
    PlacementPreview->SetVisibility(ESlateVisibility::Collapsed);
    PlacementPreview->SetRenderOpacity(0.62f);
    DragGhost = NSBoardUMG::Add<UImage>(WidgetTree, GameLayer, TEXT("DragGhost"), 40);
    DragGhost->SetVisibility(ESlateVisibility::Collapsed);
    DragGhost->SetRenderOpacity(0.82f);
    DragGhostText = NSBoardUMG::Add<UTextBlock>(WidgetTree, GameLayer, TEXT("DragGhostText"), 41);
    DragGhostText->SetVisibility(ESlateVisibility::Collapsed);
    DragGhostText->SetJustification(ETextJustify::Center);
    DragGhostText->SetColorAndOpacity(FSlateColor(FLinearColor::White));
    DragGhostText->SetFont(FSlateFontInfo(FCoreStyle::GetDefaultFont(), 9));

    // Pool persistente: nenhum widget de VFX e criado durante o combate.
    for (int32 Index = 0; Index < 64; ++Index)
    {
        UBorder* Line = NSBoardUMG::Add<UBorder>(WidgetTree, GameLayer,
            *FString::Printf(TEXT("EffectLine%d"), Index), 24);
        Line->SetVisibility(ESlateVisibility::Collapsed);
        UBorder* Burst = NSBoardUMG::Add<UBorder>(WidgetTree, GameLayer,
            *FString::Printf(TEXT("EffectBurst%d"), Index), 23);
        Burst->SetBrush(FSlateRoundedBoxBrush(FLinearColor::White, 96.0f));
        Burst->SetVisibility(ESlateVisibility::Collapsed);
        UTextBlock* Label = NSBoardUMG::Add<UTextBlock>(WidgetTree, GameLayer,
            *FString::Printf(TEXT("EffectLabel%d"), Index), 25);
        Label->SetJustification(ETextJustify::Center);
        Label->SetShadowOffset(FVector2D(1.0f, 1.0f));
        Label->SetFont(FSlateFontInfo(FCoreStyle::GetDefaultFont(), 8));
        Label->SetVisibility(ESlateVisibility::Collapsed);
        EffectLines.Add(Line);
        EffectBursts.Add(Burst);
        EffectLabels.Add(Label);
    }
    SpriteArtifactDebugPanel = NSBoardUMG::Add<UBorder>(WidgetTree, GameLayer,
        TEXT("SpriteArtifactDebugPanel"), 90);
    SpriteArtifactDebugPanel->SetBrushColor(FLinearColor(0.01f, 0.015f, 0.02f, 0.94f));
    SpriteArtifactDebugPanel->SetPadding(FMargin(8.0f));
    SpriteArtifactDebugText = WidgetTree->ConstructWidget<UTextBlock>(
        UTextBlock::StaticClass(), TEXT("SpriteArtifactDebugText"));
    SpriteArtifactDebugText->SetAutoWrapText(true);
    SpriteArtifactDebugText->SetFont(FSlateFontInfo(FCoreStyle::GetDefaultFont(), 8));
    SpriteArtifactDebugText->SetColorAndOpacity(FSlateColor(FLinearColor(0.65f, 0.95f, 1.0f)));
    SpriteArtifactDebugPanel->SetContent(SpriteArtifactDebugText);
    SpriteArtifactDebugPanel->SetVisibility(ESlateVisibility::Collapsed);

    StrategicBackdrop = NSBoardUMG::Add<UBorder>(WidgetTree, GameLayer,
        TEXT("StrategicBackdrop"), 100);
    StrategicBackdrop->SetBrush(FSlateRoundedBoxBrush(
        FLinearColor(0.035f, 0.052f, 0.066f, 0.955f), 14.0f,
        FLinearColor(0.82f, 0.64f, 0.25f, 0.90f), 1.5f));
    StrategicBackdrop->SetVisibility(ESlateVisibility::Collapsed);
    StrategicModalPanel = NSBoardUMG::Add<UBorder>(WidgetTree, GameLayer,
        TEXT("StrategicModalPanel"), 101);
    StrategicModalPanel->SetBrush(FSlateRoundedBoxBrush(
        FLinearColor(0.018f, 0.038f, 0.060f, 0.985f), 14.0f,
        FLinearColor(0.78f, 0.63f, 0.26f, 0.96f), 1.5f));
    StrategicModalPanel->SetVisibility(ESlateVisibility::Collapsed);
    StrategicTitle = NSBoardUMG::Add<UTextBlock>(WidgetTree, GameLayer,
        TEXT("StrategicTitle"), 102);
    StrategicSubtitle = NSBoardUMG::Add<UTextBlock>(WidgetTree, GameLayer,
        TEXT("StrategicSubtitle"), 102);
    for (UTextBlock* Text : { StrategicTitle.Get(), StrategicSubtitle.Get() })
    {
        Text->SetJustification(ETextJustify::Center);
        Text->SetAutoWrapText(true);
        Text->SetColorAndOpacity(FSlateColor(FLinearColor(0.96f, 0.88f, 0.64f)));
        Text->SetVisibility(ESlateVisibility::Collapsed);
    }
    StrategicTitle->SetFont(FSlateFontInfo(FCoreStyle::GetDefaultFont(), 18));
    StrategicSubtitle->SetFont(FSlateFontInfo(FCoreStyle::GetDefaultFont(), 10));
    for (int32 Index = 0; Index < 8; ++Index)
    {
        UButton* Button = NSBoardUMG::Add<UButton>(WidgetTree, GameLayer,
            *FString::Printf(TEXT("StrategicChoice%d"), Index), 103);
        UHorizontalBox* ChoiceRow = WidgetTree->ConstructWidget<UHorizontalBox>(
            UHorizontalBox::StaticClass(), *FString::Printf(TEXT("StrategicChoiceRow%d"), Index));
        USizeBox* IconSize = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass(),
            *FString::Printf(TEXT("StrategicIconSize%d"), Index));
        IconSize->SetWidthOverride(66.0f);
        IconSize->SetHeightOverride(66.0f);
        UBorder* IconFrame = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(),
            *FString::Printf(TEXT("StrategicIconFrame%d"), Index));
        IconFrame->SetPadding(FMargin(3.0f));
        UOverlay* IconOverlay = WidgetTree->ConstructWidget<UOverlay>(UOverlay::StaticClass(),
            *FString::Printf(TEXT("StrategicIconOverlay%d"), Index));
        UImage* Icon = WidgetTree->ConstructWidget<UImage>(UImage::StaticClass(),
            *FString::Printf(TEXT("StrategicIcon%d"), Index));
        UTextBlock* IconLabel = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(),
            *FString::Printf(TEXT("StrategicIconLabel%d"), Index));
        IconLabel->SetJustification(ETextJustify::Center);
        IconLabel->SetColorAndOpacity(FSlateColor(FLinearColor(0.96f, 0.84f, 0.40f)));
        IconLabel->SetFont(FSlateFontInfo(FCoreStyle::GetDefaultFont(), 9));
        IconOverlay->AddChildToOverlay(Icon);
        if (UOverlaySlot* LabelSlot = IconOverlay->AddChildToOverlay(IconLabel))
        {
            LabelSlot->SetHorizontalAlignment(HAlign_Center);
            LabelSlot->SetVerticalAlignment(VAlign_Center);
        }
        IconFrame->SetContent(IconOverlay);
        IconSize->AddChild(IconFrame);
        if (UHorizontalBoxSlot* IconSlot = ChoiceRow->AddChildToHorizontalBox(IconSize))
            IconSlot->SetPadding(FMargin(7.0f));
        UTextBlock* Label = WidgetTree->ConstructWidget<UTextBlock>(
            UTextBlock::StaticClass(), *FString::Printf(TEXT("StrategicChoiceText%d"), Index));
        Label->SetJustification(ETextJustify::Center);
        Label->SetAutoWrapText(true);
        Label->SetColorAndOpacity(FSlateColor(FLinearColor(0.94f, 0.93f, 0.84f)));
        Label->SetFont(FSlateFontInfo(FCoreStyle::GetDefaultFont(), 10));
        if (UHorizontalBoxSlot* LabelSlot = ChoiceRow->AddChildToHorizontalBox(Label))
        {
            LabelSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
            LabelSlot->SetPadding(FMargin(5.0f, 5.0f, 9.0f, 5.0f));
            LabelSlot->SetVerticalAlignment(VAlign_Center);
        }
        Button->SetContent(ChoiceRow);
        Button->SetBackgroundColor(FLinearColor(0.12f, 0.18f, 0.21f, 1.0f));
        Button->SetVisibility(ESlateVisibility::Collapsed);
        StrategicButtons.Add(Button);
        StrategicButtonTexts.Add(Label);
        StrategicIconSizes.Add(IconSize);
        StrategicIconFrames.Add(IconFrame);
        StrategicIcons.Add(Icon);
        StrategicIconLabels.Add(IconLabel);
        IconSize->SetVisibility(ESlateVisibility::Collapsed);
    }
    StrategicButtons[0]->OnClicked.AddDynamic(this, &UNSBoardHUDWidget::OnStrategicChoice0);
    StrategicButtons[1]->OnClicked.AddDynamic(this, &UNSBoardHUDWidget::OnStrategicChoice1);
    StrategicButtons[2]->OnClicked.AddDynamic(this, &UNSBoardHUDWidget::OnStrategicChoice2);
    StrategicButtons[3]->OnClicked.AddDynamic(this, &UNSBoardHUDWidget::OnStrategicChoice3);
    StrategicButtons[4]->OnClicked.AddDynamic(this, &UNSBoardHUDWidget::OnStrategicChoice4);
    StrategicButtons[5]->OnClicked.AddDynamic(this, &UNSBoardHUDWidget::OnStrategicChoice5);
    StrategicButtons[6]->OnClicked.AddDynamic(this, &UNSBoardHUDWidget::OnStrategicChoice6);
    StrategicButtons[7]->OnClicked.AddDynamic(this, &UNSBoardHUDWidget::OnStrategicChoice7);

    // A apresentacao estrategica ativa nao reutiliza mais o pool generico de
    // botoes acima. Widgets dedicados preservam esse pool apenas como fallback
    // de compatibilidade enquanto o HUD Canvas legado continua disponivel.
    DoctrineRouletteWidget = NSBoardUMG::Add<UNSDoctrineRouletteWidget>(WidgetTree, GameLayer,
        TEXT("DoctrineRouletteWidget"), 120);
    UE_LOG(LogNSUI, Display, TEXT("[UI-V2] DoctrineRoulette Created"));
    DoctrineRouletteWidget->OnDoctrineConfirmed.AddDynamic(this,
        &UNSBoardHUDWidget::HandleDoctrineConfirmed);
    WarCouncilWidget = NSBoardUMG::Add<UNSWarCouncilWidget>(WidgetTree, GameLayer,
        TEXT("WarCouncilWidget"), 121);
    UE_LOG(LogNSUI, Display, TEXT("[UI-V2] WarCouncil Created"));
    WarCouncilWidget->OnRewardConfirmed.AddDynamic(this,
        &UNSBoardHUDWidget::HandleCouncilRewardConfirmed);

    MatchTopBarWidget = NSBoardUMG::Add<UNSMatchTopBarWidget>(WidgetTree, GameLayer,
        TEXT("MatchTopBarWidget"), 18);
    StandingsWidget = NSBoardUMG::Add<UNSStandingsWidget>(WidgetTree, GameLayer,
        TEXT("StandingsWidget"), 18);
    BaseInfoWidget = NSBoardUMG::Add<UNSBaseInfoWidget>(WidgetTree, GameLayer,
        TEXT("BaseInfoWidget"), 36);
    CombatResultWidget = NSBoardUMG::Add<UNSCombatResultWidget>(WidgetTree, GameLayer,
        TEXT("CombatResultWidget"), 115);
    UE_LOG(LogNSUI, Display, TEXT("[UI-V2] CombatResult Created"));
    CombatResultWidget->SetVisibility(ESlateVisibility::Collapsed);
    MatchConclusionWidget = NSBoardUMG::Add<UNSMatchConclusionWidget>(
        WidgetTree, GameLayer, TEXT("MatchConclusionWidget"), 350);
    if (UCanvasPanelSlot* ConclusionSlot = Cast<UCanvasPanelSlot>(
        MatchConclusionWidget->Slot))
    {
        ConclusionSlot->SetAnchors(FAnchors(0.0f, 0.0f, 1.0f, 1.0f));
        ConclusionSlot->SetOffsets(FMargin(0.0f));
    }

    // A geometria antiga continua existindo para o fallback Canvas/testes de
    // compatibilidade, mas nao e desenhada junto com os widgets extraidos.
    const TArray<UWidget*> LegacyMatchWidgets = { TopBar.Get(), RoundStatusBlock.Get(), PhaseStatusBlock.Get(),
        EconomyStatusBlock.Get(), OpponentStatusBlock.Get(), RoundText.Get(),
        PhaseTimerText.Get(), EconomyText.Get(), OpponentText.Get(), StandingsPanel.Get(),
        StandingsTitle.Get(), BasePanel.Get(), BaseText.Get() };
    for (UWidget* Legacy : LegacyMatchWidgets)
        if (Legacy) Legacy->SetVisibility(ESlateVisibility::Collapsed);
    for (UBorder* Legacy : StandingRows) if (Legacy) Legacy->SetVisibility(ESlateVisibility::Collapsed);
    for (UBorder* Legacy : StandingSigils) if (Legacy) Legacy->SetVisibility(ESlateVisibility::Collapsed);
    for (UTextBlock* Legacy : StandingSigilLabels) if (Legacy) Legacy->SetVisibility(ESlateVisibility::Collapsed);
    for (UTextBlock* Legacy : StandingNames) if (Legacy) Legacy->SetVisibility(ESlateVisibility::Collapsed);
    for (UTextBlock* Legacy : StandingHealthValues) if (Legacy) Legacy->SetVisibility(ESlateVisibility::Collapsed);
    for (UTextBlock* Legacy : StandingStates) if (Legacy) Legacy->SetVisibility(ESlateVisibility::Collapsed);
    for (UProgressBar* Legacy : StandingHealth) if (Legacy) Legacy->SetVisibility(ESlateVisibility::Collapsed);
}

void UNSBoardHUDWidget::BuildDeckSelectionLayer()
{
    DeckSelectionLayer = NSBoardUMG::Add<UCanvasPanel>(WidgetTree, RootCanvas, TEXT("DeckSelectionLayer"), 50);
    if (UCanvasPanelSlot* CanvasSlot = Cast<UCanvasPanelSlot>(DeckSelectionLayer->Slot))
    {
        CanvasSlot->SetAnchors(FAnchors(0.0f, 0.0f, 1.0f, 1.0f));
        CanvasSlot->SetOffsets(FMargin(0.0f));
    }
    DeckSelectionLayer->SetVisibility(ESlateVisibility::HitTestInvisible);
    UBorder* Backdrop = NSBoardUMG::Add<UBorder>(WidgetTree, DeckSelectionLayer, TEXT("DeckBackdrop"), 0);
    Backdrop->SetBrushColor(FLinearColor(0.008f, 0.014f, 0.020f, 0.98f));
    Backdrop->SetVisibility(ESlateVisibility::HitTestInvisible);
    if (UCanvasPanelSlot* CanvasSlot = Cast<UCanvasPanelSlot>(Backdrop->Slot))
    {
        CanvasSlot->SetAnchors(FAnchors(0.0f, 0.0f, 1.0f, 1.0f));
        CanvasSlot->SetOffsets(FMargin(0.0f));
    }
    DeckSelectionTitle = NSBoardUMG::Add<UTextBlock>(WidgetTree, DeckSelectionLayer,
        TEXT("DeckSelectionTitle"), 2);
    DeckSelectionTitle->SetText(NSLOCTEXT("NSVisual", "ChooseYourFaction", "ESCOLHA SUA FACÇÃO"));
    DeckSelectionTitle->SetJustification(ETextJustify::Center);
    DeckSelectionTitle->SetColorAndOpacity(FSlateColor(FLinearColor(1.0f, 0.91f, 0.67f)));
    DeckSelectionTitle->SetFont(FSlateFontInfo(FCoreStyle::GetDefaultFont(), 16));
    DeckSelectionSubtitle = NSBoardUMG::Add<UTextBlock>(WidgetTree, DeckSelectionLayer,
        TEXT("DeckSelectionSubtitle"), 2);
    DeckSelectionSubtitle->SetText(NSLOCTEXT("NSVisual", "ChooseFactionSubtitle",
        "Sua escolha define a Base, as unidades e a identidade visual da arena"));
    DeckSelectionSubtitle->SetJustification(ETextJustify::Center);
    DeckSelectionSubtitle->SetColorAndOpacity(FSlateColor(FLinearColor(0.66f, 0.72f, 0.74f)));
    DeckSelectionSubtitle->SetFont(FSlateFontInfo(FCoreStyle::GetDefaultFont(), 10));
}

void UNSBoardHUDWidget::EnsureDeckOptionWidgets(const int32 RequiredCount)
{
    if (!WidgetTree || !DeckSelectionLayer) return;
    while (DeckOptions.Num() < RequiredCount)
    {
        const int32 Index = DeckOptions.Num();
        const FName WidgetName(*FString::Printf(TEXT("DeckOption_%d"), Index));
        DeckOptions.Add(NSBoardUMG::Add<UNSDeckOptionWidget>(WidgetTree,
            DeckSelectionLayer, WidgetName, 3));
    }
}

void UNSBoardHUDWidget::Refresh(const FNSBoardScreenLayout& Layout,
    ANSBoardPlayerController* Controller, const ANSMatchGameState* MatchState)
{
    if (!RootCanvas || !Controller) return;
    CurrentController = Controller;
    CurrentViewportScale = FMath::Max(0.1f, UWidgetLayoutLibrary::GetViewportScale(this));
    FNSBoardScreenLayout VisualLayout = FNSBoardScreenLayout::Calculate(
        Layout.ViewWidth / CurrentViewportScale, Layout.ViewHeight / CurrentViewportScale,
        Layout.bFullscreenArenaOverlay);
    bFullscreenArenaOverlayActive = VisualLayout.bFullscreenArenaOverlay;
    ScreenBackground->SetBrushColor(bFullscreenArenaOverlayActive
        ? FLinearColor(0.0f, 0.0f, 0.0f, 0.0f)
        : FLinearColor(0.012f, 0.018f, 0.024f, 1.0f));
    ScreenBackground->SetVisibility(ESlateVisibility::HitTestInvisible);
    ArenaFrame->SetVisibility(bFullscreenArenaOverlayActive
        ? ESlateVisibility::Collapsed : ESlateVisibility::HitTestInvisible);
    ArenaImage->SetVisibility(bFullscreenArenaOverlayActive
        ? ESlateVisibility::Collapsed : ESlateVisibility::HitTestInvisible);
    if (bFullscreenArenaOverlayActive)
    {
        const ANSBoardGameMode* PresentationMode = GetWorld()
            ? GetWorld()->GetAuthGameMode<ANSBoardGameMode>() : nullptr;
        FBox2D RawBase(ForceInit);
        if (const ANSBoardArenaActor* Arena = PresentationMode
                ? PresentationMode->GetVisualArena() : nullptr;
            Arena && Arena->ProjectPlayerBaseBounds(Controller, RawBase))
        {
            VisualLayout.BaseBox = FBox2D(
                RawBase.Min / CurrentViewportScale,
                RawBase.Max / CurrentViewportScale);
        }
    }
    const bool bSelectingDeck = Controller->IsAwaitingDeckSelection();
    GameLayer->SetVisibility(bSelectingDeck ? ESlateVisibility::Collapsed : ESlateVisibility::SelfHitTestInvisible);
    DeckSelectionLayer->SetVisibility(bSelectingDeck
        ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
    if (bSelectingDeck)
    {
        RefreshDeckSelection(VisualLayout, Controller);
        return;
    }

    UNSVisualCatalogSubsystem* VisualCatalog = GetGameInstance()
        ? GetGameInstance()->GetSubsystem<UNSVisualCatalogSubsystem>() : nullptr;
    const ANSBoardGameMode* PresentationMode = GetWorld()
        ? GetWorld()->GetAuthGameMode<ANSBoardGameMode>() : nullptr;
    const ENSDeckTheme Theme = PresentationMode
        ? PresentationMode->GetPresentedFaction() : Controller->GetSelectedDeckTheme();
    if (!bFullscreenArenaOverlayActive)
    {
        NSBoardUMG::Place(ArenaFrame, VisualLayout.ArenaBox);
        const float Border = 5.0f * VisualLayout.PixelScale;
        NSBoardUMG::Place(ArenaImage, VisualLayout.ArenaBox.Min + FVector2D(Border, Border),
            VisualLayout.ArenaBox.GetSize() - FVector2D(Border * 2.0f, Border * 2.0f));
        if (ArenaImage && VisualCatalog)
            ArenaImage->SetBrushFromTexture(VisualCatalog->GetArenaTexture(Theme), true);
    }
    const FLinearColor ArenaAccent = VisualCatalog
        ? VisualCatalog->GetBaseVisual(Theme).Accent
        : FLinearColor(0.62f, 0.40f, 0.12f);
    ArenaFrame->SetBrushColor(ArenaAccent * FLinearColor(0.66f, 0.66f, 0.66f, 1.0f));

    if (MatchTopBarWidget) MatchTopBarWidget->Refresh(VisualLayout, Controller, MatchState);
    else RefreshTopBar(VisualLayout, Controller, MatchState);

    // A autoridade de marcos/economia pertence ao GameState. Este banner
    // apenas torna observavel o estado que ja foi resolvido pelo fluxo 7A/7B.
    FString MatchBanner = MatchState ? MatchState->GetLastRoundMessage() : FString();
    const FNSMatchPlayerData* LocalPlayer = nullptr;
    if (MatchState)
    {
        LocalPlayer = MatchState->GetMatchPlayers().FindByPredicate(
            [](const FNSMatchPlayerData& Player) { return Player.bLocalPlayer; });
    }
    if (LocalPlayer && LocalPlayer->LastRoundResult != ENSRoundResult::None)
    {
        FString ResultLabel = TEXT("EMPATE");
        if (LocalPlayer->LastRoundResult == ENSRoundResult::Victory)
            ResultLabel = TEXT("VITORIA");
        else if (LocalPlayer->LastRoundResult == ENSRoundResult::Defeat)
            ResultLabel = TEXT("DERROTA");
        const FString EconomySummary = FString::Printf(
            TEXT("RESULTADO %s  |  RENDA +%d  |  DERROTAS %d%s"),
            *ResultLabel, LocalPlayer->LastRoundIncome,
            LocalPlayer->ConsecutiveLosses,
            LocalPlayer->bLossProtectionActive ? TEXT("  |  PROTECAO ATIVA") : TEXT(""));
        MatchBanner = MatchBanner.IsEmpty()
            ? EconomySummary : MatchBanner + TEXT("  |  ") + EconomySummary;
    }
    if (RoundBannerPanel && RoundBanner)
    {
        const bool bShowBanner = !MatchBanner.IsEmpty();
        RoundBannerPanel->SetVisibility(bShowBanner
            ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
        RoundBanner->SetVisibility(bShowBanner
            ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
        if (bShowBanner)
        {
            const float BannerHeight = FMath::Clamp(28.0f * VisualLayout.PixelScale,
                22.0f, 40.0f);
            const float BannerLeft = FMath::Max(4.0f, VisualLayout.StandingsBox.Max.X +
                10.0f * VisualLayout.PixelScale);
            const float BannerWidth = FMath::Min(VisualLayout.ViewWidth - BannerLeft - 4.0f,
                FMath::Min(VisualLayout.ViewWidth * 0.74f,
                    FMath::Max(320.0f, VisualLayout.ArenaBox.GetSize().X * 0.76f)));
            const float BannerX = FMath::Clamp(
                VisualLayout.ArenaBox.GetCenter().X - BannerWidth * 0.5f,
                BannerLeft, VisualLayout.ViewWidth - BannerWidth - 4.0f);
            // A mensagem contextual do cursor ocupa a primeira linha abaixo
            // da TopBar. O estado autoritativo fica na linha seguinte para os
            // dois textos nunca se sobreporem em resolucoes compactas.
            const float BannerY = FMath::Max(VisualLayout.StatusBox.Max.Y +
                28.0f * VisualLayout.PixelScale,
                VisualLayout.ArenaBox.Min.Y + 4.0f);
            NSBoardUMG::Place(RoundBannerPanel, FVector2D(BannerX, BannerY),
                FVector2D(BannerWidth, BannerHeight));
            NSBoardUMG::Place(RoundBanner, FVector2D(BannerX + 7.0f, BannerY + 2.0f),
                FVector2D(BannerWidth - 14.0f, BannerHeight - 4.0f));
            RoundBanner->SetText(FText::FromString(MatchBanner.ToUpper()));
            RoundBanner->SetFont(FSlateFontInfo(FCoreStyle::GetDefaultFont(),
                FMath::RoundToInt(FNSUIStyle::ScaledFont(10.0f,
                    VisualLayout.PixelScale))));
            const bool bWarning = MatchState &&
                (MatchState->GetLastRoundMilestone() == ENSRoundMilestone::FractureWarning ||
                 MatchState->GetLastRoundMilestone() == ENSRoundMilestone::FractureActivation);
            const FLinearColor Accent = LocalPlayer && LocalPlayer->bLossProtectionActive
                ? FNSUIStyle::Teal() : (bWarning ? FNSUIStyle::Warning() : FNSUIStyle::Gold());
            RoundBannerPanel->SetBrush(FNSUIStyle::MakePanelBrush(
                FLinearColor(Accent.R * 0.09f, Accent.G * 0.09f,
                    Accent.B * 0.09f, 0.95f), 7.0f, Accent, 1.0f));
            RoundBanner->SetColorAndOpacity(FSlateColor(Accent));
        }
    }
    if (FractureLegendPanel && FractureLegendText)
    {
        const FString FractureSummary = PresentationMode
            ? PresentationMode->GetPresentedFractureSummary() : FString();
        const bool bShowFracture = !FractureSummary.IsEmpty();
        FractureLegendPanel->SetVisibility(bShowFracture
            ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
        FractureLegendText->SetVisibility(bShowFracture
            ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
        if (bShowFracture)
        {
            const float LegendHeight = FMath::Clamp(
                26.0f * VisualLayout.PixelScale, 22.0f, 38.0f);
            const float LegendLeft = FMath::Max(4.0f,
                VisualLayout.StandingsBox.Max.X + 10.0f * VisualLayout.PixelScale);
            const float LegendWidth = FMath::Min(
                VisualLayout.ViewWidth - LegendLeft - 4.0f,
                FMath::Min(VisualLayout.ViewWidth * 0.64f,
                    FMath::Max(410.0f,
                        VisualLayout.ArenaBox.GetSize().X * 0.66f)));
            const float LegendX = FMath::Clamp(
                VisualLayout.ArenaBox.GetCenter().X - LegendWidth * 0.5f,
                LegendLeft, VisualLayout.ViewWidth - LegendWidth - 4.0f);
            const float LegendY = FMath::Max(
                VisualLayout.StatusBox.Max.Y + 59.0f * VisualLayout.PixelScale,
                VisualLayout.ArenaBox.Min.Y + 37.0f * VisualLayout.PixelScale);
            NSBoardUMG::Place(FractureLegendPanel,
                FVector2D(LegendX, LegendY),
                FVector2D(LegendWidth, LegendHeight));
            NSBoardUMG::Place(FractureLegendText,
                FVector2D(LegendX + 7.0f, LegendY + 2.0f),
                FVector2D(LegendWidth - 14.0f, LegendHeight - 4.0f));
            FractureLegendText->SetText(FText::FromString(FractureSummary));
            FractureLegendText->SetFont(FSlateFontInfo(
                FCoreStyle::GetDefaultFont(), FMath::RoundToInt(
                    FNSUIStyle::ScaledFont(9.0f, VisualLayout.PixelScale))));
        }
    }
    RefreshWorldPresentations(VisualLayout);
    RefreshVisualEffects(VisualLayout);
    RefreshSpriteArtifactDebug(VisualLayout, Controller);
    if (StandingsWidget)
    {
        const int32 ObservedPlayer = PresentationMode && PresentationMode->IsScoutingBoard()
            ? PresentationMode->GetScoutedPlayerIndex() : INDEX_NONE;
        StandingsWidget->Refresh(VisualLayout, MatchState, ObservedPlayer);
    }
    else RefreshStandings(VisualLayout, MatchState);
    RefreshHand(VisualLayout, Controller);
    RefreshBase(VisualLayout, Controller);
    RefreshInformationRail(VisualLayout, Controller);
    RefreshInteraction(VisualLayout, Controller);
    RefreshStrategicOverlay(VisualLayout, Controller, MatchState);
    if (MatchConclusionWidget)
    {
        MatchConclusionWidget->Refresh(GetWorld()
            ? GetWorld()->GetAuthGameMode<ANSBoardGameMode>() : nullptr,
            MatchState);
    }
}

void UNSBoardHUDWidget::RefreshStrategicOverlay(const FNSBoardScreenLayout& Layout,
    ANSBoardPlayerController* Controller, const ANSMatchGameState* MatchState)
{
    for (UButton* Button : StrategicButtons)
        if (Button) Button->SetVisibility(ESlateVisibility::Collapsed);
    for (int32 Index = 0; Index < StrategicIconSizes.Num(); ++Index)
    {
        StrategicIconSizes[Index]->SetVisibility(ESlateVisibility::Collapsed);
        StrategicIcons[Index]->SetVisibility(ESlateVisibility::Collapsed);
        StrategicIconLabels[Index]->SetVisibility(ESlateVisibility::HitTestInvisible);
    }
    if (StrategicBackdrop) StrategicBackdrop->SetVisibility(ESlateVisibility::Collapsed);
    if (StrategicModalPanel) StrategicModalPanel->SetVisibility(ESlateVisibility::Collapsed);
    if (StrategicTitle) StrategicTitle->SetVisibility(ESlateVisibility::Collapsed);
    if (StrategicSubtitle) StrategicSubtitle->SetVisibility(ESlateVisibility::Collapsed);
    if (!Controller || !MatchState) return;
    if (!bUseLegacyStrategicPresentation)
    {
        RefreshExtractedStrategyWidgets(Layout, Controller, MatchState);
        RefreshArsenalChoiceOverlay(Layout, Controller, MatchState);
        return;
    }
    const ENSMatchPhase Phase = MatchState->GetMatchPhase();
    if (Phase != ENSMatchPhase::WarCouncil)
    {
        PendingCouncilDirectiveId = NAME_None;
        PendingCouncilTargets.Reset();
        CouncilStatusMessage.Empty();
    }
    ANSBoardGameMode* Mode = GetWorld() ? GetWorld()->GetAuthGameMode<ANSBoardGameMode>() : nullptr;
    // Doutrina e Conselho 2.0 dividem a mesma apresentacao: uma decisao
    // explicita, bloqueando o tabuleiro, sem depender do painel legado de
    // diretivas privadas por jogador.
    const auto ShowStrategicModal = [&](const FLinearColor& Accent,
        const FString& Title, const FString& Subtitle)
    {
        const float Scale = FMath::Max(0.75f, Layout.PixelScale);
        const float Margin = 18.0f * Scale;
        FVector2D ModalSize(
            FMath::Clamp(Layout.ViewWidth * 0.76f, 620.0f * Scale, 1120.0f * Scale),
            FMath::Clamp(Layout.ViewHeight * 0.64f, 330.0f * Scale, 640.0f * Scale));
        ModalSize.X = FMath::Max(1.0f, FMath::Min(ModalSize.X, Layout.ViewWidth - Margin * 2.0f));
        ModalSize.Y = FMath::Max(1.0f, FMath::Min(ModalSize.Y, Layout.ViewHeight - Margin * 2.0f));
        const FVector2D ModalOrigin((Layout.ViewWidth - ModalSize.X) * 0.5f,
            (Layout.ViewHeight - ModalSize.Y) * 0.5f);
        StrategicBackdrop->SetBrush(FSlateRoundedBoxBrush(FLinearColor(0.003f, 0.008f, 0.015f, 0.82f), 0.0f));
        StrategicModalPanel->SetBrush(FSlateRoundedBoxBrush(FLinearColor(0.012f, 0.024f, 0.040f, 0.99f),
            14.0f, Accent, 1.6f));
        NSBoardUMG::Place(StrategicBackdrop, FVector2D::ZeroVector,
            FVector2D(Layout.ViewWidth, Layout.ViewHeight));
        NSBoardUMG::Place(StrategicModalPanel, ModalOrigin, ModalSize);
        NSBoardUMG::Place(StrategicTitle, ModalOrigin + FVector2D(24.0f * Scale, 18.0f * Scale),
            FVector2D(ModalSize.X - 48.0f * Scale, 28.0f * Scale));
        NSBoardUMG::Place(StrategicSubtitle, ModalOrigin + FVector2D(28.0f * Scale, 48.0f * Scale),
            FVector2D(ModalSize.X - 56.0f * Scale, 46.0f * Scale));
        StrategicBackdrop->SetVisibility(ESlateVisibility::Visible);
        StrategicModalPanel->SetVisibility(ESlateVisibility::HitTestInvisible);
        StrategicTitle->SetVisibility(ESlateVisibility::HitTestInvisible);
        StrategicSubtitle->SetVisibility(ESlateVisibility::HitTestInvisible);
        StrategicTitle->SetText(FText::FromString(Title));
        StrategicSubtitle->SetText(FText::FromString(Subtitle));
        StrategicTitle->SetFont(FSlateFontInfo(FCoreStyle::GetDefaultFont(), FMath::RoundToInt(17.0f * Scale)));
        StrategicSubtitle->SetFont(FSlateFontInfo(FCoreStyle::GetDefaultFont(), FMath::RoundToInt(9.0f * Scale)));
        StrategicTitle->SetColorAndOpacity(FSlateColor(Accent));
        StrategicSubtitle->SetColorAndOpacity(FSlateColor(FLinearColor(0.78f, 0.86f, 0.88f, 1.0f)));
    };
    const auto PlaceStrategicCards = [&](const int32 Count, const FLinearColor& Accent,
        const TFunctionRef<FString(int32)>& TextForCard,
        const TFunctionRef<bool(int32)>& IsCardEnabled)
    {
        if (Count <= 0) return;
        const float Scale = FMath::Max(0.75f, Layout.PixelScale);
        const float Margin = 18.0f * Scale;
        const FVector2D ModalSize(
            FMath::Max(1.0f, FMath::Min(FMath::Clamp(Layout.ViewWidth * 0.76f,
                620.0f * Scale, 1120.0f * Scale), Layout.ViewWidth - Margin * 2.0f)),
            FMath::Max(1.0f, FMath::Min(FMath::Clamp(Layout.ViewHeight * 0.64f,
                330.0f * Scale, 640.0f * Scale), Layout.ViewHeight - Margin * 2.0f)));
        const FVector2D ModalOrigin((Layout.ViewWidth - ModalSize.X) * 0.5f,
            (Layout.ViewHeight - ModalSize.Y) * 0.5f);
        const int32 Columns = Count <= 2 ? Count : (Count <= 6 ? 3 : 4);
        const int32 Rows = FMath::DivideAndRoundUp(Count, Columns);
        const float Gap = 12.0f * Scale;
        const float CardPadding = 24.0f * Scale;
        const float Top = 108.0f * Scale;
        const float Footer = 20.0f * Scale;
        const float Width = (ModalSize.X - CardPadding * 2.0f - Gap * (Columns - 1)) / Columns;
        const float Height = (ModalSize.Y - Top - Footer - Gap * (Rows - 1)) / Rows;
        for (int32 Index = 0; Index < Count && Index < StrategicButtons.Num(); ++Index)
        {
            const bool bEnabled = IsCardEnabled(Index);
            StrategicButtonTexts[Index]->SetText(FText::FromString(TextForCard(Index)));
            StrategicButtonTexts[Index]->SetFont(FSlateFontInfo(FCoreStyle::GetDefaultFont(),
                FMath::RoundToInt(8.8f * Scale)));
            StrategicButtons[Index]->SetIsEnabled(bEnabled);
            StrategicButtons[Index]->SetBackgroundColor(bEnabled
                ? FLinearColor(Accent.R * 0.32f, Accent.G * 0.32f, Accent.B * 0.32f, 1.0f)
                : FLinearColor(0.055f, 0.070f, 0.080f, 0.96f));
            NSBoardUMG::Place(StrategicButtons[Index], ModalOrigin + FVector2D(
                CardPadding + (Index % Columns) * (Width + Gap),
                Top + (Index / Columns) * (Height + Gap)), FVector2D(Width, Height));
            StrategicButtons[Index]->SetVisibility(ESlateVisibility::Visible);
        }
    };
    if (Phase == ENSMatchPhase::Doctrine)
    {
        UNSDoctrineComponent* Doctrine = Mode ? Mode->GetDoctrineComponent() : nullptr;
        const int32 Seconds = FMath::Max(0, FMath::CeilToInt(MatchState->GetRemainingPhaseTime()));
        if (!Doctrine)
        {
            ShowStrategicModal(FLinearColor(0.36f, 0.74f, 0.82f), TEXT("DOUTRINA DE GUERRA"),
                TEXT("Preparando as opcoes estrategicas..."));
            return;
        }
        const TArray<FNSDoctrineDefinition>& Options = Doctrine->GetPendingOptions(0);
        const bool bCanChoose = Doctrine->HasPendingChoice(0) && Options.Num() == 2;
        ShowStrategicModal(FLinearColor(0.36f, 0.74f, 0.82f), TEXT("DOUTRINA DE GUERRA"),
            bCanChoose ? FString::Printf(TEXT("Escolha uma das duas variantes para toda a partida.  |  %ds"), Seconds)
                : TEXT("Sua Doutrina foi registrada. Aguardando os outros jogadores..."));
        if (bCanChoose)
        {
            PlaceStrategicCards(2, FLinearColor(0.36f, 0.74f, 0.82f),
                [&Options](const int32 Index)
                {
                    const FNSDoctrineDefinition& Option = Options[Index];
                    FString Tags;
                    for (const FName Tag : Option.Tags)
                        Tags += (Tags.IsEmpty() ? TEXT("") : TEXT(" | ")) + Tag.ToString().ToUpper();
                    return FString::Printf(TEXT("%s\n\n%s\n\n%s\n\nCLIQUE PARA ADOTAR"),
                        *Option.DisplayName, *Option.Description, *Tags);
                }, [](const int32) { return true; });
        }
        return;
    }
    if (Phase == ENSMatchPhase::WarCouncil && Mode && Mode->GetWarCouncilV2())
    {
        const FNSCouncilPublicState& Public = Mode->GetWarCouncilV2()->GetPublicState();
        const int32 Seconds = FMath::Max(0, FMath::CeilToInt(MatchState->GetRemainingPhaseTime()));
        const int32 CurrentPlayer = Public.GetCurrentPlayerIndex();
        FString TurnText = TEXT("Organizando a ordem de escolhas");
        if (Public.PickPhase == ENSCouncilPickPhase::Analysis)
            TurnText = TEXT("Analise o pool publico antes da ordem de escolha");
        else if (Public.PickPhase == ENSCouncilPickPhase::Picking)
            TurnText = CurrentPlayer == 0 ? TEXT("Sua vez: escolha uma recompensa disponivel")
                : FString::Printf(TEXT("Jogador %d esta escolhendo"), CurrentPlayer + 1);
        else if (Public.IsComplete())
            TurnText = TEXT("Todas as recompensas foram distribuidas");
        ShowStrategicModal(FLinearColor(0.80f, 0.66f, 0.27f),
            FString::Printf(TEXT("CONSELHO DE GUERRA  |  RODADA %d"), Public.Round),
            FString::Printf(TEXT("%s.  |  %ds\nOrdem: menor Vida escolhe primeiro."), *TurnText, Seconds));
        const int32 Count = FMath::Min(8, Public.Options.Num());
        PlaceStrategicCards(Count, FLinearColor(0.80f, 0.66f, 0.27f),
            [&Public](const int32 Index)
            {
                const FNSCouncilRewardOption& Option = Public.Options[Index];
                const FString Status = Option.bConsumed
                    ? FString::Printf(TEXT("ESCOLHIDA PELO JOGADOR %d"), Option.ChosenByPlayerIndex + 1)
                    : TEXT("DISPONIVEL");
                FString Tags;
                for (const FName Tag : Option.DoctrineSynergyTags)
                    Tags += (Tags.IsEmpty() ? TEXT("") : TEXT(" | ")) + Tag.ToString().ToUpper();
                return FString::Printf(TEXT("%s\n\n%s\n\n%s\n%s"), *Option.DisplayName,
                    *Option.Description, Tags.IsEmpty() ? TEXT("RECOMPENSA ESTRATEGICA") : *Tags, *Status);
            }, [&Public, CurrentPlayer](const int32 Index)
            {
                return Public.PickPhase == ENSCouncilPickPhase::Picking && CurrentPlayer == 0 &&
                    Public.Options.IsValidIndex(Index) && !Public.Options[Index].bConsumed;
            });
        return;
    }
    if (Phase == ENSMatchPhase::WarCouncil)
    {
        // O backdrop cobre toda a viewport e permanece hit-testable. Isso
        // impede que os cliques atravessem o modal para cartas, Base ou grade.
        const float Scale = FMath::Max(0.75f, Layout.PixelScale);
        const float Margin = 18.0f * Scale;
        FVector2D ModalSize(
            FMath::Clamp(Layout.ViewWidth * 0.76f, 620.0f * Scale, 1120.0f * Scale),
            FMath::Clamp(Layout.ViewHeight * 0.64f, 330.0f * Scale, 640.0f * Scale));
        ModalSize.X = FMath::Max(1.0f, FMath::Min(ModalSize.X, Layout.ViewWidth - Margin * 2.0f));
        ModalSize.Y = FMath::Max(1.0f, FMath::Min(ModalSize.Y, Layout.ViewHeight - Margin * 2.0f));
        const FVector2D ModalOrigin((Layout.ViewWidth - ModalSize.X) * 0.5f,
            (Layout.ViewHeight - ModalSize.Y) * 0.5f);
        const FLinearColor CouncilAccent(0.80f, 0.66f, 0.27f, 1.0f);
        const FLinearColor CouncilInk(0.012f, 0.024f, 0.040f, 0.990f);
        const FLinearColor DimInk(0.003f, 0.008f, 0.015f, 0.82f);
        StrategicBackdrop->SetBrush(FSlateRoundedBoxBrush(DimInk, 0.0f));
        StrategicModalPanel->SetBrush(FSlateRoundedBoxBrush(CouncilInk, 14.0f,
            CouncilAccent, 1.6f));
        NSBoardUMG::Place(StrategicBackdrop, FVector2D::ZeroVector,
            FVector2D(Layout.ViewWidth, Layout.ViewHeight));
        NSBoardUMG::Place(StrategicModalPanel, ModalOrigin, ModalSize);
        NSBoardUMG::Place(StrategicTitle, ModalOrigin + FVector2D(24.0f * Scale, 18.0f * Scale),
            FVector2D(ModalSize.X - 48.0f * Scale, 28.0f * Scale));
        NSBoardUMG::Place(StrategicSubtitle, ModalOrigin + FVector2D(28.0f * Scale, 48.0f * Scale),
            FVector2D(ModalSize.X - 56.0f * Scale, 44.0f * Scale));
        StrategicBackdrop->SetVisibility(ESlateVisibility::Visible);
        StrategicModalPanel->SetVisibility(ESlateVisibility::HitTestInvisible);
        StrategicTitle->SetVisibility(ESlateVisibility::HitTestInvisible);
        StrategicSubtitle->SetVisibility(ESlateVisibility::HitTestInvisible);
        StrategicTitle->SetFont(FSlateFontInfo(FCoreStyle::GetDefaultFont(),
            FMath::RoundToInt(17.0f * Scale)));
        StrategicSubtitle->SetFont(FSlateFontInfo(FCoreStyle::GetDefaultFont(),
            FMath::RoundToInt(9.0f * Scale)));
        StrategicTitle->SetColorAndOpacity(FSlateColor(CouncilAccent));
        StrategicSubtitle->SetColorAndOpacity(FSlateColor(FLinearColor(0.78f, 0.86f, 0.88f, 1.0f)));

        const int32 SecondsRemaining = FMath::Max(0,
            FMath::CeilToInt(MatchState->GetRemainingPhaseTime()));
        UNSWarCouncilComponent* Council = Mode ? Mode->GetWarCouncil() : nullptr;
        if (!Council)
        {
            StrategicTitle->SetText(FText::FromString(TEXT("CONSELHO DE GUERRA")));
            StrategicSubtitle->SetText(FText::FromString(FString::Printf(
                TEXT("Preparando as diretivas...  |  %ds restantes\nO tabuleiro permanece bloqueado ate a escolha ficar disponivel."),
                SecondsRemaining)));
            return;
        }

        const TArray<FNSWarCouncilDirective>& Options = Council->GetPendingOptions(0);
        if (!Council->HasPendingChoice(0))
        {
            StrategicTitle->SetText(FText::FromString(TEXT("CONSELHO DE GUERRA — DIRETIVA REGISTRADA")));
            StrategicSubtitle->SetText(FText::FromString(
                TEXT("Sua decisão foi salva para esta partida. Retornando à Preparação...")));
            return;
        }
        if (Options.Num() != 3)
        {
            StrategicTitle->SetText(FText::FromString(TEXT("CONSELHO DE GUERRA")));
            StrategicSubtitle->SetText(FText::FromString(FString::Printf(
                TEXT("Aguardando 3 diretivas validas...  |  %ds restantes\n%s"), SecondsRemaining,
                CouncilStatusMessage.IsEmpty() ? TEXT("A escolha sera atualizada automaticamente.")
                    : *CouncilStatusMessage)));
            return;
        }

        const float ContentTop = 106.0f * Scale;
        const float FooterHeight = 32.0f * Scale;
        const float CardGap = 14.0f * Scale;
        const float HorizontalPadding = 24.0f * Scale;
        const float ContentWidth = ModalSize.X - HorizontalPadding * 2.0f;
        if (!PendingCouncilDirectiveId.IsNone())
        {
            PendingCouncilTargets = Mode->GetValidCouncilWarriorTargets(0);
            StrategicTitle->SetText(FText::FromString(TEXT("CONSELHO DE GUERRA  |  ESCOLHA O ALVO")));
            StrategicSubtitle->SetText(FText::FromString(FString::Printf(
                TEXT("Selecione um Guerreiro implantado para confirmar a diretiva.  |  %ds restantes%s"),
                SecondsRemaining, CouncilStatusMessage.IsEmpty() ? TEXT("")
                    : *FString::Printf(TEXT("\n%s"), *CouncilStatusMessage))));
            const float TargetGap = 10.0f * Scale;
            const int32 Columns = PendingCouncilTargets.Num() > 4 ? 4 : FMath::Max(1, PendingCouncilTargets.Num());
            const int32 VisibleTargetCount = FMath::Min(7, PendingCouncilTargets.Num());
            const float TargetGridWidth = FMath::Min(ContentWidth,
                Columns * 250.0f * Scale + TargetGap * (Columns - 1));
            const float TargetWidth = FMath::Min(250.0f * Scale,
                (TargetGridWidth - TargetGap * (Columns - 1)) / Columns);
            const float TargetHeight = FMath::Clamp(
                (ModalSize.Y - ContentTop - FooterHeight - 30.0f * Scale) /
                    static_cast<float>(VisibleTargetCount > Columns ? 2 : 1),
                112.0f * Scale, 176.0f * Scale);
            const float TargetGridX = HorizontalPadding + (ContentWidth - TargetGridWidth) * 0.5f;
            const FNSPersistentPlayerBoardState* Board = Mode->GetPersistentBoards().Find(0);
            for (int32 Index = 0; Index < VisibleTargetCount; ++Index)
            {
                const FGuid TargetId = PendingCouncilTargets[Index];
                const FNSPersistentUnitState* Unit = Board ? Board->Warriors.FindByPredicate(
                    [TargetId](const FNSPersistentUnitState& Entry)
                    { return Entry.InstanceId == TargetId; }) : nullptr;
                const FNSCardDefinition* Definition = Unit && Controller->GetDeckComponent()
                    ? Controller->GetDeckComponent()->GetCardDefinition(Unit->CardId) : nullptr;
                const FString TargetName = Definition ? Definition->DisplayName
                    : (Unit ? Unit->CardId.ToString() : TEXT("Guerreiro"));
                FString Role = TEXT("VERSATIL");
                if (Definition)
                {
                    switch (Definition->CombatRole)
                    {
                    case ENSCombatRole::Tank: Role = TEXT("TANQUE"); break;
                    case ENSCombatRole::Assassin: Role = TEXT("ASSASSINO"); break;
                    case ENSCombatRole::Ranged: Role = TEXT("DISTANCIA"); break;
                    case ENSCombatRole::Bruiser: Role = TEXT("BRIGAO"); break;
                    case ENSCombatRole::Support: Role = TEXT("SUPORTE"); break;
                    case ENSCombatRole::Disruptor: Role = TEXT("CONTROLE"); break;
                    case ENSCombatRole::AntiTank: Role = TEXT("ANTI-TANQUE"); break;
                    default: break;
                    }
                }
                StrategicIconSizes[Index]->SetVisibility(ESlateVisibility::HitTestInvisible);
                StrategicIconFrames[Index]->SetBrush(FSlateRoundedBoxBrush(
                    FLinearColor(0.025f, 0.075f, 0.080f, 1.0f), 7.0f,
                    FLinearColor(0.30f, 0.80f, 0.72f), 1.2f));
                StrategicIconLabels[Index]->SetText(FText::FromString(TEXT("ALVO")));
                if (Definition)
                {
                    const UNSVisualCatalogSubsystem* VisualCatalog = GetGameInstance()
                        ? GetGameInstance()->GetSubsystem<UNSVisualCatalogSubsystem>() : nullptr;
                    if (VisualCatalog)
                    {
                        const FNSVisualRegion& Region = VisualCatalog->GetCardVisual(
                            Definition->VisualId, Definition->Type, Definition->Deck,
                            Definition->UnitVariant);
                        if (Region.Texture && !Region.bFallback)
                        {
                            NSVisualBrush::ApplyRegion(StrategicIcons[Index], Region);
                            StrategicIcons[Index]->SetVisibility(ESlateVisibility::HitTestInvisible);
                            StrategicIconLabels[Index]->SetVisibility(ESlateVisibility::Collapsed);
                        }
                    }
                }
                StrategicButtonTexts[Index]->SetText(FText::FromString(FString::Printf(
                    TEXT("%s\n%s  |  NV %d  |  LINHA %d  POS %d\nEFEITOS ATIVOS %d\n\nCONFIRMAR ALVO"),
                    *TargetName,
                    *Role, Unit ? Unit->Level : 1, Unit ? Unit->Row + 1 : 0,
                    Unit ? Unit->Column + 1 : 0,
                    Unit ? Unit->PermanentBuffs.Num() : 0)));
                StrategicButtonTexts[Index]->SetFont(FSlateFontInfo(FCoreStyle::GetDefaultFont(),
                    FMath::RoundToInt(8.5f * Scale)));
                StrategicButtons[Index]->SetIsEnabled(true);
                StrategicButtons[Index]->SetBackgroundColor(FLinearColor(0.055f, 0.20f, 0.19f, 1.0f));
                NSBoardUMG::Place(StrategicButtons[Index], ModalOrigin + FVector2D(
                    TargetGridX + (Index % Columns) * (TargetWidth + TargetGap),
                    ContentTop + (Index / Columns) * (TargetHeight + TargetGap)),
                    FVector2D(TargetWidth, TargetHeight));
                StrategicButtons[Index]->SetVisibility(ESlateVisibility::Visible);
            }
            StrategicButtonTexts[7]->SetText(FText::FromString(PendingCouncilTargets.IsEmpty()
                ? TEXT("VOLTAR: NENHUM GUERREIRO VALIDO") : TEXT("VOLTAR AS DIRETIVAS")));
            StrategicButtonTexts[7]->SetFont(FSlateFontInfo(FCoreStyle::GetDefaultFont(),
                FMath::RoundToInt(8.0f * Scale)));
            StrategicButtons[7]->SetIsEnabled(true);
            StrategicButtons[7]->SetBackgroundColor(FLinearColor(0.20f, 0.075f, 0.070f, 1.0f));
            NSBoardUMG::Place(StrategicButtons[7], ModalOrigin + FVector2D(ModalSize.X * 0.33f,
                ModalSize.Y - FooterHeight - 15.0f * Scale), FVector2D(ModalSize.X * 0.34f, FooterHeight));
            StrategicButtons[7]->SetVisibility(ESlateVisibility::Visible);
            return;
        }

        StrategicTitle->SetText(FText::FromString(FString::Printf(
            TEXT("CONSELHO DE GUERRA  |  RODADA %d"), MatchState->GetRoundNumber())));
        StrategicSubtitle->SetText(FText::FromString(FString::Printf(
            TEXT("Escolha uma das 3 diretivas. A decisao e permanente nesta partida.  |  %ds restantes%s"),
            SecondsRemaining, CouncilStatusMessage.IsEmpty() ? TEXT("")
                : *FString::Printf(TEXT("\n%s"), *CouncilStatusMessage))));
        const FNSPlayerStrategicState& CouncilState = Council->GetPlayerState(0);
        const float CardWidth = (ContentWidth - CardGap * 2.0f) / 3.0f;
        const float CardHeight = ModalSize.Y - ContentTop - 22.0f * Scale;
        for (int32 Index = 0; Index < 3; ++Index)
        {
            const FNSWarCouncilDirective& Option = Options[Index];
            const FNSOwnedDirective* Owned = CouncilState.Directives.FindByPredicate(
                [&Option](const FNSOwnedDirective& Entry) { return Entry.DirectiveId == Option.DirectiveId; });
            const int32 NextTier = FMath::Min(Option.MaximumTier, Owned ? Owned->Tier + 1 : 1);
            const FString Scope = Option.bRequiresWarriorTarget
                ? TEXT("ALVO: GUERREIRO IMPLANTADO")
                : (Option.FactionId.IsNone() ? TEXT("EFEITO GLOBAL") : TEXT("DIRETIVA DA FACCAO"));
            const float Primary = Option.TierPrimaryValues.IsValidIndex(NextTier - 1)
                ? Option.TierPrimaryValues[NextTier - 1] : 0.0f;
            const float Secondary = Option.TierSecondaryValues.IsValidIndex(NextTier - 1)
                ? Option.TierSecondaryValues[NextTier - 1] : 0.0f;
            const auto FormatDirectiveValue = [](const float Value)
            {
                return FMath::Abs(Value) <= 1.0f
                    ? FString::Printf(TEXT("%.0f%%"), Value * 100.0f)
                    : FString::Printf(TEXT("%.0f"), Value);
            };
            const FString Values = (FMath::Abs(Primary) > KINDA_SMALL_NUMBER ||
                FMath::Abs(Secondary) > KINDA_SMALL_NUMBER)
                ? FString::Printf(TEXT("VALORES DO TIER: %s  |  %s"),
                    *FormatDirectiveValue(Primary), *FormatDirectiveValue(Secondary))
                : TEXT("EFEITO DEFINIDO PELA DIRETIVA");
            StrategicIconSizes[Index]->SetVisibility(ESlateVisibility::HitTestInvisible);
            const FLinearColor IconAccent = Option.bRequiresWarriorTarget
                ? FLinearColor(0.72f, 0.42f, 0.92f)
                : (Option.FactionId.IsNone() ? FLinearColor(0.24f, 0.78f, 0.82f)
                    : CouncilAccent);
            StrategicIconFrames[Index]->SetBrush(FSlateRoundedBoxBrush(
                FLinearColor(IconAccent.R * 0.14f, IconAccent.G * 0.14f,
                    IconAccent.B * 0.14f, 1.0f), 7.0f, IconAccent, 1.2f));
            StrategicIconLabels[Index]->SetText(FText::FromString(
                Option.bRequiresWarriorTarget ? TEXT("ALVO")
                    : (Option.FactionId.IsNone() ? TEXT("GLOBAL") : TEXT("FACCAO"))));
            StrategicButtonTexts[Index]->SetText(FText::FromString(FString::Printf(
                TEXT("%s\n\n%s\n\nTIER %d/%d  |  %s\n%s\n\n%s"), *Option.DisplayName,
                *Option.Description, NextTier, Option.MaximumTier, *Scope, *Values,
                Option.bRequiresWarriorTarget ? TEXT("CLIQUE E ESCOLHA O ALVO") : TEXT("CLIQUE PARA CONFIRMAR"))));
            StrategicButtonTexts[Index]->SetFont(FSlateFontInfo(FCoreStyle::GetDefaultFont(),
                FMath::RoundToInt(9.0f * Scale)));
            StrategicButtons[Index]->SetIsEnabled(true);
            StrategicButtons[Index]->SetBackgroundColor(Option.bRequiresWarriorTarget
                ? FLinearColor(0.16f, 0.105f, 0.24f, 1.0f)
                : (Option.FactionId.IsNone() ? FLinearColor(0.045f, 0.18f, 0.21f, 1.0f)
                    : FLinearColor(0.23f, 0.16f, 0.052f, 1.0f)));
            NSBoardUMG::Place(StrategicButtons[Index], ModalOrigin + FVector2D(
                HorizontalPadding + Index * (CardWidth + CardGap), ContentTop),
                FVector2D(CardWidth, CardHeight));
            StrategicButtons[Index]->SetVisibility(ESlateVisibility::Visible);
        }
        return;
    }
    if (!Mode) return;
    // Outros paineis estrategicos usam a identidade neutra. O cartao de
    // resultado abaixo troca para verde/vermelho somente durante a Resolucao.
    StrategicBackdrop->SetBrush(FSlateRoundedBoxBrush(
        FLinearColor(0.035f, 0.052f, 0.066f, 0.955f), 14.0f,
        FLinearColor(0.82f, 0.64f, 0.25f, 0.90f), 1.5f));
    StrategicTitle->SetColorAndOpacity(FSlateColor(FLinearColor(0.96f, 0.88f, 0.64f)));
    StrategicSubtitle->SetColorAndOpacity(FSlateColor(FLinearColor(0.96f, 0.88f, 0.64f)));
    if (Phase == ENSMatchPhase::Resolution && Mode->GetCombatSummary() &&
        Mode->GetCombatSummary()->HasSummary())
    {
        const FNSCombatSummary& Summary = Mode->GetCombatSummary()->GetLastSummary();
        if (DisplayedCombatSummaryRound != Summary.Round)
        {
            DisplayedCombatSummaryRound = Summary.Round;
            bCombatSummaryExpanded = false;
        }
        const float OverlayScale = Layout.PixelScale;
        const FVector2D ArenaSize = Layout.ArenaBox.GetSize();
        // Resultado e uma ficha curta, ancorada no topo da arena. A antiga
        // janela central cobria quase todo o tabuleiro justamente no momento
        // em que o jogador quer conferir o desfecho do combate.
        const int32 VisibleCount = FMath::Min(bCombatSummaryExpanded ? 4 : 2, Summary.Units.Num());
        const int32 ColumnCount = bCombatSummaryExpanded ? 2 : 1;
        const int32 RowCount = FMath::Max(1, (VisibleCount + ColumnCount - 1) / ColumnCount);
        const float CardWidth = FMath::Clamp(ArenaSize.X * (bCombatSummaryExpanded ? 0.42f : 0.34f),
            268.0f * OverlayScale, 480.0f * OverlayScale);
        const float HeaderHeight = 54.0f * OverlayScale;
        const float RowHeight = (bCombatSummaryExpanded ? 46.0f : 42.0f) * OverlayScale;
        const float FooterHeight = 26.0f * OverlayScale;
        const float Gap = 6.0f * OverlayScale;
        const float VerticalPadding = 8.0f * OverlayScale;
        const FVector2D Size(CardWidth, HeaderHeight + RowHeight * RowCount +
            Gap * FMath::Max(0, RowCount - 1) + FooterHeight + VerticalPadding * 3.0f);
        const FVector2D Origin = Layout.ArenaBox.Min + FVector2D(
            (ArenaSize.X - Size.X) * 0.5f, 34.0f * OverlayScale);
        const float OverlayPadding = 10.0f * OverlayScale;
        const FLinearColor ResultAccent = Summary.bPlayerWon
            ? FLinearColor(0.28f, 0.92f, 0.55f, 1.0f)
            : FLinearColor(1.0f, 0.38f, 0.32f, 1.0f);
        const FLinearColor ResultInk = Summary.bPlayerWon
            ? FLinearColor(0.018f, 0.085f, 0.058f, 0.965f)
            : FLinearColor(0.100f, 0.028f, 0.032f, 0.965f);
        StrategicBackdrop->SetBrush(FSlateRoundedBoxBrush(ResultInk, 9.0f,
            ResultAccent, 1.35f));
        NSBoardUMG::Place(StrategicBackdrop, Origin, Size);
        NSBoardUMG::Place(StrategicTitle, Origin + FVector2D(OverlayPadding, VerticalPadding),
            FVector2D(Size.X - OverlayPadding * 2.0f, 19.0f * OverlayScale));
        NSBoardUMG::Place(StrategicSubtitle, Origin + FVector2D(OverlayPadding,
            VerticalPadding + 19.0f * OverlayScale),
            FVector2D(Size.X - OverlayPadding * 2.0f, 31.0f * OverlayScale));
        StrategicBackdrop->SetVisibility(ESlateVisibility::HitTestInvisible);
        StrategicTitle->SetVisibility(ESlateVisibility::HitTestInvisible);
        StrategicSubtitle->SetVisibility(ESlateVisibility::HitTestInvisible);
        StrategicTitle->SetColorAndOpacity(FSlateColor(ResultAccent));
        StrategicSubtitle->SetColorAndOpacity(FSlateColor(FLinearColor(0.87f, 0.93f, 0.89f, 1.0f)));
        StrategicTitle->SetFont(FSlateFontInfo(FCoreStyle::GetDefaultFont(),
            FMath::RoundToInt(11.0f * OverlayScale)));
        StrategicSubtitle->SetFont(FSlateFontInfo(FCoreStyle::GetDefaultFont(),
            FMath::RoundToInt(8.0f * OverlayScale)));
        StrategicTitle->SetText(FText::FromString(FString::Printf(TEXT("RODADA %02d  |  %s"),
            Summary.Round, Summary.bPlayerWon ? TEXT("VITORIA") : TEXT("DERROTA"))));
        StrategicSubtitle->SetText(FText::FromString(FString::Printf(
            TEXT("%d VIDA  |  SINERGIA %s\nPREPARACAO EM %.0fs"),
            Summary.HealthDamage,
            Summary.RelevantSynergies.IsEmpty() ? TEXT("NENHUMA")
                : *Summary.RelevantSynergies[0].ToString(),
            MatchState->GetRemainingPhaseTime())));
        TArray<FNSCombatantPerformance> Ranked = Summary.Units;
        Ranked.Sort([](const FNSCombatantPerformance& A, const FNSCombatantPerformance& B)
            { return A.DamageDealt > B.DamageDealt; });
        const int32 RankedVisibleCount = FMath::Min(VisibleCount, Ranked.Num());
        const float ContentTop = HeaderHeight + VerticalPadding * 1.25f;
        const float ContentBottom = Size.Y - FooterHeight - VerticalPadding;
        const float Width = (Size.X - OverlayPadding * 2.0f - Gap) / static_cast<float>(ColumnCount);
        const float Height = FMath::Max(30.0f * OverlayScale,
            (ContentBottom - ContentTop - Gap * (RowCount - 1)) / static_cast<float>(RowCount));
        for (int32 Index = 0; Index < RankedVisibleCount; ++Index)
        {
            const FNSCombatantPerformance& Unit = Ranked[Index];
            const FNSCardDefinition* Definition = Controller->GetDeckComponent()
                ? Controller->GetDeckComponent()->GetCardDefinition(Unit.CardId) : nullptr;
            StrategicButtonTexts[Index]->SetText(FText::FromString(FString::Printf(
                TEXT("%d. %s\nDANO %.0f  |  RECEBIDO %.0f  |  CURA %.0f  |  ELIM. %d"),
                Index + 1,
                Definition ? *Definition->DisplayName : *Unit.CardId.ToString(),
                Unit.DamageDealt, Unit.DamageReceived, Unit.HealingDone, Unit.Eliminations)));
            StrategicButtonTexts[Index]->SetFont(FSlateFontInfo(FCoreStyle::GetDefaultFont(),
                FMath::RoundToInt(7.5f * OverlayScale)));
            // HitTestInvisible preserva o cartao como leitura. Mantemos o
            // botao habilitado para a cor de resultado nao cair no estilo
            // cinza de controles desabilitados do UMG.
            StrategicButtons[Index]->SetIsEnabled(true);
            StrategicButtons[Index]->SetBackgroundColor(Index == 0
                ? FLinearColor(ResultAccent.R * 0.33f, ResultAccent.G * 0.33f,
                    ResultAccent.B * 0.33f, 1.0f)
                : FLinearColor(0.055f, 0.105f, 0.105f, 1.0f));
            NSBoardUMG::Place(StrategicButtons[Index], Origin + FVector2D(
                OverlayPadding + (Index % ColumnCount) * (Width + Gap),
                ContentTop + (Index / ColumnCount) * (Height + Gap)),
                FVector2D(Width, Height));
            StrategicButtons[Index]->SetVisibility(ESlateVisibility::HitTestInvisible);
        }
        StrategicButtonTexts[7]->SetText(FText::FromString(bCombatSummaryExpanded
            ? TEXT("RECOLHER DETALHES") : TEXT("VER 4 DESTAQUES")));
        StrategicButtonTexts[7]->SetFont(FSlateFontInfo(FCoreStyle::GetDefaultFont(),
            FMath::RoundToInt(7.5f * OverlayScale)));
        StrategicButtons[7]->SetIsEnabled(true);
        StrategicButtons[7]->SetBackgroundColor(FLinearColor(ResultAccent.R * 0.25f,
            ResultAccent.G * 0.25f, ResultAccent.B * 0.25f, 1.0f));
        NSBoardUMG::Place(StrategicButtons[7], Origin + FVector2D(Size.X * 0.28f,
            Size.Y - FooterHeight - VerticalPadding), FVector2D(Size.X * 0.44f, FooterHeight));
        StrategicButtons[7]->SetVisibility(ESlateVisibility::Visible);
        return;
    }
    // O antigo painel de especializacao NV3 permanece excluido da compilacao
    // enquanto os tipos serializados legados existirem. A preparacao nao pode
    // interromper o jogador com uma escolha de ramo.
#if 0
    if (Phase == ENSMatchPhase::Preparation)
    {
        PendingSpecializationHandIndex = INDEX_NONE;
        PendingSpecializationUnit.Reset();
        PendingSpecializationIds.Reset();
        const FNSCardInstance* PendingCard = nullptr;
        const TArray<FNSCardInstance>& Hand = Controller->GetDeckComponent()->GetHand();
        for (int32 Index = 0; Index < Hand.Num(); ++Index)
            if (Hand[Index].Level >= 3 && !Hand[Index].bSpecializationChosen)
            { PendingSpecializationHandIndex = Index; PendingCard = &Hand[Index]; break; }
        if (!PendingCard && Mode->GetCombatCoordinator())
        {
            TArray<ANSBoardUnit*> Units;
            Mode->GetCombatCoordinator()->GetUnits(Units);
            for (ANSBoardUnit* Unit : Units)
                if (Unit && Unit->GetUnitTeam() == ENSBoardUnitTeam::Player &&
                    Unit->GetUnitKind() == ENSBoardUnitKind::Warrior &&
                    Unit->GetUnitLevel() >= 3 && !Unit->HasChosenSpecialization())
                {
                    PendingSpecializationUnit = Unit;
                    PendingCard = Controller->GetDeckComponent()->FindDeployedCard(
                        Unit->GetSourceCardInstanceId());
                    break;
                }
        }
        const FNSCardDefinition* Definition = PendingCard
            ? Controller->GetDeckComponent()->GetCardDefinition(*PendingCard) : nullptr;
        if (!PendingCard || !Definition || Definition->Specializations.Num() != 2)
        {
            PendingSpecializationInstanceId.Invalidate();
            bSpecializationPanelMinimized = false;
            return;
        }
        if (PendingSpecializationInstanceId != PendingCard->InstanceId)
        {
            PendingSpecializationInstanceId = PendingCard->InstanceId;
            bSpecializationPanelMinimized = false;
        }
        for (const FNSSpecializationDefinition& Spec : Definition->Specializations)
            PendingSpecializationIds.Add(Spec.SpecializationId);
        if (bSpecializationPanelMinimized)
        {
            StrategicButtonTexts[0]->SetText(FText::FromString(FString::Printf(
                TEXT("ESPECIALIZACAO PENDENTE: %s NV3  |  CLIQUE PARA ABRIR"),
                *Definition->DisplayName)));
            NSBoardUMG::Place(StrategicButtons[0],
                FVector2D(Layout.ViewWidth * 0.30f, Layout.ViewHeight * 0.08f),
                FVector2D(Layout.ViewWidth * 0.40f, 44.0f));
            StrategicButtons[0]->SetIsEnabled(true);
            StrategicButtons[0]->SetVisibility(ESlateVisibility::Visible);
            return;
        }
        const FVector2D Origin(Layout.ViewWidth * 0.17f, Layout.ViewHeight * 0.14f);
        const FVector2D Size(Layout.ViewWidth * 0.66f, Layout.ViewHeight * 0.70f);
        NSBoardUMG::Place(StrategicBackdrop, Origin, Size);
        NSBoardUMG::Place(StrategicTitle, Origin + FVector2D(18.0f, 18.0f),
            FVector2D(Size.X - 36.0f, 34.0f));
        NSBoardUMG::Place(StrategicSubtitle, Origin + FVector2D(28.0f, 54.0f),
            FVector2D(Size.X - 56.0f, 40.0f));
        StrategicBackdrop->SetVisibility(ESlateVisibility::HitTestInvisible);
        StrategicTitle->SetVisibility(ESlateVisibility::HitTestInvisible);
        StrategicSubtitle->SetVisibility(ESlateVisibility::HitTestInvisible);
        StrategicTitle->SetText(FText::FromString(FString::Printf(
            TEXT("%s NV3 — ESCOLHA UMA ESPECIALIZACAO"), *Definition->DisplayName)));
        StrategicSubtitle->SetText(FText::FromString(
            TEXT("A escolha e permanente. NV4 e NV5 exigem duas unidades do mesmo caminho.")));
        const float Gap = 18.0f;
        const float Width = (Size.X - 72.0f - Gap) * 0.5f;
        for (int32 Index = 0; Index < 2; ++Index)
        {
            const FNSSpecializationDefinition& Spec = Definition->Specializations[Index];
            const int32 Attack = FMath::RoundToInt((Spec.Modifiers.AttackMultiplier - 1.0f) * 100.0f);
            const int32 Health = FMath::RoundToInt((Spec.Modifiers.MaxHealthMultiplier - 1.0f) * 100.0f);
            const int32 Speed = FMath::RoundToInt((Spec.Modifiers.AttackSpeedMultiplier - 1.0f) * 100.0f);
            const int32 CapAttack = FMath::RoundToInt(
                (Spec.CapstoneModifiers.AttackMultiplier - 1.0f) * 100.0f);
            const int32 CapHealth = FMath::RoundToInt(
                (Spec.CapstoneModifiers.MaxHealthMultiplier - 1.0f) * 100.0f);
            const int32 CapSpeed = FMath::RoundToInt(
                (Spec.CapstoneModifiers.AttackSpeedMultiplier - 1.0f) * 100.0f);
            StrategicButtonTexts[Index]->SetText(FText::FromString(FString::Printf(
                TEXT("%s\n\n%s\n\nATAQUE %+d%%   VIDA %+d%%   VEL. ATAQUE %+d%%\nDEFESA +%.1f   ESCUDO +%.0f   ALCANCE +%.2f   CRIT +%.0f%%\n\nPODER MAXIMO NV5\n%s\nATQ %+d%%   VIDA %+d%%   VEL %+d%%   ESCUDO +%.0f"),
                *Spec.DisplayName, *Spec.Description, Attack, Health, Speed,
                Spec.Modifiers.DefenseBonus, Spec.Modifiers.ShieldBonus,
                Spec.Modifiers.RangeBonus, Spec.Modifiers.CriticalChanceBonus * 100.0f,
                *Spec.CapstoneDescription, CapAttack, CapHealth, CapSpeed,
                Spec.CapstoneModifiers.ShieldBonus)));
            StrategicButtons[Index]->SetBackgroundColor(Index == 0
                ? FLinearColor(0.30f, 0.19f, 0.07f, 1.0f)
                : FLinearColor(0.08f, 0.22f, 0.26f, 1.0f));
            StrategicButtons[Index]->SetIsEnabled(true);
            NSBoardUMG::Place(StrategicButtons[Index],
                Origin + FVector2D(36.0f + Index * (Width + Gap), 108.0f),
                FVector2D(Width, Size.Y - 174.0f));
            StrategicButtons[Index]->SetVisibility(ESlateVisibility::Visible);
        }
        StrategicButtonTexts[2]->SetText(FText::FromString(
            TEXT("DECIDIR DEPOIS — a unidade permanece NV3")));
        StrategicButtons[2]->SetIsEnabled(true);
        StrategicButtons[2]->SetBackgroundColor(FLinearColor(0.09f, 0.10f, 0.11f, 1.0f));
        NSBoardUMG::Place(StrategicButtons[2],
            Origin + FVector2D(Size.X * 0.30f, Size.Y - 54.0f),
            FVector2D(Size.X * 0.40f, 34.0f));
        StrategicButtons[2]->SetVisibility(ESlateVisibility::Visible);
        return;
    }
#endif // 0 -- specializations NV3 retired
}

bool UNSBoardHUDWidget::RefreshArsenalChoiceOverlay(
    const FNSBoardScreenLayout& Layout, ANSBoardPlayerController* Controller,
    const ANSMatchGameState* MatchState)
{
    ANSBoardGameMode* Mode = GetWorld()
        ? GetWorld()->GetAuthGameMode<ANSBoardGameMode>() : nullptr;
    if (!Controller || !MatchState || !Mode || Mode->IsScoutingBoard() ||
        MatchState->GetMatchPhase() != ENSMatchPhase::Preparation ||
        !MatchState->IsPlayerAlive(0))
    {
        return false;
    }

    const TArray<FName> Choices = Mode->GetLocalPendingArsenalChoices();
    if (Choices.IsEmpty()) return false;

    const float Scale = FMath::Max(0.75f, Layout.PixelScale);
    const float Margin = 18.0f * Scale;
    FVector2D ModalSize(
        FMath::Clamp(Layout.ViewWidth * 0.72f, 650.0f * Scale, 1050.0f * Scale),
        FMath::Clamp(Layout.ViewHeight * 0.50f, 310.0f * Scale, 500.0f * Scale));
    ModalSize.X = FMath::Min(ModalSize.X, Layout.ViewWidth - Margin * 2.0f);
    ModalSize.Y = FMath::Min(ModalSize.Y, Layout.ViewHeight - Margin * 2.0f);
    const FVector2D Origin((Layout.ViewWidth - ModalSize.X) * 0.5f,
        (Layout.ViewHeight - ModalSize.Y) * 0.5f);
    const FLinearColor Accent(0.90f, 0.68f, 0.24f, 1.0f);

    StrategicBackdrop->SetBrush(FSlateRoundedBoxBrush(
        FLinearColor(0.003f, 0.008f, 0.015f, 0.84f), 0.0f));
    StrategicModalPanel->SetBrush(FSlateRoundedBoxBrush(
        FLinearColor(0.014f, 0.030f, 0.042f, 0.99f), 14.0f, Accent, 1.6f));
    NSBoardUMG::Place(StrategicBackdrop, FVector2D::ZeroVector,
        FVector2D(Layout.ViewWidth, Layout.ViewHeight));
    NSBoardUMG::Place(StrategicModalPanel, Origin, ModalSize);
    NSBoardUMG::Place(StrategicTitle,
        Origin + FVector2D(24.0f * Scale, 20.0f * Scale),
        FVector2D(ModalSize.X - 48.0f * Scale, 30.0f * Scale));
    NSBoardUMG::Place(StrategicSubtitle,
        Origin + FVector2D(30.0f * Scale, 58.0f * Scale),
        FVector2D(ModalSize.X - 60.0f * Scale, 48.0f * Scale));
    StrategicBackdrop->SetVisibility(ESlateVisibility::Visible);
    StrategicModalPanel->SetVisibility(ESlateVisibility::HitTestInvisible);
    StrategicTitle->SetVisibility(ESlateVisibility::HitTestInvisible);
    StrategicSubtitle->SetVisibility(ESlateVisibility::HitTestInvisible);
    StrategicTitle->SetText(FText::FromString(TEXT("ESCOLHA DO ARSENAL")));
    StrategicSubtitle->SetText(FText::FromString(
        TEXT("Escolha um dos tres Guerreiros. Se a mao estiver cheia, a carta fica reservada ate abrir uma vaga.")));
    StrategicTitle->SetFont(FSlateFontInfo(FCoreStyle::GetDefaultFont(),
        FMath::RoundToInt(18.0f * Scale)));
    StrategicSubtitle->SetFont(FSlateFontInfo(FCoreStyle::GetDefaultFont(),
        FMath::RoundToInt(9.0f * Scale)));
    StrategicTitle->SetColorAndOpacity(FSlateColor(Accent));
    StrategicSubtitle->SetColorAndOpacity(FSlateColor(
        FLinearColor(0.78f, 0.86f, 0.88f, 1.0f)));

    const auto RoleLabel = [](const ENSWarriorRole Role)
    {
        switch (Role)
        {
        case ENSWarriorRole::Tank: return FString(TEXT("TANQUE"));
        case ENSWarriorRole::Duelist: return FString(TEXT("DUELISTA"));
        case ENSWarriorRole::Assassin: return FString(TEXT("ASSASSINO"));
        case ENSWarriorRole::Support: return FString(TEXT("SUPORTE"));
        case ENSWarriorRole::Marksman: return FString(TEXT("ATIRADOR"));
        default: return FString(TEXT("GUERREIRO"));
        }
    };
    const auto RarityLabel = [](const ENSCardRarity Rarity)
    {
        switch (Rarity)
        {
        case ENSCardRarity::Common: return FString(TEXT("COMUM"));
        case ENSCardRarity::Uncommon: return FString(TEXT("INCOMUM"));
        case ENSCardRarity::Rare: return FString(TEXT("RARA"));
        default: return FString(TEXT(""));
        }
    };
    const UNSCardCatalogSubsystem* Catalog = GetGameInstance()
        ? GetGameInstance()->GetSubsystem<UNSCardCatalogSubsystem>() : nullptr;
    const int32 Count = FMath::Min(3, Choices.Num());
    const float Gap = 14.0f * Scale;
    const float Side = 26.0f * Scale;
    const float Top = 120.0f * Scale;
    const float CardWidth = (ModalSize.X - Side * 2.0f - Gap * 2.0f) / 3.0f;
    const float CardHeight = ModalSize.Y - Top - 28.0f * Scale;
    for (int32 Index = 0; Index < Count; ++Index)
    {
        const FNSCardDefinition* Definition = Catalog
            ? Catalog->FindCard(Choices[Index]) : nullptr;
        const FString Name = Definition ? Definition->DisplayName
            : Choices[Index].ToString();
        const FString Role = Definition ? RoleLabel(Definition->PrimaryRole)
            : TEXT("GUERREIRO");
        const FString Rarity = Definition ? RarityLabel(Definition->Rarity) : TEXT("");
        StrategicButtonTexts[Index]->SetText(FText::FromString(FString::Printf(
            TEXT("%s\n\n%s  |  %s\n\nCLIQUE PARA ESCOLHER"),
            *Name, *Role, *Rarity)));
        StrategicButtonTexts[Index]->SetFont(FSlateFontInfo(FCoreStyle::GetDefaultFont(),
            FMath::RoundToInt(9.0f * Scale)));
        StrategicButtons[Index]->SetIsEnabled(Definition != nullptr);
        StrategicButtons[Index]->SetBackgroundColor(
            Definition ? FLinearColor(0.22f, 0.17f, 0.07f, 1.0f)
                : FLinearColor(0.06f, 0.07f, 0.08f, 1.0f));
        NSBoardUMG::Place(StrategicButtons[Index],
            Origin + FVector2D(Side + Index * (CardWidth + Gap), Top),
            FVector2D(CardWidth, CardHeight));
        StrategicButtons[Index]->SetVisibility(ESlateVisibility::Visible);
    }
    return true;
}

void UNSBoardHUDWidget::RefreshExtractedStrategyWidgets(const FNSBoardScreenLayout& Layout,
    ANSBoardPlayerController* Controller, const ANSMatchGameState* MatchState)
{
    if (!MatchState) return;
    const ENSMatchPhase Phase = MatchState->GetMatchPhase();
    ANSBoardGameMode* Mode = GetWorld() ? GetWorld()->GetAuthGameMode<ANSBoardGameMode>() : nullptr;
    if (DoctrineRouletteWidget)
    {
        NSBoardUMG::Place(DoctrineRouletteWidget, FVector2D::ZeroVector,
            FVector2D(Layout.ViewWidth, Layout.ViewHeight));
        if (Phase == ENSMatchPhase::Doctrine && Mode && Mode->GetDoctrineComponent())
        {
            UNSDoctrineComponent* Doctrine = Mode->GetDoctrineComponent();
            const FNSDoctrinePlayerState& DoctrineState = Doctrine->GetPlayerState(0);
            if (!DoctrineState.CategoryId.IsNone() && LoggedDoctrineCategoryId != DoctrineState.CategoryId)
            {
                LoggedDoctrineCategoryId = DoctrineState.CategoryId;
                UE_LOG(LogNSUI, Display, TEXT("[UI-V2] Showing Doctrine Roulette Category=%s"),
                    *DoctrineState.CategoryId.ToString());
            }
            DoctrineRouletteWidget->Refresh(Layout, DoctrineState,
                Doctrine->GetPendingOptions(0), MatchState->GetRemainingPhaseTime(),
                Doctrine->HasPendingChoice(0));
        }
        else
        {
            DoctrineRouletteWidget->SetVisibility(ESlateVisibility::Collapsed);
        }
    }
    if (WarCouncilWidget)
    {
        NSBoardUMG::Place(WarCouncilWidget, FVector2D::ZeroVector,
            FVector2D(Layout.ViewWidth, Layout.ViewHeight));
        if (Phase == ENSMatchPhase::WarCouncil)
        {
            const FNSCouncilPublicState& CouncilState = MatchState->GetCouncilPublicState();
            if (CouncilState.PickPhase != ENSCouncilPickPhase::None &&
                LoggedCouncilIndex != CouncilState.CouncilIndex)
            {
                LoggedCouncilIndex = CouncilState.CouncilIndex;
                UE_LOG(LogNSUI, Display,
                    TEXT("[UI-V2] Showing WarCouncil V2 AlivePlayers=%d Options=%d CurrentPicker=%d"),
                    MatchState->CountAlivePlayers(), CouncilState.Options.Num(),
                    CouncilState.GetCurrentPlayerIndex());
            }
            WarCouncilWidget->Refresh(Layout, CouncilState,
                MatchState->GetMatchPlayers(), MatchState->GetRemainingPhaseTime());
        }
        else
        {
            WarCouncilWidget->SetVisibility(ESlateVisibility::Collapsed);
        }
    }
    if (CombatResultWidget)
    {
        if (Phase == ENSMatchPhase::Resolution && Mode && Mode->GetCombatSummary() &&
            Mode->GetCombatSummary()->HasSummary())
        {
            const FNSCombatSummary& Summary = Mode->GetCombatSummary()->GetLastSummary();
            if (DisplayedCombatSummaryRound != Summary.Round)
            {
                DisplayedCombatSummaryRound = Summary.Round;
                const UNSCardCatalogSubsystem* Catalog = GetGameInstance()
                    ? GetGameInstance()->GetSubsystem<UNSCardCatalogSubsystem>() : nullptr;
                CombatResultWidget->PresentSummary(Summary, Catalog);
            }
            CombatResultWidget->SetFooterHint(FString::Printf(TEXT("Proxima fase em %ds"),
                FMath::Max(0, FMath::CeilToInt(MatchState->GetRemainingPhaseTime()))));
            const float Scale = Layout.PixelScale;
            const float Width = FMath::Clamp(Layout.ArenaBox.GetSize().X * 0.39f,
                360.0f * Scale, 540.0f * Scale);
            const float Height = (CombatResultWidget->IsExpanded() ? 310.0f : 190.0f) * Scale;
            const float ResultTop = Layout.bFullscreenArenaOverlay
                ? Layout.StatusBox.Max.Y + 10.0f * Scale : 34.0f * Scale;
            NSBoardUMG::Place(CombatResultWidget,
                Layout.ArenaBox.Min + FVector2D((Layout.ArenaBox.GetSize().X - Width) * 0.5f,
                    ResultTop), FVector2D(Width, Height));
            CombatResultWidget->SetVisibility(ESlateVisibility::Visible);
        }
        else
        {
            CombatResultWidget->SetVisibility(ESlateVisibility::Collapsed);
        }
    }
}

void UNSBoardHUDWidget::HandleDoctrineConfirmed(const FName DoctrineId)
{
    ANSBoardGameMode* Mode = GetWorld() ? GetWorld()->GetAuthGameMode<ANSBoardGameMode>() : nullptr;
    const ANSMatchGameState* State = GetWorld() ? GetWorld()->GetGameState<ANSMatchGameState>() : nullptr;
    FString OutMessage;
    const bool bAccepted = Mode && State && State->IsPlayerAlive(0) &&
        State->GetMatchPhase() == ENSMatchPhase::Doctrine && !Mode->IsScoutingBoard() &&
        Mode->ChooseLocalDoctrine(DoctrineId, OutMessage);
    if (bAccepted)
    {
        UE_LOG(LogNSUI, Display, TEXT("[UI-V2] Doctrine selected %s"), *DoctrineId.ToString());
    }
    const FString Message = bAccepted
        ? (OutMessage.IsEmpty() ? TEXT("Doutrina confirmada.") : OutMessage)
        : (OutMessage.IsEmpty() ? TEXT("Esta Doutrina nao esta mais disponivel.") : OutMessage);
    if (DoctrineRouletteWidget) DoctrineRouletteWidget->SetStatusMessage(Message);
}

void UNSBoardHUDWidget::HandleCouncilRewardConfirmed(const int32 OptionIndex)
{
    ANSBoardGameMode* Mode = GetWorld() ? GetWorld()->GetAuthGameMode<ANSBoardGameMode>() : nullptr;
    const ANSMatchGameState* State = GetWorld() ? GetWorld()->GetGameState<ANSMatchGameState>() : nullptr;
    FString OutMessage;
    const bool bAccepted = Mode && State && State->IsPlayerAlive(0) &&
        State->GetMatchPhase() == ENSMatchPhase::WarCouncil && !Mode->IsScoutingBoard() &&
        Mode->ChooseCouncilReward(OptionIndex, OutMessage);
    const FString Message = bAccepted
        ? (OutMessage.IsEmpty() ? TEXT("Recompensa confirmada.") : OutMessage)
        : (OutMessage.IsEmpty() ? TEXT("Esta recompensa nao esta mais disponivel.") : OutMessage);
    if (WarCouncilWidget) WarCouncilWidget->SetStatusMessage(Message);
}

void UNSBoardHUDWidget::HandleStrategicChoice(const int32 Index)
{
    ANSBoardPlayerController* Controller = CurrentController.Get();
    const ANSMatchGameState* State = GetWorld() ? GetWorld()->GetGameState<ANSMatchGameState>() : nullptr;
    if (!Controller || !State) return;
    ANSBoardGameMode* Mode = GetWorld() ? GetWorld()->GetAuthGameMode<ANSBoardGameMode>() : nullptr;
    if (State->GetMatchPhase() == ENSMatchPhase::Preparation && Mode)
    {
        const TArray<FName> ArsenalChoices = Mode->GetLocalPendingArsenalChoices();
        if (!ArsenalChoices.IsEmpty())
        {
            if (!ArsenalChoices.IsValidIndex(Index)) return;
            FString OutMessage;
            if (!Mode->ChooseLocalArsenalCard(ArsenalChoices[Index], OutMessage))
                CouncilStatusMessage = OutMessage.IsEmpty()
                    ? TEXT("Nao foi possivel registrar a Escolha do Arsenal.") : OutMessage;
            else
                CouncilStatusMessage = OutMessage;
            OfferRefreshStatusMessage = CouncilStatusMessage;
            return;
        }
    }
    if (State->GetMatchPhase() == ENSMatchPhase::Resolution)
    {
        if (Index == 7) bCombatSummaryExpanded = !bCombatSummaryExpanded;
        return;
    }
    if (!State->IsPlayerAlive(0) || !Mode || Mode->IsScoutingBoard()) return;
    if (State->GetMatchPhase() == ENSMatchPhase::Doctrine)
    {
        UNSDoctrineComponent* Doctrine = Mode ? Mode->GetDoctrineComponent() : nullptr;
        const TArray<FNSDoctrineDefinition>* Options = Doctrine
            ? &Doctrine->GetPendingOptions(0) : nullptr;
        if (!Mode || !Doctrine || !Doctrine->HasPendingChoice(0) || !Options ||
            !Options->IsValidIndex(Index))
        {
            CouncilStatusMessage = TEXT("A Doutrina nao esta disponivel para escolha neste momento.");
            return;
        }
        // The selection clears the component's pending array. Copy first so
        // this UI path never relies on an element after that mutation.
        const FName SelectedDoctrineId = (*Options)[Index].DoctrineId;
        FString OutMessage;
        if (!Mode->ChooseLocalDoctrine(SelectedDoctrineId, OutMessage))
            CouncilStatusMessage = OutMessage.IsEmpty() ? TEXT("Nao foi possivel registrar a Doutrina.") : OutMessage;
        else
            CouncilStatusMessage = OutMessage;
        return;
    }
    if (State->GetMatchPhase() == ENSMatchPhase::WarCouncil && Mode && Mode->GetWarCouncilV2())
    {
        const FNSCouncilPublicState& Public = Mode->GetWarCouncilV2()->GetPublicState();
        if (Public.PickPhase != ENSCouncilPickPhase::Picking ||
            Public.GetCurrentPlayerIndex() != 0 || !Public.Options.IsValidIndex(Index) ||
            Public.Options[Index].bConsumed)
        {
            CouncilStatusMessage = TEXT("A recompensa nao esta disponivel neste turno.");
            return;
        }
        FString OutMessage;
        if (!Mode->ChooseCouncilReward(Index, OutMessage))
            CouncilStatusMessage = OutMessage.IsEmpty() ? TEXT("Nao foi possivel registrar a recompensa.") : OutMessage;
        else
            CouncilStatusMessage = OutMessage;
        return;
    }
    // Nao existe mais qualquer acao de escolha de especializacao durante a
    // Preparacao. O bloco legado fica fora da compilacao por compatibilidade
    // de historico enquanto os schemas antigos ainda sao lidos.
#if 0
    if (State->GetMatchPhase() == ENSMatchPhase::Preparation &&
        PendingSpecializationInstanceId.IsValid())
    {
        if (bSpecializationPanelMinimized)
        {
            if (Index == 0) bSpecializationPanelMinimized = false;
            return;
        }
        if (Index == 2)
        {
            bSpecializationPanelMinimized = true;
            return;
        }
        if (!PendingSpecializationIds.IsValidIndex(Index)) return;
        FString Message;
        bool bChosen = false;
        if (PendingSpecializationHandIndex != INDEX_NONE)
            bChosen = Controller->GetCardActionComponent()->TryChooseHandSpecialization(
                PendingSpecializationHandIndex, PendingSpecializationIds[Index], Message);
        else if (PendingSpecializationUnit.IsValid())
            bChosen = Controller->GetCardActionComponent()->TryChooseUnitSpecialization(
                PendingSpecializationUnit.Get(), PendingSpecializationIds[Index], Message);
        CouncilStatusMessage = Message;
        if (bChosen)
        {
            PendingSpecializationInstanceId.Invalidate();
            PendingSpecializationHandIndex = INDEX_NONE;
            PendingSpecializationUnit.Reset();
            PendingSpecializationIds.Reset();
            bSpecializationPanelMinimized = false;
        }
        return;
    }
#endif // 0 -- specializations NV3 retired
    if (State->GetMatchPhase() != ENSMatchPhase::WarCouncil) return;

    UNSWarCouncilComponent* Council = Mode ? Mode->GetWarCouncil() : nullptr;
    if (!Mode || !Council)
    {
        CouncilStatusMessage = TEXT("Conselho indisponivel; aguardando sincronizacao.");
        return;
    }

    if (!PendingCouncilDirectiveId.IsNone())
    {
        if (Index == 7)
        {
            PendingCouncilDirectiveId = NAME_None;
            PendingCouncilTargets.Reset();
            CouncilStatusMessage.Empty();
            return;
        }
        if (!PendingCouncilTargets.IsValidIndex(Index))
        {
            CouncilStatusMessage = TEXT("Escolha um Guerreiro valido ou volte para as diretivas.");
            return;
        }
        FString OutMessage;
        if (Mode->ChooseWarCouncilDirective(PendingCouncilDirectiveId,
            PendingCouncilTargets[Index], OutMessage))
        {
            PendingCouncilDirectiveId = NAME_None;
            PendingCouncilTargets.Reset();
            CouncilStatusMessage = OutMessage;
        }
        else
        {
            CouncilStatusMessage = OutMessage.IsEmpty()
                ? TEXT("Nao foi possivel confirmar este alvo.") : OutMessage;
        }
        return;
    }

    const TArray<FNSWarCouncilDirective>& Options = Council->GetPendingOptions(0);
    if (!Options.IsValidIndex(Index))
    {
        CouncilStatusMessage = TEXT("A opcao escolhida nao esta mais disponivel.");
        return;
    }

    const FNSWarCouncilDirective& Option = Options[Index];
    if (Option.bRequiresWarriorTarget)
    {
        PendingCouncilDirectiveId = Option.DirectiveId;
        PendingCouncilTargets = Mode->GetValidCouncilWarriorTargets(0);
        CouncilStatusMessage = PendingCouncilTargets.IsEmpty()
            ? TEXT("Nao ha Guerreiro valido para esta diretiva. Escolha outra opcao.")
            : FString::Printf(TEXT("Diretiva %s selecionada. Agora escolha o alvo."),
                *Option.DisplayName);
        return;
    }

    FString OutMessage;
    if (Mode->ChooseWarCouncilDirective(Option.DirectiveId, FGuid(), OutMessage))
        CouncilStatusMessage = OutMessage;
    else
        CouncilStatusMessage = OutMessage.IsEmpty()
            ? TEXT("Nao foi possivel confirmar a diretiva.") : OutMessage;
}

void UNSBoardHUDWidget::HandleOfferRefreshClicked()
{
    ANSBoardGameMode* Mode = GetWorld()
        ? GetWorld()->GetAuthGameMode<ANSBoardGameMode>() : nullptr;
    FString Message;
    if (!Mode || !Mode->RefreshLocalCardOffer(Message))
    {
        OfferRefreshStatusMessage = Message.IsEmpty()
            ? TEXT("Nao foi possivel renovar a oferta.") : Message;
        return;
    }
    OfferRefreshStatusMessage = Message;
}

void UNSBoardHUDWidget::OnStrategicChoice0() { HandleStrategicChoice(0); }
void UNSBoardHUDWidget::OnStrategicChoice1() { HandleStrategicChoice(1); }
void UNSBoardHUDWidget::OnStrategicChoice2() { HandleStrategicChoice(2); }
void UNSBoardHUDWidget::OnStrategicChoice3() { HandleStrategicChoice(3); }
void UNSBoardHUDWidget::OnStrategicChoice4() { HandleStrategicChoice(4); }
void UNSBoardHUDWidget::OnStrategicChoice5() { HandleStrategicChoice(5); }
void UNSBoardHUDWidget::OnStrategicChoice6() { HandleStrategicChoice(6); }
void UNSBoardHUDWidget::OnStrategicChoice7() { HandleStrategicChoice(7); }

FVector2D UNSBoardHUDWidget::ResolveBoardScreenPosition(
    const FNSBoardScreenLayout& Layout, const FVector2D& BoardPosition) const
{
    if (Layout.bFullscreenArenaOverlay)
    {
        const ANSBoardGameMode* Mode = GetWorld()
            ? GetWorld()->GetAuthGameMode<ANSBoardGameMode>() : nullptr;
        const ANSBoardArenaActor* Arena = Mode ? Mode->GetVisualArena() : nullptr;
        FVector2D RawScreen;
        if (Arena && Arena->ProjectBoardPositionToScreen(GetOwningPlayer(),
            BoardPosition, RawScreen))
        {
            return RawScreen / FMath::Max(0.1f, CurrentViewportScale);
        }
    }
    return Layout.GridOrigin + FVector2D((BoardPosition.X + 0.5f) * Layout.CellSize.X,
        (BoardPosition.Y + 0.5f) * Layout.CellSize.Y);
}

FBox2D UNSBoardHUDWidget::ResolveBoardCellBox(const FNSBoardScreenLayout& Layout,
    const int32 Row, const int32 Column) const
{
    if (Layout.bFullscreenArenaOverlay)
    {
        const ANSBoardGameMode* Mode = GetWorld()
            ? GetWorld()->GetAuthGameMode<ANSBoardGameMode>() : nullptr;
        const ANSBoardArenaActor* Arena = Mode ? Mode->GetVisualArena() : nullptr;
        FBox2D RawBounds(ForceInit);
        if (Arena && Arena->ProjectBoardCellBounds(GetOwningPlayer(), Row, Column, RawBounds))
        {
            return FBox2D(RawBounds.Min / FMath::Max(0.1f, CurrentViewportScale),
                RawBounds.Max / FMath::Max(0.1f, CurrentViewportScale));
        }
    }
    return Layout.GetCellBox(Row, Column);
}

void UNSBoardHUDWidget::RefreshVisualEffects(const FNSBoardScreenLayout& Layout)
{
    for (int32 Index = 0; Index < EffectLines.Num(); ++Index)
    {
        EffectLines[Index]->SetVisibility(ESlateVisibility::Collapsed);
        EffectBursts[Index]->SetVisibility(ESlateVisibility::Collapsed);
        EffectLabels[Index]->SetVisibility(ESlateVisibility::Collapsed);
    }
    UNSVisualEffectSubsystem* Effects = GetWorld()
        ? GetWorld()->GetSubsystem<UNSVisualEffectSubsystem>() : nullptr;
    if (!Effects) return;
    TArray<FNSVisualEffectEvent> Active;
    Effects->GetActiveEffects(Active);
    const float Now = GetWorld()->GetTimeSeconds();
    const ANSBoardPlayerController* DebugController = Cast<ANSBoardPlayerController>(GetOwningPlayer());
    const bool bDebugFiltering = DebugController && DebugController->IsSpriteArtifactDebugEnabled();
    const ANSBoardGameMode* BoardMode = GetWorld()
        ? GetWorld()->GetAuthGameMode<ANSBoardGameMode>() : nullptr;
    const UNSVisualRepresentationSubsystem* Representation = GetWorld()
        ? GetWorld()->GetSubsystem<UNSVisualRepresentationSubsystem>() : nullptr;
    const bool bWorldCombatPresentation = BoardMode &&
        BoardMode->IsUsingFullscreen25DPresentation() && Representation &&
        Representation->GetEffectiveRepresentationMode() ==
            ENSVisualRepresentationMode::PrototypePrimitive3D;
    auto ToScreen = [this, &Layout](const FVector2D& Position)
    {
        return ResolveBoardScreenPosition(Layout, Position);
    };
    int32 LineCursor = 0, BurstCursor = 0, LabelCursor = 0;
    const float ArcCellHeight = Layout.bFullscreenArenaOverlay
        ? FMath::Max(24.0f, ResolveBoardCellBox(Layout,
            NSBoardGrid::CenterRow, NSBoardGrid::PlayerFrontColumn).GetSize().Y)
        : Layout.CellSize.Y;
    auto DrawLine = [this, &LineCursor](const FVector2D& A, const FVector2D& B,
        const FLinearColor& Color, const float Width)
    {
        if (!EffectLines.IsValidIndex(LineCursor) || A.Equals(B, 0.5f)) return;
        UBorder* Line = EffectLines[LineCursor++];
        const FVector2D Delta = B - A;
        const float Length = Delta.Size();
        NSBoardUMG::Place(Line, (A + B) * 0.5f - FVector2D(Length * 0.5f, Width * 0.5f),
            FVector2D(Length, Width));
        Line->SetBrushColor(Color);
        Line->SetRenderTransformPivot(FVector2D(0.5f));
        FWidgetTransform Transform;
        Transform.Angle = FMath::RadiansToDegrees(FMath::Atan2(Delta.Y, Delta.X));
        Line->SetRenderTransform(Transform);
        Line->SetVisibility(ESlateVisibility::HitTestInvisible);
    };
    auto DrawBurst = [this, &BurstCursor](const FVector2D& Position, const float Radius,
        const FLinearColor& Color, const float Scale = 1.0f)
    {
        if (!EffectBursts.IsValidIndex(BurstCursor)) return;
        UBorder* Burst = EffectBursts[BurstCursor++];
        NSBoardUMG::Place(Burst, Position - FVector2D(Radius * 0.5f), FVector2D(Radius));
        Burst->SetBrushColor(Color);
        Burst->SetRenderScale(FVector2D(Scale));
        Burst->SetVisibility(ESlateVisibility::HitTestInvisible);
    };
    auto DrawLabel = [this, &LabelCursor](const FVector2D& Position, const TCHAR* Label,
        const FLinearColor& Color)
    {
        if (!EffectLabels.IsValidIndex(LabelCursor)) return;
        UTextBlock* TextWidget = EffectLabels[LabelCursor++];
        NSBoardUMG::Place(TextWidget, Position - FVector2D(55.0f, 30.0f), FVector2D(110.0f, 24.0f));
        TextWidget->SetText(FText::FromString(Label));
        TextWidget->SetColorAndOpacity(FSlateColor(Color));
        TextWidget->SetVisibility(ESlateVisibility::HitTestInvisible);
    };

    // Os efeitos abaixo usam apenas primitivas UMG ja presentes no pool. A ideia e
    // manter a leitura de jogo 2D (traço, silhueta e cor) sem virar uma nuvem de
    // particulas realistas ou depender de sprites/arquivos externos.
    auto WithAlpha = [](const FLinearColor& Color, const float Alpha)
    {
        return FLinearColor(Color.R, Color.G, Color.B,
            FMath::Clamp(Color.A * Alpha, 0.0f, 1.0f));
    };
    auto DrawImpactStar = [&DrawLine, &DrawBurst, &WithAlpha](const FVector2D& Position,
        const FLinearColor& Color, const float Progress, const float Intensity,
        const bool bCritical, const int32 RayCount)
    {
        const float EaseOut = 1.0f - FMath::Square(1.0f - Progress);
        const float InnerRadius = 5.0f + 5.0f * Intensity * EaseOut;
        const float OuterRadius = (bCritical ? 42.0f : 30.0f) * Intensity *
            (0.42f + 0.58f * EaseOut);
        const float Rotation = Progress * (bCritical ? 1.8f : 0.8f);
        for (int32 Ray = 0; Ray < RayCount; ++Ray)
        {
            const float Angle = Rotation + (PI * 2.0f * Ray) / RayCount;
            const FVector2D Direction(FMath::Cos(Angle), FMath::Sin(Angle));
            const float AlternatingLength = Ray % 2 == 0 ? 1.0f : 0.70f;
            DrawLine(Position + Direction * InnerRadius,
                Position + Direction * OuterRadius * AlternatingLength,
                WithAlpha(Color, 0.86f), bCritical ? 3.6f : 2.8f);
        }
        DrawBurst(Position, (bCritical ? 30.0f : 21.0f) * Intensity,
            WithAlpha(FLinearColor::White, bCritical ? 0.88f : 0.70f),
            0.72f + EaseOut * 0.42f);
        DrawBurst(Position, (bCritical ? 54.0f : 38.0f) * Intensity,
            WithAlpha(Color, bCritical ? 0.34f : 0.25f), 0.76f + EaseOut * 0.38f);
    };
    auto DrawReticle = [&DrawLine, &WithAlpha](const FVector2D& Position, const float Radius,
        const FLinearColor& Color, const float Alpha, const float Rotation)
    {
        const FVector2D X(FMath::Cos(Rotation), FMath::Sin(Rotation));
        const FVector2D Y(-X.Y, X.X);
        DrawLine(Position - X * Radius, Position + X * Radius, WithAlpha(Color, Alpha), 1.7f);
        DrawLine(Position - Y * Radius, Position + Y * Radius, WithAlpha(Color, Alpha), 1.7f);
    };

    const int32 First = FMath::Max(0, Active.Num() - 28);
    const bool bCrowdedCombat = Active.Num() > 16;
    for (int32 Index = First; Index < Active.Num(); ++Index)
    {
        const FNSVisualEffectEvent& Effect = Active[Index];
        const bool bProjectile = Effect.Type == ENSVisualEffectType::Arrow ||
            Effect.Type == ENSVisualEffectType::FireArrow || Effect.Type == ENSVisualEffectType::Mortar;
        const bool bWorldPresented = bProjectile ||
            Effect.Type == ENSVisualEffectType::Lightning ||
            Effect.Type == ENSVisualEffectType::RailBeam ||
            Effect.Type == ENSVisualEffectType::Impact ||
            Effect.Type == ENSVisualEffectType::MeleeSlash ||
            Effect.Type == ENSVisualEffectType::Critical ||
            Effect.Type == ENSVisualEffectType::Shield ||
            Effect.Type == ENSVisualEffectType::Heal ||
            Effect.Type == ENSVisualEffectType::Buff ||
            Effect.Type == ENSVisualEffectType::Death;
        if (bWorldCombatPresentation && bWorldPresented) continue;
        if (bDebugFiltering && bProjectile && !DebugController->DebugShowsProjectiles()) continue;
        if (bDebugFiltering && !bProjectile && !DebugController->DebugShowsEffects()) continue;
        const float Progress = FMath::Clamp((Now - Effect.StartTime) / Effect.Duration, 0.0f, 1.0f);
        const float Fade = 1.0f - Progress;
        const FVector2D Start = ToScreen(Effect.Start);
        const FVector2D End = ToScreen(Effect.End);
        const FVector2D Delta = End - Start;
        const FVector2D Perp = Delta.IsNearlyZero() ? FVector2D(0.0f, 1.0f)
            : FVector2D(-Delta.Y, Delta.X).GetSafeNormal();
        const float Pulse = 0.74f + FMath::Sin(Progress * PI) * 0.52f;
        switch (Effect.Type)
        {
        case ENSVisualEffectType::Arrow:
        case ENSVisualEffectType::FireArrow:
        {
            const FVector2D Position = FMath::Lerp(Start, End, Progress);
            const FVector2D Tail = FMath::Lerp(Start, End, FMath::Max(0.0f, Progress - 0.12f));
            const FVector2D Direction = Delta.IsNearlyZero() ? FVector2D(1.0f, 0.0f)
                : Delta.GetSafeNormal();
            const FLinearColor BaseColor = Effect.Tint.Equals(FLinearColor::White)
                ? (Effect.Type == ENSVisualEffectType::FireArrow
                    ? FLinearColor(1.0f, 0.30f, 0.04f)
                    : FLinearColor(1.0f, 0.84f, 0.28f))
                : Effect.Tint;
            const FLinearColor Color = WithAlpha(BaseColor, Fade);
            // Camada externa + nucleo deixam o projetil legivel mesmo em uma luta cheia.
            DrawLine(Tail, Position, WithAlpha(BaseColor, 0.30f * Fade), Effect.LineWidth * 2.4f);
            DrawLine(Tail, Position, Color, Effect.LineWidth);
            DrawLine(Position, Position - Direction * 10.0f + Perp * 5.0f,
                WithAlpha(FLinearColor::White, 0.92f * Fade), 2.2f);
            DrawLine(Position, Position - Direction * 10.0f - Perp * 5.0f,
                WithAlpha(FLinearColor::White, 0.92f * Fade), 2.2f);
            DrawBurst(Position, 11.0f + 4.0f * Effect.Intensity,
                WithAlpha(BaseColor, 0.82f * Fade));
            if (Effect.Type == ENSVisualEffectType::FireArrow)
            {
                for (int32 Ember = 0; Ember < 2; ++Ember)
                {
                    const float TrailOffset = 12.0f + Ember * 11.0f;
                    const FVector2D EmberPosition = Position - Direction * TrailOffset +
                        Perp * FMath::Sin(Effect.Seed * 0.013f + Progress * 17.0f + Ember) * 4.0f;
                    DrawBurst(EmberPosition, 7.0f - Ember,
                        WithAlpha(FLinearColor(1.0f, 0.62f, 0.10f), 0.58f * Fade));
                }
            }
            break;
        }
        case ENSVisualEffectType::Mortar:
        {
            FVector2D Position = FMath::Lerp(Start, End, Progress);
            Position.Y -= FMath::Sin(Progress * PI) * Effect.ArcHeight * ArcCellHeight;
            const float PreviousProgress = FMath::Max(0.0f, Progress - 0.06f);
            FVector2D Previous = FMath::Lerp(Start, End, PreviousProgress);
            Previous.Y -= FMath::Sin(PreviousProgress * PI) * Effect.ArcHeight * ArcCellHeight;
            const FLinearColor ShellColor = Effect.Tint.Equals(FLinearColor::White)
                ? FLinearColor(0.95f, 0.42f, 0.12f) : Effect.Tint;
            DrawLine(Previous, Position, WithAlpha(ShellColor, 0.30f * Fade), 11.0f);
            DrawLine(Previous, Position, WithAlpha(ShellColor, Fade), 5.0f);
            DrawBurst(Position, 17.0f, WithAlpha(FLinearColor(0.18f, 0.12f, 0.08f), 0.94f));
            // Reticula e previsao, nao explosao: o impacto real continua vindo do evento
            // de impacto agendado pela resolucao de combate, quando o dano resolve.
            const float ReticleRadius = 18.0f + Effect.Intensity * 15.0f;
            DrawReticle(End, ReticleRadius, ShellColor, 0.12f + 0.11f * FMath::Sin(Progress * PI),
                Progress * PI * 0.5f);
            for (int32 Smoke = 0; Smoke < 2; ++Smoke)
            {
                const FVector2D SmokePosition = Previous - FVector2D(Smoke * 8.0f,
                    7.0f + Smoke * 5.0f);
                DrawBurst(SmokePosition, 11.0f + Smoke * 5.0f,
                    WithAlpha(FLinearColor(0.22f, 0.24f, 0.25f), 0.20f * Fade),
                    0.75f + Progress * 0.35f);
            }
            break;
        }
        case ENSVisualEffectType::Lightning:
        {
            const FLinearColor ArcColor = Effect.Tint.Equals(FLinearColor::White)
                ? FLinearColor(0.18f, 0.92f, 1.0f) : Effect.Tint;
            FVector2D Previous = Start;
            constexpr int32 Segments = 6;
            for (int32 Segment = 1; Segment <= Segments; ++Segment)
            {
                const float T = static_cast<float>(Segment) / Segments;
                FVector2D Point = FMath::Lerp(Start, End, T);
                if (Segment < Segments)
                    Point += Perp * FMath::Sin((Effect.Seed + Segment * 19) * 0.71f) *
                        (9.0f + 5.0f * Effect.Intensity);
                DrawLine(Previous, Point, WithAlpha(ArcColor, 0.24f * Fade), 8.0f);
                DrawLine(Previous, Point, WithAlpha(FLinearColor::White, 0.92f * Fade), 2.5f);
                Previous = Point;
            }
            DrawImpactStar(End, ArcColor, Progress, Effect.Intensity, Effect.bCritical,
                bCrowdedCombat ? 4 : 5);
            break;
        }
        case ENSVisualEffectType::RailBeam:
        {
            // O feixe avanca pelo tabuleiro em vez de aparecer inteiro. A
            // cabeca usa o mesmo progresso que NSCombatImpactTiming calcula
            // para cada alvo, entao a leitura visual nunca antecipa o dano.
            const FVector2D BeamHead = FMath::Lerp(Start, End,
                FMath::Clamp(Progress * 1.18f, 0.0f, 1.0f));
            const FLinearColor BeamColor = Effect.Tint.Equals(FLinearColor::White)
                ? FLinearColor(0.10f, 0.90f, 1.0f) : Effect.Tint;
            DrawLine(Start, BeamHead, WithAlpha(BeamColor, 0.20f * Fade), 19.0f);
            DrawLine(Start, BeamHead, WithAlpha(BeamColor, 0.86f * Fade), 11.0f);
            DrawLine(Start, BeamHead, WithAlpha(FLinearColor::White, Fade), 3.4f);
            DrawImpactStar(BeamHead, BeamColor, 0.32f + Progress * 0.22f,
                0.82f * Effect.Intensity, false, bCrowdedCombat ? 3 : 4);
            if (Progress > 0.92f)
                DrawBurst(End, 48.0f, WithAlpha(BeamColor, 0.28f * Fade), Pulse);
            break;
        }
        case ENSVisualEffectType::MeleeSlash:
        {
            const FLinearColor BaseColor = Effect.Tint.Equals(FLinearColor::White)
                ? FLinearColor(1.0f, 0.92f, 0.62f) : Effect.Tint;
            const float Swing = FMath::Clamp(Progress * 1.38f, 0.0f, 1.0f);
            const float SwingEase = FMath::InterpEaseOut(0.0f, 1.0f, Swing, 2.0f);
            const FVector2D SlashStart = FMath::Lerp(Start, End, 0.43f) - Perp *
                (26.0f - 10.0f * SwingEase);
            const FVector2D SlashEnd = End + Perp * (23.0f - 10.0f * SwingEase);
            const FVector2D AnimatedEnd = FMath::Lerp(SlashStart, SlashEnd, SwingEase);
            DrawLine(SlashStart, AnimatedEnd, WithAlpha(BaseColor, 0.26f * Fade),
                Effect.LineWidth * 2.35f);
            DrawLine(SlashStart, AnimatedEnd, WithAlpha(BaseColor, Fade), Effect.LineWidth);
            DrawLine(SlashStart + Perp * 5.0f, AnimatedEnd + Perp * 5.0f,
                WithAlpha(FLinearColor::White, 0.56f * Fade), FMath::Max(1.8f, Effect.LineWidth * 0.32f));
            if (Effect.EffectId == TEXT("bastet_multi_slash"))
                DrawLine(FMath::Lerp(Start, End, 0.38f) + Perp * (21.0f - 8.0f * SwingEase),
                    End - Perp * (24.0f - 9.0f * SwingEase),
                    WithAlpha(FLinearColor(1.0f, 0.46f, 0.68f), 0.80f * Fade),
                    Effect.LineWidth * 0.70f);
            if (Swing > 0.26f)
                DrawImpactStar(End, BaseColor, (Swing - 0.26f) / 0.74f,
                    0.72f * Effect.Intensity, Effect.bCritical, bCrowdedCombat ? 3 : 4);
            break;
        }
        case ENSVisualEffectType::Sand:
            DrawBurst(End, 94.0f * Effect.Intensity,
                FLinearColor(0.86f, 0.61f, 0.20f, 0.15f * Fade), Pulse);
            DrawBurst(End, 52.0f * Effect.Intensity,
                FLinearColor(1.0f, 0.79f, 0.34f, 0.12f * Fade), 0.82f + Pulse * 0.25f);
            for (int32 Arm = 0; Arm < 5; ++Arm)
            {
                const float Angle = Progress * 4.0f + Arm * PI * 0.4f;
                const FVector2D A = End + FVector2D(FMath::Cos(Angle), FMath::Sin(Angle)) * 18.0f;
                const FVector2D B = End + FVector2D(FMath::Cos(Angle + 0.88f), FMath::Sin(Angle + 0.88f)) * 44.0f;
                DrawLine(A, B, FLinearColor(0.96f, 0.73f, 0.30f, 0.68f * Fade), 3.0f);
            }
            break;
        case ENSVisualEffectType::PillarWave:
        case ENSVisualEffectType::Area:
        {
            const FLinearColor DefaultColor(0.96f, 0.70f, 0.22f);
            const FLinearColor BaseColor = Effect.Tint.Equals(FLinearColor::White) ? DefaultColor : Effect.Tint;
            const FLinearColor Color = WithAlpha(BaseColor, 0.20f * Fade);
            const float Radius = (Effect.Type == ENSVisualEffectType::PillarWave
                ? 132.0f * Progress : 94.0f * Effect.Intensity);
            DrawBurst(End, Radius, Color, Pulse);
            if (Effect.Type == ENSVisualEffectType::PillarWave ||
                Effect.Type == ENSVisualEffectType::Area)
            {
                const float RingRadius = FMath::Max(14.0f, Radius * (0.46f + Progress * 0.30f));
                DrawReticle(End, RingRadius, BaseColor,
                    0.50f * Fade, Progress * PI * 0.25f);
            }
            break;
        }
        case ENSVisualEffectType::Heal:
        {
            const FLinearColor HealColor = Effect.Tint.Equals(FLinearColor::White)
                ? FLinearColor(0.30f, 1.0f, 0.54f) : Effect.Tint;
            DrawBurst(End, 42.0f, WithAlpha(HealColor, 0.26f * Fade), Pulse);
            DrawReticle(End, 16.0f + Progress * 20.0f, HealColor,
                0.54f * Fade, -Progress * PI * 0.30f);
            DrawLabel(End, TEXT("+"), WithAlpha(HealColor, Fade));
            break;
        }
        case ENSVisualEffectType::Shield:
        {
            const FLinearColor ShieldColor = Effect.Tint.Equals(FLinearColor::White)
                ? FLinearColor(0.26f, 0.86f, 1.0f) : Effect.Tint;
            DrawBurst(End, 52.0f, WithAlpha(ShieldColor, 0.24f * Fade), Pulse);
            DrawReticle(End, 23.0f + Progress * 15.0f, ShieldColor,
                0.70f * Fade, Progress * PI * 0.25f);
            break;
        }
        case ENSVisualEffectType::Steam:
        {
            const FLinearColor SteamColor = Effect.Tint.Equals(FLinearColor::White)
                ? FLinearColor(0.72f, 0.78f, 0.80f) : Effect.Tint;
            for (int32 Puff = 0; Puff < 3; ++Puff)
            {
                const FVector2D Offset((Puff - 1) * 14.0f,
                    -Progress * (28.0f + Puff * 8.0f));
                DrawBurst(End + Offset, 20.0f + Puff * 6.0f,
                    WithAlpha(SteamColor, 0.18f * Fade), 0.8f + Progress);
            }
            break;
        }
        case ENSVisualEffectType::Buff:
        {
            const FLinearColor BuffColor = Effect.Tint.Equals(FLinearColor::White)
                ? FLinearColor(1.0f, 0.86f, 0.30f) : Effect.Tint;
            DrawBurst(End, 48.0f, WithAlpha(BuffColor, 0.20f * Fade), Pulse);
            DrawReticle(End, 18.0f + Progress * 18.0f, BuffColor,
                0.44f * Fade, Progress * PI * 0.20f);
            DrawLabel(End, TEXT("▲"), WithAlpha(BuffColor, Fade));
            break;
        }
        case ENSVisualEffectType::Critical:
        {
            const FLinearColor CriticalColor = Effect.Tint.Equals(FLinearColor::White)
                ? FLinearColor(1.0f, 0.30f, 0.04f) : Effect.Tint;
            DrawImpactStar(End, CriticalColor, Progress, 1.18f * Effect.Intensity, true,
                bCrowdedCombat ? 5 : 8);
            DrawLabel(End - FVector2D(0.0f, 12.0f * (1.0f - Progress)), TEXT("CRIT!"),
                FLinearColor(1.0f, 0.82f, 0.18f, Fade));
            break;
        }
        case ENSVisualEffectType::Death:
        {
            const FLinearColor AshColor = Effect.Tint.Equals(FLinearColor::White)
                ? FLinearColor(0.42f, 0.12f, 0.12f) : Effect.Tint;
            DrawBurst(End, 62.0f, WithAlpha(AshColor, 0.28f * Fade), 0.82f + Progress);
            for (int32 Shard = 0; Shard < (bCrowdedCombat ? 4 : 6); ++Shard)
            {
                const float Angle = Shard * (PI * 2.0f / 6.0f) + Effect.Seed * 0.007f;
                const FVector2D Direction(FMath::Cos(Angle), FMath::Sin(Angle));
                const FVector2D StartShard = End + Direction * (8.0f + Progress * 12.0f) -
                    FVector2D(0.0f, Progress * 20.0f);
                const FVector2D EndShard = StartShard + Direction * (10.0f + Progress * 16.0f) -
                    FVector2D(0.0f, 8.0f + Progress * 14.0f);
                DrawLine(StartShard, EndShard, WithAlpha(AshColor, 0.74f * Fade), 3.0f);
                if (Shard % 2 == 0)
                    DrawBurst(EndShard, 8.0f, WithAlpha(FLinearColor(0.72f, 0.20f, 0.10f),
                        0.42f * Fade));
            }
            break;
        }
        case ENSVisualEffectType::Impact:
        {
            const FLinearColor BaseColor = Effect.Tint.Equals(FLinearColor::White)
                ? FLinearColor(1.0f, 0.38f, 0.14f) : Effect.Tint;
            const bool bHeavyImpact = Effect.bCritical || Effect.EffectId == TEXT("critical_impact") ||
                Effect.Intensity >= 1.55f;
            DrawImpactStar(End, BaseColor, Progress, Effect.Intensity, bHeavyImpact,
                bCrowdedCombat ? 3 : (bHeavyImpact ? 7 : 5));
            DrawLine(End - Perp * (11.0f + Progress * 6.0f), End + Perp * (11.0f + Progress * 6.0f),
                WithAlpha(FLinearColor::White, 0.88f * Fade),
                FMath::Max(2.0f, Effect.LineWidth * 0.46f));
            break;
        }
        default:
            DrawImpactStar(End, FLinearColor(1.0f, 0.38f, 0.14f), Progress,
                Effect.Intensity, false, bCrowdedCombat ? 3 : 4);
            break;
        }
    }
}

void UNSBoardHUDWidget::RefreshSpriteArtifactDebug(const FNSBoardScreenLayout& Layout,
    ANSBoardPlayerController* Controller)
{
    if (!SpriteArtifactDebugPanel || !SpriteArtifactDebugText || !Controller ||
        !Controller->IsSpriteArtifactDebugEnabled())
    {
        if (SpriteArtifactDebugPanel) SpriteArtifactDebugPanel->SetVisibility(ESlateVisibility::Collapsed);
        return;
    }
    FString Entity = TEXT("Nenhuma entidade selecionada - clique em uma unidade");
    if (const ANSBoardUnit* Unit = Controller->GetSelectedUnit())
        if (const UNSBoardUnitVisualComponent* Visual = Unit->GetVisualComponent())
            Entity = Visual->BuildSpriteArtifactDiagnostic();
    const FString Text = FString::Printf(
        TEXT("SPRITE ARTIFACT DEBUG\n%s\nF1 Corpo=%s | F2 Sombra=%s (embutida) | F3 Arma=%s (embutida)\nF4 Projeteis=%s | F5 Efeitos=%s | F6 Barras=%s | F7 Icones=%s\nBounds/Pivot: recorte acima | Origens de efeitos: coordenadas Start/End no log"),
        *Entity,
        Controller->DebugShowsBody() ? TEXT("ON") : TEXT("OFF"),
        Controller->DebugShowsEmbeddedShadow() ? TEXT("ON") : TEXT("OFF"),
        Controller->DebugShowsEmbeddedWeapon() ? TEXT("ON") : TEXT("OFF"),
        Controller->DebugShowsProjectiles() ? TEXT("ON") : TEXT("OFF"),
        Controller->DebugShowsEffects() ? TEXT("ON") : TEXT("OFF"),
        Controller->DebugShowsBars() ? TEXT("ON") : TEXT("OFF"),
        Controller->DebugShowsIcons() ? TEXT("ON") : TEXT("OFF"));
    SpriteArtifactDebugText->SetText(FText::FromString(Text));
    NSBoardUMG::Place(SpriteArtifactDebugPanel,
        FVector2D(Layout.ArenaBox.Min.X + 18.0f, Layout.ArenaBox.Min.Y + 42.0f),
        FVector2D(Layout.ArenaBox.GetSize().X * 0.54f, 126.0f));
    SpriteArtifactDebugPanel->SetVisibility(ESlateVisibility::HitTestInvisible);
}

void UNSBoardHUDWidget::RefreshWorldPresentations(const FNSBoardScreenLayout& Layout)
{
    const ANSBoardPlayerController* LocalController = Cast<ANSBoardPlayerController>(GetOwningPlayer());
    ANSBoardGameMode* Mode = GetWorld() ? GetWorld()->GetAuthGameMode<ANSBoardGameMode>() : nullptr;
    if (!Mode || !GameLayer) return;

    const UNSVisualRepresentationSubsystem* Representation = GetWorld()
        ? GetWorld()->GetSubsystem<UNSVisualRepresentationSubsystem>() : nullptr;
    if (Representation && Representation->GetEffectiveRepresentationMode() !=
        ENSVisualRepresentationMode::Legacy2D)
    {
        for (auto& Entry : UnitPresentations)
            if (Entry.Value) Entry.Value->RemoveFromParent();
        UnitPresentations.Reset();
        return;
    }

    TArray<ANSBoardUnit*> Units;
    if (Mode->GetPresentedCombatCoordinator()) Mode->GetPresentedCombatCoordinator()->GetUnits(Units);
    TSet<TWeakObjectPtr<ANSBoardUnit>> CurrentUnits;
    for (ANSBoardUnit* Unit : Units)
    {
        // O coordenador pode expor um Actor pendente de destruiÃ§Ã£o por um frame.
        // Nunca o transforme em TWeakObjectPtr nem acesse seu visual nesse intervalo.
        if (!IsValid(Unit) || !IsValid(Unit->GetVisualComponent())) continue;
        CurrentUnits.Add(Unit);
        UNSUnitVisualWidget* Widget = UnitPresentations.FindRef(Unit);
        if (!Widget)
        {
            Widget = Unit->GetVisualComponent()->TakePresentationWidget();
            if (!Widget) continue;
            UCanvasPanelSlot* CanvasSlot = GameLayer->AddChildToCanvas(Widget);
            CanvasSlot->SetZOrder(12);
            UnitPresentations.Add(Unit, Widget);
        }
        const int32 Row = FMath::RoundToInt(Unit->GetVisualRow());
        const int32 Column = FMath::RoundToInt(Unit->GetVisualColumn());
        const FVector2D Center = ResolveBoardScreenPosition(Layout,
            FVector2D(Unit->GetVisualColumn(), Unit->GetVisualRow()));
        float Width = Layout.CellSize.X *
            (Unit->GetUnitKind() == ENSBoardUnitKind::Soldier ? 0.64f : 1.02f);
        float Height = Layout.CellSize.Y *
            (Unit->GetUnitKind() == ENSBoardUnitKind::Soldier ? 1.02f : 1.42f);
        if (Layout.bFullscreenArenaOverlay)
        {
            const FBox2D Cell = ResolveBoardCellBox(Layout, Row, Column);
            const float ProjectedCellWidth = FMath::Max(54.0f, Cell.GetSize().X);
            Width = ProjectedCellWidth *
                (Unit->GetUnitKind() == ENSBoardUnitKind::Soldier ? 0.58f : 0.84f);
            Height = Width *
                (Unit->GetUnitKind() == ENSBoardUnitKind::Soldier ? 1.28f : 1.46f);
            if (UCanvasPanelSlot* CanvasSlot = Cast<UCanvasPanelSlot>(Widget->Slot))
                CanvasSlot->SetZOrder(12 + FMath::Clamp(Row, 0, NSBoardGrid::Rows - 1));
        }
        const float VisualFootPivot = Layout.bFullscreenArenaOverlay ? 0.78f : 0.72f;
        NSBoardUMG::Place(Widget, Center - FVector2D(Width * 0.5f, Height * VisualFootPivot),
            FVector2D(Width, Height));
        Widget->SetSelected(LocalController && LocalController->GetSelectedUnit() == Unit);
    }
    for (auto It = UnitPresentations.CreateIterator(); It; ++It)
    {
        if (!It.Key().IsValid() || !CurrentUnits.Contains(It.Key()))
        {
            if (It.Value()) It.Value()->RemoveFromParent();
            It.RemoveCurrent();
        }
    }

}

void UNSBoardHUDWidget::RefreshDeckSelection(const FNSBoardScreenLayout& Layout,
    ANSBoardPlayerController* Controller)
{
    NSBoardUMG::Place(DeckSelectionTitle, FVector2D(0.0f, Layout.ViewHeight * 0.045f),
        FVector2D(Layout.ViewWidth, Layout.ViewHeight * 0.065f));
    NSBoardUMG::Place(DeckSelectionSubtitle, FVector2D(0.0f, Layout.ViewHeight * 0.105f),
        FVector2D(Layout.ViewWidth, Layout.ViewHeight * 0.05f));
    float MouseX = -1.0f;
    float MouseY = -1.0f;
    Controller->GetMousePosition(MouseX, MouseY);
    const FVector2D Mouse(MouseX, MouseY);
    const FVector2D VisualMouse = Mouse / CurrentViewportScale;
    UNSCardCatalogSubsystem* CardCatalog = GetGameInstance()
        ? GetGameInstance()->GetSubsystem<UNSCardCatalogSubsystem>() : nullptr;
    UNSVisualCatalogSubsystem* Catalog = GetGameInstance()
        ? GetGameInstance()->GetSubsystem<UNSVisualCatalogSubsystem>() : nullptr;
    TArray<ENSDeckTheme> Themes;
    if (CardCatalog) CardCatalog->GetAvailableDeckThemes(Themes);
    const TArray<FBox2D> OptionBoxes = Layout.GetDeckOptionBoxes(Themes.Num());
    EnsureDeckOptionWidgets(Themes.Num());

    for (int32 Index = 0; Index < DeckOptions.Num(); ++Index)
    {
        UNSDeckOptionWidget* Option = DeckOptions[Index];
        if (!Option) continue;
        if (!Themes.IsValidIndex(Index) || !OptionBoxes.IsValidIndex(Index) || !CardCatalog)
        {
            Option->SetVisibility(ESlateVisibility::Collapsed);
            continue;
        }
        const ENSDeckTheme Theme = Themes[Index];
        const FNSDeckDefinition* Deck = CardCatalog->FindDeck(Theme);
        if (!Deck)
        {
            Option->SetVisibility(ESlateVisibility::Collapsed);
            continue;
        }
        TArray<const FNSCardDefinition*> Cards;
        CardCatalog->GetCardsForDeck(Theme, Cards, true);
        NSBoardUMG::Place(Option, OptionBoxes[Index]);
        const FLinearColor Accent = Catalog
            ? Catalog->GetBaseVisual(Theme).Accent : FLinearColor(0.66f, 0.76f, 0.78f);
        Option->Configure(*Deck, Cards, Catalog ? Catalog->GetArenaTexture(Theme) : nullptr,
            Accent, OptionBoxes[Index].IsInside(VisualMouse));
        Option->SetVisibility(ESlateVisibility::HitTestInvisible);
    }
}

void UNSBoardHUDWidget::RefreshTopBar(const FNSBoardScreenLayout& Layout,
    ANSBoardPlayerController* Controller, const ANSMatchGameState* MatchState)
{
    NSBoardUMG::Place(TopBar, Layout.StatusBox);
    const FVector2D Min = Layout.StatusBox.Min;
    const FVector2D Size = Layout.StatusBox.GetSize();
    const float BlockPadding = 5.0f * Layout.PixelScale;
    const float Gap = 4.0f * Layout.PixelScale;
    const float InnerWidth = FMath::Max(1.0f, Size.X - BlockPadding * 2.0f - Gap * 3.0f);
    const float RoundWidth = InnerWidth * 0.19f;
    const float PhaseWidth = InnerWidth * 0.27f;
    const float EconomyWidth = InnerWidth * 0.22f;
    const float OpponentWidth = InnerWidth - RoundWidth - PhaseWidth - EconomyWidth;
    const float BlockHeight = FMath::Max(1.0f, Size.Y - BlockPadding * 2.0f);
    const FVector2D RoundMin = Min + FVector2D(BlockPadding, BlockPadding);
    const FVector2D PhaseMin = RoundMin + FVector2D(RoundWidth + Gap, 0.0f);
    const FVector2D EconomyMin = PhaseMin + FVector2D(PhaseWidth + Gap, 0.0f);
    const FVector2D OpponentMin = EconomyMin + FVector2D(EconomyWidth + Gap, 0.0f);
    NSBoardUMG::Place(RoundStatusBlock, RoundMin, FVector2D(RoundWidth, BlockHeight));
    NSBoardUMG::Place(PhaseStatusBlock, PhaseMin, FVector2D(PhaseWidth, BlockHeight));
    NSBoardUMG::Place(EconomyStatusBlock, EconomyMin, FVector2D(EconomyWidth, BlockHeight));
    NSBoardUMG::Place(OpponentStatusBlock, OpponentMin, FVector2D(OpponentWidth, BlockHeight));
    const FVector2D TextInset(4.0f * Layout.PixelScale, 1.0f * Layout.PixelScale);
    NSBoardUMG::Place(RoundText, RoundMin + TextInset,
        FVector2D(RoundWidth, BlockHeight) - TextInset * 2.0f);
    NSBoardUMG::Place(PhaseTimerText, PhaseMin + TextInset,
        FVector2D(PhaseWidth, BlockHeight) - TextInset * 2.0f);
    NSBoardUMG::Place(EconomyText, EconomyMin + TextInset,
        FVector2D(EconomyWidth, BlockHeight) - TextInset * 2.0f);
    NSBoardUMG::Place(OpponentText, OpponentMin + TextInset,
        FVector2D(OpponentWidth, BlockHeight) - TextInset * 2.0f);

    const int32 Alive = MatchState ? MatchState->CountAlivePlayers() : 8;
    const int32 Round = MatchState ? MatchState->GetRoundNumber() : 1;
    RoundText->SetFont(FSlateFontInfo(FCoreStyle::GetDefaultFont(),
        FMath::RoundToInt(11.0f * Layout.PixelScale)));
    PhaseTimerText->SetFont(FSlateFontInfo(FCoreStyle::GetDefaultFont(),
        FMath::RoundToInt(13.0f * Layout.PixelScale)));
    EconomyText->SetFont(FSlateFontInfo(FCoreStyle::GetDefaultFont(),
        FMath::RoundToInt(11.0f * Layout.PixelScale)));
    OpponentText->SetFont(FSlateFontInfo(FCoreStyle::GetDefaultFont(),
        FMath::RoundToInt(10.0f * Layout.PixelScale)));
    RoundText->SetText(FText::FromString(FString::Printf(TEXT("RODADA %02d\n%d EM JOGO"), Round, Alive)));
    PhaseTimerText->SetText(FText::FromString(FString::Printf(TEXT("%s\n%02ds"),
        *PhaseText(MatchState).ToString(), MatchState
            ? FMath::CeilToInt(MatchState->GetRemainingPhaseTime()) : 0)));
    const ANSBoardPlayerState* PlayerState = Controller->GetPlayerState<ANSBoardPlayerState>();
    int32 LocalHealth = 100;
    if (MatchState)
        for (const FNSMatchPlayerData& Player : MatchState->GetMatchPlayers())
            if (Player.bLocalPlayer) { LocalHealth = Player.Health; break; }
    EconomyText->SetText(FText::FromString(FString::Printf(TEXT("%d OURO\n%d VIDA"),
        PlayerState ? PlayerState->GetGold() : 0, LocalHealth)));
    FString Rival = TEXT("PRÓXIMO ADVERSÁRIO");
    FString RivalName = TEXT("OCULTO");
    if (MatchState && MatchState->IsCurrentOpponentRevealed())
    {
        if (MatchState->IsCurrentOpponentGhost()) RivalName = TEXT("CÓPIA DE COMBATE");
        else if (MatchState->GetMatchPlayers().IsValidIndex(MatchState->GetCurrentOpponentIndex()))
            RivalName = TEXT("VS ") + MatchState->GetMatchPlayers()[MatchState->GetCurrentOpponentIndex()].DisplayName.ToString();
    }
    OpponentText->SetText(FText::FromString(Rival + TEXT("\n") + RivalName));

    const ENSMatchPhase Phase = MatchState ? MatchState->GetMatchPhase() : ENSMatchPhase::Preparation;
    const FLinearColor PhaseColor = Phase == ENSMatchPhase::Combat
        ? FLinearColor(0.34f, 0.12f, 0.08f, 0.96f)
        : (Phase == ENSMatchPhase::Resolution ? FLinearColor(0.28f, 0.22f, 0.07f, 0.96f)
            : (Phase == ENSMatchPhase::WarCouncil ? FLinearColor(0.13f, 0.10f, 0.20f, 0.98f)
                : FLinearColor(0.06f, 0.20f, 0.18f, 0.96f)));
    PhaseStatusBlock->SetBrush(FSlateRoundedBoxBrush(PhaseColor, 5.0f,
        FLinearColor(0.70f, 0.74f, 0.68f, 0.58f), 1.0f));
    PhaseTimerText->SetColorAndOpacity(FSlateColor(Phase == ENSMatchPhase::Combat
        ? FLinearColor(1.0f, 0.72f, 0.48f) : FLinearColor(0.95f, 0.89f, 0.60f)));
}

void UNSBoardHUDWidget::RefreshStandings(const FNSBoardScreenLayout& Layout,
    const ANSMatchGameState* MatchState)
{
    const ANSBoardGameMode* Mode = GetWorld()
        ? GetWorld()->GetAuthGameMode<ANSBoardGameMode>() : nullptr;
    NSBoardUMG::Place(StandingsPanel, Layout.StandingsBox);
    const float Inset = 4.0f * Layout.PixelScale;
    const float Header = 30.0f * Layout.PixelScale;
    NSBoardUMG::Place(StandingsTitle, Layout.StandingsBox.Min + FVector2D(Inset, 2.0f * Layout.PixelScale),
        FVector2D(Layout.StandingsBox.GetSize().X - Inset * 2.0f, Header - 2.0f * Layout.PixelScale));
    const int32 Alive = MatchState ? MatchState->CountAlivePlayers() : 8;
    StandingsTitle->SetText(FText::FromString(FString::Printf(TEXT("REDE  |  %d EM JOGO"), Alive)));
    StandingsTitle->SetFont(FSlateFontInfo(FCoreStyle::GetDefaultFont(),
        FMath::RoundToInt(9.0f * Layout.PixelScale)));
    const float RowHeight = (Layout.StandingsBox.GetSize().Y - Header -
        Inset * 2.0f) / 8.0f;
    for (int32 Index = 0; Index < 8; ++Index)
    {
        const FVector2D RowMin(Layout.StandingsBox.Min.X + Inset,
            Layout.StandingsBox.Min.Y + Header + Index * RowHeight);
        const FVector2D RowSize(Layout.StandingsBox.GetSize().X - Inset * 2.0f,
            RowHeight - 2.0f * Layout.PixelScale);
        NSBoardUMG::Place(StandingRows[Index], RowMin, RowSize);
        const float SigilSize = FMath::Clamp(RowSize.Y * 0.66f,
            23.0f * Layout.PixelScale, 38.0f * Layout.PixelScale);
        const FVector2D SigilMin = RowMin + FVector2D(3.0f * Layout.PixelScale,
            FMath::Max(1.0f, (RowSize.Y - SigilSize) * 0.34f));
        const float TextX = SigilMin.X + SigilSize + 5.0f * Layout.PixelScale;
        const float ContentWidth = FMath::Max(1.0f, RowMin.X + RowSize.X - TextX -
            3.0f * Layout.PixelScale);
        const float ValueWidth = FMath::Min(34.0f * Layout.PixelScale, ContentWidth * 0.30f);
        NSBoardUMG::Place(StandingSigils[Index], SigilMin, FVector2D(SigilSize, SigilSize));
        NSBoardUMG::Place(StandingSigilLabels[Index], SigilMin, FVector2D(SigilSize, SigilSize));
        NSBoardUMG::Place(StandingNames[Index], FVector2D(TextX, RowMin.Y + 3.0f * Layout.PixelScale),
            FVector2D(FMath::Max(1.0f, ContentWidth - ValueWidth), RowSize.Y * 0.34f));
        NSBoardUMG::Place(StandingHealthValues[Index],
            FVector2D(TextX + ContentWidth - ValueWidth, RowMin.Y + 3.0f * Layout.PixelScale),
            FVector2D(ValueWidth, RowSize.Y * 0.34f));
        NSBoardUMG::Place(StandingStates[Index],
            FVector2D(TextX, RowMin.Y + RowSize.Y * 0.40f),
            FVector2D(ContentWidth, RowSize.Y * 0.22f));
        NSBoardUMG::Place(StandingHealth[Index],
            FVector2D(TextX, RowMin.Y + RowSize.Y * 0.76f),
            FVector2D(ContentWidth, FMath::Max(4.0f * Layout.PixelScale, RowSize.Y * 0.12f)));
        StandingSigilLabels[Index]->SetFont(FSlateFontInfo(FCoreStyle::GetDefaultFont(),
            FMath::RoundToInt(9.0f * Layout.PixelScale)));
        StandingNames[Index]->SetFont(FSlateFontInfo(FCoreStyle::GetDefaultFont(),
            FMath::RoundToInt(9.0f * Layout.PixelScale)));
        StandingHealthValues[Index]->SetFont(FSlateFontInfo(FCoreStyle::GetDefaultFont(),
            FMath::RoundToInt(10.0f * Layout.PixelScale)));
        StandingStates[Index]->SetFont(FSlateFontInfo(FCoreStyle::GetDefaultFont(),
            FMath::RoundToInt(8.0f * Layout.PixelScale)));
        if (!MatchState || !MatchState->GetMatchPlayers().IsValidIndex(Index)) continue;
        const FNSMatchPlayerData& Player = MatchState->GetMatchPlayers()[Index];
        const bool bOpponent = MatchState->IsCurrentOpponentRevealed() &&
            !MatchState->IsCurrentOpponentGhost() &&
            Player.PlayerIndex == MatchState->GetCurrentOpponentIndex();
        FString StandingLabel = Player.bLocalPlayer ? TEXT("VOCE")
            : FString::Printf(TEXT("JOGADOR %d"), Player.PlayerIndex + 1);
        FString StateLabel;
        if (Mode && Mode->IsScoutingBoard())
        {
            if (Player.bLocalPlayer) StateLabel = TEXT("VOLTAR PARA MINHA ARENA");
            else if (Player.PlayerIndex == Mode->GetScoutedPlayerIndex())
                StateLabel = TEXT("FOCO");
        }
        if (bOpponent)
            StateLabel = TEXT("DUELO");
        else if (Player.bLocalPlayer && StateLabel.IsEmpty())
            StateLabel = TEXT("CASA");
        if (Player.bEliminated) StateLabel = TEXT("FORA");
        else if (StateLabel.IsEmpty()) StateLabel = TEXT("AGUARDA");
        StandingNames[Index]->SetText(FText::FromString(StandingLabel));
        StandingSigilLabels[Index]->SetText(FText::FromString(
            Player.bLocalPlayer ? TEXT("EU") : FString::FromInt(Player.PlayerIndex + 1)));
        StandingHealthValues[Index]->SetText(FText::FromString(FString::FromInt(Player.Health)));
        StandingStates[Index]->SetText(FText::FromString(StateLabel));
        StandingHealth[Index]->SetPercent(FMath::Clamp(Player.Health / 100.0f, 0.0f, 1.0f));
        StandingHealth[Index]->SetFillColorAndOpacity(Player.Health > 60
            ? FLinearColor(0.20f, 0.76f, 0.30f)
            : (Player.Health > 30 ? FLinearColor(0.94f, 0.62f, 0.12f)
                : FLinearColor(0.90f, 0.16f, 0.12f)));
        FLinearColor RowColor(0.05f, 0.065f, 0.075f, 0.92f);
        if (Player.bLocalPlayer) RowColor = FLinearColor(0.18f, 0.14f, 0.045f, 0.96f);
        if (bOpponent)
            RowColor = FLinearColor(0.22f, 0.065f, 0.045f, 0.96f);
        if (Player.bEliminated) RowColor = FLinearColor(0.025f, 0.028f, 0.032f, 0.88f);
        StandingRows[Index]->SetBrushColor(RowColor);
        const FLinearColor SigilColor = Player.bEliminated
            ? FLinearColor(0.13f, 0.14f, 0.15f) : FLinearColor(Player.PortraitColor);
        StandingSigils[Index]->SetBrush(FSlateRoundedBoxBrush(SigilColor, SigilSize * 0.5f));
        StandingSigilLabels[Index]->SetColorAndOpacity(FSlateColor(Player.bEliminated
            ? FLinearColor(0.42f, 0.43f, 0.43f) : FLinearColor(0.04f, 0.05f, 0.06f)));
        StandingStates[Index]->SetColorAndOpacity(FSlateColor(bOpponent ? FLinearColor(0.98f, 0.52f, 0.30f)
            : (Player.bLocalPlayer ? FLinearColor(0.94f, 0.77f, 0.25f)
                : FLinearColor(0.55f, 0.65f, 0.65f))));
        StandingNames[Index]->SetRenderOpacity(Player.bEliminated ? 0.35f : 1.0f);
        StandingHealthValues[Index]->SetRenderOpacity(Player.bEliminated ? 0.35f : 1.0f);
        StandingStates[Index]->SetRenderOpacity(Player.bEliminated ? 0.35f : 1.0f);
    }
}

void UNSBoardHUDWidget::RefreshHand(const FNSBoardScreenLayout& Layout,
    ANSBoardPlayerController* Controller)
{
    if (OfferRefreshButton)
        OfferRefreshButton->SetVisibility(ESlateVisibility::Collapsed);
    NSBoardUMG::Place(HandPanel, Layout.HandBox);
    HandPanel->SetBrush(FSlateRoundedBoxBrush(
        Layout.bFullscreenArenaOverlay
            ? FLinearColor(0.020f, 0.032f, 0.040f, 0.86f)
            : FLinearColor(0.020f, 0.032f, 0.040f, 0.985f),
        8.0f, FLinearColor(0.16f, 0.31f, 0.34f, 0.95f), 1.2f));
    UNSDeckComponent* Deck = Controller->GetDeckComponent();
    const ANSBoardPlayerState* State = Controller->GetPlayerState<ANSBoardPlayerState>();
    ANSBoardGameMode* Mode = GetWorld() ? GetWorld()->GetAuthGameMode<ANSBoardGameMode>() : nullptr;
    const ANSMatchGameState* HandMatchState = GetWorld()
        ? GetWorld()->GetGameState<ANSMatchGameState>() : nullptr;
    if (!HandMatchState || HandMatchState->GetMatchPhase() != ENSMatchPhase::Preparation)
        OfferRefreshStatusMessage.Empty();
    const ENSDeckTheme Theme = Controller->GetSelectedDeckTheme();
    const TArray<FNSCardInstance>& Hand = Deck->GetHand();
    const bool bScouting = Mode && Mode->IsScoutingBoard();
    const FVector2D HandHeaderMin = Layout.HandBox.Min + FVector2D(10.0f * Layout.PixelScale,
        4.0f * Layout.PixelScale);
    const FVector2D HandHeaderSize(Layout.HandBox.GetSize().X * 0.70f,
        34.0f * Layout.PixelScale);
    HandHeader->SetAutoWrapText(true);
    HandHeader->SetJustification(ETextJustify::Left);
    HandHeader->SetFont(FSlateFontInfo(FCoreStyle::GetDefaultFont(),
        FMath::RoundToInt(10.0f * Layout.PixelScale)));
    if (bScouting)
    {
        HandHeader->SetText(FText::FromString(FString::Printf(
            TEXT("OBSERVANDO JOGADOR %d - SOMENTE LEITURA\nVOLTAR PARA MINHA ARENA: CLIQUE EM VOCÊ"),
            Mode->GetScoutedPlayerIndex() + 1)));
        NSBoardUMG::Place(HandHeader, HandHeaderMin,
            FVector2D(Layout.HandBox.GetSize().X - 20.0f * Layout.PixelScale,
                34.0f * Layout.PixelScale));
        for (UNSCardWidget* CardWidget : CardWidgets)
            if (CardWidget) CardWidget->SetVisibility(ESlateVisibility::Collapsed);
        DeckPile->SetVisibility(ESlateVisibility::Collapsed);
        return;
    }
    for (UNSCardWidget* CardWidget : CardWidgets)
        if (CardWidget) CardWidget->SetVisibility(ESlateVisibility::HitTestInvisible);
    DeckPile->SetVisibility(ESlateVisibility::Collapsed);
    const int32 Warriors = Mode && Mode->GetBoardState()
        ? Mode->GetBoardState()->CountUnits(ENSBoardUnitTeam::Player, ENSBoardUnitKind::Warrior) : 0;
    FString Phase6D2VisualStage;
    const bool bPhase6D2VisualAudit = FParse::Value(FCommandLine::Get(),
        TEXT("Phase6D2VisualStage="), Phase6D2VisualStage) &&
        !Phase6D2VisualStage.IsEmpty();
    if (bPhase6D2VisualAudit)
    {
        HandHeader->SetText(FText::FromString(FString::Printf(
            TEXT("AUDITORIA FASE 6D-2  |  CENA: %s\nENTIDADES DE EVIDENCIA NAO ALTERAM O LIMITE 4/4 DA PARTIDA"),
            *Phase6D2VisualStage)));
    }
    else
    {
        HandHeader->SetText(FText::FromString(FString::Printf(
            TEXT("MAO %d/5  |  %d OURO  |  GUERREIROS %d/4\nARRASTE PARA JOGAR  |  BOTAO DIREITO: VENDER"),
            Hand.Num(), State ? State->GetGold() : 0, Warriors)));
    }
    const FName FocusId = Deck->GetRecruitmentFocusState().FocusCardId;
    if (!bPhase6D2VisualAudit && !FocusId.IsNone())
        if (const FNSCardDefinition* Focus = Deck->GetCardDefinition(FocusId))
            HandHeader->SetText(FText::FromString(FString::Printf(
                TEXT("MAO %d/5  |  %d OURO  |  GUERREIROS %d/4\nFOCO: %s +40%%  |  BOTAO DIREITO: VENDER"),
                Hand.Num(), State ? State->GetGold() : 0, Warriors,
                *Focus->DisplayName)));
    if (Mode && !Mode->CanLocalParticipantAct())
    {
        const ANSMatchGameState* MatchState = GetWorld()->GetGameState<ANSMatchGameState>();
        HandHeader->SetText(FText::FromString(MatchState && MatchState->GetMatchPhase() == ENSMatchPhase::MatchEnded
            ? TEXT("PARTIDA ENCERRADA\nNÃO HAVERÁ NOVA RODADA")
            : MatchState && !MatchState->IsPlayerAlive(0)
                ? TEXT("PARTICIPANTE ELIMINADO\nAÇÕES DE GAMEPLAY BLOQUEADAS")
                : TEXT("MÃO EM SOMENTE LEITURA\nAGUARDE A PRÓXIMA PREPARAÇÃO")));
    }
    if (Mode && Mode->CanLocalParticipantAct())
    {
        const int32 PendingCards = Mode->GetLocalPendingCouncilCardCount();
        if (!OfferRefreshStatusMessage.IsEmpty() || PendingCards > 0)
        {
            const FString Current = HandHeader->GetText().ToString();
            const int32 LineBreak = Current.Find(TEXT("\n"));
            const FString FirstLine = LineBreak == INDEX_NONE
                ? Current : Current.Left(LineBreak);
            const FString Status = !OfferRefreshStatusMessage.IsEmpty()
                ? OfferRefreshStatusMessage
                : FString::Printf(TEXT("CONSELHO: %d GUERREIRO%s RESERVADO%s | LIBERE UMA VAGA"),
                    PendingCards, PendingCards == 1 ? TEXT("") : TEXT("S"),
                    PendingCards == 1 ? TEXT("") : TEXT("S"));
            HandHeader->SetText(FText::FromString(FirstLine + TEXT("\n") + Status));
        }

        const int32 FreeRefreshes = Mode->GetLocalFreeOfferRefreshes();
        if (OfferRefreshButton && OfferRefreshText && FreeRefreshes > 0)
        {
            const float ButtonWidth = FMath::Clamp(
                Layout.HandBox.GetSize().X * 0.23f,
                128.0f * Layout.PixelScale, 220.0f * Layout.PixelScale);
            const FVector2D ButtonPosition(
                Layout.HandBox.Max.X - ButtonWidth - 10.0f * Layout.PixelScale,
                Layout.HandBox.Min.Y + 5.0f * Layout.PixelScale);
            NSBoardUMG::Place(OfferRefreshButton, ButtonPosition,
                FVector2D(ButtonWidth, 29.0f * Layout.PixelScale));
            OfferRefreshText->SetText(FText::FromString(FString::Printf(
                TEXT("RENOVAR GRATIS (%d)"), FreeRefreshes)));
            OfferRefreshText->SetFont(FSlateFontInfo(FCoreStyle::GetDefaultFont(),
                FMath::RoundToInt(8.0f * Layout.PixelScale)));
            OfferRefreshButton->SetIsEnabled(true);
            OfferRefreshButton->SetVisibility(ESlateVisibility::Visible);
        }
    }
    NSBoardUMG::Place(HandHeader, HandHeaderMin, HandHeaderSize);
    float MouseX = -1.0f;
    float MouseY = -1.0f;
    Controller->GetMousePosition(MouseX, MouseY);
    const FVector2D Mouse(MouseX, MouseY);
    const FVector2D VisualMouse = Mouse / CurrentViewportScale;
    const UNSVisualCatalogSubsystem* VisualCatalog = GetGameInstance()
        ? GetGameInstance()->GetSubsystem<UNSVisualCatalogSubsystem>() : nullptr;
    for (int32 Index = 0; Index < CardWidgets.Num(); ++Index)
    {
        NSBoardUMG::Place(CardWidgets[Index], Layout.HandCards[Index]);
        const FNSCardInstance* Card = Hand.IsValidIndex(Index) ? &Hand[Index] : nullptr;
        const FNSCardDefinition* Definition = Card ? Deck->GetCardDefinition(*Card) : nullptr;
        bool bMergePossible = false;
        if (Card && Definition && Definition->Type != ENSCardType::Support)
            for (int32 Other = 0; Other < Hand.Num(); ++Other)
                if (Other != Index && Deck->CanMergeHandCards(Other, Index))
                { bMergePossible = true; break; }
        CardWidgets[Index]->Configure(Card, Definition, Theme, VisualCatalog,
            Layout.HandCards[Index].IsInside(VisualMouse),
            Controller->IsDraggingCard() && Controller->GetDraggedHandIndex() == Index,
            bMergePossible);
    }
}

void UNSBoardHUDWidget::RefreshInformationRail(const FNSBoardScreenLayout& Layout,
    ANSBoardPlayerController* Controller)
{
    if (!Controller || !SynergyPanel || !InspectionPanel) return;
    NSBoardUMG::Place(SynergyPanel, Layout.SynergyBox);
    NSBoardUMG::Place(InspectionPanel, Layout.InspectionBox);
    ANSBoardGameMode* Mode = GetWorld() ? GetWorld()->GetAuthGameMode<ANSBoardGameMode>() : nullptr;
    SynergyPanel->SetVisibility(ESlateVisibility::HitTestInvisible);
    SynergyPanel->RefreshFrom(Mode ? Mode->GetPresentedCombatCoordinator() : nullptr,
        Mode && !Mode->IsScoutingBoard() ? Mode->GetGameplayV2Coordinator() : nullptr);
    if (ANSBoardUnit* Unit = Controller->GetSelectedUnit(); IsValid(Unit) && !Unit->IsHidden())
        InspectionPanel->ShowUnit(Unit);
    else
        InspectionPanel->ClearEntity();
}

void UNSBoardHUDWidget::RefreshBase(const FNSBoardScreenLayout& Layout,
    ANSBoardPlayerController* Controller)
{
    ANSBoardGameMode* Mode = GetWorld() ? GetWorld()->GetAuthGameMode<ANSBoardGameMode>() : nullptr;
    UNSBaseProgressionComponent* Base = Mode ? Mode->GetBaseProgression() : nullptr;
    const bool bReadOnly = !Mode || !Mode->CanLocalParticipantAct() ||
        Mode->IsShowingOpponentBoardSnapshot();
    const int32 Level = Mode ? Mode->GetPresentedBaseLevel() : (Base ? Base->GetLevel() : 1);
    const int32 Cost = bReadOnly
        ? INDEX_NONE : (Base ? Base->GetNextUpgradeCost() : INDEX_NONE);
    const ENSDeckTheme Theme = Mode ? Mode->GetPresentedFaction()
        : Controller->GetSelectedDeckTheme();
    const UNSVisualCatalogSubsystem* Catalog = GetGameInstance()
        ? GetGameInstance()->GetSubsystem<UNSVisualCatalogSubsystem>() : nullptr;
    FLinearColor BaseAccent(0.90f, 0.68f, 0.24f);
    if (Catalog)
    {
        const FNSVisualRegion& Region = Catalog->GetBaseVisual(Theme);
        BaseAccent = Region.Accent;
    }
    float MouseX = -1.0f;
    float MouseY = -1.0f;
    Controller->GetMousePosition(MouseX, MouseY);
    const bool bHovered = Layout.BaseBox.IsInside(FVector2D(MouseX, MouseY) / CurrentViewportScale);
    const bool bConfirming = !bReadOnly && Controller->IsBaseUpgradeConfirmationPending();
    if (BaseInfoWidget)
    {
        const UNSCardCatalogSubsystem* CardCatalog = GetGameInstance()
            ? GetGameInstance()->GetSubsystem<UNSCardCatalogSubsystem>() : nullptr;
        const FNSDeckDefinition* DeckDefinition = CardCatalog ? CardCatalog->FindDeck(Theme) : nullptr;
        FNSBaseInfoData Data;
        Data.DisplayName = DeckDefinition && !DeckDefinition->BaseName.IsEmpty()
            ? DeckDefinition->BaseName : TEXT("BASE");
        Data.Level = Level;
        Data.SoldierCount = Base ? Base->GetSoldierCount() : 5;
        Data.SoldierMultiplier = Base ? Base->GetSoldierStatMultiplier() : 1.0f;
        Data.UpgradeCost = Cost;
        const ANSBoardPlayerState* PlayerState = Controller->GetPlayerState<ANSBoardPlayerState>();
        Data.Gold = PlayerState ? PlayerState->GetGold() : 0;
        Data.Accent = BaseAccent;
        Data.bHovered = bHovered;
        Data.bConfirmationPending = bConfirming;
        Data.bReadOnly = bReadOnly;
        if (CardCatalog)
        {
            if (Data.bReadOnly)
            {
                if (const FNSBaseLevelDefinition* PresentedLevel =
                    CardCatalog->GetBalance().BaseLevels.FindByPredicate([Level](const FNSBaseLevelDefinition& Entry)
                    { return Entry.Level == Level; }))
                {
                    Data.SoldierCount = PresentedLevel->SoldierCount;
                    Data.SoldierMultiplier = PresentedLevel->SoldierStatMultiplier;
                }
            }
            if (const FNSRarityDistributionV2* Current =
                CardCatalog->GetBalance().FindV2RarityDistribution(Level))
            {
                Data.CommonWeight = Current->Common;
                Data.UncommonWeight = Current->Uncommon;
                Data.RareWeight = Current->Rare;
            }
        }
        BaseInfoWidget->Refresh(Layout, Data);
        return;
    }
    const float TooltipWidth = FMath::Clamp(Layout.ArenaBox.GetSize().X * 0.19f,
        190.0f * Layout.PixelScale, 286.0f * Layout.PixelScale);
    const float TooltipHeight = 112.0f * Layout.PixelScale;
    const FVector2D TooltipOrigin(
        FMath::Min(Layout.BaseBox.Max.X + 8.0f * Layout.PixelScale,
            Layout.ArenaBox.Max.X - TooltipWidth - 8.0f * Layout.PixelScale),
        FMath::Clamp(Layout.BaseBox.Min.Y + Layout.BaseBox.GetSize().Y * 0.5f - TooltipHeight * 0.5f,
            Layout.ArenaBox.Min.Y + 8.0f * Layout.PixelScale,
            Layout.ArenaBox.Max.Y - TooltipHeight - 8.0f * Layout.PixelScale));
    NSBoardUMG::Place(BasePanel, TooltipOrigin, FVector2D(TooltipWidth, TooltipHeight));
    NSBoardUMG::Place(BaseText, TooltipOrigin + FVector2D(7.0f * Layout.PixelScale,
        5.0f * Layout.PixelScale), FVector2D(TooltipWidth - 14.0f * Layout.PixelScale,
        TooltipHeight - 10.0f * Layout.PixelScale));
    BasePanel->SetBrush(FSlateRoundedBoxBrush(FLinearColor(BaseAccent.R * (bHovered ? 0.24f : 0.09f),
        BaseAccent.G * (bHovered ? 0.24f : 0.09f), BaseAccent.B * (bHovered ? 0.24f : 0.09f),
        bHovered ? 0.94f : 0.88f), 6.0f, BaseAccent, bHovered ? 1.6f : 1.0f));
    const UNSCardCatalogSubsystem* CardCatalog = GetGameInstance()
        ? GetGameInstance()->GetSubsystem<UNSCardCatalogSubsystem>() : nullptr;
    const FNSDeckDefinition* DeckDefinition = CardCatalog ? CardCatalog->FindDeck(Theme) : nullptr;
    const FString Name = DeckDefinition && !DeckDefinition->BaseName.IsEmpty()
        ? DeckDefinition->BaseName
        : (Theme == ENSDeckTheme::SteamAge ? TEXT("CASA DE MÁQUINAS")
            : (Theme == ENSDeckTheme::RoundTable ? TEXT("CASTELO DE CAMELOT")
                : (Theme == ENSDeckTheme::PowerfulFamily ? TEXT("MANSÃO DA FAMÍLIA")
                    : TEXT("PIRÂMIDE INCOMPLETA"))));
    const FString BaseAction = bReadOnly ? TEXT("SOMENTE LEITURA")
        : (Cost >= 0 ? FString::Printf(TEXT("MELHORAR: %d OURO"), Cost) : TEXT("NIVEL MAXIMO"));
    const int32 SoldierCount = Base ? Base->GetSoldierCount() : 5;
    const float SoldierMultiplier = Base ? Base->GetSoldierStatMultiplier() : 1.0f;
    FString RarityLines;
    if (CardCatalog)
    {
        if (const FNSRarityDistributionV2* Current =
            CardCatalog->GetBalance().FindV2RarityDistribution(Level))
            RarityLines = FString::Printf(TEXT("\nCHANCES: C %.0f%%  I %.0f%%  R %.0f%%"),
                Current->Common, Current->Uncommon, Current->Rare);
        if (const FNSRarityDistributionV2* Next =
            CardCatalog->GetBalance().FindV2RarityDistribution(Level + 1))
            RarityLines += FString::Printf(TEXT("\nPROXIMO: C %.0f%%  I %.0f%%  R %.0f%%"),
                Next->Common, Next->Uncommon, Next->Rare);
    }
    BaseText->SetText(FText::FromString(FString::Printf(TEXT("%s  |  BASE NV %d\n%d SOLDADOS  |  FORCA x%.2f%s\n%s%s"),
        *Name, Level, SoldierCount, SoldierMultiplier, *RarityLines, *BaseAction,
        bConfirming ? TEXT("  |  CLIQUE PARA CONFIRMAR") : TEXT(""))));
    if (LastBaseLevel != INDEX_NONE && Level > LastBaseLevel) BasePulseRemaining = 0.85f;
    LastBaseLevel = Level;
    BasePulseRemaining = FMath::Max(0.0f, BasePulseRemaining - GetWorld()->GetDeltaSeconds());
    const float Scale = (BasePulseRemaining > 0.0f
        ? 1.0f + FMath::Sin((1.0f - BasePulseRemaining / 0.85f) * PI) * 0.10f : 1.0f) *
        (bHovered ? 1.04f : 1.0f);
    BasePanel->SetRenderScale(FVector2D(Scale, Scale));
    BasePanel->SetRenderTransformPivot(FVector2D(0.5f, 0.5f));
    // A arte da Base ja faz parte do cenario. O HUD so aparece como tooltip
    // contextual, evitando a segunda imagem/painel permanente sobre a arena.
    const ESlateVisibility TooltipVisibility = (bHovered || bConfirming || BasePulseRemaining > 0.0f)
        ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed;
    BasePanel->SetVisibility(TooltipVisibility);
    BaseText->SetVisibility(TooltipVisibility);
}

void UNSBoardHUDWidget::RefreshInteraction(const FNSBoardScreenLayout& Layout,
    ANSBoardPlayerController* Controller)
{
    const float InteractionTop = Layout.bFullscreenArenaOverlay
        ? Layout.StatusBox.Max.Y + 4.0f * Layout.PixelScale
        : Layout.ArenaBox.Min.Y + 5.0f * Layout.PixelScale;
    const float InteractionWidthRatio = Layout.bFullscreenArenaOverlay ? 0.46f : 0.60f;
    NSBoardUMG::Place(InteractionText,
        FVector2D(Layout.ArenaBox.Min.X + Layout.ArenaBox.GetSize().X *
            ((1.0f - InteractionWidthRatio) * 0.5f), InteractionTop),
        FVector2D(Layout.ArenaBox.GetSize().X * InteractionWidthRatio,
            22.0f * Layout.PixelScale));
    InteractionText->SetText(FText::FromString(Controller->GetInteractionMessage()));
    InteractionText->SetVisibility(Controller->GetInteractionMessage().IsEmpty()
        ? ESlateVisibility::Collapsed : ESlateVisibility::HitTestInvisible);

    ANSBoardGameMode* Mode = GetWorld() ? GetWorld()->GetAuthGameMode<ANSBoardGameMode>() : nullptr;
    if (Controller->GetInteractionMessage().IsEmpty() && Mode && Mode->GetPresentedCombatCoordinator() &&
        !Mode->GetPresentedCombatCoordinator()->GetActiveSynergies().IsEmpty())
    {
        InteractionText->SetText(FText::FromString(TEXT("SINERGIAS: ") +
            FString::JoinBy(Mode->GetPresentedCombatCoordinator()->GetActiveSynergies(), TEXT("  |  "),
                [](const FName Name) { return Name.ToString(); })));
        InteractionText->SetVisibility(ESlateVisibility::HitTestInvisible);
    }
    UNSBoardStateComponent* Board = Mode ? Mode->GetBoardState() : nullptr;
    UNSDeckComponent* Deck = Controller->GetDeckComponent();
    const bool bCardDrag = Controller->IsDraggingCard();
    const bool bUnitDrag = Controller->IsDraggingUnit();
    const bool bAnyDrag = bCardDrag || bUnitDrag;
    const FNSCardInstance* DraggedCard = bCardDrag &&
        Deck->GetHand().IsValidIndex(Controller->GetDraggedHandIndex())
        ? &Deck->GetHand()[Controller->GetDraggedHandIndex()] : nullptr;
    const FNSCardDefinition* DraggedDefinition = DraggedCard
        ? Deck->GetCardDefinition(*DraggedCard) : nullptr;

    if (DraggedDefinition)
    {
        FString Context;
        if (DraggedDefinition->Type == ENSCardType::Warrior)
            Context = FString::Printf(TEXT("SOLTE EM UM SLOT VERDE  •  CUSTO %d OURO"),
                DraggedDefinition->GoldCost);
        else if (DraggedDefinition->TargetMode == ENSCardTargetMode::AlliedUnit)
            Context = FString::Printf(TEXT("SOLTE SOBRE UM GUERREIRO ALIADO  •  CUSTO %d OURO"),
                DraggedDefinition->GoldCost);
        else
        {
            Context = FString::Printf(TEXT("SOLTE NA BASE OU NO CAMPO ALIADO  •  CUSTO %d OURO"),
                DraggedDefinition->GoldCost);
            BasePanel->SetBrush(FSlateRoundedBoxBrush(FLinearColor(0.05f, 0.24f, 0.13f, 0.96f),
                6.0f, FLinearColor(0.18f, 0.92f, 0.55f, 1.0f), 1.6f));
            BasePanel->SetRenderScale(FVector2D(1.05f));
        }
        InteractionText->SetText(FText::FromString(Context));
        InteractionText->SetVisibility(ESlateVisibility::HitTestInvisible);
    }

    float MouseX = -1.0f;
    float MouseY = -1.0f;
    Controller->GetMousePosition(MouseX, MouseY);
    const FVector2D Mouse(MouseX, MouseY);
    const FVector2D VisualMouse = Mouse / CurrentViewportScale;
    const bool bMouseOnCell = Controller->HasBoardCellHover();
    const int32 MouseRow = bMouseOnCell ? Controller->GetBoardHoverRow() : INDEX_NONE;
    const int32 MouseColumn = bMouseOnCell ? Controller->GetBoardHoverColumn() : INDEX_NONE;
    for (int32 Row = 0; Row < NSBoardGrid::Rows; ++Row)
    {
        for (int32 Column = 0; Column < NSBoardGrid::TotalColumns; ++Column)
        {
            const int32 Index = Row * NSBoardGrid::TotalColumns + Column;
            UBorder* Highlight = CellHighlights[Index];
            // In fullscreen 2.5D the authoritative world-space cell surfaces
            // render placement feedback. Perspective-projected AABB borders
            // overlap neighbouring trapezoids, so keep this legacy overlay
            // exclusively for the flat Legacy2D board.
            if (!bAnyDrag || Layout.bFullscreenArenaOverlay)
            {
                Highlight->SetVisibility(ESlateVisibility::Collapsed);
                continue;
            }
            bool bValid = false;
            if (Board)
            {
                if (bUnitDrag)
                {
                    bValid = Board->CanPlaceUnit(Row, Column,
                        ENSBoardUnitTeam::Player, ENSBoardUnitKind::Warrior,
                        false, Controller->GetDraggedUnit());
                }
                else if (DraggedDefinition && DraggedDefinition->Type == ENSCardType::Support)
                {
                    const ANSBoardUnit* Target = NSBoardGrid::IsPlayerCell(Row, Column)
                        ? Board->FindUnitAt(Row, Column, ENSBoardUnitTeam::Player)
                        : nullptr;
                    bValid = DraggedDefinition->TargetMode == ENSCardTargetMode::AlliedUnit
                        ? Target && Target->GetUnitKind() == ENSBoardUnitKind::Warrior
                        : NSBoardGrid::IsPlayerCell(Row, Column);
                }
                else if (DraggedDefinition && DraggedDefinition->Type == ENSCardType::Warrior)
                {
                    bValid = Board->CanPlaceUnit(Row, Column,
                        ENSBoardUnitTeam::Player, ENSBoardUnitKind::Warrior);
                    if (!bValid)
                    {
                        if (const ANSBoardUnit* Occupant = Board->FindUnitAt(
                                Row, Column, ENSBoardUnitTeam::Player))
                        {
                            bValid = Deck && Deck->CanMergeHandCardWithDeployed(
                                Controller->GetDraggedHandIndex(),
                                Occupant->GetSourceCardInstanceId());
                        }
                    }
                }
            }
            const bool bHovered = bMouseOnCell && MouseColumn == Column && MouseRow == Row;
            FLinearColor Color = bValid
                ? FLinearColor(0.12f, 0.86f, 0.46f, bHovered ? 0.42f : 0.12f)
                : FLinearColor(0.92f, 0.16f, 0.12f, bHovered ? 0.42f : 0.09f);
            if (bUnitDrag && Row == Controller->GetUnitDragOriginalRow() &&
                Column == Controller->GetUnitDragOriginalColumn())
                Color = FLinearColor(1.0f, 0.70f, 0.15f, 0.40f);
            Highlight->SetBrushColor(Color);
            NSBoardUMG::Place(Highlight, ResolveBoardCellBox(Layout, Row, Column));
            Highlight->SetVisibility(ESlateVisibility::HitTestInvisible);
        }
    }

    PlacementPreview->SetVisibility(ESlateVisibility::Collapsed);
    AreaPreview->SetVisibility(ESlateVisibility::Collapsed);
    DragGhost->SetVisibility(ESlateVisibility::Collapsed);
    DragGhostText->SetVisibility(ESlateVisibility::Collapsed);
    if (!bCardDrag || !DraggedDefinition) return;
    const UNSVisualCatalogSubsystem* Catalog = GetGameInstance()
        ? GetGameInstance()->GetSubsystem<UNSVisualCatalogSubsystem>() : nullptr;
    if (DraggedDefinition->Type == ENSCardType::Support || !Catalog)
    {
        NSBoardUMG::Place(DragGhostText, VisualMouse - FVector2D(65.0f, 32.0f), FVector2D(130.0f, 64.0f));
        DragGhostText->SetText(FText::FromString(DraggedDefinition->DisplayName));
        DragGhostText->SetVisibility(ESlateVisibility::HitTestInvisible);
        return;
    }
    const FNSVisualRegion& Region = Catalog->GetCardVisual(DraggedDefinition->VisualId,
        DraggedDefinition->Type, Controller->GetSelectedDeckTheme(), DraggedDefinition->UnitVariant);
    const FNSVisualPresentationProfile& Presentation = Catalog->GetPresentationProfile(
        DraggedDefinition->VisualId, Controller->GetSelectedDeckTheme(),
        DraggedDefinition->UnitVariant);
    NSVisualBrush::ApplyRegion(DragGhost, Region);
    DragGhost->SetRenderTransformPivot(Presentation.PortraitPivot);
    DragGhost->SetRenderScale(Presentation.PortraitScale);
    NSBoardUMG::Place(DragGhost, VisualMouse - FVector2D(55.0f, 70.0f), FVector2D(110.0f, 120.0f));
    DragGhost->SetVisibility(ESlateVisibility::HitTestInvisible);
    if (Controller->HasValidHoveredCell())
    {
        const FBox2D Cell = ResolveBoardCellBox(Layout,
            Controller->GetHoveredRow(), Controller->GetHoveredColumn());
        NSVisualBrush::ApplyRegion(PlacementPreview, Region);
        PlacementPreview->SetRenderTransformPivot(Presentation.PortraitPivot);
        PlacementPreview->SetRenderScale(Presentation.PortraitScale);
        NSBoardUMG::Place(PlacementPreview, Cell.Min + FVector2D(Cell.GetSize().X * 0.08f, -Cell.GetSize().Y * 0.22f),
            FVector2D(Cell.GetSize().X * 0.84f, Cell.GetSize().Y * 1.16f));
        PlacementPreview->SetVisibility(ESlateVisibility::HitTestInvisible);
    }
}

FText UNSBoardHUDWidget::PhaseText(const ANSMatchGameState* MatchState)
{
    if (!MatchState) return NSLOCTEXT("NSVisual", "Starting", "INICIANDO");
    switch (MatchState->GetMatchPhase())
    {
    case ENSMatchPhase::Doctrine: return NSLOCTEXT("NSVisual", "Doctrine", "DOUTRINA");
    case ENSMatchPhase::Preparation: return NSLOCTEXT("NSVisual", "Preparation", "PREPARAÇÃO");
    case ENSMatchPhase::Combat: return NSLOCTEXT("NSVisual", "Combat", "COMBATE");
    case ENSMatchPhase::Resolution: return NSLOCTEXT("NSVisual", "Resolution", "RESUMO");
    case ENSMatchPhase::WarCouncil: return NSLOCTEXT("NSVisual", "WarCouncil", "CONSELHO DE GUERRA");
    case ENSMatchPhase::WarMarket: return NSLOCTEXT("NSVisual", "LegacyMarket", "EVENTO LEGADO INATIVO");
    case ENSMatchPhase::MatchEnded: return NSLOCTEXT("NSVisual", "MatchEnd", "FIM DA PARTIDA");
    case ENSMatchPhase::MatchSetup: return NSLOCTEXT("NSVisual", "MatchSetup", "CONFIGURANDO PARTIDA");
    case ENSMatchPhase::PreCombat: return NSLOCTEXT("NSVisual", "PreCombat", "PRÉ-COMBATE");
    case ENSMatchPhase::BaseRankingResolution: return NSLOCTEXT("NSVisual", "BaseRanking", "BASE E CLASSIFICAÇÃO");
    case ENSMatchPhase::PostRound: return NSLOCTEXT("NSVisual", "PostRound", "PÓS-RODADA");
    default: return NSLOCTEXT("NSVisual", "FactionSelection", "SELEÇÃO DE FACÇÃO");
    }
}
