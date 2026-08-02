#include "Board/NSBoardField.h"

#include "Board/NSBoardGrid.h"
#include "Cards/NSCardCatalogSubsystem.h"
#include "Combat/NSCombatCoordinatorComponent.h"
#include "Engine/GameInstance.h"
#include "Units/NSBoardUnit.h"
#include "Components/SceneComponent.h"
#include "Visual/NSBoardFieldVisualComponent.h"
#include "Visual/NSVisualEffectSubsystem.h"

ANSBoardField::ANSBoardField()
{
    PrimaryActorTick.bCanEverTick = true;
    bReplicates = true;
    SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
    SetRootComponent(SceneRoot);
    VisualComponent = CreateDefaultSubobject<UNSBoardFieldVisualComponent>(TEXT("FieldVisual"));
    VisualComponent->SetupAttachment(SceneRoot);
}

void ANSBoardField::InitializeField(const int32 NewRow, const int32 NewColumn,
    const FNSCardInstance& Card, const FNSCardDefinition& Definition,
    const ENSBoardUnitTeam NewOwningTeam)
{
    GridRow = FMath::Clamp(NewRow, 0, NSBoardGrid::Rows - 1);
    GridColumn = FMath::Clamp(NewColumn, 0, NSBoardGrid::TotalColumns - 1);
    OwningTeam = NewOwningTeam;
    Level = FMath::Clamp(Card.Level, 1, 3);
    CardId = Card.CardId;
    SourceCardInstanceId = Card.InstanceId;
    VisualId = Definition.VisualId;
    Ability = Definition.Ability;
    Parameters = Definition.AbilityParameters;
    BaseDamage = Definition.BaseDamage;
    AttackInterval = Definition.AttackInterval;
    BaseMaxHealth = FMath::Max(1.0f, Definition.BaseHealth);
    if (const UGameInstance* GameInstance = GetGameInstance())
    {
        if (const UNSCardCatalogSubsystem* Catalog = GameInstance->GetSubsystem<UNSCardCatalogSubsystem>())
        {
            const TArray<float>& Multipliers = Catalog->GetBalance().FieldLevelMultipliers;
            if (Multipliers.IsValidIndex(Level - 1)) LevelMultiplier = Multipliers[Level - 1];
        }
    }
    PermanentBuffs = Card.PermanentBuffs;
    RebuildPermanentModifiers();
    RecalculateHealth(true);
    bAlive = true;
    if (VisualComponent) VisualComponent->RefreshDefinition();
}

bool ANSBoardField::UpgradeToLevel(const int32 NewLevel)
{
    if (NewLevel != Level + 1 || NewLevel > 3) return false;
    Level = NewLevel;
    if (const UGameInstance* GameInstance = GetGameInstance())
        if (const UNSCardCatalogSubsystem* Catalog = GameInstance->GetSubsystem<UNSCardCatalogSubsystem>())
            if (Catalog->GetBalance().FieldLevelMultipliers.IsValidIndex(Level - 1))
                LevelMultiplier = Catalog->GetBalance().FieldLevelMultipliers[Level - 1];
    RecalculateHealth(true);
    bAlive = true;
    if (VisualComponent) VisualComponent->RefreshDefinition();
    EmitVisualGameplayEvent(ENSVisualGameplayEventType::Evolved,
        static_cast<float>(Level), TEXT("FieldLevel"));
    return true;
}

void ANSBoardField::RestoreLevelForTransaction(const int32 PreviousLevel)
{
    Level = FMath::Clamp(PreviousLevel, 1, 3);
    if (const UGameInstance* GameInstance = GetGameInstance())
        if (const UNSCardCatalogSubsystem* Catalog = GameInstance->GetSubsystem<UNSCardCatalogSubsystem>())
            if (Catalog->GetBalance().FieldLevelMultipliers.IsValidIndex(Level - 1))
                LevelMultiplier = Catalog->GetBalance().FieldLevelMultipliers[Level - 1];
    RecalculateHealth(false);
    Health = FMath::Min(Health, MaxHealth);
    bAlive = Health > 0.0f;
    if (VisualComponent) VisualComponent->RefreshDefinition();
}

void ANSBoardField::SetCombatCoordinator(UNSCombatCoordinatorComponent* Coordinator)
{
    CombatCoordinator = Coordinator;
}

void ANSBoardField::BeginCombat()
{
    bCombatActive = true;
    bAlive = Health > 0.0f;
    Cooldown = 0.0f;
    ActivationCount = 0;
    CombatDamageDealt = 0.0f;
    RootedEnemies.Reset();
}

void ANSBoardField::EndCombat()
{
    bCombatActive = false;
    Cooldown = 0.0f;
    RootedEnemies.Reset();
    Health = MaxHealth;
    bAlive = true;
}

void ANSBoardField::SetGridCell(const int32 NewRow, const int32 NewColumn)
{
    GridRow = FMath::Clamp(NewRow, 0, NSBoardGrid::Rows - 1);
    GridColumn = FMath::Clamp(NewColumn, 0, NSBoardGrid::TotalColumns - 1);
    EmitVisualGameplayEvent(ENSVisualGameplayEventType::AreaUpdated,
        GetEffectRadius(), TEXT("FieldPosition"));
}

void ANSBoardField::ReceiveUnitDamage(const float Damage, const ANSBoardUnit* DamageSource)
{
    if (!bCombatActive || !IsTargetable() || Damage <= 0.0f || !DamageSource ||
        DamageSource->GetUnitTeam() == OwningTeam)
    {
        return;
    }

    const float EffectiveDamage = Damage *
        (1.0f - FMath::Clamp(PermanentDefenseBonus, 0.0f, 0.85f));
    Health = FMath::Max(0.0f, Health - EffectiveDamage);
    EmitVisualGameplayEvent(ENSVisualGameplayEventType::DamageReceived, EffectiveDamage);
    if (Health <= 0.0f)
    {
        bAlive = false;
    }
}

void ANSBoardField::Tick(const float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    if (!HasAuthority() || !bCombatActive || !bAlive || !CombatCoordinator.IsValid()) return;

    if (Ability == ENSCardAbility::LocustPlague)
    {
        TArray<ANSBoardUnit*> Enemies;
        GetEnemiesInRadius(ScaledParameter(TEXT("radius"), 1.25f), Enemies);
        for (ANSBoardUnit* Enemy : Enemies)
            Enemy->ApplyCombatDebuff(Parameter(TEXT("slow_multiplier"), 0.75f),
                Parameter(TEXT("attack_interval_multiplier"), 1.25f), 0.2f);
        if (!Enemies.IsEmpty())
        {
            ++ActivationCount;
            if (UNSVisualEffectSubsystem* Effects = GetWorld()->GetSubsystem<UNSVisualEffectSubsystem>())
                Effects->EmitNamed(TEXT("locust_swarm"), ENSVisualEffectType::Locust,
                    GetBoardPosition(), GetBoardPosition(), 0.82f, 0.0f,
                    ScaledParameter(TEXT("radius"), 1.25f));
        }
        return;
    }
    if (Ability == ENSCardAbility::Quicksand)
    {
        TArray<ANSBoardUnit*> Enemies;
        GetEnemiesInRadius(ScaledParameter(TEXT("radius"), 1.1f), Enemies);
        for (ANSBoardUnit* Enemy : Enemies)
        {
            if (!RootedEnemies.ContainsByPredicate([Enemy](const TWeakObjectPtr<ANSBoardUnit>& Entry)
                { return Entry.Get() == Enemy; }))
            {
                Enemy->ApplyRoot(ScaledParameter(TEXT("root_duration"), 2.5f));
                RootedEnemies.Add(Enemy);
                ++ActivationCount;
                if (UNSVisualEffectSubsystem* Effects = GetWorld()->GetSubsystem<UNSVisualEffectSubsystem>())
                    Effects->EmitNamed(TEXT("quicksand_swirl"), ENSVisualEffectType::Sand,
                        GetBoardPosition(), GetBoardPosition(), 1.05f, 0.0f,
                        ScaledParameter(TEXT("radius"), 1.1f));
            }
        }
        return;
    }

    Cooldown -= DeltaSeconds;
    if (Cooldown <= 0.0f)
    {
        ActivatePulse();
        const float Interval = AttackInterval > 0.0f ? AttackInterval
            : Parameter(TEXT("pulse_interval"), 2.0f);
        Cooldown = FMath::Max(0.15f,
            Interval * PermanentIntervalMultiplier / FMath::Sqrt(LevelMultiplier));
    }
}

float ANSBoardField::Parameter(const FName Name, const float Fallback) const
{
    const float* Value = Parameters.Find(Name);
    return Value ? *Value : Fallback;
}

float ANSBoardField::ScaledParameter(const FName Name, const float Fallback) const
{
    const bool bArea = Name == TEXT("radius") || Name == TEXT("splash_radius") ||
        Name == TEXT("line_width");
    return Parameter(Name, Fallback) * FMath::Sqrt(LevelMultiplier) *
        (bArea ? PermanentAreaMultiplier : PermanentEffectMultiplier);
}

FVector2D ANSBoardField::GetBoardPosition() const
{
    return FVector2D(static_cast<float>(GridColumn), static_cast<float>(GridRow));
}

void ANSBoardField::GetEnemiesInRadius(const float Radius, TArray<ANSBoardUnit*>& OutEnemies) const
{
    OutEnemies.Reset();
    if (!CombatCoordinator.IsValid()) return;
    TArray<ANSBoardUnit*> Enemies;
    CombatCoordinator->GetEnemies(OwningTeam, Enemies);
    const FVector2D Position = GetBoardPosition();
    for (ANSBoardUnit* Enemy : Enemies)
        if (Enemy && FVector2D::Distance(Position,
            FVector2D(Enemy->GetVisualColumn(), Enemy->GetVisualRow())) <= Radius) OutEnemies.Add(Enemy);
}

void ANSBoardField::ActivatePulse()
{
    const UGameInstance* GameInstance = GetWorld() ? GetWorld()->GetGameInstance() : nullptr;
    const UNSCardCatalogSubsystem* Catalog = GameInstance
        ? GameInstance->GetSubsystem<UNSCardCatalogSubsystem>() : nullptr;
    const float PulledDamageBonus = Catalog && Catalog->IsCatalogValid()
        ? Catalog->GetBalance().SteamMortarPulledDamageBonus : 0.15f;
    TArray<ANSBoardUnit*> Enemies;
    CombatCoordinator->GetEnemies(OwningTeam, Enemies);
    if (Enemies.IsEmpty()) return;
    const FVector2D Position = GetBoardPosition();
    const float Damage = BaseDamage * LevelMultiplier * PermanentDamageMultiplier;
    bool bActivated = false;

    if (Ability == ENSCardAbility::HieroglyphPillar)
    {
        GetEnemiesInRadius(ScaledParameter(TEXT("radius"), 1.4f), Enemies);
        for (ANSBoardUnit* Enemy : Enemies)
            Enemy->ApplyForcedMovement(FVector2D(1.0f, 0.0f),
                ScaledParameter(TEXT("push_distance"), 0.5f), 0.35f);
        bActivated = !Enemies.IsEmpty();
        if (bActivated)
            if (UNSVisualEffectSubsystem* Effects = GetWorld()->GetSubsystem<UNSVisualEffectSubsystem>())
                Effects->EmitNamed(TEXT("pillar_wave"), ENSVisualEffectType::PillarWave,
                    Position, Position, 0.72f, 0.0f,
                    ScaledParameter(TEXT("radius"), 1.4f));
    }
    else if (Ability == ENSCardAbility::TeslaTower)
    {
        Enemies.Sort([Position](const ANSBoardUnit& A, const ANSBoardUnit& B)
        {
            return FVector2D::DistSquared(Position, FVector2D(A.GetVisualColumn(), A.GetVisualRow())) <
                FVector2D::DistSquared(Position, FVector2D(B.GetVisualColumn(), B.GetVisualRow()));
        });
        const int32 Count = FMath::Min(FMath::RoundToInt(Parameter(TEXT("chain_targets"), 3.0f)), Enemies.Num());
        FVector2D ChainStart = Position;
        for (int32 Index = 0; Index < Count; ++Index)
        {
            Enemies[Index]->ReceiveFieldDamage(Damage * (Index == 0 ? 1.0f :
                Parameter(TEXT("chain_damage_multiplier"), 0.7f)), this);
            if (UNSVisualEffectSubsystem* Effects = GetWorld()->GetSubsystem<UNSVisualEffectSubsystem>())
            {
                const FVector2D ChainEnd(Enemies[Index]->GetVisualColumn(),
                    Enemies[Index]->GetVisualRow());
                Effects->EmitNamed(TEXT("tesla_chain"), ENSVisualEffectType::Lightning,
                    ChainStart, ChainEnd, 0.52f, 0.0f, 1.0f - Index * 0.12f);
                ChainStart = ChainEnd;
            }
        }
        bActivated = Count > 0;
    }
    else if (Ability == ENSCardAbility::SteamMortar)
    {
        ANSBoardUnit* Target = nullptr;
        for (ANSBoardUnit* Enemy : Enemies)
            if (!Target || Enemy->GetVisualColumn() > Target->GetVisualColumn()) Target = Enemy;
        if (Target)
        {
            const FVector2D TargetPosition(Target->GetVisualColumn(), Target->GetVisualRow());
            const float Radius = ScaledParameter(TEXT("splash_radius"), 0.8f);
            for (ANSBoardUnit* Enemy : Enemies)
                if (FVector2D::Distance(TargetPosition,
                    FVector2D(Enemy->GetVisualColumn(), Enemy->GetVisualRow())) <= Radius)
                    Enemy->ReceiveFieldDamage(Damage * (Enemy->WasRecentlyPulled()
                        ? 1.0f + PulledDamageBonus : 1.0f), this);
            bActivated = true;
            if (UNSVisualEffectSubsystem* Effects = GetWorld()->GetSubsystem<UNSVisualEffectSubsystem>())
            {
                Effects->EmitNamed(TEXT("steam_mortar"), ENSVisualEffectType::Mortar,
                    Position, TargetPosition, 1.05f, 1.65f,
                    ScaledParameter(TEXT("splash_radius"), 0.8f));
            }
        }
    }
    else if (Ability == ENSCardAbility::GiantElectromagnet)
    {
        GetEnemiesInRadius(ScaledParameter(TEXT("radius"), 1.6f), Enemies);
        for (ANSBoardUnit* Enemy : Enemies)
        {
            const FVector2D EnemyPosition(Enemy->GetVisualColumn(), Enemy->GetVisualRow());
            Enemy->ApplyForcedMovement(Position - EnemyPosition,
                ScaledParameter(TEXT("pull_distance"), 0.35f), 0.55f);
            Enemy->MarkRecentlyPulled(2.0f);
        }
        bActivated = !Enemies.IsEmpty();
        if (bActivated)
            if (UNSVisualEffectSubsystem* Effects = GetWorld()->GetSubsystem<UNSVisualEffectSubsystem>())
                Effects->EmitNamed(TEXT("magnet_pull"), ENSVisualEffectType::MagnetPull,
                    Position, Position, 0.78f, 0.0f,
                    ScaledParameter(TEXT("radius"), 1.6f));
    }
    else if (Ability == ENSCardAbility::RailCannon)
    {
        const float HalfWidth = ScaledParameter(TEXT("line_width"), 0.35f);
        for (ANSBoardUnit* Enemy : Enemies)
            if (FMath::Abs(Enemy->GetVisualRow() - static_cast<float>(GridRow)) <= HalfWidth)
            {
                Enemy->ReceiveFieldDamage(Damage, this);
                bActivated = true;
            }
        if (bActivated)
            if (UNSVisualEffectSubsystem* Effects = GetWorld()->GetSubsystem<UNSVisualEffectSubsystem>())
            {
                const FVector2D End(NSBoardGrid::TotalColumns - 1, GridRow);
                Effects->EmitNamed(TEXT("rail_charge"), ENSVisualEffectType::RailCharge,
                    Position, Position, 0.34f, 0.0f, 1.0f);
                Effects->EmitNamed(TEXT("rail_beam"), ENSVisualEffectType::RailBeam,
                    Position, End, 0.72f, 0.0f, 1.35f);
            }
    }
    else if (Ability == ENSCardAbility::GuardianStatue)
    {
        bActivated = true;
        if (UNSVisualEffectSubsystem* Effects = GetWorld()->GetSubsystem<UNSVisualEffectSubsystem>())
            Effects->EmitNamed(TEXT("guardian_aura"), ENSVisualEffectType::GuardianAura,
                Position, Position, 0.92f, 0.0f,
                ScaledParameter(TEXT("radius"), 1.4f));
    }
    if (bActivated) ++ActivationCount;
}

float ANSBoardField::GetGuardianReductionFor(const ANSBoardUnit* Unit) const
{
    if (!bCombatActive || Ability != ENSCardAbility::GuardianStatue || !Unit || !Unit->IsUnitAlive() ||
        Unit->GetUnitTeam() != OwningTeam)
        return 0.0f;
    const float Radius = ScaledParameter(TEXT("radius"), 1.4f);
    return FVector2D::Distance(GetBoardPosition(),
        FVector2D(Unit->GetVisualColumn(), Unit->GetVisualRow())) <= Radius
        ? FMath::Clamp(Parameter(TEXT("damage_reduction"), 0.2f) * FMath::Sqrt(LevelMultiplier), 0.0f, 0.6f)
        : 0.0f;
}

float ANSBoardField::GetEffectRadius() const
{
    return Parameter(TEXT("radius"), Parameter(TEXT("splash_radius"), 0.0f)) *
        FMath::Sqrt(LevelMultiplier) * PermanentAreaMultiplier;
}

bool ANSBoardField::ApplyPermanentBuff(const FNSBuffInstance& InBuff)
{
    if (!SourceCardInstanceId.IsValid() || InBuff.Persistence != ENSBuffPersistence::PermanentMatch)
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

void ANSBoardField::RestorePermanentBuffs(const TArray<FNSBuffInstance>& Buffs)
{
    PermanentBuffs = Buffs;
    PermanentBuffs.RemoveAll([this](const FNSBuffInstance& Buff)
    {
        return !Buff.IsPermanent() ||
            (Buff.TargetInstanceId.IsValid() && Buff.TargetInstanceId != SourceCardInstanceId);
    });
    RebuildPermanentModifiers();
}

void ANSBoardField::ClearPermanentBuffs()
{
    PermanentBuffs.Reset();
    RebuildPermanentModifiers();
    EmitVisualGameplayEvent(ENSVisualGameplayEventType::BuffRemoved, 0.0f,
        TEXT("AllPermanentBuffs"));
}

void ANSBoardField::RebuildPermanentModifiers()
{
    PermanentDefenseBonus = 0.0f;
    PermanentHealthMultiplier = 1.0f;
    PermanentDamageMultiplier = 1.0f;
    PermanentEffectMultiplier = 1.0f;
    PermanentAreaMultiplier = 1.0f;
    PermanentIntervalMultiplier = 1.0f;
    for (const FNSBuffInstance& Buff : PermanentBuffs)
    {
        const float Stacks = static_cast<float>(FMath::Max(1, Buff.Stacks));
        PermanentDefenseBonus += Buff.Modifiers.DefenseBonus * Stacks;
        PermanentHealthMultiplier *= FMath::Pow(FMath::Max(0.1f,
            Buff.Modifiers.MaxHealthMultiplier), Stacks);
        PermanentDamageMultiplier *= FMath::Pow(FMath::Max(0.1f,
            Buff.Modifiers.FieldDamageMultiplier), Stacks);
        PermanentEffectMultiplier *= FMath::Pow(FMath::Max(0.1f,
            Buff.Modifiers.EffectIntensityMultiplier), Stacks);
        PermanentAreaMultiplier *= FMath::Pow(FMath::Max(0.1f,
            Buff.Modifiers.AreaMultiplier), Stacks);
        PermanentIntervalMultiplier *= FMath::Pow(FMath::Max(0.1f,
            Buff.Modifiers.IntervalMultiplier), Stacks);
    }
    RecalculateHealth(false);
}

void ANSBoardField::RecalculateHealth(const bool bRestoreHealth)
{
    const float PreviousRatio = MaxHealth > 0.0f ? Health / MaxHealth : 1.0f;
    MaxHealth = BaseMaxHealth * LevelMultiplier * PermanentHealthMultiplier;
    Health = bRestoreHealth ? MaxHealth : FMath::Clamp(MaxHealth * PreviousRatio, 0.0f, MaxHealth);
    bAlive = Health > 0.0f;
}

int32 ANSBoardField::GetAffectedTargetCount() const
{
    TArray<ANSBoardUnit*> Affected;
    GetEnemiesInRadius(GetEffectRadius(), Affected);
    return Affected.Num();
}

FNSResolvedFieldStats ANSBoardField::GetResolvedStats() const
{
    FNSResolvedFieldStats Result;
    Result.MaxHealth = MaxHealth;
    Result.CurrentHealth = Health;
    Result.Defense = FMath::Clamp(PermanentDefenseBonus, 0.0f, 0.85f);
    Result.Range = Parameter(TEXT("attack_range"), 0.0f);
    Result.Area = GetEffectRadius();
    const float BaseInterval = AttackInterval > 0.0f
        ? AttackInterval : Parameter(TEXT("pulse_interval"), 0.0f);
    Result.ActivationInterval = BaseInterval * PermanentIntervalMultiplier /
        FMath::Sqrt(LevelMultiplier);
    Result.Damage = BaseDamage * LevelMultiplier * PermanentDamageMultiplier;
    Result.EffectIntensity = PermanentEffectMultiplier * FMath::Sqrt(LevelMultiplier);
    Result.Duration = Parameter(TEXT("duration"), Parameter(TEXT("root_duration"), 0.0f));
    Result.Level = Level;
    Result.AffectedTargets = GetAffectedTargetCount();
    if (const UGameInstance* GameInstance = GetGameInstance())
        if (const UNSCardCatalogSubsystem* Catalog = GameInstance->GetSubsystem<UNSCardCatalogSubsystem>())
            if (const FNSCardDefinition* Definition = Catalog->FindCard(CardId))
            {
                Result.Rarity = Definition->Rarity;
                Result.Cost = Definition->GoldCost;
                const int32 Copies = FMath::Max(1, 1 << FMath::Clamp(Level - 1, 0, 2));
                Result.SaleValue = FMath::Max(1, FMath::FloorToInt(
                    Definition->GoldCost * Copies * Catalog->GetBalance().SellRefundRatio));
            }
    return Result;
}

void ANSBoardField::EmitVisualGameplayEvent(const ENSVisualGameplayEventType Type,
    const float Value, const FString& Context) const
{
    if (UNSVisualEffectSubsystem* Effects = GetWorld()
        ? GetWorld()->GetSubsystem<UNSVisualEffectSubsystem>() : nullptr)
    {
        FNSVisualGameplayEvent Event;
        Event.Type = Type;
        Event.EntityInstanceId = SourceCardInstanceId;
        Event.VisualId = VisualId;
        Event.BoardPosition = GetBoardPosition();
        Event.Value = Value;
        Event.Context = Context;
        Effects->EmitGameplayEvent(Event);
    }
}
