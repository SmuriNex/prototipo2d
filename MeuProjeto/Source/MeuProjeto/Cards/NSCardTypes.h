#pragma once

#include "CoreMinimal.h"
#include "Combat/NSCombatV2Types.h"
#include "GameplayV2/NSGameplayV2Types.h"
#include "NSCardTypes.generated.h"

UENUM(BlueprintType)
enum class ENSCardType : uint8
{
    Warrior UMETA(DisplayName = "Guerreiro"),
    Support UMETA(DisplayName = "Suporte")
};

UENUM(BlueprintType)
enum class ENSCardAvailability : uint8
{
    Active UMETA(DisplayName = "Ativa"),
    FutureContent UMETA(DisplayName = "Conteudo Futuro")
};

UENUM(BlueprintType)
enum class ENSCardRarity : uint8
{
    Common UMETA(DisplayName = "Comum"),
    Uncommon UMETA(DisplayName = "Incomum"),
    Rare UMETA(DisplayName = "Rara"),
    // Mantido no mesmo valor ordinal exclusivamente para desserializar Combat V1.
    Epic UMETA(DisplayName = "Epic (Legado)", Hidden, Deprecated,
        DeprecationMessage = "Combat V2 aceita somente Common, Uncommon e Rare")
};

FORCEINLINE bool NSIsOfficialV2Rarity(const ENSCardRarity Rarity)
{
    return Rarity == ENSCardRarity::Common || Rarity == ENSCardRarity::Uncommon ||
        Rarity == ENSCardRarity::Rare;
}

FORCEINLINE FLinearColor NSGetOfficialV2RarityColor(const ENSCardRarity Rarity)
{
    switch (Rarity)
    {
    case ENSCardRarity::Common: return FLinearColor::White;
    case ENSCardRarity::Uncommon: return FLinearColor(0.20f, 0.82f, 0.34f, 1.0f);
    case ENSCardRarity::Rare: return FLinearColor(1.0f, 0.82f, 0.16f, 1.0f);
    default: return FLinearColor(0.55f, 0.55f, 0.58f, 1.0f);
    }
}

UENUM(BlueprintType)
enum class ENSDeckTheme : uint8
{
    None UMETA(DisplayName = "Nenhum"),
    LandsOfPharaoh UMETA(DisplayName = "Terras do Faraó"),
    SteamAge UMETA(DisplayName = "Era do Vapor"),
    RoundTable UMETA(DisplayName = "Távola Redonda"),
    PowerfulFamily UMETA(DisplayName = "Poderosa Família")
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
    BoilerWorker,
    PressureRifle,
    ArmoredWelder,
    KeyGuard,
    CoalColossus,
    PressureOverload,
    LubricatedGears,
    FactoryWhistle,
    SekhmetFury,
    AnubisSpear,
    ThothScribe,
    KhepriScarab,
    SobekChampion,
    SootSaboteur,
    BrassAutomaton,
    TeslaEngineer,
    RailGunner,
    SteamFieldMedic,
    // Távola Redonda. Cada identidade possui um núcleo pequeno e legível;
    // especializações continuam sendo aplicadas no Marco 6.
    RoundTableArthurCleave,
    RoundTableLancelotDuel,
    RoundTableMerlinWard,
    RoundTableGawainSolar,
    RoundTableGalahadGrail,
    RoundTablePercivalPierce,
    RoundTableAvalonWitch,
    RoundTableBlackKnight,
    RoundTableRoyalArcher,
    RoundTableTableGuardian,
    // Poderosa Família. A facção usa foco de alvo, proteção, emboscada e
    // economia limitada; nenhuma habilidade cria renda infinita.
    PowerfulFamilyDonCommand,
    PowerfulFamilyCaporegimeCommand,
    PowerfulFamilyConsigliereMark,
    PowerfulFamilyGunslingerPrecision,
    PowerfulFamilyBodyguardIntercept,
    PowerfulFamilyShotgunnerCone,
    PowerfulFamilyInfiltratorAmbush,
    PowerfulFamilyDemolitionistBlast,
    PowerfulFamilyUndergroundMedic,
    PowerfulFamilySmugglerArsenal
};

UENUM(BlueprintType)
enum class ENSCombatRole : uint8
{
    None,
    Tank,
    Assassin,
    Ranged,
    Bruiser,
    Support,
    Disruptor,
    AntiTank
};

UENUM(BlueprintType)
enum class ENSCardTargetMode : uint8
{
    None,
    AlliedUnit,
    AlliedArea,
    AlliedCell,
    EnemyCell,
    Economy
};

UENUM(BlueprintType)
enum class ENSBuffPersistence : uint8
{
    TemporaryCombat UMETA(DisplayName = "Temporario de Combate"),
    TemporaryRound UMETA(DisplayName = "Temporario de Rodada"),
    PermanentMatch UMETA(DisplayName = "Permanente na Partida")
};

UENUM(BlueprintType)
enum class ENSBuffStackRule : uint8
{
    Replace,
    RefreshDuration,
    AddStacks,
    UniqueBySource
};

USTRUCT(BlueprintType)
struct MEUPROJETO_API FNSBuffModifiers
{
    GENERATED_BODY()

    UPROPERTY(BlueprintReadOnly) float AttackMultiplier = 1.0f;
    UPROPERTY(BlueprintReadOnly) float DefenseBonus = 0.0f;
    UPROPERTY(BlueprintReadOnly) float MaxHealthMultiplier = 1.0f;
    UPROPERTY(BlueprintReadOnly) float MoveSpeedMultiplier = 1.0f;
    UPROPERTY(BlueprintReadOnly) float AttackSpeedMultiplier = 1.0f;
    UPROPERTY(BlueprintReadOnly) float RangeBonus = 0.0f;
    UPROPERTY(BlueprintReadOnly) float CriticalChanceBonus = 0.0f;
    UPROPERTY(BlueprintReadOnly) float CriticalDamageMultiplier = 1.0f;
    UPROPERTY(BlueprintReadOnly) float ShieldBonus = 0.0f;
};

USTRUCT(BlueprintType)
struct MEUPROJETO_API FNSBuffInstance
{
    GENERATED_BODY()

    UPROPERTY(BlueprintReadOnly) FGuid BuffId;
    UPROPERTY(BlueprintReadOnly) FName Source = NAME_None;
    UPROPERTY(BlueprintReadOnly) FGuid SourceInstanceId;
    UPROPERTY(BlueprintReadOnly) FGuid TargetInstanceId;
    UPROPERTY(BlueprintReadOnly) FString DisplayName;
    UPROPERTY(BlueprintReadOnly) FString Description;
    UPROPERTY(BlueprintReadOnly) ENSBuffPersistence Persistence = ENSBuffPersistence::TemporaryCombat;
    UPROPERTY(BlueprintReadOnly) float Magnitude = 0.0f;
    UPROPERTY(BlueprintReadOnly) FNSBuffModifiers Modifiers;
    UPROPERTY(BlueprintReadOnly) float Duration = 0.0f;
    UPROPERTY(BlueprintReadOnly) float RemainingDuration = 0.0f;
    UPROPERTY(BlueprintReadOnly) int32 Stacks = 1;
    UPROPERTY(BlueprintReadOnly) ENSBuffStackRule StackRule = ENSBuffStackRule::UniqueBySource;
    UPROPERTY(BlueprintReadOnly) FName VisualId = NAME_None;
    UPROPERTY(BlueprintReadOnly) FString Tooltip;

    bool IsPermanent() const { return Persistence == ENSBuffPersistence::PermanentMatch; }
};

USTRUCT(BlueprintType)
struct MEUPROJETO_API FNSResolvedUnitStats
{
    GENERATED_BODY()

    UPROPERTY(BlueprintReadOnly) float Attack = 0.0f;
    UPROPERTY(BlueprintReadOnly) float Defense = 0.0f;
    UPROPERTY(BlueprintReadOnly) float MaxHealth = 0.0f;
    UPROPERTY(BlueprintReadOnly) float CurrentHealth = 0.0f;
    UPROPERTY(BlueprintReadOnly) float MoveSpeed = 0.0f;
    UPROPERTY(BlueprintReadOnly) float AttackSpeed = 0.0f;
    UPROPERTY(BlueprintReadOnly) float AttackInterval = 0.0f;
    UPROPERTY(BlueprintReadOnly) float Range = 0.0f;
    UPROPERTY(BlueprintReadOnly) float CriticalChance = 0.0f;
    UPROPERTY(BlueprintReadOnly) float CriticalDamage = 2.0f;
    UPROPERTY(BlueprintReadOnly) float LifeSteal = 0.0f;
    UPROPERTY(BlueprintReadOnly) float Shield = 0.0f;
    UPROPERTY(BlueprintReadOnly) ENSCombatRole CombatRole = ENSCombatRole::None;
    UPROPERTY(BlueprintReadOnly) ENSCardRarity Rarity = ENSCardRarity::Common;
    UPROPERTY(BlueprintReadOnly) int32 Level = 1;
    UPROPERTY(BlueprintReadOnly) int32 Cost = 0;
    UPROPERTY(BlueprintReadOnly) int32 SaleValue = 0;
};

USTRUCT(BlueprintType)
struct MEUPROJETO_API FNSSpecializationDefinition
{
    GENERATED_BODY()

    UPROPERTY(BlueprintReadOnly) FName SpecializationId = NAME_None;
    UPROPERTY(BlueprintReadOnly) FString DisplayName;
    UPROPERTY(BlueprintReadOnly) FString ShortName;
    UPROPERTY(BlueprintReadOnly) FString Description;
    UPROPERTY(BlueprintReadOnly) FString CapstoneDescription;
    UPROPERTY(BlueprintReadOnly) FName VisualId = NAME_None;
    UPROPERTY(BlueprintReadOnly) FNSBuffModifiers Modifiers;
    UPROPERTY(BlueprintReadOnly) FNSBuffModifiers CapstoneModifiers;
    UPROPERTY(BlueprintReadOnly) TMap<FName, float> AbilityParameters;
};

USTRUCT(BlueprintType)
struct MEUPROJETO_API FNSCardDefinition
{
    GENERATED_BODY()

    UPROPERTY(BlueprintReadOnly) FName CardId = NAME_None;
    UPROPERTY(BlueprintReadOnly) FName VisualId = NAME_None;
    UPROPERTY(BlueprintReadOnly) FString DisplayName;
    UPROPERTY(BlueprintReadOnly) FString HudLabel;
    UPROPERTY(BlueprintReadOnly) FString Description;
    // Ausente nos JSONs antigos => V1. Somente definições explicitamente V2
    // passam pelas regras de raridade, atributos, papel e Action novas.
    UPROPERTY(BlueprintReadOnly) ENSCombatDesignVersion CombatDesignVersion =
        ENSCombatDesignVersion::LegacyV1;
    UPROPERTY(BlueprintReadOnly) ENSCardType Type = ENSCardType::Warrior;
    UPROPERTY(BlueprintReadOnly) ENSCardAvailability Availability = ENSCardAvailability::Active;
    // Identidade publica da faccao. Deck permanece apenas como chave legada de tema.
    UPROPERTY(BlueprintReadOnly) FName FactionId = NAME_None;
    UPROPERTY(BlueprintReadOnly) ENSCardRarity Rarity = ENSCardRarity::Common;
    UPROPERTY(BlueprintReadOnly) float DrawWeight = 1.0f;
    UPROPERTY(BlueprintReadOnly) ENSDeckTheme Deck = ENSDeckTheme::None;
    UPROPERTY(BlueprintReadOnly) int32 CopyCount = 0;
    UPROPERTY(BlueprintReadOnly) int32 GoldCost = 0;
    UPROPERTY(BlueprintReadOnly) int32 MaxLevel = 1;
    UPROPERTY(BlueprintReadOnly) int32 UnitVariant = 1;
    UPROPERTY(BlueprintReadOnly) ENSCardAbility Ability = ENSCardAbility::None;
    UPROPERTY(BlueprintReadOnly) ENSCombatRole CombatRole = ENSCombatRole::None;
    UPROPERTY(BlueprintReadOnly) ENSWarriorRole PrimaryRole = ENSWarriorRole::None;
    UPROPERTY(BlueprintReadOnly) ENSWarriorRole SecondaryRole = ENSWarriorRole::None;
    UPROPERTY(BlueprintReadOnly) ENSCardTargetMode TargetMode = ENSCardTargetMode::None;
    UPROPERTY(BlueprintReadOnly) float BaseHealth = 0.0f;
    UPROPERTY(BlueprintReadOnly) float BaseDamage = 0.0f;
    UPROPERTY(BlueprintReadOnly) float MoveSpeed = 0.0f;
    UPROPERTY(BlueprintReadOnly) float AttackInterval = 0.0f;
    UPROPERTY(BlueprintReadOnly) float AttackRange = 0.0f;
    UPROPERTY(BlueprintReadOnly) FNSWarriorStatsV2 WarriorStatsV2;
    UPROPERTY(BlueprintReadOnly) FNSWarriorActionDefinition ActionV2;
    UPROPERTY(BlueprintReadOnly) FNSManaConfig ManaV2;
    UPROPERTY(BlueprintReadOnly) FNSPrototypeSpecialDefinition SpecialV2;
    UPROPERTY(BlueprintReadOnly) bool bHasGameplayV2Special = false;
    UPROPERTY(BlueprintReadOnly) TMap<FName, float> AbilityParameters;
    UPROPERTY(BlueprintReadOnly) TArray<FNSSpecializationDefinition> Specializations;
    UPROPERTY(BlueprintReadOnly) TArray<FName> SynergyTags;
};

USTRUCT(BlueprintType)
struct MEUPROJETO_API FNSDeckCardEntry
{
    GENERATED_BODY()
    UPROPERTY(BlueprintReadOnly) FName CardId = NAME_None;
    UPROPERTY(BlueprintReadOnly) int32 Copies = 0;
};

USTRUCT(BlueprintType)
struct MEUPROJETO_API FNSDeckDefinition
{
    GENERATED_BODY()
    UPROPERTY(BlueprintReadOnly) ENSDeckTheme Theme = ENSDeckTheme::None;
    UPROPERTY(BlueprintReadOnly) FString DisplayName;
    UPROPERTY(BlueprintReadOnly) FString BaseName;
    UPROPERTY(BlueprintReadOnly) FName BaseVisualId = NAME_None;
    UPROPERTY(BlueprintReadOnly) TArray<FNSDeckCardEntry> Cards;
};

USTRUCT(BlueprintType)
struct MEUPROJETO_API FNSBaseLevelDefinition
{
    GENERATED_BODY()
    UPROPERTY(BlueprintReadOnly) int32 Level = 1;
    UPROPERTY(BlueprintReadOnly) int32 UpgradeCost = 0;
    UPROPERTY(BlueprintReadOnly) int32 SoldierCount = 5;
    UPROPERTY(BlueprintReadOnly) float SoldierStatMultiplier = 1.0f;
    // A Base controla a qualidade do pool infinito oficial de tres raridades.
    UPROPERTY(BlueprintReadOnly) float CommonRarityWeight = 55.0f;
    UPROPERTY(BlueprintReadOnly) float UncommonRarityWeight = 28.0f;
    UPROPERTY(BlueprintReadOnly) float RareRarityWeight = 17.0f;
    // Campo legado mantido para compatibilidade de dados antigos. Nunca entra
    // no sorteio V2 e deve permanecer zero em dados novos.
    UPROPERTY(BlueprintReadOnly) float EpicRarityWeight = 0.0f;

    float GetRarityWeight(const ENSCardRarity Rarity) const
    {
        switch (Rarity)
        {
        case ENSCardRarity::Common: return CommonRarityWeight;
        case ENSCardRarity::Uncommon: return UncommonRarityWeight;
        case ENSCardRarity::Rare: return RareRarityWeight;
        case ENSCardRarity::Epic: return 0.0f;
        default: return 0.0f;
        }
    }
};

USTRUCT(BlueprintType)
struct MEUPROJETO_API FNSGameplayBalance
{
    GENERATED_BODY()
    UPROPERTY(BlueprintReadOnly) int32 InitialGold = 10;
    // Phase 7D match-resolution tuning. These values are centralized here so
    // combat roles, UI and legacy attacker/defender code cannot alter them.
    UPROPERTY(BlueprintReadOnly) int32 InitialBaseHealth = 100;
    UPROPERTY(BlueprintReadOnly) int32 BaseDamageFlat = 4;
    UPROPERTY(BlueprintReadOnly) int32 BaseDamagePerSurvivor = 3;
    UPROPERTY(BlueprintReadOnly) float CombatResultHealthTolerance = 0.01f;
    UPROPERTY(BlueprintReadOnly) int32 VictoryIncome = 3;
    UPROPERTY(BlueprintReadOnly) int32 DefeatIncome = 2;
    UPROPERTY(BlueprintReadOnly) int32 LossProtectionThreshold = 3;
    UPROPERTY(BlueprintReadOnly) float PreparationDuration = 30.0f;
    UPROPERTY(BlueprintReadOnly) float CombatDuration = 8.0f;
    UPROPERTY(BlueprintReadOnly) float ResolutionDuration = 4.0f;
    UPROPERTY(BlueprintReadOnly) float MatchEndedDuration = 8.0f;
    UPROPERTY(BlueprintReadOnly) float SoldierBaseHealth = 65.0f;
    UPROPERTY(BlueprintReadOnly) float SoldierBaseDamage = 11.0f;
    UPROPERTY(BlueprintReadOnly) float SoldierMoveSpeed = 0.9f;
    UPROPERTY(BlueprintReadOnly) float SoldierAttackInterval = 0.78f;
    UPROPERTY(BlueprintReadOnly) float EnemyBaseHealth = 68.0f;
    UPROPERTY(BlueprintReadOnly) float EnemyBaseDamage = 10.0f;
    UPROPERTY(BlueprintReadOnly) float EnemyMoveSpeed = 0.88f;
    UPROPERTY(BlueprintReadOnly) float EnemyAttackInterval = 0.8f;
    UPROPERTY(BlueprintReadOnly) int32 MaxActiveWarriors = 4;
    UPROPERTY(BlueprintReadOnly) float SellRefundRatio = 0.5f;
    UPROPERTY(BlueprintReadOnly) int32 ScoutingCost = 0;
    UPROPERTY(BlueprintReadOnly) float CommonRarityWeight = 55.0f;
    UPROPERTY(BlueprintReadOnly) float UncommonRarityWeight = 28.0f;
    UPROPERTY(BlueprintReadOnly) float RareRarityWeight = 17.0f;
    UPROPERTY(BlueprintReadOnly) float EpicRarityWeight = 0.0f;
    // Combat V2 usa faixas disjuntas e três raridades oficiais.
    UPROPERTY(BlueprintReadOnly) FNSRarityCostRangeV2 CommonCostRangeV2;
    UPROPERTY(BlueprintReadOnly) FNSRarityCostRangeV2 UncommonCostRangeV2;
    UPROPERTY(BlueprintReadOnly) FNSRarityCostRangeV2 RareCostRangeV2;
    UPROPERTY(BlueprintReadOnly) TArray<FNSRarityDistributionV2> RarityByBaseLevelV2;
    UPROPERTY(BlueprintReadOnly) float MaxDefenseReduction = 0.80f;
    UPROPERTY(BlueprintReadOnly) float SecondaryRoleCompositionWeight = 0.50f;
    UPROPERTY(BlueprintReadOnly) int32 MaxPureSupportsForBots = 2;
    UPROPERTY(BlueprintReadOnly) float WarriorDrawWeight = 100.0f;
    UPROPERTY(BlueprintReadOnly) float SynergyProximityRange = 1.5f;
    UPROPERTY(BlueprintReadOnly) float PharaohArcherProtection = 0.10f;
    UPROPERTY(BlueprintReadOnly) float PharaohPriestHealBonus = 0.15f;
    UPROPERTY(BlueprintReadOnly) float PharaohBastetCritBonus = 0.10f;
    UPROPERTY(BlueprintReadOnly) float PharaohChariotImpactBonus = 0.15f;
    UPROPERTY(BlueprintReadOnly) float SteamRifleAttackSpeedBonus = 0.10f;
    UPROPERTY(BlueprintReadOnly) float SteamWelderHighHealthDamageBonus = 0.10f;
    UPROPERTY(BlueprintReadOnly) float SteamWorkerColossusBonus = 0.08f;
    UPROPERTY(BlueprintReadOnly) float RecruitmentFocusWeightMultiplier = 1.40f;
    UPROPERTY(BlueprintReadOnly) int32 RecruitmentFocusFreeChangesPerRound = 1;
    UPROPERTY(BlueprintReadOnly) int32 RecruitmentFocusExtraChangeCost = 1;
    UPROPERTY(BlueprintReadOnly) int32 DuplicateProtectionThreshold = 6;
    // Pesos provisórios das heurísticas 7F. As chaves vivem no JSON canônico
    // para permitir playtest/tuning sem recompilar o módulo de gameplay.
    UPROPERTY(BlueprintReadOnly) TMap<FName, float> BotHeuristicWeights;
    UPROPERTY(BlueprintReadOnly) float WarCouncilDuration = 40.0f;
    // Compatibilidade de dados legados. O Mercado de Guerra foi removido do
    // produto ativo e estes valores nao sao carregados pelo catalogo.
    UPROPERTY(BlueprintReadOnly) float WarMarketDuration = 0.0f;
    UPROPERTY(BlueprintReadOnly) float WarMarketBotPickDelay = 0.0f;
    UPROPERTY(BlueprintReadOnly) int32 WarMarketGoldOffer = 0;
    UPROPERTY(BlueprintReadOnly) int32 WarMarketOfferCount = 0;
    UPROPERTY(BlueprintReadOnly) int32 WarMarketWarriorOffers = 0;
    UPROPERTY(BlueprintReadOnly) int32 WarMarketBaseVoucherDiscount = 0;
    UPROPERTY(BlueprintReadOnly) TArray<int32> WarCouncilRounds;
    UPROPERTY(BlueprintReadOnly) int32 FractureWarningRound = 10;
    UPROPERTY(BlueprintReadOnly) int32 FractureActivationRound = 11;
    // Legado vazio: nenhuma configuracao ativa preenche esta lista.
    UPROPERTY(BlueprintReadOnly) TArray<int32> WarMarketRounds;
    UPROPERTY(BlueprintReadOnly) TArray<float> CardLevelMultipliers;
    UPROPERTY(BlueprintReadOnly) TArray<FNSBaseLevelDefinition> BaseLevels;

    const FNSRarityDistributionV2* FindV2RarityDistribution(const int32 Level) const
    {
        return RarityByBaseLevelV2.FindByPredicate([Level](const FNSRarityDistributionV2& Entry)
        {
            return Entry.Level == Level;
        });
    }

    float GetBotHeuristicWeight(const FName Key, const float Fallback) const
    {
        const float* Value = BotHeuristicWeights.Find(Key);
        return Value && FMath::IsFinite(*Value) ? *Value : Fallback;
    }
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
    UPROPERTY(BlueprintReadOnly, Category = "Carta")
    int32 Level = 1;

    // Quantas cartas de nível 1 estão representadas nesta instância.
    UPROPERTY(BlueprintReadOnly, Category = "Carta")
    int32 CopiesRepresented = 1;

    // Parte da obrigacao de implantacao ja liquidada. Um desconto confirmado
    // tambem liquida a parcela descontada, evitando cobrar o cupom novamente
    // numa fusao futura. O valor acompanha mao, campo, bots e snapshots.
    UPROPERTY(BlueprintReadOnly, Category = "Carta")
    int32 PaidDeploymentValue = 0;

    UPROPERTY(BlueprintReadOnly, Category = "Carta")
    TMap<FName, float> TemporaryValues;

    // Fonte de verdade de efeitos que acompanham esta instancia ate sua venda.
    UPROPERTY(BlueprintReadOnly, Category = "Carta")
    TArray<FNSBuffInstance> PermanentBuffs;

    UPROPERTY(BlueprintReadOnly, Category = "Carta")
    FName SpecializationId = NAME_None;

    UPROPERTY(BlueprintReadOnly, Category = "Carta")
    bool bSpecializationChosen = false;
};

namespace NSCardDeploymentValue
{
    inline int32 EquivalentCopiesForLevel(const int32 Level)
    {
        return 1 << FMath::Clamp(Level - 1, 0, 3);
    }

    inline int32 Required(const int32 BaseCost, const int32 CopiesRepresented)
    {
        return FMath::Max(0, BaseCost) * FMath::Max(1, CopiesRepresented);
    }

    inline int32 Outstanding(const int32 BaseCost, const FNSCardInstance& Card)
    {
        return FMath::Max(0, Required(BaseCost, Card.CopiesRepresented) -
            FMath::Max(0, Card.PaidDeploymentValue));
    }
}
