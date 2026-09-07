#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Strategy/NSStrategicGameplayTypes.h"
#include "NSFractureComponent.generated.h"

/** Sorteio autoritativo e determinístico das três casas individuais. */
UCLASS(ClassGroup=(Strategy), meta=(BlueprintSpawnableComponent))
class MEUPROJETO_API UNSFractureComponent : public UActorComponent
{
    GENERATED_BODY()

public:
    UNSFractureComponent();

    bool MarkWarning(FNSFracturePlayerState& State, int32 Round) const;
    bool ActivateForPlayer(int32 PlayerIndex, int32 MatchSeed, int32 Round,
        FNSFracturePlayerState& InOutState, FString& OutMessage) const;
    bool ValidateState(const FNSFracturePlayerState& State,
        FString* OutReason = nullptr) const;

    static bool IsEligibleWarriorCell(int32 Row, int32 Column);
    static const FNSFractureCellState* FindCell(
        const FNSFracturePlayerState& State, int32 Row, int32 Column);
};
