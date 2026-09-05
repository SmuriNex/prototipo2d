#include "GameplayV2/Pharaoh/NSPharaohSpecialStrategies.h"

#include "Combat/NSCombatCoordinatorComponent.h"
#include "Combat/NSStatusEffectComponent.h"
#include "Engine/World.h"
#include "GameplayV2/NSSpecialAbilityStrategy.h"
#include "Units/NSBoardUnit.h"
#include "Visual/NSVisualEffectSubsystem.h"

namespace
{
const TSet<FName>& RegisteredIds()
{
    static const TSet<FName> Ids = {
        TEXT("pharaoh_escamas_serrote"),
        TEXT("pharaoh_figura_em_oito"),
        TEXT("pharaoh_garras_de_bastet"),
        TEXT("pharaoh_executor"),
        TEXT("pharaoh_maldicao_de_heka"),
        TEXT("pharaoh_rito_do_embalsamamento"),
        TEXT("pharaoh_flecha_solar"),
        TEXT("pharaoh_lanca_do_julgamento"),
        TEXT("pharaoh_absorcao"),
        TEXT("pharaoh_provocacao_do_guardiao")
    };
    return Ids;
}

FVector2D PositionOf(const ANSBoardUnit& Unit)
{
    return FVector2D(Unit.GetVisualColumn(), Unit.GetVisualRow());
}

FString StableUnitKey(const ANSBoardUnit& Unit)
{
    return FString::Printf(TEXT("%02d_%02d_%02d_%02d_%02d_%02d_%s_%s"),
        Unit.GetOwnerPlayerIndex(), static_cast<int32>(Unit.GetUnitTeam()),
        Unit.GetGridRow(), Unit.GetGridColumn(), Unit.GetFormationIndex(),
        Unit.GetVariant(), *Unit.GetCardId().ToString(),
        *Unit.GetSourceCardInstanceId().ToString(EGuidFormats::Digits));
}

bool StableLess(const ANSBoardUnit& A, const ANSBoardUnit& B)
{
    return StableUnitKey(A) < StableUnitKey(B);
}

FName MakeSourceId(const FNSPrototypeSpecialDefinition& Definition,
    const ANSBoardUnit& Caster)
{
    return FName(*FString::Printf(TEXT("%s_%s"),
        *Definition.SpecialId.ToString(),
        *Caster.GetSourceCardInstanceId().ToString(EGuidFormats::Digits)));
}

bool ApplyConfiguredStatus(ANSBoardUnit& Target, const FName EffectId,
    ANSBoardUnit& Caster, const float MagnitudeOverride = -1.0f,
    const float DurationOverride = -1.0f)
{
    UNSStatusEffectComponent* Status = Target.GetStatusEffectComponent();
    return Status && !EffectId.IsNone() &&
        Status->ApplyStatusByIdWithOverrides(EffectId, &Caster,
            Caster.GetSourceCardInstanceId(), MagnitudeOverride,
            DurationOverride);
}

void EmitEffect(ANSBoardUnit& Caster, const FName EffectId,
    const ENSVisualEffectType Type, const FVector2D End,
    const float Delay = 0.0f, const float Magnitude = 1.0f)
{
    if (UNSVisualEffectSubsystem* Effects = Caster.GetWorld()
        ? Caster.GetWorld()->GetSubsystem<UNSVisualEffectSubsystem>() : nullptr)
    {
        Effects->EmitNamed(EffectId, Type, PositionOf(Caster), End, 0.58f,
            Delay, Magnitude);
    }
}

TArray<ANSBoardUnit*> GetEligibleEnemies(ANSBoardUnit& Caster,
    const float Range = 0.0f)
{
    TArray<ANSBoardUnit*> Enemies;
    if (UNSCombatCoordinatorComponent* Combat = Caster.GetCombatCoordinator())
        Combat->GetEnemies(Caster.GetUnitTeam(), Enemies);
    const FVector2D Origin = PositionOf(Caster);
    Enemies.RemoveAll([Origin, Range](const ANSBoardUnit* Unit)
    {
        return !Unit || !Unit->IsUnitAlive() || !Unit->IsTargetableByEnemy() ||
            (Range > KINDA_SMALL_NUMBER &&
                FVector2D::Distance(Origin, PositionOf(*Unit)) >
                    Range + KINDA_SMALL_NUMBER);
    });
    Enemies.Sort([](const ANSBoardUnit& A, const ANSBoardUnit& B)
    {
        return StableLess(A, B);
    });
    return Enemies;
}

ANSBoardUnit* SelectNearest(ANSBoardUnit& Caster,
    TArray<ANSBoardUnit*> Candidates)
{
    if (Candidates.IsEmpty()) return nullptr;
    const FVector2D Origin = PositionOf(Caster);
    Candidates.Sort([Origin](const ANSBoardUnit& A, const ANSBoardUnit& B)
    {
        const float ADistance = FVector2D::DistSquared(Origin, PositionOf(A));
        const float BDistance = FVector2D::DistSquared(Origin, PositionOf(B));
        if (!FMath::IsNearlyEqual(ADistance, BDistance))
            return ADistance < BDistance;
        return StableLess(A, B);
    });
    return Candidates[0];
}

ANSBoardUnit* SelectLowestHealth(TArray<ANSBoardUnit*> Candidates)
{
    if (Candidates.IsEmpty()) return nullptr;
    Candidates.Sort([](const ANSBoardUnit& A, const ANSBoardUnit& B)
    {
        if (!FMath::IsNearlyEqual(A.GetHealth(), B.GetHealth()))
            return A.GetHealth() < B.GetHealth();
        return StableLess(A, B);
    });
    return Candidates[0];
}

ANSBoardUnit* SelectHighestAttackSpeed(TArray<ANSBoardUnit*> Candidates)
{
    if (Candidates.IsEmpty()) return nullptr;
    Candidates.Sort([](const ANSBoardUnit& A, const ANSBoardUnit& B)
    {
        const float ASpeed = A.GetResolvedGameplayV2Attribute(
            ENSGameplayV2Attribute::AttackSpeed);
        const float BSpeed = B.GetResolvedGameplayV2Attribute(
            ENSGameplayV2Attribute::AttackSpeed);
        if (!FMath::IsNearlyEqual(ASpeed, BSpeed)) return ASpeed > BSpeed;
        return StableLess(A, B);
    });
    return Candidates[0];
}

ANSBoardUnit* SelectLowestWoundedAlly(ANSBoardUnit& Caster)
{
    TArray<ANSBoardUnit*> Allies;
    if (UNSCombatCoordinatorComponent* Combat = Caster.GetCombatCoordinator())
        Combat->GetAllies(&Caster, Allies);
    Allies.RemoveAll([](const ANSBoardUnit* Unit)
    {
        return !Unit || !Unit->IsUnitAlive() ||
            !Unit->IsRosterSystemParticipant() ||
            Unit->GetHealth() + KINDA_SMALL_NUMBER >= Unit->GetMaxHealth();
    });
    return SelectLowestHealth(MoveTemp(Allies));
}

FName StatusAt(const FNSPrototypeSpecialDefinition& Definition,
    const int32 Index, const FName Fallback)
{
    return Definition.StatusEffectIds.IsValidIndex(Index)
        ? Definition.StatusEffectIds[Index] : Fallback;
}

class FNSPharaohSpecialStrategy final
    : public INSGameplayV2SpecialAbilityStrategy
{
public:
    explicit FNSPharaohSpecialStrategy(const FName InSpecialId)
        : SpecialId(InSpecialId) {}

    virtual bool CanExecute(
        const FNSGameplayV2SpecialExecutionRequest& Request) const override
    {
        const ANSBoardUnit* Caster = Request.Caster;
        if (!Caster || !Request.Definition || !Request.Definition->IsValid() ||
            !Caster->IsUnitAlive() || !Caster->IsInCombat() ||
            (Caster->GetStatusEffectComponent() &&
                Caster->GetStatusEffectComponent()->IsStunned()))
        {
            return false;
        }
        if (SpecialId == TEXT("pharaoh_figura_em_oito")) return true;
        if (SpecialId == TEXT("pharaoh_provocacao_do_guardiao"))
        {
            const float Radius = Request.Definition->GetParameter(
                TEXT("taunt_radius"), 3.0f);
            return !GetEligibleEnemies(
                *const_cast<ANSBoardUnit*>(Caster), Radius).IsEmpty();
        }
        return !GetEligibleEnemies(*const_cast<ANSBoardUnit*>(Caster),
            Request.Definition->Range).IsEmpty();
    }

    virtual ANSBoardUnit* SelectTarget(
        const FNSGameplayV2SpecialExecutionRequest& Request) const override
    {
        ANSBoardUnit* Caster = Request.Caster;
        const FNSPrototypeSpecialDefinition* Definition = Request.Definition;
        if (!Caster || !Definition) return nullptr;
        if (SpecialId == TEXT("pharaoh_figura_em_oito") ||
            SpecialId == TEXT("pharaoh_provocacao_do_guardiao"))
        {
            return Caster;
        }

        TArray<ANSBoardUnit*> Enemies = GetEligibleEnemies(*Caster,
            Definition->Range);
        if (SpecialId == TEXT("pharaoh_garras_de_bastet"))
            return SelectLowestHealth(MoveTemp(Enemies));
        if (SpecialId == TEXT("pharaoh_maldicao_de_heka"))
            return SelectHighestAttackSpeed(MoveTemp(Enemies));
        return SelectNearest(*Caster, MoveTemp(Enemies));
    }

    virtual float Execute(
        const FNSGameplayV2SpecialExecutionRequest& Request,
        ANSBoardUnit& Target) const override
    {
        ANSBoardUnit* Caster = Request.Caster;
        const FNSPrototypeSpecialDefinition* Definition = Request.Definition;
        if (!Caster || !Definition) return 0.0f;

        if (SpecialId == TEXT("pharaoh_escamas_serrote"))
        {
            const float Damage = Caster->DealGameplayV2SpecialDamage(&Target,
                Request.ScaledValue, Definition->bCanCritical);
            const bool bBled = Target.IsUnitAlive() && ApplyConfiguredStatus(
                Target, StatusAt(*Definition, 0, TEXT("bleed")), *Caster,
                Definition->GetParameter(TEXT("bleed_damage"), -1.0f),
                Definition->GetParameter(TEXT("bleed_duration"), -1.0f));
            EmitEffect(*Caster, SpecialId, ENSVisualEffectType::MeleeSlash,
                PositionOf(Target));
            return Damage + (bBled ? 1.0f : 0.0f);
        }

        if (SpecialId == TEXT("pharaoh_figura_em_oito"))
        {
            FNSGameplayV2StatModifier Modifier;
            Modifier.AttackSpeedMultiplier = Definition->GetParameter(
                TEXT("attack_speed_multiplier"), 1.0f);
            Modifier.MoveSpeedMultiplier = Definition->GetParameter(
                TEXT("move_speed_multiplier"), 1.0f);
            const bool bApplied = Caster->SetGameplayV2TimedStatModifier(
                MakeSourceId(*Definition, *Caster), Modifier,
                Definition->GetParameter(TEXT("duration"), 5.0f));
            if (bApplied)
                EmitEffect(*Caster, SpecialId, ENSVisualEffectType::Buff,
                    PositionOf(*Caster));
            return bApplied ? 1.0f : 0.0f;
        }

        if (SpecialId == TEXT("pharaoh_garras_de_bastet"))
        {
            TArray<ANSBoardUnit*> InitialCandidates =
                GetEligibleEnemies(*Caster, Definition->Range);
            const int32 SafetyLimit = InitialCandidates.Num();
            TSet<const ANSBoardUnit*> Visited;
            ANSBoardUnit* Victim = &Target;
            float Applied = 0.0f;
            int32 LeapIndex = 0;
            while (Victim && LeapIndex < SafetyLimit && Caster->IsUnitAlive() &&
                Caster->IsInCombat() && !Visited.Contains(Victim))
            {
                Visited.Add(Victim);
                const FVector2D VictimPosition = PositionOf(*Victim);
                Caster->ApplyCombatLeapTo(VictimPosition,
                    Definition->GetParameter(TEXT("leap_stop_distance"), 0.75f));
                EmitEffect(*Caster, SpecialId, ENSVisualEffectType::MeleeSlash,
                    VictimPosition, static_cast<float>(LeapIndex) *
                        Definition->GetParameter(
                            TEXT("leap_visual_duration"), 0.16f));
                const bool bWasAlive = Victim->IsUnitAlive();
                Applied += Caster->DealGameplayV2SpecialDamage(Victim,
                    Request.ScaledValue, Definition->bCanCritical);
                ++LeapIndex;
                const bool bKilledByThisHit = bWasAlive && !Victim->IsUnitAlive();
                if (!bKilledByThisHit) break;

                TArray<ANSBoardUnit*> Remaining =
                    GetEligibleEnemies(*Caster, Definition->Range);
                Remaining.RemoveAll([&Visited](const ANSBoardUnit* Unit)
                {
                    return !Unit || Visited.Contains(Unit);
                });
                Victim = SelectLowestHealth(MoveTemp(Remaining));
            }
            return Applied;
        }

        if (SpecialId == TEXT("pharaoh_executor"))
        {
            const float HealthRatio = Target.GetHealth() /
                FMath::Max(1.0f, Target.GetMaxHealth());
            const bool bExecution = HealthRatio <= Definition->GetParameter(
                TEXT("execution_health_ratio"), 0.20f) + KINDA_SMALL_NUMBER;
            const bool bWasAlive = Target.IsUnitAlive();
            const float RawDamage = bExecution
                ? FMath::Max(Request.ScaledValue,
                    Target.GetHealth() + Target.GetShield() + 1.0f)
                : Request.ScaledValue;
            const float Damage = Caster->DealGameplayV2SpecialDamage(&Target,
                RawDamage, bExecution ? false : Definition->bCanCritical,
                bExecution ? 1.0f : 0.0f);
            const bool bExecutedToDeath = bExecution && bWasAlive &&
                !Target.IsUnitAlive();
            const bool bShielded = bExecutedToDeath && ApplyConfiguredStatus(
                *Caster, StatusAt(*Definition, 0, TEXT("shield")), *Caster,
                Definition->GetParameter(TEXT("shield_amount"), -1.0f),
                Definition->GetParameter(TEXT("shield_duration"), -1.0f));
            EmitEffect(*Caster, SpecialId, ENSVisualEffectType::MeleeSlash,
                PositionOf(Target));
            if (bShielded)
                EmitEffect(*Caster, TEXT("pharaoh_executor_shield"),
                    ENSVisualEffectType::Shield, PositionOf(*Caster));
            return Damage + (bShielded ? 1.0f : 0.0f);
        }

        if (SpecialId == TEXT("pharaoh_maldicao_de_heka"))
        {
            const bool bBlinded = ApplyConfiguredStatus(Target,
                StatusAt(*Definition, 0, TEXT("blind")), *Caster,
                Definition->GetParameter(TEXT("blind_miss_chance"), -1.0f),
                Definition->GetParameter(TEXT("blind_duration"), -1.0f));
            if (bBlinded)
                EmitEffect(*Caster, SpecialId, ENSVisualEffectType::Lightning,
                    PositionOf(Target));
            return bBlinded ? 1.0f : 0.0f;
        }

        if (SpecialId == TEXT("pharaoh_rito_do_embalsamamento"))
        {
            const bool bBleed = ApplyConfiguredStatus(Target,
                StatusAt(*Definition, 0, TEXT("bleed")), *Caster,
                Definition->GetParameter(TEXT("bleed_damage"), -1.0f),
                Definition->GetParameter(TEXT("bleed_duration"), -1.0f));
            const bool bPoison = ApplyConfiguredStatus(Target,
                StatusAt(*Definition, 1, TEXT("poison")), *Caster,
                Definition->GetParameter(TEXT("poison_damage"), -1.0f),
                Definition->GetParameter(TEXT("poison_duration"), -1.0f));
            const bool bBurn = ApplyConfiguredStatus(Target,
                StatusAt(*Definition, 2, TEXT("burn")), *Caster,
                Definition->GetParameter(TEXT("burn_damage"), -1.0f),
                Definition->GetParameter(TEXT("burn_duration"), -1.0f));
            const int32 AppliedCount = static_cast<int32>(bBleed) +
                static_cast<int32>(bPoison) + static_cast<int32>(bBurn);
            if (AppliedCount > 0)
                EmitEffect(*Caster, SpecialId, ENSVisualEffectType::Sand,
                    PositionOf(Target), 0.0f,
                    static_cast<float>(AppliedCount));
            return static_cast<float>(AppliedCount);
        }

        if (SpecialId == TEXT("pharaoh_flecha_solar"))
        {
            const float Damage = Caster->DealGameplayV2SpecialDamage(&Target,
                Request.ScaledValue, Definition->bCanCritical);
            const bool bBurned = Target.IsUnitAlive() && ApplyConfiguredStatus(
                Target, StatusAt(*Definition, 0, TEXT("burn")), *Caster,
                Definition->GetParameter(TEXT("burn_damage"), -1.0f),
                Definition->GetParameter(TEXT("burn_duration"), -1.0f));
            EmitEffect(*Caster, SpecialId, ENSVisualEffectType::FireArrow,
                PositionOf(Target));
            return Damage + (bBurned ? 1.0f : 0.0f);
        }

        if (SpecialId == TEXT("pharaoh_lanca_do_julgamento"))
        {
            const float Damage = Caster->DealGameplayV2SpecialDamage(&Target,
                Request.ScaledValue, Definition->bCanCritical);
            if (Damage <= 0.0f) return 0.0f;

            const float Before = Caster->GetHealth();
            Caster->HealUnit(Damage * Definition->GetParameter(
                TEXT("life_steal_ratio"), 0.0f), Caster);
            const float Recovered = FMath::Max(0.0f,
                Caster->GetHealth() - Before);
            bool bRegeneration = false;
            if (Recovered > KINDA_SMALL_NUMBER)
            {
                if (ANSBoardUnit* Ally = SelectLowestWoundedAlly(*Caster))
                {
                    const float Converted = Recovered *
                        Definition->GetParameter(
                            TEXT("regen_conversion_ratio"), 0.0f);
                    const float TickCount = FMath::Max(1.0f,
                        Definition->GetParameter(TEXT("regen_tick_count"), 1.0f));
                    bRegeneration = Converted > KINDA_SMALL_NUMBER &&
                        ApplyConfiguredStatus(*Ally,
                            StatusAt(*Definition, 0, TEXT("regeneration")),
                            *Caster, Converted / TickCount,
                            Definition->GetParameter(
                                TEXT("regen_duration"), -1.0f));
                    if (bRegeneration)
                        EmitEffect(*Caster, TEXT("pharaoh_horus_regeneration"),
                            ENSVisualEffectType::Heal, PositionOf(*Ally));
                }
            }
            EmitEffect(*Caster, SpecialId, ENSVisualEffectType::Arrow,
                PositionOf(Target));
            return Damage + Recovered + (bRegeneration ? 1.0f : 0.0f);
        }

        if (SpecialId == TEXT("pharaoh_absorcao"))
        {
            const float Damage = Caster->DealGameplayV2SpecialDamage(&Target,
                Request.ScaledValue, Definition->bCanCritical);
            if (Damage <= 0.0f) return 0.0f;
            const float Before = Caster->GetHealth();
            Caster->HealUnit(Damage * Definition->GetParameter(
                TEXT("life_steal_ratio"), 0.0f), Caster);
            const float Recovered = FMath::Max(0.0f,
                Caster->GetHealth() - Before);
            const float ShieldAmount = Recovered * Definition->GetParameter(
                TEXT("shield_conversion_ratio"), 0.0f);
            const bool bShielded = ShieldAmount > KINDA_SMALL_NUMBER &&
                ApplyConfiguredStatus(*Caster,
                    StatusAt(*Definition, 0, TEXT("shield")), *Caster,
                    ShieldAmount, Definition->GetParameter(
                        TEXT("shield_duration"), -1.0f));
            EmitEffect(*Caster, SpecialId, ENSVisualEffectType::Shield,
                PositionOf(*Caster));
            return Damage + Recovered + (bShielded ? 1.0f : 0.0f);
        }

        if (SpecialId == TEXT("pharaoh_provocacao_do_guardiao"))
        {
            const FName ShieldId = StatusAt(*Definition, 0, TEXT("shield"));
            const FName TauntId = StatusAt(*Definition, 1, TEXT("taunt"));
            const bool bShielded = ApplyConfiguredStatus(*Caster, ShieldId,
                *Caster, Definition->GetParameter(TEXT("shield_amount"), -1.0f),
                Definition->GetParameter(TEXT("shield_duration"), -1.0f));
            const float Radius = Definition->GetParameter(
                TEXT("taunt_radius"), 3.0f);
            int32 Taunted = 0;
            for (ANSBoardUnit* Enemy : GetEligibleEnemies(*Caster, Radius))
            {
                if (ApplyConfiguredStatus(*Enemy, TauntId, *Caster, -1.0f,
                    Definition->GetParameter(TEXT("taunt_duration"), -1.0f)))
                {
                    ++Taunted;
                }
            }
            if (bShielded || Taunted > 0)
                EmitEffect(*Caster, SpecialId, ENSVisualEffectType::Area,
                    PositionOf(*Caster), 0.0f,
                    static_cast<float>(FMath::Max(1, Taunted)));
            return static_cast<float>(Taunted) + (bShielded ? 1.0f : 0.0f);
        }

        return 0.0f;
    }

private:
    FName SpecialId;
};
}

bool NSPharaohSpecialStrategies::IsRegistered(const FName SpecialId)
{
    return RegisteredIds().Contains(SpecialId);
}

TSharedPtr<INSGameplayV2SpecialAbilityStrategy>
NSPharaohSpecialStrategies::Make(
    const FNSPrototypeSpecialDefinition& Definition)
{
    if (!IsRegistered(Definition.SpecialId)) return nullptr;
    return TSharedPtr<INSGameplayV2SpecialAbilityStrategy>(
        MakeShared<FNSPharaohSpecialStrategy>(Definition.SpecialId));
}
