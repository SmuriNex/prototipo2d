#pragma once

#include "CoreMinimal.h"
#include "Cards/NSCardTypes.h"
#include "Components/ActorComponent.h"
#include "NSCardActionComponent.generated.h"

class UNSDeckComponent;
class ANSBoardUnit;

UCLASS(ClassGroup=(Cards), meta=(BlueprintSpawnableComponent))
class MEUPROJETO_API UNSCardActionComponent : public UActorComponent
{
    GENERATED_BODY()
public:
    UNSCardActionComponent();
    void Initialize(UNSDeckComponent* InDeck);
    bool TryDeployWarrior(int32 HandIndex, int32 Row, int32 Column, FString& OutMessage);
    bool TryPlaySupport(int32 HandIndex, ANSBoardUnit* TargetUnit, FString& OutMessage);
    bool TrySellHandCard(int32 HandIndex, FString& OutMessage);
    bool TryMergeHand(int32 SourceIndex, int32 TargetIndex, FString& OutMessage);
    bool TryMergeIntoUnit(int32 SourceIndex, ANSBoardUnit* TargetUnit, FString& OutMessage);
    bool TryMergeUnits(ANSBoardUnit* SourceUnit, ANSBoardUnit* TargetUnit,
        FString& OutMessage);
    bool TryChooseHandSpecialization(int32 HandIndex, FName SpecializationId,
        FString& OutMessage);
    bool TryChooseUnitSpecialization(ANSBoardUnit* Unit, FName SpecializationId,
        FString& OutMessage);
    bool TryReposition(ANSBoardUnit* Unit, int32 NewRow, int32 NewColumn, FString& OutMessage);
    bool TryUpgradeBase(FString& OutMessage);
    bool TrySellUnit(ANSBoardUnit* Unit, FString& OutMessage);
    int32 CalculateSaleValue(const FGuid& InstanceId) const;
    float GetPendingNextWarriorAttackMultiplier() const
    { return PendingPermanentWarriorBuff.Modifiers.AttackMultiplier; }
private:
    bool ValidateLocalAction(FString& OutMessage) const;
    UPROPERTY() TObjectPtr<UNSDeckComponent> Deck;
    FNSBuffInstance PendingPermanentWarriorBuff;
};
