#include "Combat/NSCombatCoordinatorComponent.h"
#include "Board/NSBoardGameMode.h"
#include "Cards/NSCardCatalogSubsystem.h"
#include "Combat/NSStatusEffectComponent.h"
#include "GameplayV2/NSManaComponent.h"
#include "MeuProjeto.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "Visual/NSVisualEffectSubsystem.h"

UNSCombatCoordinatorComponent::UNSCombatCoordinatorComponent()
{
    PrimaryComponentTick.bCanEverTick = false;
}

void UNSCombatCoordinatorComponent::RegisterUnit(ANSBoardUnit* Unit)
{
    if (!IsValid(Unit)) return;
    if (!Units.ContainsByPredicate([Unit](const TWeakObjectPtr<ANSBoardUnit>& Entry)
        { return Entry.Get() == Unit; })) Units.Add(Unit);
    Unit->SetCombatCoordinator(this);
    Unit->SetActorHiddenInGame(!bPresentationVisible);
    Unit->SetActorEnableCollision(bPresentationVisible);
    MarkSynergiesDirty();
    RecordEvent(ENSCombatEventType::UnitSpawned, Unit, nullptr);
    // Summons may be created by a confirmed special after StartCombat.
    if (bCombatActive && !Unit->IsInCombat()) Unit->BeginAutoCombat();
}

void UNSCombatCoordinatorComponent::UnregisterUnit(ANSBoardUnit* Unit)
{
    Units.RemoveAll([Unit](const TWeakObjectPtr<ANSBoardUnit>& Entry)
    {
        return !Entry.IsValid() || Entry.Get() == Unit;
    });
    MarkSynergiesDirty();
    NotifyBoardChanged(TEXT("unit_unregistered"));
}

void UNSCombatCoordinatorComponent::SetPresentationVisible(const bool bVisible)
{
    bPresentationVisible = bVisible;
    for (const TWeakObjectPtr<ANSBoardUnit>& Entry : Units)
        if (ANSBoardUnit* Unit = Entry.Get())
        {
            Unit->SetActorHiddenInGame(!bVisible);
            Unit->SetActorEnableCollision(bVisible);
        }
}

void UNSCombatCoordinatorComponent::ResetUnits()
{
    Units.Reset();
    bCombatActive = false;
    MarkSynergiesDirty(false);
    NotifyBoardChanged(TEXT("board_reset"));
}

void UNSCombatCoordinatorComponent::StartCombat()
{
    bCombatActive = true;
    CombatStartedAt = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0f;
    FirstEliminatedUnitId.Invalidate();
    FirstEliminationTime = -1.0f;
    CombatEvents.Reset();
    MarkSynergiesDirty();
    RecordEvent(ENSCombatEventType::CombatStarted, nullptr, nullptr);
    for (const TWeakObjectPtr<ANSBoardUnit>& Entry : Units)
        if (ANSBoardUnit* Unit = Entry.Get()) Unit->BeginAutoCombat();
    RequestGameplayV2SpecialReevaluation();
}

void UNSCombatCoordinatorComponent::FreezeCombat()
{
    if (!bCombatActive) return;
    for (const TWeakObjectPtr<ANSBoardUnit>& Entry : Units)
        if (ANSBoardUnit* Unit = Entry.Get()) Unit->EndAutoCombat();
    bCombatActive = false;
    CleanupTransientCombatEntities();
    if (UNSVisualEffectSubsystem* Effects = bPresentationVisible && GetWorld()
        ? GetWorld()->GetSubsystem<UNSVisualEffectSubsystem>() : nullptr)
    {
        Effects->ClearAllEffects();
    }
    RecordEvent(ENSCombatEventType::CombatEnded, nullptr, nullptr);
}

void UNSCombatCoordinatorComponent::StopCombatAndPrepare()
{
    for (const TWeakObjectPtr<ANSBoardUnit>& Entry : Units)
        if (ANSBoardUnit* Unit = Entry.Get(); Unit &&
            !Unit->IsTransientCombatEntity()) Unit->ResetForPreparation();
    if (bCombatActive)
        RecordEvent(ENSCombatEventType::CombatEnded, nullptr, nullptr);
    bCombatActive = false;
    CleanupTransientCombatEntities();
    if (UNSVisualEffectSubsystem* Effects = GetWorld()
        ? GetWorld()->GetSubsystem<UNSVisualEffectSubsystem>() : nullptr)
        Effects->ClearAllEffects();
    MarkSynergiesDirty();
}

void UNSCombatCoordinatorComponent::CleanupTransientCombatEntities()
{
    TArray<ANSBoardUnit*> TransientEntities;
    for (const TWeakObjectPtr<ANSBoardUnit>& Entry : Units)
    {
        ANSBoardUnit* Unit = Entry.Get();
        if (Unit && Unit->IsTransientCombatEntity())
            TransientEntities.Add(Unit);
    }
    if (TransientEntities.IsEmpty()) return;

    Units.RemoveAll([](const TWeakObjectPtr<ANSBoardUnit>& Entry)
    {
        const ANSBoardUnit* Unit = Entry.Get();
        return !Unit || Unit->IsTransientCombatEntity();
    });
    for (ANSBoardUnit* Unit : TransientEntities)
    {
        if (!IsValid(Unit)) continue;
        Unit->EndAutoCombat();
        Unit->Destroy();
    }
    MarkSynergiesDirty(false);
    NotifyBoardChanged(TEXT("transient_combat_entities_cleaned"));
}

void UNSCombatCoordinatorComponent::GetEnemies(const ENSBoardUnitTeam Team,
    TArray<ANSBoardUnit*>& OutEnemies) const
{
    OutEnemies.Reset();
    for (const TWeakObjectPtr<ANSBoardUnit>& Entry : Units)
        if (ANSBoardUnit* Unit = Entry.Get(); Unit && Unit->IsUnitAlive() && Unit->GetUnitTeam() != Team)
            OutEnemies.Add(Unit);
}

void UNSCombatCoordinatorComponent::RecalculateSynergies()
{
    TArray<ANSBoardUnit*> LiveUnits;
    for (const TWeakObjectPtr<ANSBoardUnit>& Entry : Units)
        if (ANSBoardUnit* Unit = Entry.Get(); Unit && Unit->IsUnitAlive() &&
            Unit->IsRosterSystemParticipant())
        {
            Unit->ResetSynergyModifiers();
            LiveUnits.Add(Unit);
        }
    auto Near = [](const ANSBoardUnit* A, const ANSBoardUnit* B)
    {
        return A && B && A->GetUnitTeam() == B->GetUnitTeam() &&
            FVector2D::Distance(FVector2D(A->GetVisualColumn(), A->GetVisualRow()),
                FVector2D(B->GetVisualColumn(), B->GetVisualRow())) <= 1.75f;
    };
    auto HasPair = [&LiveUnits, &Near](const ENSCardAbility A, const ENSCardAbility B)
    {
        return LiveUnits.ContainsByPredicate([&](const ANSBoardUnit* Left)
        {
            return Left && Left->GetAbility() == A && LiveUnits.ContainsByPredicate(
                [&](const ANSBoardUnit* Right)
                { return Right && Right != Left && Right->GetAbility() == B && Near(Left, Right); });
        });
    };
    struct FUnitPair { const TCHAR* Id; const TCHAR* Description; ENSCardAbility A; ENSCardAbility B; };
    const FUnitPair Pairs[] = {
        {TEXT("MEDJAY + ARQUEIRO"), TEXT("Arqueiro protegido recebe resistência."), ENSCardAbility::MedjayBaseGuard, ENSCardAbility::NileFireArrow},
        {TEXT("GUARDA-CHAVES + FUZILEIRO"), TEXT("Fuzileiro protegido ganha cadência."), ENSCardAbility::KeyGuard, ENSCardAbility::PressureRifle},
        {TEXT("OPERÁRIO + COLOSSO"), TEXT("Linha de frente reforçada."), ENSCardAbility::BoilerWorker, ENSCardAbility::CoalColossus},
        {TEXT("ARTHUR + GUARDIÃO"), TEXT("Dano e resistência em formação."), ENSCardAbility::RoundTableArthurCleave, ENSCardAbility::RoundTableTableGuardian},
        {TEXT("GAWAIN + ARTHUR"), TEXT("Formação solar reforçada."), ENSCardAbility::RoundTableGawainSolar, ENSCardAbility::RoundTableArthurCleave},
        {TEXT("DON + CAPOREGIME"), TEXT("Comando reforça a família."), ENSCardAbility::PowerfulFamilyDonCommand, ENSCardAbility::PowerfulFamilyCaporegimeCommand},
        {TEXT("CONSIGLIERE + DON"), TEXT("Pressão coordenada."), ENSCardAbility::PowerfulFamilyConsigliereMark, ENSCardAbility::PowerfulFamilyDonCommand},
        {TEXT("GUARDA-COSTAS + DON"), TEXT("Proteção do chefe."), ENSCardAbility::PowerfulFamilyBodyguardIntercept, ENSCardAbility::PowerfulFamilyDonCommand},
        {TEXT("MÉDICO + BRUTAMONTES"), TEXT("Suporte de combate próximo."), ENSCardAbility::PowerfulFamilyUndergroundMedic, ENSCardAbility::PowerfulFamilyShotgunnerCone}
    };
    ActiveSynergies.Reset();
    SynergyStatuses.Reset();
    for (const FUnitPair& Pair : Pairs)
    {
        FNSSynergyStatus Status;
        Status.Id = FName(Pair.Id); Status.DisplayName = Pair.Id; Status.Description = Pair.Description;
        for (ANSBoardUnit* Unit : LiveUnits)
            if (Unit && Unit->GetUnitTeam() == ENSBoardUnitTeam::Player &&
                (Unit->GetAbility() == Pair.A || Unit->GetAbility() == Pair.B))
                Status.Contributors.AddUnique(Unit->GetSourceCardInstanceId());
        Status.Current = Status.Contributors.Num();
        Status.bActive = HasPair(Pair.A, Pair.B);
        if (Status.bActive)
        {
            ActiveSynergies.Add(Status.Id);
            for (ANSBoardUnit* Unit : LiveUnits)
                if (Unit && (Unit->GetAbility() == Pair.A || Unit->GetAbility() == Pair.B))
                    Unit->AddSynergyModifier(Status.Id, 1.06f, 0.94f, 0.94f);
        }
        if (Status.Current > 0 || Status.bActive) SynergyStatuses.Add(MoveTemp(Status));
    }
    // O elenco V2 define ações no dado e mantém a enumeração de habilidade em None.
    // Esta sinergia é identificada pelos dois Guerreiros reais, não por um recurso territorial.
    ANSBoardUnit* Nakhtu = nullptr;
    ANSBoardUnit* RaArcher = nullptr;
    for (ANSBoardUnit* Unit : LiveUnits)
    {
        if (!Unit || Unit->GetUnitTeam() != ENSBoardUnitTeam::Player) continue;
        if (Unit->GetCardId() == TEXT("pharaoh_nakhtu_aa")) Nakhtu = Unit;
        if (Unit->GetCardId() == TEXT("pharaoh_ra_archer")) RaArcher = Unit;
    }
    if (Nakhtu || RaArcher)
    {
        FNSSynergyStatus Status;
        Status.Id = TEXT("GUARDIÃO + ARQUEIRO");
        Status.DisplayName = TEXT("GUARDIÃO + ARQUEIRO");
        Status.Description = TEXT("O Arqueiro de Rá luta protegido por Nakhtu-Aa.");
        if (Nakhtu) Status.Contributors.Add(Nakhtu->GetSourceCardInstanceId());
        if (RaArcher) Status.Contributors.Add(RaArcher->GetSourceCardInstanceId());
        Status.Current = Status.Contributors.Num();
        Status.bActive = Nakhtu && RaArcher && Near(Nakhtu, RaArcher);
        if (Status.bActive)
        {
            ActiveSynergies.AddUnique(Status.Id);
            Nakhtu->AddSynergyModifier(Status.Id, 1.04f, 0.94f);
            RaArcher->AddSynergyModifier(Status.Id, 1.06f, 0.92f, 0.94f);
        }
        SynergyStatuses.RemoveAll([&Status](const FNSSynergyStatus& Existing)
            { return Existing.Id == Status.Id; });
        SynergyStatuses.Add(MoveTemp(Status));
    }
    bSynergiesDirty = false;
    ++SynergyRevision;
    UE_LOG(LogNSCombat, Verbose, TEXT("[Combat] SynergyRecalculated Revision=%d Active=%d"),
        SynergyRevision, ActiveSynergies.Num());
}

void UNSCombatCoordinatorComponent::MarkSynergiesDirty(const bool bRefreshImmediately)
{
    bSynergiesDirty = true;
    if (bRefreshImmediately) RecalculateSynergies();
}

ANSBoardUnit* UNSCombatCoordinatorComponent::SelectTarget(const ANSBoardUnit* Requester) const
{
    if (!Requester) return nullptr;
    ANSBoardUnit* Result = nullptr;
    float BestScore = TNumericLimits<float>::Max();
    const FVector2D Position(Requester->GetVisualColumn(), Requester->GetVisualRow());
    for (const TWeakObjectPtr<ANSBoardUnit>& Entry : Units)
    {
        ANSBoardUnit* Candidate = Entry.Get();
        if (!Candidate || Candidate == Requester || !Candidate->IsUnitAlive() ||
            !Candidate->IsTargetableByEnemy() ||
            Candidate->GetUnitTeam() == Requester->GetUnitTeam()) continue;
        const float Distance = FVector2D::Distance(Position,
            FVector2D(Candidate->GetVisualColumn(), Candidate->GetVisualRow()));
        float Score = Distance;
        switch (Requester->GetCombatRole())
        {
        case ENSCombatRole::Assassin:
            Score = Distance * 0.35f + Candidate->GetMaxHealth() * 0.018f;
            if (Candidate->GetCombatRole() == ENSCombatRole::Ranged ||
                Candidate->GetCombatRole() == ENSCombatRole::Support) Score -= 3.0f;
            break;
        case ENSCombatRole::AntiTank:
            Score = Distance * 0.25f - Candidate->GetMaxHealth() * 0.025f;
            break;
        case ENSCombatRole::Disruptor:
        {
            int32 NearbyEnemies = 0;
            const FVector2D CandidatePosition(Candidate->GetVisualColumn(), Candidate->GetVisualRow());
            for (const TWeakObjectPtr<ANSBoardUnit>& OtherEntry : Units)
                if (const ANSBoardUnit* Other = OtherEntry.Get(); Other && Other != Candidate &&
                    Other->IsUnitAlive() && Other->GetUnitTeam() == Candidate->GetUnitTeam() &&
                    FVector2D::Distance(CandidatePosition,
                        FVector2D(Other->GetVisualColumn(), Other->GetVisualRow())) < 1.1f) ++NearbyEnemies;
            Score = Distance - static_cast<float>(NearbyEnemies) * 1.25f;
            break;
        }
        case ENSCombatRole::Tank:
            Score = Distance * 0.8f;
            break;
        default:
            break;
        }
        if (Requester->GetAbility() == ENSCardAbility::RoundTableLancelotDuel)
        {
            bool bCandidateIsolated = true;
            const FVector2D CandidatePosition(Candidate->GetVisualColumn(), Candidate->GetVisualRow());
            for (const TWeakObjectPtr<ANSBoardUnit>& OtherEntry : Units)
                if (const ANSBoardUnit* Other = OtherEntry.Get(); Other && Other != Candidate &&
                    Other->IsUnitAlive() && Other->GetUnitTeam() == Candidate->GetUnitTeam() &&
                    FVector2D::Distance(CandidatePosition,
                        FVector2D(Other->GetVisualColumn(), Other->GetVisualRow())) <= 1.05f)
                {
                    bCandidateIsolated = false;
                    break;
                }
            if (bCandidateIsolated) Score -= 2.40f;
        }
        if (Score < BestScore) { BestScore = Score; Result = Candidate; }
    }
    return Result;
}

void UNSCombatCoordinatorComponent::InvalidateTargetReferences(
    const ANSBoardUnit* Target)
{
    if (!Target) return;
    for (const TWeakObjectPtr<ANSBoardUnit>& Entry : Units)
    {
        ANSBoardUnit* Unit = Entry.Get();
        if (!Unit || Unit == Target || !Unit->IsUnitAlive() ||
            Unit->GetUnitTeam() == Target->GetUnitTeam())
        {
            continue;
        }
        Unit->InvalidateCurrentTarget(Target);
    }
}

ANSBoardUnit* UNSCombatCoordinatorComponent::SelectCombatV2Target(
    const ANSBoardUnit* Requester, FString* OutReason) const
{
    if (OutReason) OutReason->Reset();
    if (!Requester) return nullptr;
    const FNSWarriorActionDefinition& Action = Requester->GetActionDefinitionV2();
    if (Action.TargetType == ENSCombatTargetType::Self)
    {
        if (OutReason) *OutReason = TEXT("Self");
        return const_cast<ANSBoardUnit*>(Requester);
    }

    if (Action.TargetType == ENSCombatTargetType::Enemy)
    {
        if (const UNSStatusEffectComponent* Status = Requester->GetStatusEffectComponent())
        {
            ANSBoardUnit* Taunt = Cast<ANSBoardUnit>(Status->GetValidTauntSource());
            if (Taunt && Taunt->IsTargetableByEnemy() &&
                Taunt->GetUnitTeam() != Requester->GetUnitTeam())
            {
                if (OutReason) *OutReason = TEXT("Taunt");
                return Taunt;
            }
        }
    }

    TArray<ANSBoardUnit*> Candidates;
    if (Action.TargetType == ENSCombatTargetType::Enemy)
        GetEnemies(Requester->GetUnitTeam(), Candidates);
    else
    {
        GetAllies(Requester, Candidates);
        Candidates.AddUnique(const_cast<ANSBoardUnit*>(Requester));
    }
    Candidates.RemoveAll([&Action](const ANSBoardUnit* Unit)
    {
        return !Unit || !Unit->IsUnitAlive() ||
            (Action.TargetType == ENSCombatTargetType::Enemy &&
                !Unit->IsTargetableByEnemy());
    });
    if (Candidates.IsEmpty()) return nullptr;

    const FVector2D Position(Requester->GetVisualColumn(), Requester->GetVisualRow());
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
    auto NeighborCount = [this](const ANSBoardUnit* Source)
    {
        TArray<ANSBoardUnit*> Allies;
        GetAllies(Source, Allies);
        int32 Count = 0;
        for (const ANSBoardUnit* Other : Allies)
        {
            if (Other && Other != Source && Other->IsUnitAlive() &&
                FVector2D::Distance(FVector2D(Source->GetVisualColumn(), Source->GetVisualRow()),
                    FVector2D(Other->GetVisualColumn(), Other->GetVisualRow())) <= 1.25f)
            {
                ++Count;
            }
        }
        return Count;
    };

    ANSBoardUnit* Best = nullptr;
    for (ANSBoardUnit* Candidate : Candidates)
    {
        if (!Best) { Best = Candidate; continue; }
        bool bPrefer = false;
        switch (Action.TargetPriority)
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
                (FMath::IsNearlyEqual(Candidate->GetHealth(), Best->GetHealth()) && StableTie(Candidate, Best));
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
                (FMath::IsNearlyEqual(DistanceSquared(Candidate), DistanceSquared(Best)) && StableTie(Candidate, Best));
            break;
        case ENSCombatTargetPriority::BacklineEnemy:
        {
            const bool bCandidateFurtherBack = Requester->GetUnitTeam() == ENSBoardUnitTeam::Player
                ? Candidate->GetVisualColumn() > Best->GetVisualColumn()
                : Candidate->GetVisualColumn() < Best->GetVisualColumn();
            bPrefer = bCandidateFurtherBack ||
                (FMath::IsNearlyEqual(Candidate->GetVisualColumn(), Best->GetVisualColumn()) && StableTie(Candidate, Best));
            break;
        }
        case ENSCombatTargetPriority::IsolatedEnemy:
        {
            const int32 CandidateCount = NeighborCount(Candidate);
            const int32 BestCount = NeighborCount(Best);
            bPrefer = CandidateCount < BestCount ||
                (CandidateCount == BestCount && StableTie(Candidate, Best));
            break;
        }
        case ENSCombatTargetPriority::MarkedEnemy:
        {
            const bool bCandidateMarked = Candidate->GetStatusEffectComponent() &&
                Candidate->GetStatusEffectComponent()->IsMarked();
            const bool bBestMarked = Best->GetStatusEffectComponent() &&
                Best->GetStatusEffectComponent()->IsMarked();
            bPrefer = (bCandidateMarked && !bBestMarked) ||
                (bCandidateMarked == bBestMarked &&
                    (DistanceSquared(Candidate) < DistanceSquared(Best) ||
                        (FMath::IsNearlyEqual(DistanceSquared(Candidate), DistanceSquared(Best)) &&
                            StableTie(Candidate, Best))));
            break;
        }
        default:
            bPrefer = DistanceSquared(Candidate) < DistanceSquared(Best) ||
                (FMath::IsNearlyEqual(DistanceSquared(Candidate), DistanceSquared(Best)) && StableTie(Candidate, Best));
            break;
        }
        if (bPrefer) Best = Candidate;
    }

    if (OutReason)
    {
        const UEnum* PriorityEnum = StaticEnum<ENSCombatTargetPriority>();
        *OutReason = PriorityEnum ? PriorityEnum->GetNameStringByValue(
            static_cast<int64>(Action.TargetPriority)) : TEXT("Priority");
    }
    return Best;
}

FNSPredictedTarget UNSCombatCoordinatorComponent::PredictCurrentTarget(
    const ANSBoardUnit* Requester) const
{
    FNSPredictedTarget Result;
    if (!Requester) return Result;
    FString Reason;
    ANSBoardUnit* Target = Requester->GetCombatDesignVersion() == ENSCombatDesignVersion::ModularV2
        ? SelectCombatV2Target(Requester, &Reason) : SelectTarget(Requester);
    if (Target)
    {
        Result.TargetInstanceId = Target->GetSourceCardInstanceId();
        Result.TargetCardId = Target->GetCardId();
        Result.Reason = Reason.IsEmpty() ? TEXT("RoleTargeting") : Reason;
        Result.Rule = FName(Result.Reason);
    }
    return Result;
}

float UNSCombatCoordinatorComponent::GetCombatTime() const
{
    if (CombatStartedAt <= 0.0f || !GetWorld()) return 0.0f;
    return FMath::Max(0.0f, GetWorld()->GetTimeSeconds() - CombatStartedAt);
}

float UNSCombatCoordinatorComponent::GetCombatDuration() const
{
    return GetCombatTime();
}

void UNSCombatCoordinatorComponent::RecordEvent(const ENSCombatEventType Type,
    const ANSBoardUnit* Source, const ANSBoardUnit* Target, const float Value,
    const FName StatusId, const FString& Context)
{
    FNSCombatRuntimeEvent Event;
    Event.Type = Type;
    Event.CombatTime = GetCombatTime();
    Event.SourceInstanceId = Source ? Source->GetSourceCardInstanceId() : FGuid();
    Event.TargetInstanceId = Target ? Target->GetSourceCardInstanceId() : FGuid();
    Event.SourceCardId = Source ? Source->GetCardId() : NAME_None;
    Event.StatusId = StatusId;
    Event.Value = Value;
    Event.Context = Context;
    constexpr int32 MaxStoredEvents = 512;
    if (CombatEvents.Num() >= MaxStoredEvents) CombatEvents.RemoveAt(0);
    CombatEvents.Add(Event);
    CombatEvent.Broadcast(Event);
    if (bCombatActive)
        RequestGameplayV2SpecialReevaluation();
}

void UNSCombatCoordinatorComponent::RequestGameplayV2SpecialReevaluation()
{
    // Copiamos primeiro para que casts sincronamente confirmados possam gerar
    // dano/morte e novos eventos sem invalidar a iteracao externa.
    TArray<TWeakObjectPtr<ANSBoardUnit>> Snapshot = Units;
    for (const TWeakObjectPtr<ANSBoardUnit>& Entry : Snapshot)
    {
        ANSBoardUnit* Unit = Entry.Get();
        UNSManaComponent* Mana = Unit ? Unit->GetManaComponent() : nullptr;
        if (Mana && Mana->IsManaFull())
            Mana->TryExecuteSpecial();
    }
}

void UNSCombatCoordinatorComponent::NotifyDamage(const ANSBoardUnit* Source,
    const ANSBoardUnit* Target, const float Damage, const bool bDot)
{
    if (Damage > 0.0f)
        RecordEvent(ENSCombatEventType::DamageApplied, Source, Target, Damage, NAME_None,
            bDot ? TEXT("dot") : TEXT("direct"));
}

void UNSCombatCoordinatorComponent::NotifyHealing(const ANSBoardUnit* Source,
    const ANSBoardUnit* Target, const float Amount)
{
    if (Amount > 0.0f)
        RecordEvent(ENSCombatEventType::HealingApplied, Source, Target, Amount);
}

void UNSCombatCoordinatorComponent::NotifyStatus(const ANSBoardUnit* Source,
    const ANSBoardUnit* Target, const FName StatusId, const bool bApplied,
    const float Intensity)
{
    RecordEvent(bApplied ? ENSCombatEventType::StatusApplied : ENSCombatEventType::StatusRemoved,
        Source, Target, Intensity, StatusId);
}

void UNSCombatCoordinatorComponent::NotifyUnitDied(const ANSBoardUnit* Unit,
    const ANSBoardUnit* Killer)
{
    if (!Unit) return;
    RecordEvent(ENSCombatEventType::UnitDied, Killer, Unit);
    if (Unit->IsRosterSystemParticipant() &&
        !FirstEliminatedUnitId.IsValid())
    {
        FirstEliminatedUnitId = Unit->GetSourceCardInstanceId();
        FirstEliminationTime = GetCombatTime();
    }
    MarkSynergiesDirty();
}

void UNSCombatCoordinatorComponent::NotifyUnitMoved(ANSBoardUnit* Unit)
{
    if (!Unit) return;
    RecordEvent(ENSCombatEventType::UnitMoved, Unit, nullptr);
    // A primeira mudanca espacial relevante de cada unidade marca a
    // formacao como suja; nao ha Tick de sinergia nem reavaliacao periodica.
    MarkSynergiesDirty();
}

void UNSCombatCoordinatorComponent::NotifyUnitLogicalCellChanged(
    ANSBoardUnit* Unit)
{
    if (bCombatActive)
        if (ANSBoardGameMode* Mode = Cast<ANSBoardGameMode>(GetOwner()))
            Mode->RefreshCombatFractureForMovedUnit(Unit);
}

void UNSCombatCoordinatorComponent::NotifyUnitPositionChanged(
    const ANSBoardUnit* Unit)
{
    if (bCombatActive && Unit && Unit->IsInCombat() && Unit->IsUnitAlive())
        RequestGameplayV2SpecialReevaluation();
}

void UNSCombatCoordinatorComponent::NotifyUnitMerged(const ANSBoardUnit* Unit)
{
    if (Unit) RecordEvent(ENSCombatEventType::UnitMerged, Unit, nullptr);
    MarkSynergiesDirty();
}

void UNSCombatCoordinatorComponent::NotifyBoardChanged(const FString& Context)
{
    RecordEvent(ENSCombatEventType::BoardChanged, nullptr, nullptr, 0.0f, NAME_None, Context);
    MarkSynergiesDirty();
}

void UNSCombatCoordinatorComponent::GetAllies(const ANSBoardUnit* Requester,
    TArray<ANSBoardUnit*>& OutAllies) const
{
    OutAllies.Reset();
    if (!Requester) return;
    for (const TWeakObjectPtr<ANSBoardUnit>& Entry : Units)
    {
        ANSBoardUnit* Unit = Entry.Get();
        if (Unit && Unit != Requester && Unit->IsUnitAlive() &&
            Unit->GetUnitTeam() == Requester->GetUnitTeam()) OutAllies.Add(Unit);
    }
}

void UNSCombatCoordinatorComponent::GetUnits(TArray<ANSBoardUnit*>& OutUnits) const
{
    OutUnits.Reset();
    for (const TWeakObjectPtr<ANSBoardUnit>& Entry : Units)
        if (ANSBoardUnit* Unit = Entry.Get()) OutUnits.Add(Unit);
}

int32 UNSCombatCoordinatorComponent::CountAlive(const ENSBoardUnitTeam Team) const
{
    int32 Count = 0;
    for (const TWeakObjectPtr<ANSBoardUnit>& Entry : Units)
        if (const ANSBoardUnit* Unit = Entry.Get(); Unit &&
            Unit->GetUnitTeam() == Team && Unit->IsUnitAlive() &&
            Unit->IsRosterSystemParticipant())
            Count += Unit->GetCombatUnitCount();
    return Count;
}

float UNSCombatCoordinatorComponent::SumAliveHealth(const ENSBoardUnitTeam Team) const
{
    float Health = 0.0f;
    for (const TWeakObjectPtr<ANSBoardUnit>& Entry : Units)
        if (const ANSBoardUnit* Unit = Entry.Get(); Unit &&
            Unit->GetUnitTeam() == Team && Unit->IsUnitAlive() &&
            Unit->IsRosterSystemParticipant())
            Health += Unit->GetHealth();
    return Health;
}

int32 UNSCombatCoordinatorComponent::CountAliveCombatants(const ENSBoardUnitTeam Team) const
{
    int32 Count = 0;
    for (const TWeakObjectPtr<ANSBoardUnit>& Entry : Units)
        if (const ANSBoardUnit* Unit = Entry.Get(); Unit &&
            Unit->GetUnitTeam() == Team && Unit->IsUnitAlive())
            Count += Unit->GetCombatUnitCount();
    return Count;
}

float UNSCombatCoordinatorComponent::SumAliveCombatHealth(const ENSBoardUnitTeam Team) const
{
    float Health = 0.0f;
    for (const TWeakObjectPtr<ANSBoardUnit>& Entry : Units)
        if (const ANSBoardUnit* Unit = Entry.Get(); Unit &&
            Unit->GetUnitTeam() == Team && Unit->IsUnitAlive())
            Health += Unit->GetHealth();
    return Health;
}

bool UNSCombatCoordinatorComponent::HasAliveCombatPresence(const ENSBoardUnitTeam Team) const
{
    return CountAliveCombatants(Team) > 0;
}
