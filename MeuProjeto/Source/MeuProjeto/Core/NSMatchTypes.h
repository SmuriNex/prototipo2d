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
    MatchEnded UMETA(DisplayName = "Fim da partida")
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
};
