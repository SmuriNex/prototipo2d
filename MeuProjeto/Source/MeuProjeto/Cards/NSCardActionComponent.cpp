#include "Cards/NSCardActionComponent.h"

#include "Base/NSBaseProgressionComponent.h"
#include "Board/NSBoardField.h"
#include "Board/NSBoardGameMode.h"
#include "Board/NSBoardGrid.h"
#include "Board/NSBoardPlayerController.h"
#include "Board/NSBoardStateComponent.h"
#include "Cards/NSDeckComponent.h"
#include "Cards/NSCardCatalogSubsystem.h"
#include "Combat/NSCombatCoordinatorComponent.h"
#include "Core/NSBoardPlayerState.h"
#include "Core/NSMatchGameState.h"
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

bool UNSCardActionComponent::TryDeployWarrior(const int32 HandIndex, const int32 Row,
    const int32 Column, FString& OutMessage)
{
    ANSBoardPlayerController* Controller = Cast<ANSBoardPlayerController>(GetOwner());
    ANSMatchGameState* MatchState = GetWorld() ? GetWorld()->GetGameState<ANSMatchGameState>() : nullptr;
    ANSBoardGameMode* Mode = GetWorld() ? GetWorld()->GetAuthGameMode<ANSBoardGameMode>() : nullptr;
    ANSBoardPlayerState* State = Controller ? Controller->GetPlayerState<ANSBoardPlayerState>() : nullptr;
    UNSBoardStateComponent* BoardState = Mode ? Mode->GetBoardState() : nullptr;
    UNSCombatCoordinatorComponent* Coordinator = Mode ? Mode->GetCombatCoordinator() : nullptr;
    if (!Deck || !MatchState || MatchState->GetMatchPhase() != ENSMatchPhase::Preparation ||
        !BoardState || !Coordinator || !BoardState->IsPlayerCell(Row, Column) ||
        !BoardState->IsCellFree(Row, Column) || !Deck->GetHand().IsValidIndex(HandIndex))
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
    if (!State || !State->CanAfford(Definition->GoldCost))
    { OutMessage = TEXT("Ouro insuficiente"); return false; }

    FActorSpawnParameters SpawnParameters;
    SpawnParameters.Owner = Controller;
    SpawnParameters.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
    ANSBoardUnit* Unit = GetWorld()->SpawnActor<ANSBoardUnit>(ANSBoardUnit::StaticClass(),
        FVector::ZeroVector, FRotator::ZeroRotator, SpawnParameters);
    if (!Unit) { OutMessage = TEXT("Falha ao criar o Guerreiro"); return false; }
    Unit->InitializeUnit(ENSBoardUnitKind::Warrior, ENSBoardUnitTeam::Player, Row, Column,
        Definition->UnitVariant, Card.Level, 1, Definition->VisualId, Definition->Ability,
        Card.InstanceId, Card.CardId, Card.SpecializationId, Card.bSpecializationChosen);
    if (!BoardState->RegisterUnit(Unit))
    { Unit->Destroy(); OutMessage = TEXT("O slot deixou de estar disponivel"); return false; }
    Coordinator->RegisterUnit(Unit);
    if (!State->TrySpendGold(Definition->GoldCost))
    {
        BoardState->UnregisterUnit(Unit); Coordinator->UnregisterUnit(Unit); Unit->Destroy();
        OutMessage = TEXT("Ouro insuficiente"); return false;
    }
    FNSCardInstance Played;
    if (!Deck->MoveWarriorFromHandToBoard(HandIndex, Played))
    {
        State->AddGold(Definition->GoldCost); BoardState->UnregisterUnit(Unit);
        Coordinator->UnregisterUnit(Unit); Unit->Destroy();
        OutMessage = TEXT("A carta nao pode sair da mao"); return false;
    }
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
    }
    OutMessage = FString::Printf(TEXT("%s entrou no campo | -%d Ouro"),
        *Definition->DisplayName, Definition->GoldCost);
    UE_LOG(LogTemp, Display,
        TEXT("CARD_DEPLOYED_SUCCESS: Card=%s VisualId=%s Row=%d Column=%d Cost=%d Hand=%d Gold=%d"),
        *Definition->DisplayName, *Definition->VisualId.ToString(), Row, Column, Definition->GoldCost,
        Deck->GetHand().Num(), State->GetGold());
    return true;
}

bool UNSCardActionComponent::TryPlaySupport(const int32 HandIndex, ANSBoardUnit* TargetUnit,
    FString& OutMessage)
{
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
    if (!State->CanAfford(Definition->GoldCost))
    { OutMessage = TEXT("Ouro insuficiente"); return false; }
    FNSCardInstance Used;
    if (!Deck->MoveSupportFromHandToDiscard(HandIndex, Used) || !State->TrySpendGold(Definition->GoldCost))
    { OutMessage = TEXT("Falha ao confirmar o Suporte; nenhum efeito aplicado"); return false; }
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
        *Definition->DisplayName, Definition->GoldCost);
    UE_LOG(LogTemp, Display, TEXT("SUPPORT_CARD_PLAY_SUCCESS: Card=%s Cost=%d Gold=%d Discard=%d"),
        *Definition->CardId.ToString(), Definition->GoldCost, State->GetGold(), Deck->GetDiscardPileCount());
    return true;
}

bool UNSCardActionComponent::TryPlaceField(const int32 HandIndex, const int32 Row,
    const int32 Column, FString& OutMessage)
{
    ANSBoardPlayerController* Controller = Cast<ANSBoardPlayerController>(GetOwner());
    ANSMatchGameState* MatchState = GetWorld() ? GetWorld()->GetGameState<ANSMatchGameState>() : nullptr;
    ANSBoardGameMode* Mode = GetWorld() ? GetWorld()->GetAuthGameMode<ANSBoardGameMode>() : nullptr;
    ANSBoardPlayerState* State = Controller ? Controller->GetPlayerState<ANSBoardPlayerState>() : nullptr;
    UNSBoardStateComponent* BoardState = Mode ? Mode->GetBoardState() : nullptr;
    const FNSCardInstance Card = Deck && Deck->GetHand().IsValidIndex(HandIndex)
        ? Deck->GetHand()[HandIndex] : FNSCardInstance();
    const FNSCardDefinition* Definition = Deck ? Deck->GetCardDefinition(Card) : nullptr;
    const UGameInstance* GameInstance = GetWorld() ? GetWorld()->GetGameInstance() : nullptr;
    const UNSCardCatalogSubsystem* Catalog = GameInstance
        ? GameInstance->GetSubsystem<UNSCardCatalogSubsystem>() : nullptr;
    const bool bActiveField = Definition && Catalog && Catalog->IsCardActive(Card.CardId) &&
        Definition->Type == ENSCardType::Field;
    const bool bOffensiveMagic = bActiveField && NSIsOffensiveFieldMagic(Definition->Ability);
    const bool bCorrectSide = BoardState && Definition &&
        (bOffensiveMagic ? BoardState->IsEnemyCell(Row, Column)
            : BoardState->IsPlayerCell(Row, Column));
    if (!MatchState || MatchState->GetMatchPhase() != ENSMatchPhase::Preparation || !Definition ||
        !bActiveField || !State || !BoardState ||
        !bCorrectSide || !BoardState->IsCellFree(Row, Column))
    { OutMessage = bOffensiveMagic
        ? TEXT("Esta magia precisa de um slot livre no campo inimigo")
        : TEXT("Esta estrutura precisa de um slot livre do seu lado"); return false; }
    const int32 FieldLimit = Catalog && Catalog->IsCatalogValid()
        ? Catalog->GetBalance().MaxActiveFields : 2;
    if (BoardState->CountFieldsOwnedBy(ENSBoardUnitTeam::Player) >= FieldLimit)
    {
        OutMessage = FString::Printf(TEXT("Campos ativos: %d/%d"), FieldLimit, FieldLimit);
        return false;
    }
    if (!State->CanAfford(Definition->GoldCost))
    { OutMessage = TEXT("Ouro insuficiente"); return false; }
    ANSBoardField* Field = GetWorld()->SpawnActor<ANSBoardField>();
    if (!Field) { OutMessage = TEXT("Falha ao criar Campo"); return false; }
    Field->InitializeField(Row, Column, Card, *Definition, ENSBoardUnitTeam::Player);
    if (!BoardState->RegisterField(Field)) { Field->Destroy(); return false; }
    if (Mode->GetCombatCoordinator()) Mode->GetCombatCoordinator()->RegisterField(Field);
    if (!State->TrySpendGold(Definition->GoldCost))
    {
        BoardState->UnregisterField(Field);
        if (Mode->GetCombatCoordinator()) Mode->GetCombatCoordinator()->UnregisterField(Field);
        Field->Destroy(); return false;
    }
    FNSCardInstance Played;
    if (!Deck->MoveFieldFromHandToBoard(HandIndex, Played))
    {
        State->AddGold(Definition->GoldCost); BoardState->UnregisterField(Field);
        if (Mode->GetCombatCoordinator()) Mode->GetCombatCoordinator()->UnregisterField(Field);
        Field->Destroy(); return false;
    }
    if (Mode)
    {
        Mode->ApplyCouncilEffectsToLocalField(Field);
    }
    OutMessage = FString::Printf(TEXT("%s colocado NV %d | -%d Ouro"),
        *Definition->DisplayName, Card.Level, Definition->GoldCost);
    UE_LOG(LogTemp, Display, TEXT("FIELD_CARD_PLACED_SUCCESS: Card=%s Level=%d Row=%d Column=%d"),
        *Card.CardId.ToString(), Card.Level, Row, Column);
    return true;
}

bool UNSCardActionComponent::TrySellHandCard(const int32 HandIndex, FString& OutMessage)
{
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
    UE_LOG(LogTemp, Display,
        TEXT("HAND_CARD_SOLD_FOR_ZERO_SUCCESS: Card=%s GoldGranted=0 Hand=%d Discard=%d"),
        *Removed.CardId.ToString(), Deck->GetHand().Num(), Deck->GetDiscardPileCount());
    return true;
}

bool UNSCardActionComponent::TryMergeHand(const int32 SourceIndex, const int32 TargetIndex,
    FString& OutMessage)
{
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
    const int32 SourceCost = SourceDefinition ? SourceDefinition->GoldCost : INDEX_NONE;
    if (SourceCost < 0 || !State->CanAfford(SourceCost))
    {
        OutMessage = TEXT("Ouro insuficiente para usar esta copia na evolucao");
        return false;
    }
    const int32 PreviousLevel = TargetUnit->GetUnitLevel();
    if (!TargetUnit->UpgradeToLevel(PreviousLevel + 1))
    { OutMessage = TEXT("A unidade recusou a evolucao; carta preservada"); return false; }
    if (!State->TrySpendGold(SourceCost))
    {
        TargetUnit->RestoreLevelForTransaction(PreviousLevel);
        OutMessage = TEXT("Ouro insuficiente; unidade e carta preservadas");
        return false;
    }
    FNSCardInstance Upgraded;
    if (!Deck->MergeHandCardIntoDeployed(SourceIndex, TargetUnit->GetSourceCardInstanceId(), Upgraded))
    {
        TargetUnit->RestoreLevelForTransaction(PreviousLevel);
        State->AddGold(SourceCost);
        OutMessage = TEXT("Falha na fusao; estado anterior restaurado"); return false;
    }
    if (Mode)
    {
        Mode->ApplyCouncilEffectsToLocalUnit(TargetUnit, false);
    }
    const FNSCardDefinition* Definition = Deck->GetCardDefinition(Upgraded);
    OutMessage = FString::Printf(TEXT("%s evoluiu para NV %d no campo | -%d Ouro"),
        Definition ? *Definition->DisplayName : *Upgraded.CardId.ToString(), Upgraded.Level,
        SourceCost);
    UE_LOG(LogTemp, Display,
        TEXT("CARD_UNIT_EVOLUTION_PAID_SUCCESS: Card=%s Level=%d Cost=%d Gold=%d"),
        *Upgraded.CardId.ToString(), Upgraded.Level, SourceCost, State->GetGold());
    return true;
}

bool UNSCardActionComponent::TryChooseHandSpecialization(const int32 HandIndex,
    const FName SpecializationId, FString& OutMessage)
{
    const ANSMatchGameState* MatchState = GetWorld()
        ? GetWorld()->GetGameState<ANSMatchGameState>() : nullptr;
    if (!Deck || !MatchState || MatchState->GetMatchPhase() != ENSMatchPhase::Preparation)
    { OutMessage = TEXT("Escolha a especializacao durante a PREPARACAO"); return false; }
    FNSCardInstance Updated;
    if (!Deck->ChooseHandSpecialization(HandIndex, SpecializationId, Updated))
    { OutMessage = TEXT("Caminho invalido, ja escolhido ou Guerreiro abaixo do NV3"); return false; }
    const FNSCardDefinition* Definition = Deck->GetCardDefinition(Updated);
    const FNSSpecializationDefinition* Spec = Definition
        ? Definition->Specializations.FindByPredicate(
            [SpecializationId](const FNSSpecializationDefinition& Entry)
            { return Entry.SpecializationId == SpecializationId; }) : nullptr;
    OutMessage = FString::Printf(TEXT("%s escolheu %s | escolha permanente"),
        Definition ? *Definition->DisplayName : *Updated.CardId.ToString(),
        Spec ? *Spec->DisplayName : *SpecializationId.ToString());
    UE_LOG(LogTemp, Display, TEXT("SPECIALIZATION_HAND_CHOICE_SUCCESS: Card=%s Branch=%s Level=%d"),
        *Updated.CardId.ToString(), *SpecializationId.ToString(), Updated.Level);
    return true;
}

bool UNSCardActionComponent::TryChooseUnitSpecialization(ANSBoardUnit* Unit,
    const FName SpecializationId, FString& OutMessage)
{
    ANSBoardGameMode* Mode = GetWorld() ? GetWorld()->GetAuthGameMode<ANSBoardGameMode>() : nullptr;
    const ANSMatchGameState* MatchState = GetWorld()
        ? GetWorld()->GetGameState<ANSMatchGameState>() : nullptr;
    if (!Deck || !Unit || Unit->GetUnitTeam() != ENSBoardUnitTeam::Player ||
        !MatchState || MatchState->GetMatchPhase() != ENSMatchPhase::Preparation)
    { OutMessage = TEXT("Escolha um Guerreiro seu durante a PREPARACAO"); return false; }
    FNSCardInstance Updated;
    if (!Deck->ChooseDeployedSpecialization(Unit->GetSourceCardInstanceId(),
        SpecializationId, Updated))
    { OutMessage = TEXT("Caminho invalido, ja escolhido ou Guerreiro abaixo do NV3"); return false; }
    if (!Unit->ChooseSpecialization(SpecializationId))
    { OutMessage = TEXT("A unidade recusou a especializacao"); return false; }
    if (Mode) Mode->RefreshLocalPersistentBoardState();
    const FNSCardDefinition* Definition = Deck->GetCardDefinition(Updated);
    const FNSSpecializationDefinition* Spec = Definition
        ? Definition->Specializations.FindByPredicate(
            [SpecializationId](const FNSSpecializationDefinition& Entry)
            { return Entry.SpecializationId == SpecializationId; }) : nullptr;
    OutMessage = FString::Printf(TEXT("%s escolheu %s | escolha permanente"),
        Definition ? *Definition->DisplayName : *Updated.CardId.ToString(),
        Spec ? *Spec->DisplayName : *SpecializationId.ToString());
    UE_LOG(LogTemp, Display, TEXT("SPECIALIZATION_UNIT_CHOICE_SUCCESS: Card=%s Branch=%s Level=%d"),
        *Updated.CardId.ToString(), *SpecializationId.ToString(), Updated.Level);
    return true;
}

bool UNSCardActionComponent::TryMergeIntoField(const int32 SourceIndex, ANSBoardField* TargetField,
    FString& OutMessage)
{
    ANSBoardPlayerController* Controller = Cast<ANSBoardPlayerController>(GetOwner());
    ANSBoardPlayerState* State = Controller ? Controller->GetPlayerState<ANSBoardPlayerState>() : nullptr;
    ANSMatchGameState* MatchState = GetWorld()
        ? GetWorld()->GetGameState<ANSMatchGameState>() : nullptr;
    if (!Deck || !TargetField || !State || !MatchState ||
        MatchState->GetMatchPhase() != ENSMatchPhase::Preparation ||
        TargetField->GetOwningTeam() != ENSBoardUnitTeam::Player ||
        !Deck->CanMergeHandCardWithDeployed(SourceIndex, TargetField->GetSourceCardInstanceId()))
    { OutMessage = TEXT("Para evoluir: mesmo Campo e mesmo nivel"); return false; }
    const FNSCardInstance Source = Deck->GetHand()[SourceIndex];
    const FNSCardDefinition* SourceDefinition = Deck->GetCardDefinition(Source);
    const UGameInstance* GameInstance = GetWorld() ? GetWorld()->GetGameInstance() : nullptr;
    const UNSCardCatalogSubsystem* Catalog = GameInstance
        ? GameInstance->GetSubsystem<UNSCardCatalogSubsystem>() : nullptr;
    if (!Catalog || !Catalog->IsCardActive(Source.CardId))
    { OutMessage = TEXT("A carta de evolucao nao esta no pool atual"); return false; }
    const int32 SourceCost = SourceDefinition ? SourceDefinition->GoldCost : INDEX_NONE;
    if (SourceCost < 0 || !State->CanAfford(SourceCost))
    {
        OutMessage = TEXT("Ouro insuficiente para usar esta copia na evolucao");
        return false;
    }
    const int32 PreviousLevel = TargetField->GetFieldLevel();
    if (!TargetField->UpgradeToLevel(PreviousLevel + 1))
    { OutMessage = TEXT("Campo ja esta no nivel maximo ou recusou a evolucao"); return false; }
    if (!State->TrySpendGold(SourceCost))
    {
        TargetField->RestoreLevelForTransaction(PreviousLevel);
        OutMessage = TEXT("Ouro insuficiente; Campo e carta preservados");
        return false;
    }
    FNSCardInstance Upgraded;
    if (!Deck->MergeHandCardIntoDeployed(SourceIndex,
        TargetField->GetSourceCardInstanceId(), Upgraded))
    {
        TargetField->RestoreLevelForTransaction(PreviousLevel);
        State->AddGold(SourceCost);
        OutMessage = TEXT("Falha na fusao; Campo e carta foram preservados");
        return false;
    }
    ANSBoardGameMode* Mode = GetWorld() ? GetWorld()->GetAuthGameMode<ANSBoardGameMode>() : nullptr;
    if (Mode)
    {
        Mode->ApplyCouncilEffectsToLocalField(TargetField);
    }
    const FNSCardDefinition* Definition = Deck->GetCardDefinition(Upgraded);
    OutMessage = FString::Printf(TEXT("%s evoluiu para NV %d no campo | -%d Ouro"),
        Definition ? *Definition->DisplayName : *Upgraded.CardId.ToString(), Upgraded.Level,
        SourceCost);
    UE_LOG(LogTemp, Display,
        TEXT("CARD_FIELD_EVOLUTION_PAID_SUCCESS: Card=%s Level=%d Cost=%d Gold=%d"),
        *Upgraded.CardId.ToString(), Upgraded.Level, SourceCost, State->GetGold());
    return true;
}

bool UNSCardActionComponent::TryReposition(ANSBoardUnit* Unit, const int32 NewRow,
    const int32 NewColumn, FString& OutMessage)
{
    ANSMatchGameState* MatchState = GetWorld() ? GetWorld()->GetGameState<ANSMatchGameState>() : nullptr;
    ANSBoardGameMode* Mode = GetWorld() ? GetWorld()->GetAuthGameMode<ANSBoardGameMode>() : nullptr;
    UNSBoardStateComponent* State = Mode ? Mode->GetBoardState() : nullptr;
    if (!MatchState || MatchState->GetMatchPhase() != ENSMatchPhase::Preparation || !Unit ||
        Unit->GetUnitTeam() != ENSBoardUnitTeam::Player || Unit->GetUnitKind() != ENSBoardUnitKind::Warrior ||
        !State || !State->MoveUnit(Unit, NewRow, NewColumn)) return false;
    OutMessage = FString::Printf(TEXT("Guerreiro reposicionado para [%d,%d] | 0 Ouro"), NewRow + 1, NewColumn + 1);
    UE_LOG(LogTemp, Display, TEXT("UNIT_REPOSITION_SUCCESS: Row=%d Column=%d GoldCost=0"), NewRow, NewColumn);
    return true;
}

bool UNSCardActionComponent::TryRepositionField(ANSBoardField* Field, const int32 NewRow,
    const int32 NewColumn, FString& OutMessage)
{
    ANSMatchGameState* MatchState = GetWorld() ? GetWorld()->GetGameState<ANSMatchGameState>() : nullptr;
    ANSBoardGameMode* Mode = GetWorld() ? GetWorld()->GetAuthGameMode<ANSBoardGameMode>() : nullptr;
    UNSBoardStateComponent* State = Mode ? Mode->GetBoardState() : nullptr;
    if (!MatchState || MatchState->GetMatchPhase() != ENSMatchPhase::Preparation ||
        !Mode || Mode->IsScoutingBoard() || !Field ||
        Field->GetOwningTeam() != ENSBoardUnitTeam::Player || Field->IsOffensiveMagic() ||
        !State || !State->MoveField(Field, NewRow, NewColumn))
    {
        OutMessage = TEXT("Campo manteve a posicao original: destino invalido ou fase bloqueada");
        return false;
    }
    if (Mode->GetCombatCoordinator()) Mode->GetCombatCoordinator()->RecalculateSynergies();
    Mode->RefreshLocalPersistentBoardState();
    if (UNSVisualEffectSubsystem* Effects = GetWorld()->GetSubsystem<UNSVisualEffectSubsystem>())
    {
        FNSVisualGameplayEvent Event;
        Event.Type = ENSVisualGameplayEventType::FieldRepositioned;
        Event.EntityInstanceId = Field->GetSourceCardInstanceId();
        Event.VisualId = Field->GetVisualId();
        Event.BoardPosition = FVector2D(NewColumn, NewRow);
        Event.Value = Field->GetEffectRadius();
        Event.Context = TEXT("PreparationFreeMove");
        Effects->EmitGameplayEvent(Event);
    }
    OutMessage = FString::Printf(TEXT("Campo reposicionado para [%d,%d] | 0 Ouro"),
        NewRow + 1, NewColumn + 1);
    UE_LOG(LogTemp, Display,
        TEXT("FIELD_REPOSITION_SUCCESS: Instance=%s Row=%d Column=%d GoldCost=0 Buffs=%d"),
        *Field->GetSourceCardInstanceId().ToString(), NewRow, NewColumn,
        Field->GetPermanentBuffs().Num());
    return true;
}

bool UNSCardActionComponent::TryUpgradeBase(FString& OutMessage)
{
    ANSBoardPlayerController* Controller = Cast<ANSBoardPlayerController>(GetOwner());
    ANSBoardGameMode* Mode = GetWorld() ? GetWorld()->GetAuthGameMode<ANSBoardGameMode>() : nullptr;
    ANSBoardPlayerState* State = Controller ? Controller->GetPlayerState<ANSBoardPlayerState>() : nullptr;
    if (!Mode || !Mode->TryUpgradeBase(State)) return false;
    const UNSBaseProgressionComponent* Base = Mode->GetBaseProgression();
    OutMessage = FString::Printf(TEXT("BASE NV %d | %d soldados | atributos x%.2f"),
        Base->GetLevel(), Base->GetSoldierCount(), Base->GetSoldierStatMultiplier());
    return true;
}

bool UNSCardActionComponent::TryAssignChampion(ANSBoardUnit* Unit, FString& OutMessage)
{
    ANSMatchGameState* MatchState = GetWorld() ? GetWorld()->GetGameState<ANSMatchGameState>() : nullptr;
    ANSBoardPlayerController* Controller = Cast<ANSBoardPlayerController>(GetOwner());
    ANSBoardPlayerState* PlayerState = Controller
        ? Controller->GetPlayerState<ANSBoardPlayerState>() : nullptr;
    if (!MatchState || MatchState->GetMatchPhase() != ENSMatchPhase::Preparation ||
        !PlayerState || !Unit || Unit->GetUnitTeam() != ENSBoardUnitTeam::Player ||
        Unit->GetUnitKind() != ENSBoardUnitKind::Warrior)
    {
        OutMessage = TEXT("A Marca de Campeao exige um Guerreiro implantado na Preparacao");
        return false;
    }
    if (!PlayerState->TryConsumeChampionToken(Unit->GetSourceCardInstanceId()))
    {
        OutMessage = TEXT("A moeda de Campeao ja foi usada nesta partida");
        return false;
    }
    const UGameInstance* GameInstance = GetWorld() ? GetWorld()->GetGameInstance() : nullptr;
    const UNSCardCatalogSubsystem* Catalog = GameInstance
        ? GameInstance->GetSubsystem<UNSCardCatalogSubsystem>() : nullptr;
    const float Multiplier = Catalog && Catalog->IsCatalogValid()
        ? Catalog->GetBalance().ChampionAttackMultiplier : 1.20f;
    Unit->SetChampion(true, Multiplier);
    OutMessage = TEXT("Campeao do Campo escolhido: +20% nos ataques basicos");
    UE_LOG(LogTemp, Display, TEXT("CHAMPION_ASSIGNED_SUCCESS: Instance=%s Multiplier=%.2f"),
        *Unit->GetSourceCardInstanceId().ToString(), Multiplier);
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
    if (Unit->IsChampion())
    {
        PlayerState->ReturnChampionToken(Unit->GetSourceCardInstanceId());
        Unit->SetChampion(false);
    }
    Mode->ClearCouncilTargetForLocal(Unit->GetSourceCardInstanceId());
    Unit->ClearPermanentBuffs();
    Mode->GetBoardState()->UnregisterUnit(Unit);
    Mode->GetCombatCoordinator()->UnregisterUnit(Unit);
    PlayerState->AddGold(Value);
    Unit->Destroy();
    OutMessage = FString::Printf(TEXT("Guerreiro vendido por %d Ouro"), Value);
    UE_LOG(LogTemp, Display,
        TEXT("UNIT_SALE_SUCCESS: Card=%s Level=%d Copies=%d Refund=%d"),
        *Removed.CardId.ToString(), Removed.Level, Removed.CopiesRepresented, Value);
    return true;
}

bool UNSCardActionComponent::TrySellField(ANSBoardField* Field, FString& OutMessage)
{
    ANSMatchGameState* MatchState = GetWorld() ? GetWorld()->GetGameState<ANSMatchGameState>() : nullptr;
    ANSBoardGameMode* Mode = GetWorld() ? GetWorld()->GetAuthGameMode<ANSBoardGameMode>() : nullptr;
    ANSBoardPlayerController* Controller = Cast<ANSBoardPlayerController>(GetOwner());
    ANSBoardPlayerState* PlayerState = Controller
        ? Controller->GetPlayerState<ANSBoardPlayerState>() : nullptr;
    if (!Deck || !Mode || !PlayerState || !MatchState ||
        MatchState->GetMatchPhase() != ENSMatchPhase::Preparation || !Field ||
        Field->GetOwningTeam() != ENSBoardUnitTeam::Player)
    {
        OutMessage = TEXT("Somente Campos proprios podem ser vendidos na Preparacao");
        return false;
    }
    const int32 Value = CalculateSaleValue(Field->GetSourceCardInstanceId());
    FNSCardInstance Removed;
    if (Value <= 0 || !Deck->RemoveDeployedCardForSale(
        Field->GetSourceCardInstanceId(), Removed))
    {
        OutMessage = TEXT("Venda invalida; Campo e Ouro preservados");
        return false;
    }
    Mode->ClearCouncilTargetForLocal(Field->GetSourceCardInstanceId());
    Mode->GetBoardState()->UnregisterField(Field);
    Mode->GetCombatCoordinator()->UnregisterField(Field);
    PlayerState->AddGold(Value);
    Field->ClearPermanentBuffs();
    Field->Destroy();
    OutMessage = FString::Printf(TEXT("Campo vendido por %d Ouro"), Value);
    UE_LOG(LogTemp, Display,
        TEXT("FIELD_SALE_SUCCESS: Card=%s Level=%d Copies=%d Refund=%d"),
        *Removed.CardId.ToString(), Removed.Level, Removed.CopiesRepresented, Value);
    return true;
}
