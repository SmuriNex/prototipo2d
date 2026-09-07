#include "Cards/NSCardActionComponent.h"

#include "Base/NSBaseProgressionComponent.h"
#include "Board/NSBoardGameMode.h"
#include "Board/NSBoardGrid.h"
#include "Board/NSBoardPlayerController.h"
#include "Board/NSBoardStateComponent.h"
#include "Cards/NSDeckComponent.h"
#include "Cards/NSCardCatalogSubsystem.h"
#include "Combat/NSCombatCoordinatorComponent.h"
#include "Core/NSBoardPlayerState.h"
#include "Core/NSMatchGameState.h"
#include "GameplayV2/NSGameplayV2CoordinatorComponent.h"
#include "Engine/World.h"
#include "Engine/GameInstance.h"
#include "Units/NSBoardUnit.h"
#include "Visual/NSVisualEffectSubsystem.h"

UNSCardActionComponent::UNSCardActionComponent()
{
    PrimaryComponentTick.bCanEverTick = false;
    PendingPermanentWarriorBuff.Modifiers.AttackMultiplier = 1.0f;
}

void UNSCardActionComponent::Initialize(UNSDeckComponent* InDeck) { Deck = InDeck; }

bool UNSCardActionComponent::ValidateLocalAction(FString& OutMessage) const
{
    const ANSBoardGameMode* Mode = GetWorld()
        ? GetWorld()->GetAuthGameMode<ANSBoardGameMode>() : nullptr;
    if (Mode && Mode->CanLocalParticipantAct()) return true;
    const ANSMatchGameState* MatchState = GetWorld()
        ? GetWorld()->GetGameState<ANSMatchGameState>() : nullptr;
    if (MatchState && !MatchState->IsPlayerAlive(0))
        OutMessage = TEXT("Participante eliminado: acoes de gameplay bloqueadas");
    else if (Mode && Mode->IsScoutingBoard())
        OutMessage = TEXT("Observacao somente leitura: acoes bloqueadas");
    else
        OutMessage = TEXT("Esta acao so esta disponivel na Preparacao da sua arena");
    return false;
}

bool UNSCardActionComponent::TryDeployWarrior(const int32 HandIndex, const int32 Row,
    const int32 Column, FString& OutMessage)
{
    if (!ValidateLocalAction(OutMessage)) return false;
    ANSBoardPlayerController* Controller = Cast<ANSBoardPlayerController>(GetOwner());
    ANSMatchGameState* MatchState = GetWorld() ? GetWorld()->GetGameState<ANSMatchGameState>() : nullptr;
    ANSBoardGameMode* Mode = GetWorld() ? GetWorld()->GetAuthGameMode<ANSBoardGameMode>() : nullptr;
    ANSBoardPlayerState* State = Controller ? Controller->GetPlayerState<ANSBoardPlayerState>() : nullptr;
    UNSBoardStateComponent* BoardState = Mode ? Mode->GetBoardState() : nullptr;
    UNSCombatCoordinatorComponent* Coordinator = Mode ? Mode->GetCombatCoordinator() : nullptr;
    if (!Deck || !MatchState || MatchState->GetMatchPhase() != ENSMatchPhase::Preparation ||
        !BoardState || !Coordinator || !BoardState->CanPlaceUnit(Row, Column,
            ENSBoardUnitTeam::Player, ENSBoardUnitKind::Warrior) ||
        !Deck->GetHand().IsValidIndex(HandIndex))
    { OutMessage = TEXT("Nao e possivel posicionar nesse slot"); return false; }
    const FNSCardInstance Card = Deck->GetHand()[HandIndex];
    const FNSCardDefinition* Definition = Deck->GetCardDefinition(Card);
    const UGameInstance* GameInstance = GetWorld() ? GetWorld()->GetGameInstance() : nullptr;
    const UNSCardCatalogSubsystem* Catalog = GameInstance
        ? GameInstance->GetSubsystem<UNSCardCatalogSubsystem>() : nullptr;
    if (!Definition || !Catalog || !Catalog->IsCardActive(Card.CardId) ||
        Definition->Type != ENSCardType::Warrior)
    { OutMessage = TEXT("A carta escolhida nao esta no pool atual de Guerreiros"); return false; }
    const int32 WarriorLimit = Catalog && Catalog->IsCatalogValid()
        ? Catalog->GetBalance().MaxActiveWarriors : 4;
    if (BoardState->CountUnits(ENSBoardUnitTeam::Player, ENSBoardUnitKind::Warrior) >= WarriorLimit)
    {
        OutMessage = FString::Printf(TEXT("Limite de Guerreiros: %d/%d"), WarriorLimit, WarriorLimit);
        return false;
    }
    const int32 RequiredDeploymentValue = NSCardDeploymentValue::Required(
        Definition->GoldCost, Card.CopiesRepresented);
    const int32 OutstandingValue = NSCardDeploymentValue::Outstanding(
        Definition->GoldCost, Card);
    const int32 CardDiscount = Mode
        ? Mode->GetLocalNextCardCostDiscount(OutstandingValue, true) : 0;
    const int32 EffectiveCost = FMath::Max(0, OutstandingValue - CardDiscount);
    if (!State || !State->CanAfford(EffectiveCost))
    { OutMessage = TEXT("Ouro insuficiente"); return false; }

    FActorSpawnParameters SpawnParameters;
    SpawnParameters.Owner = Controller;
    SpawnParameters.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
    ANSBoardUnit* Unit = GetWorld()->SpawnActor<ANSBoardUnit>(ANSBoardUnit::StaticClass(),
        FVector::ZeroVector, FRotator::ZeroRotator, SpawnParameters);
    if (!Unit) { OutMessage = TEXT("Falha ao criar o Guerreiro"); return false; }
    Unit->InitializeUnit(ENSBoardUnitKind::Warrior, ENSBoardUnitTeam::Player, Row, Column,
        Definition->UnitVariant, Card.Level, 1, Definition->VisualId, Definition->Ability,
        Card.InstanceId, Card.CardId, NAME_None, false);
    if (!BoardState->RegisterUnit(Unit))
    { Unit->Destroy(); OutMessage = TEXT("O slot deixou de estar disponivel"); return false; }
    Coordinator->RegisterUnit(Unit);
    Unit->ConfigureGameplayV2Ownership(0, Deck->GetSelectedDeckTheme());
    if (Mode && Mode->GetGameplayV2Coordinator())
        Mode->GetGameplayV2Coordinator()->RegisterUnit(Unit, 0,
            Deck->GetSelectedDeckTheme());
    if (!State->TrySpendGold(EffectiveCost))
    {
        if (Mode && Mode->GetGameplayV2Coordinator())
            Mode->GetGameplayV2Coordinator()->UnregisterUnit(Unit->GetSourceCardInstanceId());
        BoardState->UnregisterUnit(Unit); Coordinator->UnregisterUnit(Unit); Unit->Destroy();
        OutMessage = TEXT("Ouro insuficiente"); return false;
    }
    FNSCardInstance Played;
    if (!Deck->MoveWarriorFromHandToBoard(HandIndex,
        RequiredDeploymentValue, Played))
    {
        State->AddGold(EffectiveCost); BoardState->UnregisterUnit(Unit);
        if (Mode && Mode->GetGameplayV2Coordinator())
            Mode->GetGameplayV2Coordinator()->UnregisterUnit(Unit->GetSourceCardInstanceId());
        Coordinator->UnregisterUnit(Unit); Unit->Destroy();
        OutMessage = TEXT("A carta nao pode sair da mao"); return false;
    }
    if (CardDiscount > 0 && Mode)
        Mode->ConsumeLocalNextCardCostDiscount(OutstandingValue, true);
    if (PendingPermanentWarriorBuff.Modifiers.AttackMultiplier > 1.0f)
    {
        Unit->ApplyPermanentBuff(PendingPermanentWarriorBuff);
        Deck->SetDeployedPermanentBuffs(Unit->GetSourceCardInstanceId(),
            Unit->GetPermanentBuffs());
        PendingPermanentWarriorBuff = FNSBuffInstance();
        PendingPermanentWarriorBuff.Modifiers.AttackMultiplier = 1.0f;
    }
    if (Mode)
    {
        Mode->ApplyCouncilEffectsToLocalUnit(Unit, true);
        Mode->RefreshLocalPersistentBoardState();
    }
    OutMessage = FString::Printf(TEXT("%s entrou no tabuleiro | -%d Ouro%s"),
        *Definition->DisplayName, EffectiveCost,
        CardDiscount > 0 ? *FString::Printf(TEXT(" (%d de desconto estrategico)"), CardDiscount) : TEXT(""));
    UE_LOG(LogTemp, Display,
        TEXT("CARD_DEPLOYED_SUCCESS: Card=%s VisualId=%s Row=%d Column=%d Copies=%d Required=%d AlreadyPaid=%d Discount=%d Cost=%d Hand=%d Gold=%d"),
        *Definition->DisplayName, *Definition->VisualId.ToString(), Row, Column,
        Card.CopiesRepresented, RequiredDeploymentValue, Card.PaidDeploymentValue,
        CardDiscount, EffectiveCost, Deck->GetHand().Num(), State->GetGold());
    return true;
}

bool UNSCardActionComponent::TryPlaySupport(const int32 HandIndex, ANSBoardUnit* TargetUnit,
    FString& OutMessage)
{
    if (!ValidateLocalAction(OutMessage)) return false;
    ANSBoardPlayerController* Controller = Cast<ANSBoardPlayerController>(GetOwner());
    ANSMatchGameState* MatchState = GetWorld() ? GetWorld()->GetGameState<ANSMatchGameState>() : nullptr;
    ANSBoardGameMode* Mode = GetWorld() ? GetWorld()->GetAuthGameMode<ANSBoardGameMode>() : nullptr;
    ANSBoardPlayerState* State = Controller ? Controller->GetPlayerState<ANSBoardPlayerState>() : nullptr;
    const FNSCardInstance Card = Deck && Deck->GetHand().IsValidIndex(HandIndex)
        ? Deck->GetHand()[HandIndex] : FNSCardInstance();
    const FNSCardDefinition* Definition = Deck ? Deck->GetCardDefinition(Card) : nullptr;
    if (!MatchState || MatchState->GetMatchPhase() != ENSMatchPhase::Preparation ||
        !Definition || Definition->Type != ENSCardType::Support || !State)
    { OutMessage = TEXT("Suporte indisponivel"); return false; }
    if (Definition->TargetMode == ENSCardTargetMode::AlliedUnit &&
        (!TargetUnit || TargetUnit->GetUnitTeam() != ENSBoardUnitTeam::Player ||
            TargetUnit->GetUnitKind() != ENSBoardUnitKind::Warrior))
    { OutMessage = TEXT("Este Suporte precisa de um Guerreiro aliado"); return false; }
    const int32 CardDiscount = Mode
        ? Mode->GetLocalNextCardCostDiscount(Definition->GoldCost, false) : 0;
    const int32 EffectiveCost = FMath::Max(0, Definition->GoldCost - CardDiscount);
    if (!State->CanAfford(EffectiveCost))
    { OutMessage = TEXT("Ouro insuficiente"); return false; }
    FNSCardInstance Used;
    if (!Deck->MoveSupportFromHandToDiscard(HandIndex, Used) || !State->TrySpendGold(EffectiveCost))
    { OutMessage = TEXT("Falha ao confirmar o Suporte; nenhum efeito aplicado"); return false; }
    if (CardDiscount > 0 && Mode)
        Mode->ConsumeLocalNextCardCostDiscount(Definition->GoldCost, false);
    auto Parameter = [Definition](const TCHAR* Name, const float Fallback)
    {
        if (const float* Value = Definition->AbilityParameters.Find(FName(Name))) return *Value;
        return Fallback;
    };
    TArray<ANSBoardUnit*> Allies;
    if (Mode && Mode->GetCombatCoordinator())
    {
        Mode->GetCombatCoordinator()->GetUnits(Allies);
        Allies.RemoveAll([](const ANSBoardUnit* Unit)
        { return !Unit || Unit->GetUnitTeam() != ENSBoardUnitTeam::Player || !Unit->IsUnitAlive(); });
    }
    switch (Definition->Ability)
    {
    case ENSCardAbility::DesertWind:
        for (ANSBoardUnit* Ally : Allies) Ally->ApplyTemporaryBuff(Parameter(TEXT("move_multiplier"), 1.25f), Parameter(TEXT("attack_interval_multiplier"), 0.85f), Parameter(TEXT("duration"), 5.0f));
        break;
    case ENSCardAbility::EmbalmingShield:
        TargetUnit->ApplyShield(Parameter(TEXT("shield"), 60.0f)); break;
    case ENSCardAbility::NileRiches:
        State->AddGold(FMath::RoundToInt(Parameter(TEXT("gold_gain"), 5.0f))); break;
    case ENSCardAbility::PressureOverload:
        TargetUnit->ApplyTemporaryBuff(Parameter(TEXT("move_multiplier"), 1.35f), Parameter(TEXT("attack_interval_multiplier"), 0.75f), Parameter(TEXT("duration"), 5.0f), Parameter(TEXT("max_health_drain_per_second"), 0.02f));
        break;
    case ENSCardAbility::LubricatedGears:
        for (ANSBoardUnit* Ally : Allies) Ally->ApplyTemporaryBuff(Parameter(TEXT("move_multiplier"), 1.2f), 1.0f, Parameter(TEXT("duration"), 5.0f));
        break;
    case ENSCardAbility::FactoryWhistle:
        PendingPermanentWarriorBuff.BuffId = FGuid::NewGuid();
        PendingPermanentWarriorBuff.Source = Definition->CardId;
        PendingPermanentWarriorBuff.SourceInstanceId = Used.InstanceId;
        PendingPermanentWarriorBuff.DisplayName = TEXT("Ritmo da Fabrica");
        PendingPermanentWarriorBuff.Description = TEXT("Ataque aumentado ate o final da partida.");
        PendingPermanentWarriorBuff.Persistence = ENSBuffPersistence::PermanentMatch;
        PendingPermanentWarriorBuff.Magnitude = Parameter(TEXT("next_unit_damage_multiplier"), 1.2f);
        PendingPermanentWarriorBuff.Modifiers.AttackMultiplier *=
            PendingPermanentWarriorBuff.Magnitude;
        PendingPermanentWarriorBuff.StackRule = ENSBuffStackRule::UniqueBySource;
        PendingPermanentWarriorBuff.VisualId = TEXT("buff_factory_whistle");
        PendingPermanentWarriorBuff.Tooltip = TEXT("Permanente | Fonte: Apito da Fabrica");
        break;
    default: break;
    }
    if (UNSVisualEffectSubsystem* Effects = GetWorld()
        ? GetWorld()->GetSubsystem<UNSVisualEffectSubsystem>() : nullptr)
    {
        ENSVisualEffectType EffectType = ENSVisualEffectType::Buff;
        switch (Definition->Ability)
        {
        case ENSCardAbility::DesertWind: EffectType = ENSVisualEffectType::Sand; break;
        case ENSCardAbility::EmbalmingShield: EffectType = ENSVisualEffectType::Shield; break;
        case ENSCardAbility::PressureOverload:
        case ENSCardAbility::LubricatedGears: EffectType = ENSVisualEffectType::Steam; break;
        default: break;
        }
        const FVector2D Position = TargetUnit
            ? FVector2D(TargetUnit->GetVisualColumn(), TargetUnit->GetVisualRow())
            : FVector2D(1.5f, static_cast<float>(NSBoardGrid::CenterRow));
        Effects->EmitAt(EffectType, Position, 0.9f);
    }
    OutMessage = FString::Printf(TEXT("%s usado | -%d Ouro | Suportes nao evoluem"),
        *Definition->DisplayName, EffectiveCost);
    if (Mode)
        Mode->RefreshLocalPersistentBoardState();
    UE_LOG(LogTemp, Display, TEXT("SUPPORT_CARD_PLAY_SUCCESS: Card=%s Cost=%d Gold=%d Discard=%d"),
        *Definition->CardId.ToString(), EffectiveCost, State->GetGold(), Deck->GetDiscardPileCount());
    return true;
}

bool UNSCardActionComponent::TrySellHandCard(const int32 HandIndex, FString& OutMessage)
{
    if (!ValidateLocalAction(OutMessage)) return false;
    ANSMatchGameState* MatchState = GetWorld()
        ? GetWorld()->GetGameState<ANSMatchGameState>() : nullptr;
    if (!Deck || !MatchState || MatchState->GetMatchPhase() != ENSMatchPhase::Preparation ||
        !Deck->GetHand().IsValidIndex(HandIndex))
    {
        OutMessage = TEXT("A carta so pode ser descartada durante a PREPARACAO");
        return false;
    }
    FNSCardInstance Removed;
    if (!Deck->DiscardHandCardForSale(HandIndex, Removed))
    {
        OutMessage = TEXT("Falha ao descartar a carta; mao preservada");
        return false;
    }
    const FNSCardDefinition* Definition = Deck->GetCardDefinition(Removed);
    OutMessage = FString::Printf(TEXT("%s descartada | +0 Ouro"),
        Definition ? *Definition->DisplayName : *Removed.CardId.ToString());
    if (ANSBoardGameMode* Mode = GetWorld()
        ? GetWorld()->GetAuthGameMode<ANSBoardGameMode>() : nullptr)
    {
        Mode->RefreshLocalPersistentBoardState();
    }
    UE_LOG(LogTemp, Display,
        TEXT("HAND_CARD_SOLD_FOR_ZERO_SUCCESS: Card=%s GoldGranted=0 Hand=%d Discard=%d"),
        *Removed.CardId.ToString(), Deck->GetHand().Num(), Deck->GetDiscardPileCount());
    return true;
}

bool UNSCardActionComponent::TryMergeHand(const int32 SourceIndex, const int32 TargetIndex,
    FString& OutMessage)
{
    if (!ValidateLocalAction(OutMessage)) return false;
    FNSCardInstance Upgraded;
    if (!Deck || !Deck->MergeHandCards(SourceIndex, TargetIndex, Upgraded))
    { OutMessage = TEXT("Para evoluir: mesma carta e mesmo nivel; Suporte nao evolui"); return false; }
    const FNSCardDefinition* Definition = Deck->GetCardDefinition(Upgraded);
    OutMessage = FString::Printf(TEXT("%s evoluiu para NV %d na mao"),
        Definition ? *Definition->DisplayName : *Upgraded.CardId.ToString(), Upgraded.Level);
    return true;
}

bool UNSCardActionComponent::TryMergeIntoUnit(const int32 SourceIndex, ANSBoardUnit* TargetUnit,
    FString& OutMessage)
{
    if (!ValidateLocalAction(OutMessage)) return false;
    ANSBoardPlayerController* Controller = Cast<ANSBoardPlayerController>(GetOwner());
    ANSBoardGameMode* Mode = GetWorld() ? GetWorld()->GetAuthGameMode<ANSBoardGameMode>() : nullptr;
    ANSBoardPlayerState* State = Controller ? Controller->GetPlayerState<ANSBoardPlayerState>() : nullptr;
    ANSMatchGameState* MatchState = GetWorld()
        ? GetWorld()->GetGameState<ANSMatchGameState>() : nullptr;
    if (!Deck || !TargetUnit || !State || !MatchState ||
        MatchState->GetMatchPhase() != ENSMatchPhase::Preparation ||
        TargetUnit->GetUnitTeam() != ENSBoardUnitTeam::Player ||
        TargetUnit->GetUnitKind() != ENSBoardUnitKind::Warrior ||
        !Deck->CanMergeHandCardWithDeployed(SourceIndex, TargetUnit->GetSourceCardInstanceId()))
    { OutMessage = TEXT("Para evoluir: mesmo Guerreiro e mesmo nivel"); return false; }
    const FNSCardInstance Source = Deck->GetHand()[SourceIndex];
    const FNSCardDefinition* SourceDefinition = Deck->GetCardDefinition(Source);
    const UGameInstance* GameInstance = GetWorld() ? GetWorld()->GetGameInstance() : nullptr;
    const UNSCardCatalogSubsystem* Catalog = GameInstance
        ? GameInstance->GetSubsystem<UNSCardCatalogSubsystem>() : nullptr;
    if (!Catalog || !Catalog->IsCardActive(Source.CardId))
    { OutMessage = TEXT("A carta de evolucao nao esta no pool atual"); return false; }
    const FNSCardInstance* TargetCard = Deck->FindDeployedCard(
        TargetUnit->GetSourceCardInstanceId());
    const int32 BaseCost = SourceDefinition ? SourceDefinition->GoldCost : INDEX_NONE;
    if (!TargetCard || BaseCost < 0)
    {
        OutMessage = TEXT("Estado persistente da unidade indisponivel");
        return false;
    }
    const int32 CombinedCopies = Source.CopiesRepresented +
        TargetCard->CopiesRepresented;
    const int32 RequiredDeploymentValue = NSCardDeploymentValue::Required(
        BaseCost, CombinedCopies);
    const int32 AlreadyPaidValue = FMath::Max(0, Source.PaidDeploymentValue) +
        FMath::Max(0, TargetCard->PaidDeploymentValue);
    const int32 OutstandingValue = FMath::Max(0,
        RequiredDeploymentValue - AlreadyPaidValue);
    const int32 CardDiscount = Mode
        ? Mode->GetLocalNextCardCostDiscount(OutstandingValue, true) : 0;
    const int32 EffectiveCost = FMath::Max(0, OutstandingValue - CardDiscount);
    if (!State->CanAfford(EffectiveCost))
    {
        OutMessage = TEXT("Ouro insuficiente para usar esta copia na evolucao");
        return false;
    }
    const int32 PreviousLevel = TargetUnit->GetUnitLevel();
    if (!TargetUnit->UpgradeToLevel(PreviousLevel + 1))
    { OutMessage = TEXT("A unidade recusou a evolucao; carta preservada"); return false; }
    if (!State->TrySpendGold(EffectiveCost))
    {
        TargetUnit->RestoreLevelForTransaction(PreviousLevel);
        OutMessage = TEXT("Ouro insuficiente; unidade e carta preservadas");
        return false;
    }
    FNSCardInstance Upgraded;
    if (!Deck->MergeHandCardIntoDeployed(SourceIndex,
        TargetUnit->GetSourceCardInstanceId(), RequiredDeploymentValue, Upgraded))
    {
        TargetUnit->RestoreLevelForTransaction(PreviousLevel);
        State->AddGold(EffectiveCost);
        OutMessage = TEXT("Falha na fusao; estado anterior restaurado"); return false;
    }
    if (CardDiscount > 0 && Mode)
        Mode->ConsumeLocalNextCardCostDiscount(OutstandingValue, true);
    if (Mode)
    {
        Mode->ApplyCouncilEffectsToLocalUnit(TargetUnit, false);
        Mode->RefreshLocalPersistentBoardState();
    }
    const FNSCardDefinition* Definition = Deck->GetCardDefinition(Upgraded);
    OutMessage = FString::Printf(TEXT("%s evoluiu para NV %d no tabuleiro | -%d Ouro"),
        Definition ? *Definition->DisplayName : *Upgraded.CardId.ToString(), Upgraded.Level,
        EffectiveCost);
    UE_LOG(LogTemp, Display,
        TEXT("CARD_UNIT_EVOLUTION_PAID_SUCCESS: Card=%s Level=%d Copies=%d Required=%d AlreadyPaid=%d Discount=%d Cost=%d Gold=%d"),
        *Upgraded.CardId.ToString(), Upgraded.Level, CombinedCopies,
        RequiredDeploymentValue, AlreadyPaidValue, CardDiscount, EffectiveCost,
        State->GetGold());
    return true;
}

bool UNSCardActionComponent::TryMergeUnits(ANSBoardUnit* SourceUnit,
    ANSBoardUnit* TargetUnit, FString& OutMessage)
{
    if (!ValidateLocalAction(OutMessage)) return false;
    ANSBoardPlayerController* Controller = Cast<ANSBoardPlayerController>(GetOwner());
    ANSBoardGameMode* Mode = GetWorld()
        ? GetWorld()->GetAuthGameMode<ANSBoardGameMode>() : nullptr;
    ANSBoardPlayerState* State = Controller
        ? Controller->GetPlayerState<ANSBoardPlayerState>() : nullptr;
    ANSMatchGameState* MatchState = GetWorld()
        ? GetWorld()->GetGameState<ANSMatchGameState>() : nullptr;
    if (!Deck || !Mode || !State || !MatchState || !SourceUnit || !TargetUnit ||
        SourceUnit == TargetUnit ||
        MatchState->GetMatchPhase() != ENSMatchPhase::Preparation ||
        SourceUnit->GetUnitTeam() != ENSBoardUnitTeam::Player ||
        TargetUnit->GetUnitTeam() != ENSBoardUnitTeam::Player ||
        SourceUnit->GetUnitKind() != ENSBoardUnitKind::Warrior ||
        TargetUnit->GetUnitKind() != ENSBoardUnitKind::Warrior ||
        !Deck->CanMergeDeployedCards(SourceUnit->GetSourceCardInstanceId(),
            TargetUnit->GetSourceCardInstanceId()))
    {
        OutMessage = TEXT("Para evoluir no campo: mesmo Guerreiro e mesmo nivel");
        return false;
    }

    const FNSCardInstance* SourceCard = Deck->FindDeployedCard(
        SourceUnit->GetSourceCardInstanceId());
    const FNSCardInstance* TargetCard = Deck->FindDeployedCard(
        TargetUnit->GetSourceCardInstanceId());
    const FNSCardDefinition* Definition = SourceCard
        ? Deck->GetCardDefinition(*SourceCard) : nullptr;
    if (!SourceCard || !TargetCard || !Definition) return false;
    const int32 Copies = SourceCard->CopiesRepresented + TargetCard->CopiesRepresented;
    const int32 Required = NSCardDeploymentValue::Required(Definition->GoldCost, Copies);
    const int32 AlreadyPaid = FMath::Max(0, SourceCard->PaidDeploymentValue) +
        FMath::Max(0, TargetCard->PaidDeploymentValue);
    const int32 Outstanding = FMath::Max(0, Required - AlreadyPaid);
    const int32 Discount = Mode->GetLocalNextCardCostDiscount(Outstanding, true);
    const int32 Cost = FMath::Max(0, Outstanding - Discount);
    if (!State->CanAfford(Cost))
    {
        OutMessage = TEXT("Ouro insuficiente para liquidar a fusao no campo");
        return false;
    }

    const int32 PreviousLevel = TargetUnit->GetUnitLevel();
    if (!TargetUnit->UpgradeToLevel(PreviousLevel + 1) || !State->TrySpendGold(Cost))
    {
        TargetUnit->RestoreLevelForTransaction(PreviousLevel);
        OutMessage = TEXT("A fusao no campo foi recusada; estado preservado");
        return false;
    }
    FNSCardInstance Upgraded;
    if (!Deck->MergeDeployedCards(SourceUnit->GetSourceCardInstanceId(),
        TargetUnit->GetSourceCardInstanceId(), Required, Upgraded))
    {
        TargetUnit->RestoreLevelForTransaction(PreviousLevel);
        State->AddGold(Cost);
        OutMessage = TEXT("Falha na fusao no campo; transacao revertida");
        return false;
    }
    if (Discount > 0)
        Mode->ConsumeLocalNextCardCostDiscount(Outstanding, true);
    Mode->ClearCouncilTargetForLocal(SourceUnit->GetSourceCardInstanceId());
    Mode->GetBoardState()->UnregisterUnit(SourceUnit);
    Mode->GetCombatCoordinator()->UnregisterUnit(SourceUnit);
    if (Mode->GetGameplayV2Coordinator())
        Mode->GetGameplayV2Coordinator()->UnregisterUnit(
            SourceUnit->GetSourceCardInstanceId());
    SourceUnit->Destroy();
    Mode->ApplyCouncilEffectsToLocalUnit(TargetUnit, false);
    Mode->RefreshLocalPersistentBoardState();
    OutMessage = FString::Printf(TEXT("%s evoluiu para NV %d no campo | -%d Ouro"),
        *Definition->DisplayName, Upgraded.Level, Cost);
    UE_LOG(LogTemp, Display,
        TEXT("CARD_FIELD_MERGE_PAID_SUCCESS: Card=%s Level=%d Copies=%d Required=%d AlreadyPaid=%d Cost=%d"),
        *Upgraded.CardId.ToString(), Upgraded.Level, Copies, Required,
        AlreadyPaid, Cost);
    return true;
}

bool UNSCardActionComponent::TryChooseHandSpecialization(const int32 HandIndex,
    const FName SpecializationId, FString& OutMessage)
{
    // Mantido como ponto de compatibilidade para chamadas antigas. A escolha
    // NV3 ramificada foi aposentada; Guerreiros evoluem linearmente ate NV4.
    OutMessage = TEXT("Especializacoes foram removidas: evolua linearmente de NV1 ate NV4.");
    UE_LOG(LogTemp, Verbose, TEXT("SPECIALIZATION_RETIRED: HandIndex=%d Requested=%s"),
        HandIndex, *SpecializationId.ToString());
    return false;
}

bool UNSCardActionComponent::TryChooseUnitSpecialization(ANSBoardUnit* Unit,
    const FName SpecializationId, FString& OutMessage)
{
    OutMessage = TEXT("Especializacoes foram removidas: evolua linearmente de NV1 ate NV4.");
    UE_LOG(LogTemp, Verbose, TEXT("SPECIALIZATION_RETIRED: Unit=%s Requested=%s"),
        Unit ? *Unit->GetName() : TEXT("None"), *SpecializationId.ToString());
    return false;
}

bool UNSCardActionComponent::TryReposition(ANSBoardUnit* Unit, const int32 NewRow,
    const int32 NewColumn, FString& OutMessage)
{
    if (!ValidateLocalAction(OutMessage)) return false;
    ANSMatchGameState* MatchState = GetWorld() ? GetWorld()->GetGameState<ANSMatchGameState>() : nullptr;
    ANSBoardGameMode* Mode = GetWorld() ? GetWorld()->GetAuthGameMode<ANSBoardGameMode>() : nullptr;
    UNSBoardStateComponent* State = Mode ? Mode->GetBoardState() : nullptr;
    if (!MatchState || MatchState->GetMatchPhase() != ENSMatchPhase::Preparation || !Unit ||
        Unit->GetUnitTeam() != ENSBoardUnitTeam::Player || Unit->GetUnitKind() != ENSBoardUnitKind::Warrior ||
        !State || !State->MoveUnit(Unit, NewRow, NewColumn)) return false;
    Mode->RefreshLocalPersistentBoardState();
    OutMessage = FString::Printf(TEXT("Guerreiro reposicionado para [%d,%d] | 0 Ouro"), NewRow + 1, NewColumn + 1);
    UE_LOG(LogTemp, Display, TEXT("UNIT_REPOSITION_SUCCESS: Row=%d Column=%d GoldCost=0"), NewRow, NewColumn);
    return true;
}

bool UNSCardActionComponent::TryUpgradeBase(FString& OutMessage)
{
    if (!ValidateLocalAction(OutMessage)) return false;
    ANSBoardPlayerController* Controller = Cast<ANSBoardPlayerController>(GetOwner());
    ANSBoardGameMode* Mode = GetWorld() ? GetWorld()->GetAuthGameMode<ANSBoardGameMode>() : nullptr;
    ANSBoardPlayerState* State = Controller ? Controller->GetPlayerState<ANSBoardPlayerState>() : nullptr;
    if (!Mode || !Mode->TryUpgradeBase(State)) return false;
    const UNSBaseProgressionComponent* Base = Mode->GetBaseProgression();
    OutMessage = FString::Printf(TEXT("BASE NV %d | %d soldados | atributos x%.2f"),
        Base->GetLevel(), Base->GetSoldierCount(), Base->GetSoldierStatMultiplier());
    return true;
}

int32 UNSCardActionComponent::CalculateSaleValue(const FGuid& InstanceId) const
{
    const FNSCardInstance* Card = Deck ? Deck->FindDeployedCard(InstanceId) : nullptr;
    const FNSCardDefinition* Definition = Card ? Deck->GetCardDefinition(*Card) : nullptr;
    if (!Card || !Definition || Definition->GoldCost <= 0) return 0;
    const UGameInstance* GameInstance = GetWorld() ? GetWorld()->GetGameInstance() : nullptr;
    const UNSCardCatalogSubsystem* Catalog = GameInstance
        ? GameInstance->GetSubsystem<UNSCardCatalogSubsystem>() : nullptr;
    float Ratio = Catalog && Catalog->IsCatalogValid()
        ? Catalog->GetBalance().SellRefundRatio : 0.5f;
    if (const ANSBoardGameMode* Mode = GetWorld()
        ? GetWorld()->GetAuthGameMode<ANSBoardGameMode>() : nullptr)
    {
        Ratio = Mode->GetLocalCouncilSellRefundRatio(Ratio);
    }
    return FMath::Max(1, FMath::FloorToInt(
        static_cast<float>(Definition->GoldCost * Card->CopiesRepresented) * Ratio));
}

bool UNSCardActionComponent::TrySellUnit(ANSBoardUnit* Unit, FString& OutMessage)
{
    if (!ValidateLocalAction(OutMessage)) return false;
    ANSMatchGameState* MatchState = GetWorld() ? GetWorld()->GetGameState<ANSMatchGameState>() : nullptr;
    ANSBoardGameMode* Mode = GetWorld() ? GetWorld()->GetAuthGameMode<ANSBoardGameMode>() : nullptr;
    ANSBoardPlayerController* Controller = Cast<ANSBoardPlayerController>(GetOwner());
    ANSBoardPlayerState* PlayerState = Controller
        ? Controller->GetPlayerState<ANSBoardPlayerState>() : nullptr;
    if (!Deck || !Mode || !PlayerState || !MatchState ||
        MatchState->GetMatchPhase() != ENSMatchPhase::Preparation || !Unit ||
        Unit->GetUnitTeam() != ENSBoardUnitTeam::Player ||
        Unit->GetUnitKind() != ENSBoardUnitKind::Warrior)
    {
        OutMessage = TEXT("Somente Guerreiros proprios podem ser vendidos na Preparacao");
        return false;
    }
    const int32 Value = CalculateSaleValue(Unit->GetSourceCardInstanceId());
    FNSCardInstance Removed;
    if (Value <= 0 || !Deck->RemoveDeployedCardForSale(
        Unit->GetSourceCardInstanceId(), Removed))
    {
        OutMessage = TEXT("Venda invalida; unidade e Ouro preservados");
        return false;
    }
    Mode->ClearCouncilTargetForLocal(Unit->GetSourceCardInstanceId());
    Unit->ClearPermanentBuffs();
    Mode->GetBoardState()->UnregisterUnit(Unit);
    Mode->GetCombatCoordinator()->UnregisterUnit(Unit);
    if (Mode->GetGameplayV2Coordinator())
        Mode->GetGameplayV2Coordinator()->UnregisterUnit(
            Unit->GetSourceCardInstanceId());
    PlayerState->AddGold(Value);
    Unit->Destroy();
    Mode->RefreshLocalPersistentBoardState();
    OutMessage = FString::Printf(TEXT("Guerreiro vendido por %d Ouro"), Value);
    UE_LOG(LogTemp, Display,
        TEXT("UNIT_SALE_SUCCESS: Card=%s Level=%d Copies=%d Refund=%d"),
        *Removed.CardId.ToString(), Removed.Level, Removed.CopiesRepresented, Value);
    return true;
}
