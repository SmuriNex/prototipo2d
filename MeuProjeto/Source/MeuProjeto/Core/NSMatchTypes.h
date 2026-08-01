#pragma once

#include "CoreMinimal.h"
#include "NSMatchTypes.generated.h"

UENUM(BlueprintType)
enum class ENSMatchPhase : uint8
{
    DeckSelection UMETA(DisplayName = "Escolha de Faccao"),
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
};
