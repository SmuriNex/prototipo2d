#pragma once

#include "CoreMinimal.h"
#include "Cards/NSCardTypes.h"
#include "Strategy/NSWarSystemsTypes.h"
#include "Board/NSBoardGrid.h"
#include "Units/NSBoardUnit.h"

// Estado serializavel/logico de uma unidade. Os Actors usados no combate sao
// representacoes transitorias desse estado e nunca a fonte de verdade de outra copia.
struct FNSPersistentUnitState
{
    FGuid InstanceId;
    FName CardId = NAME_None;
    FName VisualId = NAME_None;
    ENSBoardUnitKind Kind = ENSBoardUnitKind::Warrior;
    ENSCardAbility Ability = ENSCardAbility::None;
    // Ausente em snapshots antigos => LegacyV1, preservando compatibilidade.
    ENSCombatDesignVersion CombatDesignVersion = ENSCombatDesignVersion::LegacyV1;
    int32 Row = 0;
    int32 Column = 0;
    int32 Variant = 1;
    int32 Level = 1;
    int32 PaidDeploymentValue = 0;
    int32 FormationIndex = 0;
    int32 FormationCount = 1;
    float BaseStatMultiplier = 1.0f;
    float Shield = 0.0f;
    float BuffMoveMultiplier = 1.0f;
    float BuffAttackIntervalMultiplier = 1.0f;
    float BuffRemaining = 0.0f;
    // Consumiveis estrategicos podem preparar o proximo combate de uma
    // unidade. O valor precisa sobreviver a uma troca ataque/defesa de arena.
    float PendingCombatAttackMultiplier = 1.0f;
    // Snapshot observavel do Gameplay V2. O ciclo de rodada normalmente o
    // restaura em zero, mas o campo torna capturas/scouting deterministas e
    // evita que o Actor transitorio seja a unica fonte do estado de Mana.
    float GameplayV2Mana = 0.0f;
    FName SpecializationId = NAME_None;
    bool bSpecializationChosen = false;
    TArray<FNSBuffInstance> PermanentBuffs;
};

struct FNSPersistentPlayerBoardState
{
    int32 PlayerIndex = INDEX_NONE;
    ENSDeckTheme Faction = ENSDeckTheme::LandsOfPharaoh;
    // Ouro pertence ao participante, assim como sua Base e formacao. Para o
    // jogador local ele e capturado do PlayerState; para bots e a fonte de
    // verdade da simulacao persistente.
    int32 Gold = 0;
    int32 BaseLevel = 1;
    // Para participantes controlados pela IA, estas colecoes sao a fonte de
    // verdade do mesmo ciclo de cartas usado pelo jogador: completar a mao,
    // jogar, fundir e descartar.
    TArray<FNSCardInstance> Hand;
    TArray<FNSCardInstance> DiscardPile;
    TArray<FNSCardInstance> DeployedCards;
    TSet<FName> DiscoveredWarriors;
    TArray<FNSPersistentUnitState> Warriors;
    TArray<FNSPersistentUnitState> BaseSoldiers;
    FNSPlayerStrategicState StrategicState;
    // Escolhas feitas na Preparacao usam identidade persistente. Recursos de
    // combate (Pressao/Almas) nao atravessam rodadas e, portanto, nao ficam aqui.
    FGuid PressureReceiverInstanceId;
    FGuid EqualityReferenceInstanceId;

    int32 GetWarriorCount() const { return Warriors.Num(); }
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
