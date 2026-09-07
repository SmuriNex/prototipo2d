#include "Board/NSBoardHUD.h"

#include "Board/NSBoardGrid.h"
#include "Board/NSBoardPlayerController.h"
#include "Board/NSBoardGameMode.h"
#include "Board/NSBoardStateComponent.h"
#include "Base/NSBaseProgressionComponent.h"
#include "Combat/NSCombatCoordinatorComponent.h"
#include "Cards/NSDeckComponent.h"
#include "Cards/NSCardCatalogSubsystem.h"
#include "Core/NSMatchGameState.h"
#include "Core/NSBoardPlayerState.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/Font.h"
#include "Misc/CommandLine.h"
#include "Units/NSBoardUnit.h"
#include "UI/NSBoardHUDWidget.h"
#include "UI/NSBoardScreenLayout.h"
#include "Visual/NSVisualCatalogSubsystem.h"
#include "Visual/NSBoardArenaActor.h"
#include "Kismet/GameplayStatics.h"

namespace BoardPalette
{
    const FLinearColor Background(0.025f, 0.032f, 0.038f, 1.0f);
    const FLinearColor Shadow(0.008f, 0.010f, 0.012f, 0.72f);
    const FLinearColor Ink(0.055f, 0.070f, 0.052f, 1.0f);
    const FLinearColor WoodDark(0.18f, 0.10f, 0.055f, 1.0f);
    const FLinearColor WoodLight(0.48f, 0.26f, 0.10f, 1.0f);
    const FLinearColor Grass(0.37f, 0.63f, 0.22f, 1.0f);
    const FLinearColor GrassLight(0.49f, 0.73f, 0.25f, 1.0f);
    const FLinearColor SlotA(0.20f, 0.44f, 0.20f, 1.0f);
    const FLinearColor SlotB(0.23f, 0.49f, 0.23f, 1.0f);
    const FLinearColor EnemySlotA(0.38f, 0.34f, 0.19f, 1.0f);
    const FLinearColor EnemySlotB(0.43f, 0.38f, 0.21f, 1.0f);
    const FLinearColor EnemyAccent(0.74f, 0.24f, 0.14f, 1.0f);
    const FLinearColor CenterLine(0.88f, 0.67f, 0.20f, 1.0f);
    const FLinearColor Path(0.50f, 0.39f, 0.20f, 1.0f);
    const FLinearColor BaseAccent(0.96f, 0.73f, 0.18f, 1.0f);
    const FLinearColor SoldierAccent(0.34f, 0.78f, 0.84f, 1.0f);
    const FLinearColor HandFill(0.30f, 0.075f, 0.065f, 1.0f);
    const FLinearColor HandBorder(0.63f, 0.22f, 0.15f, 1.0f);
    const FLinearColor SupportFill(0.08f, 0.18f, 0.34f, 1.0f);
    const FLinearColor SupportBorder(0.25f, 0.52f, 0.82f, 1.0f);
    const FLinearColor DeckFill(0.10f, 0.13f, 0.34f, 1.0f);
    const FLinearColor DeckBorder(0.30f, 0.38f, 0.78f, 1.0f);
    const FLinearColor Text(0.91f, 0.92f, 0.82f, 1.0f);
    const FLinearColor MutedText(0.68f, 0.72f, 0.61f, 1.0f);
    const FLinearColor UiPanel(0.038f, 0.048f, 0.055f, 1.0f);
    const FLinearColor UiBorder(0.14f, 0.17f, 0.18f, 1.0f);
    const FLinearColor HealthHigh(0.22f, 0.72f, 0.30f, 1.0f);
    const FLinearColor HealthMedium(0.86f, 0.62f, 0.16f, 1.0f);
    const FLinearColor HealthLow(0.82f, 0.18f, 0.14f, 1.0f);
}

void ANSBoardHUD::DrawHUD()
{
    Super::DrawHUD();
    if (!Canvas || Canvas->SizeX <= 0 || Canvas->SizeY <= 0)
    {
        return;
    }

    const float ViewWidth = static_cast<float>(Canvas->SizeX);
    const float ViewHeight = static_cast<float>(Canvas->SizeY);
    const ANSBoardPlayerController* VisualController = Cast<ANSBoardPlayerController>(GetOwningPlayerController());
    const bool bDeckSelection = VisualController && VisualController->IsAwaitingDeckSelection();
    UpdateInteractionLayout(ViewWidth, ViewHeight, bDeckSelection);
    bLegacyHudRequested = FParse::Param(FCommandLine::Get(), TEXT("LegacyHUD"));
    if (!bLegacyHudRequested && EnsureVerticalSliceWidget())
    {
        const ANSBoardGameMode* Mode = GetWorld()
            ? GetWorld()->GetAuthGameMode<ANSBoardGameMode>() : nullptr;
        const bool bFullscreen25D = Mode && Mode->IsUsingFullscreen25DPresentation();
        VerticalSliceWidget->Refresh(FNSBoardScreenLayout::Calculate(
                ViewWidth, ViewHeight, bFullscreen25D),
            Cast<ANSBoardPlayerController>(GetOwningPlayerController()),
            GetWorld() ? GetWorld()->GetGameState<ANSMatchGameState>() : nullptr);
        return;
    }
    const float PixelScale = FMath::Max(1.0f, FMath::FloorToFloat(ViewHeight / 720.0f));
    DrawRect(BoardPalette::Background, 0.0f, 0.0f, ViewWidth, ViewHeight);

    const ANSMatchGameState* MatchState = GetWorld() ? GetWorld()->GetGameState<ANSMatchGameState>() : nullptr;
    const ANSBoardPlayerController* BoardController = Cast<ANSBoardPlayerController>(GetOwningPlayerController());
    const UNSDeckComponent* DeckComponent = BoardController ? BoardController->GetDeckComponent() : nullptr;
    if (BoardController && BoardController->IsAwaitingDeckSelection())
    {
        DrawDeckSelectionScreen(ViewWidth, ViewHeight, PixelScale);
        return;
    }
    bDeckOptionsReady = false;

    // O campo do TFT foi rotacionado em 90 graus: quatro colunas de profundidade
    // por lado, com cinco slots verticais em cada coluna.
    const float CommanderRailWidth = FMath::Clamp(ViewWidth * 0.058f,
        76.0f * PixelScale, 112.0f * PixelScale);
    const float Margin = FMath::Max(ViewWidth * 0.052f, CommanderRailWidth + 12.0f * PixelScale);
    const float Top = ViewHeight * 0.065f;
    const float BottomMargin = ViewHeight * 0.035f;
    const float BottomBarHeight = ViewHeight * 0.27f;
    const float ArenaGap = ViewHeight * 0.025f;
    const float ArenaWidth = ViewWidth - Margin * 2.0f;
    const float ArenaHeight = ViewHeight - Top - BottomMargin - BottomBarHeight - ArenaGap;
    const float OuterBorder = 6.0f * PixelScale;
    const float HeaderHeight = 24.0f * PixelScale;

    const float StatusHeight = FMath::Max(26.0f * PixelScale, Top - 12.0f * PixelScale);
    DrawMatchStatus(MatchState, Margin, 6.0f * PixelScale, ArenaWidth, StatusHeight, PixelScale);
    const FNSBoardScreenLayout CompactLayout = FNSBoardScreenLayout::Calculate(ViewWidth, ViewHeight);
    DrawPlayerStandings(MatchState, CompactLayout.StandingsBox.Min.X, CompactLayout.StandingsBox.Min.Y,
        CompactLayout.StandingsBox.GetSize().X, CompactLayout.StandingsBox.GetSize().Y, PixelScale);

    DrawRect(BoardPalette::Shadow, Margin + 9.0f * PixelScale, Top + 10.0f * PixelScale, ArenaWidth, ArenaHeight);
    DrawPanel(BoardPalette::Grass, BoardPalette::WoodDark, Margin, Top, ArenaWidth, ArenaHeight, OuterBorder);
    DrawPanel(BoardPalette::GrassLight, BoardPalette::WoodLight, Margin + OuterBorder, Top + OuterBorder,
        ArenaWidth - OuterBorder * 2.0f, ArenaHeight - OuterBorder * 2.0f, 2.0f * PixelScale);

    FString ArenaHeader = TEXT("ARENA DE COMBATE");
    if (MatchState && (MatchState->GetMatchPhase() == ENSMatchPhase::Resolution ||
        MatchState->GetMatchPhase() == ENSMatchPhase::MatchEnded))
    {
        ArenaHeader = MatchState->GetLastRoundMessage();
    }
    DrawCenteredLabel(ArenaHeader, Margin, Top + OuterBorder, ArenaWidth, HeaderHeight,
        BoardPalette::Text, 0.78f * PixelScale, GEngine->GetMediumFont());

    const float InnerX = Margin + OuterBorder * 2.0f;
    const float InnerY = Top + OuterBorder * 2.0f + HeaderHeight;
    const float InnerWidth = ArenaWidth - OuterBorder * 4.0f;
    const float InnerHeight = ArenaHeight - OuterBorder * 4.0f - HeaderHeight;
    const int32 Columns = NSBoardGrid::TotalColumns;
    const int32 Rows = NSBoardGrid::Rows;
    const int32 PlayerColumns = NSBoardGrid::PlayerColumns;
    const float SideBayWidth = InnerWidth * 0.09f;
    const float BayGap = 7.0f * PixelScale;
    const float GridX = InnerX + SideBayWidth + BayGap;
    const float GridWidth = InnerWidth - SideBayWidth * 2.0f - BayGap * 2.0f;
    const float CellWidth = GridWidth / Columns;
    const float CellHeight = InnerHeight / Rows;
    const float CellBorder = FMath::Max(2.0f, 2.0f * PixelScale);

    CachedGridOrigin = FVector2D(GridX, InnerY);
    CachedGridCellSize = FVector2D(CellWidth, CellHeight);
    bLayoutReady = true;

    for (int32 Row = 0; Row < Rows; ++Row)
    {
        for (int32 Column = 0; Column < Columns; ++Column)
        {
            const bool bEnemySide = Column >= PlayerColumns;
            const float CellX = GridX + Column * CellWidth;
            const float CellY = InnerY + Row * CellHeight;
            const bool bAlternate = (Row + Column) % 2 != 0;
            FLinearColor Fill = bEnemySide
                ? (bAlternate ? BoardPalette::EnemySlotB : BoardPalette::EnemySlotA)
                : (bAlternate ? BoardPalette::SlotB : BoardPalette::SlotA);
            FLinearColor Border = BoardPalette::Ink;

            const bool bSoldierSlot = Column == NSBoardGrid::PlayerFrontColumn &&
                Row == NSBoardGrid::CenterRow;
            if (bSoldierSlot)
            {
                Border = BoardPalette::SoldierAccent;
            }
            else if (Column == Columns - 1)
            {
                Border = BoardPalette::EnemyAccent;
            }

            DrawPanel(Fill, Border, CellX, CellY, CellWidth, CellHeight, CellBorder);

            if (bSoldierSlot)
            {
                DrawCenteredLabel(TEXT("PELOTÃO"), CellX, CellY + CellHeight * 0.72f,
                    CellWidth, CellHeight * 0.24f, BoardPalette::Text,
                    0.42f * PixelScale, GEngine->GetSmallFont());
            }
        }
    }

    const float CenterX = GridX + PlayerColumns * CellWidth;
    DrawRect(BoardPalette::Shadow, CenterX - 3.0f * PixelScale, InnerY, 8.0f * PixelScale, InnerHeight);
    DrawRect(BoardPalette::CenterLine, CenterX - 2.0f * PixelScale, InnerY, 4.0f * PixelScale, InnerHeight);

    DrawCenteredLabel(TEXT("SEU CAMPO"), GridX, InnerY, GridWidth * 0.5f, CellHeight,
        BoardPalette::Text, 0.55f * PixelScale, GEngine->GetSmallFont());
    DrawCenteredLabel(TEXT("CAMPO INIMIGO"), CenterX, InnerY, GridWidth * 0.5f, CellHeight,
        BoardPalette::Text, 0.55f * PixelScale, GEngine->GetSmallFont());

    DrawBoardUnits(GridX, InnerY, CellWidth, CellHeight, PixelScale);

    // A Base não consome um slot de combate. Ela fica numa baía própria atrás
    // das tropas e cria um objetivo espacial claro para quem invade.
    const float BaseHeight = CellHeight * 2.4f;
    const float BaseY = InnerY + (InnerHeight - BaseHeight) * 0.5f;
    BaseHitBox = FBox2D(FVector2D(InnerX, BaseY), FVector2D(InnerX + SideBayWidth, BaseY + BaseHeight));
    DrawRect(BoardPalette::Shadow, InnerX + 4.0f * PixelScale, BaseY + 5.0f * PixelScale,
        SideBayWidth, BaseHeight);
    const bool bSteamDeck = DeckComponent && DeckComponent->GetSelectedDeckTheme() == ENSDeckTheme::SteamAge;
    const FLinearColor DeckAccent = bSteamDeck
        ? FLinearColor(0.30f, 0.72f, 0.82f, 1.0f)
        : BoardPalette::BaseAccent;
    DrawPanel(BoardPalette::SlotA, DeckAccent, InnerX, BaseY,
        SideBayWidth, BaseHeight, 4.0f * PixelScale);
    const FString BaseLabel = DeckComponent
        ? (bSteamDeck ? FString(TEXT("CASA MÁQUINAS")) : FString(TEXT("PIRÂMIDE")))
        : FString(TEXT("BASE"));
    const ANSBoardGameMode* BaseMode = GetWorld() ? GetWorld()->GetAuthGameMode<ANSBoardGameMode>() : nullptr;
    const UNSBaseProgressionComponent* BaseProgression = BaseMode ? BaseMode->GetBaseProgression() : nullptr;
    const int32 BaseLevel = BaseProgression ? BaseProgression->GetLevel() : 1;
    const int32 UpgradeCost = BaseProgression ? BaseProgression->GetNextUpgradeCost() : INDEX_NONE;
    DrawCenteredLabel(FString::Printf(TEXT("%s\nNV %d\n%s"), *BaseLabel, BaseLevel,
        UpgradeCost >= 0 ? *FString::Printf(TEXT("MELHORAR: %d OURO"), UpgradeCost) : TEXT("NIVEL MAXIMO")),
        InnerX, BaseY, SideBayWidth, BaseHeight, BoardPalette::Text,
        0.42f * PixelScale, GEngine->GetSmallFont());

    // A extremidade direita funciona como portal/origem da invasão. As setas
    // apontam para a esquerda, direção da Base.
    const float EntryX = GridX + GridWidth + BayGap;
    const float EntryHeight = CellHeight * 3.2f;
    const float EntryY = InnerY + (InnerHeight - EntryHeight) * 0.5f;
    DrawPanel(BoardPalette::EnemySlotA, BoardPalette::EnemyAccent, EntryX, EntryY,
        SideBayWidth, EntryHeight, 4.0f * PixelScale);
    DrawCenteredLabel(TEXT("ENTRADA"), EntryX, EntryY, SideBayWidth, EntryHeight * 0.42f,
        BoardPalette::Text, 0.48f * PixelScale, GEngine->GetSmallFont());
    for (int32 Arrow = 0; Arrow < 3; ++Arrow)
    {
        const float ArrowY = EntryY + EntryHeight * (0.48f + Arrow * 0.15f);
        const float ArrowRight = EntryX + SideBayWidth * 0.76f;
        DrawRect(BoardPalette::EnemyAccent, EntryX + SideBayWidth * 0.22f, ArrowY,
            SideBayWidth * 0.54f, 3.0f * PixelScale);
        DrawRect(BoardPalette::EnemyAccent, EntryX + SideBayWidth * 0.22f, ArrowY - 4.0f * PixelScale,
            4.0f * PixelScale, 11.0f * PixelScale);
        DrawRect(BoardPalette::EnemyAccent, ArrowRight - 4.0f * PixelScale, ArrowY - 1.0f * PixelScale,
            4.0f * PixelScale, 5.0f * PixelScale);
    }

    DrawText(TEXT("PELOTÃO INICIAL: 5 SOLDADOS / 1 SLOT"), BoardPalette::SoldierAccent,
        GridX + 6.0f * PixelScale, InnerY + InnerHeight - 18.0f * PixelScale,
        GEngine->GetSmallFont(), 0.48f * PixelScale, false);

    // A mão vira uma faixa compacta; o espaço principal permanece reservado ao combate.
    const float HandTop = Top + ArenaHeight + ArenaGap;
    const float HandHeight = BottomBarHeight;
    DrawPanel(FLinearColor(0.038f, 0.048f, 0.055f, 1.0f), BoardPalette::Ink,
        Margin, HandTop, ArenaWidth, HandHeight, 2.0f * PixelScale);

    const float CardHeight = HandHeight * 0.84f;
    const float CardWidth = CardHeight * 0.72f;
    const float CardGap = 9.0f * PixelScale;
    const float CardsTotalWidth = CardWidth * 5.0f + CardGap * 4.0f;
    const float ReservedDeckWidth = CardWidth + 32.0f * PixelScale;
    const float CardsAvailableWidth = ArenaWidth - ReservedDeckWidth;
    const float CardsStartX = Margin + FMath::Max(0.0f, (CardsAvailableWidth - CardsTotalWidth) * 0.5f);
    const float CardsY = HandTop + (HandHeight - CardHeight) * 0.72f;

    const ANSBoardPlayerState* BoardPlayerState = BoardController
        ? BoardController->GetPlayerState<ANSBoardPlayerState>()
        : nullptr;
    const bool bScouting = BaseMode && BaseMode->IsScoutingBoard();
    const TArray<FNSCardInstance>* HandCards = DeckComponent && !bScouting
        ? &DeckComponent->GetHand() : nullptr;
    const int32 HandCount = HandCards ? HandCards->Num() : 0;
    const int32 Gold = BoardPlayerState ? BoardPlayerState->GetGold() : 0;

    const FString SelectedDeckLabel = DeckComponent
        ? DeckComponent->GetSelectedDeckName().ToString().ToUpper()
        : FString(TEXT("SEM FACCAO"));
    DrawText(FString::Printf(TEXT("MÃO  %d / 5     OURO  %d     %s"),
        HandCount, Gold, *SelectedDeckLabel), BoardPalette::MutedText,
        CardsStartX, HandTop + 4.0f * PixelScale,
        GEngine->GetSmallFont(), 0.68f * PixelScale, false);
    HandCardHitBoxes.SetNum(5);
    for (int32 CardIndex = 0; CardIndex < (bScouting ? 0 : 5); ++CardIndex)
    {
        const float CardX = CardsStartX + CardIndex * (CardWidth + CardGap);
        HandCardHitBoxes[CardIndex] = FBox2D(
            FVector2D(CardX, CardsY), FVector2D(CardX + CardWidth, CardsY + CardHeight));
        const FNSCardInstance* Card = HandCards && HandCards->IsValidIndex(CardIndex)
            ? &(*HandCards)[CardIndex]
            : nullptr;
        const FNSCardDefinition* CardDefinition = Card && DeckComponent
            ? DeckComponent->GetCardDefinition(*Card) : nullptr;
        FLinearColor CardFill = bSteamDeck
            ? FLinearColor(0.28f, 0.14f, 0.08f, 1.0f)
            : FLinearColor(0.38f, 0.24f, 0.07f, 1.0f);
        FLinearColor CardBorder = BoardPalette::HandBorder;
        if (CardDefinition && CardDefinition->Type == ENSCardType::Support)
        {
            CardFill = BoardPalette::SupportFill;
            CardBorder = BoardPalette::SupportBorder;
        }
        if (BoardController && BoardController->IsDraggingCard() &&
            BoardController->GetHoveredMergeHandIndex() == CardIndex)
        {
            CardBorder = FLinearColor(0.28f, 1.0f, 0.46f, 1.0f);
        }

        DrawRect(BoardPalette::Shadow, CardX + 4.0f * PixelScale, CardsY + 4.0f * PixelScale, CardWidth, CardHeight);
        DrawPanel(CardFill, CardBorder, CardX, CardsY, CardWidth, CardHeight, 3.0f * PixelScale);
        if (Card && CardDefinition)
        {
            const FString CardLabel = CardDefinition->HudLabel.IsEmpty()
                ? CardDefinition->DisplayName.ToUpper()
                : CardDefinition->HudLabel;
            DrawCenteredLabel(CardLabel, CardX, CardsY + CardHeight * 0.08f,
                CardWidth, CardHeight * 0.28f, BoardPalette::Text, 0.50f * PixelScale, GEngine->GetSmallFont());
            DrawCenteredLabel(FString::Printf(TEXT("NV %d"), Card->Level), CardX, CardsY + CardHeight * 0.38f,
                CardWidth, CardHeight * 0.24f, BoardPalette::MutedText, 0.56f * PixelScale, GEngine->GetSmallFont());
            DrawCenteredLabel(FString::Printf(TEXT("%d OURO"), CardDefinition->GoldCost), CardX, CardsY + CardHeight * 0.69f,
                CardWidth, CardHeight * 0.18f, BoardPalette::Text, 0.48f * PixelScale, GEngine->GetSmallFont());
        }
        else
        {
            DrawCenteredLabel(TEXT("VAZIO"), CardX, CardsY, CardWidth, CardHeight,
                BoardPalette::MutedText, 0.45f * PixelScale, GEngine->GetSmallFont());
        }
    }

    if (BoardController && !BoardController->GetInteractionMessage().IsEmpty())
    {
        DrawCenteredLabel(BoardController->GetInteractionMessage(), Margin, HandTop,
            ArenaWidth, 22.0f * PixelScale, BoardPalette::BaseAccent,
            0.54f * PixelScale, GEngine->GetSmallFont());
    }

    if (BoardController && BoardController->IsDraggingCard())
    {
        if (BoardController->HasValidHoveredCell())
        {
            FVector2D CellCenter;
            if (GetPlayerCellCenter(BoardController->GetHoveredRow(), BoardController->GetHoveredColumn(), CellCenter))
            {
                DrawPanel(FLinearColor(0.20f, 0.85f, 0.35f, 0.18f), FLinearColor(0.30f, 1.0f, 0.45f, 0.95f),
                    CellCenter.X - CellWidth * 0.5f, CellCenter.Y - CellHeight * 0.5f,
                    CellWidth, CellHeight, 4.0f * PixelScale);
                if (BoardController->IsHoveredCellMerge())
                {
                    DrawCenteredLabel(TEXT("EVOLUIR"), CellCenter.X - CellWidth * 0.5f,
                        CellCenter.Y - 10.0f * PixelScale, CellWidth, 20.0f * PixelScale,
                        FLinearColor(0.35f, 1.0f, 0.55f, 1.0f), 0.62f * PixelScale,
                        GEngine->GetSmallFont());
                }
                else
                {
                    DrawUnitFigure(CellCenter.X, CellCenter.Y, FMath::Min(CellWidth, CellHeight) * 0.58f,
                        FLinearColor(0.35f, 1.0f, 0.55f, 0.60f), 1, false, true, PixelScale);
                }
            }
        }

        float MouseX = 0.0f;
        float MouseY = 0.0f;
        if (BoardController->GetMousePosition(MouseX, MouseY))
        {
            const float PreviewWidth = CardWidth * 0.72f;
            const float PreviewHeight = CardHeight * 0.72f;
            DrawPanel(FLinearColor(0.30f, 0.075f, 0.065f, 0.82f), BoardPalette::BaseAccent,
                MouseX - PreviewWidth * 0.5f, MouseY - PreviewHeight * 0.55f,
                PreviewWidth, PreviewHeight, 3.0f * PixelScale);
            FString DragTypeLabel = TEXT("GUERREIRO");
            const int32 DraggedIndex = BoardController->GetDraggedHandIndex();
            if (DeckComponent && DeckComponent->GetHand().IsValidIndex(DraggedIndex) &&
                DeckComponent->GetCardDefinition(DeckComponent->GetHand()[DraggedIndex]))
            {
                const ENSCardType Type = DeckComponent->GetCardDefinition(
                    DeckComponent->GetHand()[DraggedIndex])->Type;
                if (Type == ENSCardType::Support) DragTypeLabel = TEXT("SUPORTE");
            }
            DrawCenteredLabel(DragTypeLabel, MouseX - PreviewWidth * 0.5f,
                MouseY - PreviewHeight * 0.50f, PreviewWidth, PreviewHeight * 0.30f,
                BoardPalette::Text, 0.44f * PixelScale, GEngine->GetSmallFont());
        }
    }
    if (BoardController && BoardController->IsDraggingUnit())
    {
        FVector2D OriginalCenter;
        if (GetPlayerCellCenter(BoardController->GetUnitDragOriginalRow(),
            BoardController->GetUnitDragOriginalColumn(), OriginalCenter))
        {
            DrawPanel(FLinearColor(0.20f, 0.55f, 1.0f, 0.14f),
                FLinearColor(0.25f, 0.70f, 1.0f, 0.95f),
                OriginalCenter.X - CellWidth * 0.5f, OriginalCenter.Y - CellHeight * 0.5f,
                CellWidth, CellHeight, 3.0f * PixelScale);
            DrawCenteredLabel(TEXT("ORIGEM"), OriginalCenter.X - CellWidth * 0.5f,
                OriginalCenter.Y + CellHeight * 0.28f, CellWidth, CellHeight * 0.2f,
                FLinearColor(0.35f, 0.78f, 1.0f, 1.0f), 0.4f * PixelScale, GEngine->GetSmallFont());
        }
        FVector2D HoverCenter;
        if (GetPlayerCellCenter(BoardController->GetHoveredRow(), BoardController->GetHoveredColumn(), HoverCenter))
        {
            const bool bValid = BoardController->HasValidHoveredCell();
            const FLinearColor Accent = bValid ? FLinearColor(0.25f, 1.0f, 0.45f, 1.0f)
                : FLinearColor(1.0f, 0.25f, 0.18f, 1.0f);
            DrawPanel(FLinearColor(Accent.R, Accent.G, Accent.B, 0.16f), Accent,
                HoverCenter.X - CellWidth * 0.5f, HoverCenter.Y - CellHeight * 0.5f,
                CellWidth, CellHeight, 4.0f * PixelScale);
            DrawCenteredLabel(bValid ? TEXT("MOVER") : TEXT("INVALIDO"),
                HoverCenter.X - CellWidth * 0.5f, HoverCenter.Y - 10.0f * PixelScale,
                CellWidth, 20.0f * PixelScale, Accent, 0.48f * PixelScale, GEngine->GetSmallFont());
        }
    }
}

bool ANSBoardHUD::EnsureVerticalSliceWidget()
{
    if (VerticalSliceWidget) return VerticalSliceWidget->IsVisualTreeReady();
    APlayerController* OwningController = GetOwningPlayerController();
    if (!OwningController) return false;
    VerticalSliceWidget = CreateWidget<UNSBoardHUDWidget>(OwningController, UNSBoardHUDWidget::StaticClass());
    if (!VerticalSliceWidget)
    {
        UE_LOG(LogTemp, Warning, TEXT("UMG_VERTICAL_SLICE_FALLBACK: failed to create root widget"));
        return false;
    }
    VerticalSliceWidget->AddToViewport(0);
    UE_LOG(LogTemp, Display, TEXT("UMG_VERTICAL_SLICE_READY: procedural HUD retained only as -LegacyHUD fallback"));
    return VerticalSliceWidget->IsVisualTreeReady();
}

void ANSBoardHUD::GetSelectableDeckThemes(TArray<ENSDeckTheme>& OutThemes) const
{
    OutThemes.Reset();
    const UGameInstance* GameInstance = GetWorld() ? GetWorld()->GetGameInstance() : nullptr;
    const UNSCardCatalogSubsystem* Catalog = GameInstance
        ? GameInstance->GetSubsystem<UNSCardCatalogSubsystem>() : nullptr;
    if (Catalog) Catalog->GetAvailableDeckThemes(OutThemes);
}

void ANSBoardHUD::UpdateInteractionLayout(const float ViewWidth, const float ViewHeight,
    const bool bDeckSelection)
{
    const ANSBoardGameMode* Mode = GetWorld()
        ? GetWorld()->GetAuthGameMode<ANSBoardGameMode>() : nullptr;
    const FNSBoardScreenLayout Layout = FNSBoardScreenLayout::Calculate(
        ViewWidth, ViewHeight, Mode && Mode->IsUsingFullscreen25DPresentation());
    if (bDeckSelection)
    {
        bLayoutReady = false;
        HandCardHitBoxes.Reset();
        InspectionHitBox = FBox2D(ForceInit);
        DeckOptionHitBoxes.Reset();
        TArray<ENSDeckTheme> Themes;
        GetSelectableDeckThemes(Themes);
        const TArray<FBox2D> OptionBoxes = Layout.GetDeckOptionBoxes(Themes.Num());
        for (int32 Index = 0; Index < Themes.Num() && OptionBoxes.IsValidIndex(Index); ++Index)
            DeckOptionHitBoxes.Add(Themes[Index], OptionBoxes[Index]);
        bDeckOptionsReady = !DeckOptionHitBoxes.IsEmpty();
        return;
    }
    bDeckOptionsReady = false;
    DeckOptionHitBoxes.Reset();
    CachedGridOrigin = Layout.GridOrigin;
    CachedGridCellSize = Layout.CellSize;
    BaseHitBox = Layout.BaseBox;
    if (Mode && Mode->IsUsingFullscreen25DPresentation())
    {
        FBox2D ProjectedBase(ForceInit);
        if (const ANSBoardArenaActor* Arena = Mode->GetVisualArena();
            Arena && Arena->ProjectPlayerBaseBounds(GetOwningPlayerController(), ProjectedBase))
        {
            BaseHitBox = ProjectedBase;
        }
    }
    InspectionHitBox = Layout.InspectionBox;
    if (Mode && Mode->IsScoutingBoard()) HandCardHitBoxes.Reset();
    else HandCardHitBoxes = Layout.HandCards;
    StandingHitBoxes.Reset(8);
    StandingPlayerIndices.Reset(8);
    const float RowInset = 4.0f * Layout.PixelScale;
    const float TitleHeight = 23.0f * Layout.PixelScale;
    const float RowGap = 2.0f * Layout.PixelScale;
    const float AvailableHeight = FMath::Max(1.0f,
        Layout.StandingsBox.GetSize().Y - TitleHeight - RowInset * 2.0f);
    const float RowHeight = FMath::Max(24.0f * Layout.PixelScale,
        (AvailableHeight - RowGap * 7.0f) / 8.0f);
    for (int32 Index = 0; Index < 8; ++Index)
    {
        const FVector2D Min(Layout.StandingsBox.Min.X + RowInset,
            Layout.StandingsBox.Min.Y + TitleHeight + RowInset +
                Index * (RowHeight + RowGap));
        StandingHitBoxes.Add(FBox2D(Min,
            FVector2D(Layout.StandingsBox.Max.X - RowInset,
                Min.Y + RowHeight)));
    }
    if (const ANSMatchGameState* MatchState = GetWorld()
        ? GetWorld()->GetGameState<ANSMatchGameState>() : nullptr)
    {
        TArray<const FNSMatchPlayerData*> OrderedPlayers;
        for (const FNSMatchPlayerData& Player : MatchState->GetMatchPlayers())
            OrderedPlayers.Add(&Player);
        OrderedPlayers.Sort([](const FNSMatchPlayerData& A, const FNSMatchPlayerData& B)
        {
            if (A.bEliminated != B.bEliminated) return !A.bEliminated;
            if (A.RankingPosition != B.RankingPosition) return A.RankingPosition < B.RankingPosition;
            if (A.Health != B.Health) return A.Health > B.Health;
            return A.PlayerIndex < B.PlayerIndex;
        });
        for (const FNSMatchPlayerData* Player : OrderedPlayers)
            if (Player) StandingPlayerIndices.Add(Player->PlayerIndex);
    }
    bLayoutReady = true;
}

bool ANSBoardHUD::HitTestStandingRow(const FVector2D& ScreenPosition,
    int32& OutPlayerIndex) const
{
    if (!bLayoutReady) return false;
    for (int32 Index = 0; Index < StandingHitBoxes.Num(); ++Index)
    {
        if (StandingHitBoxes[Index].IsInside(ScreenPosition))
        {
            OutPlayerIndex = StandingPlayerIndices.IsValidIndex(Index)
                ? StandingPlayerIndices[Index] : Index;
            return true;
        }
    }
    return false;
}

bool ANSBoardHUD::IsMatchHudFactionPanelRemoved() const
{
    return VerticalSliceWidget && VerticalSliceWidget->IsMatchHudFactionPanelRemoved();
}

bool ANSBoardHUD::IsRichInspectionVisible() const
{
    return VerticalSliceWidget && VerticalSliceWidget->IsRichInspectionVisible();
}

bool ANSBoardHUD::HitTestRichInspection(const FVector2D& ScreenPosition) const
{
    return bLayoutReady && InspectionHitBox.bIsValid &&
        IsRichInspectionVisible() && InspectionHitBox.IsInside(ScreenPosition);
}

bool ANSBoardHUD::BlocksWorldInputAt(const FVector2D& ScreenPosition) const
{
    if (!bLayoutReady) return false;
    if (HitTestRichInspection(ScreenPosition)) return true;
    if (HitTestBase(ScreenPosition)) return true;
    int32 HandIndex = INDEX_NONE;
    if (HitTestHandCard(ScreenPosition, HandIndex)) return true;
    int32 StandingIndex = INDEX_NONE;
    return HitTestStandingRow(ScreenPosition, StandingIndex);
}

void ANSBoardHUD::DrawDeckSelectionScreen(const float ViewWidth, const float ViewHeight, const float PixelScale)
{
    bLayoutReady = false;
    HandCardHitBoxes.Reset();

    TArray<ENSDeckTheme> Themes;
    GetSelectableDeckThemes(Themes);
    const FNSBoardScreenLayout Layout = FNSBoardScreenLayout::Calculate(ViewWidth, ViewHeight);
    const TArray<FBox2D> OptionBoxes = Layout.GetDeckOptionBoxes(Themes.Num());
    DeckOptionHitBoxes.Reset();
    for (int32 Index = 0; Index < Themes.Num() && OptionBoxes.IsValidIndex(Index); ++Index)
        DeckOptionHitBoxes.Add(Themes[Index], OptionBoxes[Index]);
    bDeckOptionsReady = !DeckOptionHitBoxes.IsEmpty();

    DrawCenteredLabel(TEXT("ESCOLHA SUA FACÇÃO"), 0.0f, ViewHeight * 0.045f,
        ViewWidth, ViewHeight * 0.065f, BoardPalette::Text,
        1.05f * PixelScale, GEngine->GetMediumFont());
    DrawCenteredLabel(TEXT("A escolha define sua Base, guerreiros e estilo de combate"),
        0.0f, ViewHeight * 0.105f, ViewWidth, ViewHeight * 0.05f,
        BoardPalette::MutedText, 0.62f * PixelScale, GEngine->GetSmallFont());

    float MouseX = -1.0f;
    float MouseY = -1.0f;
    if (APlayerController* PlayerController = GetOwningPlayerController())
        PlayerController->GetMousePosition(MouseX, MouseY);
    const FVector2D MousePosition(MouseX, MouseY);
    UGameInstance* GameInstance = GetWorld() ? GetWorld()->GetGameInstance() : nullptr;
    UNSCardCatalogSubsystem* CardCatalog = GameInstance
        ? GameInstance->GetSubsystem<UNSCardCatalogSubsystem>() : nullptr;
    UNSVisualCatalogSubsystem* VisualCatalog = GameInstance
        ? GameInstance->GetSubsystem<UNSVisualCatalogSubsystem>() : nullptr;

    for (int32 Index = 0; Index < Themes.Num() && OptionBoxes.IsValidIndex(Index); ++Index)
    {
        if (!CardCatalog) break;
        const FNSDeckDefinition* Deck = CardCatalog->FindDeck(Themes[Index]);
        if (!Deck) continue;
        const FBox2D& Box = OptionBoxes[Index];
        const FVector2D Size = Box.GetSize();
        const bool bHovered = Box.IsInside(MousePosition);
        const FLinearColor Accent = VisualCatalog
            ? VisualCatalog->GetBaseVisual(Themes[Index]).Accent
            : FLinearColor(0.66f, 0.76f, 0.78f);
        const FLinearColor Fill(Accent.R * 0.18f, Accent.G * 0.18f,
            Accent.B * 0.18f, 0.98f);
        DrawRect(BoardPalette::Shadow, Box.Min.X + 7.0f * PixelScale,
            Box.Min.Y + 8.0f * PixelScale, Size.X, Size.Y);
        DrawPanel(Fill, bHovered ? FLinearColor::White : Accent,
            Box.Min.X, Box.Min.Y, Size.X, Size.Y,
            (bHovered ? 4.0f : 2.0f) * PixelScale);
        DrawCenteredLabel(Deck->DisplayName.ToUpper(), Box.Min.X, Box.Min.Y + Size.Y * 0.07f,
            Size.X, Size.Y * 0.10f, BoardPalette::Text,
            0.72f * PixelScale, GEngine->GetMediumFont());
        DrawCenteredLabel(TEXT("BASE: ") + Deck->BaseName,
            Box.Min.X, Box.Min.Y + Size.Y * 0.20f, Size.X, Size.Y * 0.07f,
            Accent, 0.50f * PixelScale, GEngine->GetSmallFont());

        TArray<const FNSCardDefinition*> Cards;
        CardCatalog->GetCardsForDeck(Themes[Index], Cards, true);
        int32 Warriors = 0;
        TArray<FString> WarriorNames;
        for (const FNSCardDefinition* Card : Cards)
        {
            if (!Card) continue;
            if (Card->Type == ENSCardType::Warrior)
            {
                ++Warriors;
                if (WarriorNames.Num() < 4) WarriorNames.Add(Card->DisplayName);
            }
        }
        DrawCenteredLabel(FString::Printf(TEXT("%d GUERREIROS"), Warriors),
            Box.Min.X, Box.Min.Y + Size.Y * 0.32f, Size.X, Size.Y * 0.07f,
            BoardPalette::Text, 0.50f * PixelScale, GEngine->GetSmallFont());
        DrawCenteredLabel(FString::Join(WarriorNames, TEXT("\n")),
            Box.Min.X + Size.X * 0.08f, Box.Min.Y + Size.Y * 0.42f,
            Size.X * 0.84f, Size.Y * 0.28f, BoardPalette::MutedText,
            0.46f * PixelScale, GEngine->GetSmallFont());
        const float ButtonWidth = Size.X * 0.70f;
        const float ButtonHeight = Size.Y * 0.11f;
        const float ButtonX = Box.GetCenter().X - ButtonWidth * 0.5f;
        const float ButtonY = Box.Max.Y - ButtonHeight - Size.Y * 0.08f;
        DrawPanel(bHovered ? Accent : FLinearColor(0.08f, 0.09f, 0.09f, 1.0f), Accent,
            ButtonX, ButtonY, ButtonWidth, ButtonHeight, 2.0f * PixelScale);
        DrawCenteredLabel(TEXT("ESCOLHER ESTA FACÇÃO"), ButtonX, ButtonY,
            ButtonWidth, ButtonHeight, BoardPalette::Text,
            0.48f * PixelScale, GEngine->GetSmallFont());
    }
    return;

#if 0 // Replaced two-faction Canvas fallback retained below for historical reference.

    const float Margin = ViewWidth * 0.065f;
    const float Gap = ViewWidth * 0.025f;
    const float PanelTop = ViewHeight * 0.19f;
    const float PanelBottom = ViewHeight * 0.94f;
    const float PanelWidth = (ViewWidth - Margin * 2.0f - Gap) * 0.5f;
    const float PanelHeight = PanelBottom - PanelTop;
    const float PharaohX = Margin;
    const float SteamX = Margin + PanelWidth + Gap;
    PharaohDeckHitBox = FBox2D(FVector2D(PharaohX, PanelTop),
        FVector2D(PharaohX + PanelWidth, PanelTop + PanelHeight));
    SteamDeckHitBox = FBox2D(FVector2D(SteamX, PanelTop),
        FVector2D(SteamX + PanelWidth, PanelTop + PanelHeight));
    bDeckOptionsReady = true;

    DrawCenteredLabel(TEXT("ESCOLHA SUA FACCAO"), 0.0f, ViewHeight * 0.045f,
        ViewWidth, ViewHeight * 0.065f, BoardPalette::Text,
        1.05f * PixelScale, GEngine->GetMediumFont());
    DrawCenteredLabel(TEXT("A escolha define sua Base, Guerreiros e estilo de combate"),
        0.0f, ViewHeight * 0.105f, ViewWidth, ViewHeight * 0.05f,
        BoardPalette::MutedText, 0.62f * PixelScale, GEngine->GetSmallFont());

    float MouseX = -1.0f;
    float MouseY = -1.0f;
    if (APlayerController* PlayerController = GetOwningPlayerController())
    {
        PlayerController->GetMousePosition(MouseX, MouseY);
    }
    const FVector2D MousePosition(MouseX, MouseY);

    auto DrawDeckPanel = [this, PixelScale, PanelWidth, PanelHeight, PanelTop, MousePosition](
        const float X, const ENSDeckTheme Theme, const FString& Title, const FString& BaseName,
        const FString& Style, const TArray<FString>& Warriors, const FLinearColor& Fill,
        const FLinearColor& Accent)
    {
        const FBox2D& HitBox = Theme == ENSDeckTheme::LandsOfPharaoh
            ? PharaohDeckHitBox
            : SteamDeckHitBox;
        const bool bHovered = HitBox.IsInside(MousePosition);
        DrawRect(BoardPalette::Shadow, X + 8.0f * PixelScale, PanelTop + 9.0f * PixelScale,
            PanelWidth, PanelHeight);
        DrawPanel(Fill, bHovered ? FLinearColor::White : Accent, X, PanelTop,
            PanelWidth, PanelHeight, (bHovered ? 5.0f : 3.0f) * PixelScale);

        DrawCenteredLabel(Title, X, PanelTop + PanelHeight * 0.035f, PanelWidth,
            PanelHeight * 0.09f, BoardPalette::Text, 0.92f * PixelScale, GEngine->GetMediumFont());
        DrawCenteredLabel(Style, X, PanelTop + PanelHeight * 0.125f, PanelWidth,
            PanelHeight * 0.055f, Accent, 0.56f * PixelScale, GEngine->GetSmallFont());

        const float BaseBoxX = X + PanelWidth * 0.34f;
        const float BaseBoxY = PanelTop + PanelHeight * 0.20f;
        const float BaseBoxW = PanelWidth * 0.32f;
        const float BaseBoxH = PanelHeight * 0.18f;
        DrawPanel(FLinearColor(0.05f, 0.06f, 0.06f, 0.70f), Accent,
            BaseBoxX, BaseBoxY, BaseBoxW, BaseBoxH, 2.0f * PixelScale);
        if (Theme == ENSDeckTheme::LandsOfPharaoh)
        {
            DrawLine(BaseBoxX + BaseBoxW * 0.15f, BaseBoxY + BaseBoxH * 0.82f,
                BaseBoxX + BaseBoxW * 0.50f, BaseBoxY + BaseBoxH * 0.18f, Accent, 4.0f * PixelScale);
            DrawLine(BaseBoxX + BaseBoxW * 0.50f, BaseBoxY + BaseBoxH * 0.18f,
                BaseBoxX + BaseBoxW * 0.85f, BaseBoxY + BaseBoxH * 0.82f, Accent, 4.0f * PixelScale);
            DrawRect(Accent, BaseBoxX + BaseBoxW * 0.12f, BaseBoxY + BaseBoxH * 0.80f,
                BaseBoxW * 0.76f, 4.0f * PixelScale);
        }
        else
        {
            DrawRect(Accent, BaseBoxX + BaseBoxW * 0.18f, BaseBoxY + BaseBoxH * 0.37f,
                BaseBoxW * 0.64f, BaseBoxH * 0.46f);
            DrawRect(Accent, BaseBoxX + BaseBoxW * 0.56f, BaseBoxY + BaseBoxH * 0.12f,
                BaseBoxW * 0.14f, BaseBoxH * 0.34f);
            DrawRect(BoardPalette::Background, BaseBoxX + BaseBoxW * 0.31f,
                BaseBoxY + BaseBoxH * 0.56f, BaseBoxW * 0.16f, BaseBoxH * 0.27f);
        }
        DrawCenteredLabel(BaseName, X, PanelTop + PanelHeight * 0.38f, PanelWidth,
            PanelHeight * 0.055f, BoardPalette::MutedText,
            0.52f * PixelScale, GEngine->GetSmallFont());

        DrawText(TEXT("15 GUERREIROS  |  POOL INFINITO"), Accent,
            X + PanelWidth * 0.09f, PanelTop + PanelHeight * 0.46f,
            GEngine->GetSmallFont(), 0.56f * PixelScale, false);
        for (int32 Index = 0; Index < Warriors.Num(); ++Index)
        {
            DrawText(FString::Printf(TEXT("%d. %s"), Index + 1, *Warriors[Index]),
                BoardPalette::Text, X + PanelWidth * 0.11f,
                PanelTop + PanelHeight * (0.515f + Index * 0.047f),
                GEngine->GetSmallFont(), 0.55f * PixelScale, false);
        }
        DrawText(TEXT("POOL ATIVO: 100% GUERREIROS"), BoardPalette::MutedText,
            X + PanelWidth * 0.09f, PanelTop + PanelHeight * 0.775f,
            GEngine->GetSmallFont(), 0.54f * PixelScale, false);
        DrawText(TEXT("RARIDADES 55 / 28 / 13 / 4  |  MÃO: 5"), BoardPalette::MutedText,
            X + PanelWidth * 0.09f, PanelTop + PanelHeight * 0.825f,
            GEngine->GetSmallFont(), 0.54f * PixelScale, false);

        const float ButtonX = X + PanelWidth * 0.20f;
        const float ButtonY = PanelTop + PanelHeight * 0.875f;
        const float ButtonW = PanelWidth * 0.60f;
        const float ButtonH = PanelHeight * 0.075f;
        DrawPanel(bHovered ? Accent : FLinearColor(0.08f, 0.09f, 0.09f, 1.0f),
            Accent, ButtonX, ButtonY, ButtonW, ButtonH, 2.0f * PixelScale);
        DrawCenteredLabel(TEXT("ESCOLHER ESTA FACCAO"), ButtonX, ButtonY, ButtonW, ButtonH,
            BoardPalette::Text, 0.62f * PixelScale, GEngine->GetSmallFont());
    };

    DrawDeckPanel(PharaohX, ENSDeckTheme::LandsOfPharaoh,
        TEXT("TERRAS DO FARAÓ"), TEXT("BASE: PIRÂMIDE INCOMPLETA"),
        TEXT("VELOCIDADE  •  MAGIA  •  CONTROLE"),
        { TEXT("Assassina de Bastet"), TEXT("Guarda Medjay"), TEXT("Sacerdote de Rá"),
          TEXT("Carruagem do Deserto"), TEXT("Arqueiro do Nilo") },
        FLinearColor(0.19f, 0.12f, 0.035f, 1.0f), FLinearColor(0.95f, 0.69f, 0.18f, 1.0f));
    DrawDeckPanel(SteamX, ENSDeckTheme::SteamAge,
        TEXT("ERA DO VAPOR"), TEXT("BASE: CASA DE MÁQUINAS"),
        TEXT("ARMADURA  •  PRESSÃO  •  ARTILHARIA"),
        { TEXT("Operário das Caldeiras"), TEXT("Fuzileiro de Pressão"), TEXT("Soldador Blindado"),
          TEXT("Guarda-Chaves"), TEXT("Colosso a Carvão") },
        FLinearColor(0.075f, 0.105f, 0.115f, 1.0f), FLinearColor(0.28f, 0.76f, 0.84f, 1.0f));
#endif
}

bool ANSBoardHUD::HitTestDeckOption(const FVector2D& ScreenPosition, ENSDeckTheme& OutDeckTheme) const
{
    OutDeckTheme = ENSDeckTheme::None;
    if (!bDeckOptionsReady) return false;
    for (const TPair<ENSDeckTheme, FBox2D>& Option : DeckOptionHitBoxes)
    {
        if (!Option.Value.IsInside(ScreenPosition)) continue;
        OutDeckTheme = Option.Key;
        return true;
    }
    return false;
}

bool ANSBoardHUD::GetDeckOptionCenter(const ENSDeckTheme DeckTheme, FVector2D& OutCenter) const
{
    if (!bDeckOptionsReady || DeckTheme == ENSDeckTheme::None)
    {
        return false;
    }
    const FBox2D* OptionBox = DeckOptionHitBoxes.Find(DeckTheme);
    if (!OptionBox || !OptionBox->bIsValid) return false;
    OutCenter = OptionBox->GetCenter();
    return true;
}

bool ANSBoardHUD::HitTestHandCard(const FVector2D& ScreenPosition, int32& OutHandIndex) const
{
    const ANSBoardGameMode* Mode = GetWorld()
        ? GetWorld()->GetAuthGameMode<ANSBoardGameMode>() : nullptr;
    if (Mode && Mode->IsScoutingBoard())
    {
        OutHandIndex = INDEX_NONE;
        return false;
    }
    for (int32 CardIndex = 0; CardIndex < HandCardHitBoxes.Num(); ++CardIndex)
    {
        if (HandCardHitBoxes[CardIndex].IsInside(ScreenPosition))
        {
            OutHandIndex = CardIndex;
            return true;
        }
    }
    OutHandIndex = INDEX_NONE;
    return false;
}

bool ANSBoardHUD::HitTestPlayerCell(const FVector2D& ScreenPosition, int32& OutRow, int32& OutColumn) const
{
    return HitTestBoardCell(ScreenPosition, OutRow, OutColumn) &&
        OutColumn < NSBoardGrid::PlayerColumns;
}

bool ANSBoardHUD::HitTestBoardCell(const FVector2D& ScreenPosition, int32& OutRow,
    int32& OutColumn) const
{
    const ANSBoardGameMode* Mode = GetWorld()
        ? GetWorld()->GetAuthGameMode<ANSBoardGameMode>() : nullptr;
    if (Mode && Mode->IsUsingFullscreen25DPresentation())
    {
        const ANSBoardArenaActor* Arena = Mode->GetVisualArena();
        return Arena && Arena->ScreenToBoardCell(GetOwningPlayerController(),
            ScreenPosition, OutRow, OutColumn);
    }
    if (!bLayoutReady || CachedGridCellSize.X <= 0.0f || CachedGridCellSize.Y <= 0.0f)
    {
        return false;
    }

    const FVector2D LocalPosition = ScreenPosition - CachedGridOrigin;
    OutColumn = FMath::FloorToInt(LocalPosition.X / CachedGridCellSize.X);
    OutRow = FMath::FloorToInt(LocalPosition.Y / CachedGridCellSize.Y);
    return OutColumn >= 0 && OutColumn < NSBoardGrid::TotalColumns &&
        OutRow >= 0 && OutRow < NSBoardGrid::Rows;
}

bool ANSBoardHUD::GetHandCardCenter(const int32 HandIndex, FVector2D& OutCenter) const
{
    if (!HandCardHitBoxes.IsValidIndex(HandIndex))
    {
        return false;
    }
    OutCenter = HandCardHitBoxes[HandIndex].GetCenter();
    return true;
}

bool ANSBoardHUD::GetPlayerCellCenter(const int32 Row, const int32 Column, FVector2D& OutCenter) const
{
    return Column < NSBoardGrid::PlayerColumns && GetBoardCellCenter(Row, Column, OutCenter);
}

bool ANSBoardHUD::GetBoardCellCenter(const int32 Row, const int32 Column,
    FVector2D& OutCenter) const
{
    if (!bLayoutReady || Column < 0 || Column >= NSBoardGrid::TotalColumns ||
        Row < 0 || Row >= NSBoardGrid::Rows)
    {
        return false;
    }
    const ANSBoardGameMode* Mode = GetWorld()
        ? GetWorld()->GetAuthGameMode<ANSBoardGameMode>() : nullptr;
    if (Mode && Mode->IsUsingFullscreen25DPresentation())
    {
        const ANSBoardArenaActor* Arena = Mode->GetVisualArena();
        return Arena && Arena->ProjectBoardPositionToScreen(GetOwningPlayerController(),
            FVector2D(Column, Row), OutCenter);
    }
    OutCenter = CachedGridOrigin + FVector2D(
        (static_cast<float>(Column) + 0.5f) * CachedGridCellSize.X,
        (static_cast<float>(Row) + 0.5f) * CachedGridCellSize.Y);
    return true;
}

bool ANSBoardHUD::HitTestBase(const FVector2D& ScreenPosition) const
{
    return bLayoutReady && BaseHitBox.bIsValid && BaseHitBox.IsInside(ScreenPosition);
}

bool ANSBoardHUD::GetBaseCenter(FVector2D& OutCenter) const
{
    if (!bLayoutReady || !BaseHitBox.bIsValid) return false;
    OutCenter = BaseHitBox.GetCenter();
    return true;
}

void ANSBoardHUD::DrawBoardUnits(const float GridX, const float GridY,
    const float CellWidth, const float CellHeight, const float PixelScale)
{
    if (!GetWorld())
    {
        return;
    }

    static const FLinearColor WarriorColors[5] =
    {
        FLinearColor(0.86f, 0.32f, 0.24f, 1.0f), FLinearColor(0.95f, 0.61f, 0.20f, 1.0f),
        FLinearColor(0.35f, 0.64f, 0.92f, 1.0f), FLinearColor(0.74f, 0.33f, 0.85f, 1.0f),
        FLinearColor(0.32f, 0.78f, 0.48f, 1.0f)
    };

    const ANSBoardGameMode* BoardGameMode = GetWorld()->GetAuthGameMode<ANSBoardGameMode>();
    const UNSCombatCoordinatorComponent* Coordinator = BoardGameMode
        ? BoardGameMode->GetPresentedCombatCoordinator() : nullptr;
    TArray<ANSBoardUnit*> Units;
    if (Coordinator) Coordinator->GetUnits(Units);
    for (const ANSBoardUnit* Unit : Units)
    {
        if (!Unit) continue;
        const float CenterX = GridX + (Unit->GetVisualColumn() + 0.5f) * CellWidth;
        const float CenterY = GridY + (Unit->GetVisualRow() + 0.5f) * CellHeight;
        const float StandardUnitSize = FMath::Min(CellWidth, CellHeight) * 0.58f;
        const float UnitSize = Unit->GetUnitKind() == ENSBoardUnitKind::Soldier
            ? StandardUnitSize * 0.54f
            : StandardUnitSize;
        FLinearColor BodyColor;
        if (Unit->GetUnitTeam() == ENSBoardUnitTeam::Enemy)
        {
            BodyColor = FLinearColor(0.84f, 0.20f, 0.14f, 1.0f);
        }
        else if (Unit->GetUnitKind() == ENSBoardUnitKind::Soldier)
        {
            BodyColor = BoardPalette::SoldierAccent;
        }
        else
        {
            BodyColor = WarriorColors[FMath::Clamp(Unit->GetVariant() - 1, 0, 4)];
        }

        if (!Unit->IsUnitAlive())
        {
            BodyColor.A = 0.30f;
        }
        if (Unit->GetUnitKind() == ENSBoardUnitKind::Soldier)
        {
            DrawUnitFigure(CenterX, CenterY, UnitSize, BodyColor,
                Unit->GetFormationIndex() % 2 + 1,
                Unit->GetUnitTeam() == ENSBoardUnitTeam::Enemy, false, PixelScale);
        }
        else
        {
            DrawUnitFigure(CenterX, CenterY, UnitSize, BodyColor, Unit->GetVariant(),
                Unit->GetUnitTeam() == ENSBoardUnitTeam::Enemy, false, PixelScale);
        }

        const float HealthBarWidth = UnitSize * 0.82f;
        const float HealthBarHeight = FMath::Max(3.0f * PixelScale, UnitSize * 0.08f);
        const float HealthBarX = CenterX - HealthBarWidth * 0.5f;
        const float HealthBarY = CenterY - UnitSize * 0.64f;
        DrawRect(BoardPalette::Background, HealthBarX, HealthBarY, HealthBarWidth, HealthBarHeight);
        const float HealthRatio = Unit->GetMaxHealth() > 0.0f ? Unit->GetHealth() / Unit->GetMaxHealth() : 0.0f;
        DrawRect(Unit->GetUnitTeam() == ENSBoardUnitTeam::Enemy ? BoardPalette::EnemyAccent : BoardPalette::HealthHigh,
            HealthBarX + PixelScale, HealthBarY + PixelScale,
            FMath::Max(0.0f, (HealthBarWidth - 2.0f * PixelScale) * HealthRatio),
            FMath::Max(1.0f, HealthBarHeight - 2.0f * PixelScale));

        if (Unit->GetShield() > 0.0f)
        {
            DrawRect(FLinearColor(0.25f, 0.78f, 1.0f, 1.0f), HealthBarX,
                HealthBarY + HealthBarHeight + 2.0f * PixelScale,
                HealthBarWidth * FMath::Clamp(Unit->GetShield() / 60.0f, 0.12f, 1.0f),
                FMath::Max(2.0f * PixelScale, HealthBarHeight * 0.55f));
        }

        if (Unit->GetUnitKind() == ENSBoardUnitKind::Warrior)
        {
            FString RoleLabel = TEXT("BRUISER");
            switch (Unit->GetCombatRole())
            {
            case ENSCombatRole::Tank: RoleLabel = TEXT("TANK"); break;
            case ENSCombatRole::Assassin: RoleLabel = TEXT("ASSASSINO"); break;
            case ENSCombatRole::Ranged: RoleLabel = TEXT("DISTANCIA"); break;
            case ENSCombatRole::Support: RoleLabel = TEXT("SUPORTE"); break;
            case ENSCombatRole::Disruptor: RoleLabel = TEXT("CONTROLE"); break;
            case ENSCombatRole::AntiTank: RoleLabel = TEXT("ANTI-TANK"); break;
            default: break;
            }
            FString StatusLabel;
            if (Unit->IsRooted()) StatusLabel = TEXT(" | ROOT");
            else if (Unit->IsSlowed()) StatusLabel = TEXT(" | LENTO");
            DrawCenteredLabel(FString::Printf(TEXT("NV %d | %s%s"), Unit->GetUnitLevel(),
                *RoleLabel, *StatusLabel),
                CenterX - UnitSize * 0.42f, CenterY + UnitSize * 0.40f,
                UnitSize * 0.84f, UnitSize * 0.25f, BoardPalette::Text,
                0.30f * PixelScale, GEngine->GetSmallFont());
        }

        if (!Unit->IsUnitAlive())
        {
            DrawLine(CenterX - UnitSize * 0.36f, CenterY - UnitSize * 0.36f,
                CenterX + UnitSize * 0.36f, CenterY + UnitSize * 0.36f,
                BoardPalette::EnemyAccent, 3.0f * PixelScale);
            DrawLine(CenterX + UnitSize * 0.36f, CenterY - UnitSize * 0.36f,
                CenterX - UnitSize * 0.36f, CenterY + UnitSize * 0.36f,
                BoardPalette::EnemyAccent, 3.0f * PixelScale);
        }
    }
}

void ANSBoardHUD::DrawUnitFigure(const float CenterX, const float CenterY, const float Size,
    const FLinearColor& BodyColor, const int32 Variant, const bool bEnemy, const bool bGhost,
    const float PixelScale)
{
    const float Stroke = FMath::Max(2.0f * PixelScale, Size * 0.09f);
    const float HeadSize = Size * 0.25f;
    const float HeadX = CenterX - HeadSize * 0.5f;
    const float HeadY = CenterY - Size * 0.43f;
    DrawRect(BodyColor, HeadX, HeadY, HeadSize, HeadSize);

    const float NeckY = HeadY + HeadSize;
    const float HipY = CenterY + Size * 0.18f;
    DrawLine(CenterX, NeckY, CenterX, HipY, BodyColor, Stroke);
    DrawLine(CenterX, CenterY - Size * 0.05f,
        CenterX - Size * 0.30f, CenterY + Size * (Variant % 2 == 0 ? 0.02f : 0.10f), BodyColor, Stroke);
    DrawLine(CenterX, CenterY - Size * 0.05f,
        CenterX + Size * 0.30f, CenterY - Size * (Variant % 2 == 0 ? 0.10f : 0.01f), BodyColor, Stroke);
    DrawLine(CenterX, HipY, CenterX - Size * 0.24f, CenterY + Size * 0.46f, BodyColor, Stroke);
    DrawLine(CenterX, HipY, CenterX + Size * 0.25f, CenterY + Size * 0.43f, BodyColor, Stroke);

    if (Variant == 2 || Variant == 5)
    {
        DrawLine(CenterX + Size * 0.29f, CenterY - Size * 0.12f,
            CenterX + Size * 0.43f, CenterY - Size * 0.38f,
            bEnemy ? BoardPalette::EnemyAccent : BoardPalette::BaseAccent, Stroke * 0.65f);
    }
    if (Variant == 3)
    {
        DrawPanel(FLinearColor(0.12f, 0.18f, 0.22f, bGhost ? 0.35f : 0.90f), BodyColor,
            CenterX - Size * 0.45f, CenterY - Size * 0.12f,
            Size * 0.24f, Size * 0.38f, FMath::Max(1.0f, PixelScale));
    }
    if (Variant == 4)
    {
        DrawLine(CenterX - Size * 0.12f, HeadY,
            CenterX - Size * 0.28f, HeadY - Size * 0.14f, BodyColor, Stroke * 0.65f);
        DrawLine(CenterX + Size * 0.12f, HeadY,
            CenterX + Size * 0.28f, HeadY - Size * 0.14f, BodyColor, Stroke * 0.65f);
    }
}

void ANSBoardHUD::DrawMatchStatus(const ANSMatchGameState* MatchState, const float X, const float Y,
    const float Width, const float Height, const float PixelScale)
{
    DrawRect(BoardPalette::Shadow, X + 3.0f * PixelScale, Y + 3.0f * PixelScale, Width, Height);
    DrawPanel(BoardPalette::UiPanel, BoardPalette::UiBorder, X, Y, Width, Height, 2.0f * PixelScale);

    if (!MatchState)
    {
        DrawCenteredLabel(TEXT("INICIANDO PARTIDA"), X, Y, Width, Height,
            BoardPalette::MutedText, 0.62f * PixelScale, GEngine->GetSmallFont());
        return;
    }

    FString PhaseLabel;
    FLinearColor PhaseColor = BoardPalette::Text;
    switch (MatchState->GetMatchPhase())
    {
    case ENSMatchPhase::DeckSelection:
        PhaseLabel = TEXT("ESCOLHA DE FACCAO");
        PhaseColor = BoardPalette::MutedText;
        break;
    case ENSMatchPhase::Doctrine:
        PhaseLabel = TEXT("DOUTRINA");
        PhaseColor = FLinearColor(0.36f, 0.74f, 0.82f, 1.0f);
        break;
    case ENSMatchPhase::Preparation:
        PhaseLabel = TEXT("PREPARAÇÃO");
        PhaseColor = BoardPalette::BaseAccent;
        break;
    case ENSMatchPhase::Combat:
        PhaseLabel = TEXT("COMBATE");
        PhaseColor = BoardPalette::EnemyAccent;
        break;
    case ENSMatchPhase::Resolution:
        PhaseLabel = TEXT("RESULTADO");
        PhaseColor = BoardPalette::SoldierAccent;
        break;
    case ENSMatchPhase::MatchSetup:
        PhaseLabel = TEXT("CONFIGURANDO PARTIDA");
        PhaseColor = BoardPalette::MutedText;
        break;
    case ENSMatchPhase::PreCombat:
        PhaseLabel = TEXT("PRÉ-COMBATE");
        PhaseColor = BoardPalette::EnemyAccent;
        break;
    case ENSMatchPhase::BaseRankingResolution:
        PhaseLabel = TEXT("BASE E CLASSIFICAÇÃO");
        PhaseColor = BoardPalette::SoldierAccent;
        break;
    case ENSMatchPhase::PostRound:
        PhaseLabel = TEXT("PÓS-RODADA");
        PhaseColor = BoardPalette::BaseAccent;
        break;
    case ENSMatchPhase::MatchEnded:
        PhaseLabel = TEXT("FIM DA PARTIDA");
        PhaseColor = BoardPalette::BaseAccent;
        break;
    default:
        PhaseLabel = TEXT("PARTIDA");
        break;
    }

    const FString RoundLabel = FString::Printf(TEXT("RODADA %d   |   %d VIVOS"),
        MatchState->GetRoundNumber(), MatchState->CountAlivePlayers());
    const FString TimerLabel = FString::Printf(TEXT("%s   %02d"), *PhaseLabel,
        FMath::CeilToInt(MatchState->GetRemainingPhaseTime()));

    FString RivalLabel = TEXT("PRÓXIMO ADVERSÁRIO: OCULTO");
    const int32 OpponentIndex = MatchState->GetCurrentOpponentIndex();
    const TArray<FNSMatchPlayerData>& Players = MatchState->GetMatchPlayers();
    if (MatchState->IsCurrentOpponentRevealed() && MatchState->IsCurrentOpponentGhost())
    {
        RivalLabel = TEXT("CÓPIA DE COMBATE");
    }
    else if (MatchState->IsCurrentOpponentRevealed() && Players.IsValidIndex(OpponentIndex))
    {
        RivalLabel = FString::Printf(TEXT("VS %s"), *Players[OpponentIndex].DisplayName.ToString());
    }

    DrawCenteredLabel(RoundLabel, X, Y, Width * 0.30f, Height,
        BoardPalette::Text, 0.56f * PixelScale, GEngine->GetSmallFont());
    DrawCenteredLabel(TimerLabel, X + Width * 0.30f, Y, Width * 0.40f, Height,
        PhaseColor, 0.66f * PixelScale, GEngine->GetSmallFont());
    DrawCenteredLabel(RivalLabel, X + Width * 0.70f, Y, Width * 0.30f, Height,
        BoardPalette::MutedText, 0.50f * PixelScale, GEngine->GetSmallFont());
}

void ANSBoardHUD::DrawPlayerStandings(const ANSMatchGameState* MatchState, const float X, const float Y,
    const float Width, const float Height, const float PixelScale)
{
    DrawRect(BoardPalette::Shadow, X + 4.0f * PixelScale, Y + 5.0f * PixelScale, Width, Height);
    DrawPanel(BoardPalette::UiPanel, BoardPalette::UiBorder, X, Y, Width, Height, 2.0f * PixelScale);

    const float TitleHeight = 20.0f * PixelScale;
    DrawCenteredLabel(TEXT("REDE"), X, Y, Width, TitleHeight,
        BoardPalette::MutedText, 0.42f * PixelScale, GEngine->GetSmallFont());

    if (!MatchState)
    {
        return;
    }

    const TArray<FNSMatchPlayerData>& Players = MatchState->GetMatchPlayers();
    const float RowHeight = (Height - TitleHeight - 5.0f * PixelScale) / 8.0f;
    const int32 OpponentIndex = MatchState->IsCurrentOpponentRevealed() &&
        !MatchState->IsCurrentOpponentGhost() ? MatchState->GetCurrentOpponentIndex() : INDEX_NONE;
    for (int32 SlotIndex = 0; SlotIndex < 8; ++SlotIndex)
    {
        const float RowX = X + 3.0f * PixelScale;
        const float RowY = Y + TitleHeight + SlotIndex * RowHeight;
        const float RowWidth = Width - 6.0f * PixelScale;
        const float InnerRowHeight = RowHeight - 2.0f * PixelScale;

        if (!Players.IsValidIndex(SlotIndex))
        {
            DrawPanel(BoardPalette::Background, BoardPalette::UiBorder, RowX, RowY,
                RowWidth, InnerRowHeight, 1.0f * PixelScale);
            continue;
        }

        const FNSMatchPlayerData& Player = Players[SlotIndex];
        FLinearColor RowFill(0.055f, 0.065f, 0.070f, 1.0f);
        FLinearColor RowBorder = BoardPalette::UiBorder;
        if (Player.bLocalPlayer)
        {
            RowFill = FLinearColor(0.12f, 0.13f, 0.08f, 1.0f);
            RowBorder = BoardPalette::BaseAccent;
        }
        if (Player.PlayerIndex == OpponentIndex)
        {
            RowFill = FLinearColor(0.16f, 0.065f, 0.055f, 1.0f);
            RowBorder = BoardPalette::EnemyAccent;
        }
        if (Player.bEliminated)
        {
            RowFill = FLinearColor(0.025f, 0.028f, 0.030f, 1.0f);
            RowBorder = FLinearColor(0.20f, 0.21f, 0.21f, 1.0f);
        }

        DrawPanel(RowFill, RowBorder, RowX, RowY, RowWidth, InnerRowHeight, 1.0f * PixelScale);

        const float PortraitSize = FMath::Min(InnerRowHeight - 6.0f * PixelScale, RowWidth * 0.31f);
        const float PortraitX = RowX + 3.0f * PixelScale;
        const float PortraitY = RowY + (InnerRowHeight - PortraitSize) * 0.5f;
        const FLinearColor PortraitColor = Player.bEliminated
            ? FLinearColor(0.12f, 0.12f, 0.12f, 1.0f)
            : FLinearColor(Player.PortraitColor);
        DrawPanel(PortraitColor, RowBorder, PortraitX, PortraitY, PortraitSize, PortraitSize, 1.0f * PixelScale);

        const float EyeSize = FMath::Max(1.0f, 2.0f * PixelScale);
        DrawRect(BoardPalette::Ink, PortraitX + PortraitSize * 0.26f, PortraitY + PortraitSize * 0.35f,
            EyeSize, EyeSize);
        DrawRect(BoardPalette::Ink, PortraitX + PortraitSize * 0.66f, PortraitY + PortraitSize * 0.35f,
            EyeSize, EyeSize);
        DrawRect(BoardPalette::Ink, PortraitX + PortraitSize * 0.31f, PortraitY + PortraitSize * 0.69f,
            PortraitSize * 0.38f, EyeSize);

        const float TextX = PortraitX + PortraitSize + 4.0f * PixelScale;
        const float TextWidth = RowX + RowWidth - TextX - 3.0f * PixelScale;
        const FString ShortName = Width < 90.0f * PixelScale
            ? (Player.bLocalPlayer ? TEXT("VOCÊ") : FString::Printf(TEXT("J%d"), Player.PlayerIndex + 1))
            : FString::Printf(TEXT("P%d"), Player.PlayerIndex + 1);
        DrawCenteredLabel(ShortName, TextX, RowY + 2.0f * PixelScale, TextWidth, InnerRowHeight * 0.42f,
            Player.bEliminated ? BoardPalette::MutedText : BoardPalette::Text,
            0.38f * PixelScale, GEngine->GetSmallFont());

        const float HealthBarY = RowY + InnerRowHeight * 0.57f;
        const float HealthBarHeight = FMath::Max(5.0f * PixelScale, InnerRowHeight * 0.17f);
        DrawRect(BoardPalette::Background, TextX, HealthBarY, TextWidth, HealthBarHeight);
        const float HealthRatio = static_cast<float>(Player.Health) / 100.0f;
        const FLinearColor HealthColor = Player.Health > 60
            ? BoardPalette::HealthHigh
            : (Player.Health > 30 ? BoardPalette::HealthMedium : BoardPalette::HealthLow);
        DrawRect(HealthColor, TextX + PixelScale, HealthBarY + PixelScale,
            FMath::Max(0.0f, (TextWidth - 2.0f * PixelScale) * HealthRatio),
            FMath::Max(1.0f, HealthBarHeight - 2.0f * PixelScale));
        DrawCenteredLabel(FString::FromInt(Player.Health), TextX, HealthBarY - 1.0f * PixelScale,
            TextWidth, HealthBarHeight, BoardPalette::Text, 0.32f * PixelScale, GEngine->GetSmallFont());

        if (Player.bEliminated)
        {
            DrawLine(PortraitX, PortraitY, PortraitX + PortraitSize, PortraitY + PortraitSize,
                BoardPalette::EnemyAccent, 2.0f * PixelScale);
            DrawLine(PortraitX + PortraitSize, PortraitY, PortraitX, PortraitY + PortraitSize,
                BoardPalette::EnemyAccent, 2.0f * PixelScale);
        }
    }
}

void ANSBoardHUD::DrawPanel(const FLinearColor& FillColor, const FLinearColor& BorderColor,
    const float X, const float Y, const float Width, const float Height, const float BorderThickness)
{
    DrawRect(BorderColor, X, Y, Width, Height);
    if (FillColor.A > 0.0f && Width > BorderThickness * 2.0f && Height > BorderThickness * 2.0f)
    {
        DrawRect(FillColor, X + BorderThickness, Y + BorderThickness,
            Width - BorderThickness * 2.0f, Height - BorderThickness * 2.0f);
    }
}

void ANSBoardHUD::DrawCenteredLabel(const FString& Label, const float X, const float Y, const float Width, const float Height,
    const FLinearColor& Color, const float Scale, UFont* Font)
{
    UFont* UseFont = Font ? Font : GEngine->GetSmallFont();
    float TextWidth = 0.0f;
    float TextHeight = 0.0f;
    GetTextSize(Label, TextWidth, TextHeight, UseFont, Scale);
    DrawText(Label, Color, X + (Width - TextWidth) * 0.5f, Y + (Height - TextHeight) * 0.5f,
        UseFont, Scale, false);
}

void ANSBoardHUD::DrawTerrainDetails(const float X, const float Y, const float Width, const float Height, const float PixelScale)
{
    const float PathHeight = FMath::Max(8.0f * PixelScale, Height * 0.09f);
    DrawRect(BoardPalette::Path, X, Y + Height * 0.47f, Width, PathHeight);

    for (int32 Detail = 0; Detail < 22; ++Detail)
    {
        const uint32 Hash = static_cast<uint32>(Detail * 2654435761u);
        const float DetailX = X + 10.0f * PixelScale + static_cast<float>(Hash % 89u) / 89.0f * FMath::Max(1.0f, Width - 20.0f * PixelScale);
        const float DetailY = Y + 10.0f * PixelScale + static_cast<float>((Hash >> 8u) % 83u) / 83.0f * FMath::Max(1.0f, Height - 20.0f * PixelScale);
        const FLinearColor Color = Detail % 3 == 0 ? BoardPalette::GrassLight : BoardPalette::SlotA;
        DrawRect(Color, FMath::FloorToFloat(DetailX), FMath::FloorToFloat(DetailY),
            (2.0f + Detail % 2) * PixelScale, (2.0f + (Detail + 1) % 2) * PixelScale);
    }
}
