#pragma once

#include "CoreMinimal.h"
#include "Cards/NSCardTypes.h"
#include "Strategy/NSWarSystemsTypes.h"
#include "Board/NSBoardGrid.h"
#include "Units/NSBoardUnit.h"

// Estado serializavel/logico de uma unidade. Os Actors usados no combate sao
// representacoes transitorias desse estado e nunca a fonte de verdade de outro campo.
struct FNSPersistentUnitState
{
    FGuid InstanceId;
    FName CardId = NAME_None;
    FName VisualId = NAME_None;
    ENSBoardUnitKind Kind = ENSBoardUnitKind::Warrior;
    ENSCardAbility Ability = ENSCardAbility::None;
    int32 Row = 0;
    int32 Column = 0;
    int32 Variant = 1;
    int32 Level = 1;
    int32 FormationIndex = 0;
    int32 FormationCount = 1;
    float BaseStatMultiplier = 1.0f;
    float Shield = 0.0f;
    float BuffMoveMultiplier = 1.0f;
    float BuffAttackIntervalMultiplier = 1.0f;
    float BuffRemaining = 0.0f;
    bool bChampion = false;
    FName SpecializationId = NAME_None;
    bool bSpecializationChosen = false;
    TArray<FNSBuffInstance> PermanentBuffs;
};

struct FNSPersistentFieldState
{
    FGuid InstanceId;
    FName CardId = NAME_None;
    FName VisualId = NAME_None;
    ENSCardAbility Ability = ENSCardAbility::None;
    int32 Row = 0;
    int32 Column = 0;
    int32 Level = 1;
    TArray<FNSBuffInstance> PermanentBuffs;
};

struct FNSPersistentPlayerBoardState
{
    int32 PlayerIndex = INDEX_NONE;
    ENSDeckTheme Faction = ENSDeckTheme::LandsOfPharaoh;
    int32 BaseLevel = 1;
    TArray<FNSPersistentUnitState> Warriors;
    TArray<FNSPersistentUnitState> BaseSoldiers;
    TArray<FNSPersistentFieldState> Fields;
    FGuid ChampionInstanceId;
    FNSPlayerStrategicState StrategicState;

    int32 GetWarriorCount() const { return Warriors.Num(); }
    int32 GetFieldCount() const { return Fields.Num(); }
};

struct FNSCombatBoardSnapshot
{
    FNSPersistentPlayerBoardState Attacker;
    FNSPersistentPlayerBoardState Defender;
    bool bLocalPlayerAttacking = false;
};

namespace NSFormationTransform
{
    // Estados persistentes usam sempre as coordenadas do proprio campo (0..3).
    // Ao invadir, a conversao unica abaixo leva a formacao para o lado oposto,
    // preservando linha, frente, retaguarda e distancia relativa.
    inline int32 ToAttackerColumn(const int32 HomeColumn)
    {
        return NSBoardGrid::TotalColumns - 1 -
            FMath::Clamp(HomeColumn, 0, NSBoardGrid::PlayerColumns - 1);
    }

    inline int32 ToHomeColumn(const int32 CombatColumn)
    {
        return NSBoardGrid::TotalColumns - 1 -
            FMath::Clamp(CombatColumn, NSBoardGrid::PlayerColumns,
                NSBoardGrid::TotalColumns - 1);
    }
}
