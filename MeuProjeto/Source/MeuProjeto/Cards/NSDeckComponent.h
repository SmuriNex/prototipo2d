#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Cards/NSCardTypes.h"
#include "NSDeckComponent.generated.h"

UCLASS(ClassGroup = (Cards), meta = (BlueprintSpawnableComponent))
class MEUPROJETO_API UNSDeckComponent : public UActorComponent
{
    GENERATED_BODY()

public:
    UNSDeckComponent();

    void InitializeTestDeck();
    void InitializeDeck(ENSDeckTheme DeckTheme);
    void DrawToHand(int32 TargetHandSize = 5);
    bool MoveWarriorFromHandToBoard(int32 HandIndex, FNSCardInstance& OutCard);
    bool CanMergeHandCards(int32 SourceIndex, int32 TargetIndex) const;
    bool MergeHandCards(int32 SourceIndex, int32 TargetIndex, FNSCardInstance& OutUpgradedCard);
    bool CanMergeHandCardWithDeployed(int32 SourceIndex, const FGuid& TargetInstanceId) const;
    bool MergeHandCardIntoDeployed(int32 SourceIndex, const FGuid& TargetInstanceId,
        FNSCardInstance& OutUpgradedCard);
    const FNSCardInstance* FindDeployedCard(const FGuid& InstanceId) const;
    bool RunAutomatedEvolutionRulesTest();

    const TArray<FNSCardInstance>& GetHand() const { return Hand; }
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
    void BuildLandsOfPharaohDeck();
    void BuildSteamAgeDeck();
    void AddCopies(const TCHAR* CardId, const TCHAR* DisplayName, const TCHAR* HudLabel,
        const TCHAR* Description, ENSCardType Type, int32 CopyCount, int32 GoldCost,
        ENSCardAbility Ability, int32 UnitVariant = 1);
    void ShuffleDrawPile();
    void EnsureOpeningHandComposition();
    static int32 GetMaximumLevel(ENSCardType CardType);

    UPROPERTY(VisibleInstanceOnly, Category = "Deck")
    TArray<FNSCardInstance> DrawPile;

    UPROPERTY(VisibleInstanceOnly, Category = "Deck")
    TArray<FNSCardInstance> Hand;

    UPROPERTY(VisibleInstanceOnly, Category = "Deck")
    TArray<FNSCardInstance> DiscardPile;

    UPROPERTY(VisibleInstanceOnly, Category = "Deck")
    TArray<FNSCardInstance> DeployedCards;

    UPROPERTY(VisibleInstanceOnly, Category = "Deck")
    int32 InitialWarriorCount = 0;

    UPROPERTY(VisibleInstanceOnly, Category = "Deck")
    int32 InitialSupportCount = 0;

    UPROPERTY(VisibleInstanceOnly, Category = "Deck")
    int32 InitialFieldCount = 0;

    UPROPERTY(VisibleInstanceOnly, Category = "Deck")
    ENSDeckTheme SelectedDeckTheme = ENSDeckTheme::None;
};
