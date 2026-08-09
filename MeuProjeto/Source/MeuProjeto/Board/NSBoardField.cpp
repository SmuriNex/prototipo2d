#include "Board/NSBoardField.h"

#include "Board/NSBoardGrid.h"
#include "Cards/NSCardCatalogSubsystem.h"
#include "Combat/NSCombatImpactTiming.h"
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
    PendingImpacts.Reset();
}

void ANSBoardField::EndCombat()
{
    bCombatActive = false;
    Cooldown = 0.0f;
    RootedEnemies.Reset();
    PendingImpacts.Reset();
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
    if (!HasAuthority()) return;
    if (!bCombatActive || !CombatCoordinator.IsValid())
    {
        PendingImpacts.Reset();
        return;
    }

    // Um projétil disparado continua sendo uma decisão de gameplay do Campo;
    // ele não consulta nem espera callback da camada visual para resolver.
    ResolvePendingImpacts(DeltaSeconds);
    if (!bAlive) return;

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
    if (Ability == ENSCardAbility::RoundTableAvalonMist)
    {
        // Magia territorial ofensiva: reduz mobilidade, cadência e alcance
        // enquanto o inimigo permanece na névoa. Nenhuma decisão de alvo vem
        // do VFX; o efeito é aplicado diretamente na unidade afetada.
        TArray<ANSBoardUnit*> Enemies;
        const float Radius = ScaledParameter(TEXT("radius"), 1.30f);
        GetEnemiesInRadius(Radius, Enemies);
        for (ANSBoardUnit* Enemy : Enemies)
        {
            Enemy->ApplyCombatDebuff(Parameter(TEXT("slow_multiplier"), 0.88f),
                Parameter(TEXT("attack_interval_multiplier"), 1.12f),
                Parameter(TEXT("debuff_duration"), 0.30f));
            Enemy->ApplyCombatRangeDebuff(Parameter(TEXT("range_multiplier"), 0.82f),
                Parameter(TEXT("debuff_duration"), 0.30f));
        }
        if (!Enemies.IsEmpty())
        {
            ++ActivationCount;
            if (UNSVisualEffectSubsystem* Effects = GetWorld()->GetSubsystem<UNSVisualEffectSubsystem>())
                Effects->EmitNamed(TEXT("camelot_avalon_mist"), ENSVisualEffectType::Steam,
                    GetBoardPosition(), GetBoardPosition(), 0.80f, 0.0f, Radius);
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

float ANSBoardField::GetAbilityParameter(const FName Name, const float Fallback) const
{
    return Parameter(Name, Fallback);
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

void ANSBoardField::GetAlliesInRadius(const float Radius, TArray<ANSBoardUnit*>& OutAllies) const
{
    OutAllies.Reset();
    if (!CombatCoordinator.IsValid()) return;
    TArray<ANSBoardUnit*> Units;
    CombatCoordinator->GetUnits(Units);
    const FVector2D Position = GetBoardPosition();
    for (ANSBoardUnit* Unit : Units)
        if (Unit && Unit->IsUnitAlive() && Unit->GetUnitTeam() == OwningTeam &&
            FVector2D::Distance(Position,
                FVector2D(Unit->GetVisualColumn(), Unit->GetVisualRow())) <= Radius)
            OutAllies.Add(Unit);
}

void ANSBoardField::QueueDirectImpact(ANSBoardUnit* Target, const float Damage,
    const float DelaySeconds)
{
    if (!Target || Damage <= 0.0f) return;
    FPendingFieldImpact& Impact = PendingImpacts.Emplace_GetRef();
    Impact.Target = Target;
    Impact.ImpactPosition = FVector2D(Target->GetVisualColumn(), Target->GetVisualRow());
    Impact.Damage = Damage;
    Impact.RemainingSeconds = FMath::Max(0.0f, DelaySeconds);
}

void ANSBoardField::QueueAreaImpact(const FVector2D& ImpactPosition, const float Damage,
    const float Radius, const float DelaySeconds, const float PulledDamageBonus)
{
    if (Damage <= 0.0f || Radius <= 0.0f) return;
    FPendingFieldImpact& Impact = PendingImpacts.Emplace_GetRef();
    Impact.ImpactPosition = ImpactPosition;
    Impact.Damage = Damage;
    Impact.Radius = Radius;
    Impact.RemainingSeconds = FMath::Max(0.0f, DelaySeconds);
    Impact.PulledDamageBonus = FMath::Max(0.0f, PulledDamageBonus);
    Impact.bAreaImpact = true;
}

void ANSBoardField::EmitImpactVisual(const FVector2D& Position, const bool bAreaImpact) const
{
    if (UNSVisualEffectSubsystem* Effects = GetWorld()
        ? GetWorld()->GetSubsystem<UNSVisualEffectSubsystem>() : nullptr)
    {
        // O efeito nasce no mesmo instante lógico do impacto. Ele só reforça a
        // leitura do acerto: não é usado para escolher alvos ou aplicar dano.
        Effects->EmitNamed(TEXT("critical_impact"), ENSVisualEffectType::Impact,
            Position, Position, NSCombatImpactTiming::ImpactFeedbackSeconds, 0.0f,
            bAreaImpact ? 1.85f : 1.45f);
    }
}

void ANSBoardField::ResolvePendingImpacts(const float DeltaSeconds)
{
    if (!CombatCoordinator.IsValid() || PendingImpacts.IsEmpty()) return;
    for (int32 Index = PendingImpacts.Num() - 1; Index >= 0; --Index)
    {
        FPendingFieldImpact& Impact = PendingImpacts[Index];
        Impact.RemainingSeconds -= FMath::Max(0.0f, DeltaSeconds);
        if (Impact.RemainingSeconds > KINDA_SMALL_NUMBER) continue;

        if (Impact.bAreaImpact)
        {
            // O morteiro atinge a área que foi alvejada. Inimigos que entraram
            // ou saíram dela durante o voo são avaliados no momento da chegada.
            EmitImpactVisual(Impact.ImpactPosition, true);
            TArray<ANSBoardUnit*> Enemies;
            CombatCoordinator->GetEnemies(OwningTeam, Enemies);
            for (ANSBoardUnit* Enemy : Enemies)
                if (Enemy && FVector2D::Distance(Impact.ImpactPosition,
                    FVector2D(Enemy->GetVisualColumn(), Enemy->GetVisualRow())) <= Impact.Radius)
                    Enemy->ReceiveFieldDamage(Impact.Damage * (Enemy->WasRecentlyPulled()
                        ? 1.0f + Impact.PulledDamageBonus : 1.0f), this);
        }
        else if (ANSBoardUnit* Target = Impact.Target.Get(); Target && Target->IsUnitAlive() &&
            Target->GetUnitTeam() != OwningTeam)
        {
            // Trilhos mantém o alvo travado quando o disparo é feito; se ele
            // ainda estiver vivo na chegada, recebe o impacto neste instante.
            const FVector2D TargetPosition(Target->GetVisualColumn(), Target->GetVisualRow());
            EmitImpactVisual(TargetPosition, false);
            Target->ReceiveFieldDamage(Impact.Damage, this);
        }
        PendingImpacts.RemoveAtSwap(Index, 1, EAllowShrinking::No);
    }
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
    const FVector2D Position = GetBoardPosition();
    const float Damage = (BaseDamage > 0.0f ? BaseDamage : Parameter(TEXT("pulse_damage"), 0.0f)) *
        LevelMultiplier * PermanentDamageMultiplier;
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
            // O alvo é marcado agora, mas o dano de área só é resolvido quando
            // o projétil termina a parábola. A fila é parte da simulação.
            QueueAreaImpact(TargetPosition, Damage, Radius,
                NSCombatImpactTiming::SteamMortarFlightSeconds, PulledDamageBonus);
            bActivated = true;
            if (UNSVisualEffectSubsystem* Effects = GetWorld()->GetSubsystem<UNSVisualEffectSubsystem>())
            {
                Effects->EmitNamed(TEXT("steam_mortar"), ENSVisualEffectType::Mortar,
                    Position, TargetPosition, NSCombatImpactTiming::SteamMortarFlightSeconds, 1.65f,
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
        const float EndColumn = OwningTeam == ENSBoardUnitTeam::Player
            ? static_cast<float>(NSBoardGrid::TotalColumns - 1) : 0.0f;
        const FVector2D End(EndColumn, static_cast<float>(GridRow));
        const float FullBeamDistance = FMath::Abs(End.X - Position.X);
        for (ANSBoardUnit* Enemy : Enemies)
            if (FMath::Abs(Enemy->GetVisualRow() - static_cast<float>(GridRow)) <= HalfWidth)
            {
                const float DistanceFromMuzzle = FMath::Abs(
                    static_cast<float>(Enemy->GetVisualColumn()) - Position.X);
                QueueDirectImpact(Enemy, Damage, NSCombatImpactTiming::RailCannonImpactDelay(
                    DistanceFromMuzzle, FullBeamDistance));
                bActivated = true;
            }
        if (bActivated)
            if (UNSVisualEffectSubsystem* Effects = GetWorld()->GetSubsystem<UNSVisualEffectSubsystem>())
            {
                Effects->EmitNamed(TEXT("rail_charge"), ENSVisualEffectType::RailCharge,
                    Position, Position, NSCombatImpactTiming::RailCannonChargeSeconds, 0.0f, 1.25f);
                Effects->EmitNamed(TEXT("rail_beam"), ENSVisualEffectType::RailBeam,
                    Position, End, NSCombatImpactTiming::RailCannonBeamTravelSeconds, 0.0f, 1.35f,
                    false, NSCombatImpactTiming::RailCannonChargeSeconds);
            }
    }
    else if (Ability == ENSCardAbility::RoundTableCamelotBanner)
    {
        TArray<ANSBoardUnit*> Allies;
        const float Radius = ScaledParameter(TEXT("radius"), 1.45f);
        GetAlliesInRadius(Radius, Allies);
        const float Duration = Parameter(TEXT("buff_duration"), 1.15f);
        const float AttackSpeed = FMath::Max(0.1f,
            Parameter(TEXT("attack_speed_multiplier"), 1.10f));
        for (ANSBoardUnit* Ally : Allies)
            Ally->ApplyTemporaryBuff(Parameter(TEXT("move_multiplier"), 1.05f),
                1.0f / AttackSpeed, Duration);
        bActivated = !Allies.IsEmpty();
        if (bActivated)
            if (UNSVisualEffectSubsystem* Effects = GetWorld()->GetSubsystem<UNSVisualEffectSubsystem>())
                Effects->EmitNamed(TEXT("camelot_banner_aura"), ENSVisualEffectType::Buff,
                    Position, Position, 0.84f, 0.0f, Radius);
    }
    else if (Ability == ENSCardAbility::RoundTableRoundTable)
    {
        // A Mesa reforça formações: o modificador de sinergia é recalculado no
        // coordenador; aqui ela fornece uma proteção periódica observável.
        TArray<ANSBoardUnit*> Allies;
        const float Radius = ScaledParameter(TEXT("radius"), 1.35f);
        GetAlliesInRadius(Radius, Allies);
        const float Shield = ScaledParameter(TEXT("shield_amount"), 3.0f);
        for (ANSBoardUnit* Ally : Allies)
            Ally->ApplyShield(Shield);
        bActivated = !Allies.IsEmpty();
        if (bActivated)
            if (UNSVisualEffectSubsystem* Effects = GetWorld()->GetSubsystem<UNSVisualEffectSubsystem>())
                Effects->EmitNamed(TEXT("camelot_round_table_aura"), ENSVisualEffectType::GuardianAura,
                    Position, Position, 0.86f, 0.0f, Radius);
    }
    else if (Ability == ENSCardAbility::RoundTableExcaliburStone)
    {
        const float Radius = ScaledParameter(TEXT("radius"), 1.35f);
        GetEnemiesInRadius(Radius, Enemies);
        const float PulseDamage = Damage > 0.0f ? Damage :
            ScaledParameter(TEXT("pulse_damage"), 16.0f);
        for (ANSBoardUnit* Enemy : Enemies)
            Enemy->ReceiveFieldDamage(PulseDamage, this);

        TArray<ANSBoardUnit*> Allies;
        GetAlliesInRadius(Radius, Allies);
        const float AllyShield = ScaledParameter(TEXT("ally_shield_amount"), 2.5f);
        for (ANSBoardUnit* Ally : Allies)
            Ally->ApplyShield(AllyShield);
        bActivated = !Enemies.IsEmpty() || !Allies.IsEmpty();
        if (bActivated)
            if (UNSVisualEffectSubsystem* Effects = GetWorld()->GetSubsystem<UNSVisualEffectSubsystem>())
                Effects->EmitNamed(TEXT("camelot_excalibur_stone_pulse"),
                    ENSVisualEffectType::PillarWave, Position, Position, 0.68f, 0.0f, Radius);
    }
    else if (Ability == ENSCardAbility::PowerfulFamilyCarBarricade)
    {
        bActivated = true;
        if (UNSVisualEffectSubsystem* Effects = GetWorld()->GetSubsystem<UNSVisualEffectSubsystem>())
            Effects->EmitNamed(TEXT("family_barricade_cover"), ENSVisualEffectType::GuardianAura,
                Position, Position, 0.72f, 0.0f, ScaledParameter(TEXT("radius"), 1.20f));
    }
    else if (Ability == ENSCardAbility::PowerfulFamilySpeakeasy)
    {
        TArray<ANSBoardUnit*> Allies;
        const float Radius = ScaledParameter(TEXT("radius"), 1.30f);
        GetAlliesInRadius(Radius, Allies);
        const float Duration = FMath::Max(0.5f, Parameter(TEXT("pulse_interval"), 2.10f));
        const float AttackSpeed = FMath::Max(1.0f,
            Parameter(TEXT("attack_speed_multiplier"), 1.10f));
        for (ANSBoardUnit* Ally : Allies)
        {
            Ally->HealUnit(ScaledParameter(TEXT("heal_amount"), 4.0f), nullptr);
            Ally->ApplyTemporaryBuff(1.0f, 1.0f / AttackSpeed, Duration);
        }
        bActivated = !Allies.IsEmpty();
        if (bActivated)
            if (UNSVisualEffectSubsystem* Effects = GetWorld()->GetSubsystem<UNSVisualEffectSubsystem>())
                Effects->EmitNamed(TEXT("family_speakeasy_morale"), ENSVisualEffectType::Heal,
                    Position, Position, 0.78f, 0.0f, Radius);
    }
    else if (Ability == ENSCardAbility::PowerfulFamilyWatchPost)
    {
        TArray<ANSBoardUnit*> Allies;
        const float Radius = ScaledParameter(TEXT("radius"), 1.55f);
        GetAlliesInRadius(Radius, Allies);
        for (ANSBoardUnit* Ally : Allies)
            Ally->ApplyCombatRangeBuff(Parameter(TEXT("range_bonus"), 0.42f),
                Parameter(TEXT("reveal_interval"), 1.80f));

        ANSBoardUnit* Nearest = nullptr;
        float NearestDistance = TNumericLimits<float>::Max();
        for (ANSBoardUnit* Enemy : Enemies)
        {
            const float CandidateDistance = FVector2D::Distance(Position,
                FVector2D(Enemy->GetVisualColumn(), Enemy->GetVisualRow()));
            if (Enemy->IsUnitAlive() && CandidateDistance < NearestDistance)
            {
                Nearest = Enemy;
                NearestDistance = CandidateDistance;
            }
        }
        if (Nearest)
            Nearest->ApplyTargetMark(Parameter(TEXT("priority_damage_multiplier"), 1.13f),
                Parameter(TEXT("mark_duration"), 2.80f));
        bActivated = !Allies.IsEmpty() || Nearest != nullptr;
        if (bActivated)
            if (UNSVisualEffectSubsystem* Effects = GetWorld()->GetSubsystem<UNSVisualEffectSubsystem>())
                Effects->EmitNamed(TEXT("family_lookout_mark"), ENSVisualEffectType::Critical,
                    Position, Nearest ? FVector2D(Nearest->GetVisualColumn(), Nearest->GetVisualRow()) : Position,
                    0.66f, 0.0f, Radius);
    }
    else if (Ability == ENSCardAbility::PowerfulFamilyExplosiveDepot)
    {
        const float Radius = ScaledParameter(TEXT("splash_radius"), 1.22f);
        ANSBoardUnit* Target = nullptr;
        for (ANSBoardUnit* Enemy : Enemies)
            if (Enemy && Enemy->IsUnitAlive() &&
                (!Target || FVector2D::DistSquared(Position,
                    FVector2D(Enemy->GetVisualColumn(), Enemy->GetVisualRow())) <
                    FVector2D::DistSquared(Position,
                        FVector2D(Target->GetVisualColumn(), Target->GetVisualRow()))))
                Target = Enemy;
        if (Target)
        {
            const FVector2D TargetPosition(Target->GetVisualColumn(), Target->GetVisualRow());
            QueueAreaImpact(TargetPosition,
                Damage > 0.0f ? Damage : ScaledParameter(TEXT("blast_damage"), 32.0f), Radius,
                Parameter(TEXT("detonation_delay"), 1.0f), 0.0f);
            Target->ApplyCombatDebuff(1.0f,
                Parameter(TEXT("debuff_attack_interval_multiplier"), 1.13f),
                Parameter(TEXT("debuff_duration"), 1.80f));
            bActivated = true;
            if (UNSVisualEffectSubsystem* Effects = GetWorld()->GetSubsystem<UNSVisualEffectSubsystem>())
                Effects->EmitNamed(TEXT("family_explosives_depot"), ENSVisualEffectType::Mortar,
                    Position, TargetPosition, Parameter(TEXT("detonation_delay"), 1.0f),
                    1.20f, Radius);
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
    const bool bProtectiveStructure = Ability == ENSCardAbility::GuardianStatue ||
        Ability == ENSCardAbility::RoundTableRoundTable ||
        Ability == ENSCardAbility::PowerfulFamilyCarBarricade;
    if (!bCombatActive || !bProtectiveStructure || !Unit || !Unit->IsUnitAlive() ||
        Unit->GetUnitTeam() != OwningTeam)
        return 0.0f;
    const float Radius = ScaledParameter(TEXT("radius"),
        Ability == ENSCardAbility::RoundTableRoundTable ? 1.35f :
        Ability == ENSCardAbility::PowerfulFamilyCarBarricade ? 1.20f : 1.4f);
    return FVector2D::Distance(GetBoardPosition(),
        FVector2D(Unit->GetVisualColumn(), Unit->GetVisualRow())) <= Radius
        ? FMath::Clamp(Parameter(TEXT("damage_reduction"),
            Ability == ENSCardAbility::RoundTableRoundTable ? 0.08f :
            Ability == ENSCardAbility::PowerfulFamilyCarBarricade ? 0.12f : 0.2f) *
            FMath::Sqrt(LevelMultiplier), 0.0f, 0.6f)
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
    const float Radius = GetEffectRadius();
    if (Ability == ENSCardAbility::RoundTableCamelotBanner ||
        Ability == ENSCardAbility::RoundTableRoundTable ||
        Ability == ENSCardAbility::PowerfulFamilyCarBarricade ||
        Ability == ENSCardAbility::PowerfulFamilySpeakeasy ||
        Ability == ENSCardAbility::PowerfulFamilyWatchPost)
        GetAlliesInRadius(Radius, Affected);
    else
        GetEnemiesInRadius(Radius, Affected);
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
