#include "GameplayV2/PowerfulFamily/NSPowerfulFamilySpecialStrategies.h"

#include "Board/NSBoardGameMode.h"
#include "Board/NSBoardStateComponent.h"
#include "Combat/NSCombatCoordinatorComponent.h"
#include "Combat/NSStatusEffectComponent.h"
#include "Engine/World.h"
#include "GameplayV2/NSGameplayV2CoordinatorComponent.h"
#include "GameplayV2/NSGameplayV2TargetSelector.h"
#include "GameplayV2/NSManaComponent.h"
#include "GameplayV2/NSSpecialAbilityStrategy.h"
#include "Units/NSBoardUnit.h"

namespace
{
const TSet<FName>& RegisteredIds()
{
    static const TSet<FName> Ids = {
        TEXT("family_presas_do_chefe"),
        TEXT("family_ordem_do_chefe"),
        TEXT("family_extorsao"),
        TEXT("family_lavagem_estrategica"),
        TEXT("family_protecao_particular"),
        TEXT("family_marcado_para_morrer"),
        TEXT("family_tiro_ao_alvo"),
        TEXT("family_eliminacao_total"),
        TEXT("family_brutamonte_da_rua"),
        TEXT("family_jurado_de_morte")
    };
    return Ids;
}

FName MakeSourceId(const FNSPrototypeSpecialDefinition& Definition,
    const ANSBoardUnit& Caster)
{
    return FName(*FString::Printf(TEXT("%s_%s"), *Definition.SpecialId.ToString(),
        *Caster.GetSourceCardInstanceId().ToString(EGuidFormats::Digits)));
}

bool ApplyConfiguredStatus(ANSBoardUnit& Target, const FName EffectId,
    ANSBoardUnit& Caster, const float MagnitudeOverride = -1.0f,
    const float DurationOverride = -1.0f)
{
    UNSStatusEffectComponent* Status = Target.GetStatusEffectComponent();
    return Status && !EffectId.IsNone() && Status->ApplyStatusByIdWithOverrides(
        EffectId, &Caster, Caster.GetSourceCardInstanceId(), MagnitudeOverride,
        DurationOverride);
}

bool IsMarked(const ANSBoardUnit& Unit)
{
    const UNSStatusEffectComponent* Status = Unit.GetStatusEffectComponent();
    return Status && Status->IsMarked();
}

bool MoveToward(ANSBoardUnit& Caster, const ANSBoardUnit& Target,
    const float MaximumDistance, const float StopDistance, const float Duration)
{
    const FVector2D Start(Caster.GetVisualColumn(), Caster.GetVisualRow());
    const FVector2D End(Target.GetVisualColumn(), Target.GetVisualRow());
    const float Distance = FVector2D::Distance(Start, End);
    const float ResolvedDistance = FMath::Min(FMath::Max(0.0f,
        Distance - FMath::Max(0.0f, StopDistance)),
        FMath::Max(0.0f, MaximumDistance));
    if (ResolvedDistance <= 0.0f) return false;

    const FVector2D Direction = (End - Start).GetSafeNormal();
    ANSBoardGameMode* GameMode = Caster.GetWorld()
        ? Cast<ANSBoardGameMode>(Caster.GetWorld()->GetAuthGameMode()) : nullptr;
    const UNSBoardStateComponent* BoardState = GameMode
        ? GameMode->GetBoardState() : nullptr;
    TArray<ANSBoardUnit*> RuntimeUnits;
    if (UNSCombatCoordinatorComponent* Combat = Caster.GetCombatCoordinator())
        Combat->GetUnits(RuntimeUnits);

    // Resolve deterministically backwards along the leap path. The combat
    // position stays transient, but its destination must be a valid, free
    // board cell and cannot overlap another live runtime combatant.
    constexpr float SearchStep = 0.25f;
    constexpr float MinimumRuntimeSeparation = 0.55f;
    for (float CandidateDistance = ResolvedDistance;
        CandidateDistance > KINDA_SMALL_NUMBER; CandidateDistance -= SearchStep)
    {
        const FVector2D Candidate = Start + Direction * CandidateDistance;
        const int32 CandidateRow = FMath::RoundToInt(Candidate.Y);
        const int32 CandidateColumn = FMath::RoundToInt(Candidate.X);
        if (BoardState && (!BoardState->IsValidCell(CandidateRow, CandidateColumn) ||
            BoardState->IsCellOccupied(CandidateRow, CandidateColumn, &Caster)))
        {
            continue;
        }

        const bool bRuntimeOccupied = RuntimeUnits.ContainsByPredicate(
            [&Caster, &Candidate, MinimumRuntimeSeparation](const ANSBoardUnit* Unit)
            {
                return Unit && Unit != &Caster && Unit->IsUnitAlive() &&
                    FVector2D::Distance(Candidate, FVector2D(
                        Unit->GetVisualColumn(), Unit->GetVisualRow())) <
                        MinimumRuntimeSeparation;
            });
        if (bRuntimeOccupied) continue;

        Caster.ApplySelfPropelledMovement(Direction, CandidateDistance,
            FMath::Max(0.05f, Duration));
        return true;
    }
    return false;
}

class FNSPowerfulFamilySpecialStrategy final
    : public INSGameplayV2SpecialAbilityStrategy
{
public:
    explicit FNSPowerfulFamilySpecialStrategy(const FName InSpecialId)
        : SpecialId(InSpecialId) {}

    virtual bool CanExecute(
        const FNSGameplayV2SpecialExecutionRequest& Request) const override
    {
        const ANSBoardUnit* Caster = Request.Caster;
        return Caster && Request.Definition && Request.Definition->IsValid() &&
            Caster->IsUnitAlive() && Caster->IsInCombat() &&
            (!Caster->GetStatusEffectComponent() ||
                !Caster->GetStatusEffectComponent()->IsStunned());
    }

    virtual ANSBoardUnit* SelectTarget(
        const FNSGameplayV2SpecialExecutionRequest& Request) const override
    {
        if (!Request.Caster || !Request.Definition) return nullptr;
        return NSGameplayV2TargetSelector::Select(*Request.Caster,
            Request.Definition->TargetPolicy, Request.Definition->Range);
    }

    virtual float Execute(const FNSGameplayV2SpecialExecutionRequest& Request,
        ANSBoardUnit& Target) const override
    {
        ANSBoardUnit* Caster = Request.Caster;
        const FNSPrototypeSpecialDefinition* Definition = Request.Definition;
        if (!Caster || !Definition) return 0.0f;

        if (SpecialId == TEXT("family_presas_do_chefe"))
        {
            const float RemovedShield = Target.RemoveCurrentShield();
            const float Damage = Caster->DealGameplayV2SpecialDamage(&Target,
                Request.ScaledValue, Definition->bCanCritical,
                Definition->GetParameter(TEXT("defense_ignore_fraction")));
            return Damage + RemovedShield;
        }
        if (SpecialId == TEXT("family_ordem_do_chefe"))
        {
            FNSGameplayV2StatModifier Strength;
            Strength.AttackMultiplier = Definition->GetParameter(
                TEXT("attack_multiplier"), 1.0f);
            Strength.AttackSpeedMultiplier = Definition->GetParameter(
                TEXT("attack_speed_multiplier"), 1.0f);
            const float Duration = Definition->GetParameter(TEXT("duration"), 4.0f);
            const FName SourceId = MakeSourceId(*Definition, *Caster);
            const bool bStrengthened = Target.SetGameplayV2TimedStatModifier(
                SourceId, Strength, Duration);
            FNSGameplayV2ManaGenerationModifier ManaModifier;
            const float ManaScalar = Definition->GetParameter(
                TEXT("mana_generation_multiplier"), 1.0f);
            ManaModifier.ManaOnAttackMultiplier = ManaScalar;
            ManaModifier.ManaOnHitTakenMultiplier = ManaScalar;
            ManaModifier.PassiveManaRegenMultiplier = ManaScalar;
            ManaModifier.Duration = Duration;
            const bool bManaAccelerated = Target.GetManaComponent() &&
                Target.GetManaComponent()->SetManaGenerationModifier(SourceId,
                    ManaModifier);
            return bStrengthened || bManaAccelerated ? 1.0f : 0.0f;
        }
        if (SpecialId == TEXT("family_extorsao"))
        {
            const float Damage = Caster->DealGameplayV2SpecialDamage(&Target,
                Request.ScaledValue, Definition->bCanCritical);
            const FName EffectId = Definition->StatusEffectIds.IsEmpty()
                ? FName(TEXT("marked")) : Definition->StatusEffectIds[0];
            const bool bMarked = Target.IsUnitAlive() &&
                ApplyConfiguredStatus(Target, EffectId, *Caster);
            bool bTransferred = false;
            if (ANSBoardGameMode* GameMode = Caster->GetWorld()
                ? Cast<ANSBoardGameMode>(Caster->GetWorld()->GetAuthGameMode()) : nullptr)
            {
                FString Reason;
                bTransferred = GameMode->TryTransferGameplayGold(
                    Target.GetOwnerPlayerIndex(), Caster->GetOwnerPlayerIndex(),
                    FMath::Max(1, FMath::RoundToInt(Definition->GetParameter(
                        TEXT("gold_transfer"), 1.0f))), Reason);
            }
            return Damage + (bMarked ? 1.0f : 0.0f) + (bTransferred ? 1.0f : 0.0f);
        }
        if (SpecialId == TEXT("family_lavagem_estrategica"))
        {
            ANSBoardGameMode* GameMode = Caster->GetWorld()
                ? Cast<ANSBoardGameMode>(Caster->GetWorld()->GetAuthGameMode()) : nullptr;
            UNSGameplayV2CoordinatorComponent* Coordinator = GameMode
                ? GameMode->GetGameplayV2Coordinator() : nullptr;
            const bool bApplied = Coordinator &&
                Coordinator->ApplyTemporaryFortuneGoldBonus(
                    Caster->GetOwnerPlayerIndex(), MakeSourceId(*Definition, *Caster),
                    FMath::Max(0, FMath::RoundToInt(Definition->GetParameter(
                        TEXT("temporary_fortune_gold_bonus")))),
                    Definition->GetParameter(TEXT("duration"), 5.0f));
            return bApplied ? 1.0f : 0.0f;
        }
        if (SpecialId == TEXT("family_protecao_particular"))
        {
            const FName ShieldId = Definition->StatusEffectIds.IsEmpty()
                ? FName(TEXT("shield")) : Definition->StatusEffectIds[0];
            const float Duration = Definition->GetParameter(TEXT("duration"), 4.0f);
            bool bApplied = ApplyConfiguredStatus(*Caster, ShieldId, *Caster,
                FMath::Max(0.0f, Request.ScaledValue), Duration);
            TArray<ANSBoardUnit*> Enemies;
            if (UNSCombatCoordinatorComponent* Combat = Caster->GetCombatCoordinator())
                Combat->GetEnemies(Caster->GetUnitTeam(), Enemies);
            const float Radius = Definition->GetParameter(TEXT("taunt_radius"), 3.0f);
            const FVector2D Center(Caster->GetVisualColumn(), Caster->GetVisualRow());
            for (ANSBoardUnit* Enemy : Enemies)
            {
                if (!Enemy || !Enemy->IsUnitAlive() ||
                    FVector2D::Distance(Center, FVector2D(Enemy->GetVisualColumn(),
                        Enemy->GetVisualRow())) > Radius) continue;
                bApplied |= ApplyConfiguredStatus(*Enemy, TEXT("taunt"), *Caster,
                    -1.0f, Duration);
            }
            return bApplied ? 1.0f : 0.0f;
        }
        if (SpecialId == TEXT("family_marcado_para_morrer"))
        {
            MoveToward(*Caster, Target, Definition->GetParameter(
                TEXT("jump_distance"), 2.0f), Definition->GetParameter(
                TEXT("jump_stop_distance"), 0.8f), Definition->GetParameter(
                TEXT("movement_duration"), 0.18f));
            const float Multiplier = IsMarked(Target) ? Definition->GetParameter(
                TEXT("marked_damage_multiplier"), 1.0f) : 1.0f;
            return Caster->DealGameplayV2SpecialDamage(&Target,
                Request.ScaledValue * Multiplier, Definition->bCanCritical);
        }
        if (SpecialId == TEXT("family_tiro_ao_alvo"))
        {
            const int32 HitCount = FMath::Max(1, FMath::RoundToInt(
                Definition->GetParameter(TEXT("hit_count"), 3.0f)));
            float TotalDamage = 0.0f;
            for (int32 Hit = 0; Hit < HitCount; ++Hit)
                TotalDamage += Caster->DealGameplayV2SpecialDamage(&Target,
                    Request.ScaledValue, Definition->bCanCritical);
            return TotalDamage;
        }
        if (SpecialId == TEXT("family_eliminacao_total"))
        {
            const int32 HitCount = FMath::Max(1, FMath::RoundToInt(
                Definition->GetParameter(TEXT("hit_count"), 5.0f)));
            const float Multiplier = IsMarked(Target) ? Definition->GetParameter(
                TEXT("marked_damage_multiplier"), 1.0f) : 1.0f;
            float TotalDamage = 0.0f;
            for (int32 Hit = 0; Hit < HitCount; ++Hit)
                TotalDamage += Caster->DealGameplayV2SpecialDamage(&Target,
                    Request.ScaledValue * Multiplier, Definition->bCanCritical);
            return TotalDamage;
        }
        if (SpecialId == TEXT("family_brutamonte_da_rua"))
        {
            MoveToward(*Caster, Target, Definition->GetParameter(
                TEXT("charge_distance"), 2.0f), Definition->GetParameter(
                TEXT("charge_stop_distance"), 0.8f), Definition->GetParameter(
                TEXT("movement_duration"), 0.20f));
            float Applied = Caster->DealGameplayV2SpecialDamage(&Target,
                Request.ScaledValue, Definition->bCanCritical);
            TArray<ANSBoardUnit*> Enemies;
            if (UNSCombatCoordinatorComponent* Combat = Caster->GetCombatCoordinator())
                Combat->GetEnemies(Caster->GetUnitTeam(), Enemies);
            const FVector2D Impact(Target.GetVisualColumn(), Target.GetVisualRow());
            const float Radius = Definition->GetParameter(TEXT("impact_radius"), 1.25f);
            const float PushDistance = Definition->GetParameter(TEXT("push_distance"), 1.0f);
            const FName MarkId = Definition->StatusEffectIds.IsEmpty()
                ? FName(TEXT("marked")) : Definition->StatusEffectIds[0];
            for (ANSBoardUnit* Enemy : Enemies)
            {
                if (!Enemy || !Enemy->IsUnitAlive() || FVector2D::Distance(Impact,
                    FVector2D(Enemy->GetVisualColumn(), Enemy->GetVisualRow())) > Radius)
                    continue;
                const bool bMarked = ApplyConfiguredStatus(*Enemy, MarkId, *Caster);
                const FVector2D Direction = (FVector2D(Enemy->GetVisualColumn(),
                    Enemy->GetVisualRow()) - FVector2D(Caster->GetVisualColumn(),
                    Caster->GetVisualRow())).GetSafeNormal();
                Enemy->TryApplyHostileDisplacement(Caster, Direction,
                    PushDistance, 0.20f);
                Applied += bMarked ? 1.0f : 0.0f;
            }
            return Applied;
        }
        if (SpecialId == TEXT("family_jurado_de_morte"))
        {
            const FName MarkId = Definition->StatusEffectIds.IsEmpty()
                ? FName(TEXT("marked")) : Definition->StatusEffectIds[0];
            return ApplyConfiguredStatus(Target, MarkId, *Caster, -1.0f,
                Definition->GetParameter(TEXT("duration"), 4.0f)) ? 1.0f : 0.0f;
        }
        return 0.0f;
    }

private:
    FName SpecialId;
};
}

bool NSPowerfulFamilySpecialStrategies::IsRegistered(const FName SpecialId)
{
    return RegisteredIds().Contains(SpecialId);
}

TSharedPtr<INSGameplayV2SpecialAbilityStrategy>
NSPowerfulFamilySpecialStrategies::Make(
    const FNSPrototypeSpecialDefinition& Definition)
{
    if (!IsRegistered(Definition.SpecialId)) return nullptr;
    return TSharedPtr<INSGameplayV2SpecialAbilityStrategy>(
        MakeShared<FNSPowerfulFamilySpecialStrategy>(Definition.SpecialId));
}
