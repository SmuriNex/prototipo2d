#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Core/NSMatchTypes.h"
#include "Strategy/NSWarSystemsTypes.h"
#include "NSWarMarketComponent.generated.h"

UCLASS(ClassGroup=(Strategy), meta=(BlueprintSpawnableComponent))
class MEUPROJETO_API UNSWarMarketComponent : public UActorComponent
{
    GENERATED_BODY()
public:
    UNSWarMarketComponent();
    bool BeginMarket(const TArray<FNSMatchPlayerData>& Players, int32 Round);
    bool TryChooseOffer(int32 PlayerIndex, int32 OfferIndex,
        FNSWarMarketOffer& OutOffer, FString& OutMessage);
    bool AutoChooseFirstAvailable(FNSWarMarketOffer& OutOffer, FString& OutMessage);
    const TArray<FNSWarMarketOffer>& GetOffers() const { return Offers; }
    const TArray<int32>& GetPickOrder() const { return PickOrder; }
    int32 GetCurrentPlayerIndex() const;
    bool IsComplete() const { return CurrentPickIndex >= PickOrder.Num(); }
    int32 GetCompletedPickCount() const { return CurrentPickIndex; }
    int32 GetRound() const { return MarketRound; }

private:
    void AddOffer(ENSWarMarketOfferType Type, ENSCardRarity Rarity,
        const FString& Name, const FString& Description, int32 Amount = 0);
    UPROPERTY(Transient) TArray<FNSWarMarketOffer> Offers;
    UPROPERTY(Transient) TArray<int32> PickOrder;
    UPROPERTY(Transient) int32 CurrentPickIndex = 0;
    UPROPERTY(Transient) int32 MarketRound = 0;
};
