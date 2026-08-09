#include "Strategy/NSWarMarketComponent.h"

UNSWarMarketComponent::UNSWarMarketComponent()
{
    PrimaryComponentTick.bCanEverTick = false;
}

bool UNSWarMarketComponent::BeginMarket(const TArray<FNSMatchPlayerData>& Players,
    const int32 Round)
{
    (void)Players;
    Offers.Reset();
    PickOrder.Reset();
    CurrentPickIndex = 0;
    MarketRound = Round;
    UE_LOG(LogTemp, Display,
        TEXT("WAR_MARKET_LEGACY_REJECTED: Round=%d Active=false"), Round);
    return false;
}

int32 UNSWarMarketComponent::GetCurrentPlayerIndex() const
{
    return PickOrder.IsValidIndex(CurrentPickIndex) ? PickOrder[CurrentPickIndex] : INDEX_NONE;
}

bool UNSWarMarketComponent::TryChooseOffer(const int32 PlayerIndex, const int32 OfferIndex,
    FNSWarMarketOffer& OutOffer, FString& OutMessage)
{
    if (IsComplete() || PlayerIndex != GetCurrentPlayerIndex())
    { OutMessage = TEXT("Ainda nao e a vez deste participante."); return false; }
    if (!Offers.IsValidIndex(OfferIndex) || Offers[OfferIndex].bConsumed)
    { OutMessage = TEXT("Esta oferta nao esta mais disponivel."); return false; }
    Offers[OfferIndex].bConsumed = true;
    Offers[OfferIndex].ChosenByPlayerIndex = PlayerIndex;
    OutOffer = Offers[OfferIndex];
    ++CurrentPickIndex;
    OutMessage = FString::Printf(TEXT("%s adquirido."), *OutOffer.DisplayName);
    UE_LOG(LogTemp, Display, TEXT("WAR_MARKET_PICK: Player=P%d Offer=%s Remaining=%d"),
        PlayerIndex + 1, *OutOffer.DisplayName, PickOrder.Num() - CurrentPickIndex);
    return true;
}

bool UNSWarMarketComponent::AutoChooseFirstAvailable(FNSWarMarketOffer& OutOffer,
    FString& OutMessage)
{
    const int32 PlayerIndex = GetCurrentPlayerIndex();
    const int32 Index = Offers.IndexOfByPredicate([](const FNSWarMarketOffer& Offer)
        { return !Offer.bConsumed; });
    return TryChooseOffer(PlayerIndex, Index, OutOffer, OutMessage);
}
