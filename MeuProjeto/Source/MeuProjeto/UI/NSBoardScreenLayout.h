#pragma once

#include "CoreMinimal.h"
#include "Board/NSBoardGrid.h"

struct FNSBoardScreenLayout
{
    float ViewWidth = 1280.0f;
    float ViewHeight = 720.0f;
    float PixelScale = 1.0f;
    FBox2D ArenaBox;
    FBox2D StatusBox;
    FBox2D StandingsBox;
    FBox2D HandBox;
    FBox2D BaseBox;
    FBox2D DeckPileBox;
    FBox2D InfoRailBox;
    FBox2D ChampionTokenBox;
    FBox2D SynergyBox;
    FBox2D InspectionBox;
    FVector2D GridOrigin = FVector2D::ZeroVector;
    FVector2D CellSize = FVector2D::ZeroVector;
    TArray<FBox2D> HandCards;
    FBox2D PharaohDeckBox;
    FBox2D SteamDeckBox;

    static FNSBoardScreenLayout Calculate(const float Width, const float Height)
    {
        FNSBoardScreenLayout Result;
        Result.ViewWidth = FMath::Max(1.0f, Width);
        Result.ViewHeight = FMath::Max(1.0f, Height);
        Result.PixelScale = FMath::Max(1.0f,
            FMath::FloorToFloat(Result.ViewHeight / 720.0f));

        // A Trilha dos Comandantes ocupa apenas uma faixa tática curta na lateral.
        // O espaço recuperado volta para a arena, mantendo o tabuleiro como foco.
        const float CommanderRailWidth = FMath::Clamp(Result.ViewWidth * 0.058f,
            76.0f * Result.PixelScale, 112.0f * Result.PixelScale);
        const float Margin = FMath::Max(Result.ViewWidth * 0.052f,
            CommanderRailWidth + 12.0f * Result.PixelScale);
        const float Top = Result.ViewHeight * 0.065f;
        const float BottomMargin = Result.ViewHeight * 0.035f;
        const float BottomBarHeight = Result.ViewHeight * 0.27f;
        const float ArenaGap = Result.ViewHeight * 0.025f;
        const float ArenaWidth = Result.ViewWidth - Margin * 2.0f;
        const float ArenaHeight = Result.ViewHeight - Top - BottomMargin - BottomBarHeight - ArenaGap;
        const float OuterBorder = 6.0f * Result.PixelScale;
        const float HeaderHeight = 24.0f * Result.PixelScale;
        Result.ArenaBox = FBox2D(FVector2D(Margin, Top),
            FVector2D(Margin + ArenaWidth, Top + ArenaHeight));
        const float StatusHeight = FMath::Max(26.0f * Result.PixelScale,
            Top - 12.0f * Result.PixelScale);
        Result.StatusBox = FBox2D(FVector2D(Margin, 6.0f * Result.PixelScale),
            FVector2D(Margin + ArenaWidth, 6.0f * Result.PixelScale + StatusHeight));
        const float CommanderRailHeight = FMath::Clamp(ArenaHeight * 0.62f,
            258.0f * Result.PixelScale, 400.0f * Result.PixelScale);
        const float CommanderRailTop = Top + FMath::Max(0.0f,
            (ArenaHeight - CommanderRailHeight) * 0.22f);
        Result.StandingsBox = FBox2D(FVector2D(6.0f * Result.PixelScale, CommanderRailTop),
            FVector2D(6.0f * Result.PixelScale + CommanderRailWidth,
                CommanderRailTop + CommanderRailHeight));

        const float InnerX = Margin + OuterBorder * 2.0f;
        const float InnerY = Top + OuterBorder * 2.0f + HeaderHeight;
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

        const float HandTop = Top + ArenaHeight + ArenaGap;
        const float HandHeight = BottomBarHeight;
        Result.HandBox = FBox2D(FVector2D(Margin, HandTop),
            FVector2D(Margin + ArenaWidth, HandTop + HandHeight));
        const float CardHeight = HandHeight * 0.84f;
        const float CardWidth = CardHeight * 0.72f;
        const float CardGap = 9.0f * Result.PixelScale;
        const float CardsTotalWidth = CardWidth * 5.0f + CardGap * 4.0f;
        const float ReservedDeckWidth = ArenaWidth * 0.30f;
        const float CardsAvailableWidth = ArenaWidth - ReservedDeckWidth;
        const float CardsStartX = Margin + FMath::Max(0.0f,
            (CardsAvailableWidth - CardsTotalWidth) * 0.5f);
        const float CardsY = HandTop + (HandHeight - CardHeight) * 0.72f;
        for (int32 Index = 0; Index < 5; ++Index)
        {
            const float X = CardsStartX + Index * (CardWidth + CardGap);
            Result.HandCards.Add(FBox2D(FVector2D(X, CardsY),
                FVector2D(X + CardWidth, CardsY + CardHeight)));
        }
        const float DeckX = Margin + ArenaWidth - CardWidth - 12.0f * Result.PixelScale;
        Result.DeckPileBox = FBox2D(FVector2D(DeckX, CardsY),
            FVector2D(DeckX + CardWidth, CardsY + CardHeight));
        const float RailX = Margin + ArenaWidth * 0.73f;
        const float RailWidth = ArenaWidth * 0.255f;
        Result.InfoRailBox = FBox2D(FVector2D(RailX, HandTop + 6.0f * Result.PixelScale),
            FVector2D(RailX + RailWidth, HandTop + HandHeight - 6.0f * Result.PixelScale));
        const float TokenWidth = RailWidth * 0.28f;
        Result.ChampionTokenBox = FBox2D(Result.InfoRailBox.Min,
            FVector2D(Result.InfoRailBox.Min.X + TokenWidth, Result.InfoRailBox.Max.Y));
        Result.SynergyBox = FBox2D(
            FVector2D(Result.InfoRailBox.Min.X + TokenWidth + 6.0f * Result.PixelScale,
                Result.InfoRailBox.Min.Y), Result.InfoRailBox.Max);
        const float InspectWidth = ArenaWidth * 0.245f;
        Result.InspectionBox = FBox2D(
            FVector2D(Result.ArenaBox.Max.X - InspectWidth - 12.0f * Result.PixelScale,
                Result.ArenaBox.Min.Y + 42.0f * Result.PixelScale),
            FVector2D(Result.ArenaBox.Max.X - 12.0f * Result.PixelScale,
                Result.ArenaBox.Min.Y + ArenaHeight * 0.58f));

        const float SelectionMargin = Result.ViewWidth * 0.065f;
        const float SelectionGap = Result.ViewWidth * 0.025f;
        const float PanelTop = Result.ViewHeight * 0.19f;
        const float PanelBottom = Result.ViewHeight * 0.94f;
        const float PanelWidth = (Result.ViewWidth - SelectionMargin * 2.0f - SelectionGap) * 0.5f;
        Result.PharaohDeckBox = FBox2D(FVector2D(SelectionMargin, PanelTop),
            FVector2D(SelectionMargin + PanelWidth, PanelBottom));
        Result.SteamDeckBox = FBox2D(FVector2D(SelectionMargin + PanelWidth + SelectionGap, PanelTop),
            FVector2D(SelectionMargin + PanelWidth * 2.0f + SelectionGap, PanelBottom));
        return Result;
    }

    FBox2D GetCellBox(const int32 Row, const int32 Column) const
    {
        const FVector2D Min = GridOrigin + FVector2D(Column * CellSize.X, Row * CellSize.Y);
        return FBox2D(Min, Min + CellSize);
    }
};
