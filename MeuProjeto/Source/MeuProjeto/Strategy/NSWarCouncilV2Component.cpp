#include "Strategy/NSWarCouncilV2Component.h"

#include "Engine/GameInstance.h"
#include "Match/NSMatchRandomComponent.h"
#include "MeuProjeto.h"
#include "Strategy/NSCouncilCatalogSubsystem.h"

namespace NSCouncilV2
{
    int32 MakeTieBreakSeed(const int32 MatchSeed, const int32 CouncilIndex,
        const int32 Round, const int32 PlayerIndex)
    {
        const int32 CouncilSeed = UNSMatchRandomComponent::DeriveSeed(MatchSeed,
            TEXT("council_pick_order"), CouncilIndex, Round);
        return UNSMatchRandomComponent::DeriveSeed(CouncilSeed,
            TEXT("health_tie"), PlayerIndex);
    }

    template <typename TValue>
    void DeterministicShuffle(TArray<TValue>& Values, FRandomStream& Stream)
    {
        for (int32 Index = Values.Num() - 1; Index > 0; --Index)
        {
            const int32 SwapIndex = Stream.RandRange(0, Index);
            if (Index != SwapIndex) Values.Swap(Index, SwapIndex);
        }
    }
}

UNSWarCouncilV2Component::UNSWarCouncilV2Component()
{
    PrimaryComponentTick.bCanEverTick = false;
}

bool UNSWarCouncilV2Component::BeginCouncil(
    const TArray<FNSMatchPlayerData>& Players, const int32 CouncilIndex,
    const int32 Round, const int32 MatchSeed, FString& OutMessage)
{
    ResetCouncil();
    if (CouncilIndex < 0 || Round < 1 || MatchSeed == 0)
    {
        OutMessage = TEXT("Parametros invalidos para iniciar o Conselho 2.0.");
        return false;
    }

    TArray<FNSMatchPlayerData> EligiblePlayers;
    TSet<int32> SeenIndices;
    for (const FNSMatchPlayerData& Player : Players)
    {
        if (Player.PlayerIndex < 0 || Player.bEliminated) continue;
        if (SeenIndices.Contains(Player.PlayerIndex))
        {
            OutMessage = TEXT("A lista de participantes do Conselho possui indice duplicado.");
            return false;
        }
        SeenIndices.Add(Player.PlayerIndex);
        EligiblePlayers.Add(Player);
    }
    if (EligiblePlayers.IsEmpty())
    {
        OutMessage = TEXT("Nao ha participantes vivos para o Conselho.");
        return false;
    }

    // Vida menor escolhe primeiro; depois vem a melhor colocacao atual. So
    // empates reais usam uma chave deterministica derivada da Seed.
    EligiblePlayers.Sort([MatchSeed, CouncilIndex, Round]
        (const FNSMatchPlayerData& A, const FNSMatchPlayerData& B)
    {
        if (A.Health != B.Health) return A.Health < B.Health;
        if (A.RankingPosition != B.RankingPosition)
            return A.RankingPosition < B.RankingPosition;
        const int32 TieA = NSCouncilV2::MakeTieBreakSeed(MatchSeed, CouncilIndex,
            Round, A.PlayerIndex);
        const int32 TieB = NSCouncilV2::MakeTieBreakSeed(MatchSeed, CouncilIndex,
            Round, B.PlayerIndex);
        if (TieA != TieB) return TieA < TieB;
        return A.PlayerIndex < B.PlayerIndex;
    });

    PublicState.CouncilIndex = CouncilIndex;
    PublicState.Round = Round;
    PublicState.PickPhase = ENSCouncilPickPhase::Analysis;
    PublicState.CurrentPickIndex = 0;
    for (const FNSMatchPlayerData& Player : EligiblePlayers)
        PublicState.PickOrder.Add(Player.PlayerIndex);

    CouncilSeed = UNSMatchRandomComponent::DeriveSeed(MatchSeed,
        TEXT("council_pool"), CouncilIndex, Round);
    if (!BuildSharedPool(MatchSeed, OutMessage))
    {
        ResetCouncil();
        return false;
    }

    OutMessage = FString::Printf(TEXT("Conselho %d: pool publico pronto para analise."),
        CouncilIndex);
    UE_LOG(LogNSCouncil, Display,
        TEXT("[Council] Begin Index=%d Round=%d Seed=%d Players=%d Pool=%d Order=%s"),
        CouncilIndex, Round, MatchSeed, PublicState.PickOrder.Num(),
        PublicState.Options.Num(),
        *FString::JoinBy(PublicState.PickOrder, TEXT(","),
            [](const int32 Value) { return FString::FromInt(Value + 1); }));
    BroadcastState();
    return true;
}

bool UNSWarCouncilV2Component::BuildSharedPool(const int32 MatchSeed,
    FString& OutMessage)
{
    const UGameInstance* GameInstance = GetWorld() ? GetWorld()->GetGameInstance() : nullptr;
    const UNSCouncilCatalogSubsystem* Catalog = GameInstance
        ? GameInstance->GetSubsystem<UNSCouncilCatalogSubsystem>() : nullptr;
    if (!Catalog || !Catalog->IsValid())
    {
        OutMessage = TEXT("Catalogo do Conselho 2.0 indisponivel ou invalido.");
        return false;
    }

    TArray<FName> Categories;
    Catalog->GetCategories(Categories);
    if (Categories.Num() != 5)
    {
        OutMessage = TEXT("O Conselho 2.0 exige exatamente cinco familias de recompensa.");
        return false;
    }

    TArray<FNSCouncilRewardDefinition> AllRewards;
    Catalog->GetAllRewards(AllRewards);
    constexpr int32 RequiredOptions = 10;
    if (AllRewards.Num() < RequiredOptions)
    {
        OutMessage = TEXT("Nao existem recompensas unicas suficientes para todos os participantes.");
        return false;
    }

    // CouncilSeed e derivada uma unica vez em BeginCouncil. A selecao do pool
    // ganha um dominio filho para nao depender de qualquer outra rolagem da
    // partida.
    FRandomStream Stream(UNSMatchRandomComponent::DeriveSeed(
        CouncilSeed != 0 ? CouncilSeed : MatchSeed, TEXT("pool_selection"),
        PublicState.CouncilIndex, PublicState.Round));
    NSCouncilV2::DeterministicShuffle(Categories, Stream);

    TMap<FName, TArray<FNSCouncilRewardDefinition>> RewardsByCategory;
    for (const FName Category : Categories)
    {
        TArray<FNSCouncilRewardDefinition>& Entries = RewardsByCategory.FindOrAdd(Category);
        Catalog->GetRewardsForCategory(Category, Entries);
        NSCouncilV2::DeterministicShuffle(Entries, Stream);
    }

    PoolDefinitions.Reset();
    PublicState.Options.Reset();
    TSet<FName> UsedRewardIds;
    for (int32 PoolIndex = 0; PoolIndex < RequiredOptions; ++PoolIndex)
    {
        const FName Category = Categories[PoolIndex % Categories.Num()];
        TArray<FNSCouncilRewardDefinition>& Candidates = RewardsByCategory.FindChecked(Category);
        FNSCouncilRewardDefinition* Chosen = Candidates.FindByPredicate(
            [&UsedRewardIds](const FNSCouncilRewardDefinition& Reward)
            {
                return !UsedRewardIds.Contains(Reward.RewardId);
            });

        // O pool atual usa duas recompensas de cada uma das cinco familias.
        // O fallback preserva unicidade caso a ordenacao de dados mude.
        if (!Chosen)
        {
            Chosen = AllRewards.FindByPredicate([&UsedRewardIds]
                (const FNSCouncilRewardDefinition& Reward)
            {
                return !UsedRewardIds.Contains(Reward.RewardId);
            });
        }
        if (!Chosen)
        {
            OutMessage = TEXT("Falha ao montar um pool sem recompensas repetidas.");
            return false;
        }

        UsedRewardIds.Add(Chosen->RewardId);
        PoolDefinitions.Add(*Chosen);

        FNSCouncilRewardOption& Option = PublicState.Options.Emplace_GetRef();
        Option.OptionIndex = PoolIndex;
        Option.RewardId = Chosen->RewardId;
        Option.CategoryId = Chosen->CategoryId;
        Option.DisplayName = Chosen->DisplayName;
        Option.Description = Chosen->Description;
        Option.DoctrineSynergyTags = Chosen->DoctrineSynergyTags;
    }
    return PoolDefinitions.Num() == RequiredOptions;
}

bool UNSWarCouncilV2Component::BeginPicking(FString& OutMessage)
{
    if (PublicState.PickPhase != ENSCouncilPickPhase::Analysis)
    {
        OutMessage = TEXT("O Conselho nao esta em fase de analise.");
        return false;
    }
    if (PublicState.PickOrder.IsEmpty() || PublicState.Options.IsEmpty())
    {
        OutMessage = TEXT("O Conselho nao possui ordem ou opcoes validas.");
        return false;
    }

    PublicState.PickPhase = ENSCouncilPickPhase::Picking;
    PublicState.CurrentPickIndex = 0;
    OutMessage = FString::Printf(TEXT("Escolha de Conselho iniciada: jogador %d."),
        GetCurrentPlayerIndex() + 1);
    UE_LOG(LogNSCouncil, Display,
        TEXT("[Council] PickingStarted Index=%d Round=%d CurrentPlayer=%d"),
        PublicState.CouncilIndex, PublicState.Round, GetCurrentPlayerIndex() + 1);
    BroadcastState();
    return true;
}

bool UNSWarCouncilV2Component::TryChooseReward(const int32 PlayerIndex,
    const int32 OptionIndex, FNSCouncilRewardDefinition& OutReward,
    FString& OutMessage)
{
    OutReward = FNSCouncilRewardDefinition();
    if (PublicState.PickPhase != ENSCouncilPickPhase::Picking)
    {
        OutMessage = TEXT("O Conselho ainda nao esta aceitando escolhas.");
        return false;
    }
    if (PlayerIndex != GetCurrentPlayerIndex())
    {
        OutMessage = TEXT("Ainda nao e a vez deste jogador no Conselho.");
        return false;
    }
    if (!PublicState.Options.IsValidIndex(OptionIndex) ||
        !PoolDefinitions.IsValidIndex(OptionIndex))
    {
        OutMessage = TEXT("A recompensa escolhida nao existe no pool atual.");
        return false;
    }

    FNSCouncilRewardOption& Option = PublicState.Options[OptionIndex];
    if (Option.bConsumed)
    {
        OutMessage = TEXT("Esta recompensa ja foi consumida por outro jogador.");
        return false;
    }

    Option.bConsumed = true;
    Option.ChosenByPlayerIndex = PlayerIndex;
    OutReward = PoolDefinitions[OptionIndex];

    FNSCouncilPickRecord& Pick = PublicState.Picks.Emplace_GetRef();
    Pick.CouncilIndex = PublicState.CouncilIndex;
    Pick.Round = PublicState.Round;
    Pick.PickOrder = PublicState.CurrentPickIndex;
    Pick.RewardId = OutReward.RewardId;
    Pick.CategoryId = OutReward.CategoryId;

    ++PublicState.CurrentPickIndex;
    if (PublicState.CurrentPickIndex >= PublicState.PickOrder.Num())
        PublicState.PickPhase = ENSCouncilPickPhase::Complete;

    OutMessage = FString::Printf(TEXT("%s escolhido por jogador %d."),
        *OutReward.DisplayName, PlayerIndex + 1);
    UE_LOG(LogNSCouncil, Display,
        TEXT("[Council] Pick Index=%d Round=%d Order=%d Player=%d Reward=%s Category=%s Complete=%s"),
        PublicState.CouncilIndex, PublicState.Round, Pick.PickOrder, PlayerIndex + 1,
        *OutReward.RewardId.ToString(), *OutReward.CategoryId.ToString(),
        IsComplete() ? TEXT("true") : TEXT("false"));
    RewardPicked.Broadcast(PlayerIndex, OutReward);
    BroadcastState();
    return true;
}

void UNSWarCouncilV2Component::ResetCouncil()
{
    PublicState = FNSCouncilPublicState();
    PoolDefinitions.Reset();
    CouncilSeed = 0;
}

const FNSCouncilRewardDefinition* UNSWarCouncilV2Component::FindRewardForOption(
    const int32 OptionIndex) const
{
    return PoolDefinitions.IsValidIndex(OptionIndex) ? &PoolDefinitions[OptionIndex] : nullptr;
}

void UNSWarCouncilV2Component::GetAvailableOptions(
    TArray<FNSCouncilRewardOption>& OutOptions) const
{
    OutOptions.Reset();
    for (const FNSCouncilRewardOption& Option : PublicState.Options)
        if (!Option.bConsumed) OutOptions.Add(Option);
}

void UNSWarCouncilV2Component::BroadcastState()
{
    PublicStateChanged.Broadcast(PublicState);
}
