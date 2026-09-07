#include "Units/NSBoardUnit.h"

#include "Board/NSBoardGrid.h"
#include "Cards/NSCardCatalogSubsystem.h"
#include "Combat/NSCombatCoordinatorComponent.h"
#include "Combat/NSCombatV2Types.h"
#include "Combat/NSStatusEffectComponent.h"
#include "Engine/GameInstance.h"
#include "GameplayV2/NSGameplayV2Tuning.h"
#include "GameplayV2/NSManaComponent.h"
#include "GameplayV2/NSSpecialAbilityStrategy.h"
#include "Net/UnrealNetwork.h"
#include "Components/SceneComponent.h"
#include "Visual/NSBoardUnitVisualComponent.h"
#include "Visual/NSPrototypePrimitiveUnitComponent.h"
#include "Visual/NSVisualEffectSubsystem.h"

ANSBoardUnit::ANSBoardUnit()
{
    PrimaryActorTick.bCanEverTick = true;
    PrimaryActorTick.bStartWithTickEnabled = false;
    bReplicates = true;
    SetReplicateMovement(false);
    SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
    SetRootComponent(SceneRoot);
    VisualComponent = CreateDefaultSubobject<UNSBoardUnitVisualComponent>(TEXT("UnitVisual"));
    VisualComponent->SetupAttachment(SceneRoot);
    PrimitiveVisualComponent = CreateDefaultSubobject<UNSPrototypePrimitiveUnitComponent>(
        TEXT("PrototypePrimitiveVisual"));
    PrimitiveVisualComponent->SetupAttachment(SceneRoot);
    StatusEffectComponent = CreateDefaultSubobject<UNSStatusEffectComponent>(TEXT("StatusEffectsV2"));
    ManaComponent = CreateDefaultSubobject<UNSManaComponent>(TEXT("ManaV2"));
}

void ANSBoardUnit::Tick(const float DeltaSeconds)
{
    FNSVisualEffectScope PresentationScope(this);
    Super::Tick(DeltaSeconds);
    if (!HasAuthority() || !bInCombat || !bAlive)
    {
        return;
    }

    // Timed combat state is shared by both design versions. Keeping it before
    // the branch prevents V2 warriors from retaining marks, roots or strategic
    // non-lethal drain indefinitely.
    AttackCooldown = FMath::Max(0.0f, AttackCooldown - DeltaSeconds);
    AdvanceGameplayV2TimedStatModifiers(DeltaSeconds);
    if (ManaComponent) ManaComponent->AdvanceCombatStep(DeltaSeconds);
    CombatDebuffRemaining = FMath::Max(0.0f, CombatDebuffRemaining - DeltaSeconds);
    CombatRangeDebuffRemaining = FMath::Max(0.0f,
        CombatRangeDebuffRemaining - DeltaSeconds);
    TargetMarkRemaining = FMath::Max(0.0f, TargetMarkRemaining - DeltaSeconds);
    RootRemaining = FMath::Max(0.0f, RootRemaining - DeltaSeconds);
    ControlResistanceRemaining = FMath::Max(0.0f,
        ControlResistanceRemaining - DeltaSeconds);
    RecentlyPulledRemaining = FMath::Max(0.0f,
        RecentlyPulledRemaining - DeltaSeconds);
    TemporaryBuffRemaining = FMath::Max(0.0f,
        TemporaryBuffRemaining - DeltaSeconds);
    if (TemporaryBuffRemaining > 0.0f && TemporaryHealthDrainPerSecond > 0.0f)
    {
        Health = FMath::Max(1.0f,
            Health - GetMaxHealth() * TemporaryHealthDrainPerSecond * DeltaSeconds);
    }
    if (ControlResistanceRemaining <= 0.0f) ControlDurationMultiplier = 1.0f;
    if (CombatDebuffRemaining <= 0.0f)
    {
        CombatMoveMultiplier = 1.0f;
        CombatAttackIntervalMultiplier = 1.0f;
    }
    if (CombatRangeDebuffRemaining <= 0.0f) CombatRangeMultiplier = 1.0f;
    if (TargetMarkRemaining <= 0.0f) TargetMarkDamageTakenMultiplier = 1.0f;
    if (AbilityCombatDamageRemaining > 0.0f)
    {
        AbilityCombatDamageRemaining = FMath::Max(0.0f,
            AbilityCombatDamageRemaining - DeltaSeconds);
        if (AbilityCombatDamageRemaining <= 0.0f)
            AbilityCombatDamageMultiplier = 1.0f;
    }

    if (CombatDesignVersion == ENSCombatDesignVersion::ModularV2)
    {
        TickCombatV2(DeltaSeconds);
        return;
    }

    if (ForcedMovementRemaining > 0.0f)
    {
        const float Step = FMath::Min(ForcedMovementRemaining, DeltaSeconds);
        VisualColumn = FMath::Clamp(VisualColumn + ForcedMovementDirection.X * ForcedMovementSpeed * Step,
            0.0f, static_cast<float>(NSBoardGrid::TotalColumns - 1));
        VisualRow = FMath::Clamp(VisualRow + ForcedMovementDirection.Y * ForcedMovementSpeed * Step,
            0.0f, static_cast<float>(NSBoardGrid::Rows - 1));
        ForcedMovementRemaining -= Step;
        if (Step > 0.0f)
        {
            bMovedDuringCombat = true;
            NotifyLogicalCellChanged();
        }
        return;
    }
    if (StatusEffectComponent && StatusEffectComponent->IsStunned()) return;
    if (StatusEffectComponent)
    {
        if (ANSBoardUnit* Taunt = Cast<ANSBoardUnit>(
                StatusEffectComponent->GetValidTauntSource());
            Taunt && Taunt->IsUnitAlive() && Taunt->GetUnitTeam() != Team)
        {
            CurrentTarget = Taunt;
            ForcedTauntTarget = Taunt;
        }
        else if (ForcedTauntTarget.IsValid())
        {
            if (CurrentTarget == ForcedTauntTarget) CurrentTarget.Reset();
            ForcedTauntTarget.Reset();
        }
    }
    if (!CurrentTarget.IsValid() || !CurrentTarget->IsUnitAlive() ||
        !CurrentTarget->IsTargetableByEnemy())
    {
        CurrentTarget = FindNearestEnemy();
    }

    ANSBoardUnit* Target = CurrentTarget.Get();
    const FVector2D CurrentPosition(VisualColumn, VisualRow);
    const float UnitDistance = Target
        ? FVector2D::Distance(CurrentPosition,
            FVector2D(Target->GetVisualColumn(), Target->GetVisualRow()))
        : TNumericLimits<float>::Max();
    if (!Target)
    {
        return;
    }

    // Combate unitário: soldados e Guerreiros só adquirem unidades inimigas.
    const FVector2D TargetPosition(Target->GetVisualColumn(), Target->GetVisualRow());
    const FVector2D ToTarget = TargetPosition - CurrentPosition;
    const float Distance = ToTarget.Size();
    const float EffectiveMoveSpeed = MoveSpeed * (TemporaryBuffRemaining > 0.0f
        ? TemporaryMoveMultiplier : 1.0f) *
        (CombatDebuffRemaining > 0.0f ? CombatMoveMultiplier : 1.0f) *
        (StatusEffectComponent ? StatusEffectComponent->GetMoveSpeedMultiplier() : 1.0f);
    const float FamilyRangeMultiplier = Ability == ENSCardAbility::PowerfulFamilySmugglerArsenal
        ? GetAbilityParameter(TEXT("range_multiplier"), 1.12f) : 1.0f;
    const float EffectiveAttackRange = AttackRange * FamilyRangeMultiplier *
        (CombatRangeDebuffRemaining > 0.0f ? CombatRangeMultiplier : 1.0f);
    const bool bKeepsDistance = CombatRole == ENSCombatRole::Ranged ||
        CombatRole == ENSCombatRole::Support;
    const float PreferredRange = GetAbilityParameter(TEXT("preferred_range"), EffectiveAttackRange * 0.82f);
    if (bKeepsDistance && Distance < PreferredRange * 0.62f && RootRemaining <= 0.0f)
    {
        const FVector2D RetreatDirection = (-ToTarget).GetSafeNormal();
        VisualColumn = FMath::Clamp(VisualColumn + RetreatDirection.X * EffectiveMoveSpeed * DeltaSeconds,
            0.0f, static_cast<float>(NSBoardGrid::TotalColumns - 1));
        VisualRow = FMath::Clamp(VisualRow + RetreatDirection.Y * EffectiveMoveSpeed * DeltaSeconds,
            0.0f, static_cast<float>(NSBoardGrid::Rows - 1));
        NotifyLogicalCellChanged();
        if (!bMovedDuringCombat && CombatCoordinator.IsValid())
            CombatCoordinator->NotifyUnitMoved(this);
        bMovedDuringCombat = true;
        return;
    }
    if (Distance <= EffectiveAttackRange)
    {
        if (AttackCooldown <= 0.0f)
        {
            if (StatusEffectComponent)
            {
                StatusEffectComponent->OnActionStarted();
                if (!StatusEffectComponent->RollOffensiveActionHit(CombatRandom))
                {
                    if (UNSVisualEffectSubsystem* Visuals = GetWorld()
                        ? GetWorld()->GetSubsystem<UNSVisualEffectSubsystem>() : nullptr)
                    {
                        FNSVisualGameplayEvent Miss;
                        Miss.Type = ENSVisualGameplayEventType::ActionMissed;
                        Miss.EntityInstanceId = SourceCardInstanceId;
                        Miss.VisualId = TEXT("action_missed");
                        Miss.BoardPosition = TargetPosition;
                        Miss.Context = TEXT("ERRO");
                        Visuals->EmitGameplayEvent(Miss);
                    }
                    AttackCooldown = GetResolvedStats().AttackInterval;
                    ++CombatAttackCount;
                    bAttackedDuringCombat = true;
                    StatusEffectComponent->OnActionExecuted();
                    return;
                }
            }
            float EffectiveDamage = Kind == ENSBoardUnitKind::Soldier
                ? AttackDamage * static_cast<float>(GetActiveMemberCount())
                : AttackDamage * ActiveCombatAttackMultiplier;
            EffectiveDamage *= SynergyDamageMultiplier *
                AbilityCombatDamageMultiplier * ArthurKillDamageMultiplier;
            if (StatusEffectComponent)
                EffectiveDamage *= StatusEffectComponent->GetAttackMultiplier();
            if (Ability == ENSCardAbility::RoundTableLancelotDuel)
            {
                bool bTargetIsolated = true;
                if (CombatCoordinator.IsValid())
                {
                    TArray<ANSBoardUnit*> Enemies;
                    CombatCoordinator->GetEnemies(Team, Enemies);
                    const FVector2D DuelTargetPosition(Target->GetVisualColumn(), Target->GetVisualRow());
                    const float IsolationRadius = GetAbilityParameter(TEXT("isolation_radius"), 1.05f);
                    bTargetIsolated = !Enemies.ContainsByPredicate([Target, DuelTargetPosition, IsolationRadius]
                        (const ANSBoardUnit* Other)
                    {
                        return Other && Other != Target && Other->IsUnitAlive() &&
                            FVector2D::Distance(DuelTargetPosition,
                                FVector2D(Other->GetVisualColumn(), Other->GetVisualRow())) <= IsolationRadius;
                    });
                }
                if (bTargetIsolated)
                    EffectiveDamage *= GetAbilityParameter(TEXT("duel_damage_multiplier"), 1.15f);
            }
            if (Ability == ENSCardAbility::AnubisSpear)
            {
                EffectiveDamage += Target->GetMaxHealth() *
                    GetAbilityParameter(TEXT("max_health_damage_ratio"), 0.025f);
                if (Target->GetHealth() / FMath::Max(1.0f, Target->GetMaxHealth()) <=
                    GetAbilityParameter(TEXT("execute_threshold"), 0.16f))
                    EffectiveDamage *= 1.45f;
            }
            if (Ability == ENSCardAbility::SootSaboteur && CombatAttackCount == 0)
                EffectiveDamage *= 1.0f + GetAbilityParameter(TEXT("opening_blast_ratio"), 0.35f);
            if (Ability == ENSCardAbility::PowerfulFamilyCaporegimeCommand &&
                CombatCoordinator.IsValid())
            {
                TArray<ANSBoardUnit*> Allies;
                CombatCoordinator->GetAllies(this, Allies);
                const float Radius = GetAbilityParameter(TEXT("nearby_ally_radius"), 1.20f);
                const bool bHasNearbyAlly = Allies.ContainsByPredicate([this, Radius](const ANSBoardUnit* Ally)
                {
                    return Ally && Ally != this && Ally->IsUnitAlive() &&
                        FVector2D::Distance(FVector2D(VisualColumn, VisualRow),
                            FVector2D(Ally->GetVisualColumn(), Ally->GetVisualRow())) <= Radius;
                });
                if (bHasNearbyAlly)
                    EffectiveDamage *= GetAbilityParameter(TEXT("street_fight_damage_multiplier"), 1.14f);
            }
            if (Ability == ENSCardAbility::PowerfulFamilyInfiltratorAmbush)
            {
                if (CombatAttackCount == 0)
                    EffectiveDamage *= GetAbilityParameter(TEXT("opening_damage_multiplier"), 1.35f);
                if (Target && (Target->GetCombatRole() == ENSCombatRole::Ranged ||
                    Target->GetCombatRole() == ENSCombatRole::Support))
                    EffectiveDamage *= GetAbilityParameter(TEXT("backline_damage_multiplier"), 1.28f);
                if (Target && Target->GetHealth() / FMath::Max(1.0f, Target->GetMaxHealth()) <=
                    GetAbilityParameter(TEXT("execute_threshold"), 0.24f))
                    EffectiveDamage *= 1.25f;
            }
            if (Ability == ENSCardAbility::PowerfulFamilySmugglerArsenal)
            {
                EffectiveDamage *= GetAbilityParameter(TEXT("adaptive_damage_multiplier"), 1.14f);
                EffectiveDamage *= Distance <= EffectiveAttackRange * 0.55f
                    ? GetAbilityParameter(TEXT("close_damage_multiplier"), 1.18f)
                    : 1.0f + GetAbilityParameter(TEXT("long_range_bonus"), 0.34f) * 0.25f;
            }
            bool bCritical = false;
            float AbilityCritChance = 0.0f;
            float AbilityCritMultiplier = 2.0f;
            if (Ability == ENSCardAbility::BastetCritical)
            {
                AbilityCritChance = GetAbilityParameter(TEXT("critical_chance"), 0.35f);
                AbilityCritMultiplier = GetAbilityParameter(TEXT("critical_multiplier"), 2.0f);
            }
            else if (Ability == ENSCardAbility::RoundTableLancelotDuel)
            {
                AbilityCritChance = GetAbilityParameter(TEXT("duel_crit_chance"), 0.16f);
                AbilityCritMultiplier = GetAbilityParameter(TEXT("duel_crit_multiplier"), 1.75f);
            }
            else if (Ability == ENSCardAbility::RoundTableRoyalArcher)
            {
                AbilityCritChance = GetAbilityParameter(TEXT("critical_chance"), 0.14f);
                AbilityCritMultiplier = GetAbilityParameter(TEXT("critical_multiplier"), 1.70f);
            }
            else if (Ability == ENSCardAbility::PowerfulFamilyGunslingerPrecision)
            {
                AbilityCritChance = GetAbilityParameter(TEXT("critical_chance"), 0.14f);
                AbilityCritMultiplier = GetAbilityParameter(TEXT("critical_multiplier"), 2.0f);
                EffectiveDamage *= GetAbilityParameter(TEXT("precision_damage_multiplier"), 1.20f);
                if (Target &&
                    Target->GetHealth() / FMath::Max(1.0f, Target->GetMaxHealth()) <=
                        GetAbilityParameter(TEXT("execute_threshold"), 0.22f))
                    EffectiveDamage *= 1.20f;
            }
            if (CombatRandom.FRand() <= AbilityCritChance + PermanentCritChanceBonus +
                    ((Target && (Target->IsRooted() || Target->IsSlowed()) ||
                        Ability == ENSCardAbility::RoundTableRoyalArcher ||
                        Ability == ENSCardAbility::RoundTableLancelotDuel)
                        ? SynergyCritChanceBonus : 0.0f))
            {
                EffectiveDamage *= AbilityCritMultiplier * PermanentCritDamageMultiplier;
                bCritical = true;
            }
            else if (Ability == ENSCardAbility::NileFireArrow)
            {
                EffectiveDamage += GetAbilityParameter(TEXT("fire_damage"), 4.0f);
            }
            else if (Ability == ENSCardAbility::ArmoredWelder &&
                Target->GetMaxHealth() >= GetAbilityParameter(TEXT("high_health_threshold"), 140.0f))
            {
                EffectiveDamage *= GetAbilityParameter(TEXT("high_health_bonus"), 1.10f);
            }
            if (Ability == ENSCardAbility::RoundTablePercivalPierce)
            {
                EffectiveDamage = (EffectiveDamage + Target->GetMaxHealth() *
                    GetAbilityParameter(TEXT("max_health_damage_ratio"), 0.030f)) *
                    GetAbilityParameter(TEXT("pierce_damage_multiplier"), 1.0f);
            }
            if (Ability == ENSCardAbility::RoundTableRoyalArcher)
            {
                EffectiveDamage *= GetAbilityParameter(TEXT("precision_damage_multiplier"), 1.08f);
            }
            const bool bTargetAliveBeforeHit = Target && Target->IsUnitAlive();
            Target->ReceiveUnitDamage(EffectiveDamage, this, bCritical);
            if (UNSVisualEffectSubsystem* Effects = GetWorld()
                ? GetWorld()->GetSubsystem<UNSVisualEffectSubsystem>() : nullptr)
            {
                Effects->EmitUnitAttack(VisualId, CurrentPosition, TargetPosition, bCritical);
                if (bCritical)
                    Effects->EmitNamed(TEXT("critical_impact"), ENSVisualEffectType::Critical,
                        TargetPosition, TargetPosition, 0.48f, 0.0f, 1.25f, true);
            }
            EmitVisualGameplayEvent(ENSVisualGameplayEventType::AttackStarted);
            if (Ability == ENSCardAbility::DesertChariotPush && Target->IsUnitAlive())
            {
                const bool bControlled = Target->IsRooted() || Target->IsSlowed();
                const FVector2D PushDirection = (TargetPosition - CurrentPosition).GetSafeNormal();
                const float PushDistance = GetAbilityParameter(TEXT("push_distance"), 0.55f) *
                    (bControlled ? SynergyPushMultiplier : 1.0f);
                Target->VisualColumn = FMath::Clamp(Target->VisualColumn + PushDirection.X * PushDistance,
                    0.0f, static_cast<float>(NSBoardGrid::TotalColumns - 1));
                Target->VisualRow = FMath::Clamp(Target->VisualRow + PushDirection.Y * PushDistance,
                    0.0f, static_cast<float>(NSBoardGrid::Rows - 1));
                if (!PushDirection.IsNearlyZero())
                {
                    Target->NotifyLogicalCellChanged();
                    if (CombatCoordinator.IsValid())
                        CombatCoordinator->NotifyUnitMoved(Target);
                }
                Target->EmitVisualGameplayEvent(
                    ENSVisualGameplayEventType::DisplacementPush, PushDistance,
                    TEXT("DesertChariotPush"));
            }
            if (Ability == ENSCardAbility::RaAreaHeal)
            {
                TArray<ANSBoardUnit*> Allies;
                if (CombatCoordinator.IsValid()) CombatCoordinator->GetAllies(this, Allies);
                for (ANSBoardUnit* Ally : Allies)
                {
                    if (Ally &&
                        FVector2D::Distance(FVector2D(VisualColumn, VisualRow),
                            FVector2D(Ally->GetVisualColumn(), Ally->GetVisualRow())) <=
                            GetAbilityParameter(TEXT("heal_radius"), 1.35f))
                    {
                        Ally->HealUnit(GetAbilityParameter(TEXT("heal_amount"), 4.0f) *
                            static_cast<float>(UnitLevel) * SynergyHealMultiplier, this);
                        if (UNSVisualEffectSubsystem* Effects = GetWorld()
                            ? GetWorld()->GetSubsystem<UNSVisualEffectSubsystem>() : nullptr)
                            Effects->EmitNamed(TEXT("ra_heal"), ENSVisualEffectType::Heal,
                                FVector2D(VisualColumn, VisualRow),
                                FVector2D(Ally->GetVisualColumn(), Ally->GetVisualRow()), 0.58f);
                    }
                }
            }
            if (Ability == ENSCardAbility::SobekChampion)
                HealUnit(EffectiveDamage * GetAbilityParameter(TEXT("lifesteal"), 0.06f), this);
            if (Ability == ENSCardAbility::ThothScribe && Target->IsUnitAlive())
                Target->ApplyCombatDebuff(1.0f,
                    1.0f + GetAbilityParameter(TEXT("enemy_interval_debuff"), 0.08f), 1.5f);
            if (Ability == ENSCardAbility::BrassAutomaton &&
                Target->IsUnitAlive() && CombatAttackCount == 0)
            {
                const float PushDistance = GetAbilityParameter(TEXT("push_distance"), 0.4f);
                Target->TryApplyHostileDisplacement(this,
                    (TargetPosition - CurrentPosition).GetSafeNormal(),
                    PushDistance, 0.25f);
                Target->EmitVisualGameplayEvent(
                    ENSVisualGameplayEventType::DisplacementPush, PushDistance,
                    TEXT("BrassAutomatonPush"));
            }
            if (Ability == ENSCardAbility::TeslaEngineer &&
                CombatCoordinator.IsValid())
            {
                TArray<ANSBoardUnit*> Enemies;
                CombatCoordinator->GetEnemies(Team, Enemies);
                ANSBoardUnit* Secondary = nullptr;
                for (ANSBoardUnit* Enemy : Enemies)
                    if (Enemy && Enemy != Target && Enemy->IsUnitAlive())
                    { Secondary = Enemy; break; }
                if (Secondary)
                    Secondary->ReceiveUnitDamage(EffectiveDamage *
                        GetAbilityParameter(TEXT("chain_ratio"), 0.45f), this);
            }
            if (Ability == ENSCardAbility::SteamFieldMedic &&
                CombatCoordinator.IsValid())
            {
                TArray<ANSBoardUnit*> Allies;
                CombatCoordinator->GetAllies(this, Allies);
                ANSBoardUnit* Wounded = nullptr;
                for (ANSBoardUnit* Ally : Allies)
                    if (Ally && Ally->IsUnitAlive() && Ally->GetHealth() < Ally->GetMaxHealth() &&
                        (!Wounded || Ally->GetHealth() / Ally->GetMaxHealth() <
                            Wounded->GetHealth() / Wounded->GetMaxHealth())) Wounded = Ally;
                if (Wounded)
                    Wounded->HealUnit(GetAbilityParameter(TEXT("heal_amount"), 5.0f) * UnitLevel, this);
            }
            if (Ability == ENSCardAbility::PowerfulFamilyDonCommand &&
                Target->IsUnitAlive())
            {
                Target->ApplyTargetMark(
                    GetAbilityParameter(TEXT("marked_target_damage_multiplier"), 1.08f),
                    GetAbilityParameter(TEXT("mark_duration"), 2.60f));
            }
            if (Ability == ENSCardAbility::PowerfulFamilyConsigliereMark &&
                Target->IsUnitAlive())
            {
                Target->ApplyTargetMark(GetAbilityParameter(TEXT("mark_damage_multiplier"), 1.12f),
                    GetAbilityParameter(TEXT("mark_duration"), 2.80f));
                Target->ApplyCombatDebuff(1.0f,
                    GetAbilityParameter(TEXT("enemy_attack_interval_multiplier"), 1.12f),
                    GetAbilityParameter(TEXT("mark_duration"), 2.80f));
            }
            if (Ability == ENSCardAbility::PowerfulFamilyShotgunnerCone &&
                CombatCoordinator.IsValid())
            {
                TArray<ANSBoardUnit*> Enemies;
                CombatCoordinator->GetEnemies(Team, Enemies);
                const float Radius = GetAbilityParameter(TEXT("cone_radius"), 1.05f);
                int32 ExtraHits = 0;
                for (ANSBoardUnit* Enemy : Enemies)
                {
                    if (!Enemy || Enemy == Target || !Enemy->IsUnitAlive() || ExtraHits >= 2 ||
                        FVector2D::Distance(TargetPosition,
                            FVector2D(Enemy->GetVisualColumn(), Enemy->GetVisualRow())) > Radius)
                        continue;
                    Enemy->ReceiveUnitDamage(EffectiveDamage *
                        GetAbilityParameter(TEXT("cone_damage_ratio"), 0.72f), this);
                    ++ExtraHits;
                }
            }
            if (Ability == ENSCardAbility::PowerfulFamilyDemolitionistBlast &&
                CombatCoordinator.IsValid())
            {
                TArray<ANSBoardUnit*> Enemies;
                CombatCoordinator->GetEnemies(Team, Enemies);
                const float Radius = GetAbilityParameter(TEXT("splash_radius"), 1.0f);
                for (ANSBoardUnit* Enemy : Enemies)
                    if (Enemy && Enemy != Target && Enemy->IsUnitAlive() &&
                        FVector2D::Distance(TargetPosition,
                            FVector2D(Enemy->GetVisualColumn(), Enemy->GetVisualRow())) <= Radius)
                        Enemy->ReceiveUnitDamage(EffectiveDamage *
                            GetAbilityParameter(TEXT("splash_damage_ratio"), 0.72f), this);
            }
            if (Ability == ENSCardAbility::PowerfulFamilyUndergroundMedic &&
                CombatCoordinator.IsValid())
            {
                TArray<ANSBoardUnit*> Allies;
                CombatCoordinator->GetAllies(this, Allies);
                ANSBoardUnit* Wounded = nullptr;
                const float Radius = GetAbilityParameter(TEXT("heal_radius"), 1.10f);
                for (ANSBoardUnit* Ally : Allies)
                    if (Ally && Ally->IsUnitAlive() && Ally->GetHealth() < Ally->GetMaxHealth() &&
                        FVector2D::Distance(CurrentPosition,
                            FVector2D(Ally->GetVisualColumn(), Ally->GetVisualRow())) <= Radius &&
                        (!Wounded || Ally->GetHealth() / Ally->GetMaxHealth() <
                            Wounded->GetHealth() / Wounded->GetMaxHealth()))
                        Wounded = Ally;
                if (Wounded)
                {
                    Wounded->HealUnit(GetAbilityParameter(TEXT("heal_amount"), 11.0f) *
                        FMath::Sqrt(static_cast<float>(UnitLevel)), this);
                    Wounded->ApplyTemporaryBuff(1.0f,
                        1.0f / GetAbilityParameter(TEXT("stim_attack_speed_multiplier"), 1.12f), 1.5f);
                }
            }
            if (Ability == ENSCardAbility::RoundTableArthurCleave &&
                CombatCoordinator.IsValid())
            {
                // Excalibur acerta o alvo principal e corta uma pequena formação
                // atrás dele. O dano secundário continua passando pelo mesmo
                // caminho de dano das unidades, sem evento visual determinando o hit.
                TArray<ANSBoardUnit*> Enemies;
                CombatCoordinator->GetEnemies(Team, Enemies);
                const float CleaveRadius = GetAbilityParameter(TEXT("cleave_radius"), 1.05f);
                const float CleaveRatio = GetAbilityParameter(TEXT("cleave_ratio"), 0.52f);
                const int32 CleaveTargets = FMath::Max(1, FMath::RoundToInt(
                    GetAbilityParameter(TEXT("cleave_targets"), 2.0f)));
                int32 CleaveHits = 0;
                for (ANSBoardUnit* Enemy : Enemies)
                {
                    if (!Enemy || Enemy == Target || !Enemy->IsUnitAlive() ||
                        FVector2D::Distance(TargetPosition,
                            FVector2D(Enemy->GetVisualColumn(), Enemy->GetVisualRow())) > CleaveRadius)
                    {
                        continue;
                    }
                    Enemy->ReceiveUnitDamage(EffectiveDamage * CleaveRatio, this);
                    ++CleaveHits;
                    if (CleaveHits >= CleaveTargets) break;
                }
                if (CleaveHits > 0)
                    if (UNSVisualEffectSubsystem* Effects = GetWorld()
                        ? GetWorld()->GetSubsystem<UNSVisualEffectSubsystem>() : nullptr)
                        Effects->EmitNamed(TEXT("camelot_excalibur_cleave"),
                            ENSVisualEffectType::MeleeSlash, CurrentPosition, TargetPosition,
                            0.34f, 0.0f, 1.0f + 0.16f * CleaveHits);

                if (bTargetAliveBeforeHit && !Target->IsUnitAlive())
                {
                    const float KillBonus = FMath::Max(0.0f,
                        GetAbilityParameter(TEXT("kill_damage_bonus"), 0.10f));
                    const float RawCap = GetAbilityParameter(TEXT("kill_damage_cap"), 1.35f);
                    // O catálogo pode expressar o limite como multiplicador
                    // absoluto (1.35) ou como bônus (+0.35). Aceitamos ambos
                    // para preservar dados de balanceamento legados.
                    const float MaxMultiplier = RawCap < 1.0f ? 1.0f + RawCap : RawCap;
                    ArthurKillDamageMultiplier = FMath::Min(
                        MaxMultiplier,
                        ArthurKillDamageMultiplier * (1.0f + KillBonus));
                    if (UNSVisualEffectSubsystem* Effects = GetWorld()
                        ? GetWorld()->GetSubsystem<UNSVisualEffectSubsystem>() : nullptr)
                        Effects->EmitNamed(TEXT("camelot_royal_momentum"), ENSVisualEffectType::Buff,
                            CurrentPosition, CurrentPosition, 0.56f, 0.0f,
                            ArthurKillDamageMultiplier);
                }
            }
            if (Ability == ENSCardAbility::RoundTableMerlinWard &&
                CombatCoordinator.IsValid())
            {
                TArray<ANSBoardUnit*> Allies;
                CombatCoordinator->GetAllies(this, Allies);
                ANSBoardUnit* WardTarget = this;
                const float WardRadius = GetAbilityParameter(TEXT("ward_radius"), 1.45f);
                for (ANSBoardUnit* Ally : Allies)
                {
                    if (!Ally || !Ally->IsUnitAlive() ||
                        FVector2D::Distance(CurrentPosition,
                            FVector2D(Ally->GetVisualColumn(), Ally->GetVisualRow())) > WardRadius)
                    {
                        continue;
                    }
                    if (Ally->GetHealth() / FMath::Max(1.0f, Ally->GetMaxHealth()) <
                        WardTarget->GetHealth() / FMath::Max(1.0f, WardTarget->GetMaxHealth()))
                    {
                        WardTarget = Ally;
                    }
                }
                const float WardAmount = GetAbilityParameter(TEXT("ward_amount"), 8.0f) *
                    static_cast<float>(UnitLevel) * SynergyHealMultiplier;
                WardTarget->ApplyShield(WardAmount);
                if (Target->IsUnitAlive())
                    Target->ApplyCombatDebuff(GetAbilityParameter(TEXT("slow_multiplier"), 0.92f),
                        GetAbilityParameter(TEXT("attack_interval_multiplier"), 1.08f), 1.2f);
                if (UNSVisualEffectSubsystem* Effects = GetWorld()
                    ? GetWorld()->GetSubsystem<UNSVisualEffectSubsystem>() : nullptr)
                    Effects->EmitNamed(TEXT("camelot_merlin_ward"), ENSVisualEffectType::Shield,
                        CurrentPosition, FVector2D(WardTarget->GetVisualColumn(), WardTarget->GetVisualRow()),
                        0.58f, 0.0f, WardAmount / 8.0f);
            }
            if (Ability == ENSCardAbility::RoundTableGalahadGrail &&
                CombatCoordinator.IsValid())
            {
                TArray<ANSBoardUnit*> Allies;
                CombatCoordinator->GetAllies(this, Allies);
                ANSBoardUnit* GrailTarget = this;
                const float GrailRadius = GetAbilityParameter(TEXT("grail_radius"), 1.35f);
                for (ANSBoardUnit* Ally : Allies)
                {
                    if (!Ally || !Ally->IsUnitAlive() ||
                        FVector2D::Distance(CurrentPosition,
                            FVector2D(Ally->GetVisualColumn(), Ally->GetVisualRow())) > GrailRadius)
                    {
                        continue;
                    }
                    if (Ally->GetHealth() / FMath::Max(1.0f, Ally->GetMaxHealth()) <
                        GrailTarget->GetHealth() / FMath::Max(1.0f, GrailTarget->GetMaxHealth()))
                    {
                        GrailTarget = Ally;
                    }
                }
                const float GrailScale = static_cast<float>(UnitLevel) * SynergyHealMultiplier;
                GrailTarget->HealUnit(GetAbilityParameter(TEXT("grail_heal_amount"), 4.5f) * GrailScale, this);
                GrailTarget->ApplyShield(GetAbilityParameter(TEXT("grail_shield_amount"), 5.0f) * GrailScale);
                if (UNSVisualEffectSubsystem* Effects = GetWorld()
                    ? GetWorld()->GetSubsystem<UNSVisualEffectSubsystem>() : nullptr)
                    Effects->EmitNamed(TEXT("camelot_grail_blessing"), ENSVisualEffectType::Heal,
                        CurrentPosition, FVector2D(GrailTarget->GetVisualColumn(), GrailTarget->GetVisualRow()),
                        0.58f, 0.0f, GrailScale);
            }
            if (Ability == ENSCardAbility::RoundTableAvalonWitch &&
                CombatCoordinator.IsValid())
            {
                if (Target->IsUnitAlive())
                    Target->ApplyCombatDebuff(GetAbilityParameter(TEXT("slow_multiplier"), 0.86f),
                        GetAbilityParameter(TEXT("attack_interval_multiplier"), 1.12f), 1.15f);
                TArray<ANSBoardUnit*> Enemies;
                CombatCoordinator->GetEnemies(Team, Enemies);
                const float SplashRadius = GetAbilityParameter(TEXT("splash_radius"), 0.88f);
                const float SplashRatio = GetAbilityParameter(TEXT("splash_damage_ratio"), 0.38f);
                for (ANSBoardUnit* Enemy : Enemies)
                {
                    if (Enemy && Enemy != Target && Enemy->IsUnitAlive() &&
                        FVector2D::Distance(TargetPosition,
                            FVector2D(Enemy->GetVisualColumn(), Enemy->GetVisualRow())) <= SplashRadius)
                    {
                        Enemy->ReceiveUnitDamage(EffectiveDamage * SplashRatio, this);
                    }
                }
                if (UNSVisualEffectSubsystem* Effects = GetWorld()
                    ? GetWorld()->GetSubsystem<UNSVisualEffectSubsystem>() : nullptr)
                    Effects->EmitNamed(TEXT("camelot_avalon_burst"), ENSVisualEffectType::Area,
                        TargetPosition, TargetPosition, 0.48f, 0.0f, SplashRadius);
            }
            if (Ability == ENSCardAbility::RoundTableTableGuardian &&
                CombatCoordinator.IsValid())
            {
                TArray<ANSBoardUnit*> Allies;
                CombatCoordinator->GetAllies(this, Allies);
                const float GuardRadius = GetAbilityParameter(TEXT("guardian_radius"), 1.25f);
                const float ReinforceAmount = GetAbilityParameter(TEXT("guardian_shield_amount"), 7.0f) *
                    0.35f * static_cast<float>(UnitLevel);
                for (ANSBoardUnit* Ally : Allies)
                    if (Ally && Ally->IsUnitAlive() &&
                        FVector2D::Distance(CurrentPosition,
                            FVector2D(Ally->GetVisualColumn(), Ally->GetVisualRow())) <= GuardRadius)
                        Ally->ApplyShield(ReinforceAmount);
            }
            ++CombatAttackCount;
            AttackCooldown = AttackInterval * (TemporaryBuffRemaining > 0.0f
                ? TemporaryAttackIntervalMultiplier : 1.0f) *
                (CombatDebuffRemaining > 0.0f ? CombatAttackIntervalMultiplier : 1.0f) *
                SynergyAttackIntervalMultiplier /
                (StatusEffectComponent
                    ? FMath::Max(0.1f, StatusEffectComponent->GetAttackSpeedMultiplier())
                    : 1.0f);
            if (Ability == ENSCardAbility::SekhmetFury &&
                Health / FMath::Max(1.0f, GetMaxHealth()) <=
                    GetAbilityParameter(TEXT("low_health_threshold"), 0.5f))
                AttackCooldown /= GetAbilityParameter(TEXT("low_health_attack_speed"), 1.18f);
            bAttackedDuringCombat = true;
            if (StatusEffectComponent) StatusEffectComponent->OnActionExecuted();
        }
        return;
    }

    FVector2D Direction = ToTarget.GetSafeNormal();
    if (RootRemaining > 0.0f) return;
    if (CombatRole == ENSCombatRole::Assassin)
        Direction = (Direction + FVector2D(0.0f,
            (GetTypeHash(CardId) & 1) == 0 ? 0.16f : -0.16f)).GetSafeNormal();
    TArray<ANSBoardUnit*> Allies;
    if (CombatCoordinator.IsValid()) CombatCoordinator->GetAllies(this, Allies);
    FVector2D Separation = FVector2D::ZeroVector;
    for (const ANSBoardUnit* Ally : Allies)
    {
        const FVector2D Delta = CurrentPosition - FVector2D(Ally->GetVisualColumn(), Ally->GetVisualRow());
        const float AllyDistance = Delta.Size();
        if (AllyDistance > KINDA_SMALL_NUMBER && AllyDistance < 0.34f)
            Separation += Delta.GetSafeNormal() * (0.34f - AllyDistance) / 0.34f;
    }
    Direction = (Direction + Separation * 0.32f).GetSafeNormal();
    const FVector2D NewPosition = CurrentPosition + Direction *
        FMath::Min(FMath::Max(0.0f, Distance - EffectiveAttackRange), EffectiveMoveSpeed * DeltaSeconds);
    VisualColumn = FMath::Clamp(NewPosition.X, 0.0f, static_cast<float>(NSBoardGrid::TotalColumns - 1));
    VisualRow = FMath::Clamp(NewPosition.Y, 0.0f, static_cast<float>(NSBoardGrid::Rows - 1));
    NotifyLogicalCellChanged();
    if (!bMovedDuringCombat && CombatCoordinator.IsValid())
        CombatCoordinator->NotifyUnitMoved(this);
    bMovedDuringCombat = true;
}

void ANSBoardUnit::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);
    DOREPLIFETIME(ANSBoardUnit, Team);
    DOREPLIFETIME(ANSBoardUnit, Kind);
    DOREPLIFETIME(ANSBoardUnit, CombatEntityCategory);
    DOREPLIFETIME(ANSBoardUnit, GridRow);
    DOREPLIFETIME(ANSBoardUnit, GridColumn);
    DOREPLIFETIME(ANSBoardUnit, Variant);
    DOREPLIFETIME(ANSBoardUnit, UnitLevel);
    DOREPLIFETIME(ANSBoardUnit, StackCount);
    DOREPLIFETIME(ANSBoardUnit, VisualId);
    DOREPLIFETIME(ANSBoardUnit, Ability);
    DOREPLIFETIME(ANSBoardUnit, CombatRole);
    DOREPLIFETIME(ANSBoardUnit, CardId);
    DOREPLIFETIME(ANSBoardUnit, SourceCardInstanceId);
    DOREPLIFETIME(ANSBoardUnit, FormationIndex);
    DOREPLIFETIME(ANSBoardUnit, FormationCount);
    DOREPLIFETIME(ANSBoardUnit, VisualRow);
    DOREPLIFETIME(ANSBoardUnit, VisualColumn);
    DOREPLIFETIME(ANSBoardUnit, Health);
    DOREPLIFETIME(ANSBoardUnit, MaxHealth);
    DOREPLIFETIME(ANSBoardUnit, bAlive);
    DOREPLIFETIME(ANSBoardUnit, SpecializationId);
    DOREPLIFETIME(ANSBoardUnit, bSpecializationChosen);
    DOREPLIFETIME(ANSBoardUnit, OwnerPlayerIndex);
    DOREPLIFETIME(ANSBoardUnit, FactionTheme);
}

void ANSBoardUnit::InitializeUnit(const ENSBoardUnitKind NewKind, const ENSBoardUnitTeam NewTeam,
    const int32 NewRow, const int32 NewColumn, const int32 NewVariant, const int32 NewLevel,
    const int32 NewStackCount, const FName NewVisualId, const ENSCardAbility NewAbility,
    const FGuid NewSourceCardInstanceId, const FName NewCardId,
    const FName NewSpecializationId, const bool bNewSpecializationChosen)
{
    Kind = NewKind;
    CombatEntityCategory = ENSCombatEntityCategory::RosterUnit;
    Team = NewTeam;
    GridRow = FMath::Clamp(NewRow, 0, NSBoardGrid::Rows - 1);
    GridColumn = FMath::Clamp(NewColumn, 0, NSBoardGrid::TotalColumns - 1);
    Variant = FMath::Clamp(NewVariant, 1, 10);
    UnitLevel = FMath::Clamp(NewLevel, 1, 4);
    StackCount = Kind == ENSBoardUnitKind::Soldier ? FMath::Max(1, NewStackCount) : 1;
    Ability = NewAbility;
    CardId = NewCardId;
    OwnerPlayerIndex = Team == ENSBoardUnitTeam::Player ? 0 : 1;
    FactionTheme = ENSDeckTheme::None;
    // Valores presentes em snapshots antigos sao deliberadamente ignorados.
    // Especializacoes NV3 nao fazem parte do modelo atual de unidade.
    static_cast<void>(NewSpecializationId);
    static_cast<void>(bNewSpecializationChosen);
    SpecializationId = NAME_None;
    bSpecializationChosen = false;
    // Toda entidade apresentavel precisa compartilhar a mesma identidade entre
    // estado e eventos. Guerreiros trazem o GUID da carta; soldados recebem um
    // GUID autoritativo uma unica vez e ele e replicado como o campo existente.
    SourceCardInstanceId = NewSourceCardInstanceId.IsValid()
        ? NewSourceCardInstanceId : FGuid::NewGuid();
    CombatRandomSeed = HashCombine(GetTypeHash(CardId),
        HashCombine(GetTypeHash(GridRow), GetTypeHash(GridColumn))) & 0x7fffffff;
    CombatRandom.Initialize(FMath::Max(1, CombatRandomSeed));
    if (const UGameInstance* GameInstance = GetGameInstance())
    {
        if (const UNSCardCatalogSubsystem* Catalog = GameInstance->GetSubsystem<UNSCardCatalogSubsystem>())
        {
            if (const FNSCardDefinition* Definition = Catalog->FindCard(CardId))
            {
                CombatRole = Definition->CombatRole;
                FactionTheme = Definition->Deck;
            }
        }
    }
    if (!NewVisualId.IsNone())
    {
        VisualId = NewVisualId;
    }
    else if (Kind == ENSBoardUnitKind::Soldier)
    {
        VisualId = FName(TEXT("unit_base_soldier"));
    }
    else if (Kind == ENSBoardUnitKind::Enemy)
    {
        VisualId = FName(*FString::Printf(TEXT("unit_enemy_%d"), Variant));
    }
    else
    {
        VisualId = FName(*FString::Printf(TEXT("unit_warrior_%d"), Variant));
    }
    VisualRow = static_cast<float>(GridRow);
    VisualColumn = static_cast<float>(GridColumn);
    RebuildPermanentModifiers();
    GameplayV2StatModifiers.Reset();
    Health = GetMaxHealth();
    bAlive = true;
    bInCombat = false;
    SetActorTickEnabled(false);
    if (VisualComponent) VisualComponent->RefreshDefinition();
    if (PrimitiveVisualComponent) PrimitiveVisualComponent->SyncPresentationNow();
}

bool ANSBoardUnit::UpgradeToLevel(const int32 NewLevel)
{
    if (bForceNextUpgradeFailureForTest)
    {
        bForceNextUpgradeFailureForTest = false;
        return false;
    }
    if (Kind != ENSBoardUnitKind::Warrior || NewLevel != UnitLevel + 1 || NewLevel > 4)
    {
        return false;
    }
    UnitLevel = NewLevel;
    RebuildPermanentModifiers();
    Health = GetMaxHealth();
    bAlive = true;
    EmitVisualGameplayEvent(ENSVisualGameplayEventType::Evolved,
        static_cast<float>(UnitLevel), TEXT("WarriorLevel"));
    return true;
}

bool ANSBoardUnit::ChooseSpecialization(const FName NewSpecializationId)
{
    // Ponto de compatibilidade para chamadas de build/salvamento antigas.
    // A unidade nao deve reter nem receber um ramo de especializacao.
    SpecializationId = NAME_None;
    bSpecializationChosen = false;
    UE_LOG(LogTemp, Verbose, TEXT("SPECIALIZATION_RETIRED: Unit=%s Requested=%s"),
        *GetName(), *NewSpecializationId.ToString());
    return false;
}

void ANSBoardUnit::RestoreLevelForTransaction(const int32 PreviousLevel)
{
    UnitLevel = FMath::Clamp(PreviousLevel, 1, 4);
    // Reaplica exclusivamente os atributos lineares e buffs permanentes.
    RebuildPermanentModifiers();
}

void ANSBoardUnit::SetGridCell(const int32 NewRow, const int32 NewColumn)
{
    GridRow = FMath::Clamp(NewRow, 0, NSBoardGrid::Rows - 1);
    GridColumn = FMath::Clamp(NewColumn, 0, NSBoardGrid::TotalColumns - 1);
    const FVector2D Offset = GetFormationOffset();
    VisualRow = static_cast<float>(GridRow) + Offset.Y;
    VisualColumn = static_cast<float>(GridColumn) + Offset.X;
    NotifyLogicalCellChanged(true);
}

void ANSBoardUnit::SetCombatCoordinator(UNSCombatCoordinatorComponent* Coordinator)
{
    CombatCoordinator = Coordinator;
}

void ANSBoardUnit::SetCombatEntityCategory(
    const ENSCombatEntityCategory NewCategory)
{
    if (!HasAuthority() || bInCombat) return;
    CombatEntityCategory = NewCategory;
}

bool ANSBoardUnit::SetTransientCombatSpawnPosition(
    const FVector2D& NewPosition)
{
    if (!HasAuthority() || bInCombat ||
        CombatEntityCategory != ENSCombatEntityCategory::NonRosterSummon)
    {
        return false;
    }
    VisualColumn = FMath::Clamp(NewPosition.X, 0.0f,
        static_cast<float>(NSBoardGrid::TotalColumns - 1));
    VisualRow = FMath::Clamp(NewPosition.Y, 0.0f,
        static_cast<float>(NSBoardGrid::Rows - 1));
    NotifyLogicalCellChanged(true);
    return true;
}

void ANSBoardUnit::ConfigureFormation(const int32 NewFormationIndex, const int32 NewFormationCount)
{
    FormationCount = FMath::Max(1, NewFormationCount);
    FormationIndex = FMath::Clamp(NewFormationIndex, 0, FormationCount - 1);
    const FVector2D Offset = GetFormationOffset();
    VisualColumn = static_cast<float>(GridColumn) + Offset.X;
    VisualRow = static_cast<float>(GridRow) + Offset.Y;
    NotifyLogicalCellChanged(true);
}

void ANSBoardUnit::NotifyLogicalCellChanged(const bool bForce)
{
    const int32 LogicalRow = FMath::Clamp(FMath::RoundToInt(VisualRow),
        0, NSBoardGrid::Rows - 1);
    const int32 LogicalColumn = FMath::Clamp(FMath::RoundToInt(VisualColumn),
        0, NSBoardGrid::TotalColumns - 1);
    const bool bChanged = LogicalRow != LastNotifiedVisualRow ||
        LogicalColumn != LastNotifiedVisualColumn;
    LastNotifiedVisualRow = LogicalRow;
    LastNotifiedVisualColumn = LogicalColumn;
    if (!CombatCoordinator.IsValid()) return;
    if (bForce)
    {
        CombatCoordinator->NotifyUnitMoved(this);
        if (bInCombat) CombatCoordinator->NotifyUnitLogicalCellChanged(this);
        return;
    }
    if (bChanged) CombatCoordinator->NotifyUnitLogicalCellChanged(this);
    CombatCoordinator->NotifyUnitPositionChanged(this);
}

FVector2D ANSBoardUnit::GetFormationOffset() const
{
    if (FormationCount <= 1) return FVector2D::ZeroVector;
    const float Angle = -HALF_PI + (2.0f * PI * static_cast<float>(FormationIndex) /
        static_cast<float>(FormationCount));
    const float HorizontalRadius = FormationCount >= 6 ? 0.25f : 0.22f;
    const float VerticalRadius = FormationCount >= 6 ? 0.28f : 0.23f;
    return FVector2D(FMath::Cos(Angle) * HorizontalRadius,
        FMath::Sin(Angle) * VerticalRadius);
}

void ANSBoardUnit::SetBaseStatMultiplier(const float NewMultiplier)
{
    if (Kind != ENSBoardUnitKind::Soldier) return;
    BaseStatMultiplier = FMath::Max(0.1f, NewMultiplier);
    ConfigureStats();
    Health = GetMaxHealth();
}

void ANSBoardUnit::SetStackCount(const int32 NewStackCount, const bool bRestoreHealth)
{
    if (Kind != ENSBoardUnitKind::Soldier)
    {
        return;
    }

    const float PreviousMaxHealth = GetMaxHealth();
    const float PreviousHealthRatio = PreviousMaxHealth > 0.0f
        ? Health / PreviousMaxHealth : 1.0f;
    StackCount = FMath::Max(1, NewStackCount);
    ConfigureStats();
    const float NewMaxHealth = GetMaxHealth();
    Health = bRestoreHealth ? NewMaxHealth : FMath::Clamp(
        NewMaxHealth * PreviousHealthRatio, 0.0f, NewMaxHealth);
    bAlive = Health > 0.0f;
}

int32 ANSBoardUnit::GetActiveMemberCount() const
{
    if (!bAlive)
    {
        return 0;
    }
    if (Kind != ENSBoardUnitKind::Soldier)
    {
        return 1;
    }
    return FMath::Clamp(FMath::CeilToInt(Health / FMath::Max(1.0f, MemberMaxHealth)), 1, StackCount);
}

int32 ANSBoardUnit::GetCombatUnitCount() const
{
    return GetActiveMemberCount();
}

void ANSBoardUnit::BeginAutoCombat()
{
    FNSVisualEffectScope PresentationScope(this);
    if (!bAlive)
    {
        return;
    }

    bInCombat = true;
    LastNotifiedVisualRow = FMath::Clamp(FMath::RoundToInt(VisualRow),
        0, NSBoardGrid::Rows - 1);
    LastNotifiedVisualColumn = FMath::Clamp(FMath::RoundToInt(VisualColumn),
        0, NSBoardGrid::TotalColumns - 1);
    SetActorTickEnabled(true);
    bMovedDuringCombat = false;
    bAttackedDuringCombat = false;
    CombatRandom.Initialize(FMath::Max(1, CombatRandomSeed));
    ActiveCombatAttackMultiplier = PendingCombatAttackMultiplier;
    PendingCombatAttackMultiplier = 1.0f;
    AttackCooldown = CombatRandom.FRandRange(0.0f, 0.18f);
    CombatAttackCount = 0;
    CombatDamageDealt = 0.0f;
    CombatDamageReceived = 0.0f;
    CombatHealingDone = 0.0f;
    CombatEliminations = 0;
    bReviveConsumed = false;
    CombatRangeMultiplier = 1.0f;
    CombatRangeDebuffRemaining = 0.0f;
    // Nenhum estado de atacante/defensor pode vazar de snapshots legados.
    ControlResistanceRemaining = 0.0f;
    ControlDurationMultiplier = 1.0f;
    TargetMarkDamageTakenMultiplier = 1.0f;
    TargetMarkRemaining = 0.0f;
    AbilityCombatDamageMultiplier = 1.0f;
    AbilityCombatDamageRemaining = 0.0f;
    ArthurKillDamageMultiplier = 1.0f;
    CurrentTarget.Reset();
    ForcedTauntTarget.Reset();
    if (StatusEffectComponent) StatusEffectComponent->OnCombatStart();
    if (ManaComponent) ManaComponent->BeginCombat();

    if (Ability == ENSCardAbility::RoundTableGawainSolar)
    {
        AbilityCombatDamageMultiplier = GetAbilityParameter(TEXT("solar_damage_multiplier"), 1.12f);
        AbilityCombatDamageRemaining = GetAbilityParameter(TEXT("solar_duration"), 3.0f);
        ApplyTemporaryBuff(GetAbilityParameter(TEXT("solar_move_multiplier"), 1.05f),
            1.0f / FMath::Max(0.1f,
                GetAbilityParameter(TEXT("solar_attack_speed_multiplier"), 1.08f)),
            AbilityCombatDamageRemaining);
        if (UNSVisualEffectSubsystem* Effects = GetWorld()
            ? GetWorld()->GetSubsystem<UNSVisualEffectSubsystem>() : nullptr)
            Effects->EmitNamed(TEXT("camelot_solar_oath"), ENSVisualEffectType::Buff,
                FVector2D(VisualColumn, VisualRow), FVector2D(VisualColumn, VisualRow),
                0.64f, 0.0f, AbilityCombatDamageMultiplier);
    }
    else if (Ability == ENSCardAbility::RoundTableTableGuardian && CombatCoordinator.IsValid())
    {
        TArray<ANSBoardUnit*> Allies;
        CombatCoordinator->GetAllies(this, Allies);
        const float GuardRadius = GetAbilityParameter(TEXT("guardian_radius"), 1.25f);
        const float ShieldAmount = GetAbilityParameter(TEXT("guardian_shield_amount"), 7.0f) *
            static_cast<float>(UnitLevel);
        for (ANSBoardUnit* Ally : Allies)
            if (Ally && Ally->IsUnitAlive() &&
                FVector2D::Distance(FVector2D(VisualColumn, VisualRow),
                    FVector2D(Ally->GetVisualColumn(), Ally->GetVisualRow())) <= GuardRadius)
                Ally->ApplyShield(ShieldAmount);
        if (UNSVisualEffectSubsystem* Effects = GetWorld()
            ? GetWorld()->GetSubsystem<UNSVisualEffectSubsystem>() : nullptr)
            Effects->EmitNamed(TEXT("camelot_table_guard"), ENSVisualEffectType::Shield,
                FVector2D(VisualColumn, VisualRow), FVector2D(VisualColumn, VisualRow),
                0.68f, 0.0f, ShieldAmount / 7.0f);
    }
    else if ((Ability == ENSCardAbility::PowerfulFamilyDonCommand ||
        Ability == ENSCardAbility::PowerfulFamilyBodyguardIntercept) && CombatCoordinator.IsValid())
    {
        TArray<ANSBoardUnit*> Allies;
        CombatCoordinator->GetAllies(this, Allies);
        const float Radius = GetAbilityParameter(TEXT("aura_radius"),
            GetAbilityParameter(TEXT("guard_radius"), 1.25f));
        const float ShieldAmount = GetAbilityParameter(TEXT("leader_shield"),
            GetAbilityParameter(TEXT("shield_amount"), 10.0f)) *
            FMath::Sqrt(static_cast<float>(UnitLevel));
        for (ANSBoardUnit* Ally : Allies)
            if (Ally && Ally->IsUnitAlive() &&
                FVector2D::Distance(FVector2D(VisualColumn, VisualRow),
                    FVector2D(Ally->GetVisualColumn(), Ally->GetVisualRow())) <= Radius)
                Ally->ApplyShield(ShieldAmount);
        if (UNSVisualEffectSubsystem* Effects = GetWorld()
            ? GetWorld()->GetSubsystem<UNSVisualEffectSubsystem>() : nullptr)
            Effects->EmitNamed(Ability == ENSCardAbility::PowerfulFamilyDonCommand
                    ? TEXT("family_don_command") : TEXT("family_bodyguard_cover"),
                ENSVisualEffectType::Shield, FVector2D(VisualColumn, VisualRow),
                FVector2D(VisualColumn, VisualRow), 0.64f, 0.0f, Radius);
    }
}

void ANSBoardUnit::EndAutoCombat()
{
    bInCombat = false;
    CurrentTarget.Reset();
    ForcedTauntTarget.Reset();
    ForcedMovementRemaining = 0.0f;
    ForcedMovementSpeed = 0.0f;
    ClearGameplayV2TimedStatModifiers();
    SetActorTickEnabled(false);
    if (StatusEffectComponent) StatusEffectComponent->OnCombatEnd();
    if (ManaComponent) ManaComponent->EndCombat();
}

void ANSBoardUnit::ResetForPreparation()
{
    ClearAllGameplayV2StatModifiers();
    // Expiring a timed Shield can subtract only its own remaining contribution.
    // Clear it before rebuilding permanent/preparation shield values.
    if (StatusEffectComponent) StatusEffectComponent->OnCombatEnd();
    const FVector2D Offset = GetFormationOffset();
    VisualRow = static_cast<float>(GridRow) + Offset.Y;
    VisualColumn = static_cast<float>(GridColumn) + Offset.X;
    LastNotifiedVisualRow = FMath::Clamp(FMath::RoundToInt(VisualRow),
        0, NSBoardGrid::Rows - 1);
    LastNotifiedVisualColumn = FMath::Clamp(FMath::RoundToInt(VisualColumn),
        0, NSBoardGrid::TotalColumns - 1);
    Health = GetMaxHealth();
    bAlive = true;
    bInCombat = false;
    SetActorTickEnabled(false);
    bMovedDuringCombat = false;
    bAttackedDuringCombat = false;
    Shield = PermanentShieldBonus;
    if (Ability == ENSCardAbility::KhepriScarab)
        Shield += GetMaxHealth() * GetAbilityParameter(TEXT("shield_ratio"), 0.12f);
    CombatAttackCount = 0;
    bReviveConsumed = false;
    TemporaryMoveMultiplier = 1.0f;
    TemporaryAttackIntervalMultiplier = 1.0f;
    TemporaryBuffRemaining = 0.0f;
    TemporaryHealthDrainPerSecond = 0.0f;
    CombatMoveMultiplier = 1.0f;
    CombatAttackIntervalMultiplier = 1.0f;
    CombatDebuffRemaining = 0.0f;
    CombatRangeMultiplier = 1.0f;
    CombatRangeDebuffRemaining = 0.0f;
    TargetMarkDamageTakenMultiplier = 1.0f;
    TargetMarkRemaining = 0.0f;
    RootRemaining = 0.0f;
    ControlResistanceRemaining = 0.0f;
    ControlDurationMultiplier = 1.0f;
    ForcedMovementRemaining = 0.0f;
    ActiveCombatAttackMultiplier = 1.0f;
    AbilityCombatDamageMultiplier = 1.0f;
    AbilityCombatDamageRemaining = 0.0f;
    ArthurKillDamageMultiplier = 1.0f;
    CurrentTarget.Reset();
    ForcedTauntTarget.Reset();
    if (ManaComponent) ManaComponent->ResetForPreparation();
    if (PrimitiveVisualComponent)
        PrimitiveVisualComponent->ResetTransientCombatPresentation();
}

void ANSBoardUnit::ReceiveUnitDamage(const float Damage, ANSBoardUnit* DamageSource,
    const bool bCritical)
{
    if (!bAlive || Damage <= 0.0f || !DamageSource || DamageSource->GetUnitTeam() == Team)
    {
        return;
    }

    const float DurabilityBefore = Health + Shield;
    const bool bWasAlive = bAlive;
    ApplyDamageInternal(Damage, true, bCritical);
    const float AppliedDamage = FMath::Max(0.0f, DurabilityBefore - (Health + Shield));
    CombatDamageReceived += AppliedDamage;
    DamageSource->CombatDamageDealt += AppliedDamage;
    if (AppliedDamage > 0.0f && CombatCoordinator.IsValid())
        CombatCoordinator->NotifyDamage(DamageSource, this, AppliedDamage);
    if (bWasAlive && !bAlive)
    {
        if (IsRosterSystemParticipant())
            ++DamageSource->CombatEliminations;
        if (CombatCoordinator.IsValid()) CombatCoordinator->NotifyUnitDied(this, DamageSource);
    }
}

void ANSBoardUnit::ReceiveStatusDamage(const float Damage, AActor* StatusSource)
{
    if (!bAlive || Damage <= 0.0f) return;
    ANSBoardUnit* SourceUnit = Cast<ANSBoardUnit>(StatusSource);
    const float DurabilityBefore = Health + Shield;
    const bool bWasAlive = bAlive;
    ApplyDamageInternal(Damage, false, false);
    const float AppliedDamage = FMath::Max(0.0f, DurabilityBefore - (Health + Shield));
    CombatDamageReceived += AppliedDamage;
    if (StatusEffectComponent) StatusEffectComponent->OnDamageReceived(AppliedDamage);
    if (SourceUnit)
    {
        SourceUnit->CombatDamageDealt += AppliedDamage;
        if (SourceUnit->StatusEffectComponent)
            SourceUnit->StatusEffectComponent->OnDamageDealt(AppliedDamage);
    }
    if (AppliedDamage > 0.0f && CombatCoordinator.IsValid())
        CombatCoordinator->NotifyDamage(SourceUnit, this, AppliedDamage, true);
    if (bWasAlive && !bAlive)
    {
        if (SourceUnit && IsRosterSystemParticipant())
            ++SourceUnit->CombatEliminations;
        if (CombatCoordinator.IsValid()) CombatCoordinator->NotifyUnitDied(this, SourceUnit);
    }
}

float ANSBoardUnit::ReceiveV2ActionDamage(const float RawDamage,
    ANSBoardUnit* DamageSource, const bool bCritical, const float MaxDefenseReduction,
    const ENSGameplayV2DamageKind DamageKind, const float DefenseIgnoreFraction)
{
    if (!bAlive || RawDamage <= 0.0f || !DamageSource || DamageSource->Team == Team) return 0.0f;
    const float DurabilityBefore = Health + Shield;
    const bool bWasAlive = bAlive;
    ApplyDamageInternal(RawDamage, true, bCritical, -1.0f,
        MaxDefenseReduction, DefenseIgnoreFraction);
    const float AppliedDamage = FMath::Max(0.0f, DurabilityBefore - (Health + Shield));
    CombatDamageReceived += AppliedDamage;
    DamageSource->CombatDamageDealt += AppliedDamage;
    if (AppliedDamage > 0.0f && CombatCoordinator.IsValid())
        CombatCoordinator->NotifyDamage(DamageSource, this, AppliedDamage);
    if (bWasAlive && !bAlive)
    {
        if (IsRosterSystemParticipant())
            ++DamageSource->CombatEliminations;
        if (CombatCoordinator.IsValid()) CombatCoordinator->NotifyUnitDied(this, DamageSource);
    }
    if (StatusEffectComponent) StatusEffectComponent->OnDamageReceived(AppliedDamage);
    if (DamageSource->StatusEffectComponent)
        DamageSource->StatusEffectComponent->OnDamageDealt(AppliedDamage);
    const bool bDirectGameplayV2Hit = DamageKind == ENSGameplayV2DamageKind::BasicAttack ||
        DamageKind == ENSGameplayV2DamageKind::Special;
    if (AppliedDamage > 0.0f && bDirectGameplayV2Hit && ManaComponent)
        ManaComponent->NotifyDirectHitTaken(AppliedDamage);
    if (AppliedDamage > 0.0f &&
        DamageKind == ENSGameplayV2DamageKind::BasicAttack &&
        DamageSource->ManaComponent)
    {
        DamageSource->ManaComponent->NotifyBasicAttackApplied(AppliedDamage);
    }
    return AppliedDamage;
}

float ANSBoardUnit::DealGameplayV2SpecialDamage(ANSBoardUnit* Target,
    const float RawDamage, const bool bCanCritical,
    const float DefenseIgnoreFraction)
{
    if (!Target || !Target->IsUnitAlive() || !IsUnitAlive() ||
        Target->GetUnitTeam() == Team || RawDamage <= 0.0f) return 0.0f;
    const FNSResolvedUnitStats Stats = GetResolvedStats();
    const bool bCritical = bCanCritical &&
        CombatRandom.FRand() < Stats.CriticalChance;
    const float ResolvedDamage = NSCombatV2::ResolveCriticalDamage(RawDamage,
        bCritical, Stats.CriticalDamage);
    const UGameInstance* GameInstance = GetGameInstance();
    const UNSCardCatalogSubsystem* Catalog = GameInstance
        ? GameInstance->GetSubsystem<UNSCardCatalogSubsystem>() : nullptr;
    const float MaxDefense = Catalog
        ? Catalog->GetBalance().MaxDefenseReduction : 0.80f;
    const float Applied = Target->ReceiveV2ActionDamage(ResolvedDamage, this,
        bCritical, MaxDefense, ENSGameplayV2DamageKind::Special,
        DefenseIgnoreFraction);
    if (bCritical && Applied > 0.0f && StatusEffectComponent)
        StatusEffectComponent->OnCritical();
    return Applied;
}

void ANSBoardUnit::ApplyDamageInternal(float Damage, const bool bApplyDirectDefense,
    const bool bCritical, const float LegacyPresentationDamage,
    const float MaxDefenseReduction, const float DefenseIgnoreFraction)
{
    FNSVisualEffectScope PresentationScope(this);
    const float DurabilityBefore = Health + Shield;
    // Every ordinary, special and periodic damage source converges here.
    // Vulnerable therefore has one configurable, expiring incoming-damage
    // rule and cannot drift between individual abilities.
    if (StatusEffectComponent)
        Damage *= StatusEffectComponent->GetIncomingDamageMultiplier();
    if (bApplyDirectDefense)
    {
        if (TargetMarkRemaining > 0.0f)
            Damage *= TargetMarkDamageTakenMultiplier;

        bool bDefensiveAbilityApplied = false;
        if (Ability == ENSCardAbility::MedjayBaseGuard &&
            VisualColumn <= GetAbilityParameter(TEXT("base_guard_columns"), 1.5f))
        {
            Damage *= 1.0f - GetAbilityParameter(
                TEXT("base_damage_reduction"), 0.28f);
            bDefensiveAbilityApplied = true;
        }
        else if (Ability == ENSCardAbility::KeyGuard)
        {
            Damage *= 1.0f - GetAbilityParameter(TEXT("damage_reduction"), 0.18f);
            bDefensiveAbilityApplied = true;
        }
        else if (Ability == ENSCardAbility::RoundTableBlackKnight)
        {
            Damage *= 1.0f - GetAbilityParameter(TEXT("damage_reduction"), 0.14f);
            bDefensiveAbilityApplied = true;
        }
        else if (Ability == ENSCardAbility::PowerfulFamilyBodyguardIntercept)
        {
            Damage *= 1.0f - GetAbilityParameter(TEXT("damage_reduction"), 0.10f);
            bDefensiveAbilityApplied = true;
        }
        if (bDefensiveAbilityApplied)
        {
            if (UNSVisualEffectSubsystem* Effects = GetWorld()
                ? GetWorld()->GetSubsystem<UNSVisualEffectSubsystem>() : nullptr)
            {
                Effects->EmitNamed(Ability == ENSCardAbility::KeyGuard
                        ? TEXT("key_guard_defense_flash")
                        : Ability == ENSCardAbility::RoundTableBlackKnight
                            ? TEXT("camelot_black_ward")
                            : Ability == ENSCardAbility::PowerfulFamilyBodyguardIntercept
                                ? TEXT("family_bodyguard_cover")
                                : TEXT("medjay_defense_flash"),
                    ENSVisualEffectType::Shield,
                    FVector2D(VisualColumn, VisualRow),
                    FVector2D(VisualColumn, VisualRow), 0.36f);
            }
        }

        Damage *= SynergyDamageTakenMultiplier;
        if (CombatDesignVersion == ENSCombatDesignVersion::ModularV2)
        {
            const float StatusDefense = StatusEffectComponent
                ? StatusEffectComponent->GetDefenseBonus() : 0.0f;
            float MaxDefense = MaxDefenseReduction;
            if (MaxDefense < 0.0f)
            {
                const UGameInstance* GameInstance = GetGameInstance();
                const UNSCardCatalogSubsystem* Catalog = GameInstance
                    ? GameInstance->GetSubsystem<UNSCardCatalogSubsystem>() : nullptr;
                MaxDefense = Catalog
                    ? Catalog->GetBalance().MaxDefenseReduction : 0.80f;
            }
            const FNSGameplayV2StatModifier GameplayModifier =
                ResolveGameplayV2StatModifier();
            const float ResolvedDefense =
                (DefenseV2 + PermanentDefenseBonus + StatusDefense +
                    GameplayModifier.DefenseBonus) *
                (1.0f - FMath::Clamp(DefenseIgnoreFraction, 0.0f, 1.0f));
            Damage = NSCombatV2::ResolveDamageAfterDefense(Damage,
                ResolvedDefense,
                MaxDefense);
        }
        else
        {
            const float StatusDefense = StatusEffectComponent
                ? StatusEffectComponent->GetDefenseBonus() : 0.0f;
            Damage *= 1.0f - FMath::Clamp(
                PermanentDefenseBonus + StatusDefense, 0.0f, 0.85f);
        }
    }
    const float Absorbed = FMath::Min(Shield, Damage);
    Shield -= Absorbed;
    if (StatusEffectComponent && Absorbed > 0.0f)
        StatusEffectComponent->OnShieldAbsorbed(Absorbed);
    Damage -= Absorbed;
    Health = FMath::Max(0.0f, Health - Damage);
    if (UNSVisualEffectSubsystem* Effects = GetWorld()
        ? GetWorld()->GetSubsystem<UNSVisualEffectSubsystem>() : nullptr)
        Effects->EmitNamed(TEXT("hit_feedback"), ENSVisualEffectType::Impact,
            FVector2D(VisualColumn, VisualRow), FVector2D(VisualColumn, VisualRow), 0.24f);
    const float AppliedDamage = FMath::Max(0.0f, DurabilityBefore - (Health + Shield));
    const float PresentationDamage = LegacyPresentationDamage >= 0.0f
        ? LegacyPresentationDamage : AppliedDamage;
    EmitVisualGameplayEvent(ENSVisualGameplayEventType::DamageReceived, PresentationDamage,
        bCritical ? TEXT("Critical") : FString());
    if (Health <= 0.0f)
    {
        if (Ability == ENSCardAbility::KhepriScarab && !bReviveConsumed)
        {
            bReviveConsumed = true;
            Health = GetMaxHealth() *
                GetAbilityParameter(TEXT("revive_health_ratio"), 0.28f);
            bAlive = true;
            if (UNSVisualEffectSubsystem* Effects = GetWorld()
                ? GetWorld()->GetSubsystem<UNSVisualEffectSubsystem>() : nullptr)
                Effects->EmitNamed(TEXT("shield_gain"), ENSVisualEffectType::Shield,
                    FVector2D(VisualColumn, VisualRow), FVector2D(VisualColumn, VisualRow), 0.72f);
            return;
        }
        bAlive = false;
        bInCombat = false;
        SetActorTickEnabled(false);
        if (StatusEffectComponent) StatusEffectComponent->OnOwnerDeath();
        CurrentTarget.Reset();
        ForcedTauntTarget.Reset();
        if (UNSVisualEffectSubsystem* Effects = GetWorld()
            ? GetWorld()->GetSubsystem<UNSVisualEffectSubsystem>() : nullptr)
            Effects->EmitNamed(TEXT("unit_death"), ENSVisualEffectType::Death,
                FVector2D(VisualColumn, VisualRow), FVector2D(VisualColumn, VisualRow), 0.78f);
        EmitVisualGameplayEvent(ENSVisualGameplayEventType::Died);
    }
}

void ANSBoardUnit::ResetSynergyModifiers()
{
    SynergyDamageMultiplier = 1.0f;
    SynergyDamageTakenMultiplier = 1.0f;
    SynergyAttackIntervalMultiplier = 1.0f;
    SynergyHealMultiplier = 1.0f;
    SynergyCritChanceBonus = 0.0f;
    SynergyPushMultiplier = 1.0f;
    ActiveSynergySources.Reset();
}

void ANSBoardUnit::AddSynergyModifier(const FName Source, const float DamageMultiplier,
    const float DamageTakenMultiplier, const float AttackIntervalMultiplier,
    const float HealMultiplier, const float CritChanceBonus, const float PushMultiplier)
{
    if (Source.IsNone() || ActiveSynergySources.Contains(Source)) return;
    ActiveSynergySources.Add(Source);
    SynergyDamageMultiplier *= FMath::Max(0.1f, DamageMultiplier);
    SynergyDamageTakenMultiplier *= FMath::Max(0.1f, DamageTakenMultiplier);
    SynergyAttackIntervalMultiplier *= FMath::Max(0.1f, AttackIntervalMultiplier);
    SynergyHealMultiplier *= FMath::Max(0.1f, HealMultiplier);
    SynergyCritChanceBonus += FMath::Max(0.0f, CritChanceBonus);
    SynergyPushMultiplier *= FMath::Max(0.1f, PushMultiplier);
}

void ANSBoardUnit::ConfigureGameplayV2Ownership(const int32 InOwnerPlayerIndex,
    const ENSDeckTheme InFactionTheme)
{
    if (!HasAuthority()) return;
    OwnerPlayerIndex = InOwnerPlayerIndex;
    FactionTheme = InFactionTheme;
}

FNSGameplayV2StatModifier ANSBoardUnit::ResolveGameplayV2StatModifier(
    const FString& ExcludedSourcePrefix) const
{
    FNSGameplayV2StatModifier Result;
    TArray<FName> Sources;
    GameplayV2StatModifiers.GetKeys(Sources);
    Sources.Sort([](const FName& A, const FName& B)
    {
        return A.LexicalLess(B);
    });
    for (const FName SourceId : Sources)
    {
        if (!ExcludedSourcePrefix.IsEmpty() &&
            SourceId.ToString().StartsWith(ExcludedSourcePrefix,
                ESearchCase::CaseSensitive))
        {
            continue;
        }
        const FNSGameplayV2StatModifier* Entry = GameplayV2StatModifiers.Find(SourceId);
        if (!Entry) continue;
        const FNSGameplayV2StatModifier Modifier = Entry->Sanitized();
        Result.MaxHealthMultiplier *= Modifier.MaxHealthMultiplier;
        Result.AttackMultiplier *= Modifier.AttackMultiplier;
        Result.DefenseBonus += Modifier.DefenseBonus;
        Result.AttackSpeedMultiplier *= Modifier.AttackSpeedMultiplier;
        Result.MoveSpeedMultiplier *= Modifier.MoveSpeedMultiplier;
        Result.AttackRangeBonus += Modifier.AttackRangeBonus;
        Result.CriticalChanceBonus += Modifier.CriticalChanceBonus;
        Result.CriticalDamageMultiplier *= Modifier.CriticalDamageMultiplier;
        Result.LifeStealBonus += Modifier.LifeStealBonus;
    }
    return Result;
}

float ANSBoardUnit::ResolveGameplayV2MaxHealth() const
{
    return FMath::Max(1.0f, MaxHealth *
        ResolveGameplayV2StatModifier().MaxHealthMultiplier);
}

float ANSBoardUnit::GetMaxHealth() const
{
    return ResolveGameplayV2MaxHealth();
}

bool ANSBoardUnit::IsTargetableByEnemy() const
{
    return bAlive && (!StatusEffectComponent ||
        !StatusEffectComponent->IsInvisible());
}

void ANSBoardUnit::InvalidateCurrentTarget(const ANSBoardUnit* InvalidTarget)
{
    if (!HasAuthority() || !InvalidTarget) return;
    bool bInvalidated = false;
    if (CurrentTarget.Get() == InvalidTarget)
    {
        CurrentTarget.Reset();
        bInvalidated = true;
    }
    if (ForcedTauntTarget.Get() == InvalidTarget)
    {
        ForcedTauntTarget.Reset();
        bInvalidated = true;
    }
    if (!bInvalidated || !bInCombat || !bAlive) return;
    CurrentTarget = CombatDesignVersion == ENSCombatDesignVersion::ModularV2
        ? FindCombatV2Target() : FindNearestEnemy();
}

bool ANSBoardUnit::SetGameplayV2StatModifier(const FName SourceId,
    const FNSGameplayV2StatModifier& Modifier)
{
    if (!HasAuthority() || SourceId.IsNone()) return false;
    const float PreviousMaxHealth = GetMaxHealth();
    const float PreviousRatio = PreviousMaxHealth > 0.0f
        ? Health / PreviousMaxHealth : 1.0f;
    GameplayV2StatModifiers.Add(SourceId, Modifier.Sanitized());
    Health = FMath::Clamp(PreviousRatio * GetMaxHealth(), 0.0f, GetMaxHealth());
    return true;
}

bool ANSBoardUnit::SetGameplayV2TimedStatModifier(const FName SourceId,
    const FNSGameplayV2StatModifier& Modifier, const float Duration)
{
    if (Duration <= 0.0f || !SetGameplayV2StatModifier(SourceId, Modifier))
        return false;
    GameplayV2TimedStatModifierDurations.Add(SourceId, Duration);
    return true;
}

bool ANSBoardUnit::ClearGameplayV2StatModifier(const FName SourceId)
{
    if (!HasAuthority() || SourceId.IsNone() ||
        !GameplayV2StatModifiers.Contains(SourceId)) return false;
    const float PreviousMaxHealth = GetMaxHealth();
    const float PreviousRatio = PreviousMaxHealth > 0.0f
        ? Health / PreviousMaxHealth : 1.0f;
    GameplayV2StatModifiers.Remove(SourceId);
    GameplayV2TimedStatModifierDurations.Remove(SourceId);
    Health = FMath::Clamp(PreviousRatio * GetMaxHealth(), 0.0f, GetMaxHealth());
    return true;
}

void ANSBoardUnit::ClearAllGameplayV2StatModifiers()
{
    if (!HasAuthority()) return;
    if (GameplayV2StatModifiers.IsEmpty())
    {
        GameplayV2TimedStatModifierDurations.Reset();
        return;
    }
    const float PreviousMaxHealth = GetMaxHealth();
    const float PreviousRatio = PreviousMaxHealth > 0.0f
        ? Health / PreviousMaxHealth : 1.0f;
    GameplayV2StatModifiers.Reset();
    GameplayV2TimedStatModifierDurations.Reset();
    Health = FMath::Clamp(PreviousRatio * GetMaxHealth(), 0.0f, GetMaxHealth());
}

int32 ANSBoardUnit::ClearGameplayV2StatModifiersBySourcePrefix(
    const FString& SourcePrefix)
{
    if (!HasAuthority() || SourcePrefix.IsEmpty()) return 0;
    TArray<FName> Sources;
    GameplayV2StatModifiers.GetKeys(Sources);
    int32 Cleared = 0;
    for (const FName SourceId : Sources)
    {
        if (SourceId.ToString().StartsWith(SourcePrefix,
            ESearchCase::CaseSensitive) && ClearGameplayV2StatModifier(SourceId))
        {
            ++Cleared;
        }
    }
    return Cleared;
}

void ANSBoardUnit::AdvanceGameplayV2TimedStatModifiers(const float DeltaSeconds)
{
    TArray<FName> Expired;
    for (TPair<FName, float>& Pair : GameplayV2TimedStatModifierDurations)
    {
        Pair.Value = FMath::Max(0.0f, Pair.Value - DeltaSeconds);
        if (Pair.Value <= 0.0f) Expired.Add(Pair.Key);
    }
    for (const FName SourceId : Expired) ClearGameplayV2StatModifier(SourceId);
}

void ANSBoardUnit::ClearGameplayV2TimedStatModifiers()
{
    TArray<FName> Sources;
    GameplayV2TimedStatModifierDurations.GetKeys(Sources);
    for (const FName SourceId : Sources) ClearGameplayV2StatModifier(SourceId);
    GameplayV2TimedStatModifierDurations.Reset();
}

TArray<FName> ANSBoardUnit::GetGameplayV2StatModifierSources() const
{
    TArray<FName> Result;
    GameplayV2StatModifiers.GetKeys(Result);
    Result.Sort([](const FName& A, const FName& B)
    {
        return A.LexicalLess(B);
    });
    return Result;
}

void ANSBoardUnit::ApplyGameplayV2ModifiersToResolvedStats(
    FNSResolvedUnitStats& Stats, const FString& ExcludedSourcePrefix) const
{
    const FNSGameplayV2StatModifier Modifier =
        ResolveGameplayV2StatModifier(ExcludedSourcePrefix);
    Stats.MaxHealth *= Modifier.MaxHealthMultiplier;
    Stats.CurrentHealth = FMath::Clamp(Health, 0.0f, Stats.MaxHealth);
    Stats.Attack *= Modifier.AttackMultiplier;
    Stats.Defense = FMath::Clamp(Stats.Defense + Modifier.DefenseBonus,
        0.0f, CombatDesignVersion == ENSCombatDesignVersion::ModularV2 ? 0.99f : 0.85f);
    Stats.AttackSpeed = FMath::Max(0.0f,
        Stats.AttackSpeed * Modifier.AttackSpeedMultiplier);
    Stats.AttackInterval = Stats.AttackSpeed > KINDA_SMALL_NUMBER
        ? 1.0f / Stats.AttackSpeed : 0.0f;
    Stats.MoveSpeed *= Modifier.MoveSpeedMultiplier;
    Stats.Range = FMath::Max(0.0f, Stats.Range + Modifier.AttackRangeBonus);
    Stats.CriticalChance = FMath::Clamp(
        Stats.CriticalChance + Modifier.CriticalChanceBonus, 0.0f, 1.0f);
    Stats.CriticalDamage = FMath::Max(1.0f,
        Stats.CriticalDamage * Modifier.CriticalDamageMultiplier);
    Stats.LifeSteal = FMath::Clamp(Stats.LifeSteal + Modifier.LifeStealBonus,
        0.0f, 1.0f);
}

float ANSBoardUnit::GetResolvedGameplayV2Attribute(
    const ENSGameplayV2Attribute Attribute) const
{
    const FNSResolvedUnitStats Stats = GetResolvedStats();
    switch (Attribute)
    {
    case ENSGameplayV2Attribute::MaxHealth: return Stats.MaxHealth;
    case ENSGameplayV2Attribute::Attack: return Stats.Attack;
    case ENSGameplayV2Attribute::Defense: return Stats.Defense;
    case ENSGameplayV2Attribute::AttackSpeed: return Stats.AttackSpeed;
    case ENSGameplayV2Attribute::MoveSpeed: return Stats.MoveSpeed;
    case ENSGameplayV2Attribute::AttackRange: return Stats.Range;
    case ENSGameplayV2Attribute::CriticalChance: return Stats.CriticalChance;
    case ENSGameplayV2Attribute::CriticalDamage: return Stats.CriticalDamage;
    case ENSGameplayV2Attribute::LifeSteal: return Stats.LifeSteal;
    default: return 0.0f;
    }
}

float ANSBoardUnit::GetResolvedGameplayV2AttributeExcludingSourcePrefix(
    const ENSGameplayV2Attribute Attribute, const FString& SourcePrefix) const
{
    const FNSResolvedUnitStats Stats = GetResolvedStatsInternal(SourcePrefix);
    switch (Attribute)
    {
    case ENSGameplayV2Attribute::MaxHealth: return Stats.MaxHealth;
    case ENSGameplayV2Attribute::Attack: return Stats.Attack;
    case ENSGameplayV2Attribute::Defense: return Stats.Defense;
    case ENSGameplayV2Attribute::AttackSpeed: return Stats.AttackSpeed;
    case ENSGameplayV2Attribute::MoveSpeed: return Stats.MoveSpeed;
    case ENSGameplayV2Attribute::AttackRange: return Stats.Range;
    case ENSGameplayV2Attribute::CriticalChance: return Stats.CriticalChance;
    case ENSGameplayV2Attribute::CriticalDamage: return Stats.CriticalDamage;
    case ENSGameplayV2Attribute::LifeSteal: return Stats.LifeSteal;
    default: return 0.0f;
    }
}

ENSGameplayV2Attribute ANSBoardUnit::GetStrongestGameplayV2Attribute() const
{
    static constexpr ENSGameplayV2Attribute Attributes[] = {
        ENSGameplayV2Attribute::MaxHealth,
        ENSGameplayV2Attribute::Attack,
        ENSGameplayV2Attribute::Defense,
        ENSGameplayV2Attribute::AttackSpeed,
        ENSGameplayV2Attribute::MoveSpeed,
        ENSGameplayV2Attribute::AttackRange,
        ENSGameplayV2Attribute::CriticalChance,
        ENSGameplayV2Attribute::CriticalDamage,
        ENSGameplayV2Attribute::LifeSteal
    };
    ENSGameplayV2Attribute Best = Attributes[0];
    float BestScore = -1.0f;
    for (const ENSGameplayV2Attribute Attribute : Attributes)
    {
        const float Reference = NSGameplayV2Tuning::GetPrototypeAttributeReference(Attribute);
        const float Score = GetResolvedGameplayV2Attribute(Attribute) /
            FMath::Max(KINDA_SMALL_NUMBER, Reference);
        if (Score > BestScore + KINDA_SMALL_NUMBER)
        {
            Best = Attribute;
            BestScore = Score;
        }
    }
    return Best;
}

void ANSBoardUnit::ApplyShield(const float Amount)
{
    FNSVisualEffectScope PresentationScope(this);
    if (Amount > 0.0f)
    {
        Shield += Amount;
        EmitVisualGameplayEvent(ENSVisualGameplayEventType::ShieldGained, Amount,
            TEXT("Shield"));
        if (UNSVisualEffectSubsystem* Effects = GetWorld()
            ? GetWorld()->GetSubsystem<UNSVisualEffectSubsystem>() : nullptr)
            Effects->EmitNamed(TEXT("shield_gain"), ENSVisualEffectType::Shield,
                FVector2D(VisualColumn, VisualRow), FVector2D(VisualColumn, VisualRow), 0.62f);
    }
}

float ANSBoardUnit::RemoveShieldAmount(const float Amount)
{
    const float Removed = FMath::Min(FMath::Max(0.0f, Shield),
        FMath::Max(0.0f, Amount));
    Shield = FMath::Max(0.0f, Shield - Removed);
    return Removed;
}

float ANSBoardUnit::RemoveCurrentShield()
{
    const float Removed = FMath::Max(0.0f, Shield);
    Shield = 0.0f;
    if (StatusEffectComponent) StatusEffectComponent->RemoveStatus(TEXT("shield"));
    return Removed;
}

void ANSBoardUnit::NotifyBaseUpgradeVisualEvent() const
{
    EmitVisualGameplayEvent(ENSVisualGameplayEventType::BaseUpgraded,
        static_cast<float>(UnitLevel), TEXT("BaseUpgrade"));
}

void ANSBoardUnit::ApplyTemporaryBuff(const float MoveMultiplier,
    const float AttackIntervalMultiplier, const float Duration, const float MaxHealthDrainPerSecond)
{
    TemporaryMoveMultiplier = FMath::Max(0.1f, MoveMultiplier);
    TemporaryAttackIntervalMultiplier = FMath::Max(0.1f, AttackIntervalMultiplier);
    TemporaryBuffRemaining = FMath::Max(TemporaryBuffRemaining, Duration);
    TemporaryHealthDrainPerSecond = FMath::Max(0.0f, MaxHealthDrainPerSecond);
    EmitVisualGameplayEvent(ENSVisualGameplayEventType::TemporaryBuffApplied,
        Duration, TEXT("TemporaryUnitBuff"));
}

void ANSBoardUnit::ApplyPermanentAttackMultiplier(const float Multiplier)
{
    FNSBuffInstance Buff;
    Buff.BuffId = FGuid::NewGuid();
    Buff.Source = TEXT("LegacyPermanentAttack");
    Buff.TargetInstanceId = SourceCardInstanceId;
    Buff.DisplayName = TEXT("Ataque Permanente");
    Buff.Description = TEXT("Aumenta o Ataque ate o final da partida.");
    Buff.Persistence = ENSBuffPersistence::PermanentMatch;
    Buff.Magnitude = Multiplier;
    Buff.Modifiers.AttackMultiplier = FMath::Max(0.1f, Multiplier);
    Buff.VisualId = TEXT("buff_attack_permanent");
    Buff.Tooltip = TEXT("Permanente | Fonte: carta de Suporte");
    ApplyPermanentBuff(Buff);
}

void ANSBoardUnit::QueueNextCombatAttackMultiplier(const float Multiplier)
{
    PendingCombatAttackMultiplier = FMath::Max(PendingCombatAttackMultiplier,
        FMath::Max(1.0f, Multiplier));
}

void ANSBoardUnit::SetNonLethalCombatDrain(const float MaxHealthRatioPerSecond)
{
    TemporaryHealthDrainPerSecond = FMath::Max(TemporaryHealthDrainPerSecond,
        FMath::Max(0.0f, MaxHealthRatioPerSecond));
    TemporaryBuffRemaining = FMath::Max(TemporaryBuffRemaining, 999.0f);
}

bool ANSBoardUnit::ApplyPermanentBuff(const FNSBuffInstance& InBuff)
{
    if ((!SourceCardInstanceId.IsValid() && Kind != ENSBoardUnitKind::Soldier) ||
        InBuff.Persistence != ENSBuffPersistence::PermanentMatch)
        return false;
    FNSBuffInstance Buff = InBuff;
    if (!Buff.BuffId.IsValid()) Buff.BuffId = FGuid::NewGuid();
    Buff.TargetInstanceId = SourceCardInstanceId;
    const int32 ExistingIndex = PermanentBuffs.IndexOfByPredicate([&Buff](const FNSBuffInstance& Existing)
    {
        return Existing.BuffId == Buff.BuffId ||
            (Buff.StackRule == ENSBuffStackRule::UniqueBySource && Existing.Source == Buff.Source &&
                Existing.SourceInstanceId == Buff.SourceInstanceId);
    });
    if (ExistingIndex != INDEX_NONE)
    {
        if (Buff.StackRule == ENSBuffStackRule::AddStacks)
            Buff.Stacks = FMath::Max(1, PermanentBuffs[ExistingIndex].Stacks + Buff.Stacks);
        PermanentBuffs[ExistingIndex] = Buff;
    }
    else PermanentBuffs.Add(Buff);
    RebuildPermanentModifiers();
    EmitVisualGameplayEvent(ENSVisualGameplayEventType::PermanentBuffApplied,
        Buff.Magnitude, Buff.Source.ToString());
    return true;
}

void ANSBoardUnit::RestorePermanentBuffs(const TArray<FNSBuffInstance>& Buffs)
{
    PermanentBuffs = Buffs;
    PermanentBuffs.RemoveAll([this](const FNSBuffInstance& Buff)
    {
        return !Buff.IsPermanent() ||
            (Buff.TargetInstanceId.IsValid() && Buff.TargetInstanceId != SourceCardInstanceId);
    });
    RebuildPermanentModifiers();
}

void ANSBoardUnit::ClearPermanentBuffs()
{
    PermanentBuffs.Reset();
    RebuildPermanentModifiers();
    EmitVisualGameplayEvent(ENSVisualGameplayEventType::BuffRemoved, 0.0f,
        TEXT("AllPermanentBuffs"));
}

void ANSBoardUnit::ApplyCombatDebuff(const float MoveMultiplier,
    const float AttackIntervalMultiplier, const float Duration)
{
    CombatMoveMultiplier = FMath::Min(CombatMoveMultiplier, FMath::Clamp(MoveMultiplier, 0.1f, 1.0f));
    CombatAttackIntervalMultiplier = FMath::Max(CombatAttackIntervalMultiplier,
        FMath::Max(1.0f, AttackIntervalMultiplier));
    CombatDebuffRemaining = FMath::Max(CombatDebuffRemaining,
        Duration * ControlDurationMultiplier);
}

void ANSBoardUnit::ApplyCombatRangeDebuff(const float RangeMultiplier, const float Duration)
{
    CombatRangeMultiplier = FMath::Min(CombatRangeMultiplier,
        FMath::Clamp(RangeMultiplier, 0.25f, 1.0f));
    CombatRangeDebuffRemaining = FMath::Max(CombatRangeDebuffRemaining,
        FMath::Max(0.0f, Duration * ControlDurationMultiplier));
}

void ANSBoardUnit::ApplyCombatRangeBuff(const float RangeBonus, const float Duration)
{
    CombatRangeMultiplier = FMath::Max(CombatRangeMultiplier, 1.0f + FMath::Max(0.0f, RangeBonus));
    CombatRangeDebuffRemaining = FMath::Max(CombatRangeDebuffRemaining, FMath::Max(0.0f, Duration));
}

void ANSBoardUnit::ApplyTargetMark(const float DamageTakenMultiplier, const float Duration)
{
    if (!bAlive || Duration <= 0.0f) return;
    TargetMarkDamageTakenMultiplier = FMath::Max(TargetMarkDamageTakenMultiplier,
        FMath::Max(1.0f, DamageTakenMultiplier));
    TargetMarkRemaining = FMath::Max(TargetMarkRemaining, Duration);
    if (UNSVisualEffectSubsystem* Effects = GetWorld()
        ? GetWorld()->GetSubsystem<UNSVisualEffectSubsystem>() : nullptr)
    {
        Effects->EmitNamed(TEXT("family_target_mark"), ENSVisualEffectType::Critical,
            FVector2D(VisualColumn, VisualRow), FVector2D(VisualColumn, VisualRow),
            0.46f, 0.0f, TargetMarkDamageTakenMultiplier);
    }
}

void ANSBoardUnit::ApplyRoot(const float Duration)
{
    RootRemaining = FMath::Max(RootRemaining,
        FMath::Max(0.0f, Duration * ControlDurationMultiplier));
}

void ANSBoardUnit::ApplyInvasionMomentum(const float MoveMultiplier,
    const float AttackSpeedMultiplier, const float ControlDurationResistance,
    const float Duration)
{
    // Compatibilidade de chamadas antigas: confrontos espelhados nao recebem
    // modificadores por invadir/defender. Os parametros permanecem apenas
    // para que saves e automacoes anteriores possam carregar sem falhar.
    static_cast<void>(MoveMultiplier);
    static_cast<void>(AttackSpeedMultiplier);
    static_cast<void>(ControlDurationResistance);
    static_cast<void>(Duration);
}

void ANSBoardUnit::ApplyForcedMovement(const FVector2D& Direction, const float Distance,
    const float Duration)
{
    const float SafeDuration = FMath::Max(0.05f, Duration);
    ForcedMovementDirection = Direction.GetSafeNormal();
    ForcedMovementSpeed = FMath::Max(0.0f, Distance) / SafeDuration;
    ForcedMovementRemaining = SafeDuration;
    if (bInCombat && ForcedMovementSpeed > 0.0f)
    {
        if (CombatCoordinator.IsValid()) CombatCoordinator->NotifyUnitMoved(this);
        bMovedDuringCombat = true;
    }
}

bool ANSBoardUnit::TryApplyHostileDisplacement(const ANSBoardUnit* Source,
    const FVector2D& Direction, const float Distance, const float Duration)
{
    if (!HasAuthority() || !bAlive || !Source || !Source->IsUnitAlive() ||
        Source->GetUnitTeam() == Team || Distance <= 0.0f ||
        (StatusEffectComponent && StatusEffectComponent->IsImmune()))
    {
        return false;
    }
    ApplyForcedMovement(Direction, Distance, Duration);
    return ForcedMovementSpeed > 0.0f;
}

bool ANSBoardUnit::ApplySelfPropelledMovement(const FVector2D& Direction,
    const float Distance, const float Duration)
{
    if (!HasAuthority() || !bAlive || Distance <= 0.0f) return false;
    ApplyForcedMovement(Direction, Distance, Duration);
    return ForcedMovementSpeed > 0.0f;
}

bool ANSBoardUnit::ApplyCombatLeapTo(const FVector2D& TargetPosition,
    const float StopDistance)
{
    if (!HasAuthority() || !bAlive || !bInCombat) return false;
    const FVector2D Start(VisualColumn, VisualRow);
    const FVector2D Offset = TargetPosition - Start;
    const float Distance = Offset.Size();
    const float SafeStopDistance = FMath::Max(0.0f, StopDistance);
    if (Distance <= SafeStopDistance + KINDA_SMALL_NUMBER) return true;

    const FVector2D Destination = TargetPosition -
        Offset.GetSafeNormal() * SafeStopDistance;
    VisualColumn = FMath::Clamp(Destination.X, 0.0f,
        static_cast<float>(NSBoardGrid::TotalColumns - 1));
    VisualRow = FMath::Clamp(Destination.Y, 0.0f,
        static_cast<float>(NSBoardGrid::Rows - 1));
    ForcedMovementRemaining = 0.0f;
    ForcedMovementSpeed = 0.0f;
    bMovedDuringCombat = true;
    NotifyLogicalCellChanged();
    if (CombatCoordinator.IsValid()) CombatCoordinator->NotifyUnitMoved(this);
    return true;
}

void ANSBoardUnit::HealUnit(const float Amount, ANSBoardUnit* HealingSource)
{
    FNSVisualEffectScope PresentationScope(this);
    if (bAlive && Amount > 0.0f)
    {
        const float Before = Health;
        Health = FMath::Min(GetMaxHealth(), Health + Amount);
        const float AppliedHealing = Health - Before;
        if (HealingSource) HealingSource->CombatHealingDone += AppliedHealing;
        if (AppliedHealing > 0.0f)
            if (UNSVisualEffectSubsystem* Effects = GetWorld()
                ? GetWorld()->GetSubsystem<UNSVisualEffectSubsystem>() : nullptr)
                Effects->EmitNamed(TEXT("heal_feedback"), ENSVisualEffectType::Heal,
                    FVector2D(VisualColumn, VisualRow), FVector2D(VisualColumn, VisualRow), 0.58f);
        if (AppliedHealing > 0.0f)
        {
            EmitVisualGameplayEvent(ENSVisualGameplayEventType::Healed, AppliedHealing);
            if (CombatCoordinator.IsValid())
                CombatCoordinator->NotifyHealing(HealingSource, this, AppliedHealing);
        }
    }
}

ANSBoardUnit* ANSBoardUnit::FindNearestEnemy() const
{
    return CombatCoordinator.IsValid() ? CombatCoordinator->SelectTarget(this) : nullptr;
}

ANSBoardUnit* ANSBoardUnit::FindCombatV2Target() const
{
    // O coordenador Ã© a fonte Ãºnica de verdade para aquisiÃ§Ã£o e previsÃ£o de
    // alvo V2. Isso impede que combate e inspeÃ§Ã£o usem regras divergentes.
    return CombatCoordinator.IsValid()
        ? CombatCoordinator->SelectCombatV2Target(this)
        : nullptr;

#if 0 // A regra V2 anterior foi migrada integralmente para o coordenador.
    if (ActionV2.TargetType == ENSCombatTargetType::Self)
        return const_cast<ANSBoardUnit*>(this);
    if (!CombatCoordinator.IsValid()) return nullptr;

    if (ActionV2.TargetType == ENSCombatTargetType::Enemy && StatusEffectComponent)
    {
        ANSBoardUnit* TauntSource = Cast<ANSBoardUnit>(StatusEffectComponent->GetValidTauntSource());
        if (TauntSource && TauntSource->GetUnitTeam() != Team) return TauntSource;
    }

    TArray<ANSBoardUnit*> Candidates;
    if (ActionV2.TargetType == ENSCombatTargetType::Enemy)
        CombatCoordinator->GetEnemies(Team, Candidates);
    else
    {
        CombatCoordinator->GetAllies(this, Candidates);
        Candidates.AddUnique(const_cast<ANSBoardUnit*>(this));
    }
    Candidates.RemoveAll([](const ANSBoardUnit* Unit)
    {
        return !Unit || !Unit->IsUnitAlive();
    });
    if (Candidates.IsEmpty()) return nullptr;

    const FVector2D Position(VisualColumn, VisualRow);
    auto DistanceSquared = [&Position](const ANSBoardUnit* Unit)
    {
        return FVector2D::DistSquared(Position,
            FVector2D(Unit->GetVisualColumn(), Unit->GetVisualRow()));
    };
    auto StableTie = [](const ANSBoardUnit* A, const ANSBoardUnit* B)
    {
        return A->GetSourceCardInstanceId().ToString(EGuidFormats::Digits) <
            B->GetSourceCardInstanceId().ToString(EGuidFormats::Digits);
    };

    ANSBoardUnit* Best = nullptr;
    for (ANSBoardUnit* Candidate : Candidates)
    {
        if (!Best) { Best = Candidate; continue; }
        bool bPrefer = false;
        switch (ActionV2.TargetPriority)
        {
        case ENSCombatTargetPriority::LowestHealthAlly:
        case ENSCombatTargetPriority::LowestHealthEnemy:
        {
            const float CandidateRatio = Candidate->GetHealth() /
                FMath::Max(1.0f, Candidate->GetMaxHealth());
            const float BestRatio = Best->GetHealth() / FMath::Max(1.0f, Best->GetMaxHealth());
            bPrefer = CandidateRatio < BestRatio ||
                (FMath::IsNearlyEqual(CandidateRatio, BestRatio) && StableTie(Candidate, Best));
            break;
        }
        case ENSCombatTargetPriority::HighestHealthEnemy:
            bPrefer = Candidate->GetHealth() > Best->GetHealth() ||
                (FMath::IsNearlyEqual(Candidate->GetHealth(), Best->GetHealth()) &&
                    StableTie(Candidate, Best));
            break;
        case ENSCombatTargetPriority::HighestAttackAlly:
        {
            const float CandidateAttack = Candidate->GetResolvedStats().Attack;
            const float BestAttack = Best->GetResolvedStats().Attack;
            bPrefer = CandidateAttack > BestAttack ||
                (FMath::IsNearlyEqual(CandidateAttack, BestAttack) && StableTie(Candidate, Best));
            break;
        }
        case ENSCombatTargetPriority::HighestAttackSpeedEnemy:
        {
            const float CandidateSpeed = Candidate->GetResolvedStats().AttackSpeed;
            const float BestSpeed = Best->GetResolvedStats().AttackSpeed;
            bPrefer = CandidateSpeed > BestSpeed ||
                (FMath::IsNearlyEqual(CandidateSpeed, BestSpeed) && StableTie(Candidate, Best));
            break;
        }
        case ENSCombatTargetPriority::FarthestEnemy:
            bPrefer = DistanceSquared(Candidate) > DistanceSquared(Best) ||
                (FMath::IsNearlyEqual(DistanceSquared(Candidate), DistanceSquared(Best)) &&
                    StableTie(Candidate, Best));
            break;
        case ENSCombatTargetPriority::BacklineEnemy:
        {
            // A retaguarda depende do lado da arena: para unidades do jogador
            // (que atacam para a direita) e para inimigos (que atacam para a
            // esquerda), a coluna "mais ao fundo" e oposta. Assim, a regra
            // continua válida quando a mesma carta é usada por um bot.
            const bool bCandidateFurtherBack = Team == ENSBoardUnitTeam::Player
                ? Candidate->GetVisualColumn() > Best->GetVisualColumn()
                : Candidate->GetVisualColumn() < Best->GetVisualColumn();
            bPrefer = bCandidateFurtherBack ||
                (FMath::IsNearlyEqual(Candidate->GetVisualColumn(), Best->GetVisualColumn()) &&
                    StableTie(Candidate, Best));
            break;
        }
        case ENSCombatTargetPriority::IsolatedEnemy:
        {
            TArray<ANSBoardUnit*> CandidateNeighbors;
            TArray<ANSBoardUnit*> BestNeighbors;
            CombatCoordinator->GetAllies(Candidate, CandidateNeighbors);
            CombatCoordinator->GetAllies(Best, BestNeighbors);
            const auto NeighborCount = [](const ANSBoardUnit* Source,
                const TArray<ANSBoardUnit*>& Units)
            {
                int32 Count = 0;
                for (const ANSBoardUnit* Other : Units)
                    if (Other && Other != Source && Other->IsUnitAlive() &&
                        FVector2D::Distance(FVector2D(Source->GetVisualColumn(), Source->GetVisualRow()),
                            FVector2D(Other->GetVisualColumn(), Other->GetVisualRow())) <= 1.25f) ++Count;
                return Count;
            };
            const int32 CandidateCount = NeighborCount(Candidate, CandidateNeighbors);
            const int32 BestCount = NeighborCount(Best, BestNeighbors);
            bPrefer = CandidateCount < BestCount ||
                (CandidateCount == BestCount && StableTie(Candidate, Best));
            break;
        }
        case ENSCombatTargetPriority::MarkedEnemy:
        {
            const bool bCandidateMarked = Candidate->StatusEffectComponent &&
                Candidate->StatusEffectComponent->IsMarked();
            const bool bBestMarked = Best->StatusEffectComponent &&
                Best->StatusEffectComponent->IsMarked();
            bPrefer = (bCandidateMarked && !bBestMarked) ||
                (bCandidateMarked == bBestMarked &&
                    (DistanceSquared(Candidate) < DistanceSquared(Best) ||
                        (FMath::IsNearlyEqual(DistanceSquared(Candidate), DistanceSquared(Best)) &&
                            StableTie(Candidate, Best))));
            break;
        }
        default:
            bPrefer = DistanceSquared(Candidate) < DistanceSquared(Best) ||
                (FMath::IsNearlyEqual(DistanceSquared(Candidate), DistanceSquared(Best)) &&
                    StableTie(Candidate, Best));
            break;
        }
        if (bPrefer) Best = Candidate;
    }
    return Best;
#endif
}

void ANSBoardUnit::TickCombatV2(const float DeltaSeconds)
{
    if (ForcedMovementRemaining > 0.0f)
    {
        const float Step = FMath::Min(ForcedMovementRemaining, DeltaSeconds);
        VisualColumn = FMath::Clamp(VisualColumn + ForcedMovementDirection.X * ForcedMovementSpeed * Step,
            0.0f, static_cast<float>(NSBoardGrid::TotalColumns - 1));
        VisualRow = FMath::Clamp(VisualRow + ForcedMovementDirection.Y * ForcedMovementSpeed * Step,
            0.0f, static_cast<float>(NSBoardGrid::Rows - 1));
        ForcedMovementRemaining -= Step;
        if (Step > 0.0f)
        {
            bMovedDuringCombat = true;
            NotifyLogicalCellChanged();
        }
        return;
    }
    if (StatusEffectComponent && StatusEffectComponent->IsStunned()) return;

    if (StatusEffectComponent)
    {
        if (ANSBoardUnit* Taunt = Cast<ANSBoardUnit>(
                StatusEffectComponent->GetValidTauntSource());
            Taunt && Taunt->IsUnitAlive() && Taunt->GetUnitTeam() != Team)
        {
            CurrentTarget = Taunt;
            ForcedTauntTarget = Taunt;
        }
        else if (ForcedTauntTarget.IsValid())
        {
            if (CurrentTarget == ForcedTauntTarget) CurrentTarget.Reset();
            ForcedTauntTarget.Reset();
        }
    }

    if (!CurrentTarget.IsValid() || !CurrentTarget->IsUnitAlive() ||
        (ActionV2.TargetType == ENSCombatTargetType::Enemy &&
            !CurrentTarget->IsTargetableByEnemy()) ||
        (ActionV2.TargetType == ENSCombatTargetType::Enemy && CurrentTarget->Team == Team) ||
        (ActionV2.TargetType == ENSCombatTargetType::Ally && CurrentTarget->Team != Team))
    {
        CurrentTarget = FindCombatV2Target();
    }
    ANSBoardUnit* Target = CurrentTarget.Get();
    if (!Target) return;
    const FVector2D Position(VisualColumn, VisualRow);
    const FVector2D TargetPosition(Target->VisualColumn, Target->VisualRow);
    const float Distance = FVector2D::Distance(Position, TargetPosition);
    const FNSResolvedUnitStats ResolvedStats = GetResolvedStats();
    const float Range = ResolvedStats.Range;
    // Diagonal movement can converge a few floating-point ulps above the exact
    // range boundary. Treat only that numerical residue as in range so units
    // do not stall forever without extending the designed attack distance.
    if (Distance <= Range + KINDA_SMALL_NUMBER || Target == this)
    {
        if (AttackCooldown <= 0.0f) ExecuteCombatV2Action(Target);
        return;
    }

    const FVector2D Direction = (TargetPosition - Position).GetSafeNormal();
    if (RootRemaining > 0.0f) return;
    const FVector2D NewPosition = Position + Direction *
        FMath::Min(FMath::Max(0.0f, Distance - Range),
            ResolvedStats.MoveSpeed * DeltaSeconds);
    VisualColumn = FMath::Clamp(NewPosition.X, 0.0f,
        static_cast<float>(NSBoardGrid::TotalColumns - 1));
    VisualRow = FMath::Clamp(NewPosition.Y, 0.0f,
        static_cast<float>(NSBoardGrid::Rows - 1));
    NotifyLogicalCellChanged();
    if (!bMovedDuringCombat && CombatCoordinator.IsValid())
        CombatCoordinator->NotifyUnitMoved(this);
    bMovedDuringCombat = true;
}

void ANSBoardUnit::ExecuteCombatV2Action(ANSBoardUnit* Target)
{
    if (!Target || !Target->IsUnitAlive() ||
        (ActionV2.TargetType == ENSCombatTargetType::Enemy &&
            !Target->IsTargetableByEnemy()) ||
        (StatusEffectComponent && StatusEffectComponent->IsStunned())) return;
    if (StatusEffectComponent) StatusEffectComponent->OnActionStarted();

    const FNSResolvedUnitStats ResolvedStats = GetResolvedStats();
    // AttackSpeed is the single authoritative cadence stat. Active V2 data
    // already mirrors it in ActionRateScale for catalog validation, so
    // multiplying both values would square the intended rate.
    const float ActionsPerSecond = FMath::Max(0.01f,
        ResolvedStats.AttackSpeed);
    auto FinishAction = [this, ActionsPerSecond]()
    {
        if (StatusEffectComponent) StatusEffectComponent->OnActionExecuted();
        AttackCooldown = 1.0f / ActionsPerSecond;
        ++CombatAttackCount;
        bAttackedDuringCombat = true;
        EmitVisualGameplayEvent(ENSVisualGameplayEventType::AttackStarted);
    };

    const FVector2D Start(VisualColumn, VisualRow);
    const FVector2D End(Target->VisualColumn, Target->VisualRow);
    const bool bNeedsHitRoll = ActionV2.IsOffensiveDamageAction();
    if (bNeedsHitRoll && StatusEffectComponent &&
        !StatusEffectComponent->RollOffensiveActionHit(CombatRandom))
    {
        if (UNSVisualEffectSubsystem* Visuals = GetWorld()
            ? GetWorld()->GetSubsystem<UNSVisualEffectSubsystem>() : nullptr)
        {
            FNSVisualGameplayEvent Event;
            Event.Type = ENSVisualGameplayEventType::ActionMissed;
            Event.EntityInstanceId = SourceCardInstanceId;
            Event.VisualId = TEXT("action_missed");
            Event.BoardPosition = End;
            Event.Context = TEXT("ERRO");
            Visuals->EmitGameplayEvent(Event);
            Visuals->EmitNamed(TEXT("action_missed"), ENSVisualEffectType::Impact,
                End, End, 0.42f);
        }
        FinishAction();
        return;
    }

    bool bApplyStatuses = false;
    bool bActionCritical = false;
    float EffectiveDamage = 0.0f;
    switch (ActionV2.ActionType)
    {
    case ENSCombatActionType::Damage:
    case ENSCombatActionType::DamageAndStatus:
    {
        const bool bCritical = ActionV2.bCanCritical &&
            CombatRandom.FRand() < ResolvedStats.CriticalChance;
        bActionCritical = bCritical;
        const float StatScale = BaseStatsV2.Attack > KINDA_SMALL_NUMBER
            ? AttackDamage / BaseStatsV2.Attack : 1.0f;
        const float BaseValue = ActionV2.BaseValue > 0.0f
            ? ActionV2.BaseValue * StatScale : AttackDamage;
        const float RawDamage = NSCombatV2::ResolveCriticalDamage(
            BaseValue * (ResolvedStats.Attack / FMath::Max(KINDA_SMALL_NUMBER,
                AttackDamage)), bCritical, ResolvedStats.CriticalDamage);
        const UGameInstance* GameInstance = GetGameInstance();
        const UNSCardCatalogSubsystem* Catalog = GameInstance
            ? GameInstance->GetSubsystem<UNSCardCatalogSubsystem>() : nullptr;
        const float MaxDefense = Catalog ? Catalog->GetBalance().MaxDefenseReduction : 0.80f;
        const float DurabilityBefore = Target->Health + Target->Shield;
        EffectiveDamage = Target->ReceiveV2ActionDamage(RawDamage, this, bCritical, MaxDefense);
        if (bCritical && StatusEffectComponent) StatusEffectComponent->OnCritical();
        if (ActionV2.bCanLifeSteal && ResolvedStats.LifeSteal > 0.0f)
            HealUnit(NSCombatV2::ResolveLifeStealHealing(EffectiveDamage,
                DurabilityBefore, ResolvedStats.LifeSteal), this);
        bApplyStatuses = ActionV2.ActionType == ENSCombatActionType::DamageAndStatus;
        break;
    }
    case ENSCombatActionType::Heal:
    {
        const float HealAmount = ActionV2.BaseValue > 0.0f
            ? ActionV2.BaseValue * CardLevelStatMultiplier * SynergyHealMultiplier
            : AttackDamage * SynergyHealMultiplier;
        Target->HealUnit(HealAmount, this);
        break;
    }
    case ENSCombatActionType::ApplyBuff:
    case ENSCombatActionType::ApplyDebuff:
        bApplyStatuses = true;
        break;
    case ENSCombatActionType::Displacement:
    {
        // Empurrar/puxar e dano fazem parte da mesma acao. Antes isto so
        // deslocava o alvo, o que fazia o Martelo Pneumatico parecer acertar
        // visualmente sem causar dano.
        const bool bCritical = ActionV2.bCanCritical &&
            CombatRandom.FRand() < ResolvedStats.CriticalChance;
        bActionCritical = bCritical;
        const float StatScale = BaseStatsV2.Attack > KINDA_SMALL_NUMBER
            ? AttackDamage / BaseStatsV2.Attack : 1.0f;
        const float BaseValue = ActionV2.BaseValue > 0.0f
            ? ActionV2.BaseValue * StatScale : AttackDamage;
        const float RawDamage = NSCombatV2::ResolveCriticalDamage(
            BaseValue * (ResolvedStats.Attack / FMath::Max(KINDA_SMALL_NUMBER,
                AttackDamage)), bCritical, ResolvedStats.CriticalDamage);
        const UGameInstance* GameInstance = GetGameInstance();
        const UNSCardCatalogSubsystem* Catalog = GameInstance
            ? GameInstance->GetSubsystem<UNSCardCatalogSubsystem>() : nullptr;
        const float MaxDefense = Catalog ? Catalog->GetBalance().MaxDefenseReduction : 0.80f;
        const float DurabilityBefore = Target->Health + Target->Shield;
        EffectiveDamage = Target->ReceiveV2ActionDamage(RawDamage, this, bCritical, MaxDefense);
        if (bCritical && StatusEffectComponent) StatusEffectComponent->OnCritical();
        if (ActionV2.bCanLifeSteal && ResolvedStats.LifeSteal > 0.0f)
            HealUnit(NSCombatV2::ResolveLifeStealHealing(EffectiveDamage,
                DurabilityBefore, ResolvedStats.LifeSteal), this);
        if (Target->IsUnitAlive() &&
            ActionV2.Displacement.Type != ENSDisplacementType::None &&
            ActionV2.Displacement.Distance > 0.0f)
        {
            FVector2D Direction = (End - Start).GetSafeNormal();
            if (ActionV2.Displacement.Type == ENSDisplacementType::Pull) Direction *= -1.0f;
            const float ResolvedDisplacement = ActionV2.Displacement.Distance *
                SynergyPushMultiplier;
            Target->TryApplyHostileDisplacement(this, Direction,
                ResolvedDisplacement, 0.20f);
            if (UNSVisualEffectSubsystem* Visuals = GetWorld()
                ? GetWorld()->GetSubsystem<UNSVisualEffectSubsystem>() : nullptr)
            {
                FNSVisualGameplayEvent Event;
                Event.Type = ActionV2.Displacement.Type == ENSDisplacementType::Push
                    ? ENSVisualGameplayEventType::DisplacementPush
                    : ENSVisualGameplayEventType::DisplacementPull;
                Event.EntityInstanceId = Target->SourceCardInstanceId;
                Event.VisualId = ActionV2.VfxId;
                Event.BoardPosition = End;
                Event.Value = ResolvedDisplacement;
                Visuals->EmitGameplayEvent(Event);
            }
        }
        break;
    }
    default:
        break;
    }

    if (bApplyStatuses && Target->IsUnitAlive() && Target->StatusEffectComponent)
    {
        for (const FName EffectId : ActionV2.StatusEffectIds)
            Target->StatusEffectComponent->ApplyStatusById(EffectId, this, SourceCardInstanceId);
    }
    if (bAlive && StatusEffectComponent)
    {
        for (const FName EffectId : ActionV2.SelfStatusEffectIds)
            StatusEffectComponent->ApplyStatusById(EffectId, this, SourceCardInstanceId);
    }
    if (UNSVisualEffectSubsystem* Visuals = GetWorld()
        ? GetWorld()->GetSubsystem<UNSVisualEffectSubsystem>() : nullptr)
    {
        // Gameplay already resolved above. This only presents the action and
        // therefore cannot alter hit, RNG, damage or displacement.
        if (ActionV2.IsOffensiveDamageAction() ||
            ActionV2.ActionType == ENSCombatActionType::Displacement)
        {
            Visuals->EmitUnitAttack(VisualId, Start, End, bActionCritical,
                ActionV2.VfxId, ResolvedStats.Range > 1.25f);
        }
        else if (!ActionV2.VfxId.IsNone())
        {
            Visuals->EmitNamed(ActionV2.VfxId,
                ActionV2.ActionType == ENSCombatActionType::Heal
                    ? ENSVisualEffectType::Heal : ENSVisualEffectType::Impact,
                Start, End, 0.45f, 0.0f, FMath::Max(0.5f, EffectiveDamage / 10.0f));
        }
    }
    FinishAction();
}

void ANSBoardUnit::ConfigureStats()
{
    const UGameInstance* GameInstance = GetGameInstance();
    const UNSCardCatalogSubsystem* Catalog = GameInstance
        ? GameInstance->GetSubsystem<UNSCardCatalogSubsystem>() : nullptr;
    const FNSGameplayBalance* Balance = Catalog ? &Catalog->GetBalance() : nullptr;
    const int32 LevelIndex = FMath::Clamp(UnitLevel - 1, 0, 4);
    const float LevelMultiplier = Balance && Balance->CardLevelMultipliers.IsValidIndex(LevelIndex)
        ? Balance->CardLevelMultipliers[LevelIndex] : 1.0f;
    CardLevelStatMultiplier = LevelMultiplier;

    if (Kind == ENSBoardUnitKind::Soldier)
    {
        MemberMaxHealth = (Balance ? Balance->SoldierBaseHealth : 65.0f) * BaseStatMultiplier;
        MaxHealth = MemberMaxHealth * static_cast<float>(StackCount);
        AttackDamage = (Balance ? Balance->SoldierBaseDamage : 11.0f) * BaseStatMultiplier;
        MoveSpeed = Balance ? Balance->SoldierMoveSpeed : 0.9f;
        AttackInterval = Balance ? Balance->SoldierAttackInterval : 0.78f;
        AttackRange = 0.58f;
    }
    else if (Kind == ENSBoardUnitKind::Enemy)
    {
        MemberMaxHealth = (Balance ? Balance->EnemyBaseHealth : 68.0f) + Variant * 3.0f;
        MaxHealth = MemberMaxHealth;
        AttackDamage = (Balance ? Balance->EnemyBaseDamage : 10.0f) + Variant;
        MoveSpeed = (Balance ? Balance->EnemyMoveSpeed : 0.88f) + Variant * 0.025f;
        AttackInterval = Balance ? Balance->EnemyAttackInterval : 0.8f;
        AttackRange = 0.58f;
    }
    else
    {
        const FNSCardDefinition* Definition = Catalog ? Catalog->FindCard(CardId) : nullptr;
        if (Definition && Definition->CombatDesignVersion == ENSCombatDesignVersion::ModularV2)
        {
            CombatDesignVersion = ENSCombatDesignVersion::ModularV2;
            PrimaryRoleV2 = Definition->PrimaryRole;
            SecondaryRoleV2 = Definition->SecondaryRole;
            BaseStatsV2 = Definition->WarriorStatsV2;
            ActionV2 = Definition->ActionV2;
            MemberMaxHealth = BaseStatsV2.MaxHealth * LevelMultiplier;
            MaxHealth = MemberMaxHealth;
            AttackDamage = BaseStatsV2.Attack * LevelMultiplier;
            DefenseV2 = BaseStatsV2.Defense;
            MoveSpeed = BaseStatsV2.MoveSpeed;
            AttackInterval = 1.0f / FMath::Max(0.01f, BaseStatsV2.AttackSpeed);
            AttackRange = ActionV2.Range > 0.0f ? ActionV2.Range : BaseStatsV2.AttackRange;
            CriticalChanceV2 = BaseStatsV2.CriticalChance;
            CriticalDamageV2 = BaseStatsV2.CriticalDamage;
            LifeStealV2 = BaseStatsV2.LifeSteal;
            CombatRole = ENSCombatRole::None;
        }
        else
        {
            CombatDesignVersion = ENSCombatDesignVersion::LegacyV1;
            const float BaseHealth = Definition ? Definition->BaseHealth : 100.0f;
            const float BaseDamage = Definition ? Definition->BaseDamage : 16.0f;
            const float BaseSpeed = Definition ? Definition->MoveSpeed : 0.95f;
            AttackRange = Definition ? Definition->AttackRange : 0.58f;
            AttackInterval = Definition ? Definition->AttackInterval : 0.72f;
            CombatRole = Definition ? Definition->CombatRole : ENSCombatRole::Bruiser;
            MemberMaxHealth = BaseHealth * LevelMultiplier;
            MaxHealth = MemberMaxHealth;
            AttackDamage = BaseDamage * LevelMultiplier;
            MoveSpeed = BaseSpeed;
        }
    }
    MemberMaxHealth *= PermanentHealthMultiplier;
    MaxHealth *= PermanentHealthMultiplier;
    AttackDamage *= PermanentAttackMultiplier;
    MoveSpeed *= PermanentMoveMultiplier;
    AttackInterval /= FMath::Max(0.1f, PermanentAttackSpeedMultiplier);
    AttackRange += PermanentRangeBonus;
    if (ManaComponent)
    {
        if (Kind == ENSBoardUnitKind::Warrior &&
            CombatDesignVersion == ENSCombatDesignVersion::ModularV2)
        {
            const FNSCardDefinition* Definition = Catalog
                ? Catalog->FindCard(CardId) : nullptr;
            if (Definition && Definition->bHasGameplayV2Special)
            {
                ManaComponent->Configure(Definition->ManaV2, Definition->SpecialV2,
                    NSGameplayV2SpecialAbilityStrategies::MakeStrategyForDefinition(
                        Definition->SpecialV2));
            }
            else
            {
                const FNSPrototypeSpecialDefinition PrototypeSpecial =
                    ActionV2.ActionType == ENSCombatActionType::Heal
                        ? NSGameplayV2Tuning::MakePrototypeHealSpecial()
                        : NSGameplayV2Tuning::MakePrototypeDamageSpecial();
                ManaComponent->Configure(NSGameplayV2Tuning::MakePrototypeManaConfig(),
                    PrototypeSpecial);
            }
        }
        else
        {
            ManaComponent->DisableGameplayV2();
        }
    }
}

void ANSBoardUnit::RebuildPermanentModifiers()
{
    const float PreviousMaxHealth = GetMaxHealth();
    const float PreviousRatio = PreviousMaxHealth > 0.0f
        ? Health / PreviousMaxHealth : 1.0f;
    PermanentAttackMultiplier = 1.0f;
    PermanentDefenseBonus = 0.0f;
    PermanentHealthMultiplier = 1.0f;
    PermanentMoveMultiplier = 1.0f;
    PermanentAttackSpeedMultiplier = 1.0f;
    PermanentRangeBonus = 0.0f;
    PermanentCritChanceBonus = 0.0f;
    PermanentCritDamageMultiplier = 1.0f;
    PermanentShieldBonus = 0.0f;
    for (const FNSBuffInstance& Buff : PermanentBuffs)
    {
        const float Stacks = static_cast<float>(FMath::Max(1, Buff.Stacks));
        PermanentAttackMultiplier *= FMath::Pow(FMath::Max(0.1f,
            Buff.Modifiers.AttackMultiplier), Stacks);
        PermanentDefenseBonus += Buff.Modifiers.DefenseBonus * Stacks;
        PermanentHealthMultiplier *= FMath::Pow(FMath::Max(0.1f,
            Buff.Modifiers.MaxHealthMultiplier), Stacks);
        PermanentMoveMultiplier *= FMath::Pow(FMath::Max(0.1f,
            Buff.Modifiers.MoveSpeedMultiplier), Stacks);
        PermanentAttackSpeedMultiplier *= FMath::Pow(FMath::Max(0.1f,
            Buff.Modifiers.AttackSpeedMultiplier), Stacks);
        PermanentRangeBonus += Buff.Modifiers.RangeBonus * Stacks;
        PermanentCritChanceBonus += Buff.Modifiers.CriticalChanceBonus * Stacks;
        PermanentCritDamageMultiplier *= FMath::Pow(FMath::Max(0.1f,
            Buff.Modifiers.CriticalDamageMultiplier), Stacks);
        PermanentShieldBonus += Buff.Modifiers.ShieldBonus * Stacks;
    }
    ConfigureStats();
    const float NewMaxHealth = GetMaxHealth();
    Health = FMath::Clamp(NewMaxHealth * PreviousRatio, 0.0f, NewMaxHealth);
    Shield = FMath::Max(Shield, PermanentShieldBonus);
}

FNSResolvedUnitStats ANSBoardUnit::GetResolvedStats() const
{
    return GetResolvedStatsInternal(FString());
}

FNSResolvedUnitStats ANSBoardUnit::GetResolvedStatsInternal(
    const FString& ExcludedSourcePrefix) const
{
    FNSResolvedUnitStats Result;
    if (CombatDesignVersion == ENSCombatDesignVersion::ModularV2)
    {
        const float StatusAttack = StatusEffectComponent
            ? StatusEffectComponent->GetAttackMultiplier() : 1.0f;
        const float StatusSpeed = StatusEffectComponent
            ? StatusEffectComponent->GetAttackSpeedMultiplier() : 1.0f;
        const float StatusMove = StatusEffectComponent
            ? StatusEffectComponent->GetMoveSpeedMultiplier() : 1.0f;
        const float StatusDefense = StatusEffectComponent
            ? StatusEffectComponent->GetDefenseBonus() : 0.0f;
        Result.Attack = AttackDamage * StatusAttack * ActiveCombatAttackMultiplier *
            SynergyDamageMultiplier * AbilityCombatDamageMultiplier;
        Result.Defense = FMath::Clamp(DefenseV2 + PermanentDefenseBonus + StatusDefense, 0.0f, 0.99f);
        Result.MaxHealth = MaxHealth;
        Result.CurrentHealth = Health;
        Result.MoveSpeed = MoveSpeed * StatusMove *
            (TemporaryBuffRemaining > 0.0f ? TemporaryMoveMultiplier : 1.0f) *
            (CombatDebuffRemaining > 0.0f ? CombatMoveMultiplier : 1.0f);
        Result.AttackSpeed = FMath::Max(0.0f,
            (1.0f / FMath::Max(0.01f, AttackInterval)) * StatusSpeed /
            (TemporaryBuffRemaining > 0.0f ? TemporaryAttackIntervalMultiplier : 1.0f) /
            (CombatDebuffRemaining > 0.0f ? CombatAttackIntervalMultiplier : 1.0f) /
            FMath::Max(0.1f, SynergyAttackIntervalMultiplier));
        Result.AttackInterval = Result.AttackSpeed > KINDA_SMALL_NUMBER ? 1.0f / Result.AttackSpeed : 0.0f;
        Result.Range = AttackRange * (CombatRangeDebuffRemaining > 0.0f
            ? CombatRangeMultiplier : 1.0f);
        Result.CriticalChance = FMath::Clamp(CriticalChanceV2 +
            PermanentCritChanceBonus + SynergyCritChanceBonus, 0.0f, 1.0f);
        Result.CriticalDamage = FMath::Max(1.0f,
            CriticalDamageV2 * PermanentCritDamageMultiplier);
        Result.LifeSteal = FMath::Clamp(LifeStealV2, 0.0f, 1.0f);
        Result.Shield = Shield;
        Result.Level = UnitLevel;
        if (const UGameInstance* GameInstance = GetGameInstance())
            if (const UNSCardCatalogSubsystem* Catalog = GameInstance->GetSubsystem<UNSCardCatalogSubsystem>())
                if (const FNSCardDefinition* Definition = Catalog->FindCard(CardId))
                {
                    Result.Rarity = Definition->Rarity;
                    Result.Cost = Definition->GoldCost;
                }
        ApplyGameplayV2ModifiersToResolvedStats(Result, ExcludedSourcePrefix);
        return Result;
    }
    const float StatusAttack = StatusEffectComponent
        ? StatusEffectComponent->GetAttackMultiplier() : 1.0f;
    const float StatusSpeed = StatusEffectComponent
        ? StatusEffectComponent->GetAttackSpeedMultiplier() : 1.0f;
    const float StatusMove = StatusEffectComponent
        ? StatusEffectComponent->GetMoveSpeedMultiplier() : 1.0f;
    const float StatusDefense = StatusEffectComponent
        ? StatusEffectComponent->GetDefenseBonus() : 0.0f;
    Result.Attack = AttackDamage * StatusAttack * ActiveCombatAttackMultiplier *
        SynergyDamageMultiplier * AbilityCombatDamageMultiplier * ArthurKillDamageMultiplier;
    Result.Defense = FMath::Clamp(PermanentDefenseBonus + StatusDefense +
        (1.0f - SynergyDamageTakenMultiplier), 0.0f, 0.85f);
    Result.MaxHealth = MaxHealth;
    Result.CurrentHealth = Health;
    Result.MoveSpeed = MoveSpeed * StatusMove * (TemporaryBuffRemaining > 0.0f
        ? TemporaryMoveMultiplier : 1.0f) *
        (CombatDebuffRemaining > 0.0f ? CombatMoveMultiplier : 1.0f);
    Result.AttackInterval = AttackInterval * (TemporaryBuffRemaining > 0.0f
        ? TemporaryAttackIntervalMultiplier : 1.0f) *
        (CombatDebuffRemaining > 0.0f ? CombatAttackIntervalMultiplier : 1.0f) *
        SynergyAttackIntervalMultiplier / FMath::Max(0.1f, StatusSpeed);
    Result.AttackSpeed = Result.AttackInterval > KINDA_SMALL_NUMBER
        ? 1.0f / Result.AttackInterval : 0.0f;
    Result.Range = AttackRange * (Ability == ENSCardAbility::PowerfulFamilySmugglerArsenal
        ? GetAbilityParameter(TEXT("range_multiplier"), 1.12f) : 1.0f) *
        (CombatRangeDebuffRemaining > 0.0f ? CombatRangeMultiplier : 1.0f);
    Result.CriticalChance = PermanentCritChanceBonus + SynergyCritChanceBonus +
        ((Ability == ENSCardAbility::BastetCritical ||
            Ability == ENSCardAbility::RoundTableRoyalArcher ||
            Ability == ENSCardAbility::PowerfulFamilyGunslingerPrecision)
            ? GetAbilityParameter(TEXT("critical_chance"),
                Ability == ENSCardAbility::BastetCritical ? 0.35f : 0.14f)
            : Ability == ENSCardAbility::RoundTableLancelotDuel
                ? GetAbilityParameter(TEXT("duel_crit_chance"), 0.16f) : 0.0f);
    Result.CriticalDamage = (Ability == ENSCardAbility::BastetCritical
        ? GetAbilityParameter(TEXT("critical_multiplier"), 2.0f)
        : Ability == ENSCardAbility::RoundTableLancelotDuel
            ? GetAbilityParameter(TEXT("duel_crit_multiplier"), 1.75f)
            : Ability == ENSCardAbility::RoundTableRoyalArcher ||
                Ability == ENSCardAbility::PowerfulFamilyGunslingerPrecision
                ? GetAbilityParameter(TEXT("critical_multiplier"), 1.70f) : 2.0f) *
        PermanentCritDamageMultiplier;
    Result.Shield = Shield;
    Result.CombatRole = CombatRole;
    Result.Level = UnitLevel;
    if (const UGameInstance* GameInstance = GetGameInstance())
        if (const UNSCardCatalogSubsystem* Catalog = GameInstance->GetSubsystem<UNSCardCatalogSubsystem>())
            if (const FNSCardDefinition* Definition = Catalog->FindCard(CardId))
            {
                Result.Rarity = Definition->Rarity;
                Result.Cost = Definition->GoldCost;
                const int32 Copies = FMath::Max(1, 1 << FMath::Clamp(UnitLevel - 1, 0, 4));
                Result.SaleValue = FMath::Max(1, FMath::FloorToInt(
                    Definition->GoldCost * Copies * Catalog->GetBalance().SellRefundRatio));
            }
    ApplyGameplayV2ModifiersToResolvedStats(Result, ExcludedSourcePrefix);
    return Result;
}

bool ANSBoardUnit::ConfigureCombatV2ForTest(const FNSWarriorStatsV2& Stats,
    const FNSWarriorActionDefinition& Action, const ENSWarriorRole PrimaryRole,
    const ENSWarriorRole SecondaryRole)
{
    if (!ConfigureRuntimeCombatV2(Stats, Action, PrimaryRole, SecondaryRole))
        return false;
    if (ManaComponent)
        ManaComponent->Configure(NSGameplayV2Tuning::MakePrototypeManaConfig(),
            Action.ActionType == ENSCombatActionType::Heal
                ? NSGameplayV2Tuning::MakePrototypeHealSpecial()
                : NSGameplayV2Tuning::MakePrototypeDamageSpecial());
    return true;
}

bool ANSBoardUnit::ConfigureRuntimeCombatV2(const FNSWarriorStatsV2& Stats,
    const FNSWarriorActionDefinition& Action, const ENSWarriorRole PrimaryRole,
    const ENSWarriorRole SecondaryRole)
{
    if (!HasAuthority() || !Stats.IsValid() || !Action.IsValid() ||
        PrimaryRole == ENSWarriorRole::None || PrimaryRole == SecondaryRole)
        return false;
    CombatDesignVersion = ENSCombatDesignVersion::ModularV2;
    PrimaryRoleV2 = PrimaryRole;
    SecondaryRoleV2 = SecondaryRole;
    BaseStatsV2 = Stats;
    ActionV2 = Action;
    MemberMaxHealth = Stats.MaxHealth;
    MaxHealth = Stats.MaxHealth;
    Health = MaxHealth;
    AttackDamage = Stats.Attack;
    DefenseV2 = Stats.Defense;
    MoveSpeed = Stats.MoveSpeed;
    AttackInterval = 1.0f / FMath::Max(0.01f, Stats.AttackSpeed);
    AttackRange = Action.Range > 0.0f ? Action.Range : Stats.AttackRange;
    CriticalChanceV2 = Stats.CriticalChance;
    CriticalDamageV2 = Stats.CriticalDamage;
    LifeStealV2 = Stats.LifeSteal;
    CombatRole = ENSCombatRole::None;
    if (ManaComponent) ManaComponent->DisableGameplayV2();
    if (VisualComponent) VisualComponent->RefreshDefinition();
    if (PrimitiveVisualComponent) PrimitiveVisualComponent->SyncPresentationNow();
    return true;
}

void ANSBoardUnit::GetInspectionBuffs(TArray<FNSBuffInstance>& OutBuffs) const
{
    OutBuffs = PermanentBuffs;
    if (TargetMarkRemaining > 0.0f)
    {
        FNSBuffInstance Mark;
        Mark.BuffId = FGuid(0, 0, 0, 3);
        Mark.Source = TEXT("FamilyTargetMark");
        Mark.DisplayName = TEXT("ALVO MARCADO");
        Mark.Description = TEXT("Recebe dano ampliado enquanto a marca estiver ativa.");
        Mark.Persistence = ENSBuffPersistence::TemporaryCombat;
        Mark.Magnitude = TargetMarkDamageTakenMultiplier - 1.0f;
        Mark.RemainingDuration = TargetMarkRemaining;
        Mark.Tooltip = TEXT("Temporario de Combate");
        OutBuffs.Add(Mark);
    }
    if (TemporaryBuffRemaining > 0.0f)
    {
        FNSBuffInstance Buff;
        Buff.BuffId = FGuid(0, 0, 0, 1);
        Buff.Source = TEXT("TemporarySupport");
        Buff.DisplayName = TEXT("Efeito Temporario");
        Buff.Description = TEXT("Modificador com duracao limitada.");
        Buff.Persistence = ENSBuffPersistence::TemporaryCombat;
        Buff.Duration = TemporaryBuffRemaining;
        Buff.RemainingDuration = TemporaryBuffRemaining;
        Buff.Modifiers.MoveSpeedMultiplier = TemporaryMoveMultiplier;
        Buff.Modifiers.AttackSpeedMultiplier = 1.0f /
            FMath::Max(0.1f, TemporaryAttackIntervalMultiplier);
        Buff.Tooltip = TEXT("Temporario");
        OutBuffs.Add(Buff);
    }
}

float ANSBoardUnit::GetFacingTargetColumn() const
{
    if (const ANSBoardUnit* Target = CurrentTarget.Get()) return Target->GetVisualColumn();
    return NAN;
}

float ANSBoardUnit::GetEffectiveCombatRangeForPresentation() const
{
    if (CombatDesignVersion == ENSCombatDesignVersion::ModularV2)
        return AttackRange * (CombatRangeDebuffRemaining > 0.0f
            ? CombatRangeMultiplier : 1.0f);

    const float FamilyRangeMultiplier =
        Ability == ENSCardAbility::PowerfulFamilySmugglerArsenal
        ? GetAbilityParameter(TEXT("range_multiplier"), 1.12f) : 1.0f;
    return AttackRange * FamilyRangeMultiplier *
        (CombatRangeDebuffRemaining > 0.0f ? CombatRangeMultiplier : 1.0f);
}

void ANSBoardUnit::EmitVisualGameplayEvent(const ENSVisualGameplayEventType Type,
    const float Value, const FString& Context) const
{
    FNSVisualEffectScope PresentationScope(this);
    if (UNSVisualEffectSubsystem* Effects = GetWorld()
        ? GetWorld()->GetSubsystem<UNSVisualEffectSubsystem>() : nullptr)
    {
        FNSVisualGameplayEvent Event;
        Event.Type = Type;
        Event.EntityInstanceId = SourceCardInstanceId;
        Event.VisualId = VisualId;
        Event.BoardPosition = FVector2D(VisualColumn, VisualRow);
        Event.Value = Value;
        Event.Context = Context;
        Effects->EmitGameplayEvent(Event);
    }
}

float ANSBoardUnit::GetAbilityParameter(const FName Parameter, const float Fallback) const
{
    const UGameInstance* GameInstance = GetGameInstance();
    const UNSCardCatalogSubsystem* Catalog = GameInstance
        ? GameInstance->GetSubsystem<UNSCardCatalogSubsystem>() : nullptr;
    const FNSCardDefinition* Definition = Catalog ? Catalog->FindCard(CardId) : nullptr;
    if (!Definition)
    {
        return Fallback;
    }
    const float* Value = Definition->AbilityParameters.Find(Parameter);
    return Value ? *Value : Fallback;
}
