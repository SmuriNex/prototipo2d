#include "Units/NSBoardUnit.h"

#include "Board/NSBoardGrid.h"
#include "Board/NSBoardField.h"
#include "Cards/NSCardCatalogSubsystem.h"
#include "Combat/NSCombatCoordinatorComponent.h"
#include "Engine/GameInstance.h"
#include "Net/UnrealNetwork.h"
#include "Components/SceneComponent.h"
#include "Visual/NSBoardUnitVisualComponent.h"
#include "Visual/NSVisualEffectSubsystem.h"

ANSBoardUnit::ANSBoardUnit()
{
    PrimaryActorTick.bCanEverTick = true;
    bReplicates = true;
    SetReplicateMovement(false);
    SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
    SetRootComponent(SceneRoot);
    VisualComponent = CreateDefaultSubobject<UNSBoardUnitVisualComponent>(TEXT("UnitVisual"));
    VisualComponent->SetupAttachment(SceneRoot);
}

void ANSBoardUnit::Tick(const float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    if (!HasAuthority() || !bInCombat || !bAlive)
    {
        return;
    }

    AttackCooldown = FMath::Max(0.0f, AttackCooldown - DeltaSeconds);
    CombatDebuffRemaining = FMath::Max(0.0f, CombatDebuffRemaining - DeltaSeconds);
    CombatRangeDebuffRemaining = FMath::Max(0.0f, CombatRangeDebuffRemaining - DeltaSeconds);
    TargetMarkRemaining = FMath::Max(0.0f, TargetMarkRemaining - DeltaSeconds);
    RootRemaining = FMath::Max(0.0f, RootRemaining - DeltaSeconds);
    ControlResistanceRemaining = FMath::Max(0.0f, ControlResistanceRemaining - DeltaSeconds);
    RecentlyPulledRemaining = FMath::Max(0.0f, RecentlyPulledRemaining - DeltaSeconds);
    if (ControlResistanceRemaining <= 0.0f) ControlDurationMultiplier = 1.0f;
    if (CombatRangeDebuffRemaining <= 0.0f) CombatRangeMultiplier = 1.0f;
    if (TargetMarkRemaining <= 0.0f) TargetMarkDamageTakenMultiplier = 1.0f;
    if (AbilityCombatDamageRemaining > 0.0f)
    {
        AbilityCombatDamageRemaining = FMath::Max(0.0f, AbilityCombatDamageRemaining - DeltaSeconds);
        if (AbilityCombatDamageRemaining <= 0.0f) AbilityCombatDamageMultiplier = 1.0f;
    }
    if (ForcedMovementRemaining > 0.0f)
    {
        const float Step = FMath::Min(ForcedMovementRemaining, DeltaSeconds);
        VisualColumn = FMath::Clamp(VisualColumn + ForcedMovementDirection.X * ForcedMovementSpeed * Step,
            0.0f, static_cast<float>(NSBoardGrid::TotalColumns - 1));
        VisualRow = FMath::Clamp(VisualRow + ForcedMovementDirection.Y * ForcedMovementSpeed * Step,
            0.0f, static_cast<float>(NSBoardGrid::Rows - 1));
        ForcedMovementRemaining -= Step;
    }
    if (TemporaryBuffRemaining > 0.0f)
    {
        TemporaryBuffRemaining = FMath::Max(0.0f, TemporaryBuffRemaining - DeltaSeconds);
        if (TemporaryHealthDrainPerSecond > 0.0f)
        {
            Health = FMath::Max(1.0f, Health - MaxHealth * TemporaryHealthDrainPerSecond * DeltaSeconds);
        }
    }
    if (!CurrentTarget.IsValid() || !CurrentTarget->IsUnitAlive())
    {
        CurrentTarget = FindNearestEnemy();
    }

    if (!CurrentFieldTarget.IsValid() || !CurrentFieldTarget->IsTargetable() ||
        CurrentFieldTarget->GetOwningTeam() == Team)
    {
        CurrentFieldTarget = FindNearestEnemyField();
    }

    ANSBoardUnit* Target = CurrentTarget.Get();
    ANSBoardField* FieldTarget = CurrentFieldTarget.Get();
    const FVector2D CurrentPosition(VisualColumn, VisualRow);
    const float UnitDistance = Target
        ? FVector2D::Distance(CurrentPosition,
            FVector2D(Target->GetVisualColumn(), Target->GetVisualRow()))
        : TNumericLimits<float>::Max();
    const float FieldDistance = FieldTarget
        ? FVector2D::Distance(CurrentPosition,
            FVector2D(FieldTarget->GetGridColumn(), FieldTarget->GetGridRow()))
        : TNumericLimits<float>::Max();
    // Estruturas interceptam inimigos apenas quando estao realmente no caminho.
    // Assim continuam sendo alvos relevantes sem substituir os guerreiros como prioridade.
    const bool bAttackField = FieldTarget && FieldDistance <= UnitDistance + 0.12f;
    if (!Target && !bAttackField)
    {
        return;
    }

    const FVector2D TargetPosition = bAttackField
        ? FVector2D(FieldTarget->GetGridColumn(), FieldTarget->GetGridRow())
        : FVector2D(Target->GetVisualColumn(), Target->GetVisualRow());
    const FVector2D ToTarget = TargetPosition - CurrentPosition;
    const float Distance = ToTarget.Size();
    const float EffectiveMoveSpeed = MoveSpeed * (TemporaryBuffRemaining > 0.0f
        ? TemporaryMoveMultiplier : 1.0f) *
        (CombatDebuffRemaining > 0.0f ? CombatMoveMultiplier : 1.0f);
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
        bMovedDuringCombat = true;
        return;
    }
    if (Distance <= EffectiveAttackRange)
    {
        if (AttackCooldown <= 0.0f)
        {
            float EffectiveDamage = Kind == ENSBoardUnitKind::Soldier
                ? AttackDamage * static_cast<float>(GetActiveMemberCount())
                : AttackDamage * ActiveCombatAttackMultiplier;
            EffectiveDamage *= ChampionAttackMultiplier * SynergyDamageMultiplier *
                AbilityCombatDamageMultiplier * ArthurKillDamageMultiplier;
            if (!bAttackField && Ability == ENSCardAbility::RoundTableLancelotDuel)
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
            if (!bAttackField && Ability == ENSCardAbility::AnubisSpear)
            {
                EffectiveDamage += Target->GetMaxHealth() *
                    GetAbilityParameter(TEXT("max_health_damage_ratio"), 0.025f);
                if (Target->GetHealth() / FMath::Max(1.0f, Target->GetMaxHealth()) <=
                    GetAbilityParameter(TEXT("execute_threshold"), 0.16f))
                    EffectiveDamage *= 1.45f;
            }
            if (!bAttackField && Ability == ENSCardAbility::SootSaboteur && CombatAttackCount == 0)
                EffectiveDamage *= 1.0f + GetAbilityParameter(TEXT("opening_blast_ratio"), 0.35f);
            if (!bAttackField && Ability == ENSCardAbility::PowerfulFamilyCaporegimeCommand &&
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
            if (!bAttackField && Ability == ENSCardAbility::PowerfulFamilyInfiltratorAmbush)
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
            if (bAttackField && Ability == ENSCardAbility::PowerfulFamilyDemolitionistBlast)
                EffectiveDamage *= GetAbilityParameter(TEXT("field_damage_multiplier"), 1.40f);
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
                if (!bAttackField && Target &&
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
            else if (!bAttackField && Ability == ENSCardAbility::ArmoredWelder &&
                Target->GetMaxHealth() >= GetAbilityParameter(TEXT("high_health_threshold"), 140.0f))
            {
                EffectiveDamage *= GetAbilityParameter(TEXT("high_health_bonus"), 1.10f);
            }
            if (!bAttackField && Ability == ENSCardAbility::RoundTablePercivalPierce)
            {
                EffectiveDamage = (EffectiveDamage + Target->GetMaxHealth() *
                    GetAbilityParameter(TEXT("max_health_damage_ratio"), 0.030f)) *
                    GetAbilityParameter(TEXT("pierce_damage_multiplier"), 1.0f);
            }
            if (!bAttackField && Ability == ENSCardAbility::RoundTableRoyalArcher)
            {
                EffectiveDamage *= GetAbilityParameter(TEXT("precision_damage_multiplier"), 1.08f);
            }
            const bool bTargetAliveBeforeHit = !bAttackField && Target && Target->IsUnitAlive();
            if (bAttackField)
            {
                FieldTarget->ReceiveUnitDamage(
                    EffectiveDamage * PermanentFieldDamageMultiplier, this);
            }
            else
            {
                if (bChampion && Target->IsChampion())
                    EffectiveDamage *= EnemyChampionDamageMultiplier;
                Target->ReceiveUnitDamage(EffectiveDamage, this, bCritical);
            }
            if (UNSVisualEffectSubsystem* Effects = GetWorld()
                ? GetWorld()->GetSubsystem<UNSVisualEffectSubsystem>() : nullptr)
            {
                Effects->EmitUnitAttack(VisualId, CurrentPosition, TargetPosition, bCritical);
                if (bCritical)
                    Effects->EmitNamed(TEXT("critical_impact"), ENSVisualEffectType::Critical,
                        TargetPosition, TargetPosition, 0.48f, 0.0f, 1.25f, true);
            }
            if (VisualComponent) VisualComponent->NotifyAttack();
            if (!bAttackField && Ability == ENSCardAbility::DesertChariotPush && Target->IsUnitAlive())
            {
                const bool bControlled = Target->IsRooted() || Target->IsSlowed();
                Target->VisualColumn = FMath::Clamp(Target->VisualColumn +
                    (bInvasionAttacker ? -1.0f : 1.0f) *
                    GetAbilityParameter(TEXT("push_distance"), 0.55f) *
                    (bControlled ? SynergyPushMultiplier : 1.0f),
                    0.0f, static_cast<float>(NSBoardGrid::TotalColumns - 1));
            }
            if (!bAttackField && Ability == ENSCardAbility::RaAreaHeal)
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
            if (!bAttackField && Ability == ENSCardAbility::SobekChampion)
                HealUnit(EffectiveDamage * GetAbilityParameter(TEXT("lifesteal"), 0.06f), this);
            if (!bAttackField && Ability == ENSCardAbility::ThothScribe && Target->IsUnitAlive())
                Target->ApplyCombatDebuff(1.0f,
                    1.0f + GetAbilityParameter(TEXT("enemy_interval_debuff"), 0.08f), 1.5f);
            if (!bAttackField && Ability == ENSCardAbility::BrassAutomaton &&
                Target->IsUnitAlive() && CombatAttackCount == 0)
                Target->ApplyForcedMovement(FVector2D(bInvasionAttacker ? -1.0f : 1.0f, 0.0f),
                    GetAbilityParameter(TEXT("push_distance"), 0.4f), 0.25f);
            if (!bAttackField && Ability == ENSCardAbility::TeslaEngineer &&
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
            if (!bAttackField && Ability == ENSCardAbility::SteamFieldMedic &&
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
            if (!bAttackField && Ability == ENSCardAbility::PowerfulFamilyDonCommand &&
                Target->IsUnitAlive())
            {
                Target->ApplyTargetMark(
                    GetAbilityParameter(TEXT("marked_target_damage_multiplier"), 1.08f),
                    GetAbilityParameter(TEXT("mark_duration"), 2.60f));
            }
            if (!bAttackField && Ability == ENSCardAbility::PowerfulFamilyConsigliereMark &&
                Target->IsUnitAlive())
            {
                Target->ApplyTargetMark(GetAbilityParameter(TEXT("mark_damage_multiplier"), 1.12f),
                    GetAbilityParameter(TEXT("mark_duration"), 2.80f));
                Target->ApplyCombatDebuff(1.0f,
                    GetAbilityParameter(TEXT("enemy_attack_interval_multiplier"), 1.12f),
                    GetAbilityParameter(TEXT("mark_duration"), 2.80f));
            }
            if (!bAttackField && Ability == ENSCardAbility::PowerfulFamilyShotgunnerCone &&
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
            if (!bAttackField && Ability == ENSCardAbility::PowerfulFamilyDemolitionistBlast &&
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
            if (!bAttackField && Ability == ENSCardAbility::PowerfulFamilyUndergroundMedic &&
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
            if (!bAttackField && Ability == ENSCardAbility::RoundTableArthurCleave &&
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
            if (!bAttackField && Ability == ENSCardAbility::RoundTableMerlinWard &&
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
            if (!bAttackField && Ability == ENSCardAbility::RoundTableGalahadGrail &&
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
            if (!bAttackField && Ability == ENSCardAbility::RoundTableAvalonWitch &&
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
            if (!bAttackField && Ability == ENSCardAbility::RoundTableTableGuardian &&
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
                SynergyAttackIntervalMultiplier;
            if (Ability == ENSCardAbility::SekhmetFury &&
                Health / FMath::Max(1.0f, MaxHealth) <=
                    GetAbilityParameter(TEXT("low_health_threshold"), 0.5f))
                AttackCooldown /= GetAbilityParameter(TEXT("low_health_attack_speed"), 1.18f);
            bAttackedDuringCombat = true;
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
    bMovedDuringCombat = true;
}

void ANSBoardUnit::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);
    DOREPLIFETIME(ANSBoardUnit, Team);
    DOREPLIFETIME(ANSBoardUnit, Kind);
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
}

void ANSBoardUnit::InitializeUnit(const ENSBoardUnitKind NewKind, const ENSBoardUnitTeam NewTeam,
    const int32 NewRow, const int32 NewColumn, const int32 NewVariant, const int32 NewLevel,
    const int32 NewStackCount, const FName NewVisualId, const ENSCardAbility NewAbility,
    const FGuid NewSourceCardInstanceId, const FName NewCardId,
    const FName NewSpecializationId, const bool bNewSpecializationChosen)
{
    Kind = NewKind;
    Team = NewTeam;
    GridRow = FMath::Clamp(NewRow, 0, NSBoardGrid::Rows - 1);
    GridColumn = FMath::Clamp(NewColumn, 0, NSBoardGrid::TotalColumns - 1);
    Variant = FMath::Clamp(NewVariant, 1, 10);
    UnitLevel = FMath::Clamp(NewLevel, 1, 5);
    StackCount = Kind == ENSBoardUnitKind::Soldier ? FMath::Max(1, NewStackCount) : 1;
    Ability = NewAbility;
    CardId = NewCardId;
    SpecializationId = NAME_None;
    bSpecializationChosen = false;
    SourceCardInstanceId = NewSourceCardInstanceId;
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
                if (bNewSpecializationChosen && NewLevel >= 3 &&
                    Definition->Specializations.ContainsByPredicate(
                        [NewSpecializationId](const FNSSpecializationDefinition& Spec)
                        { return Spec.SpecializationId == NewSpecializationId; }))
                {
                    SpecializationId = NewSpecializationId;
                    bSpecializationChosen = true;
                }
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
    Health = MaxHealth;
    bAlive = true;
    bInCombat = false;
    if (VisualComponent) VisualComponent->RefreshDefinition();
}

bool ANSBoardUnit::UpgradeToLevel(const int32 NewLevel)
{
    if (bForceNextUpgradeFailureForTest)
    {
        bForceNextUpgradeFailureForTest = false;
        return false;
    }
    if (Kind != ENSBoardUnitKind::Warrior || NewLevel != UnitLevel + 1 || NewLevel > 5)
    {
        return false;
    }
    UnitLevel = NewLevel;
    RebuildPermanentModifiers();
    Health = MaxHealth;
    bAlive = true;
    if (VisualComponent) VisualComponent->RefreshDefinition();
    EmitVisualGameplayEvent(ENSVisualGameplayEventType::Evolved,
        static_cast<float>(UnitLevel), TEXT("WarriorLevel"));
    return true;
}

bool ANSBoardUnit::ChooseSpecialization(const FName NewSpecializationId)
{
    if (Kind != ENSBoardUnitKind::Warrior || UnitLevel < 3 ||
        bSpecializationChosen || NewSpecializationId.IsNone()) return false;
    const UGameInstance* GameInstance = GetGameInstance();
    const UNSCardCatalogSubsystem* Catalog = GameInstance
        ? GameInstance->GetSubsystem<UNSCardCatalogSubsystem>() : nullptr;
    const FNSCardDefinition* Definition = Catalog ? Catalog->FindCard(CardId) : nullptr;
    if (!Definition || !Definition->Specializations.ContainsByPredicate(
        [NewSpecializationId](const FNSSpecializationDefinition& Spec)
        { return Spec.SpecializationId == NewSpecializationId; })) return false;
    SpecializationId = NewSpecializationId;
    bSpecializationChosen = true;
    RebuildPermanentModifiers();
    return true;
}

void ANSBoardUnit::RestoreLevelForTransaction(const int32 PreviousLevel)
{
    UnitLevel = FMath::Clamp(PreviousLevel, 1, 5);
    // Uma fusao que falha depois de aplicar temporariamente o NV5 precisa
    // retirar tambem o Capstone. Reconfigurar apenas os atributos-base deixava
    // os multiplicadores permanentes do ramo presos na unidade.
    RebuildPermanentModifiers();
}

void ANSBoardUnit::SetGridCell(const int32 NewRow, const int32 NewColumn)
{
    GridRow = FMath::Clamp(NewRow, 0, NSBoardGrid::Rows - 1);
    GridColumn = FMath::Clamp(NewColumn, 0, NSBoardGrid::TotalColumns - 1);
    const FVector2D Offset = GetFormationOffset();
    VisualRow = static_cast<float>(GridRow) + Offset.Y;
    VisualColumn = static_cast<float>(GridColumn) + Offset.X;
}

void ANSBoardUnit::SetCombatCoordinator(UNSCombatCoordinatorComponent* Coordinator)
{
    CombatCoordinator = Coordinator;
}

void ANSBoardUnit::ConfigureFormation(const int32 NewFormationIndex, const int32 NewFormationCount)
{
    FormationCount = FMath::Max(1, NewFormationCount);
    FormationIndex = FMath::Clamp(NewFormationIndex, 0, FormationCount - 1);
    const FVector2D Offset = GetFormationOffset();
    VisualColumn = static_cast<float>(GridColumn) + Offset.X;
    VisualRow = static_cast<float>(GridRow) + Offset.Y;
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
    Health = MaxHealth;
}

void ANSBoardUnit::SetStackCount(const int32 NewStackCount, const bool bRestoreHealth)
{
    if (Kind != ENSBoardUnitKind::Soldier)
    {
        return;
    }

    const float PreviousHealthRatio = MaxHealth > 0.0f ? Health / MaxHealth : 1.0f;
    StackCount = FMath::Max(1, NewStackCount);
    ConfigureStats();
    Health = bRestoreHealth ? MaxHealth : FMath::Clamp(MaxHealth * PreviousHealthRatio, 0.0f, MaxHealth);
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
    if (!bAlive)
    {
        return;
    }

    bInCombat = true;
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
    TargetMarkDamageTakenMultiplier = 1.0f;
    TargetMarkRemaining = 0.0f;
    AbilityCombatDamageMultiplier = 1.0f;
    AbilityCombatDamageRemaining = 0.0f;
    ArthurKillDamageMultiplier = 1.0f;
    CurrentTarget.Reset();
    CurrentFieldTarget.Reset();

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

void ANSBoardUnit::ResetForPreparation()
{
    const FVector2D Offset = GetFormationOffset();
    VisualRow = static_cast<float>(GridRow) + Offset.Y;
    VisualColumn = static_cast<float>(GridColumn) + Offset.X;
    Health = MaxHealth;
    bAlive = true;
    bInCombat = false;
    bMovedDuringCombat = false;
    bAttackedDuringCombat = false;
    Shield = PermanentShieldBonus;
    if (Ability == ENSCardAbility::KhepriScarab)
        Shield += MaxHealth * GetAbilityParameter(TEXT("shield_ratio"), 0.12f);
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
    ForcedMovementRemaining = 0.0f;
    ActiveCombatAttackMultiplier = 1.0f;
    AbilityCombatDamageMultiplier = 1.0f;
    AbilityCombatDamageRemaining = 0.0f;
    ArthurKillDamageMultiplier = 1.0f;
    CurrentTarget.Reset();
    CurrentFieldTarget.Reset();
}

void ANSBoardUnit::ReceiveUnitDamage(const float Damage, ANSBoardUnit* DamageSource,
    const bool bCritical)
{
    if (!bAlive || Damage <= 0.0f || !DamageSource || DamageSource->GetUnitTeam() == Team)
    {
        return;
    }

    float EffectiveDamage = Damage;
    if (TargetMarkRemaining > 0.0f)
        EffectiveDamage *= TargetMarkDamageTakenMultiplier;
    bool bDefensiveAbilityApplied = false;
    if (Ability == ENSCardAbility::MedjayBaseGuard &&
        VisualColumn <= GetAbilityParameter(TEXT("base_guard_columns"), 1.5f))
    {
        EffectiveDamage *= 1.0f - GetAbilityParameter(TEXT("base_damage_reduction"), 0.28f);
        bDefensiveAbilityApplied = true;
    }
    else if (Ability == ENSCardAbility::KeyGuard)
    {
        EffectiveDamage *= 1.0f - GetAbilityParameter(TEXT("damage_reduction"), 0.18f);
        bDefensiveAbilityApplied = true;
    }
    else if (Ability == ENSCardAbility::RoundTableBlackKnight)
    {
        EffectiveDamage *= 1.0f - GetAbilityParameter(TEXT("damage_reduction"), 0.14f);
        bDefensiveAbilityApplied = true;
    }
    else if (Ability == ENSCardAbility::PowerfulFamilyBodyguardIntercept)
    {
        EffectiveDamage *= 1.0f - GetAbilityParameter(TEXT("damage_reduction"), 0.10f);
        bDefensiveAbilityApplied = true;
    }

    if (bDefensiveAbilityApplied)
        if (UNSVisualEffectSubsystem* Effects = GetWorld()
            ? GetWorld()->GetSubsystem<UNSVisualEffectSubsystem>() : nullptr)
            Effects->EmitNamed(Ability == ENSCardAbility::KeyGuard
                    ? TEXT("key_guard_defense_flash")
                    : Ability == ENSCardAbility::RoundTableBlackKnight
                        ? TEXT("camelot_black_ward")
                        : Ability == ENSCardAbility::PowerfulFamilyBodyguardIntercept
                            ? TEXT("family_bodyguard_cover") : TEXT("medjay_defense_flash"),
                ENSVisualEffectType::Shield, FVector2D(VisualColumn, VisualRow),
                FVector2D(VisualColumn, VisualRow), 0.36f);

    const float DurabilityBefore = Health + Shield;
    const bool bWasAlive = bAlive;
    ApplyDamageInternal(EffectiveDamage);
    const float AppliedDamage = FMath::Max(0.0f, DurabilityBefore - (Health + Shield));
    CombatDamageReceived += AppliedDamage;
    DamageSource->CombatDamageDealt += AppliedDamage;
    if (bWasAlive && !bAlive) ++DamageSource->CombatEliminations;
    if (VisualComponent) VisualComponent->NotifyDamage(EffectiveDamage, bCritical);
}

void ANSBoardUnit::ReceiveFieldDamage(const float Damage, ANSBoardField* DamageSource)
{
    if (bAlive && Damage > 0.0f)
    {
        const float DurabilityBefore = Health + Shield;
        ApplyDamageInternal(Damage);
        const float AppliedDamage = FMath::Max(0.0f, DurabilityBefore - (Health + Shield));
        CombatDamageReceived += AppliedDamage;
        if (DamageSource) DamageSource->RecordCombatDamage(AppliedDamage);
        if (VisualComponent) VisualComponent->NotifyDamage(Damage);
    }
}

void ANSBoardUnit::ApplyDamageInternal(float Damage)
{
    Damage *= 1.0f - FMath::Clamp(PermanentDefenseBonus, 0.0f, 0.85f);
    Damage *= SynergyDamageTakenMultiplier;
    if (CombatCoordinator.IsValid())
    {
        Damage *= 1.0f - CombatCoordinator->GetGuardianDamageReduction(this);
    }
    const float Absorbed = FMath::Min(Shield, Damage);
    Shield -= Absorbed;
    Damage -= Absorbed;
    Health = FMath::Max(0.0f, Health - Damage);
    if (UNSVisualEffectSubsystem* Effects = GetWorld()
        ? GetWorld()->GetSubsystem<UNSVisualEffectSubsystem>() : nullptr)
        Effects->EmitNamed(TEXT("hit_feedback"), ENSVisualEffectType::Impact,
            FVector2D(VisualColumn, VisualRow), FVector2D(VisualColumn, VisualRow), 0.24f);
    EmitVisualGameplayEvent(ENSVisualGameplayEventType::DamageReceived, Damage);
    if (Health <= 0.0f)
    {
        if (Ability == ENSCardAbility::KhepriScarab && !bReviveConsumed)
        {
            bReviveConsumed = true;
            Health = MaxHealth * GetAbilityParameter(TEXT("revive_health_ratio"), 0.28f);
            bAlive = true;
            if (UNSVisualEffectSubsystem* Effects = GetWorld()
                ? GetWorld()->GetSubsystem<UNSVisualEffectSubsystem>() : nullptr)
                Effects->EmitNamed(TEXT("shield_gain"), ENSVisualEffectType::Shield,
                    FVector2D(VisualColumn, VisualRow), FVector2D(VisualColumn, VisualRow), 0.72f);
            return;
        }
        bAlive = false;
        bInCombat = false;
        CurrentTarget.Reset();
        CurrentFieldTarget.Reset();
        if (VisualComponent) VisualComponent->NotifyDeath();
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

void ANSBoardUnit::ApplyShield(const float Amount)
{
    if (Amount > 0.0f)
    {
        Shield += Amount;
        if (VisualComponent)
            VisualComponent->NotifyHeal(Amount);
        if (UNSVisualEffectSubsystem* Effects = GetWorld()
            ? GetWorld()->GetSubsystem<UNSVisualEffectSubsystem>() : nullptr)
            Effects->EmitNamed(TEXT("shield_gain"), ENSVisualEffectType::Shield,
                FVector2D(VisualColumn, VisualRow), FVector2D(VisualColumn, VisualRow), 0.62f);
    }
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

void ANSBoardUnit::SetStrategicDamageMultipliers(const float FieldMultiplier,
    const float EnemyChampionMultiplier)
{
    if (FieldMultiplier > 0.0f)
        PermanentFieldDamageMultiplier = FMath::Max(1.0f, FieldMultiplier);
    EnemyChampionDamageMultiplier = FMath::Max(1.0f, EnemyChampionMultiplier);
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
    ApplyTemporaryBuff(MoveMultiplier, 1.0f / FMath::Max(0.1f, AttackSpeedMultiplier), Duration);
    ControlDurationMultiplier = 1.0f - FMath::Clamp(ControlDurationResistance, 0.0f, 0.9f);
    ControlResistanceRemaining = FMath::Max(ControlResistanceRemaining, Duration);
}

void ANSBoardUnit::SetChampion(const bool bNewChampion, const float BasicAttackMultiplier)
{
    bChampion = bNewChampion;
    ChampionAttackMultiplier = bChampion ? FMath::Max(1.0f, BasicAttackMultiplier) : 1.0f;
    EmitVisualGameplayEvent(bChampion ? ENSVisualGameplayEventType::ChampionAssigned
        : ENSVisualGameplayEventType::ChampionReturned, ChampionAttackMultiplier);
}

void ANSBoardUnit::ApplyForcedMovement(const FVector2D& Direction, const float Distance,
    const float Duration)
{
    const float SafeDuration = FMath::Max(0.05f, Duration);
    ForcedMovementDirection = Direction.GetSafeNormal();
    ForcedMovementSpeed = FMath::Max(0.0f, Distance) / SafeDuration;
    ForcedMovementRemaining = SafeDuration;
}

void ANSBoardUnit::HealUnit(const float Amount, ANSBoardUnit* HealingSource)
{
    if (bAlive && Amount > 0.0f)
    {
        const float Before = Health;
        Health = FMath::Min(MaxHealth, Health + Amount);
        if (HealingSource) HealingSource->CombatHealingDone += Health - Before;
        if (VisualComponent && Health > Before)
            VisualComponent->NotifyHeal(Health - Before);
        if (Health > Before)
            if (UNSVisualEffectSubsystem* Effects = GetWorld()
                ? GetWorld()->GetSubsystem<UNSVisualEffectSubsystem>() : nullptr)
                Effects->EmitNamed(TEXT("heal_feedback"), ENSVisualEffectType::Heal,
                    FVector2D(VisualColumn, VisualRow), FVector2D(VisualColumn, VisualRow), 0.58f);
        if (Health > Before)
            EmitVisualGameplayEvent(ENSVisualGameplayEventType::Healed, Health - Before);
    }
}

ANSBoardUnit* ANSBoardUnit::FindNearestEnemy() const
{
    return CombatCoordinator.IsValid() ? CombatCoordinator->SelectTarget(this) : nullptr;
}

ANSBoardField* ANSBoardUnit::FindNearestEnemyField() const
{
    if (!CombatCoordinator.IsValid())
    {
        return nullptr;
    }

    TArray<ANSBoardField*> Fields;
    CombatCoordinator->GetFields(Fields);
    ANSBoardField* Nearest = nullptr;
    float BestDistanceSquared = TNumericLimits<float>::Max();
    const FVector2D Position(VisualColumn, VisualRow);
    for (ANSBoardField* Field : Fields)
    {
        if (!Field || !Field->IsTargetable() || Field->GetOwningTeam() == Team) continue;
        const float DistanceSquared = FVector2D::DistSquared(Position,
            FVector2D(Field->GetGridColumn(), Field->GetGridRow()));
        if (DistanceSquared < BestDistanceSquared)
        {
            BestDistanceSquared = DistanceSquared;
            Nearest = Field;
        }
    }
    return Nearest;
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
    MemberMaxHealth *= PermanentHealthMultiplier;
    MaxHealth *= PermanentHealthMultiplier;
    AttackDamage *= PermanentAttackMultiplier;
    MoveSpeed *= PermanentMoveMultiplier;
    AttackInterval /= FMath::Max(0.1f, PermanentAttackSpeedMultiplier);
    AttackRange += PermanentRangeBonus;
}

void ANSBoardUnit::RebuildPermanentModifiers()
{
    const float PreviousRatio = MaxHealth > 0.0f ? Health / MaxHealth : 1.0f;
    PermanentAttackMultiplier = 1.0f;
    PermanentDefenseBonus = 0.0f;
    PermanentHealthMultiplier = 1.0f;
    PermanentMoveMultiplier = 1.0f;
    PermanentAttackSpeedMultiplier = 1.0f;
    PermanentRangeBonus = 0.0f;
    PermanentCritChanceBonus = 0.0f;
    PermanentCritDamageMultiplier = 1.0f;
    PermanentShieldBonus = 0.0f;
    PermanentFieldDamageMultiplier = 1.0f;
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
        PermanentFieldDamageMultiplier *= FMath::Pow(FMath::Max(0.1f,
            Buff.Modifiers.FieldDamageMultiplier), Stacks);
    }
    if (bSpecializationChosen)
    {
        const UGameInstance* GameInstance = GetGameInstance();
        const UNSCardCatalogSubsystem* Catalog = GameInstance
            ? GameInstance->GetSubsystem<UNSCardCatalogSubsystem>() : nullptr;
        const FNSCardDefinition* Definition = Catalog ? Catalog->FindCard(CardId) : nullptr;
        const FNSSpecializationDefinition* Spec = Definition
            ? Definition->Specializations.FindByPredicate(
                [this](const FNSSpecializationDefinition& Entry)
                { return Entry.SpecializationId == SpecializationId; }) : nullptr;
        auto ApplyModifiers = [this](const FNSBuffModifiers& M)
        {
            PermanentAttackMultiplier *= FMath::Max(0.1f, M.AttackMultiplier);
            PermanentDefenseBonus += M.DefenseBonus;
            PermanentHealthMultiplier *= FMath::Max(0.1f, M.MaxHealthMultiplier);
            PermanentMoveMultiplier *= FMath::Max(0.1f, M.MoveSpeedMultiplier);
            PermanentAttackSpeedMultiplier *= FMath::Max(0.1f, M.AttackSpeedMultiplier);
            PermanentRangeBonus += M.RangeBonus;
            PermanentCritChanceBonus += M.CriticalChanceBonus;
            PermanentCritDamageMultiplier *= FMath::Max(0.1f, M.CriticalDamageMultiplier);
            PermanentShieldBonus += M.ShieldBonus;
            PermanentFieldDamageMultiplier *= FMath::Max(0.1f, M.FieldDamageMultiplier);
        };
        if (Spec)
        {
            ApplyModifiers(Spec->Modifiers);
            if (UnitLevel >= 5) ApplyModifiers(Spec->CapstoneModifiers);
        }
    }
    ConfigureStats();
    Health = FMath::Clamp(MaxHealth * PreviousRatio, 0.0f, MaxHealth);
    Shield = FMath::Max(Shield, PermanentShieldBonus);
}

FNSResolvedUnitStats ANSBoardUnit::GetResolvedStats() const
{
    FNSResolvedUnitStats Result;
    Result.Attack = AttackDamage * ActiveCombatAttackMultiplier * ChampionAttackMultiplier *
        SynergyDamageMultiplier * AbilityCombatDamageMultiplier * ArthurKillDamageMultiplier;
    Result.Defense = FMath::Clamp(PermanentDefenseBonus +
        (1.0f - SynergyDamageTakenMultiplier), 0.0f, 0.85f);
    Result.MaxHealth = MaxHealth;
    Result.CurrentHealth = Health;
    Result.MoveSpeed = MoveSpeed * (TemporaryBuffRemaining > 0.0f
        ? TemporaryMoveMultiplier : 1.0f) *
        (CombatDebuffRemaining > 0.0f ? CombatMoveMultiplier : 1.0f);
    Result.AttackInterval = AttackInterval * (TemporaryBuffRemaining > 0.0f
        ? TemporaryAttackIntervalMultiplier : 1.0f) *
        (CombatDebuffRemaining > 0.0f ? CombatAttackIntervalMultiplier : 1.0f) *
        SynergyAttackIntervalMultiplier;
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
    Result.bChampion = bChampion;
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
    return Result;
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
    if (HasInvasionMomentum())
    {
        FNSBuffInstance Buff;
        Buff.BuffId = FGuid(0, 0, 0, 2);
        Buff.Source = TEXT("InvasionMomentum");
        Buff.DisplayName = TEXT("Momentum de Invasao");
        Buff.Description = TEXT("Bonus inicial concedido ao atacante.");
        Buff.Persistence = ENSBuffPersistence::TemporaryCombat;
        Buff.RemainingDuration = ControlResistanceRemaining;
        Buff.Tooltip = TEXT("Temporario de Combate");
        OutBuffs.Add(Buff);
    }
}

float ANSBoardUnit::GetFacingTargetColumn() const
{
    if (const ANSBoardUnit* Target = CurrentTarget.Get()) return Target->GetVisualColumn();
    if (const ANSBoardField* Target = CurrentFieldTarget.Get())
        return static_cast<float>(Target->GetGridColumn());
    return NAN;
}

void ANSBoardUnit::EmitVisualGameplayEvent(const ENSVisualGameplayEventType Type,
    const float Value, const FString& Context) const
{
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
    if (bSpecializationChosen)
        if (const FNSSpecializationDefinition* Spec = Definition->Specializations.FindByPredicate(
            [this](const FNSSpecializationDefinition& Entry)
            { return Entry.SpecializationId == SpecializationId; }))
            if (const float* SpecializedValue = Spec->AbilityParameters.Find(Parameter))
                return *SpecializedValue;
    const float* Value = Definition->AbilityParameters.Find(Parameter);
    return Value ? *Value : Fallback;
}
