#pragma once

#include "CoreMinimal.h"

// A arena horizontal possui quatro colunas de profundidade por lado.
// Cada coluna tem cinco slots verticais: 20 slots para cada jogador.
namespace NSBoardGrid
{
    inline constexpr int32 Rows = 5;
    inline constexpr int32 PlayerColumns = 4;
    inline constexpr int32 TotalColumns = PlayerColumns * 2;

    inline constexpr int32 CenterRow = Rows / 2;
    inline constexpr int32 PlayerBackColumn = 0;
    inline constexpr int32 PlayerFrontColumn = PlayerColumns - 1;
    inline constexpr int32 EnemyFrontColumn = PlayerColumns;
    inline constexpr int32 EnemyEntryColumn = TotalColumns - 1;

    inline constexpr int32 InitialBaseLevel = 1;
    inline constexpr int32 InitialSoldierCount = 5;

    // A celula logica e sempre identificada como (Row, Column), enquanto a
    // representacao usa FVector2D(Column, Row). Estes helpers evitam que cada
    // consumidor reimplemente limites ou inverta os eixos por conta propria.
    inline constexpr float CellHalfExtent = 0.5f;

    inline constexpr bool IsValidCell(const int32 Row, const int32 Column)
    {
        return Row >= 0 && Row < Rows && Column >= 0 && Column < TotalColumns;
    }

    inline constexpr bool IsPlayerCell(const int32 Row, const int32 Column)
    {
        return IsValidCell(Row, Column) && Column < PlayerColumns;
    }

    inline constexpr bool IsEnemyCell(const int32 Row, const int32 Column)
    {
        return IsValidCell(Row, Column) && Column >= PlayerColumns;
    }

    inline FVector2D ToBoardPosition(const int32 Row, const int32 Column)
    {
        return FVector2D(static_cast<float>(Column), static_cast<float>(Row));
    }
}
