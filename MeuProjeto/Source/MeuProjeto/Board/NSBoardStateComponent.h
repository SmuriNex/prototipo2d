#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Units/NSBoardUnit.h"
#include "NSBoardStateComponent.generated.h"


UCLASS(ClassGroup=(Board), meta=(BlueprintSpawnableComponent))
class MEUPROJETO_API UNSBoardStateComponent : public UActorComponent
{
    GENERATED_BODY()

public:
    UNSBoardStateComponent();

    bool IsValidCell(int32 Row, int32 Column) const;
    bool IsPlayerCell(int32 Row, int32 Column) const;
    bool IsEnemyCell(int32 Row, int32 Column) const;
    bool IsCellOccupied(int32 Row, int32 Column,
        const ANSBoardUnit* IgnoredUnit = nullptr) const;
    bool IsCellFree(int32 Row, int32 Column) const;
    /**
     * Single authority for spatial placement. UI may ask this question, but
     * only BoardState decides side ownership and whether a cell can host the
     * requested logical unit. Soldier formations are the sole supported shared
     * occupancy and must remain same-team soldiers.
     */
    bool CanPlaceUnit(int32 Row, int32 Column, ENSBoardUnitTeam Team,
        ENSBoardUnitKind Kind, bool bAllowSoldierFormation = false,
        const ANSBoardUnit* IgnoredUnit = nullptr) const;
    bool RegisterUnit(ANSBoardUnit* Unit, bool bAllowSoldierFormation = false);
    void UnregisterUnit(ANSBoardUnit* Unit);
    bool MoveUnit(ANSBoardUnit* Unit, int32 NewRow, int32 NewColumn);
    ANSBoardUnit* FindUnitAt(int32 Row, int32 Column, ENSBoardUnitTeam Team) const;
    void GetUnitsAt(int32 Row, int32 Column, TArray<ANSBoardUnit*>& OutUnits) const;
    void GetCellOccupants(int32 Row, int32 Column,
        TArray<ANSBoardUnit*>& OutUnits) const { GetUnitsAt(Row, Column, OutUnits); }
    void GetAllUnits(TArray<ANSBoardUnit*>& OutUnits) const;
    int32 CountUnits(ENSBoardUnitTeam Team, ENSBoardUnitKind Kind) const;
    // Exposes weak-slot growth to lifecycle automation without granting
    // mutation access to the board registry.
    int32 GetRegisteredUnitSlotCountForTest() const
        { return RegisteredUnits.Num(); }
    void ResetState();

private:
    void CompactInvalidUnits();
    TArray<TWeakObjectPtr<ANSBoardUnit>> RegisteredUnits;
};
