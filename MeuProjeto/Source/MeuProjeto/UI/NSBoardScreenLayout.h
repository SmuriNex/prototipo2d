#pragma once

#include "CoreMinimal.h"
#include "Board/NSBoardGrid.h"

struct FNSBoardScreenLayout
{
    float ViewWidth = 1280.0f;
    float ViewHeight = 720.0f;
    float PixelScale = 1.0f;
    bool bFullscreenArenaOverlay = false;
    FBox2D ArenaBox;
    FBox2D StatusBox;
    FBox2D StandingsBox;
    FBox2D HandBox;
    FBox2D BaseBox;
    FBox2D DeckPileBox;
    FBox2D InfoRailBox;
    FBox2D SynergyBox;
    FBox2D InspectionBox;
    FVector2D GridOrigin = FVector2D::ZeroVector;
    FVector2D CellSize = FVector2D::ZeroVector;
    TArray<FBox2D> HandCards;

    static FNSBoardScreenLayout CalculateFullscreenOverlay(const float Width, const float Height)
    {
        FNSBoardScreenLayout Result;
        Result.ViewWidth = FMath::Max(1.0f, Width);
        Result.ViewHeight = FMath::Max(1.0f, Height);
        Result.PixelScale = FMath::Clamp(Result.ViewHeight / 720.0f, 1.0f, 1.5f);
        Result.bFullscreenArenaOverlay = true;

        // The arena is the viewport. Every remaining rectangle describes only
        // a local HUD island layered above it; none reduces the world view.
        Result.ArenaBox = FBox2D(FVector2D::ZeroVector,
            FVector2D(Result.ViewWidth, Result.ViewHeight));
        const float Safe = FMath::Clamp(Result.ViewWidth * 0.012f,
            12.0f * Result.PixelScale, 24.0f * Result.PixelScale);
        const float Gap = 10.0f * Result.PixelScale;
        const float StatusHeight = 52.0f * Result.PixelScale;
        const float StatusWidth = FMath::Clamp(Result.ViewWidth * 0.57f,
            650.0f * Result.PixelScale, Result.ViewWidth - Safe * 2.0f);
        Result.StatusBox = FBox2D(
            FVector2D((Result.ViewWidth - StatusWidth) * 0.5f, Safe),
            FVector2D((Result.ViewWidth + StatusWidth) * 0.5f, Safe + StatusHeight));

        const float SideWidth = FMath::Clamp(Result.ViewWidth * 0.135f,
            178.0f * Result.PixelScale, 245.0f * Result.PixelScale);
        const float SynergyHeight = FMath::Clamp(Result.ViewHeight * 0.22f,
            150.0f * Result.PixelScale, 210.0f * Result.PixelScale);
        Result.SynergyBox = FBox2D(
            FVector2D(Result.ViewWidth - Safe - SideWidth,
                Result.ViewHeight - Safe - SynergyHeight),
            FVector2D(Result.ViewWidth - Safe, Result.ViewHeight - Safe));
        Result.InfoRailBox = Result.SynergyBox;

        const float StandingsTop = Safe + StatusHeight + Gap;
        const float StandingsBottom = Result.SynergyBox.Min.Y - Gap;
        Result.StandingsBox = FBox2D(
            FVector2D(Safe, StandingsTop),
            FVector2D(Safe + SideWidth,
                FMath::Max(StandingsTop + 240.0f * Result.PixelScale, StandingsBottom)));

        const float HandHeight = FMath::Clamp(Result.ViewHeight * 0.235f,
            172.0f * Result.PixelScale, 225.0f * Result.PixelScale);
        const float HandWidth = FMath::Min(
            FMath::Clamp(Result.ViewWidth * 0.56f,
                720.0f * Result.PixelScale, 1000.0f * Result.PixelScale),
            Result.SynergyBox.Min.X - Safe * 2.0f - Gap);
        const float HandLeft = FMath::Max(Safe,
            (Result.ViewWidth - HandWidth) * 0.5f);
        Result.HandBox = FBox2D(
            FVector2D(HandLeft, Result.ViewHeight - Safe - HandHeight),
            FVector2D(HandLeft + HandWidth, Result.ViewHeight - Safe));
        const float HandHeaderHeight = 40.0f * Result.PixelScale;
        float CardHeight = FMath::Clamp(HandHeight - HandHeaderHeight -
            10.0f * Result.PixelScale, 104.0f * Result.PixelScale,
            HandHeight * 0.76f);
        float CardWidth = CardHeight * 0.72f;
        const float CardGap = 9.0f * Result.PixelScale;
        const float AvailableCardsWidth = Result.HandBox.GetSize().X - 28.0f * Result.PixelScale;
        const float DesiredCardsWidth = CardWidth * 5.0f + CardGap * 4.0f;
        if (DesiredCardsWidth > AvailableCardsWidth)
        {
            CardWidth = FMath::Max(48.0f,
                (AvailableCardsWidth - CardGap * 4.0f) / 5.0f);
            CardHeight = CardWidth / 0.72f;
        }
        const float CardsWidth = CardWidth * 5.0f + CardGap * 4.0f;
        const float CardsStartX = Result.HandBox.Min.X +
            FMath::Max(12.0f * Result.PixelScale,
                (Result.HandBox.GetSize().X - CardsWidth) * 0.5f);
        const float CardsY = Result.HandBox.Min.Y + HandHeaderHeight + 2.0f * Result.PixelScale;
        for (int32 Index = 0; Index < 5; ++Index)
        {
            const float X = CardsStartX + Index * (CardWidth + CardGap);
            Result.HandCards.Add(FBox2D(FVector2D(X, CardsY),
                FVector2D(X + CardWidth, CardsY + CardHeight)));
        }
        Result.DeckPileBox = FBox2D(ForceInit);

        // Context-only base target stays beside (not underneath) the restored
        // left standings overlay and reserves no space from the world arena.
        const FVector2D BaseSize(132.0f * Result.PixelScale, 118.0f * Result.PixelScale);
        const FVector2D BaseMin(Safe + SideWidth + Gap,
            FMath::Max(StandingsTop, Result.HandBox.Min.Y - BaseSize.Y - Gap));
        Result.BaseBox = FBox2D(BaseMin, BaseMin + BaseSize);

        const float InspectWidth = FMath::Clamp(Result.ViewWidth * 0.245f,
            310.0f * Result.PixelScale, 430.0f * Result.PixelScale);
        const float InspectHeight = FMath::Clamp(Result.ViewHeight * 0.54f,
            310.0f * Result.PixelScale, 520.0f * Result.PixelScale);
        const FVector2D InspectMin(
            Result.ViewWidth - Safe - InspectWidth,
            FMath::Max(StandingsTop, (Result.ViewHeight - InspectHeight) * 0.5f));
        Result.InspectionBox = FBox2D(InspectMin,
            InspectMin + FVector2D(InspectWidth, InspectHeight));

        // Fallback screen geometry for legacy helpers. In the 2.5D map the
        // production path replaces this with camera projection/ray picking.
        const float GridWidth = Result.ViewWidth * 0.66f;
        const float GridHeight = Result.ViewHeight * 0.53f;
        Result.GridOrigin = FVector2D((Result.ViewWidth - GridWidth) * 0.5f,
            Result.ViewHeight * 0.16f);
        Result.CellSize = FVector2D(GridWidth / NSBoardGrid::TotalColumns,
            GridHeight / NSBoardGrid::Rows);
        return Result;
    }

    static FNSBoardScreenLayout Calculate(const float Width, const float Height,
        const bool bFullscreenArenaOverlay = false)
    {
        if (bFullscreenArenaOverlay)
            return CalculateFullscreenOverlay(Width, Height);
        FNSBoardScreenLayout Result;
        Result.ViewWidth = FMath::Max(1.0f, Width);
        Result.ViewHeight = FMath::Max(1.0f, Height);
        Result.PixelScale = FMath::Clamp(Result.ViewHeight / 720.0f, 1.0f, 1.5f);

        // A Trilha dos Comandantes ocupa apenas uma faixa tática curta na lateral.
        // O espaço recuperado volta para a arena, mantendo o tabuleiro como foco.
        const float OuterPadding = FMath::Max(12.0f * Result.PixelScale,
            Result.ViewWidth * 0.010f);
        const float CommanderRailWidth = FMath::Clamp(Result.ViewWidth * 0.125f,
            156.0f * Result.PixelScale, 228.0f * Result.PixelScale);
        const float RailGap = 12.0f * Result.PixelScale;
        const float ContentLeft = OuterPadding + CommanderRailWidth + RailGap;
        const float ContentRight = Result.ViewWidth - OuterPadding;
        const float ArenaWidth = FMath::Max(320.0f, ContentRight - ContentLeft);
        const float Top = OuterPadding;
        const float StatusHeight = 52.0f * Result.PixelScale;
        const float ArenaGap = 10.0f * Result.PixelScale;
        const float BottomMargin = OuterPadding;
        const float BottomBarHeight = FMath::Clamp(Result.ViewHeight * 0.255f,
            178.0f * Result.PixelScale, 252.0f * Result.PixelScale);
        const float ArenaHeight = FMath::Max(220.0f * Result.PixelScale,
            Result.ViewHeight - Top - StatusHeight - ArenaGap * 2.0f - BottomMargin - BottomBarHeight);
        const float OuterBorder = 6.0f * Result.PixelScale;
        const float HeaderHeight = 24.0f * Result.PixelScale;
        const float ArenaTop = Top + StatusHeight + ArenaGap;
        Result.ArenaBox = FBox2D(FVector2D(ContentLeft, ArenaTop),
            FVector2D(ContentLeft + ArenaWidth, ArenaTop + ArenaHeight));
        Result.StatusBox = FBox2D(FVector2D(ContentLeft, Top),
            FVector2D(ContentLeft + ArenaWidth, Top + StatusHeight));
        Result.StandingsBox = FBox2D(FVector2D(OuterPadding, ArenaTop),
            FVector2D(OuterPadding + CommanderRailWidth, ArenaTop + ArenaHeight));

        const float InnerX = ContentLeft + OuterBorder * 2.0f;
        const float InnerY = ArenaTop + OuterBorder * 2.0f + HeaderHeight;
        const float InnerWidth = ArenaWidth - OuterBorder * 4.0f;
        const float InnerHeight = ArenaHeight - OuterBorder * 4.0f - HeaderHeight;
        const float SideBayWidth = InnerWidth * 0.09f;
        const float BayGap = 7.0f * Result.PixelScale;
        const float GridX = InnerX + SideBayWidth + BayGap;
        const float GridWidth = InnerWidth - SideBayWidth * 2.0f - BayGap * 2.0f;
        Result.GridOrigin = FVector2D(GridX, InnerY);
        Result.CellSize = FVector2D(GridWidth / NSBoardGrid::TotalColumns,
            InnerHeight / NSBoardGrid::Rows);

        const float BaseHeight = Result.CellSize.Y * 2.4f;
        const float BaseY = InnerY + (InnerHeight - BaseHeight) * 0.5f;
        Result.BaseBox = FBox2D(FVector2D(InnerX, BaseY),
            FVector2D(InnerX + SideBayWidth, BaseY + BaseHeight));

        const float HandTop = ArenaTop + ArenaHeight + ArenaGap;
        const float HandHeight = BottomBarHeight;
        Result.HandBox = FBox2D(FVector2D(ContentLeft, HandTop),
            FVector2D(ContentLeft + ArenaWidth, HandTop + HandHeight));
        const float HandHeaderHeight = 42.0f * Result.PixelScale;
        const float CardHeight = FMath::Clamp(HandHeight - HandHeaderHeight -
            12.0f * Result.PixelScale, 104.0f * Result.PixelScale, HandHeight * 0.76f);
        const float CardWidth = CardHeight * 0.72f;
        const float CardGap = 10.0f * Result.PixelScale;
        const float CardsTotalWidth = CardWidth * 5.0f + CardGap * 4.0f;
        const float ReservedDeckWidth = ArenaWidth * 0.30f;
        const float CardsAvailableWidth = ArenaWidth - ReservedDeckWidth;
        const float CardsStartX = ContentLeft + FMath::Max(0.0f,
            (CardsAvailableWidth - CardsTotalWidth) * 0.5f);
        const float CardsY = HandTop + HandHeaderHeight + 4.0f * Result.PixelScale;
        for (int32 Index = 0; Index < 5; ++Index)
        {
            const float X = CardsStartX + Index * (CardWidth + CardGap);
            Result.HandCards.Add(FBox2D(FVector2D(X, CardsY),
                FVector2D(X + CardWidth, CardsY + CardHeight)));
        }
        const float DeckX = ContentLeft + ArenaWidth - CardWidth - 12.0f * Result.PixelScale;
        Result.DeckPileBox = FBox2D(FVector2D(DeckX, CardsY),
            FVector2D(DeckX + CardWidth, CardsY + CardHeight));
        const float RailX = ContentLeft + ArenaWidth * 0.73f;
        const float RailWidth = ArenaWidth * 0.255f;
        Result.InfoRailBox = FBox2D(FVector2D(RailX, HandTop + 6.0f * Result.PixelScale),
            FVector2D(RailX + RailWidth, HandTop + HandHeight - 6.0f * Result.PixelScale));
        Result.SynergyBox = Result.InfoRailBox;
        // A inspecao e uma ficha de leitura, nao uma faixa vazia sobre a arena.
        // Em telas pequenas ela recebe largura minima legivel; em telas maiores
        // permanece ancorada a direita para nao esconder o centro do combate.
        const float InspectWidth = FMath::Min(ArenaWidth * 0.86f, FMath::Clamp(ArenaWidth * 0.34f,
            300.0f * Result.PixelScale, 430.0f * Result.PixelScale));
        const float InspectHeight = FMath::Min(ArenaHeight * 0.88f, FMath::Clamp(ArenaHeight * 0.82f,
            310.0f * Result.PixelScale, 560.0f * Result.PixelScale));
        Result.InspectionBox = FBox2D(
            FVector2D(Result.ArenaBox.Max.X - InspectWidth - 12.0f * Result.PixelScale,
                Result.ArenaBox.Min.Y + 34.0f * Result.PixelScale),
            FVector2D(Result.ArenaBox.Max.X - 12.0f * Result.PixelScale,
                Result.ArenaBox.Min.Y + 34.0f * Result.PixelScale + InspectHeight));

        return Result;
    }

    // A selecao de faccao nao tem quantidade fixa. O catalogo pode expor tres
    // opcoes hoje e quatro (ou mais) em uma atualizacao sem espalhar novos
    // retangulos nomeados pelo HUD. Tres ou quatro opcoes usam uma grade 2x2:
    // quatro miniaturas numa unica faixa comprimem texto e cortam o painel em
    // 16:9. Linhas adicionais preservam o mesmo tamanho e centralizam a ultima.
    static TArray<FBox2D> CalculateDeckOptionBoxes(const float Width, const float Height,
        const int32 OptionCount)
    {
        TArray<FBox2D> Result;
        if (OptionCount <= 0) return Result;

        const float ViewWidth = FMath::Max(1.0f, Width);
        const float ViewHeight = FMath::Max(1.0f, Height);
        const float Margin = ViewWidth * 0.065f;
        const float Gap = FMath::Clamp(ViewWidth * 0.018f, 12.0f, 32.0f);
        const float PanelTop = ViewHeight * 0.185f;
        const float PanelBottom = ViewHeight * 0.94f;
        const float AvailableWidth = FMath::Max(1.0f, ViewWidth - Margin * 2.0f);
        const float AvailableHeight = FMath::Max(1.0f, PanelBottom - PanelTop);
        constexpr int32 MaxVisibleColumns = 2;
        const int32 Columns = FMath::Min(OptionCount, MaxVisibleColumns);
        const int32 Rows = FMath::DivideAndRoundUp(OptionCount, Columns);
        const float RowHeight = FMath::Max(1.0f, (AvailableHeight - Gap * (Rows - 1)) / Rows);

        Result.Reserve(OptionCount);
        for (int32 Row = 0; Row < Rows; ++Row)
        {
            const int32 FirstIndex = Row * Columns;
            const int32 ItemsInRow = FMath::Min(Columns, OptionCount - FirstIndex);
            const float PanelWidth = FMath::Max(1.0f,
                (AvailableWidth - Gap * (Columns - 1)) / Columns);
            const float UsedWidth = PanelWidth * ItemsInRow + Gap * (ItemsInRow - 1);
            const float RowStartX = Margin + (AvailableWidth - UsedWidth) * 0.5f;
            const float PanelY = PanelTop + Row * (RowHeight + Gap);
            for (int32 Column = 0; Column < ItemsInRow; ++Column)
            {
                const float PanelX = RowStartX + Column * (PanelWidth + Gap);
                Result.Add(FBox2D(FVector2D(PanelX, PanelY),
                    FVector2D(PanelX + PanelWidth, PanelY + RowHeight)));
            }
        }
        return Result;
    }

    TArray<FBox2D> GetDeckOptionBoxes(const int32 OptionCount) const
    {
        return CalculateDeckOptionBoxes(ViewWidth, ViewHeight, OptionCount);
    }

    FBox2D GetCellBox(const int32 Row, const int32 Column) const
    {
        const FVector2D Min = GridOrigin + FVector2D(Column * CellSize.X, Row * CellSize.Y);
        return FBox2D(Min, Min + CellSize);
    }
};
