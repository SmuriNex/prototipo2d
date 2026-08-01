#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Units/NSBoardUnit.h"
#include "NSBoardStateComponent.generated.h"

class ANSBoardField;

UCLASS(ClassGroup=(Board), meta=(BlueprintSpawnableComponent))
class MEUPROJETO_API UNSBoardStateComponent : public UActorComponent
{
    GENERATED_BODY()

public:
    UNSBoardStateComponent();

    bool IsValidCell(int32 Row, int32 Column) const;
    bool IsPlayerCell(int32 Row, int32 Column) const;
    bool IsEnemyCell(int32 Row, int32 Column) const;
    bool IsCellFree(int32 Row, int32 Column) const;
    bool RegisterUnit(ANSBoardUnit* Unit, bool bAllowSoldierFormation = false);
    void UnregisterUnit(ANSBoardUnit* Unit);
    bool MoveUnit(ANSBoardUnit* Unit, int32 NewRow, int32 NewColumn);
    ANSBoardUnit* FindUnitAt(int32 Row, int32 Column, ENSBoardUnitTeam Team) const;
    void GetUnitsAt(int32 Row, int32 Column, TArray<ANSBoardUnit*>& OutUnits) const;
    void GetAllUnits(TArray<ANSBoardUnit*>& OutUnits) const;
    int32 CountUnits(ENSBoardUnitTeam Team, ENSBoardUnitKind Kind) const;
    bool RegisterField(ANSBoardField* Field, bool bCombatSnapshot = false);
    void UnregisterField(ANSBoardField* Field);
    ANSBoardField* FindFieldAt(int32 Row, int32 Column) const;
    void GetFields(TArray<ANSBoardField*>& OutFields) const;
    int32 CountFieldsOwnedBy(ENSBoardUnitTeam Team) const;
    bool MoveField(ANSBoardField* Field, int32 NewRow, int32 NewColumn);
    void ResetState();

private:
    void CompactInvalidUnits();
    TArray<TWeakObjectPtr<ANSBoardUnit>> RegisteredUnits;
    TArray<TWeakObjectPtr<ANSBoardField>> RegisteredFields;
};
