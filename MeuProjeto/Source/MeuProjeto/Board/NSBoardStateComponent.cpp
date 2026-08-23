#include "Board/NSBoardStateComponent.h"

#include "Board/NSBoardGrid.h"

UNSBoardStateComponent::UNSBoardStateComponent()
{
    PrimaryComponentTick.bCanEverTick = false;
}

bool UNSBoardStateComponent::IsValidCell(const int32 Row, const int32 Column) const
{
    return NSBoardGrid::IsValidCell(Row, Column);
}

bool UNSBoardStateComponent::IsPlayerCell(const int32 Row, const int32 Column) const
{
    return NSBoardGrid::IsPlayerCell(Row, Column);
}

bool UNSBoardStateComponent::IsEnemyCell(const int32 Row, const int32 Column) const
{
    return NSBoardGrid::IsEnemyCell(Row, Column);
}

bool UNSBoardStateComponent::IsCellOccupied(const int32 Row, const int32 Column,
    const ANSBoardUnit* IgnoredUnit) const
{
    if (!IsValidCell(Row, Column)) return false;
    for (const TWeakObjectPtr<ANSBoardUnit>& Entry : RegisteredUnits)
    {
        const ANSBoardUnit* Unit = Entry.Get();
        if (Unit && Unit != IgnoredUnit && Unit->GetGridRow() == Row &&
            Unit->GetGridColumn() == Column)
            return true;
    }
    return false;
}

bool UNSBoardStateComponent::IsCellFree(const int32 Row, const int32 Column) const
{
    return IsValidCell(Row, Column) && !IsCellOccupied(Row, Column);
}

bool UNSBoardStateComponent::CanPlaceUnit(const int32 Row, const int32 Column,
    const ENSBoardUnitTeam Team, const ENSBoardUnitKind Kind,
    const bool bAllowSoldierFormation, const ANSBoardUnit* IgnoredUnit) const
{
    const bool bCorrectSide = Team == ENSBoardUnitTeam::Player
        ? IsPlayerCell(Row, Column) : IsEnemyCell(Row, Column);
    if (!bCorrectSide)
    {
        return false;
    }

    TArray<ANSBoardUnit*> Occupants;
    GetUnitsAt(Row, Column, Occupants);
    Occupants.RemoveAll([IgnoredUnit](const ANSBoardUnit* Entry)
    {
        return !Entry || Entry == IgnoredUnit;
    });
    if (Occupants.IsEmpty())
    {
        return true;
    }

    if (!bAllowSoldierFormation || Kind != ENSBoardUnitKind::Soldier)
    {
        return false;
    }
    for (const ANSBoardUnit* Occupant : Occupants)
    {
        if (Occupant->GetUnitKind() != ENSBoardUnitKind::Soldier ||
            Occupant->GetUnitTeam() != Team)
        {
            return false;
        }
    }
    return true;
}

bool UNSBoardStateComponent::RegisterUnit(ANSBoardUnit* Unit, const bool bAllowSoldierFormation)
{
    if (!IsValid(Unit) || !IsValidCell(Unit->GetGridRow(), Unit->GetGridColumn())) return false;
    if (RegisteredUnits.ContainsByPredicate([Unit](const TWeakObjectPtr<ANSBoardUnit>& Entry)
        { return Entry.Get() == Unit; })) return true;
    if (!CanPlaceUnit(Unit->GetGridRow(), Unit->GetGridColumn(), Unit->GetUnitTeam(),
        Unit->GetUnitKind(), bAllowSoldierFormation)) return false;
    RegisteredUnits.Add(Unit);
    return true;
}

void UNSBoardStateComponent::UnregisterUnit(ANSBoardUnit* Unit)
{
    RegisteredUnits.RemoveAll([Unit](const TWeakObjectPtr<ANSBoardUnit>& Entry)
    {
        return !Entry.IsValid() || Entry.Get() == Unit;
    });
}

bool UNSBoardStateComponent::MoveUnit(ANSBoardUnit* Unit, const int32 NewRow, const int32 NewColumn)
{
    if (!IsValid(Unit) || !CanPlaceUnit(NewRow, NewColumn, Unit->GetUnitTeam(),
        Unit->GetUnitKind(), false, Unit))
        return false;
    Unit->SetGridCell(NewRow, NewColumn);
    return true;
}

ANSBoardUnit* UNSBoardStateComponent::FindUnitAt(const int32 Row, const int32 Column,
    const ENSBoardUnitTeam Team) const
{
    for (const TWeakObjectPtr<ANSBoardUnit>& Entry : RegisteredUnits)
    {
        ANSBoardUnit* Unit = Entry.Get();
        if (Unit && Unit->GetUnitTeam() == Team && Unit->GetGridRow() == Row &&
            Unit->GetGridColumn() == Column) return Unit;
    }
    return nullptr;
}

void UNSBoardStateComponent::GetUnitsAt(const int32 Row, const int32 Column,
    TArray<ANSBoardUnit*>& OutUnits) const
{
    OutUnits.Reset();
    for (const TWeakObjectPtr<ANSBoardUnit>& Entry : RegisteredUnits)
    {
        ANSBoardUnit* Unit = Entry.Get();
        if (Unit && Unit->GetGridRow() == Row && Unit->GetGridColumn() == Column) OutUnits.Add(Unit);
    }
}

void UNSBoardStateComponent::GetAllUnits(TArray<ANSBoardUnit*>& OutUnits) const
{
    OutUnits.Reset();
    for (const TWeakObjectPtr<ANSBoardUnit>& Entry : RegisteredUnits)
        if (ANSBoardUnit* Unit = Entry.Get()) OutUnits.Add(Unit);
}

int32 UNSBoardStateComponent::CountUnits(const ENSBoardUnitTeam Team,
    const ENSBoardUnitKind Kind) const
{
    int32 Count = 0;
    for (const TWeakObjectPtr<ANSBoardUnit>& Entry : RegisteredUnits)
        if (const ANSBoardUnit* Unit = Entry.Get(); Unit && Unit->GetUnitTeam() == Team &&
            Unit->GetUnitKind() == Kind) ++Count;
    return Count;
}

void UNSBoardStateComponent::ResetState()
{
    RegisteredUnits.Reset();
}

void UNSBoardStateComponent::CompactInvalidUnits()
{
    RegisteredUnits.RemoveAll([](const TWeakObjectPtr<ANSBoardUnit>& Entry) { return !Entry.IsValid(); });
}
