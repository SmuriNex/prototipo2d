#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Cards/NSCardTypes.h"
#include "Strategy/NSWarSystemsTypes.h"
#include "NSDeckComponent.generated.h"

class UNSCardCatalogSubsystem;
class ANSBoardPlayerState;

UCLASS(ClassGroup = (Cards), meta = (BlueprintSpawnableComponent))
class MEUPROJETO_API UNSDeckComponent : public UActorComponent
{
    GENERATED_BODY()

public:
    UNSDeckComponent();

    void InitializeTestDeck();
    void InitializeDeck(ENSDeckTheme DeckTheme);
    void DrawToHand(int32 TargetHandSize = 5);
    bool MoveWarriorFromHandToBoard(int32 HandIndex, int32 SettledDeploymentValue,
        FNSCardInstance& OutCard);
    bool MoveSupportFromHandToDiscard(int32 HandIndex, FNSCardInstance& OutCard);
    // Descarte voluntario da mao. A carta vai para o descarte e nunca concede Ouro.
    bool DiscardHandCardForSale(int32 HandIndex, FNSCardInstance& OutCard);
    bool CanMergeHandCards(int32 SourceIndex, int32 TargetIndex) const;
    bool MergeHandCards(int32 SourceIndex, int32 TargetIndex, FNSCardInstance& OutUpgradedCard);
    bool CanMergeHandCardWithDeployed(int32 SourceIndex, const FGuid& TargetInstanceId) const;
    bool MergeHandCardIntoDeployed(int32 SourceIndex, const FGuid& TargetInstanceId,
        int32 SettledDeploymentValue, FNSCardInstance& OutUpgradedCard);
    bool CanMergeDeployedCards(const FGuid& SourceInstanceId,
        const FGuid& TargetInstanceId) const;
    bool MergeDeployedCards(const FGuid& SourceInstanceId,
        const FGuid& TargetInstanceId, int32 SettledDeploymentValue,
        FNSCardInstance& OutUpgradedCard);
    void ForceNextDeployedMergeFailureForTest() { bForceNextDeployedMergeFailureForTest = true; }
    bool ChooseHandSpecialization(int32 HandIndex, FName SpecializationId,
        FNSCardInstance& OutCard);
    bool ChooseDeployedSpecialization(const FGuid& InstanceId, FName SpecializationId,
        FNSCardInstance& OutCard);
    bool RemoveDeployedCardForSale(const FGuid& InstanceId, FNSCardInstance& OutRemovedCard);
    void RestoreDeployedCardAfterFailedSale(const FNSCardInstance& Card);
    const FNSCardInstance* FindDeployedCard(const FGuid& InstanceId) const;
    bool SetDeployedPermanentBuffs(const FGuid& InstanceId,
        const TArray<FNSBuffInstance>& Buffs);
    const FNSCardDefinition* GetCardDefinition(const FNSCardInstance& Card) const;
    const FNSCardDefinition* GetCardDefinition(FName CardId) const;
    bool RunAutomatedEvolutionRulesTest();
    bool DrawFactionCardForTest(FNSCardInstance& OutCard);
    // Recompensas estrategicas usam o mesmo contrato de identidade e limite
    // da mao normal. Diferente do helper de teste, este caminho aceita apenas
    // Guerreiros ativos da faccao selecionada e nunca ultrapassa cinco cartas.
    bool AddGrantedWarriorToHand(FName CardId);
    // Move a oferta atual para o descarte sem comprar automaticamente. O
    // GameMode entrega primeiro eventuais recompensas reservadas e completa
    // as vagas restantes, preservando a diferenca entre premio e oferta.
    bool DiscardHandForOfferRefresh();
    bool AddCardToHandForTest(FName CardId);
    bool SetRecruitmentFocus(FName CardId, ANSBoardPlayerState* PlayerState,
        int32 Round, FString& OutMessage);
    void RestoreRecruitmentFocusState(const FNSRecruitmentFocusState& State,
        int32 Round);
    const FNSRecruitmentFocusState& GetRecruitmentFocusState() const
        { return RecruitmentFocus; }
    float GetEffectiveDrawWeightForTest(FName CardId) const;
    float GetRarityWeightForTest(ENSCardRarity Rarity) const { return GetRarityWeight(Rarity); }
    float GetV2RarityWeightForTest(ENSCardRarity Rarity) const { return GetV2RarityWeight(Rarity); }
    void SetPoolRandomSeedForTest(int32 Seed);
    void ConfigureStrategicRarityBonuses(float PermanentBonus, float NextOfferBonus);
    bool ConsumeAppliedNextOfferRarityBonus();
    float GetPermanentStrategicRarityBonusForTest() const
        { return PermanentStrategicRarityBonus; }
    float GetPendingNextOfferRarityBonusForTest() const
        { return PendingNextOfferRarityBonus; }
    void SetBaseLevelForDraws(int32 NewBaseLevel);
    int32 GetBaseLevelForDraws() const { return BaseLevelForDraws; }
    int32 SanitizeUnavailableCards(bool bRefillToPreviousSize = true);
    void ClearHandForTest() { Hand.Reset(); }

    const TArray<FNSCardInstance>& GetHand() const { return Hand; }
    const TArray<FNSCardInstance>& GetDiscardPile() const { return DiscardPile; }
    const TArray<FNSCardInstance>& GetDeployedCards() const { return DeployedCards; }
    int32 GetDrawPileCount() const { return DrawPile.Num(); }
    int32 GetDiscardPileCount() const { return DiscardPile.Num(); }
    int32 GetDeployedCardCount() const { return DeployedCards.Num(); }
    int32 GetDeployedGoldCost() const;
    bool IsTestDeckValid() const;
    bool IsSelectedDeckValid() const;
    ENSDeckTheme GetSelectedDeckTheme() const { return SelectedDeckTheme; }
    FText GetSelectedDeckName() const;
    FText GetSelectedBaseName() const;
    FName GetSelectedBaseVisualId() const;

private:
    bool CanMergeInstances(const FNSCardInstance& Source,
        const FNSCardInstance& Target) const;
    bool IsValidSpecialization(const FNSCardInstance& Card, FName SpecializationId) const;
    UNSCardCatalogSubsystem* GetCatalog() const;
    bool BuildDeckFromCatalog(ENSDeckTheme DeckTheme);
    const FNSCardDefinition* ChooseWeightedCard(bool bRequireBoardPlayable);
    const FNSCardDefinition* ChooseWeightedCardV2(
        TArray<const FNSCardDefinition*> Cards);
    const FNSCardDefinition* ChooseOwnedDuplicate(
        const TArray<const FNSCardDefinition*>& Cards);
    bool IsWarriorOwned(FName CardId) const;
    float GetEffectiveCardWeight(const FNSCardDefinition& Card) const;
    void RecordRecruitmentResult(const FNSCardDefinition& Card,
        bool bWasOwnedBeforeDraw);
    ENSCardType ChooseActiveCardType(const TArray<const FNSCardDefinition*>& Cards);
    float GetRarityWeight(ENSCardRarity Rarity) const;
    float GetV2RarityWeight(ENSCardRarity Rarity) const;
    float ApplyStrategicRarityBonus(ENSCardRarity Rarity, float BaseWeight) const;
    FGuid MakeNextCardInstanceId();
    void EnsureUsableHand();

    UPROPERTY(VisibleInstanceOnly, Category = "Deck") TArray<FNSCardInstance> DrawPile;
    UPROPERTY(VisibleInstanceOnly, Category = "Deck") TArray<FNSCardInstance> Hand;
    UPROPERTY(VisibleInstanceOnly, Category = "Deck") TArray<FNSCardInstance> DiscardPile;
    UPROPERTY(VisibleInstanceOnly, Category = "Deck") TArray<FNSCardInstance> DeployedCards;
    UPROPERTY(VisibleInstanceOnly, Category = "Deck") int32 InitialWarriorCount = 0;
    UPROPERTY(VisibleInstanceOnly, Category = "Deck") int32 InitialSupportCount = 0;
    UPROPERTY(VisibleInstanceOnly, Category = "Deck") ENSDeckTheme SelectedDeckTheme = ENSDeckTheme::None;
    UPROPERTY(VisibleInstanceOnly, Category = "Deck") FNSRecruitmentFocusState RecruitmentFocus;
    UPROPERTY(VisibleInstanceOnly, Category = "Deck") TSet<FName> DiscoveredWarriors;
    UPROPERTY(VisibleInstanceOnly, Category = "Deck") int32 RecruitmentFocusRound = INDEX_NONE;
    UPROPERTY(VisibleInstanceOnly, Category = "Deck") int32 BaseLevelForDraws = 1;
    bool bForceNextDeployedMergeFailureForTest = false;
    float PermanentStrategicRarityBonus = 0.0f;
    float PendingNextOfferRarityBonus = 0.0f;
    bool bAppliedNextOfferRarityBonus = false;
    int32 CardInstanceSeed = 1;
    uint32 NextCardInstanceOrdinal = 0;
    FRandomStream PoolRandom;
};
