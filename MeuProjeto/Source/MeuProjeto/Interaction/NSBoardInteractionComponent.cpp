#include "Interaction/NSBoardInteractionComponent.h"

#include "Board/NSBoardField.h"
#include "Board/NSBoardGameMode.h"
#include "Board/NSBoardHUD.h"
#include "Board/NSBoardPlayerController.h"
#include "Board/NSBoardStateComponent.h"
#include "Cards/NSCardActionComponent.h"
#include "Engine/World.h"
#include "Units/NSBoardUnit.h"
#include "Visual/NSVisualEffectSubsystem.h"

UNSBoardInteractionComponent::UNSBoardInteractionComponent()
{
    PrimaryComponentTick.bCanEverTick = false;
}

void UNSBoardInteractionComponent::ClearSelection()
{
    SelectedUnit.Reset();
    SelectedField.Reset();
}

void UNSBoardInteractionComponent::SetSelectedUnit(ANSBoardUnit* Unit)
{
    SelectedUnit = Unit;
    SelectedField.Reset();
    PendingSaleInstanceId.Invalidate();
}

void UNSBoardInteractionComponent::SetSelectedField(ANSBoardField* Field)
{
    SelectedField = Field;
    SelectedUnit.Reset();
    PendingSaleInstanceId.Invalidate();
}

bool UNSBoardInteractionComponent::SelectEntityAtScreenPosition(
    ANSBoardPlayerController* Controller, const FVector2D& ScreenPosition)
{
    if (!Controller) return false;
    ANSBoardHUD* BoardHUD = Cast<ANSBoardHUD>(Controller->GetHUD());
    ANSBoardGameMode* Mode = Controller->GetWorld()
        ? Controller->GetWorld()->GetAuthGameMode<ANSBoardGameMode>() : nullptr;
    UNSBoardStateComponent* State = Mode ? Mode->GetBoardState() : nullptr;
    int32 Row = INDEX_NONE, Column = INDEX_NONE;
    if (!BoardHUD || !State || !BoardHUD->HitTestBoardCell(ScreenPosition, Row, Column))
        return false;
    ANSBoardUnit* Unit = State->FindUnitAt(Row, Column, ENSBoardUnitTeam::Player);
    if (!Unit) Unit = State->FindUnitAt(Row, Column, ENSBoardUnitTeam::Enemy);
    ANSBoardField* Field = Unit ? nullptr : State->FindFieldAt(Row, Column);
    if (!Unit && !Field) return false;
    SelectedUnit = Unit;
    SelectedField = Field;
    if (UNSVisualEffectSubsystem* Effects = Controller->GetWorld()
        ->GetSubsystem<UNSVisualEffectSubsystem>())
    {
        FNSVisualGameplayEvent Event;
        Event.Type = ENSVisualGameplayEventType::EntitySelected;
        Event.EntityInstanceId = Unit ? Unit->GetSourceCardInstanceId()
            : Field->GetSourceCardInstanceId();
        Event.VisualId = Unit ? Unit->GetVisualId() : Field->GetVisualId();
        Event.BoardPosition = FVector2D(Column, Row);
        Effects->EmitGameplayEvent(Event);
    }
    return true;
}

void UNSBoardInteractionComponent::HandleSellInput(ANSBoardPlayerController* Controller,
    UNSCardActionComponent* CardActions, FString& OutMessage, const bool bRequireConfirmation)
{
    float MouseX = 0.0f, MouseY = 0.0f;
    ANSBoardHUD* BoardHUD = Controller ? Cast<ANSBoardHUD>(Controller->GetHUD()) : nullptr;
    ANSBoardGameMode* Mode = Controller && Controller->GetWorld()
        ? Controller->GetWorld()->GetAuthGameMode<ANSBoardGameMode>() : nullptr;
    int32 Row = INDEX_NONE, Column = INDEX_NONE;
    if (!BoardHUD || !Mode || !CardActions ||
        !Controller->GetMousePosition(MouseX, MouseY) ||
        !BoardHUD->HitTestBoardCell(FVector2D(MouseX, MouseY), Row, Column)) return;
    ANSBoardUnit* Unit = Mode->GetBoardState()->FindUnitAt(
        Row, Column, ENSBoardUnitTeam::Player);
    ANSBoardField* Field = Mode->GetBoardState()->FindFieldAt(Row, Column);
    const FGuid InstanceId = Unit && Unit->GetUnitKind() == ENSBoardUnitKind::Warrior
        ? Unit->GetSourceCardInstanceId()
        : (Field && Field->GetOwningTeam() == ENSBoardUnitTeam::Player
            ? Field->GetSourceCardInstanceId() : FGuid());
    const int32 Value = CardActions->CalculateSaleValue(InstanceId);
    if (!InstanceId.IsValid() || Value <= 0)
    {
        PendingSaleInstanceId.Invalidate();
        OutMessage = TEXT("Aponte para um Guerreiro ou Campo proprio para vender");
        return;
    }
    if (bRequireConfirmation && PendingSaleInstanceId != InstanceId)
    {
        PendingSaleInstanceId = InstanceId;
        OutMessage = FString::Printf(
            TEXT("Venda por %d Ouro: clique com o botao direito novamente para confirmar"), Value);
        return;
    }
    PendingSaleInstanceId.Invalidate();
    if (Unit && Unit->GetUnitKind() == ENSBoardUnitKind::Warrior)
        CardActions->TrySellUnit(Unit, OutMessage);
    else if (Field) CardActions->TrySellField(Field, OutMessage);
}
