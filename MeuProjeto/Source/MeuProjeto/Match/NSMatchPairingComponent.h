#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "NSMatchPairingComponent.generated.h"

/**
 * Historico por participante. Os arrays usam a ordem mais recente primeiro.
 * Ghost e adversario real permanecem separados porque um Ghost e apenas uma
 * copia isolada e nao representa uma segunda luta para o jogador-fonte.
 */
USTRUCT(BlueprintType)
struct MEUPROJETO_API FNSMatchPairingParticipantHistory
{
    GENERATED_BODY()

    UPROPERTY(BlueprintReadOnly, Category="Match|Pairing")
    int32 PlayerIndex = INDEX_NONE;

    UPROPERTY(BlueprintReadOnly, Category="Match|Pairing")
    TArray<int32> RecentRealOpponents;

    UPROPERTY(BlueprintReadOnly, Category="Match|Pairing")
    TArray<int32> RecentGhostSources;

    UPROPERTY(BlueprintReadOnly, Category="Match|Pairing")
    int32 GhostAssignmentCount = 0;
};

USTRUCT(BlueprintType)
struct MEUPROJETO_API FNSMatchPairingHistory
{
    GENERATED_BODY()

    UPROPERTY(BlueprintReadOnly, Category="Match|Pairing")
    TArray<FNSMatchPairingParticipantHistory> Participants;

    UPROPERTY(BlueprintReadOnly, Category="Match|Pairing")
    int32 LastGhostRecipientIndex = INDEX_NONE;

    UPROPERTY(BlueprintReadOnly, Category="Match|Pairing")
    int32 LastGhostRound = INDEX_NONE;

    UPROPERTY(BlueprintReadOnly, Category="Match|Pairing")
    int32 LastCommittedRound = INDEX_NONE;
};

/** Um combate real-real ou real-Ghost. PlayerB nao existe no combate Ghost. */
USTRUCT(BlueprintType)
struct MEUPROJETO_API FNSAuthoritativeMatchPairing
{
    GENERATED_BODY()

    UPROPERTY(BlueprintReadOnly, Category="Match|Pairing")
    int32 PlayerA = INDEX_NONE;

    UPROPERTY(BlueprintReadOnly, Category="Match|Pairing")
    int32 PlayerB = INDEX_NONE;

    UPROPERTY(BlueprintReadOnly, Category="Match|Pairing")
    bool bUsesGhost = false;

    /** Fonte viva cujo snapshot sera copiado para uma instancia isolada. */
    UPROPERTY(BlueprintReadOnly, Category="Match|Pairing")
    int32 GhostSourcePlayerIndex = INDEX_NONE;

    bool ContainsRealParticipant(int32 PlayerIndex) const;
    int32 GetRealOpponent(int32 PlayerIndex) const;
};

USTRUCT(BlueprintType)
struct MEUPROJETO_API FNSMatchPairingRound
{
    GENERATED_BODY()

    UPROPERTY(BlueprintReadOnly, Category="Match|Pairing")
    bool bSuccess = false;

    UPROPERTY(BlueprintReadOnly, Category="Match|Pairing")
    int32 RoundNumber = 0;

    UPROPERTY(BlueprintReadOnly, Category="Match|Pairing")
    int32 MatchSeed = 0;

    UPROPERTY(BlueprintReadOnly, Category="Match|Pairing")
    TArray<int32> AliveParticipants;

    UPROPERTY(BlueprintReadOnly, Category="Match|Pairing")
    TArray<FNSAuthoritativeMatchPairing> Pairings;

    /** Verdadeiro somente quando ao menos um rematch imediato era inevitavel. */
    UPROPERTY(BlueprintReadOnly, Category="Match|Pairing")
    bool bImmediateRematchProtectionRelaxed = false;

    UPROPERTY(BlueprintReadOnly, Category="Match|Pairing")
    int32 ImmediateRematchCount = 0;

    UPROPERTY(BlueprintReadOnly, Category="Match|Pairing")
    bool bGhostSourceProtectionRelaxed = false;

    UPROPERTY(BlueprintReadOnly, Category="Match|Pairing")
    FString FailureReason;

    const FNSAuthoritativeMatchPairing* FindForRealParticipant(int32 PlayerIndex) const;
};

/**
 * Politica TECNICA PROVISORIA / DESIGN PENDING.
 *
 * Os defaults atendem a Fase 7C, mas ficam centralizados e configuraveis para
 * que Game Design possa ajustar profundidade/diversidade sem reescrever o
 * algoritmo ou espalhar regras pelo GameMode.
 */
USTRUCT(BlueprintType)
struct MEUPROJETO_API FNSMatchPairingPolicy
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Match|Pairing",
        meta=(ClampMin="2", ClampMax="8"))
    int32 MinAliveParticipants = 2;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Match|Pairing",
        meta=(ClampMin="2", ClampMax="8"))
    int32 MaxAliveParticipants = 8;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Match|Pairing",
        meta=(ClampMin="1", ClampMax="16"))
    int32 RealOpponentHistoryDepth = 4;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Match|Pairing",
        meta=(ClampMin="1", ClampMax="16"))
    int32 GhostSourceHistoryDepth = 4;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Match|Pairing")
    bool bAvoidImmediateRealRematches = true;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Match|Pairing")
    bool bPreferHistoricalRealOpponentDiversity = true;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Match|Pairing")
    bool bAvoidLastGhostSource = true;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Match|Pairing")
    bool bPreferHistoricalGhostSourceDiversity = true;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Match|Pairing")
    bool bRotateGhostRecipient = true;
};

/**
 * Pareamento autoritativo, deterministico e independente de apresentacao.
 * Recebe exclusivamente os indices vivos; eliminados nunca sao inferidos pela
 * UI. Com quantidade impar, exatamente um real enfrenta uma copia Ghost cuja
 * fonte continua participante de seu proprio combate normal.
 */
UCLASS(ClassGroup=(Match), meta=(BlueprintSpawnableComponent))
class MEUPROJETO_API UNSMatchPairingComponent : public UActorComponent
{
    GENERATED_BODY()

public:
    UNSMatchPairingComponent();

    void Configure(const FNSMatchPairingPolicy& NewPolicy);
    void ResetMatch();
    void SetHistory(const FNSMatchPairingHistory& NewHistory);

    const FNSMatchPairingPolicy& GetPolicy() const { return Policy; }
    const FNSMatchPairingHistory& GetHistory() const { return History; }

    /** Gera sem mutar estado: mesma seed/round/history produz o mesmo resultado. */
    bool PreviewRound(const TArray<int32>& AliveParticipantIndices,
        int32 MatchSeed, int32 RoundNumber,
        const FNSMatchPairingHistory& InputHistory,
        FNSMatchPairingRound& OutRound) const;

    /** Usa o historico interno e o atualiza somente depois de resultado valido. */
    bool BuildAndCommitRound(const TArray<int32>& AliveParticipantIndices,
        int32 MatchSeed, int32 RoundNumber, FNSMatchPairingRound& OutRound);

    /** Permite ao GameMode separar geracao e commit em transacoes autoritativas. */
    bool CommitRound(const FNSMatchPairingRound& PairingRound, FString& OutError);

    static bool ValidateRound(const FNSMatchPairingRound& PairingRound,
        FString& OutError);

private:
    void NormalizeHistory(FNSMatchPairingHistory& InOutHistory) const;

    UPROPERTY(EditAnywhere, Category="Match|Pairing")
    FNSMatchPairingPolicy Policy;

    UPROPERTY(VisibleInstanceOnly, Category="Match|Pairing")
    FNSMatchPairingHistory History;
};
