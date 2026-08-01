#include "Board/NSBoardStateComponent.h"

#include "Board/NSBoardGrid.h"
#include "Board/NSBoardField.h"

UNSBoardStateComponent::UNSBoardStateComponent()
{
    PrimaryComponentTick.bCanEverTick = false;
}

bool UNSBoardStateComponent::IsValidCell(const int32 Row, const int32 Column) const
{
    return Row >= 0 && Row < NSBoardGrid::Rows &&
        Column >= 0 && Column < NSBoardGrid::TotalColumns;
}

bool UNSBoardStateComponent::IsPlayerCell(const int32 Row, const int32 Column) const
{
    return IsValidCell(Row, Column) && Column < NSBoardGrid::PlayerColumns;
}

bool UNSBoardStateComponent::IsEnemyCell(const int32 Row, const int32 Column) const
{
    return IsValidCell(Row, Column) && Column >= NSBoardGrid::PlayerColumns;
}

bool UNSBoardStateComponent::IsCellFree(const int32 Row, const int32 Column) const
{
    if (!IsValidCell(Row, Column)) return false;
    if (FindFieldAt(Row, Column)) return false;
    for (const TWeakObjectPtr<ANSBoardUnit>& Entry : RegisteredUnits)
    {
        const ANSBoardUnit* Unit = Entry.Get();
        if (Unit && Unit->GetGridRow() == Row && Unit->GetGridColumn() == Column)
            return false;
    }
    return true;
}

bool UNSBoardStateComponent::RegisterField(ANSBoardField* Field, const bool bCombatSnapshot)
{
    if (!IsValid(Field) || !IsValidCell(Field->GetGridRow(), Field->GetGridColumn()) ||
        !IsCellFree(Field->GetGridRow(), Field->GetGridColumn())) return false;
    const bool bPlayerOwned = Field->GetOwningTeam() == ENSBoardUnitTeam::Player;
    const bool bExpectedPlayerSide = Field->IsOffensiveMagic() ? !bPlayerOwned : bPlayerOwned;
    if (!bCombatSnapshot &&
        IsPlayerCell(Field->GetGridRow(), Field->GetGridColumn()) != bExpectedPlayerSide)
        return false;
    RegisteredFields.Add(Field);
    return true;
}

void UNSBoardStateComponent::UnregisterField(ANSBoardField* Field)
{
    RegisteredFields.RemoveAll([Field](const TWeakObjectPtr<ANSBoardField>& Entry)
    { return !Entry.IsValid() || Entry.Get() == Field; });
}

ANSBoardField* UNSBoardStateComponent::FindFieldAt(const int32 Row, const int32 Column) const
{
    for (const TWeakObjectPtr<ANSBoardField>& Entry : RegisteredFields)
        if (ANSBoardField* Field = Entry.Get(); Field && Field->GetGridRow() == Row && Field->GetGridColumn() == Column)
            return Field;
    return nullptr;
}

void UNSBoardStateComponent::GetFields(TArray<ANSBoardField*>& OutFields) const
{
    OutFields.Reset();
    for (const TWeakObjectPtr<ANSBoardField>& Entry : RegisteredFields)
        if (ANSBoardField* Field = Entry.Get()) OutFields.Add(Field);
}

int32 UNSBoardStateComponent::CountFieldsOwnedBy(const ENSBoardUnitTeam Team) const
{
    int32 Count = 0;
    for (const TWeakObjectPtr<ANSBoardField>& Entry : RegisteredFields)
        if (const ANSBoardField* Field = Entry.Get(); Field && Field->GetOwningTeam() == Team)
            ++Count;
    return Count;
}

bool UNSBoardStateComponent::MoveField(ANSBoardField* Field, const int32 NewRow,
    const int32 NewColumn)
{
    if (!IsValid(Field) || !IsPlayerCell(NewRow, NewColumn) ||
        !IsCellFree(NewRow, NewColumn) ||
        !RegisteredFields.ContainsByPredicate([Field](const TWeakObjectPtr<ANSBoardField>& Entry)
        { return Entry.Get() == Field; }))
        return false;
    Field->SetGridCell(NewRow, NewColumn);
    return true;
}

bool UNSBoardStateComponent::RegisterUnit(ANSBoardUnit* Unit, const bool bAllowSoldierFormation)
{
    if (!IsValid(Unit) || !IsValidCell(Unit->GetGridRow(), Unit->GetGridColumn())) return false;
    if (RegisteredUnits.ContainsByPredicate([Unit](const TWeakObjectPtr<ANSBoardUnit>& Entry)
        { return Entry.Get() == Unit; })) return true;
    if (!IsCellFree(Unit->GetGridRow(), Unit->GetGridColumn()))
    {
        if (!bAllowSoldierFormation || Unit->GetUnitKind() != ENSBoardUnitKind::Soldier)
            return false;
        TArray<ANSBoardUnit*> Occupants;
        GetUnitsAt(Unit->GetGridRow(), Unit->GetGridColumn(), Occupants);
        for (const ANSBoardUnit* Occupant : Occupants)
            if (!Occupant || Occupant->GetUnitKind() != ENSBoardUnitKind::Soldier ||
                Occupant->GetUnitTeam() != Unit->GetUnitTeam()) return false;
    }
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
    if (!IsValid(Unit) || !IsPlayerCell(NewRow, NewColumn) || !IsCellFree(NewRow, NewColumn))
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
    RegisteredFields.Reset();
}

void UNSBoardStateComponent::CompactInvalidUnits()
{
    RegisteredUnits.RemoveAll([](const TWeakObjectPtr<ANSBoardUnit>& Entry) { return !Entry.IsValid(); });
}
