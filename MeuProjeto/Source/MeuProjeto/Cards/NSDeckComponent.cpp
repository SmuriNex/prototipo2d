#include "Cards/NSDeckComponent.h"

#include "Cards/NSCardCatalogSubsystem.h"
#include "Core/NSBoardPlayerState.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"

namespace
{
    // Especializacoes NV3 pertenciam ao prototipo anterior. Mantemos os
    // campos serializados por compatibilidade com salvamentos, mas nenhum
    // caminho de jogo deve transportar esse estado para uma partida nova.
    void ClearRetiredSpecialization(FNSCardInstance& Card)
    {
        Card.SpecializationId = NAME_None;
        Card.bSpecializationChosen = false;
    }
}

UNSDeckComponent::UNSDeckComponent()
{
    PrimaryComponentTick.bCanEverTick = false;
    PoolRandom.Initialize(0x4E53504F);
}

UNSCardCatalogSubsystem* UNSDeckComponent::GetCatalog() const
{
    const UWorld* World = GetWorld();
    UGameInstance* GameInstance = World ? World->GetGameInstance() : nullptr;
    return GameInstance ? GameInstance->GetSubsystem<UNSCardCatalogSubsystem>() : nullptr;
}

const FNSCardDefinition* UNSDeckComponent::GetCardDefinition(const FNSCardInstance& Card) const
{
    return GetCardDefinition(Card.CardId);
}

const FNSCardDefinition* UNSDeckComponent::GetCardDefinition(const FName CardId) const
{
    const UNSCardCatalogSubsystem* Catalog = GetCatalog();
    return Catalog ? Catalog->FindCard(CardId) : nullptr;
}

void UNSDeckComponent::InitializeTestDeck()
{
    InitializeDeck(ENSDeckTheme::LandsOfPharaoh);
}

void UNSDeckComponent::InitializeDeck(const ENSDeckTheme DeckTheme)
{
    DrawPile.Reset(); Hand.Reset(); DiscardPile.Reset(); DeployedCards.Reset();
    InitialWarriorCount = 0; InitialSupportCount = 0;
    RecruitmentFocus = FNSRecruitmentFocusState();
    RecruitmentFocusRound = INDEX_NONE;
    DiscoveredWarriors.Reset();
    bForceNextDeployedMergeFailureForTest = false;
    PermanentStrategicRarityBonus = 0.0f;
    PendingNextOfferRarityBonus = 0.0f;
    bAppliedNextOfferRarityBonus = false;
    NextCardInstanceOrdinal = 0;
    // Toda nova partida comeca pela Base NV1. O GameMode sincroniza novamente
    // depois de qualquer melhoria bem-sucedida.
    BaseLevelForDraws = 1;
    SelectedDeckTheme = DeckTheme;
    if (!BuildDeckFromCatalog(DeckTheme))
    {
        SelectedDeckTheme = ENSDeckTheme::None;
        UE_LOG(LogTemp, Error, TEXT("DECK_BUILD_FAILED: Theme=%d Catalog invalid or incomplete"),
            static_cast<int32>(DeckTheme));
        return;
    }
    SanitizeUnavailableCards(false);
    DrawToHand(5);
    EnsureUsableHand();
    UE_LOG(LogTemp, Display,
        TEXT("SELECTED_FACTION_READY: Faction=%s Pool=Infinite Hand=%d Source=JSON"),
        *GetSelectedDeckName().ToString(), Hand.Num());
}

bool UNSDeckComponent::BuildDeckFromCatalog(const ENSDeckTheme DeckTheme)
{
    const UNSCardCatalogSubsystem* Catalog = GetCatalog();
    const FNSDeckDefinition* Deck = Catalog && Catalog->IsCatalogValid()
        ? Catalog->FindDeck(DeckTheme) : nullptr;
    if (!Deck) return false;
    for (const FNSDeckCardEntry& Entry : Deck->Cards)
    {
        const FNSCardDefinition* Definition = Catalog->FindCard(Entry.CardId);
        if (!Definition || Definition->Deck != DeckTheme)
        {
            return false;
        }
        switch (Definition->Type)
        {
        case ENSCardType::Warrior: ++InitialWarriorCount; break;
        case ENSCardType::Support: ++InitialSupportCount; break;
        default: break;
        }
    }
    // O loop de posicionamento usa Guerreiros; Suportes permanecem cartas de
    // efeito e não ocupam casas do tabuleiro.
    return InitialWarriorCount > 0;
}

bool UNSDeckComponent::MoveWarriorFromHandToBoard(const int32 HandIndex,
    const int32 SettledDeploymentValue, FNSCardInstance& OutCard)
{
    const FNSCardDefinition* Definition = Hand.IsValidIndex(HandIndex)
        ? GetCardDefinition(Hand[HandIndex]) : nullptr;
    if (!Definition || Definition->Type != ENSCardType::Warrior) return false;
    ClearRetiredSpecialization(Hand[HandIndex]);
    const int32 RequiredValue = NSCardDeploymentValue::Required(Definition->GoldCost,
        Hand[HandIndex].CopiesRepresented);
    Hand[HandIndex].PaidDeploymentValue = FMath::Clamp(FMath::Max(
        SettledDeploymentValue, Hand[HandIndex].PaidDeploymentValue), 0, RequiredValue);
    OutCard = Hand[HandIndex];
    DeployedCards.Add(OutCard);
    Hand.RemoveAt(HandIndex);
    return true;
}

bool UNSDeckComponent::MoveSupportFromHandToDiscard(const int32 HandIndex, FNSCardInstance& OutCard)
{
    const FNSCardDefinition* Definition = Hand.IsValidIndex(HandIndex)
        ? GetCardDefinition(Hand[HandIndex]) : nullptr;
    if (!Definition || Definition->Type != ENSCardType::Support) return false;
    OutCard = Hand[HandIndex];
    DiscardPile.Add(OutCard);
    Hand.RemoveAt(HandIndex);
    return true;
}

bool UNSDeckComponent::DiscardHandCardForSale(const int32 HandIndex,
    FNSCardInstance& OutCard)
{
    if (!Hand.IsValidIndex(HandIndex)) return false;
    OutCard = Hand[HandIndex];
    DiscardPile.Add(OutCard);
    Hand.RemoveAt(HandIndex);
    return true;
}

bool UNSDeckComponent::CanMergeHandCards(const int32 SourceIndex, const int32 TargetIndex) const
{
    if (SourceIndex == TargetIndex || !Hand.IsValidIndex(SourceIndex) || !Hand.IsValidIndex(TargetIndex))
        return false;
    const FNSCardInstance& Source = Hand[SourceIndex];
    const FNSCardInstance& Target = Hand[TargetIndex];
    return CanMergeInstances(Source, Target);
}

bool UNSDeckComponent::CanMergeInstances(const FNSCardInstance& Source,
    const FNSCardInstance& Target) const
{
    const FNSCardDefinition* Definition = GetCardDefinition(Source);
    if (!Definition || Definition->Type == ENSCardType::Support ||
        Source.CardId != Target.CardId || Source.Level != Target.Level ||
        Target.Level >= Definition->MaxLevel) return false;
    // A progressao e estritamente linear: duas copias do mesmo Guerreiro e
    // mesmo nivel fundem de NV1 ate NV4. Campos de especializacao legados nao
    // participam mais de nenhuma regra de validacao.
    return true;
}

bool UNSDeckComponent::MergeHandCards(const int32 SourceIndex, const int32 TargetIndex,
    FNSCardInstance& OutUpgradedCard)
{
    if (!CanMergeHandCards(SourceIndex, TargetIndex)) return false;
    FNSCardInstance Upgraded = Hand[TargetIndex];
    Upgraded.Level++;
    Upgraded.CopiesRepresented += Hand[SourceIndex].CopiesRepresented;
    Upgraded.PaidDeploymentValue += Hand[SourceIndex].PaidDeploymentValue;
    ClearRetiredSpecialization(Upgraded);
    const int32 AdjustedTarget = SourceIndex < TargetIndex ? TargetIndex - 1 : TargetIndex;
    Hand.RemoveAt(SourceIndex);
    Hand[AdjustedTarget] = Upgraded;
    OutUpgradedCard = Upgraded;
    const FNSCardDefinition* Definition = GetCardDefinition(Upgraded);
    UE_LOG(LogTemp, Display, TEXT("CARD_HAND_EVOLUTION_SUCCESS: Card=%s Level=%d Copies=%d"),
        Definition ? *Definition->DisplayName : *Upgraded.CardId.ToString(),
        Upgraded.Level, Upgraded.CopiesRepresented);
    return true;
}

const FNSCardInstance* UNSDeckComponent::FindDeployedCard(const FGuid& InstanceId) const
{
    return DeployedCards.FindByPredicate([&InstanceId](const FNSCardInstance& Card)
    {
        return Card.InstanceId == InstanceId;
    });
}

bool UNSDeckComponent::SetDeployedPermanentBuffs(const FGuid& InstanceId,
    const TArray<FNSBuffInstance>& Buffs)
{
    FNSCardInstance* Card = DeployedCards.FindByPredicate([&InstanceId](FNSCardInstance& Entry)
    {
        return Entry.InstanceId == InstanceId;
    });
    if (!Card) return false;
    Card->PermanentBuffs = Buffs;
    return true;
}

bool UNSDeckComponent::CanMergeHandCardWithDeployed(const int32 SourceIndex,
    const FGuid& TargetInstanceId) const
{
    if (!Hand.IsValidIndex(SourceIndex)) return false;
    const FNSCardInstance* Target = FindDeployedCard(TargetInstanceId);
    const FNSCardInstance& Source = Hand[SourceIndex];
    return Target && CanMergeInstances(Source, *Target);
}

bool UNSDeckComponent::MergeHandCardIntoDeployed(const int32 SourceIndex,
    const FGuid& TargetInstanceId, const int32 SettledDeploymentValue,
    FNSCardInstance& OutUpgradedCard)
{
    if (!CanMergeHandCardWithDeployed(SourceIndex, TargetInstanceId)) return false;
    if (bForceNextDeployedMergeFailureForTest)
    {
        bForceNextDeployedMergeFailureForTest = false;
        return false;
    }
    FNSCardInstance* Target = DeployedCards.FindByPredicate([&TargetInstanceId](FNSCardInstance& Card)
    {
        return Card.InstanceId == TargetInstanceId;
    });
    if (!Target) return false;
    Target->Level++;
    Target->CopiesRepresented += Hand[SourceIndex].CopiesRepresented;
    Target->PaidDeploymentValue += Hand[SourceIndex].PaidDeploymentValue;
    if (const FNSCardDefinition* Definition = GetCardDefinition(*Target))
    {
        const int32 RequiredValue = NSCardDeploymentValue::Required(
            Definition->GoldCost, Target->CopiesRepresented);
        Target->PaidDeploymentValue = FMath::Clamp(FMath::Max(
            SettledDeploymentValue, Target->PaidDeploymentValue), 0, RequiredValue);
    }
    ClearRetiredSpecialization(*Target);
    OutUpgradedCard = *Target;
    Hand.RemoveAt(SourceIndex);
    const FNSCardDefinition* Definition = GetCardDefinition(*Target);
    UE_LOG(LogTemp, Display, TEXT("CARD_DEPLOYED_WARRIOR_EVOLUTION_SUCCESS: Card=%s Level=%d Copies=%d"),
        Definition ? *Definition->DisplayName : *Target->CardId.ToString(),
        Target->Level, Target->CopiesRepresented);
    return true;
}

bool UNSDeckComponent::CanMergeDeployedCards(const FGuid& SourceInstanceId,
    const FGuid& TargetInstanceId) const
{
    if (!SourceInstanceId.IsValid() || SourceInstanceId == TargetInstanceId) return false;
    const FNSCardInstance* Source = FindDeployedCard(SourceInstanceId);
    const FNSCardInstance* Target = FindDeployedCard(TargetInstanceId);
    return Source && Target && CanMergeInstances(*Source, *Target);
}

bool UNSDeckComponent::MergeDeployedCards(const FGuid& SourceInstanceId,
    const FGuid& TargetInstanceId, const int32 SettledDeploymentValue,
    FNSCardInstance& OutUpgradedCard)
{
    if (!CanMergeDeployedCards(SourceInstanceId, TargetInstanceId)) return false;
    const int32 SourceIndex = DeployedCards.IndexOfByPredicate(
        [&SourceInstanceId](const FNSCardInstance& Card)
        { return Card.InstanceId == SourceInstanceId; });
    int32 TargetIndex = DeployedCards.IndexOfByPredicate(
        [&TargetInstanceId](const FNSCardInstance& Card)
        { return Card.InstanceId == TargetInstanceId; });
    if (!DeployedCards.IsValidIndex(SourceIndex) || !DeployedCards.IsValidIndex(TargetIndex))
        return false;

    FNSCardInstance Upgraded = DeployedCards[TargetIndex];
    Upgraded.Level++;
    Upgraded.CopiesRepresented += DeployedCards[SourceIndex].CopiesRepresented;
    Upgraded.PaidDeploymentValue += DeployedCards[SourceIndex].PaidDeploymentValue;
    if (const FNSCardDefinition* Definition = GetCardDefinition(Upgraded))
    {
        const int32 RequiredValue = NSCardDeploymentValue::Required(
            Definition->GoldCost, Upgraded.CopiesRepresented);
        Upgraded.PaidDeploymentValue = FMath::Clamp(FMath::Max(
            SettledDeploymentValue, Upgraded.PaidDeploymentValue), 0, RequiredValue);
    }
    ClearRetiredSpecialization(Upgraded);
    DeployedCards.RemoveAt(SourceIndex);
    if (SourceIndex < TargetIndex) --TargetIndex;
    DeployedCards[TargetIndex] = Upgraded;
    OutUpgradedCard = Upgraded;
    UE_LOG(LogTemp, Display,
        TEXT("CARD_FIELD_EVOLUTION_SUCCESS: Card=%s Level=%d Copies=%d Paid=%d"),
        *Upgraded.CardId.ToString(), Upgraded.Level, Upgraded.CopiesRepresented,
        Upgraded.PaidDeploymentValue);
    return true;
}

bool UNSDeckComponent::IsValidSpecialization(const FNSCardInstance& Card,
    const FName SpecializationId) const
{
    // API mantida somente para compatibilidade binaria com o prototipo.
    // Especializacoes NV3 foram aposentadas: a evolucao continua linear.
    static_cast<void>(Card);
    static_cast<void>(SpecializationId);
    return false;
}

bool UNSDeckComponent::ChooseHandSpecialization(const int32 HandIndex,
    const FName SpecializationId, FNSCardInstance& OutCard)
{
    OutCard = FNSCardInstance();
    UE_LOG(LogTemp, Verbose,
        TEXT("SPECIALIZATION_RETIRED: HandIndex=%d Requested=%s"),
        HandIndex, *SpecializationId.ToString());
    return false;
}

bool UNSDeckComponent::ChooseDeployedSpecialization(const FGuid& InstanceId,
    const FName SpecializationId, FNSCardInstance& OutCard)
{
    OutCard = FNSCardInstance();
    UE_LOG(LogTemp, Verbose,
        TEXT("SPECIALIZATION_RETIRED: Instance=%s Requested=%s"),
        *InstanceId.ToString(EGuidFormats::Digits), *SpecializationId.ToString());
    return false;
}

bool UNSDeckComponent::RemoveDeployedCardForSale(const FGuid& InstanceId,
    FNSCardInstance& OutRemovedCard)
{
    const int32 Index = DeployedCards.IndexOfByPredicate([&InstanceId](const FNSCardInstance& Card)
    { return Card.InstanceId == InstanceId; });
    if (!DeployedCards.IsValidIndex(Index)) return false;
    OutRemovedCard = DeployedCards[Index];
    DeployedCards.RemoveAt(Index);
    return true;
}

void UNSDeckComponent::RestoreDeployedCardAfterFailedSale(const FNSCardInstance& Card)
{
    if (Card.InstanceId.IsValid() && !FindDeployedCard(Card.InstanceId))
        DeployedCards.Add(Card);
}

void UNSDeckComponent::DrawToHand(const int32 TargetHandSize)
{
    SanitizeUnavailableCards(false);
    const int32 Target = FMath::Clamp(TargetHandSize, 0, 5);
    const int32 PreviousHandSize = Hand.Num();
    bAppliedNextOfferRarityBonus = false;
    while (Hand.Num() < Target)
    {
        FNSCardInstance Drawn;
        if (!DrawFactionCardForTest(Drawn)) break;
        Hand.Add(MoveTemp(Drawn));
    }
    if (Hand.Num() > PreviousHandSize && PendingNextOfferRarityBonus > 0.0f)
    {
        PendingNextOfferRarityBonus = 0.0f;
        bAppliedNextOfferRarityBonus = true;
    }
    EnsureUsableHand();
}

void UNSDeckComponent::SetPoolRandomSeedForTest(const int32 Seed)
{
    CardInstanceSeed = FMath::Max(1, Seed);
    NextCardInstanceOrdinal = 0;
    PoolRandom.Initialize(CardInstanceSeed);
}

void UNSDeckComponent::ConfigureStrategicRarityBonuses(const float PermanentBonus,
    const float NextOfferBonus)
{
    PermanentStrategicRarityBonus = FMath::Clamp(PermanentBonus, 0.0f, 1.0f);
    PendingNextOfferRarityBonus = FMath::Clamp(NextOfferBonus, 0.0f, 1.0f);
}

bool UNSDeckComponent::ConsumeAppliedNextOfferRarityBonus()
{
    const bool bWasApplied = bAppliedNextOfferRarityBonus;
    bAppliedNextOfferRarityBonus = false;
    return bWasApplied;
}

int32 UNSDeckComponent::GetDeployedGoldCost() const
{
    int32 Total = 0;
    for (const FNSCardInstance& Card : DeployedCards)
        if (const FNSCardDefinition* Definition = GetCardDefinition(Card))
            Total += NSCardDeploymentValue::Required(Definition->GoldCost,
                Card.CopiesRepresented);
    return Total;
}

bool UNSDeckComponent::IsTestDeckValid() const { return IsSelectedDeckValid(); }

bool UNSDeckComponent::IsSelectedDeckValid() const
{
    if (SelectedDeckTheme == ENSDeckTheme::None || Hand.Num() > 5) return false;
    bool bMetadataValid = true;
    auto Validate = [this, &bMetadataValid](const TArray<FNSCardInstance>& Cards)
    {
        for (const FNSCardInstance& Card : Cards)
        {
            const FNSCardDefinition* Definition = GetCardDefinition(Card);
            bMetadataValid &= Card.InstanceId.IsValid() && Definition &&
                Definition->Deck == SelectedDeckTheme && Card.CopiesRepresented > 0 &&
                Card.CopiesRepresented ==
                    NSCardDeploymentValue::EquivalentCopiesForLevel(Card.Level) &&
                Card.PaidDeploymentValue >= 0 && Card.PaidDeploymentValue <=
                    NSCardDeploymentValue::Required(Definition->GoldCost,
                        Card.CopiesRepresented);
        }
    };
    Validate(Hand); Validate(DiscardPile); Validate(DeployedCards);
    const FNSDeckDefinition* Deck = GetCatalog() ? GetCatalog()->FindDeck(SelectedDeckTheme) : nullptr;
    return bMetadataValid && Deck && Deck->Cards.Num() > 0;
}

FText UNSDeckComponent::GetSelectedDeckName() const
{
    const FNSDeckDefinition* Deck = GetCatalog() ? GetCatalog()->FindDeck(SelectedDeckTheme) : nullptr;
    return Deck ? FText::FromString(Deck->DisplayName) : FText::FromString(TEXT("Nenhuma faccao"));
}

FText UNSDeckComponent::GetSelectedBaseName() const
{
    const FNSDeckDefinition* Deck = GetCatalog() ? GetCatalog()->FindDeck(SelectedDeckTheme) : nullptr;
    return Deck ? FText::FromString(Deck->BaseName) : FText::GetEmpty();
}

FName UNSDeckComponent::GetSelectedBaseVisualId() const
{
    const FNSDeckDefinition* Deck = GetCatalog() ? GetCatalog()->FindDeck(SelectedDeckTheme) : nullptr;
    return Deck ? Deck->BaseVisualId : NAME_None;
}

float UNSDeckComponent::GetRarityWeight(const ENSCardRarity Rarity) const
{
    const UNSCardCatalogSubsystem* Catalog = GetCatalog();
    if (!Catalog) return 0.0f;
    const FNSGameplayBalance& Balance = Catalog->GetBalance();
    if (const FNSBaseLevelDefinition* BaseLevel = Balance.BaseLevels.FindByPredicate(
        [this](const FNSBaseLevelDefinition& Entry)
        { return Entry.Level == BaseLevelForDraws; }))
    {
        return ApplyStrategicRarityBonus(Rarity, BaseLevel->GetRarityWeight(Rarity));
    }
    switch (Rarity)
    {
    case ENSCardRarity::Common:
        return ApplyStrategicRarityBonus(Rarity, Balance.CommonRarityWeight);
    case ENSCardRarity::Uncommon:
        return ApplyStrategicRarityBonus(Rarity, Balance.UncommonRarityWeight);
    case ENSCardRarity::Rare:
        return ApplyStrategicRarityBonus(Rarity, Balance.RareRarityWeight);
    case ENSCardRarity::Epic:
        return ApplyStrategicRarityBonus(Rarity, Balance.EpicRarityWeight);
    default: return 0.0f;
    }
}

float UNSDeckComponent::GetV2RarityWeight(const ENSCardRarity Rarity) const
{
    const UNSCardCatalogSubsystem* Catalog = GetCatalog();
    if (!Catalog || !NSIsOfficialV2Rarity(Rarity)) return 0.0f;
    if (const FNSRarityDistributionV2* Distribution =
        Catalog->GetBalance().FindV2RarityDistribution(BaseLevelForDraws))
    {
        return ApplyStrategicRarityBonus(Rarity, Distribution->GetWeight(Rarity));
    }
    const float BaseWeight = Rarity == ENSCardRarity::Common ? 55.0f
        : Rarity == ENSCardRarity::Uncommon ? 28.0f : 17.0f;
    return ApplyStrategicRarityBonus(Rarity, BaseWeight);
}

float UNSDeckComponent::ApplyStrategicRarityBonus(const ENSCardRarity Rarity,
    const float BaseWeight) const
{
    const float Bonus = FMath::Clamp(PermanentStrategicRarityBonus +
        PendingNextOfferRarityBonus, 0.0f, 1.0f);
    float Multiplier = 1.0f;
    switch (Rarity)
    {
    case ENSCardRarity::Common: Multiplier = 1.0f - 0.75f * Bonus; break;
    case ENSCardRarity::Uncommon: Multiplier = 1.0f + 0.50f * Bonus; break;
    case ENSCardRarity::Rare: Multiplier = 1.0f + Bonus; break;
    case ENSCardRarity::Epic: Multiplier = 1.0f + 1.25f * Bonus; break;
    default: break;
    }
    return FMath::Max(0.0f, BaseWeight * Multiplier);
}

FGuid UNSDeckComponent::MakeNextCardInstanceId()
{
    const uint32 Ordinal = ++NextCardInstanceOrdinal;
    const uint32 Seed = static_cast<uint32>(CardInstanceSeed);
    return FGuid(
        HashCombineFast(Seed, 0x43415244u),
        HashCombineFast(Ordinal, Seed ^ 0x4E455850u),
        HashCombineFast(Seed ^ 0x4445434Bu, Ordinal * 2654435761u),
        Ordinal == 0 ? 1u : Ordinal);
}

void UNSDeckComponent::SetBaseLevelForDraws(const int32 NewBaseLevel)
{
    const UNSCardCatalogSubsystem* Catalog = GetCatalog();
    int32 MaxLevel = 1;
    if (Catalog)
    {
        for (const FNSBaseLevelDefinition& Entry : Catalog->GetBalance().BaseLevels)
            MaxLevel = FMath::Max(MaxLevel, Entry.Level);
    }
    BaseLevelForDraws = FMath::Clamp(NewBaseLevel, 1, MaxLevel);
    UE_LOG(LogTemp, Display,
        TEXT("BASE_RECRUITMENT_PROFILE_UPDATED: BaseLevel=%d"), BaseLevelForDraws);
}

const FNSCardDefinition* UNSDeckComponent::ChooseWeightedCard(const bool bRequireBoardPlayable)
{
    const UNSCardCatalogSubsystem* Catalog = GetCatalog();
    if (!Catalog || SelectedDeckTheme == ENSDeckTheme::None) return nullptr;
    TArray<const FNSCardDefinition*> Cards;
    Catalog->GetCardsForDeck(SelectedDeckTheme, Cards, true);
    Cards.RemoveAll([bRequireBoardPlayable](const FNSCardDefinition* Card)
    {
        return !Card || Card->DrawWeight <= 0.0f || Card->Type == ENSCardType::Support;
    });
    if (Cards.IsEmpty()) return nullptr;

    // Durante a migracao, o primeiro guerreiro V2 ativa o recrutamento V2 para
    // o manifesto inteiro: raridade e decidida antes de tipo, foco e duplicata.
    // Decks integralmente V1 continuam no algoritmo original abaixo.
    if (Cards.ContainsByPredicate([](const FNSCardDefinition* Card)
        { return Card && Card->CombatDesignVersion == ENSCombatDesignVersion::ModularV2; }))
    {
        Cards.RemoveAll([](const FNSCardDefinition* Card)
        {
            return !Card || !NSIsOfficialV2Rarity(Card->Rarity);
        });
        return ChooseWeightedCardV2(MoveTemp(Cards));
    }

    if (RecruitmentFocus.bDuplicateProtectionReady)
    {
        if (const FNSCardDefinition* Protected = ChooseOwnedDuplicate(Cards))
        {
            RecruitmentFocus.bDuplicateProtectionReady = false;
            RecruitmentFocus.PurchasesWithoutOwnedDuplicate = 0;
            UE_LOG(LogTemp, Display,
                TEXT("RECRUITMENT_DUPLICATE_PROTECTION: Card=%s"),
                *Protected->CardId.ToString());
            return Protected;
        }
    }

    const ENSCardType SelectedType = ChooseActiveCardType(Cards);
    Cards.RemoveAll([SelectedType](const FNSCardDefinition* Card)
    {
        return !Card || Card->Type != SelectedType;
    });

    TArray<ENSCardRarity> AvailableRarities;
    for (const FNSCardDefinition* Card : Cards) AvailableRarities.AddUnique(Card->Rarity);
    float TotalRarityWeight = 0.0f;
    for (const ENSCardRarity Rarity : AvailableRarities) TotalRarityWeight += GetRarityWeight(Rarity);
    float Roll = PoolRandom.FRandRange(0.0f, TotalRarityWeight);
    ENSCardRarity SelectedRarity = AvailableRarities.Last();
    for (const ENSCardRarity Rarity : AvailableRarities)
    {
        Roll -= GetRarityWeight(Rarity);
        if (Roll <= 0.0f) { SelectedRarity = Rarity; break; }
    }

    float TotalCardWeight = 0.0f;
    for (const FNSCardDefinition* Card : Cards)
        if (Card->Rarity == SelectedRarity) TotalCardWeight += GetEffectiveCardWeight(*Card);
    Roll = PoolRandom.FRandRange(0.0f, TotalCardWeight);
    for (const FNSCardDefinition* Card : Cards)
    {
        if (Card->Rarity != SelectedRarity) continue;
        Roll -= GetEffectiveCardWeight(*Card);
        if (Roll <= 0.0f) return Card;
    }
    return Cards.Last();
}

const FNSCardDefinition* UNSDeckComponent::ChooseWeightedCardV2(
    TArray<const FNSCardDefinition*> Cards)
{
    if (Cards.IsEmpty()) return nullptr;
    TArray<ENSCardRarity> AvailableRarities;
    for (const FNSCardDefinition* Card : Cards)
        if (Card && NSIsOfficialV2Rarity(Card->Rarity)) AvailableRarities.AddUnique(Card->Rarity);
    if (AvailableRarities.IsEmpty()) return nullptr;

    float TotalRarityWeight = 0.0f;
    for (const ENSCardRarity Rarity : AvailableRarities)
        TotalRarityWeight += GetV2RarityWeight(Rarity);
    float Roll = PoolRandom.FRandRange(0.0f, FMath::Max(KINDA_SMALL_NUMBER, TotalRarityWeight));
    ENSCardRarity SelectedRarity = AvailableRarities.Last();
    for (const ENSCardRarity Rarity : AvailableRarities)
    {
        Roll -= GetV2RarityWeight(Rarity);
        if (Roll <= 0.0f) { SelectedRarity = Rarity; break; }
    }
    Cards.RemoveAll([SelectedRarity](const FNSCardDefinition* Card)
        { return !Card || Card->Rarity != SelectedRarity; });
    if (Cards.IsEmpty()) return nullptr;

    if (RecruitmentFocus.bDuplicateProtectionReady)
    {
        if (const FNSCardDefinition* Protected = ChooseOwnedDuplicate(Cards))
        {
            RecruitmentFocus.bDuplicateProtectionReady = false;
            RecruitmentFocus.PurchasesWithoutOwnedDuplicate = 0;
            return Protected;
        }
    }
    const ENSCardType SelectedType = ChooseActiveCardType(Cards);
    Cards.RemoveAll([SelectedType](const FNSCardDefinition* Card)
        { return !Card || Card->Type != SelectedType; });
    if (Cards.IsEmpty()) return nullptr;

    float TotalCardWeight = 0.0f;
    for (const FNSCardDefinition* Card : Cards)
        TotalCardWeight += GetEffectiveCardWeight(*Card);
    Roll = PoolRandom.FRandRange(0.0f, FMath::Max(KINDA_SMALL_NUMBER, TotalCardWeight));
    for (const FNSCardDefinition* Card : Cards)
    {
        Roll -= GetEffectiveCardWeight(*Card);
        if (Roll <= 0.0f) return Card;
    }
    return Cards.Last();
}

float UNSDeckComponent::GetEffectiveCardWeight(const FNSCardDefinition& Card) const
{
    const UNSCardCatalogSubsystem* Catalog = GetCatalog();
    const float Multiplier = Catalog && Card.Type == ENSCardType::Warrior &&
        Card.CardId == RecruitmentFocus.FocusCardId
        ? Catalog->GetBalance().RecruitmentFocusWeightMultiplier : 1.0f;
    return Card.DrawWeight * Multiplier;
}

float UNSDeckComponent::GetEffectiveDrawWeightForTest(const FName CardId) const
{
    const FNSCardDefinition* Card = GetCardDefinition(CardId);
    return Card ? GetEffectiveCardWeight(*Card) : 0.0f;
}

bool UNSDeckComponent::IsWarriorOwned(const FName CardId) const
{
    const auto Matches = [this, CardId](const FNSCardInstance& Card)
    {
        const FNSCardDefinition* Definition = GetCardDefinition(Card);
        return Card.CardId == CardId && Definition && Definition->Type == ENSCardType::Warrior;
    };
    return Hand.ContainsByPredicate(Matches) || DeployedCards.ContainsByPredicate(Matches);
}

const FNSCardDefinition* UNSDeckComponent::ChooseOwnedDuplicate(
    const TArray<const FNSCardDefinition*>& Cards)
{
    TArray<const FNSCardDefinition*> Candidates;
    for (const FNSCardDefinition* Card : Cards)
        if (Card && Card->Type == ENSCardType::Warrior && IsWarriorOwned(Card->CardId))
            Candidates.Add(Card);
    if (Candidates.IsEmpty()) return nullptr;
    float Total = 0.0f;
    for (const FNSCardDefinition* Card : Candidates) Total += GetEffectiveCardWeight(*Card);
    float Roll = PoolRandom.FRandRange(0.0f, Total);
    for (const FNSCardDefinition* Card : Candidates)
    {
        Roll -= GetEffectiveCardWeight(*Card);
        if (Roll <= 0.0f) return Card;
    }
    return Candidates.Last();
}

void UNSDeckComponent::RecordRecruitmentResult(const FNSCardDefinition& Card,
    const bool bWasOwnedBeforeDraw)
{
    if (Card.Type != ENSCardType::Warrior) return;
    DiscoveredWarriors.Add(Card.CardId);
    if (bWasOwnedBeforeDraw)
    {
        RecruitmentFocus.PurchasesWithoutOwnedDuplicate = 0;
        RecruitmentFocus.bDuplicateProtectionReady = false;
        return;
    }
    ++RecruitmentFocus.PurchasesWithoutOwnedDuplicate;
    const UNSCardCatalogSubsystem* Catalog = GetCatalog();
    const int32 Threshold = Catalog ? Catalog->GetBalance().DuplicateProtectionThreshold : 6;
    RecruitmentFocus.bDuplicateProtectionReady =
        RecruitmentFocus.PurchasesWithoutOwnedDuplicate >= Threshold;
}

bool UNSDeckComponent::SetRecruitmentFocus(const FName CardId,
    ANSBoardPlayerState* PlayerState, const int32 Round, FString& OutMessage)
{
    const FNSCardDefinition* Card = GetCardDefinition(CardId);
    if (!Card || Card->Type != ENSCardType::Warrior ||
        Card->Deck != SelectedDeckTheme || !DiscoveredWarriors.Contains(CardId))
    {
        OutMessage = TEXT("O foco precisa ser um guerreiro ja descoberto desta faccao.");
        return false;
    }
    if (RecruitmentFocus.FocusCardId == CardId)
    {
        OutMessage = TEXT("Este guerreiro ja e o foco atual.");
        return true;
    }
    if (RecruitmentFocusRound != Round)
    {
        RecruitmentFocusRound = Round;
        RecruitmentFocus.ChangesThisRound = 0;
    }
    const UNSCardCatalogSubsystem* Catalog = GetCatalog();
    const FNSGameplayBalance* Balance = Catalog ? &Catalog->GetBalance() : nullptr;
    const int32 FreeChanges = Balance ? Balance->RecruitmentFocusFreeChangesPerRound : 1;
    const int32 Cost = RecruitmentFocus.ChangesThisRound >= FreeChanges
        ? (Balance ? Balance->RecruitmentFocusExtraChangeCost : 1) : 0;
    if (Cost > 0 && (!PlayerState || !PlayerState->TrySpendGold(Cost)))
    {
        OutMessage = TEXT("Ouro insuficiente para trocar o foco novamente nesta rodada.");
        return false;
    }
    RecruitmentFocus.FocusCardId = CardId;
    ++RecruitmentFocus.ChangesThisRound;
    OutMessage = Cost > 0
        ? FString::Printf(TEXT("Foco alterado por %d ouro."), Cost)
        : TEXT("Foco de recrutamento definido gratuitamente.");
    UE_LOG(LogTemp, Display, TEXT("RECRUITMENT_FOCUS_CHANGED: Card=%s Round=%d Cost=%d"),
        *CardId.ToString(), Round, Cost);
    return true;
}

void UNSDeckComponent::RestoreRecruitmentFocusState(
    const FNSRecruitmentFocusState& State, const int32 Round)
{
    RecruitmentFocus = State;
    RecruitmentFocusRound = Round;
    if (!State.FocusCardId.IsNone()) DiscoveredWarriors.Add(State.FocusCardId);
}

ENSCardType UNSDeckComponent::ChooseActiveCardType(
    const TArray<const FNSCardDefinition*>& Cards)
{
    bool bHasWarrior = false;
    for (const FNSCardDefinition* Card : Cards)
    {
        bHasWarrior |= Card && Card->Type == ENSCardType::Warrior;
    }
    return ENSCardType::Warrior;
}

bool UNSDeckComponent::DrawFactionCardForTest(FNSCardInstance& OutCard)
{
    const FNSCardDefinition* Definition = ChooseWeightedCard(false);
    if (!Definition) return false;
    const bool bWasOwnedBeforeDraw = IsWarriorOwned(Definition->CardId);
    OutCard.InstanceId = MakeNextCardInstanceId();
    OutCard.CardId = Definition->CardId;
    OutCard.Level = 1;
    OutCard.CopiesRepresented = 1;
    RecordRecruitmentResult(*Definition, bWasOwnedBeforeDraw);
    return true;
}

bool UNSDeckComponent::AddGrantedWarriorToHand(const FName CardId)
{
    const UNSCardCatalogSubsystem* Catalog = GetCatalog();
    const FNSCardDefinition* Definition = Catalog ? Catalog->FindCard(CardId) : nullptr;
    if (!Catalog || !Definition || Hand.Num() >= 5 ||
        Definition->Deck != SelectedDeckTheme ||
        Definition->Type != ENSCardType::Warrior ||
        !Catalog->IsCardActive(CardId))
    {
        return false;
    }

    FNSCardInstance Card;
    Card.InstanceId = MakeNextCardInstanceId();
    Card.CardId = CardId;
    Card.Level = 1;
    Card.CopiesRepresented = 1;
    Hand.Add(Card);
    DiscoveredWarriors.Add(CardId);
    UE_LOG(LogTemp, Display,
        TEXT("STRATEGIC_WARRIOR_GRANTED_TO_HAND: Card=%s Hand=%d"),
        *CardId.ToString(), Hand.Num());
    return true;
}

bool UNSDeckComponent::DiscardHandForOfferRefresh()
{
    const UNSCardCatalogSubsystem* Catalog = GetCatalog();
    if (!Catalog || !Catalog->IsCatalogValid() ||
        SelectedDeckTheme == ENSDeckTheme::None)
    {
        return false;
    }

    const int32 Discarded = Hand.Num();
    DiscardPile.Append(Hand);
    Hand.Reset();
    UE_LOG(LogTemp, Display,
        TEXT("CARD_OFFER_DISCARDED_FOR_REFRESH: Cards=%d Discard=%d"),
        Discarded, DiscardPile.Num());
    return true;
}

bool UNSDeckComponent::AddCardToHandForTest(const FName CardId)
{
    const FNSCardDefinition* Definition = GetCardDefinition(CardId);
    if (!Definition || Definition->Deck != SelectedDeckTheme || Hand.Num() >= 32) return false;
    FNSCardInstance Card;
    Card.InstanceId = MakeNextCardInstanceId(); Card.CardId = CardId;
    Card.Level = 1; Card.CopiesRepresented = 1;
    Hand.Add(Card);
    if (Definition->Type == ENSCardType::Warrior) DiscoveredWarriors.Add(CardId);
    return true;
}

int32 UNSDeckComponent::SanitizeUnavailableCards(const bool bRefillToPreviousSize)
{
    const int32 PreviousSize = Hand.Num();
    int32 Removed = 0;
    const UNSCardCatalogSubsystem* Catalog = GetCatalog();
    for (int32 Index = Hand.Num() - 1; Index >= 0; --Index)
    {
        const FNSCardDefinition* Definition = GetCardDefinition(Hand[Index]);
        if (!Definition || !Catalog || !Catalog->IsCardActive(Hand[Index].CardId))
        {
            UE_LOG(LogTemp, Warning,
                TEXT("UNAVAILABLE_CARD_REMOVED_FROM_HAND: CardId=%s GoldGranted=0"),
                *Hand[Index].CardId.ToString());
            Hand.RemoveAt(Index);
            ++Removed;
        }
    }
    if (bRefillToPreviousSize && Removed > 0)
        DrawToHand(FMath::Min(PreviousSize, 5));
    return Removed;
}

void UNSDeckComponent::EnsureUsableHand()
{
    if (Hand.IsEmpty()) return;
    const bool bHasBoardPlayable = Hand.ContainsByPredicate([this](const FNSCardInstance& Card)
    {
        const FNSCardDefinition* Definition = GetCardDefinition(Card);
        const UNSCardCatalogSubsystem* Catalog = GetCatalog();
        return Definition && Catalog && Catalog->IsCardActive(Card.CardId) &&
            Definition->Type != ENSCardType::Support;
    });
    if (bHasBoardPlayable) return;
    if (const FNSCardDefinition* Definition = ChooseWeightedCard(true))
    {
        FNSCardInstance Replacement;
        Replacement.InstanceId = MakeNextCardInstanceId();
        Replacement.CardId = Definition->CardId;
        Replacement.Level = 1;
        Replacement.CopiesRepresented = 1;
        Hand.Last() = MoveTemp(Replacement);
        UE_LOG(LogTemp, Display, TEXT("FACTION_POOL_HAND_PROTECTION_APPLIED"));
    }
}

bool UNSDeckComponent::RunAutomatedEvolutionRulesTest()
{
    const TArray<FNSCardInstance> SavedHand = Hand;
    auto FindTemplate = [this](const ENSCardType Type, FNSCardInstance& Out) -> bool
    {
        TArray<const FNSCardDefinition*> Cards;
        if (const UNSCardCatalogSubsystem* Catalog = GetCatalog())
            Catalog->GetCardsForDeck(SelectedDeckTheme, Cards);
        const FNSCardDefinition* Definition = nullptr;
        for (const FNSCardDefinition* Candidate : Cards)
            if (Candidate && Candidate->Type == Type) { Definition = Candidate; break; }
        if (!Definition) return false;
        Out.InstanceId = FGuid::NewGuid(); Out.CardId = Definition->CardId;
        Out.Level = 1; Out.CopiesRepresented = 1;
        return true;
    };
    FNSCardInstance WarriorCopy, SupportCopy;
    if (!FindTemplate(ENSCardType::Warrior, WarriorCopy)) return false;
    const bool bHasSupportTemplate = FindTemplate(ENSCardType::Support, SupportCopy);
    auto BuildCopies = [this](const FNSCardInstance& Template, int32 Count)
    {
        Hand.Reset();
        for (int32 Index = 0; Index < Count; ++Index)
        {
            FNSCardInstance Copy = Template; Copy.InstanceId = FGuid::NewGuid();
            Copy.Level = 1; Copy.CopiesRepresented = 1; Hand.Add(Copy);
        }
    };
    auto MergeLevel = [this](int32 Level)
    {
        while (true)
        {
            int32 A = INDEX_NONE, B = INDEX_NONE;
            for (int32 Index = 0; Index < Hand.Num(); ++Index) if (Hand[Index].Level == Level)
            { if (A == INDEX_NONE) A = Index; else { B = Index; break; } }
            if (B == INDEX_NONE) return true;
            FNSCardInstance Result; if (!MergeHandCards(A, B, Result)) return false;
        }
    };
    BuildCopies(WarriorCopy, 8);
    bool bWarrior = MergeLevel(1) && MergeLevel(2);
    bWarrior &= MergeLevel(3);
    bWarrior &= Hand.Num() == 1 && Hand[0].Level == 4 &&
        Hand[0].CopiesRepresented == 8;
    bool bSupport = true;
    if (bHasSupportTemplate)
    {
        BuildCopies(SupportCopy, 2);
        bSupport = !CanMergeHandCards(0, 1);
    }
    Hand = SavedHand;
    const bool bSuccess = bWarrior && bSupport;
    if (bSuccess)
    {
        UE_LOG(LogTemp, Display,
            TEXT("CARD_EVOLUTION_LIMITS_SUCCESS: LinearWarriorNV4=true Copies=8 SupportNoEvolution=true SupportPoolPresent=%s"),
            bHasSupportTemplate ? TEXT("true") : TEXT("false"));
    }
    else
    {
        UE_LOG(LogTemp, Error, TEXT("CARD_EVOLUTION_LIMITS_FAILED"));
    }
    return bSuccess;
}
