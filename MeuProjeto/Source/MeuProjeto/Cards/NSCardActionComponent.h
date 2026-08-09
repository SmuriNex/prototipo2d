#pragma once

#include "CoreMinimal.h"
#include "Cards/NSCardTypes.h"
#include "Components/ActorComponent.h"
#include "NSCardActionComponent.generated.h"

class UNSDeckComponent;
class ANSBoardField;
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
    bool TryPlaceField(int32 HandIndex, int32 Row, int32 Column, FString& OutMessage);
    bool TrySellHandCard(int32 HandIndex, FString& OutMessage);
    bool TryMergeHand(int32 SourceIndex, int32 TargetIndex, FString& OutMessage);
    bool TryMergeIntoUnit(int32 SourceIndex, ANSBoardUnit* TargetUnit, FString& OutMessage);
    bool TryMergeIntoField(int32 SourceIndex, ANSBoardField* TargetField, FString& OutMessage);
    bool TryChooseHandSpecialization(int32 HandIndex, FName SpecializationId,
        FString& OutMessage);
    bool TryChooseUnitSpecialization(ANSBoardUnit* Unit, FName SpecializationId,
        FString& OutMessage);
    bool TryReposition(ANSBoardUnit* Unit, int32 NewRow, int32 NewColumn, FString& OutMessage);
    bool TryRepositionField(ANSBoardField* Field, int32 NewRow, int32 NewColumn,
        FString& OutMessage);
    bool TryUpgradeBase(FString& OutMessage);
    bool TrySellUnit(ANSBoardUnit* Unit, FString& OutMessage);
    bool TrySellField(ANSBoardField* Field, FString& OutMessage);
    bool TryAssignChampion(ANSBoardUnit* Unit, FString& OutMessage);
    int32 CalculateSaleValue(const FGuid& InstanceId) const;
    float GetPendingNextWarriorAttackMultiplier() const
    { return PendingPermanentWarriorBuff.Modifiers.AttackMultiplier; }
private:
    UPROPERTY() TObjectPtr<UNSDeckComponent> Deck;
    FNSBuffInstance PendingPermanentWarriorBuff;
};
