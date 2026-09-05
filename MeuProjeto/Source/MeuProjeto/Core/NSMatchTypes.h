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

    UPROPERTY(BlueprintReadOnly, Category = "Partida")
    int32 RankingPosition = 0;

    UPROPERTY(BlueprintReadOnly, Category = "Partida")
    int32 EliminatedAtRound = INDEX_NONE;
};
