#include "GameplayV2/Steam/NSSteamSpecialStrategies.h"

#include "Board/NSBoardGrid.h"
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
        TEXT("steam_descarga_multipla"),
        TEXT("steam_liberacao_de_vapor"),
        TEXT("steam_trem_louco"),
        TEXT("steam_tampando_a_visao"),
        TEXT("steam_cura_industrial"),
        TEXT("steam_disparo_de_pressao"),
        TEXT("steam_mini_robos"),
        TEXT("steam_torpedo_a_vapor"),
        TEXT("steam_esmagamento"),
        TEXT("steam_regulando_velocidade")
    };
    return Ids;
}

FVector2D PositionOf(const ANSBoardUnit& Unit)
{
    return FVector2D(Unit.GetVisualColumn(), Unit.GetVisualRow());
}

bool StableLess(const ANSBoardUnit& A, const ANSBoardUnit& B)
{
    if (!FMath::IsNearlyEqual(A.GetVisualColumn(), B.GetVisualColumn()))
        return A.GetVisualColumn() < B.GetVisualColumn();
    if (!FMath::IsNearlyEqual(A.GetVisualRow(), B.GetVisualRow()))
        return A.GetVisualRow() < B.GetVisualRow();
    if (A.GetCardId() != B.GetCardId())
        return A.GetCardId().LexicalLess(B.GetCardId());
    return A.GetSourceCardInstanceId().ToString(EGuidFormats::Digits) <
        B.GetSourceCardInstanceId().ToString(EGuidFormats::Digits);
}

void SortByDistanceFrom(TArray<ANSBoardUnit*>& Units, const FVector2D Origin)
{
    Units.Sort([Origin](const ANSBoardUnit& A, const ANSBoardUnit& B)
    {
        const float ADistance = FVector2D::DistSquared(Origin, PositionOf(A));
        const float BDistance = FVector2D::DistSquared(Origin, PositionOf(B));
        if (!FMath::IsNearlyEqual(ADistance, BDistance))
            return ADistance < BDistance;
        return StableLess(A, B);
    });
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
    const ENSVisualEffectType Type, const FVector2D End, const float Delay = 0.0f,
    const float Magnitude = 1.0f)
{
    if (UNSVisualEffectSubsystem* Effects = Caster.GetWorld()
        ? Caster.GetWorld()->GetSubsystem<UNSVisualEffectSubsystem>() : nullptr)
    {
        Effects->EmitNamed(EffectId, Type, PositionOf(Caster), End, 0.58f,
            Delay, Magnitude);
    }
}

TArray<ANSBoardUnit*> GetValidEnemies(ANSBoardUnit& Caster)
{
    TArray<ANSBoardUnit*> Enemies;
    if (UNSCombatCoordinatorComponent* Combat = Caster.GetCombatCoordinator())
        Combat->GetEnemies(Caster.GetUnitTeam(), Enemies);
    Enemies.RemoveAll([](const ANSBoardUnit* Unit)
    {
        return !Unit || !Unit->IsUnitAlive() || !Unit->IsTargetableByEnemy();
    });
    return Enemies;
}

/**
 * Range applies only to the initial target acquired by the caster. Effects
 * centered on that target (AoE) and Tesla's subsequent hops retain their own
 * structural radius/distance contracts.
 */
TArray<ANSBoardUnit*> GetInitialTargetCandidates(ANSBoardUnit& Caster,
    const FNSPrototypeSpecialDefinition& Definition)
{
    TArray<ANSBoardUnit*> Enemies = GetValidEnemies(Caster);
    if (Definition.Range > KINDA_SMALL_NUMBER)
    {
        const FVector2D Origin = PositionOf(Caster);
        Enemies.RemoveAll([Origin, &Definition](const ANSBoardUnit* Enemy)
        {
            return !Enemy || FVector2D::Distance(Origin, PositionOf(*Enemy)) >
                Definition.Range;
        });
    }
    return Enemies;
}

float DamageArea(ANSBoardUnit& Caster,
    const FNSGameplayV2SpecialExecutionRequest& Request,
    const FVector2D Center, const float Radius, const FName StatusId,
    const float StatusMagnitude = -1.0f, const float StatusDuration = -1.0f)
{
    const FNSPrototypeSpecialDefinition& Definition = *Request.Definition;
    TArray<ANSBoardUnit*> Enemies = GetValidEnemies(Caster);
    Enemies.Sort([](const ANSBoardUnit& A, const ANSBoardUnit& B)
    {
        return StableLess(A, B);
    });
    float Applied = 0.0f;
    for (ANSBoardUnit* Enemy : Enemies)
    {
        if (FVector2D::Distance(Center, PositionOf(*Enemy)) > Radius)
            continue;
        Applied += Caster.DealGameplayV2SpecialDamage(Enemy,
            Request.ScaledValue, Definition.bCanCritical);
        if (Enemy->IsUnitAlive() && !StatusId.IsNone() &&
            ApplyConfiguredStatus(*Enemy, StatusId, Caster, StatusMagnitude,
                StatusDuration))
        {
            Applied += 1.0f;
        }
    }
    return Applied;
}

FGuid MakeSummonId(const ANSBoardUnit& Caster, const uint32 CastOrdinal,
    const uint32 RobotIndex)
{
    const FGuid Owner = Caster.GetSourceCardInstanceId();
    return FGuid(
        Owner.A ^ 0x53544541u,
        Owner.B ^ (0x4D524F42u + CastOrdinal),
        Owner.C ^ (0x4F540000u + RobotIndex),
        Owner.D ^ HashCombine(CastOrdinal, RobotIndex + 1u));
}

TArray<FVector2D> ResolveRobotSpawnPositions(const ANSBoardUnit& Caster,
    UNSCombatCoordinatorComponent& Combat)
{
    constexpr int32 RequiredPositions = 2;
    constexpr float MinimumCasterSeparation = 0.70f;
    constexpr float MinimumRobotSeparation = 0.90f;
    constexpr float OccupiedSeparation = 0.34f;
    const FVector2D Origin = PositionOf(Caster);
    const float RearDirection = Caster.GetUnitTeam() == ENSBoardUnitTeam::Player
        ? -1.0f : 1.0f;
    const TArray<FVector2D> Offsets = {
        FVector2D(RearDirection * 0.82f, -0.65f),
        FVector2D(RearDirection * 0.82f, 0.65f),
        FVector2D(0.0f, -0.95f), FVector2D(0.0f, 0.95f),
        FVector2D(-RearDirection * 0.82f, -0.65f),
        FVector2D(-RearDirection * 0.82f, 0.65f),
        FVector2D(RearDirection * 0.95f, 0.0f),
        FVector2D(-RearDirection * 0.95f, 0.0f)
    };
    TArray<ANSBoardUnit*> Registered;
    Combat.GetUnits(Registered);
    TArray<FVector2D> Result;
    const auto TryAppend = [&](const FVector2D Offset,
        const bool bRespectOccupied) -> bool
    {
        const FVector2D Candidate(
            FMath::Clamp(Origin.X + Offset.X, 0.0f,
                static_cast<float>(NSBoardGrid::TotalColumns - 1)),
            FMath::Clamp(Origin.Y + Offset.Y, 0.0f,
                static_cast<float>(NSBoardGrid::Rows - 1)));
        if (FVector2D::Distance(Candidate, Origin) < MinimumCasterSeparation ||
            Result.ContainsByPredicate([Candidate](const FVector2D Existing)
            {
                return FVector2D::Distance(Candidate, Existing) <
                    MinimumRobotSeparation;
            }))
        {
            return false;
        }
        if (bRespectOccupied && Registered.ContainsByPredicate(
            [&Caster, Candidate](const ANSBoardUnit* Unit)
            {
                return Unit && Unit != &Caster && Unit->IsUnitAlive() &&
                    FVector2D::Distance(Candidate, PositionOf(*Unit)) <
                        OccupiedSeparation;
            }))
        {
            return false;
        }
        Result.Add(Candidate);
        return true;
    };
    for (const FVector2D Offset : Offsets)
    {
        TryAppend(Offset, true);
        if (Result.Num() == RequiredPositions) return Result;
    }
    // A crowded board must not invalidate the documented exact-two summon.
    // The fallback may share a lane, but never the same presentation position.
    for (const FVector2D Offset : Offsets)
    {
        TryAppend(Offset, false);
        if (Result.Num() == RequiredPositions) return Result;
    }
    return Result;
}

class FNSSteamSpecialStrategy final : public INSGameplayV2SpecialAbilityStrategy
{
public:
    explicit FNSSteamSpecialStrategy(const FName InSpecialId)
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
        if (SpecialId == TEXT("steam_cura_industrial"))
        {
            TArray<ANSBoardUnit*> Allies;
            if (UNSCombatCoordinatorComponent* Combat =
                Caster->GetCombatCoordinator())
            {
                Combat->GetAllies(Caster, Allies);
            }
            Allies.AddUnique(const_cast<ANSBoardUnit*>(Caster));
            return Allies.ContainsByPredicate([](const ANSBoardUnit* Ally)
            {
                return Ally && Ally->IsUnitAlive() &&
                    Ally->GetHealth() + KINDA_SMALL_NUMBER < Ally->GetMaxHealth();
            });
        }
        if (SpecialId == TEXT("steam_mini_robos") ||
            SpecialId == TEXT("steam_regulando_velocidade"))
        {
            return true;
        }
        return !GetInitialTargetCandidates(
            *const_cast<ANSBoardUnit*>(Caster), *Request.Definition).IsEmpty();
    }

    virtual ANSBoardUnit* SelectTarget(
        const FNSGameplayV2SpecialExecutionRequest& Request) const override
    {
        ANSBoardUnit* Caster = Request.Caster;
        if (!Caster) return nullptr;
        if (SpecialId == TEXT("steam_cura_industrial") ||
            SpecialId == TEXT("steam_liberacao_de_vapor") ||
            SpecialId == TEXT("steam_mini_robos") ||
            SpecialId == TEXT("steam_regulando_velocidade"))
        {
            return Caster;
        }

        TArray<ANSBoardUnit*> Enemies = GetInitialTargetCandidates(*Caster,
            *Request.Definition);
        if (Enemies.IsEmpty()) return nullptr;
        if (SpecialId != TEXT("steam_torpedo_a_vapor"))
        {
            SortByDistanceFrom(Enemies, PositionOf(*Caster));
            return Enemies[0];
        }

        const float Radius = Request.Definition->GetParameter(
            TEXT("effect_radius"), 1.75f);
        ANSBoardUnit* Best = nullptr;
        int32 BestClusterSize = -1;
        float BestCompactness = TNumericLimits<float>::Max();
        for (ANSBoardUnit* Candidate : Enemies)
        {
            int32 ClusterSize = 0;
            float Compactness = 0.0f;
            for (const ANSBoardUnit* Other : Enemies)
            {
                const float DistanceSquared = FVector2D::DistSquared(
                    PositionOf(*Candidate), PositionOf(*Other));
                if (DistanceSquared <= FMath::Square(Radius))
                {
                    ++ClusterSize;
                    Compactness += DistanceSquared;
                }
            }
            if (!Best || ClusterSize > BestClusterSize ||
                (ClusterSize == BestClusterSize &&
                    (Compactness < BestCompactness - KINDA_SMALL_NUMBER ||
                        (FMath::IsNearlyEqual(Compactness, BestCompactness) &&
                            StableLess(*Candidate, *Best)))))
            {
                Best = Candidate;
                BestClusterSize = ClusterSize;
                BestCompactness = Compactness;
            }
        }
        return Best;
    }

    virtual float Execute(const FNSGameplayV2SpecialExecutionRequest& Request,
        ANSBoardUnit& Target) const override
    {
        ANSBoardUnit* Caster = Request.Caster;
        const FNSPrototypeSpecialDefinition* Definition = Request.Definition;
        if (!Caster || !Definition) return 0.0f;

        if (SpecialId == TEXT("steam_descarga_multipla"))
        {
            TArray<ANSBoardUnit*> Remaining = GetValidEnemies(*Caster);
            ANSBoardUnit* Current = &Target;
            float Applied = 0.0f;
            int32 Hop = 0;
            const float StrictJumpLimit = Definition->GetParameter(
                TEXT("chain_max_distance"), 2.0f);
            while (Current)
            {
                Remaining.Remove(Current);
                Applied += Caster->DealGameplayV2SpecialDamage(Current,
                    Request.ScaledValue, Definition->bCanCritical);
                EmitEffect(*Caster, Definition->SpecialId,
                    ENSVisualEffectType::Lightning, PositionOf(*Current),
                    static_cast<float>(Hop) * 0.08f);
                Remaining.RemoveAll([](const ANSBoardUnit* Enemy)
                {
                    return !Enemy || !Enemy->IsUnitAlive() ||
                        !Enemy->IsTargetableByEnemy();
                });
                SortByDistanceFrom(Remaining, PositionOf(*Current));
                Current = !Remaining.IsEmpty() && FVector2D::Distance(
                    PositionOf(*Current), PositionOf(*Remaining[0])) <
                        StrictJumpLimit
                    ? Remaining[0] : nullptr;
                ++Hop;
            }
            return Applied;
        }

        if (SpecialId == TEXT("steam_liberacao_de_vapor"))
        {
            const FName BurnId = Definition->StatusEffectIds.IsEmpty()
                ? FName(TEXT("burn")) : Definition->StatusEffectIds[0];
            EmitEffect(*Caster, Definition->SpecialId, ENSVisualEffectType::Steam,
                PositionOf(Target));
            return DamageArea(*Caster, Request, PositionOf(Target),
                Definition->GetParameter(TEXT("effect_radius"), 1.5f), BurnId,
                Definition->GetParameter(TEXT("burn_damage"), -1.0f),
                Definition->GetParameter(TEXT("burn_duration"), -1.0f));
        }

        if (SpecialId == TEXT("steam_trem_louco"))
        {
            const FName StunId = Definition->StatusEffectIds.IsValidIndex(0)
                ? Definition->StatusEffectIds[0] : FName(TEXT("stun"));
            const FName ImmunityId = Definition->StatusEffectIds.IsValidIndex(1)
                ? Definition->StatusEffectIds[1] : FName(TEXT("immunity"));
            const float MovementDuration = Definition->GetParameter(
                TEXT("movement_duration"), 0.24f);
            const float PostChargeImmunityDuration = Request.ScaleMagnitude(
                ENSGameplayV2PowerScalingCategory::Duration,
                Definition->GetParameter(TEXT("immunity_duration"), 3.0f));
            const bool bImmune = ApplyConfiguredStatus(*Caster, ImmunityId,
                *Caster, -1.0f,
                MovementDuration + PostChargeImmunityDuration);
            const FVector2D Start = PositionOf(*Caster);
            const FVector2D Impact = PositionOf(Target);
            const FVector2D Direction = (Impact - Start).GetSafeNormal();
            const float TargetDistance = FVector2D::Distance(Start,
                Impact);
            const float ChargeDistance = FMath::Min(
                Definition->GetParameter(TEXT("charge_distance"), 2.5f),
                FMath::Max(0.0f, TargetDistance - Definition->GetParameter(
                    TEXT("charge_stop_distance"), 0.7f)));
            const bool bCharged = Caster->ApplySelfPropelledMovement(Direction,
                ChargeDistance, Definition->GetParameter(
                    TEXT("movement_duration"), 0.24f));
            TArray<ANSBoardUnit*> Enemies = GetValidEnemies(*Caster);
            Enemies.Sort([](const ANSBoardUnit& A, const ANSBoardUnit& B)
            {
                return StableLess(A, B);
            });
            float Applied = 0.0f;
            const float ImpactRadius = Definition->GetParameter(
                TEXT("impact_radius"), 1.25f);
            for (ANSBoardUnit* Enemy : Enemies)
            {
                if (FVector2D::Distance(Impact, PositionOf(*Enemy)) >
                    ImpactRadius) continue;
                Applied += Caster->DealGameplayV2SpecialDamage(Enemy,
                    Request.ScaledValue, Definition->bCanCritical);
                const FVector2D PushDirection = (PositionOf(*Enemy) - Start)
                    .GetSafeNormal();
                if (Enemy->TryApplyHostileDisplacement(Caster, PushDirection,
                    Definition->GetParameter(TEXT("push_distance"), 1.0f),
                    Definition->GetParameter(TEXT("movement_duration"), 0.20f)))
                {
                    Applied += 1.0f;
                }
                if (Enemy->IsUnitAlive() && ApplyConfiguredStatus(*Enemy,
                    StunId, *Caster, -1.0f,
                    Definition->GetParameter(TEXT("stun_duration"), 1.0f)))
                {
                    Applied += 1.0f;
                }
            }
            EmitEffect(*Caster, Definition->SpecialId, ENSVisualEffectType::Steam,
                Impact);
            return Applied + (bImmune ? 1.0f : 0.0f) +
                (bCharged ? 1.0f : 0.0f);
        }

        if (SpecialId == TEXT("steam_tampando_a_visao"))
        {
            const float Damage = Caster->DealGameplayV2SpecialDamage(&Target,
                Request.ScaledValue, Definition->bCanCritical);
            const FName BlindId = Definition->StatusEffectIds.IsEmpty()
                ? FName(TEXT("blind")) : Definition->StatusEffectIds[0];
            const bool bBlind = Target.IsUnitAlive() && ApplyConfiguredStatus(
                Target, BlindId, *Caster, Definition->GetParameter(
                    TEXT("blind_miss_chance"), -1.0f),
                Definition->GetParameter(TEXT("blind_duration"), -1.0f));
            return Damage + (bBlind ? 1.0f : 0.0f);
        }

        if (SpecialId == TEXT("steam_cura_industrial"))
        {
            TArray<ANSBoardUnit*> Allies;
            if (UNSCombatCoordinatorComponent* Combat =
                Caster->GetCombatCoordinator())
            {
                Combat->GetAllies(Caster, Allies);
            }
            Allies.AddUnique(Caster);
            Allies.RemoveAll([](const ANSBoardUnit* Ally)
            {
                return !Ally || !Ally->IsUnitAlive();
            });
            Allies.Sort([](const ANSBoardUnit& A, const ANSBoardUnit& B)
            {
                return StableLess(A, B);
            });
            const float UnscaledHeal = Caster->GetMaxHealth() *
                Definition->GetParameter(
                    TEXT("self_max_health_ratio"), 0.10f);
            const float HealPerAlly = Request.ScaleMagnitude(
                ENSGameplayV2PowerScalingCategory::Heal, UnscaledHeal);
            float Applied = 0.0f;
            for (ANSBoardUnit* Ally : Allies)
            {
                const float Before = Ally->GetHealth();
                Ally->HealUnit(HealPerAlly, Caster);
                Applied += FMath::Max(0.0f, Ally->GetHealth() - Before);
            }
            if (Applied > 0.0f)
                EmitEffect(*Caster, Definition->SpecialId,
                    ENSVisualEffectType::Heal, PositionOf(*Caster), 0.0f,
                    HealPerAlly);
            return Applied;
        }

        if (SpecialId == TEXT("steam_disparo_de_pressao"))
        {
            EmitEffect(*Caster, Definition->SpecialId,
                ENSVisualEffectType::RailBeam, PositionOf(Target));
            const float Damage = Caster->DealGameplayV2SpecialDamage(&Target,
                Request.ScaledValue, Definition->bCanCritical);
            const FName StunId = Definition->StatusEffectIds.IsValidIndex(0)
                ? Definition->StatusEffectIds[0] : FName(TEXT("stun"));
            const FName VulnerableId = Definition->StatusEffectIds.IsValidIndex(1)
                ? Definition->StatusEffectIds[1] : FName(TEXT("vulnerable"));
            const bool bStunned = Target.IsUnitAlive() && ApplyConfiguredStatus(
                Target, StunId, *Caster, -1.0f,
                Definition->GetParameter(TEXT("stun_duration"), -1.0f));
            const bool bVulnerable = Target.IsUnitAlive() && ApplyConfiguredStatus(
                Target, VulnerableId, *Caster, Definition->GetParameter(
                    TEXT("vulnerable_damage_increase"), -1.0f),
                Definition->GetParameter(TEXT("vulnerable_duration"), -1.0f));
            return Damage + (bStunned ? 1.0f : 0.0f) +
                (bVulnerable ? 1.0f : 0.0f);
        }

        if (SpecialId == TEXT("steam_mini_robos"))
        {
            UNSCombatCoordinatorComponent* Combat =
                Caster->GetCombatCoordinator();
            UWorld* World = Caster->GetWorld();
            if (!Combat || !World) return 0.0f;
            const uint32 CastOrdinal = ++SummonCastOrdinal;
            TArray<ANSBoardUnit*> Spawned;
            constexpr int32 CanonicalRobotCount = 2;
            const float BaseHealth = Definition->GetParameter(
                TEXT("robot_base_health"), 75.0f);
            const float HealthPerLevel = Definition->GetParameter(
                TEXT("robot_health_per_level"), 12.0f);
            const float RobotHealth = Request.ScaleMagnitude(
                ENSGameplayV2PowerScalingCategory::SummonMagnitude,
                BaseHealth + HealthPerLevel * static_cast<float>(
                    FMath::Max(0, Caster->GetUnitLevel() - 1)));
            const TArray<FVector2D> SpawnPositions =
                ResolveRobotSpawnPositions(*Caster, *Combat);
            if (SpawnPositions.Num() != CanonicalRobotCount) return 0.0f;
            for (int32 Index = 0; Index < CanonicalRobotCount; ++Index)
            {
                ANSBoardUnit* Robot = World->SpawnActor<ANSBoardUnit>();
                if (!Robot) break;
                Robot->InitializeUnit(ENSBoardUnitKind::Warrior,
                    Caster->GetUnitTeam(), Caster->GetGridRow(),
                    Caster->GetGridColumn(), Index + 1, Caster->GetUnitLevel(),
                    1, TEXT("steam_mini_robot"), ENSCardAbility::None,
                    MakeSummonId(*Caster, CastOrdinal,
                        static_cast<uint32>(Index)), TEXT("steam_mini_robot"));
                Robot->SetCombatEntityCategory(
                    ENSCombatEntityCategory::NonRosterSummon);
                if (!Robot->SetTransientCombatSpawnPosition(
                    SpawnPositions[Index]))
                {
                    Robot->Destroy();
                    break;
                }
                Robot->ConfigureGameplayV2Ownership(
                    Caster->GetOwnerPlayerIndex(), Caster->GetFactionTheme());
                FNSWarriorStatsV2 Stats;
                Stats.MaxHealth = RobotHealth;
                Stats.Attack = Definition->GetParameter(TEXT("robot_attack"), 18.0f);
                Stats.Defense = Definition->GetParameter(TEXT("robot_defense"), 0.05f);
                Stats.AttackSpeed = Definition->GetParameter(
                    TEXT("robot_attack_speed"), 0.85f);
                Stats.MoveSpeed = Definition->GetParameter(
                    TEXT("robot_move_speed"), 1.0f);
                Stats.AttackRange = Definition->GetParameter(
                    TEXT("robot_range"), 1.0f);
                Stats.CriticalChance = 0.0f;
                Stats.CriticalDamage = 1.5f;
                Stats.LifeSteal = 0.0f;
                FNSWarriorActionDefinition Action;
                Action.ActionId = TEXT("steam_mini_robot_punch");
                Action.DisplayName = TEXT("Golpe de Pistao");
                Action.Description = TEXT("Ataque autonomo do summon NonRoster.");
                Action.ActionType = ENSCombatActionType::Damage;
                Action.TargetType = ENSCombatTargetType::Enemy;
                Action.TargetPriority = ENSCombatTargetPriority::Nearest;
                Action.BaseValue = Stats.Attack;
                Action.Range = Stats.AttackRange;
                Action.ActionRateScale = Stats.AttackSpeed;
                Action.bCanCritical = false;
                if (!Robot->ConfigureRuntimeCombatV2(Stats, Action,
                    ENSWarriorRole::Tank))
                {
                    Robot->Destroy();
                    break;
                }
                Combat->RegisterUnit(Robot);
                Spawned.Add(Robot);
            }
            if (Spawned.Num() != CanonicalRobotCount)
            {
                for (ANSBoardUnit* Robot : Spawned)
                {
                    Combat->UnregisterUnit(Robot);
                    Robot->Destroy();
                }
                return 0.0f;
            }
            EmitEffect(*Caster, Definition->SpecialId,
                ENSVisualEffectType::Steam, PositionOf(*Caster), 0.0f,
                RobotHealth);
            return static_cast<float>(Spawned.Num());
        }

        if (SpecialId == TEXT("steam_torpedo_a_vapor"))
        {
            const FName BurnId = Definition->StatusEffectIds.IsEmpty()
                ? FName(TEXT("burn")) : Definition->StatusEffectIds[0];
            EmitEffect(*Caster, Definition->SpecialId,
                ENSVisualEffectType::Mortar, PositionOf(Target));
            return DamageArea(*Caster, Request, PositionOf(Target),
                Definition->GetParameter(TEXT("effect_radius"), 1.75f), BurnId,
                Definition->GetParameter(TEXT("burn_damage"), -1.0f),
                Definition->GetParameter(TEXT("burn_duration"), -1.0f));
        }

        if (SpecialId == TEXT("steam_esmagamento"))
        {
            EmitEffect(*Caster, Definition->SpecialId,
                ENSVisualEffectType::Impact, PositionOf(Target));
            return DamageArea(*Caster, Request, PositionOf(Target),
                Definition->GetParameter(TEXT("effect_radius"), 1.4f), NAME_None);
        }

        if (SpecialId == TEXT("steam_regulando_velocidade"))
        {
            const float AttackSpeedIncrease = Request.ScaleMagnitude(
                ENSGameplayV2PowerScalingCategory::BuffMagnitude,
                FMath::Max(0.0f, Definition->GetParameter(
                    TEXT("attack_speed_multiplier"), 1.25f) - 1.0f));
            FNSGameplayV2StatModifier Modifier;
            Modifier.AttackSpeedMultiplier = 1.0f + AttackSpeedIncrease;
            Modifier.CriticalChanceBonus = Request.ScaleMagnitude(
                ENSGameplayV2PowerScalingCategory::BuffMagnitude,
                Definition->GetParameter(TEXT("critical_chance_bonus"), 0.15f));
            const bool bApplied = Caster->SetGameplayV2TimedStatModifier(
                FName(*FString::Printf(TEXT("%s_%s"),
                    *Definition->SpecialId.ToString(),
                    *Caster->GetSourceCardInstanceId().ToString(
                        EGuidFormats::Digits))), Modifier,
                Definition->GetParameter(TEXT("duration"), 4.0f));
            if (bApplied)
                EmitEffect(*Caster, Definition->SpecialId,
                    ENSVisualEffectType::Buff, PositionOf(*Caster));
            return bApplied ? 1.0f : 0.0f;
        }

        return 0.0f;
    }

private:
    FName SpecialId;
    mutable uint32 SummonCastOrdinal = 0;
};
}

bool NSSteamSpecialStrategies::IsRegistered(const FName SpecialId)
{
    return RegisteredIds().Contains(SpecialId);
}

TSharedPtr<INSGameplayV2SpecialAbilityStrategy>
NSSteamSpecialStrategies::Make(
    const FNSPrototypeSpecialDefinition& Definition)
{
    if (!IsRegistered(Definition.SpecialId)) return nullptr;
    return TSharedPtr<INSGameplayV2SpecialAbilityStrategy>(
        MakeShared<FNSSteamSpecialStrategy>(Definition.SpecialId));
}
