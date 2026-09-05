#include "GameplayV2/RoundTable/NSRoundTableSpecialStrategies.h"

#include "Board/NSBoardGameMode.h"
#include "Combat/NSCombatCoordinatorComponent.h"
#include "Combat/NSStatusEffectComponent.h"
#include "Engine/World.h"
#include "GameplayV2/NSGameplayV2TargetSelector.h"
#include "GameplayV2/NSManaComponent.h"
#include "GameplayV2/NSSpecialAbilityStrategy.h"
#include "Match/NSMatchRandomComponent.h"
#include "Units/NSBoardUnit.h"
#include "Visual/NSVisualEffectSubsystem.h"

namespace
{
const TSet<FName>& RegisteredIds()
{
    static const TSet<FName> Ids = {
        TEXT("round_table_por_camelot"),
        TEXT("round_table_lamina_veloz"),
        TEXT("round_table_confusao_magica"),
        TEXT("round_table_protecao_das_aguas"),
        TEXT("round_table_lanca_do_rei"),
        TEXT("round_table_escudo_do_rei"),
        TEXT("round_table_caca_ao_coelho"),
        TEXT("round_table_disparo_venenoso"),
        TEXT("round_table_velocidade_letal"),
        TEXT("round_table_invisibilidade")
    };
    return Ids;
}

FName MakeSourceId(const FNSPrototypeSpecialDefinition& Definition,
    const ANSBoardUnit& Caster)
{
    return FName(*FString::Printf(TEXT("%s_%s"), *Definition.SpecialId.ToString(),
        *Caster.GetSourceCardInstanceId().ToString(EGuidFormats::Digits)));
}

FString StableUnitKey(const ANSBoardUnit& Unit)
{
    // Match-created card GUIDs are intentionally not part of deterministic
    // ordering: fresh matches may assign different GUIDs for the same board
    // state. Board ownership/placement and data identity are reproducible.
    return FString::Printf(TEXT("%02d_%02d_%02d_%02d_%02d_%02d_%02d_%s"),
        Unit.GetOwnerPlayerIndex(), static_cast<int32>(Unit.GetUnitTeam()),
        Unit.GetGridRow(), Unit.GetGridColumn(), Unit.GetFormationIndex(),
        static_cast<int32>(Unit.GetUnitKind()), Unit.GetVariant(),
        *Unit.GetCardId().ToString());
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

void EmitEffect(ANSBoardUnit& Caster, const FName EffectId,
    const ENSVisualEffectType Type, const FVector2D& End,
    const float Delay = 0.0f, const float Intensity = 1.0f)
{
    if (UNSVisualEffectSubsystem* Effects = Caster.GetWorld()
        ? Caster.GetWorld()->GetSubsystem<UNSVisualEffectSubsystem>() : nullptr)
    {
        Effects->EmitNamed(EffectId, Type,
            FVector2D(Caster.GetVisualColumn(), Caster.GetVisualRow()), End,
            0.46f, 0.0f, Intensity, false, Delay);
    }
}

TArray<ANSBoardUnit*> GetStableEnemies(ANSBoardUnit& Caster)
{
    TArray<ANSBoardUnit*> Enemies;
    if (UNSCombatCoordinatorComponent* Combat = Caster.GetCombatCoordinator())
        Combat->GetEnemies(Caster.GetUnitTeam(), Enemies);
    Enemies.RemoveAll([](const ANSBoardUnit* Unit)
    {
        return !Unit || !Unit->IsUnitAlive() || !Unit->IsTargetableByEnemy();
    });
    Enemies.Sort([](const ANSBoardUnit& A, const ANSBoardUnit& B)
    {
        return StableUnitKey(A) < StableUnitKey(B);
    });
    return Enemies;
}

class FNSRoundTableSpecialStrategy final
    : public INSGameplayV2SpecialAbilityStrategy
{
public:
    explicit FNSRoundTableSpecialStrategy(const FName InSpecialId)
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

        if (SpecialId == TEXT("round_table_por_camelot"))
        {
            const FVector2D Start(Caster->GetVisualColumn(), Caster->GetVisualRow());
            const FVector2D Primary(Target.GetVisualColumn(), Target.GetVisualRow());
            FVector2D Direction = (Primary - Start).GetSafeNormal();
            if (Direction.IsNearlyZero()) Direction = FVector2D(1.0f, 0.0f);
            const float Range = Definition->GetParameter(TEXT("line_range"),
                Definition->Range);
            const float HalfWidth = Definition->GetParameter(
                TEXT("line_half_width"), 0.55f);

            TArray<ANSBoardUnit*> LineTargets;
            for (ANSBoardUnit* Enemy : GetStableEnemies(*Caster))
            {
                const FVector2D Offset(Enemy->GetVisualColumn() - Start.X,
                    Enemy->GetVisualRow() - Start.Y);
                const float Forward = FVector2D::DotProduct(Offset, Direction);
                const float Perpendicular = FMath::Abs(
                    Offset.X * Direction.Y - Offset.Y * Direction.X);
                if (Forward >= -KINDA_SMALL_NUMBER && Forward <= Range &&
                    Perpendicular <= HalfWidth)
                {
                    LineTargets.AddUnique(Enemy);
                }
            }
            if (LineTargets.IsEmpty()) return 0.0f;
            LineTargets.Sort([&](const ANSBoardUnit& A, const ANSBoardUnit& B)
            {
                const float AForward = FVector2D::DotProduct(FVector2D(
                    A.GetVisualColumn() - Start.X, A.GetVisualRow() - Start.Y), Direction);
                const float BForward = FVector2D::DotProduct(FVector2D(
                    B.GetVisualColumn() - Start.X, B.GetVisualRow() - Start.Y), Direction);
                return !FMath::IsNearlyEqual(AForward, BForward)
                    ? AForward < BForward : StableUnitKey(A) < StableUnitKey(B);
            });

            const float PerAdditionalTarget = Definition->GetParameter(
                TEXT("damage_per_additional_target"), 0.15f);
            const float HitDamage = Request.ScaledValue * (1.0f +
                PerAdditionalTarget * static_cast<float>(LineTargets.Num() - 1));
            float Applied = 0.0f;
            for (ANSBoardUnit* Enemy : LineTargets)
                Applied += Caster->DealGameplayV2SpecialDamage(Enemy, HitDamage,
                    Definition->bCanCritical);
            EmitEffect(*Caster, Definition->SpecialId, ENSVisualEffectType::PillarWave,
                Start + Direction * Range, 0.0f,
                FMath::Max(1.0f, static_cast<float>(LineTargets.Num())));
            return Applied;
        }

        if (SpecialId == TEXT("round_table_lamina_veloz"))
        {
            const int32 HitCount = FMath::Max(1, FMath::RoundToInt(
                Definition->GetParameter(TEXT("hit_count"), 4.0f)));
            float Applied = 0.0f;
            for (int32 Hit = 0; Hit < HitCount && Target.IsUnitAlive(); ++Hit)
            {
                Applied += Caster->DealGameplayV2SpecialDamage(&Target,
                    Request.ScaledValue, Definition->bCanCritical);
                EmitEffect(*Caster, Definition->SpecialId,
                    ENSVisualEffectType::MeleeSlash,
                    FVector2D(Target.GetVisualColumn(), Target.GetVisualRow()),
                    static_cast<float>(Hit) * 0.07f);
            }
            const FName BleedId = Definition->StatusEffectIds.IsEmpty()
                ? FName(TEXT("bleed")) : Definition->StatusEffectIds[0];
            const bool bBled = Target.IsUnitAlive() && ApplyConfiguredStatus(Target,
                BleedId, *Caster, Definition->GetParameter(TEXT("bleed_damage"), -1.0f),
                Definition->GetParameter(TEXT("bleed_duration"), -1.0f));
            return Applied + (bBled ? 1.0f : 0.0f);
        }

        if (SpecialId == TEXT("round_table_confusao_magica"))
        {
            const FName BlindId = Definition->StatusEffectIds.IsEmpty()
                ? FName(TEXT("blind")) : Definition->StatusEffectIds[0];
            const FVector2D BlindCenter(Target.GetVisualColumn(), Target.GetVisualRow());
            const float BlindRadius = Definition->GetParameter(
                TEXT("blind_radius"), 0.0f);
            bool bApplied = false;
            for (ANSBoardUnit* Enemy : GetStableEnemies(*Caster))
            {
                if (!Enemy || (BlindRadius > 0.0f && FVector2D::Distance(
                    BlindCenter, FVector2D(Enemy->GetVisualColumn(),
                        Enemy->GetVisualRow())) > BlindRadius)) continue;
                bApplied |= ApplyConfiguredStatus(*Enemy, BlindId, *Caster,
                    Definition->GetParameter(TEXT("blind_miss_chance"), -1.0f),
                    Definition->GetParameter(TEXT("blind_duration"), -1.0f));
            }

            const float Duration = Definition->GetParameter(TEXT("duration"), 5.0f);
            const float Scalar = Definition->GetParameter(
                TEXT("mana_generation_multiplier"), 1.0f);
            FNSGameplayV2ManaGenerationModifier ManaModifier;
            ManaModifier.ManaOnAttackMultiplier = Scalar;
            ManaModifier.ManaOnHitTakenMultiplier = Scalar;
            ManaModifier.PassiveManaRegenMultiplier = Scalar;
            ManaModifier.Duration = Duration;
            TArray<ANSBoardUnit*> Allies;
            if (UNSCombatCoordinatorComponent* Combat = Caster->GetCombatCoordinator())
                Combat->GetAllies(Caster, Allies);
            const FName SourceId = MakeSourceId(*Definition, *Caster);
            for (ANSBoardUnit* Ally : Allies)
            {
                if (Ally && Ally->IsUnitAlive() && Ally->GetManaComponent())
                    bApplied |= Ally->GetManaComponent()->SetManaGenerationModifier(
                        SourceId, ManaModifier);
            }
            EmitEffect(*Caster, Definition->SpecialId, ENSVisualEffectType::Lightning,
                FVector2D(Target.GetVisualColumn(), Target.GetVisualRow()));
            return bApplied ? 1.0f : 0.0f;
        }

        if (SpecialId == TEXT("round_table_protecao_das_aguas"))
        {
            TArray<ANSBoardUnit*> Allies;
            if (UNSCombatCoordinatorComponent* Combat = Caster->GetCombatCoordinator())
                Combat->GetAllies(Caster, Allies);
            const FName ShieldId = Definition->StatusEffectIds.IsEmpty()
                ? FName(TEXT("shield")) : Definition->StatusEffectIds[0];
            const float ShieldAmount = Definition->GetParameter(
                TEXT("shield_amount"), 80.0f);
            const float Duration = Definition->GetParameter(TEXT("duration"), 5.0f);
            const float Radius = Definition->GetParameter(TEXT("effect_radius"),
                Definition->Range);
            float Applied = 0.0f;
            const FVector2D Center(Caster->GetVisualColumn(), Caster->GetVisualRow());
            for (ANSBoardUnit* Ally : Allies)
            {
                if (!Ally || !Ally->IsUnitAlive() ||
                    (Radius > 0.0f && FVector2D::Distance(Center,
                        FVector2D(Ally->GetVisualColumn(), Ally->GetVisualRow())) >
                        Radius)) continue;
                const float Before = Ally->GetHealth();
                Ally->HealUnit(Request.ScaledValue, Caster);
                Applied += FMath::Max(0.0f, Ally->GetHealth() - Before);
                if (ApplyConfiguredStatus(*Ally, ShieldId, *Caster, ShieldAmount,
                    Duration)) Applied += 1.0f;
            }
            EmitEffect(*Caster, Definition->SpecialId, ENSVisualEffectType::Heal,
                FVector2D(Target.GetVisualColumn(), Target.GetVisualRow()));
            return Applied;
        }

        if (SpecialId == TEXT("round_table_lanca_do_rei"))
        {
            const FName MoveSlowId = Definition->StatusEffectIds.IsValidIndex(0)
                ? Definition->StatusEffectIds[0] : FName(TEXT("slow"));
            const FName AttackSlowId = Definition->StatusEffectIds.IsValidIndex(1)
                ? Definition->StatusEffectIds[1] : FName(TEXT("attack_speed_slow"));
            const float Duration = Definition->GetParameter(TEXT("duration"), 4.0f);
            const float Damage = Caster->DealGameplayV2SpecialDamage(&Target,
                Request.ScaledValue, Definition->bCanCritical);
            const bool bMoveSlowed = ApplyConfiguredStatus(Target, MoveSlowId, *Caster,
                Definition->GetParameter(TEXT("movement_slow"), -1.0f), Duration);
            const bool bAttackSlowed = ApplyConfiguredStatus(Target, AttackSlowId,
                *Caster, Definition->GetParameter(TEXT("attack_speed_slow"), -1.0f),
                Duration);
            EmitEffect(*Caster, Definition->SpecialId, ENSVisualEffectType::Arrow,
                FVector2D(Target.GetVisualColumn(), Target.GetVisualRow()));
            return Damage + (bMoveSlowed ? 1.0f : 0.0f) +
                (bAttackSlowed ? 1.0f : 0.0f);
        }

        if (SpecialId == TEXT("round_table_escudo_do_rei"))
        {
            TArray<ANSBoardUnit*> Enemies = GetStableEnemies(*Caster);
            const FName TauntId = Definition->StatusEffectIds.IsEmpty()
                ? FName(TEXT("taunt")) : Definition->StatusEffectIds[0];
            const float Radius = Definition->GetParameter(TEXT("taunt_radius"), 3.0f);
            const float Duration = Definition->GetParameter(TEXT("duration"), 3.0f);
            const FVector2D Center(Caster->GetVisualColumn(), Caster->GetVisualRow());
            int32 Applied = 0;
            for (ANSBoardUnit* Enemy : Enemies)
            {
                if (FVector2D::Distance(Center, FVector2D(Enemy->GetVisualColumn(),
                    Enemy->GetVisualRow())) <= Radius && ApplyConfiguredStatus(
                        *Enemy, TauntId, *Caster, -1.0f, Duration))
                {
                    ++Applied;
                }
            }
            if (Applied > 0)
                EmitEffect(*Caster, Definition->SpecialId, ENSVisualEffectType::Area,
                    Center, 0.0f, static_cast<float>(Applied));
            return static_cast<float>(Applied); // Taunt only: deliberately no damage.
        }

        if (SpecialId == TEXT("round_table_caca_ao_coelho"))
        {
            const int32 ArrowCount = FMath::Max(1, FMath::RoundToInt(
                Definition->GetParameter(TEXT("arrow_count"), 3.0f)));
            float Applied = 0.0f;
            for (int32 Arrow = 0; Arrow < ArrowCount && Target.IsUnitAlive(); ++Arrow)
            {
                Applied += Caster->DealGameplayV2SpecialDamage(&Target,
                    Request.ScaledValue, Definition->bCanCritical);
                EmitEffect(*Caster, Definition->SpecialId, ENSVisualEffectType::Arrow,
                    FVector2D(Target.GetVisualColumn(), Target.GetVisualRow()),
                    static_cast<float>(Arrow) * 0.09f);
            }
            const FName BleedId = Definition->StatusEffectIds.IsEmpty()
                ? FName(TEXT("bleed")) : Definition->StatusEffectIds[0];
            const bool bBled = Target.IsUnitAlive() && ApplyConfiguredStatus(Target,
                BleedId, *Caster, Definition->GetParameter(TEXT("bleed_damage"), -1.0f),
                Definition->GetParameter(TEXT("bleed_duration"), -1.0f));
            return Applied + (bBled ? 1.0f : 0.0f);
        }

        if (SpecialId == TEXT("round_table_disparo_venenoso"))
        {
            TArray<ANSBoardUnit*> Candidates = GetStableEnemies(*Caster);
            const FVector2D Center(Caster->GetVisualColumn(), Caster->GetVisualRow());
            Candidates.RemoveAll([&](const ANSBoardUnit* Enemy)
            {
                return !Enemy || !Enemy->IsTargetableByEnemy() ||
                    (Definition->Range > 0.0f && FVector2D::Distance(Center,
                        FVector2D(Enemy->GetVisualColumn(), Enemy->GetVisualRow())) >
                        Definition->Range);
            });
            ANSBoardGameMode* GameMode = Caster->GetWorld()
                ? Cast<ANSBoardGameMode>(Caster->GetWorld()->GetAuthGameMode()) : nullptr;
            UNSMatchRandomComponent* MatchRandom = GameMode
                ? GameMode->GetMatchRandom() : nullptr;
            if (Candidates.IsEmpty() || !MatchRandom) return 0.0f;

            // Scope the stateful project RNG with reproducible gameplay state,
            // never with the random GUID assigned to a fresh card instance.
            const FString DomainString = FString::Printf(
                TEXT("round_table_pellinore_p%d_%s_r%d_c%d_f%d"),
                Caster->GetOwnerPlayerIndex(), *Caster->GetCardId().ToString(),
                Caster->GetGridRow(), Caster->GetGridColumn(),
                Caster->GetFormationIndex());
            const FName Domain(*DomainString);
            const int32 ProjectileCount = FMath::Max(1, FMath::RoundToInt(
                Definition->GetParameter(TEXT("projectile_count"), 5.0f)));
            const FName PoisonId = Definition->StatusEffectIds.IsEmpty()
                ? FName(TEXT("poison")) : Definition->StatusEffectIds[0];
            float Applied = 0.0f;
            for (int32 Projectile = 0; Projectile < ProjectileCount &&
                !Candidates.IsEmpty(); ++Projectile)
            {
                const int32 Index = MatchRandom->RandRange(Domain, 0,
                    Candidates.Num() - 1);
                ANSBoardUnit* Victim = Candidates[Index];
                Applied += Caster->DealGameplayV2SpecialDamage(Victim,
                    Request.ScaledValue, Definition->bCanCritical);
                if (Victim->IsUnitAlive() && ApplyConfiguredStatus(*Victim,
                    PoisonId, *Caster,
                    Definition->GetParameter(TEXT("poison_damage"), -1.0f),
                    Definition->GetParameter(TEXT("poison_duration"), -1.0f)))
                {
                    Applied += 1.0f;
                }
                EmitEffect(*Caster, Definition->SpecialId, ENSVisualEffectType::Arrow,
                    FVector2D(Victim->GetVisualColumn(), Victim->GetVisualRow()),
                    static_cast<float>(Projectile) * 0.08f);
                Candidates.RemoveAll([](const ANSBoardUnit* Enemy)
                {
                    return !Enemy || !Enemy->IsUnitAlive() ||
                        !Enemy->IsTargetableByEnemy();
                });
            }
            return Applied;
        }

        if (SpecialId == TEXT("round_table_velocidade_letal"))
        {
            FNSGameplayV2StatModifier Modifier;
            Modifier.AttackSpeedMultiplier = Definition->GetParameter(
                TEXT("attack_speed_multiplier"), 1.0f);
            Modifier.CriticalChanceBonus = Definition->GetParameter(
                TEXT("critical_chance_bonus"), 0.0f);
            const bool bApplied = Caster->SetGameplayV2TimedStatModifier(
                MakeSourceId(*Definition, *Caster), Modifier,
                Definition->GetParameter(TEXT("duration"), 4.0f));
            if (bApplied)
                EmitEffect(*Caster, Definition->SpecialId, ENSVisualEffectType::Buff,
                    FVector2D(Caster->GetVisualColumn(), Caster->GetVisualRow()));
            return bApplied ? 1.0f : 0.0f;
        }

        if (SpecialId == TEXT("round_table_invisibilidade"))
        {
            const FName InvisibilityId = Definition->StatusEffectIds.IsEmpty()
                ? FName(TEXT("invisibility")) : Definition->StatusEffectIds[0];
            return ApplyConfiguredStatus(*Caster, InvisibilityId, *Caster, -1.0f,
                Definition->GetParameter(TEXT("duration"), 3.0f)) ? 1.0f : 0.0f;
        }

        return 0.0f;
    }

private:
    FName SpecialId;
};
}

bool NSRoundTableSpecialStrategies::IsRegistered(const FName SpecialId)
{
    return RegisteredIds().Contains(SpecialId);
}

TSharedPtr<INSGameplayV2SpecialAbilityStrategy>
NSRoundTableSpecialStrategies::Make(
    const FNSPrototypeSpecialDefinition& Definition)
{
    if (!IsRegistered(Definition.SpecialId)) return nullptr;
    return TSharedPtr<INSGameplayV2SpecialAbilityStrategy>(
        MakeShared<FNSRoundTableSpecialStrategy>(Definition.SpecialId));
}
