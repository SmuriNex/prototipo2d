#pragma once

#include "CoreMinimal.h"
#include "Cards/NSCardTypes.h"
#include "Strategy/NSStrategicGameplayTypes.h"
#include "NSWarSystemsTypes.generated.h"

UENUM(BlueprintType)
enum class ENSDirectiveDuration : uint8
{
    Immediate,
    PermanentMatch,
    NextCombat,
    OncePerRound
};

UENUM(BlueprintType)
enum class ENSStrategicEvent : uint8
{
    None,
    WarCouncil,
    WarMarket
};

UENUM(BlueprintType)
enum class ENSWarMarketOfferType : uint8
{
    Warrior,
    Gold,
    BaseVoucher,
    CouncilSeal
};

USTRUCT(BlueprintType)
struct MEUPROJETO_API FNSWarCouncilDirective
{
    GENERATED_BODY()
    UPROPERTY(BlueprintReadOnly) FName DirectiveId = NAME_None;
    UPROPERTY(BlueprintReadOnly) FName LegacySupportCardId = NAME_None;
    UPROPERTY(BlueprintReadOnly) FString DisplayName;
    UPROPERTY(BlueprintReadOnly) FString Description;
    UPROPERTY(BlueprintReadOnly) FName FactionId = NAME_None;
    UPROPERTY(BlueprintReadOnly) ENSDirectiveDuration Duration = ENSDirectiveDuration::PermanentMatch;
    UPROPERTY(BlueprintReadOnly) ENSCardRarity Rarity = ENSCardRarity::Common;
    UPROPERTY(BlueprintReadOnly) FName VisualId = NAME_None;
    UPROPERTY(BlueprintReadOnly) TArray<FNSBuffModifiers> TierModifiers;
    UPROPERTY(BlueprintReadOnly) TArray<float> TierPrimaryValues;
    UPROPERTY(BlueprintReadOnly) TArray<float> TierSecondaryValues;
    UPROPERTY(BlueprintReadOnly) float DrawWeight = 1.0f;
    UPROPERTY(BlueprintReadOnly) int32 MaximumTier = 3;
    UPROPERTY(BlueprintReadOnly) bool bRequiresWarriorTarget = false;
    UPROPERTY(BlueprintReadOnly) TArray<FName> CompositionTags;
};

USTRUCT(BlueprintType)
struct MEUPROJETO_API FNSOwnedDirective
{
    GENERATED_BODY()
    UPROPERTY(BlueprintReadOnly) FName DirectiveId = NAME_None;
    UPROPERTY(BlueprintReadOnly) int32 Tier = 1;
    UPROPERTY(BlueprintReadOnly) int32 Charges = 0;
    UPROPERTY(BlueprintReadOnly) FGuid TargetInstanceId;
    UPROPERTY(BlueprintReadOnly) int32 AcquiredRound = 0;
    UPROPERTY(BlueprintReadOnly) int32 LastTriggeredRound = INDEX_NONE;
};

USTRUCT(BlueprintType)
struct MEUPROJETO_API FNSRecruitmentFocusState
{
    GENERATED_BODY()
    UPROPERTY(BlueprintReadOnly) FName FocusCardId = NAME_None;
    UPROPERTY(BlueprintReadOnly) int32 ChangesThisRound = 0;
    UPROPERTY(BlueprintReadOnly) int32 PurchasesWithoutOwnedDuplicate = 0;
    UPROPERTY(BlueprintReadOnly) bool bDuplicateProtectionReady = false;
};

USTRUCT(BlueprintType)
struct MEUPROJETO_API FNSWarMarketOffer
{
    GENERATED_BODY()
    UPROPERTY(BlueprintReadOnly) FGuid OfferId;
    UPROPERTY(BlueprintReadOnly) ENSWarMarketOfferType Type = ENSWarMarketOfferType::Warrior;
    UPROPERTY(BlueprintReadOnly) FName CardId = NAME_None;
    UPROPERTY(BlueprintReadOnly) FName FactionId = NAME_None;
    UPROPERTY(BlueprintReadOnly) ENSCardRarity Rarity = ENSCardRarity::Common;
    UPROPERTY(BlueprintReadOnly) FString DisplayName;
    UPROPERTY(BlueprintReadOnly) FString Description;
    UPROPERTY(BlueprintReadOnly) int32 Amount = 0;
    UPROPERTY(BlueprintReadOnly) bool bConsumed = false;
    UPROPERTY(BlueprintReadOnly) int32 ChosenByPlayerIndex = INDEX_NONE;
};

USTRUCT(BlueprintType)
struct MEUPROJETO_API FNSCombatantPerformance
{
    GENERATED_BODY()
    UPROPERTY(BlueprintReadOnly) FGuid InstanceId;
    UPROPERTY(BlueprintReadOnly) FName CardId = NAME_None;
    UPROPERTY(BlueprintReadOnly) float DamageDealt = 0.0f;
    UPROPERTY(BlueprintReadOnly) float DamageReceived = 0.0f;
    UPROPERTY(BlueprintReadOnly) float HealingDone = 0.0f;
    UPROPERTY(BlueprintReadOnly) int32 Eliminations = 0;
};

USTRUCT(BlueprintType)
struct MEUPROJETO_API FNSCombatSummary
{
    GENERATED_BODY()
    UPROPERTY(BlueprintReadOnly) int32 Round = 0;
    UPROPERTY(BlueprintReadOnly) bool bPlayerWon = false;
    UPROPERTY(BlueprintReadOnly) int32 HealthDamage = 0;
    /** Authoritative count at summary capture; Units remains the full performance history. */
    UPROPERTY(BlueprintReadOnly) int32 SurvivingWarriors = 0;
    UPROPERTY(BlueprintReadOnly) TArray<FNSCombatantPerformance> Units;
    UPROPERTY(BlueprintReadOnly) FName TopDamageCardId = NAME_None;
    UPROPERTY(BlueprintReadOnly) FName TopAbsorptionCardId = NAME_None;
    UPROPERTY(BlueprintReadOnly) FName TopEliminationsCardId = NAME_None;
    UPROPERTY(BlueprintReadOnly) FName TopDirectiveId = NAME_None;
    UPROPERTY(BlueprintReadOnly) TArray<FName> RelevantDirectives;
    UPROPERTY(BlueprintReadOnly) TArray<FName> RelevantSynergies;
};

/**
 * Um desconto concedido pelo Conselho permanece como uma utilização própria.
 * A fila única conserva a ordem de aquisição mesmo quando descontos gerais e
 * exclusivos de Guerreiro coexistem entre os Conselhos I e II.
 */
USTRUCT(BlueprintType)
struct MEUPROJETO_API FNSPendingCardDiscount
{
    GENERATED_BODY()

    UPROPERTY(BlueprintReadOnly) int32 Amount = 0;
    UPROPERTY(BlueprintReadOnly) bool bWarriorOnly = false;
};

USTRUCT(BlueprintType)
struct MEUPROJETO_API FNSPlayerStrategicState
{
    GENERATED_BODY()
    // Doutrina e uma identidade publica da partida. O efeito dela continua
    // data-driven em ActiveEffects, mas o id/categoria ficam persistentes para
    // HUD, espectador e relatorios.
    UPROPERTY(BlueprintReadOnly) FName DoctrineId = NAME_None;
    UPROPERTY(BlueprintReadOnly) FName DoctrineCategoryId = NAME_None;
    UPROPERTY(BlueprintReadOnly) TArray<FName> DoctrineTags;
    // Fonte unica dos efeitos estrategicos novos. Diretivas legadas abaixo
    // permanecem apenas para carregamento seguro durante a migracao; o loop
    // ativo usa efeitos sem tier nem raridade.
    UPROPERTY(BlueprintReadOnly) TArray<FNSStrategicEffectInstance> ActiveEffects;
    UPROPERTY(BlueprintReadOnly) TArray<FNSCouncilPickRecord> CouncilPicks;
    /** Linha horizontal sorteada uma única vez para a Doutrina Em Fila. */
    UPROPERTY(BlueprintReadOnly) int32 DoctrineSelectedRow = INDEX_NONE;
    /** Modificadores econômicos permanentes, derivados exclusivamente dos dados. */
    UPROPERTY(BlueprintReadOnly) float CardCostDiscountRate = 0.0f;
    UPROPERTY(BlueprintReadOnly) float OfferRarityBonus = 0.0f;
    UPROPERTY(BlueprintReadOnly) int32 IncomeGoldBonus = 0;
    UPROPERTY(BlueprintReadOnly) int32 BonusBaseSoldiersPerLevel = 0;
    UPROPERTY(BlueprintReadOnly) float BaseSoldierPowerPerUpgrade = 0.0f;
    // Campos singulares mantidos como espelho compatível do primeiro uso. As
    // filas são autoritativas e impedem que uma recompensa do Conselho II
    // apague outra ainda não consumida do Conselho I.
    UPROPERTY(BlueprintReadOnly) int32 NextCardCostDiscount = 0;
    UPROPERTY(BlueprintReadOnly) bool bNextCardDiscountWarriorOnly = false;
    UPROPERTY(BlueprintReadOnly) TArray<FNSPendingCardDiscount> PendingCardDiscounts;
    UPROPERTY(BlueprintReadOnly) float NextOfferRarityBonus = 0.0f;
    UPROPERTY(BlueprintReadOnly) TArray<float> PendingOfferRarityBonuses;
    UPROPERTY(BlueprintReadOnly) int32 FreeOfferRefreshes = 0;
    UPROPERTY(BlueprintReadOnly) TArray<FName> PendingArsenalChoices;
    // Uma recompensa do Conselho nunca desaparece por falta de espaco. Ela
    // permanece isolada no snapshot do participante ate a proxima vaga da mao.
    UPROPERTY(BlueprintReadOnly) TArray<FName> PendingCouncilWarriorCards;
    UPROPERTY(BlueprintReadOnly) float NextDefeatDamageReduction = 0.0f;
    UPROPERTY(BlueprintReadOnly) TArray<float> PendingDefeatDamageReductions;
    UPROPERTY(BlueprintReadOnly) FNSFracturePlayerState Fracture;
    UPROPERTY(BlueprintReadOnly) TArray<FNSOwnedDirective> Directives;
    UPROPERTY(BlueprintReadOnly) FNSRecruitmentFocusState RecruitmentFocus;
    UPROPERTY(BlueprintReadOnly) int32 BaseUpgradeVoucherDiscount = 0;
    UPROPERTY(BlueprintReadOnly) int32 PendingCouncilRerolls = 0;
    // Guarda contra dupla resolucao quando o timer do Conselho expira ao mesmo
    // tempo que uma escolha valida chega do jogador.
    UPROPERTY(BlueprintReadOnly) int32 LastCouncilResolvedRound = INDEX_NONE;
};
