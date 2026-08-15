#include "Match/NSMatchRandomComponent.h"

#include "MeuProjeto.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

UNSMatchRandomComponent::UNSMatchRandomComponent()
{
    PrimaryComponentTick.bCanEverTick = false;
}

int32 UNSMatchRandomComponent::InitializeMatch(const int32 RequestedSeed)
{
    int32 ResolvedSeed = RequestedSeed;
    if (ResolvedSeed == 0)
    {
        FParse::Value(FCommandLine::Get(), TEXT("MatchSeed="), ResolvedSeed);
    }
    if (ResolvedSeed == 0)
    {
        const uint64 Ticks = static_cast<uint64>(FDateTime::UtcNow().GetTicks());
        ResolvedSeed = static_cast<int32>((Ticks ^ (Ticks >> 32)) & MAX_int32);
    }
    if (ResolvedSeed == 0) ResolvedSeed = 1;

    MatchSeed = ResolvedSeed;
    StatefulStreams.Reset();
    bInitialized = true;
    UE_LOG(LogNSMatch, Display, TEXT("[Match] SeedInitialized=%d Source=%s"),
        MatchSeed, RequestedSeed != 0 || FParse::Param(FCommandLine::Get(), TEXT("MatchSeed"))
            ? TEXT("requested") : TEXT("generated"));
    return MatchSeed;
}

void UNSMatchRandomComponent::ResetMatch()
{
    MatchSeed = 0;
    StatefulStreams.Reset();
    bInitialized = false;
}

int32 UNSMatchRandomComponent::DeriveSeed(const int32 BaseSeed, const FName Domain,
    const int32 ScopeA, const int32 ScopeB)
{
    uint32 Hash = GetTypeHash(BaseSeed);
    Hash = HashCombine(Hash, FCrc::StrCrc32(*Domain.ToString()));
    Hash = HashCombine(Hash, GetTypeHash(ScopeA));
    Hash = HashCombine(Hash, GetTypeHash(ScopeB));
    return static_cast<int32>(Hash == 0 ? 1u : Hash & MAX_int32);
}

FRandomStream UNSMatchRandomComponent::MakeScopedStream(const FName Domain,
    const int32 ScopeA, const int32 ScopeB) const
{
    return FRandomStream(DeriveSeed(MatchSeed == 0 ? 1 : MatchSeed, Domain, ScopeA, ScopeB));
}

FRandomStream& UNSMatchRandomComponent::FindOrCreateStream(const FName Domain)
{
    if (FRandomStream* Existing = StatefulStreams.Find(Domain)) return *Existing;
    return StatefulStreams.Add(Domain, MakeScopedStream(Domain));
}

int32 UNSMatchRandomComponent::RandRange(const FName Domain, const int32 MinInclusive,
    const int32 MaxInclusive)
{
    return FindOrCreateStream(Domain).RandRange(MinInclusive, MaxInclusive);
}

float UNSMatchRandomComponent::FRandRange(const FName Domain, const float MinInclusive,
    const float MaxInclusive)
{
    return FindOrCreateStream(Domain).FRandRange(MinInclusive, MaxInclusive);
}

bool UNSMatchRandomComponent::RandBool(const FName Domain)
{
    return FindOrCreateStream(Domain).FRand() < 0.5f;
}
