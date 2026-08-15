#pragma once

#include "CoreMinimal.h"
#include "NSStrategicGameplayTypes.generated.h"

/** Durações compartilhadas por Doutrinas e recompensas do Conselho. */
UENUM(BlueprintType)
enum class ENSStrategicEffectDuration : uint8
{
    Immediate,
    NextCombat,
    NextRound,
    NumCombats,
    PermanentMatch,
    Conditional
};

/**
 * O identificador do tipo é uma FName, intencionalmente data-driven. O
 * GameMode possui um ponto único que interpreta os tipos conhecidos; novos
 * tipos podem ser adicionados sem espalhar ifs por widgets ou cartas.
 */
USTRUCT(BlueprintType)
struct MEUPROJETO_API FNSStrategicEffectDefinition
{
    GENERATED_BODY()

    UPROPERTY(BlueprintReadOnly) FName EffectType = NAME_None;
    UPROPERTY(BlueprintReadOnly) ENSStrategicEffectDuration Duration = ENSStrategicEffectDuration::Immediate;
    UPROPERTY(BlueprintReadOnly) float Magnitude = 0.0f;
    UPROPERTY(BlueprintReadOnly) float SecondaryMagnitude = 0.0f;
    UPROPERTY(BlueprintReadOnly) int32 Uses = 0;
    UPROPERTY(BlueprintReadOnly) FName ConditionId = NAME_None;
    UPROPERTY(BlueprintReadOnly) TArray<FName> Tags;
};

USTRUCT(BlueprintType)
struct MEUPROJETO_API FNSStrategicEffectInstance
{
    GENERATED_BODY()

    UPROPERTY(BlueprintReadOnly) FName SourceId = NAME_None;
    UPROPERTY(BlueprintReadOnly) FNSStrategicEffectDefinition Definition;
    UPROPERTY(BlueprintReadOnly) int32 RemainingUses = 0;
    UPROPERTY(BlueprintReadOnly) int32 AcquiredRound = 0;
    UPROPERTY(BlueprintReadOnly) int32 LastAppliedRound = INDEX_NONE;

    bool IsExpired() const
    {
        return Definition.Duration == ENSStrategicEffectDuration::NumCombats && RemainingUses <= 0;
    }
};

USTRUCT(BlueprintType)
struct MEUPROJETO_API FNSDoctrineDefinition
{
    GENERATED_BODY()

    UPROPERTY(BlueprintReadOnly) FName DoctrineId = NAME_None;
    UPROPERTY(BlueprintReadOnly) FName CategoryId = NAME_None;
    UPROPERTY(BlueprintReadOnly) FName VariantId = NAME_None;
    UPROPERTY(BlueprintReadOnly) FString DisplayName;
    UPROPERTY(BlueprintReadOnly) FString Description;
    UPROPERTY(BlueprintReadOnly) TArray<FName> Tags;
    UPROPERTY(BlueprintReadOnly) TArray<FNSStrategicEffectDefinition> Effects;
    UPROPERTY(BlueprintReadOnly) float BotWeight = 1.0f;
    UPROPERTY(BlueprintReadOnly) FName IconId = NAME_None;
};

USTRUCT(BlueprintType)
struct MEUPROJETO_API FNSDoctrinePlayerState
{
    GENERATED_BODY()

    UPROPERTY(BlueprintReadOnly) FName CategoryId = NAME_None;
    UPROPERTY(BlueprintReadOnly) TArray<FName> PendingDoctrineIds;
    UPROPERTY(BlueprintReadOnly) FName SelectedDoctrineId = NAME_None;
    UPROPERTY(BlueprintReadOnly) bool bSelected = false;
};

USTRUCT(BlueprintType)
struct MEUPROJETO_API FNSCouncilRewardDefinition
{
    GENERATED_BODY()

    UPROPERTY(BlueprintReadOnly) FName RewardId = NAME_None;
    UPROPERTY(BlueprintReadOnly) FName CategoryId = NAME_None;
    UPROPERTY(BlueprintReadOnly) FString DisplayName;
    UPROPERTY(BlueprintReadOnly) FString Description;
    UPROPERTY(BlueprintReadOnly) TArray<FName> Tags;
    UPROPERTY(BlueprintReadOnly) FNSStrategicEffectDefinition Effect;
    UPROPERTY(BlueprintReadOnly) float BotWeight = 1.0f;
    UPROPERTY(BlueprintReadOnly) TArray<FName> DoctrineSynergyTags;
    UPROPERTY(BlueprintReadOnly) bool bAllowDuplicate = false;
};

USTRUCT(BlueprintType)
struct MEUPROJETO_API FNSCouncilRewardOption
{
    GENERATED_BODY()

    UPROPERTY(BlueprintReadOnly) int32 OptionIndex = INDEX_NONE;
    UPROPERTY(BlueprintReadOnly) FName RewardId = NAME_None;
    UPROPERTY(BlueprintReadOnly) FName CategoryId = NAME_None;
    UPROPERTY(BlueprintReadOnly) FString DisplayName;
    UPROPERTY(BlueprintReadOnly) FString Description;
    UPROPERTY(BlueprintReadOnly) TArray<FName> DoctrineSynergyTags;
    UPROPERTY(BlueprintReadOnly) bool bConsumed = false;
    UPROPERTY(BlueprintReadOnly) int32 ChosenByPlayerIndex = INDEX_NONE;
};

USTRUCT(BlueprintType)
struct MEUPROJETO_API FNSCouncilPickRecord
{
    GENERATED_BODY()

    UPROPERTY(BlueprintReadOnly) int32 CouncilIndex = 0;
    UPROPERTY(BlueprintReadOnly) int32 Round = 0;
    UPROPERTY(BlueprintReadOnly) int32 PickOrder = INDEX_NONE;
    UPROPERTY(BlueprintReadOnly) FName RewardId = NAME_None;
    UPROPERTY(BlueprintReadOnly) FName CategoryId = NAME_None;
};

UENUM(BlueprintType)
enum class ENSCouncilPickPhase : uint8
{
    None,
    Analysis,
    Picking,
    Complete
};

/** Estado público do Conselho: pool, ordem e escolhas podem ser consultados pela UI/scouting. */
USTRUCT(BlueprintType)
struct MEUPROJETO_API FNSCouncilPublicState
{
    GENERATED_BODY()

    UPROPERTY(BlueprintReadOnly) int32 CouncilIndex = 0;
    UPROPERTY(BlueprintReadOnly) int32 Round = 0;
    UPROPERTY(BlueprintReadOnly) ENSCouncilPickPhase PickPhase = ENSCouncilPickPhase::None;
    UPROPERTY(BlueprintReadOnly) TArray<int32> PickOrder;
    UPROPERTY(BlueprintReadOnly) int32 CurrentPickIndex = 0;
    UPROPERTY(BlueprintReadOnly) TArray<FNSCouncilRewardOption> Options;
    UPROPERTY(BlueprintReadOnly) TArray<FNSCouncilPickRecord> Picks;

    int32 GetCurrentPlayerIndex() const
    {
        return PickOrder.IsValidIndex(CurrentPickIndex) ? PickOrder[CurrentPickIndex] : INDEX_NONE;
    }
    bool IsComplete() const { return PickPhase == ENSCouncilPickPhase::Complete; }
};
