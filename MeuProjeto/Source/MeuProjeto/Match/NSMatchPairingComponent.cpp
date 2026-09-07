#include "Match/NSMatchPairingComponent.h"

#include "Match/NSMatchRandomComponent.h"
#include "MeuProjeto.h"

namespace NSMatchPairingPrivate
{
    struct FCandidate
    {
        TArray<FNSAuthoritativeMatchPairing> Pairings;
        int32 ImmediateRealRematches = 0;
        int32 RecentRealPenalty = 0;
        int32 RepeatedGhostSource = 0;
        int32 RecentGhostSourcePenalty = 0;
        int32 RepeatedGhostRecipient = 0;
        int32 GhostAssignmentPenalty = 0;
    };

    const FNSMatchPairingParticipantHistory* FindHistory(
        const FNSMatchPairingHistory& History, const int32 PlayerIndex)
    {
        return History.Participants.FindByPredicate(
            [PlayerIndex](const FNSMatchPairingParticipantHistory& Entry)
            {
                return Entry.PlayerIndex == PlayerIndex;
            });
    }

    FNSMatchPairingParticipantHistory& FindOrAddHistory(
        FNSMatchPairingHistory& History, const int32 PlayerIndex)
    {
        if (FNSMatchPairingParticipantHistory* Existing =
            History.Participants.FindByPredicate(
                [PlayerIndex](const FNSMatchPairingParticipantHistory& Entry)
                {
                    return Entry.PlayerIndex == PlayerIndex;
                }))
        {
            return *Existing;
        }

        FNSMatchPairingParticipantHistory& Added =
            History.Participants.Emplace_GetRef();
        Added.PlayerIndex = PlayerIndex;
        return Added;
    }

    int32 FindRecency(const TArray<int32>& RecentEntries, const int32 Value)
    {
        return RecentEntries.IndexOfByKey(Value);
    }

    int32 RecencyPenalty(const TArray<int32>& RecentEntries, const int32 Value)
    {
        const int32 Recency = FindRecency(RecentEntries, Value);
        return Recency == INDEX_NONE ? 0 : RecentEntries.Num() - Recency;
    }

    bool WasImmediateRealOpponent(const FNSMatchPairingHistory& History,
        const int32 PlayerIndex, const int32 OpponentIndex)
    {
        const FNSMatchPairingParticipantHistory* Entry =
            FindHistory(History, PlayerIndex);
        return Entry && Entry->RecentRealOpponents.IsValidIndex(0) &&
            Entry->RecentRealOpponents[0] == OpponentIndex;
    }

    bool WasLastGhostSource(const FNSMatchPairingHistory& History,
        const int32 RecipientIndex, const int32 SourceIndex)
    {
        const FNSMatchPairingParticipantHistory* Entry =
            FindHistory(History, RecipientIndex);
        return Entry && Entry->RecentGhostSources.IsValidIndex(0) &&
            Entry->RecentGhostSources[0] == SourceIndex;
    }

    void EnumeratePerfectMatchings(const TArray<int32>& Remaining,
        TArray<FNSAuthoritativeMatchPairing>& Working,
        TArray<TArray<FNSAuthoritativeMatchPairing>>& OutMatchings)
    {
        if (Remaining.IsEmpty())
        {
            OutMatchings.Add(Working);
            return;
        }

        const int32 PlayerA = Remaining[0];
        for (int32 PartnerPosition = 1; PartnerPosition < Remaining.Num();
            ++PartnerPosition)
        {
            const int32 PlayerB = Remaining[PartnerPosition];
            FNSAuthoritativeMatchPairing& Pairing = Working.Emplace_GetRef();
            Pairing.PlayerA = FMath::Min(PlayerA, PlayerB);
            Pairing.PlayerB = FMath::Max(PlayerA, PlayerB);

            TArray<int32> NextRemaining;
            NextRemaining.Reserve(Remaining.Num() - 2);
            for (int32 Index = 1; Index < Remaining.Num(); ++Index)
            {
                if (Index != PartnerPosition)
                {
                    NextRemaining.Add(Remaining[Index]);
                }
            }
            EnumeratePerfectMatchings(NextRemaining, Working, OutMatchings);
            Working.Pop(EAllowShrinking::No);
        }
    }

    void ScoreCandidate(FCandidate& Candidate,
        const FNSMatchPairingHistory& History,
        const FNSMatchPairingPolicy& Policy)
    {
        for (const FNSAuthoritativeMatchPairing& Pairing : Candidate.Pairings)
        {
            if (Pairing.bUsesGhost)
            {
                const FNSMatchPairingParticipantHistory* RecipientHistory =
                    FindHistory(History, Pairing.PlayerA);
                if (Policy.bAvoidLastGhostSource &&
                    WasLastGhostSource(History, Pairing.PlayerA,
                        Pairing.GhostSourcePlayerIndex))
                {
                    ++Candidate.RepeatedGhostSource;
                }
                if (Policy.bPreferHistoricalGhostSourceDiversity && RecipientHistory)
                {
                    Candidate.RecentGhostSourcePenalty += RecencyPenalty(
                        RecipientHistory->RecentGhostSources,
                        Pairing.GhostSourcePlayerIndex);
                }
                if (Policy.bRotateGhostRecipient &&
                    History.LastGhostRecipientIndex == Pairing.PlayerA)
                {
                    ++Candidate.RepeatedGhostRecipient;
                }
                if (Policy.bRotateGhostRecipient && RecipientHistory)
                {
                    Candidate.GhostAssignmentPenalty +=
                        RecipientHistory->GhostAssignmentCount;
                }
                continue;
            }

            const bool bImmediate =
                WasImmediateRealOpponent(History, Pairing.PlayerA, Pairing.PlayerB) ||
                WasImmediateRealOpponent(History, Pairing.PlayerB, Pairing.PlayerA);
            if (Policy.bAvoidImmediateRealRematches && bImmediate)
            {
                ++Candidate.ImmediateRealRematches;
            }

            if (Policy.bPreferHistoricalRealOpponentDiversity)
            {
                if (const FNSMatchPairingParticipantHistory* HistoryA =
                    FindHistory(History, Pairing.PlayerA))
                {
                    Candidate.RecentRealPenalty += RecencyPenalty(
                        HistoryA->RecentRealOpponents, Pairing.PlayerB);
                }
                if (const FNSMatchPairingParticipantHistory* HistoryB =
                    FindHistory(History, Pairing.PlayerB))
                {
                    Candidate.RecentRealPenalty += RecencyPenalty(
                        HistoryB->RecentRealOpponents, Pairing.PlayerA);
                }
            }
        }
    }

    bool IsBetter(const FCandidate& Candidate, const FCandidate& Best)
    {
        if (Candidate.ImmediateRealRematches != Best.ImmediateRealRematches)
            return Candidate.ImmediateRealRematches < Best.ImmediateRealRematches;
        if (Candidate.RepeatedGhostSource != Best.RepeatedGhostSource)
            return Candidate.RepeatedGhostSource < Best.RepeatedGhostSource;
        if (Candidate.RepeatedGhostRecipient != Best.RepeatedGhostRecipient)
            return Candidate.RepeatedGhostRecipient < Best.RepeatedGhostRecipient;
        if (Candidate.RecentRealPenalty != Best.RecentRealPenalty)
            return Candidate.RecentRealPenalty < Best.RecentRealPenalty;
        if (Candidate.RecentGhostSourcePenalty != Best.RecentGhostSourcePenalty)
            return Candidate.RecentGhostSourcePenalty < Best.RecentGhostSourcePenalty;
        return Candidate.GhostAssignmentPenalty < Best.GhostAssignmentPenalty;
    }

    bool HasSameScore(const FCandidate& A, const FCandidate& B)
    {
        return A.ImmediateRealRematches == B.ImmediateRealRematches &&
            A.RecentRealPenalty == B.RecentRealPenalty &&
            A.RepeatedGhostSource == B.RepeatedGhostSource &&
            A.RecentGhostSourcePenalty == B.RecentGhostSourcePenalty &&
            A.RepeatedGhostRecipient == B.RepeatedGhostRecipient &&
            A.GhostAssignmentPenalty == B.GhostAssignmentPenalty;
    }

    uint32 HashHistory(const FNSMatchPairingHistory& History)
    {
        TArray<const FNSMatchPairingParticipantHistory*> Sorted;
        Sorted.Reserve(History.Participants.Num());
        for (const FNSMatchPairingParticipantHistory& Entry : History.Participants)
        {
            Sorted.Add(&Entry);
        }
        Sorted.Sort([](const FNSMatchPairingParticipantHistory& A,
            const FNSMatchPairingParticipantHistory& B)
        {
            return A.PlayerIndex < B.PlayerIndex;
        });

        uint32 Hash = GetTypeHash(History.LastCommittedRound);
        Hash = HashCombine(Hash, GetTypeHash(History.LastGhostRecipientIndex));
        Hash = HashCombine(Hash, GetTypeHash(History.LastGhostRound));
        for (const FNSMatchPairingParticipantHistory* Entry : Sorted)
        {
            Hash = HashCombine(Hash, GetTypeHash(Entry->PlayerIndex));
            Hash = HashCombine(Hash, GetTypeHash(Entry->GhostAssignmentCount));
            for (const int32 Opponent : Entry->RecentRealOpponents)
                Hash = HashCombine(Hash, GetTypeHash(Opponent));
            Hash = HashCombine(Hash, 0x71f43a2du);
            for (const int32 Source : Entry->RecentGhostSources)
                Hash = HashCombine(Hash, GetTypeHash(Source));
            Hash = HashCombine(Hash, 0x9e3779b9u);
        }
        return Hash;
    }

    void PushRecent(TArray<int32>& Entries, const int32 Value,
        const int32 MaxDepth)
    {
        Entries.Insert(Value, 0);
        if (Entries.Num() > MaxDepth)
        {
            Entries.SetNum(MaxDepth, EAllowShrinking::No);
        }
    }
}

bool FNSAuthoritativeMatchPairing::ContainsRealParticipant(
    const int32 PlayerIndex) const
{
    return PlayerA == PlayerIndex || (!bUsesGhost && PlayerB == PlayerIndex);
}

int32 FNSAuthoritativeMatchPairing::GetRealOpponent(const int32 PlayerIndex) const
{
    if (bUsesGhost || !ContainsRealParticipant(PlayerIndex))
    {
        return INDEX_NONE;
    }
    return PlayerA == PlayerIndex ? PlayerB : PlayerA;
}

const FNSAuthoritativeMatchPairing* FNSMatchPairingRound::FindForRealParticipant(
    const int32 PlayerIndex) const
{
    return Pairings.FindByPredicate(
        [PlayerIndex](const FNSAuthoritativeMatchPairing& Pairing)
        {
            return Pairing.ContainsRealParticipant(PlayerIndex);
        });
}

UNSMatchPairingComponent::UNSMatchPairingComponent()
{
    PrimaryComponentTick.bCanEverTick = false;
}

void UNSMatchPairingComponent::Configure(const FNSMatchPairingPolicy& NewPolicy)
{
    Policy = NewPolicy;
    Policy.MinAliveParticipants = FMath::Clamp(Policy.MinAliveParticipants, 2, 8);
    Policy.MaxAliveParticipants = FMath::Clamp(Policy.MaxAliveParticipants,
        Policy.MinAliveParticipants, 8);
    Policy.RealOpponentHistoryDepth = FMath::Clamp(
        Policy.RealOpponentHistoryDepth, 1, 16);
    Policy.GhostSourceHistoryDepth = FMath::Clamp(
        Policy.GhostSourceHistoryDepth, 1, 16);
    NormalizeHistory(History);
}

void UNSMatchPairingComponent::ResetMatch()
{
    History = FNSMatchPairingHistory();
}

void UNSMatchPairingComponent::SetHistory(
    const FNSMatchPairingHistory& NewHistory)
{
    History = NewHistory;
    NormalizeHistory(History);
}

bool UNSMatchPairingComponent::PreviewRound(
    const TArray<int32>& AliveParticipantIndices, const int32 MatchSeed,
    const int32 RoundNumber, const FNSMatchPairingHistory& InputHistory,
    FNSMatchPairingRound& OutRound) const
{
    using namespace NSMatchPairingPrivate;

    OutRound = FNSMatchPairingRound();
    OutRound.MatchSeed = MatchSeed;
    OutRound.RoundNumber = RoundNumber;
    OutRound.AliveParticipants = AliveParticipantIndices;
    OutRound.AliveParticipants.Sort();

    if (RoundNumber <= 0)
    {
        OutRound.FailureReason = TEXT("RoundNumber must be greater than zero.");
        return false;
    }
    if (OutRound.AliveParticipants.Num() < Policy.MinAliveParticipants ||
        OutRound.AliveParticipants.Num() > Policy.MaxAliveParticipants)
    {
        OutRound.FailureReason = FString::Printf(
            TEXT("Alive participant count %d is outside supported range %d..%d."),
            OutRound.AliveParticipants.Num(), Policy.MinAliveParticipants,
            Policy.MaxAliveParticipants);
        return false;
    }

    for (int32 Index = 0; Index < OutRound.AliveParticipants.Num(); ++Index)
    {
        const int32 PlayerIndex = OutRound.AliveParticipants[Index];
        if (PlayerIndex < 0)
        {
            OutRound.FailureReason = TEXT("Alive participant indices must be non-negative.");
            return false;
        }
        if (Index > 0 && OutRound.AliveParticipants[Index - 1] == PlayerIndex)
        {
            OutRound.FailureReason = FString::Printf(
                TEXT("Duplicate alive participant index: %d."), PlayerIndex);
            return false;
        }
    }

    FNSMatchPairingHistory NormalizedHistory = InputHistory;
    NormalizeHistory(NormalizedHistory);

    TArray<FCandidate> Candidates;
    if (OutRound.AliveParticipants.Num() % 2 == 0)
    {
        TArray<TArray<FNSAuthoritativeMatchPairing>> Matchings;
        TArray<FNSAuthoritativeMatchPairing> Working;
        EnumeratePerfectMatchings(OutRound.AliveParticipants, Working, Matchings);
        Candidates.Reserve(Matchings.Num());
        for (TArray<FNSAuthoritativeMatchPairing>& Matching : Matchings)
        {
            FCandidate& Candidate = Candidates.Emplace_GetRef();
            Candidate.Pairings = MoveTemp(Matching);
            ScoreCandidate(Candidate, NormalizedHistory, Policy);
        }
    }
    else
    {
        for (const int32 GhostRecipient : OutRound.AliveParticipants)
        {
            TArray<int32> RealPairParticipants = OutRound.AliveParticipants;
            RealPairParticipants.RemoveSingle(GhostRecipient);

            TArray<TArray<FNSAuthoritativeMatchPairing>> Matchings;
            TArray<FNSAuthoritativeMatchPairing> Working;
            EnumeratePerfectMatchings(RealPairParticipants, Working, Matchings);

            for (const int32 GhostSource : OutRound.AliveParticipants)
            {
                if (GhostSource == GhostRecipient)
                {
                    continue;
                }
                for (const TArray<FNSAuthoritativeMatchPairing>& Matching : Matchings)
                {
                    FCandidate& Candidate = Candidates.Emplace_GetRef();
                    Candidate.Pairings = Matching;
                    FNSAuthoritativeMatchPairing& GhostPairing =
                        Candidate.Pairings.Emplace_GetRef();
                    GhostPairing.PlayerA = GhostRecipient;
                    GhostPairing.PlayerB = INDEX_NONE;
                    GhostPairing.bUsesGhost = true;
                    GhostPairing.GhostSourcePlayerIndex = GhostSource;
                    ScoreCandidate(Candidate, NormalizedHistory, Policy);
                }
            }
        }
    }

    if (Candidates.IsEmpty())
    {
        OutRound.FailureReason = TEXT("No valid pairing candidate was generated.");
        return false;
    }

    int32 BestCandidateIndex = 0;
    for (int32 Index = 1; Index < Candidates.Num(); ++Index)
    {
        if (IsBetter(Candidates[Index], Candidates[BestCandidateIndex]))
        {
            BestCandidateIndex = Index;
        }
    }

    TArray<int32> EqualBestCandidates;
    for (int32 Index = 0; Index < Candidates.Num(); ++Index)
    {
        if (HasSameScore(Candidates[Index], Candidates[BestCandidateIndex]))
        {
            EqualBestCandidates.Add(Index);
        }
    }

    const int32 HistoryScope = static_cast<int32>(
        HashHistory(NormalizedHistory) & MAX_int32);
    FRandomStream TieBreaker(UNSMatchRandomComponent::DeriveSeed(MatchSeed,
        TEXT("authoritative_pairing"), RoundNumber, HistoryScope));
    BestCandidateIndex = EqualBestCandidates[
        TieBreaker.RandRange(0, EqualBestCandidates.Num() - 1)];

    FCandidate& Selected = Candidates[BestCandidateIndex];
    Selected.Pairings.Sort([](const FNSAuthoritativeMatchPairing& A,
        const FNSAuthoritativeMatchPairing& B)
    {
        return A.PlayerA < B.PlayerA;
    });
    OutRound.Pairings = MoveTemp(Selected.Pairings);
    OutRound.ImmediateRematchCount = Selected.ImmediateRealRematches;
    OutRound.bImmediateRematchProtectionRelaxed =
        Policy.bAvoidImmediateRealRematches && Selected.ImmediateRealRematches > 0;
    OutRound.bGhostSourceProtectionRelaxed =
        Policy.bAvoidLastGhostSource && Selected.RepeatedGhostSource > 0;

    FString ValidationError;
    if (!ValidateRound(OutRound, ValidationError))
    {
        OutRound.FailureReason = ValidationError;
        return false;
    }

    OutRound.bSuccess = true;
    UE_LOG(LogNSMatch, Display,
        TEXT("[Pairing] Preview Round=%d Seed=%d Alive=%d Pairs=%d Ghost=%s ImmediateRematches=%d Relaxed=%s"),
        RoundNumber, MatchSeed, OutRound.AliveParticipants.Num(),
        OutRound.Pairings.Num(),
        OutRound.AliveParticipants.Num() % 2 == 1 ? TEXT("true") : TEXT("false"),
        OutRound.ImmediateRematchCount,
        OutRound.bImmediateRematchProtectionRelaxed ? TEXT("true") : TEXT("false"));
    return true;
}

bool UNSMatchPairingComponent::BuildAndCommitRound(
    const TArray<int32>& AliveParticipantIndices, const int32 MatchSeed,
    const int32 RoundNumber, FNSMatchPairingRound& OutRound)
{
    if (!PreviewRound(AliveParticipantIndices, MatchSeed, RoundNumber, History,
        OutRound))
    {
        return false;
    }

    FString CommitError;
    if (!CommitRound(OutRound, CommitError))
    {
        OutRound.bSuccess = false;
        OutRound.FailureReason = CommitError;
        return false;
    }
    return true;
}

bool UNSMatchPairingComponent::CommitRound(
    const FNSMatchPairingRound& PairingRound, FString& OutError)
{
    using namespace NSMatchPairingPrivate;

    if (!ValidateRound(PairingRound, OutError))
    {
        return false;
    }
    if (!PairingRound.bSuccess)
    {
        OutError = TEXT("Cannot commit a pairing result marked unsuccessful.");
        return false;
    }
    if (PairingRound.RoundNumber <= History.LastCommittedRound)
    {
        OutError = FString::Printf(
            TEXT("Round %d cannot be committed after round %d."),
            PairingRound.RoundNumber, History.LastCommittedRound);
        return false;
    }

    for (const FNSAuthoritativeMatchPairing& Pairing : PairingRound.Pairings)
    {
        if (Pairing.bUsesGhost)
        {
            FNSMatchPairingParticipantHistory& Recipient =
                FindOrAddHistory(History, Pairing.PlayerA);
            PushRecent(Recipient.RecentGhostSources,
                Pairing.GhostSourcePlayerIndex, Policy.GhostSourceHistoryDepth);
            ++Recipient.GhostAssignmentCount;
            History.LastGhostRecipientIndex = Pairing.PlayerA;
            History.LastGhostRound = PairingRound.RoundNumber;
            continue;
        }

        FNSMatchPairingParticipantHistory& HistoryA =
            FindOrAddHistory(History, Pairing.PlayerA);
        PushRecent(HistoryA.RecentRealOpponents, Pairing.PlayerB,
            Policy.RealOpponentHistoryDepth);
        // Finding B may grow the array and invalidate a reference to A.
        FNSMatchPairingParticipantHistory& HistoryB =
            FindOrAddHistory(History, Pairing.PlayerB);
        PushRecent(HistoryB.RecentRealOpponents, Pairing.PlayerA,
            Policy.RealOpponentHistoryDepth);
    }
    History.LastCommittedRound = PairingRound.RoundNumber;
    NormalizeHistory(History);
    OutError.Reset();

    UE_LOG(LogNSMatch, Display,
        TEXT("[Pairing] Committed Round=%d PairCount=%d HistoryPlayers=%d"),
        PairingRound.RoundNumber, PairingRound.Pairings.Num(),
        History.Participants.Num());
    return true;
}

bool UNSMatchPairingComponent::ValidateRound(
    const FNSMatchPairingRound& PairingRound, FString& OutError)
{
    if (PairingRound.RoundNumber <= 0)
    {
        OutError = TEXT("Round must be positive.");
        return false;
    }
    TSet<int32> AliveSet;
    for (const int32 PlayerIndex : PairingRound.AliveParticipants)
    {
        if (PlayerIndex < 0 || AliveSet.Contains(PlayerIndex))
        {
            OutError = TEXT("Alive participant list contains an invalid or duplicate index.");
            return false;
        }
        AliveSet.Add(PlayerIndex);
    }
    if (AliveSet.Num() < 2 || AliveSet.Num() > 8)
    {
        OutError = TEXT("Pairing validation supports between two and eight alive participants.");
        return false;
    }
    if (PairingRound.Pairings.Num() != (AliveSet.Num() + 1) / 2)
    {
        OutError = TEXT("Pair count does not cover every alive participant exactly once.");
        return false;
    }

    TSet<int32> AssignedRealParticipants;
    int32 GhostPairCount = 0;
    for (const FNSAuthoritativeMatchPairing& Pairing : PairingRound.Pairings)
    {
        if (!AliveSet.Contains(Pairing.PlayerA) ||
            AssignedRealParticipants.Contains(Pairing.PlayerA))
        {
            OutError = TEXT("PlayerA is invalid, eliminated, or assigned more than once.");
            return false;
        }
        AssignedRealParticipants.Add(Pairing.PlayerA);

        if (Pairing.bUsesGhost)
        {
            ++GhostPairCount;
            if (Pairing.PlayerB != INDEX_NONE ||
                !AliveSet.Contains(Pairing.GhostSourcePlayerIndex) ||
                Pairing.GhostSourcePlayerIndex == Pairing.PlayerA)
            {
                OutError = TEXT("Ghost pairing has an invalid recipient/source contract.");
                return false;
            }
            continue;
        }

        if (!AliveSet.Contains(Pairing.PlayerB) ||
            Pairing.PlayerB == Pairing.PlayerA ||
            AssignedRealParticipants.Contains(Pairing.PlayerB) ||
            Pairing.GhostSourcePlayerIndex != INDEX_NONE)
        {
            OutError = TEXT("Real pairing has an invalid or duplicate participant.");
            return false;
        }
        AssignedRealParticipants.Add(Pairing.PlayerB);
    }

    const int32 ExpectedGhostPairs = AliveSet.Num() % 2;
    if (GhostPairCount != ExpectedGhostPairs ||
        AssignedRealParticipants.Num() != AliveSet.Num())
    {
        OutError = TEXT("Ghost parity or real participant coverage is invalid.");
        return false;
    }

    OutError.Reset();
    return true;
}

void UNSMatchPairingComponent::NormalizeHistory(
    FNSMatchPairingHistory& InOutHistory) const
{
    InOutHistory.Participants.RemoveAll(
        [](const FNSMatchPairingParticipantHistory& Entry)
        {
            return Entry.PlayerIndex < 0;
        });
    InOutHistory.Participants.Sort(
        [](const FNSMatchPairingParticipantHistory& A,
            const FNSMatchPairingParticipantHistory& B)
        {
            return A.PlayerIndex < B.PlayerIndex;
        });

    for (int32 Index = InOutHistory.Participants.Num() - 1; Index > 0; --Index)
    {
        if (InOutHistory.Participants[Index - 1].PlayerIndex ==
            InOutHistory.Participants[Index].PlayerIndex)
        {
            InOutHistory.Participants.RemoveAt(Index, 1, EAllowShrinking::No);
        }
    }

    for (FNSMatchPairingParticipantHistory& Entry : InOutHistory.Participants)
    {
        Entry.RecentRealOpponents.RemoveAll(
            [](const int32 PlayerIndex) { return PlayerIndex < 0; });
        Entry.RecentGhostSources.RemoveAll(
            [](const int32 PlayerIndex) { return PlayerIndex < 0; });
        if (Entry.RecentRealOpponents.Num() > Policy.RealOpponentHistoryDepth)
        {
            Entry.RecentRealOpponents.SetNum(
                Policy.RealOpponentHistoryDepth, EAllowShrinking::No);
        }
        if (Entry.RecentGhostSources.Num() > Policy.GhostSourceHistoryDepth)
        {
            Entry.RecentGhostSources.SetNum(
                Policy.GhostSourceHistoryDepth, EAllowShrinking::No);
        }
        Entry.GhostAssignmentCount = FMath::Max(0, Entry.GhostAssignmentCount);
    }
}
