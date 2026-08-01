#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Strategy/NSWarSystemsTypes.h"
#include "NSBotStrategyDirector.generated.h"

struct FNSPersistentPlayerBoardState;

UCLASS(ClassGroup=(Strategy), meta=(BlueprintSpawnableComponent))
class MEUPROJETO_API UNSBotStrategyDirector : public UActorComponent
{
    GENERATED_BODY()
public:
    UNSBotStrategyDirector();
    FName ChooseDirective(const TArray<FNSWarCouncilDirective>& Options,
        const FNSPersistentPlayerBoardState& Board, int32 Gold) const;
    FName ChooseSpecialization(const FNSCardDefinition& Warrior,
        const FNSPersistentPlayerBoardState& Board) const;
    int32 ChooseMarketOffer(const TArray<FNSWarMarketOffer>& Offers,
        const FNSPersistentPlayerBoardState& Board, int32 Gold) const;
    FName ChooseRecruitmentFocus(const FNSPersistentPlayerBoardState& Board) const;
};
