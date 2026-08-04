#include "Strategy/NSWarMarketComponent.h"

#include "Cards/NSCardCatalogSubsystem.h"
#include "Engine/GameInstance.h"

UNSWarMarketComponent::UNSWarMarketComponent()
{
    PrimaryComponentTick.bCanEverTick = false;
}

void UNSWarMarketComponent::AddOffer(const ENSWarMarketOfferType Type,
    const ENSCardRarity Rarity, const FString& Name, const FString& Description,
    const int32 Amount)
{
    FNSWarMarketOffer& Offer = Offers.Emplace_GetRef();
    Offer.OfferId = FGuid::NewGuid();
    Offer.Type = Type;
    Offer.Rarity = Rarity;
    Offer.DisplayName = Name;
    Offer.Description = Description;
    Offer.Amount = Amount;
    // Recompensas de carta sao resolvidas para a faccao de quem escolher.
    Offer.FactionId = Type == ENSWarMarketOfferType::Warrior ||
        Type == ENSWarMarketOfferType::Field ? FName(TEXT("chooser_faction")) : NAME_None;
}

bool UNSWarMarketComponent::BeginMarket(const TArray<FNSMatchPlayerData>& Players,
    const int32 Round)
{
    Offers.Reset(); PickOrder.Reset(); CurrentPickIndex = 0; MarketRound = Round;
    for (const FNSMatchPlayerData& Player : Players)
        if (!Player.bEliminated) PickOrder.Add(Player.PlayerIndex);
    PickOrder.Sort([&Players](const int32 A, const int32 B)
    {
        const int32 HealthA = Players.IsValidIndex(A) ? Players[A].Health : 100;
        const int32 HealthB = Players.IsValidIndex(B) ? Players[B].Health : 100;
        if (HealthA != HealthB) return HealthA < HealthB;
        // Sem ranking externo, o indice de seed mais alto representa a pior colocacao.
        return A > B;
    });
    const UGameInstance* GI = GetWorld() ? GetWorld()->GetGameInstance() : nullptr;
    const UNSCardCatalogSubsystem* Catalog = GI
        ? GI->GetSubsystem<UNSCardCatalogSubsystem>() : nullptr;
    const FNSGameplayBalance Balance = Catalog
        ? Catalog->GetBalance() : FNSGameplayBalance();
    static const ENSCardRarity WarriorRarities[] = {
        ENSCardRarity::Common, ENSCardRarity::Uncommon, ENSCardRarity::Common,
        ENSCardRarity::Rare, ENSCardRarity::Epic };
    for (int32 Index = 0; Index < Balance.WarMarketWarriorOffers; ++Index)
        AddOffer(ENSWarMarketOfferType::Warrior,
            WarriorRarities[Index % UE_ARRAY_COUNT(WarriorRarities)],
            TEXT("Reforco de Guerreiro"),
            TEXT("Receba um Guerreiro NV1 desta raridade da sua Faccao."));
    for (int32 Index = 0; Index < Balance.WarMarketFieldOffers; ++Index)
        AddOffer(ENSWarMarketOfferType::Field, ENSCardRarity::Uncommon,
            TEXT("Suprimento de Campo"),
            TEXT("Receba um Campo NV1 da sua Faccao."));
    AddOffer(ENSWarMarketOfferType::Gold, ENSCardRarity::Common,
        TEXT("Pacote de Ouro"), TEXT("Ouro concedido imediatamente."),
        Balance.WarMarketGoldOffer);
    if (Round % 4 == 1)
        AddOffer(ENSWarMarketOfferType::BaseVoucher, ENSCardRarity::Rare,
            TEXT("Vale de Base"), TEXT("Desconto na proxima evolucao da Base."),
            Balance.WarMarketBaseVoucherDiscount);
    else
        AddOffer(ENSWarMarketOfferType::Gold, ENSCardRarity::Uncommon,
            TEXT("Reserva de Ouro"), TEXT("Ouro extra concedido imediatamente."),
            FMath::Max(1, Balance.WarMarketGoldOffer - 1));
    while (Offers.Num() < Balance.WarMarketOfferCount)
        AddOffer(ENSWarMarketOfferType::Warrior, ENSCardRarity::Common,
            TEXT("Reforco de Guerreiro"), TEXT("Guerreiro NV1 da sua Faccao."));
    if (Offers.Num() > Balance.WarMarketOfferCount)
        Offers.SetNum(Balance.WarMarketOfferCount);
    FRandomStream Random(9109 + Round * 173);
    for (int32 Index = Offers.Num() - 1; Index > 0; --Index)
        Offers.Swap(Index, Random.RandRange(0, Index));
    UE_LOG(LogTemp, Display,
        TEXT("WAR_MARKET_STARTED: Round=%d Offers=%d Participants=%d First=P%d"),
        Round, Offers.Num(), PickOrder.Num(), GetCurrentPlayerIndex() + 1);
    return Offers.Num() == Balance.WarMarketOfferCount && !PickOrder.IsEmpty();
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
