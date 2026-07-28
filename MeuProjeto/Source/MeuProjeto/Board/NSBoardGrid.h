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
}
