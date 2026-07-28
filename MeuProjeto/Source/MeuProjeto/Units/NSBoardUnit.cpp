#include "Units/NSBoardUnit.h"

#include "Board/NSBoardGrid.h"
#include "EngineUtils.h"
#include "Net/UnrealNetwork.h"

ANSBoardUnit::ANSBoardUnit()
{
    PrimaryActorTick.bCanEverTick = true;
    bReplicates = true;
    SetReplicateMovement(false);
}

void ANSBoardUnit::Tick(const float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    if (!HasAuthority() || !bInCombat || !bAlive)
    {
        return;
    }

    AttackCooldown = FMath::Max(0.0f, AttackCooldown - DeltaSeconds);
    if (!CurrentTarget.IsValid() || !CurrentTarget->IsUnitAlive())
    {
        CurrentTarget = FindNearestEnemy();
    }

    ANSBoardUnit* Target = CurrentTarget.Get();
    if (!Target)
    {
        return;
    }

    const FVector2D CurrentPosition(VisualColumn, VisualRow);
    const FVector2D TargetPosition(Target->GetVisualColumn(), Target->GetVisualRow());
    const FVector2D ToTarget = TargetPosition - CurrentPosition;
    const float Distance = ToTarget.Size();
    if (Distance <= AttackRange)
    {
        if (AttackCooldown <= 0.0f)
        {
            float EffectiveDamage = Kind == ENSBoardUnitKind::Soldier
                ? AttackDamage * static_cast<float>(GetActiveMemberCount())
                : AttackDamage;
            if (Ability == ENSCardAbility::BastetCritical && FMath::FRand() <= 0.35f)
            {
                EffectiveDamage *= 2.0f;
            }
            else if (Ability == ENSCardAbility::NileFireArrow)
            {
                EffectiveDamage += 4.0f; // protótipo do dano de queimadura
            }
            Target->ReceiveUnitDamage(EffectiveDamage, this);
            if (Ability == ENSCardAbility::DesertChariotPush && Target->IsUnitAlive())
            {
                Target->VisualColumn = FMath::Clamp(Target->VisualColumn +
                    (Team == ENSBoardUnitTeam::Player ? 0.55f : -0.55f),
                    0.0f, static_cast<float>(NSBoardGrid::TotalColumns - 1));
            }
            if (Ability == ENSCardAbility::RaAreaHeal)
            {
                for (TActorIterator<ANSBoardUnit> It(GetWorld()); It; ++It)
                {
                    ANSBoardUnit* Ally = *It;
                    if (Ally != this && Ally->GetUnitTeam() == Team && Ally->IsUnitAlive() &&
                        FVector2D::Distance(FVector2D(VisualColumn, VisualRow),
                            FVector2D(Ally->GetVisualColumn(), Ally->GetVisualRow())) <= 1.35f)
                    {
                        Ally->HealUnit(4.0f * static_cast<float>(UnitLevel));
                    }
                }
            }
            AttackCooldown = AttackInterval;
            bAttackedDuringCombat = true;
        }
        return;
    }

    const FVector2D Direction = ToTarget.GetSafeNormal();
    const FVector2D NewPosition = CurrentPosition + Direction * FMath::Min(Distance - AttackRange, MoveSpeed * DeltaSeconds);
    VisualColumn = NewPosition.X;
    VisualRow = NewPosition.Y;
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
    DOREPLIFETIME(ANSBoardUnit, SourceCardInstanceId);
    DOREPLIFETIME(ANSBoardUnit, FormationIndex);
    DOREPLIFETIME(ANSBoardUnit, FormationCount);
    DOREPLIFETIME(ANSBoardUnit, VisualRow);
    DOREPLIFETIME(ANSBoardUnit, VisualColumn);
    DOREPLIFETIME(ANSBoardUnit, Health);
    DOREPLIFETIME(ANSBoardUnit, MaxHealth);
    DOREPLIFETIME(ANSBoardUnit, bAlive);
}

void ANSBoardUnit::InitializeUnit(const ENSBoardUnitKind NewKind, const ENSBoardUnitTeam NewTeam,
    const int32 NewRow, const int32 NewColumn, const int32 NewVariant, const int32 NewLevel,
    const int32 NewStackCount, const FName NewVisualId, const ENSCardAbility NewAbility,
    const FGuid NewSourceCardInstanceId)
{
    Kind = NewKind;
    Team = NewTeam;
    GridRow = FMath::Clamp(NewRow, 0, NSBoardGrid::Rows - 1);
    GridColumn = FMath::Clamp(NewColumn, 0, NSBoardGrid::TotalColumns - 1);
    Variant = FMath::Clamp(NewVariant, 1, 5);
    UnitLevel = FMath::Clamp(NewLevel, 1, 5);
    StackCount = Kind == ENSBoardUnitKind::Soldier ? FMath::Max(1, NewStackCount) : 1;
    Ability = NewAbility;
    SourceCardInstanceId = NewSourceCardInstanceId;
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
    ConfigureStats();
    Health = MaxHealth;
    bAlive = true;
    bInCombat = false;
}

bool ANSBoardUnit::UpgradeToLevel(const int32 NewLevel)
{
    if (Kind != ENSBoardUnitKind::Warrior || NewLevel != UnitLevel + 1 || NewLevel > 5)
    {
        return false;
    }
    UnitLevel = NewLevel;
    ConfigureStats();
    Health = MaxHealth;
    bAlive = true;
    return true;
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
    static const FVector2D FiveMemberOffsets[5] =
    {
        FVector2D(-0.22f, -0.18f), FVector2D(0.0f, -0.20f), FVector2D(0.22f, -0.18f),
        FVector2D(-0.12f, 0.20f), FVector2D(0.12f, 0.20f)
    };
    return FormationCount == 5 && FormationIndex >= 0 && FormationIndex < 5
        ? FiveMemberOffsets[FormationIndex]
        : FVector2D::ZeroVector;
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
    AttackCooldown = FMath::FRandRange(0.0f, 0.18f);
    CurrentTarget.Reset();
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
    CurrentTarget.Reset();
}

void ANSBoardUnit::ReceiveUnitDamage(const float Damage, ANSBoardUnit* DamageSource)
{
    if (!bAlive || Damage <= 0.0f || !DamageSource || DamageSource->GetUnitTeam() == Team)
    {
        return;
    }

    float EffectiveDamage = Damage;
    if (Ability == ENSCardAbility::MedjayBaseGuard && VisualColumn <= 1.5f)
    {
        EffectiveDamage *= 0.72f;
    }
    else if (Ability == ENSCardAbility::KeyGuard)
    {
        EffectiveDamage *= 0.82f;
    }

    Health = FMath::Max(0.0f, Health - EffectiveDamage);
    if (Health <= 0.0f)
    {
        bAlive = false;
        bInCombat = false;
        CurrentTarget.Reset();
    }
}

void ANSBoardUnit::HealUnit(const float Amount)
{
    if (bAlive && Amount > 0.0f)
    {
        Health = FMath::Min(MaxHealth, Health + Amount);
    }
}

ANSBoardUnit* ANSBoardUnit::FindNearestEnemy() const
{
    ANSBoardUnit* NearestEnemy = nullptr;
    float NearestDistanceSquared = TNumericLimits<float>::Max();
    const FVector2D CurrentPosition(VisualColumn, VisualRow);
    for (TActorIterator<ANSBoardUnit> It(GetWorld()); It; ++It)
    {
        ANSBoardUnit* Candidate = *It;
        if (Candidate == this || !Candidate->IsUnitAlive() || Candidate->GetUnitTeam() == Team)
        {
            continue;
        }

        const FVector2D CandidatePosition(Candidate->GetVisualColumn(), Candidate->GetVisualRow());
        const float DistanceSquared = FVector2D::DistSquared(CurrentPosition, CandidatePosition);
        if (DistanceSquared < NearestDistanceSquared)
        {
            NearestDistanceSquared = DistanceSquared;
            NearestEnemy = Candidate;
        }
    }
    return NearestEnemy;
}

void ANSBoardUnit::ConfigureStats()
{
    float HealthMultiplier = 1.0f;
    float DamageMultiplier = 1.0f;
    switch (UnitLevel)
    {
    case 2:
        HealthMultiplier = DamageMultiplier = 1.70f;
        break;
    case 3:
        HealthMultiplier = DamageMultiplier = 2.80f;
        break;
    case 4:
        HealthMultiplier = DamageMultiplier = 4.60f;
        break;
    case 5:
        HealthMultiplier = DamageMultiplier = 7.40f;
        break;
    default:
        break;
    }

    if (Kind == ENSBoardUnitKind::Soldier)
    {
        MemberMaxHealth = 65.0f;
        MaxHealth = MemberMaxHealth * static_cast<float>(StackCount);
        AttackDamage = 11.0f;
        MoveSpeed = 0.90f;
        AttackInterval = 0.78f;
    }
    else if (Kind == ENSBoardUnitKind::Enemy)
    {
        MemberMaxHealth = 68.0f + Variant * 3.0f;
        MaxHealth = MemberMaxHealth;
        AttackDamage = 10.0f + Variant;
        MoveSpeed = 0.88f + Variant * 0.025f;
        AttackInterval = 0.80f;
    }
    else
    {
        static const float WarriorHealth[5] = { 100.0f, 82.0f, 132.0f, 72.0f, 94.0f };
        static const float WarriorDamage[5] = { 16.0f, 22.0f, 13.0f, 29.0f, 19.0f };
        static const float WarriorSpeed[5] = { 0.95f, 1.08f, 0.78f, 1.18f, 1.00f };
        const int32 Index = FMath::Clamp(Variant - 1, 0, 4);
        float BaseHealth = WarriorHealth[Index];
        float BaseDamage = WarriorDamage[Index];
        float BaseSpeed = WarriorSpeed[Index];
        AttackRange = 0.58f;
        AttackInterval = 0.72f;

        switch (Ability)
        {
        case ENSCardAbility::BastetCritical:
            BaseHealth = 78.0f; BaseDamage = 21.0f; BaseSpeed = 1.35f; AttackInterval = 0.55f; break;
        case ENSCardAbility::MedjayBaseGuard:
            BaseHealth = 118.0f; BaseDamage = 14.0f; BaseSpeed = 0.82f; break;
        case ENSCardAbility::RaAreaHeal:
            BaseHealth = 92.0f; BaseDamage = 15.0f; BaseSpeed = 0.88f; AttackRange = 1.35f; break;
        case ENSCardAbility::DesertChariotPush:
            BaseHealth = 148.0f; BaseDamage = 20.0f; BaseSpeed = 1.18f; AttackInterval = 0.90f; break;
        case ENSCardAbility::NileFireArrow:
            BaseHealth = 74.0f; BaseDamage = 17.0f; BaseSpeed = 0.82f; AttackRange = 2.20f; break;
        case ENSCardAbility::BoilerWorker:
            BaseHealth = 126.0f; BaseDamage = 15.0f; BaseSpeed = 0.82f; break;
        case ENSCardAbility::PressureRifle:
            BaseHealth = 76.0f; BaseDamage = 21.0f; BaseSpeed = 0.78f; AttackRange = 2.35f; AttackInterval = 0.88f; break;
        case ENSCardAbility::ArmoredWelder:
            BaseHealth = 112.0f; BaseDamage = 8.0f; BaseSpeed = 0.90f; AttackInterval = 0.28f; break;
        case ENSCardAbility::KeyGuard:
            BaseHealth = 158.0f; BaseDamage = 11.0f; BaseSpeed = 0.68f; AttackInterval = 0.82f; break;
        case ENSCardAbility::CoalColossus:
            BaseHealth = 265.0f; BaseDamage = 28.0f; BaseSpeed = 0.62f; AttackRange = 0.72f; AttackInterval = 0.95f; break;
        default:
            break;
        }

        MemberMaxHealth = BaseHealth * HealthMultiplier;
        MaxHealth = MemberMaxHealth;
        AttackDamage = BaseDamage * DamageMultiplier;
        MoveSpeed = BaseSpeed;
    }
}
