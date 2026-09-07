#include "Strategy/NSFractureComponent.h"

#include "Board/NSBoardGrid.h"
#include "Engine/GameInstance.h"
#include "Match/NSMatchRandomComponent.h"
#include "MeuProjeto.h"
#include "Strategy/NSFractureCatalogSubsystem.h"

namespace NSFracture
{
    template <typename TValue>
    void DeterministicShuffle(TArray<TValue>& Values, FRandomStream& Stream)
    {
        for (int32 Index = Values.Num() - 1; Index > 0; --Index)
        {
            const int32 SwapIndex = Stream.RandRange(0, Index);
            if (Index != SwapIndex) Values.Swap(Index, SwapIndex);
        }
    }
}

UNSFractureComponent::UNSFractureComponent()
{
    PrimaryComponentTick.bCanEverTick = false;
}

bool UNSFractureComponent::MarkWarning(FNSFracturePlayerState& State,
    const int32 Round) const
{
    if (Round < 1 || State.bActive) return false;
    State.bWarningSeen = true;
    State.WarningRound = Round;
    return true;
}

bool UNSFractureComponent::ActivateForPlayer(const int32 PlayerIndex,
    const int32 MatchSeed, const int32 Round, FNSFracturePlayerState& InOutState,
    FString& OutMessage) const
{
    if (InOutState.bActive)
    {
        OutMessage = TEXT("A Fratura deste participante já foi sorteada.");
        return ValidateState(InOutState);
    }
    const UGameInstance* GameInstance = GetWorld() ? GetWorld()->GetGameInstance() : nullptr;
    const UNSFractureCatalogSubsystem* Catalog = GameInstance
        ? GameInstance->GetSubsystem<UNSFractureCatalogSubsystem>() : nullptr;
    if (PlayerIndex < 0 || MatchSeed == 0 || Round < 1 || !Catalog || !Catalog->IsValid())
    {
        OutMessage = TEXT("Parâmetros ou catálogo inválidos para ativar a Fratura.");
        return false;
    }

    TArray<FIntPoint> EligibleCells;
    for (int32 Row = 0; Row < NSBoardGrid::Rows; ++Row)
        for (int32 Column = 0; Column < NSBoardGrid::PlayerColumns; ++Column)
            if (IsEligibleWarriorCell(Row, Column)) EligibleCells.Emplace(Row, Column);
    TArray<FNSFractureBonusDefinition> Bonuses;
    Catalog->GetAllBonuses(Bonuses);
    if (EligibleCells.Num() < 3 || Bonuses.Num() != 8)
    {
        OutMessage = TEXT("Não há casas ou bônus suficientes para a Fratura.");
        return false;
    }

    FRandomStream Stream(UNSMatchRandomComponent::DeriveSeed(MatchSeed,
        TEXT("fracture_player"), PlayerIndex, Round));
    NSFracture::DeterministicShuffle(EligibleCells, Stream);
    InOutState.Cells.Reset();
    for (int32 Index = 0; Index < 3; ++Index)
    {
        FNSFractureCellState& Cell = InOutState.Cells.Emplace_GetRef();
        Cell.Row = EligibleCells[Index].X;
        Cell.Column = EligibleCells[Index].Y;
        Cell.BonusId = Bonuses[Stream.RandRange(0, Bonuses.Num() - 1)].BonusId;
    }
    InOutState.bWarningSeen = true;
    if (InOutState.WarningRound == INDEX_NONE) InOutState.WarningRound = Round - 1;
    InOutState.bActive = true;
    InOutState.ActivationRound = Round;
    FString Reason;
    if (!ValidateState(InOutState, &Reason))
    {
        InOutState.Reset();
        OutMessage = FString::Printf(TEXT("Sorteio inválido da Fratura: %s"), *Reason);
        return false;
    }
    OutMessage = TEXT("Três casas individuais da Fratura foram ativadas.");
    UE_LOG(LogNSMatch, Display,
        TEXT("[Fracture] Activated Player=%d Round=%d Seed=%d Cells=[%d,%d:%s][%d,%d:%s][%d,%d:%s]"),
        PlayerIndex + 1, Round, MatchSeed,
        InOutState.Cells[0].Row, InOutState.Cells[0].Column,
        *InOutState.Cells[0].BonusId.ToString(),
        InOutState.Cells[1].Row, InOutState.Cells[1].Column,
        *InOutState.Cells[1].BonusId.ToString(),
        InOutState.Cells[2].Row, InOutState.Cells[2].Column,
        *InOutState.Cells[2].BonusId.ToString());
    return true;
}

bool UNSFractureComponent::ValidateState(const FNSFracturePlayerState& State,
    FString* OutReason) const
{
    const auto Fail = [OutReason](const TCHAR* Reason)
    {
        if (OutReason) *OutReason = Reason;
        return false;
    };
    if (!State.bActive || State.Cells.Num() != 3) return Fail(TEXT("quantidade diferente de três"));
    const UGameInstance* GameInstance = GetWorld() ? GetWorld()->GetGameInstance() : nullptr;
    const UNSFractureCatalogSubsystem* Catalog = GameInstance
        ? GameInstance->GetSubsystem<UNSFractureCatalogSubsystem>() : nullptr;
    if (!Catalog || !Catalog->IsValid()) return Fail(TEXT("catálogo indisponível"));
    TSet<FIntPoint> Unique;
    for (const FNSFractureCellState& Cell : State.Cells)
    {
        if (!IsEligibleWarriorCell(Cell.Row, Cell.Column))
            return Fail(TEXT("casa reservada ou fora do campo"));
        if (Unique.Contains(Cell.ToCell())) return Fail(TEXT("casa duplicada"));
        if (!Catalog->FindBonus(Cell.BonusId)) return Fail(TEXT("bônus desconhecido"));
        Unique.Add(Cell.ToCell());
    }
    return true;
}

bool UNSFractureComponent::IsEligibleWarriorCell(const int32 Row,
    const int32 Column)
{
    return NSBoardGrid::IsPlayerCell(Row, Column) &&
        !(Row == NSBoardGrid::CenterRow &&
          Column == NSBoardGrid::PlayerFrontColumn);
}

const FNSFractureCellState* UNSFractureComponent::FindCell(
    const FNSFracturePlayerState& State, const int32 Row, const int32 Column)
{
    if (!State.bActive) return nullptr;
    return State.Cells.FindByPredicate([Row, Column](const FNSFractureCellState& Cell)
    {
        return Cell.Row == Row && Cell.Column == Column;
    });
}
