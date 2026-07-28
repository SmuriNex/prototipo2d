#pragma once

#include "CoreMinimal.h"
#include "NSCardTypes.generated.h"

UENUM(BlueprintType)
enum class ENSCardType : uint8
{
    Warrior UMETA(DisplayName = "Guerreiro"),
    Support UMETA(DisplayName = "Suporte"),
    Field UMETA(DisplayName = "Campo")
};

UENUM(BlueprintType)
enum class ENSDeckTheme : uint8
{
    None UMETA(DisplayName = "Nenhum"),
    LandsOfPharaoh UMETA(DisplayName = "Terras do Faraó"),
    SteamAge UMETA(DisplayName = "Era do Vapor")
};

UENUM(BlueprintType)
enum class ENSCardAbility : uint8
{
    None,
    BastetCritical,
    MedjayBaseGuard,
    RaAreaHeal,
    DesertChariotPush,
    NileFireArrow,
    DesertWind,
    EmbalmingShield,
    NileRiches,
    LocustPlague,
    Quicksand,
    HieroglyphPillar,
    GuardianStatue,
    BoilerWorker,
    PressureRifle,
    ArmoredWelder,
    KeyGuard,
    CoalColossus,
    PressureOverload,
    LubricatedGears,
    FactoryWhistle,
    TeslaTower,
    SteamMortar,
    GiantElectromagnet,
    RailCannon
};

USTRUCT(BlueprintType)
struct MEUPROJETO_API FNSCardInstance
{
    GENERATED_BODY()

    // Identifica esta copia mesmo quando duas cartas possuem o mesmo CardId.
    UPROPERTY(BlueprintReadOnly, Category = "Carta")
    FGuid InstanceId;

    UPROPERTY(BlueprintReadOnly, Category = "Carta")
    FName CardId = NAME_None;

    // Chave estável para trocar o desenho procedural por sprite/animação/VFX no futuro.
    UPROPERTY(BlueprintReadOnly, Category = "Visual")
    FName VisualId = NAME_None;

    UPROPERTY(BlueprintReadOnly, Category = "Carta")
    FText DisplayName;

    UPROPERTY(BlueprintReadOnly, Category = "Carta")
    FText HudLabel;

    UPROPERTY(BlueprintReadOnly, Category = "Carta")
    FText Description;

    UPROPERTY(BlueprintReadOnly, Category = "Carta")
    ENSCardType Type = ENSCardType::Warrior;

    UPROPERTY(BlueprintReadOnly, Category = "Carta")
    int32 GoldCost = 2;

    UPROPERTY(BlueprintReadOnly, Category = "Carta")
    int32 Level = 1;

    // Quantas cartas de nível 1 estão representadas nesta instância.
    UPROPERTY(BlueprintReadOnly, Category = "Carta")
    int32 CopiesRepresented = 1;

    UPROPERTY(BlueprintReadOnly, Category = "Carta")
    int32 UnitVariant = 1;

    UPROPERTY(BlueprintReadOnly, Category = "Carta")
    ENSCardAbility Ability = ENSCardAbility::None;
};
