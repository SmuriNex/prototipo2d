#pragma once

#include "CoreMinimal.h"
#include "NSMatchTypes.generated.h"

UENUM(BlueprintType)
enum class ENSMatchPhase : uint8
{
    DeckSelection UMETA(DisplayName = "Escolha de Faccao"),
    Doctrine UMETA(DisplayName = "Doutrina"),
    Preparation UMETA(DisplayName = "Preparação"),
    Combat UMETA(DisplayName = "Combate"),
    Resolution UMETA(DisplayName = "Resultado"),
    WarCouncil UMETA(DisplayName = "Conselho de Guerra"),
    WarMarket UMETA(DisplayName = "Mercado de Guerra"),
    MatchEnded UMETA(DisplayName = "Fim da partida"),
    // Appended to preserve serialized values from the pre-7A phase enum.
    MatchSetup UMETA(DisplayName = "Configuracao da partida"),
    PreCombat UMETA(DisplayName = "Pre-combate"),
    BaseRankingResolution UMETA(DisplayName = "Base e classificacao"),
    PostRound UMETA(DisplayName = "Pos-rodada")
};

UENUM(BlueprintType)
enum class ENSRoundMilestone : uint8
{
    None,
    CouncilI,
    FractureWarning,
    FractureActivation,
    CouncilII
};

UENUM(BlueprintType)
enum class ENSRoundResult : uint8
{
    None,
    Victory,
    Defeat,
    Draw
};

/**
 * Registro autoritativo e persistente de uma eliminação. Quando mais de um
 * participante cai no mesmo lote, a ordem técnica é determinística e fica
 * explicitamente marcada como provisória até uma decisão final de Game Design.
 */
USTRUCT(BlueprintType)
struct MEUPROJETO_API FNSEliminationRecord
{
    GENERATED_BODY()

    UPROPERTY(BlueprintReadOnly, Category = "Partida|Eliminacao")
    int32 VictimPlayerIndex = INDEX_NONE;

    UPROPERTY(BlueprintReadOnly, Category = "Partida|Eliminacao")
    int32 EliminatorPlayerIndex = INDEX_NONE;

    UPROPERTY(BlueprintReadOnly, Category = "Partida|Eliminacao")
    int32 RoundNumber = INDEX_NONE;

    /** Zero-based: 0 é o primeiro eliminado da partida. */
    UPROPERTY(BlueprintReadOnly, Category = "Partida|Eliminacao")
    int32 EliminationOrdinal = INDEX_NONE;

    UPROPERTY(BlueprintReadOnly, Category = "Partida|Eliminacao")
    int32 EliminationBatchId = INDEX_NONE;

    UPROPERTY(BlueprintReadOnly, Category = "Partida|Eliminacao")
    bool bGhostCombat = false;

    UPROPERTY(BlueprintReadOnly, Category = "Partida|Eliminacao")
    bool bProvisionalSimultaneousOrder = false;
};

USTRUCT(BlueprintType)
struct MEUPROJETO_API FNSMatchPlayerData
{
    GENERATED_BODY()

    UPROPERTY(BlueprintReadOnly, Category = "Partida")
    int32 PlayerIndex = INDEX_NONE;

    UPROPERTY(BlueprintReadOnly, Category = "Partida")
    FText DisplayName;

    UPROPERTY(BlueprintReadOnly, Category = "Partida")
    int32 Health = 100;

    UPROPERTY(BlueprintReadOnly, Category = "Partida")
    bool bEliminated = false;

    UPROPERTY(BlueprintReadOnly, Category = "Partida")
    bool bLocalPlayer = false;

    UPROPERTY(BlueprintReadOnly, Category = "Partida")
    FColor PortraitColor = FColor::White;

    // Escolha publica e persistente desde antes da primeira Preparacao.
    // O efeito mecanico fica no estado estrategico da propria board; estes
    // campos existem para rede, scouting e leitura de partida.
    UPROPERTY(BlueprintReadOnly, Category = "Estrategia")
    FName DoctrineId = NAME_None;

    UPROPERTY(BlueprintReadOnly, Category = "Estrategia")
    FName DoctrineCategoryId = NAME_None;

    UPROPERTY(BlueprintReadOnly, Category = "Estrategia")
    FString DoctrineDisplayName;

    /** Identidade publica da faccao usada por resultados, spectator e telemetria. */
    UPROPERTY(BlueprintReadOnly, Category = "Estrategia")
    FName FactionId = NAME_None;

    UPROPERTY(BlueprintReadOnly, Category = "Estrategia")
    FName LastCouncilRewardId = NAME_None;

    // Match-authoritative economy state. The actual wallet remains in the
    // PlayerState/persistent board; this replicates result, streak and income.
    UPROPERTY(BlueprintReadOnly, Category = "Economia")
    ENSRoundResult LastRoundResult = ENSRoundResult::None;

    UPROPERTY(BlueprintReadOnly, Category = "Economia")
    int32 ConsecutiveLosses = 0;

    UPROPERTY(BlueprintReadOnly, Category = "Economia")
    bool bLossProtectionActive = false;

    UPROPERTY(BlueprintReadOnly, Category = "Economia")
    int32 PendingRoundIncome = 0;

    UPROPERTY(BlueprintReadOnly, Category = "Economia")
    int32 LastRoundIncome = 0;

    /** Contadores autoritativos exibidos somente quando realmente coletados. */
    UPROPERTY(BlueprintReadOnly, Category = "Resultado")
    int32 RoundVictories = 0;

    UPROPERTY(BlueprintReadOnly, Category = "Resultado")
    int32 RoundDefeats = 0;

    UPROPERTY(BlueprintReadOnly, Category = "Resultado")
    int32 BaseDamageDealt = 0;

    UPROPERTY(BlueprintReadOnly, Category = "Resultado")
    int32 BaseDamageReceived = 0;

    UPROPERTY(BlueprintReadOnly, Category = "Resultado")
    int32 FinalBaseLevel = 1;

    UPROPERTY(BlueprintReadOnly, Category = "Resultado")
    int32 HighestWarriorLevel = 0;

    UPROPERTY(BlueprintReadOnly, Category = "Partida")
    int32 RankingPosition = 0;

    UPROPERTY(BlueprintReadOnly, Category = "Partida")
    int32 EliminatedAtRound = INDEX_NONE;

    UPROPERTY(BlueprintReadOnly, Category = "Partida")
    int32 EliminationOrdinal = INDEX_NONE;

    UPROPERTY(BlueprintReadOnly, Category = "Partida")
    int32 EliminationBatchId = INDEX_NONE;

    UPROPERTY(BlueprintReadOnly, Category = "Partida")
    int32 EliminatedByPlayerIndex = INDEX_NONE;

    UPROPERTY(BlueprintReadOnly, Category = "Partida")
    bool bEliminatedByGhost = false;
};
