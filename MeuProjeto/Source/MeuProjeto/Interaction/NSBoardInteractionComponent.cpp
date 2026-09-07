#include "Interaction/NSBoardInteractionComponent.h"

#include "Board/NSBoardGameMode.h"
#include "Board/NSBoardHUD.h"
#include "Board/NSBoardPlayerController.h"
#include "Board/NSBoardStateComponent.h"
#include "Cards/NSCardActionComponent.h"
#include "Components/PrimitiveComponent.h"
#include "Engine/World.h"
#include "Units/NSBoardUnit.h"
#include "Visual/NSVisualEffectSubsystem.h"
#include "Visual/NSPrototypePrimitiveUnitComponent.h"

UNSBoardInteractionComponent::UNSBoardInteractionComponent()
{
    PrimaryComponentTick.bCanEverTick = false;
}

void UNSBoardInteractionComponent::ClearSelection()
{
    SelectedUnit.Reset();
}

void UNSBoardInteractionComponent::SetSelectedUnit(ANSBoardUnit* Unit)
{
    SelectedUnit = Unit;
    PendingSaleInstanceId.Invalidate();
}

bool UNSBoardInteractionComponent::SelectEntityAtScreenPosition(
    ANSBoardPlayerController* Controller, const FVector2D& ScreenPosition)
{
    if (!Controller) return false;
    ANSBoardHUD* BoardHUD = Cast<ANSBoardHUD>(Controller->GetHUD());
    if (BoardHUD && BoardHUD->BlocksWorldInputAt(ScreenPosition)) return false;
    if (ANSBoardUnit* DirectUnit = ResolvePrimitiveHit(Controller, ScreenPosition))
    {
        return SelectResolvedUnit(Controller, DirectUnit,
            FVector2D(DirectUnit->GetVisualColumn(), DirectUnit->GetVisualRow()));
    }
    ANSBoardGameMode* Mode = Controller->GetWorld()
        ? Controller->GetWorld()->GetAuthGameMode<ANSBoardGameMode>() : nullptr;
    UNSBoardStateComponent* State = Mode ? Mode->GetBoardState() : nullptr;
    int32 Row = INDEX_NONE, Column = INDEX_NONE;
    if (!State || !Controller->ResolveBoardCellAtScreenPosition(
        ScreenPosition, Row, Column))
        return false;
    ANSBoardUnit* Unit = State->FindUnitAt(Row, Column, ENSBoardUnitTeam::Player);
    if (!Unit) Unit = State->FindUnitAt(Row, Column, ENSBoardUnitTeam::Enemy);
    if (!Unit || Unit->IsHidden()) return false;
    return SelectResolvedUnit(Controller, Unit, FVector2D(Column, Row));
}

bool UNSBoardInteractionComponent::SelectResolvedUnit(
    ANSBoardPlayerController* Controller, ANSBoardUnit* Unit,
    const FVector2D& EventBoardPosition)
{
    if (!Controller || !IsValid(Unit) || !Unit->IsUnitAlive() || Unit->IsHidden()) return false;
    SelectedUnit = Unit;
    if (UNSVisualEffectSubsystem* Effects = Controller->GetWorld()
        ->GetSubsystem<UNSVisualEffectSubsystem>())
    {
        FNSVisualGameplayEvent Event;
        Event.Type = ENSVisualGameplayEventType::EntitySelected;
        Event.EntityInstanceId = Unit->GetSourceCardInstanceId();
        Event.VisualId = Unit->GetVisualId();
        Event.BoardPosition = EventBoardPosition;
        Effects->EmitGameplayEvent(Event);
    }
    return true;
}

ANSBoardUnit* UNSBoardInteractionComponent::ResolvePrimitiveHit(
    ANSBoardPlayerController* Controller, const FVector2D& ScreenPosition) const
{
    if (!Controller) return nullptr;
    FHitResult Hit;
    if (!Controller->GetHitResultAtScreenPosition(ScreenPosition,
        ECC_Visibility, true, Hit))
    {
        return nullptr;
    }
    ANSBoardUnit* Unit = Cast<ANSBoardUnit>(Hit.GetActor());
    const UNSPrototypePrimitiveUnitComponent* Primitive = Unit
        ? Unit->GetPrimitiveVisualComponent() : nullptr;
    if (!Primitive || !Primitive->IsBackendEnabled() ||
        !Primitive->IsBodyPickable() || !Unit->IsUnitAlive())
    {
        return nullptr;
    }
    const UPrimitiveComponent* HitComponent = Hit.GetComponent();
    return HitComponent && HitComponent->ComponentHasTag(
        TEXT("PrototypePrimitiveUnitPickProxy")) ? Unit : nullptr;
}

void UNSBoardInteractionComponent::HandleSellInput(ANSBoardPlayerController* Controller,
    UNSCardActionComponent* CardActions, FString& OutMessage, const bool bRequireConfirmation)
{
    float MouseX = 0.0f, MouseY = 0.0f;
    ANSBoardGameMode* Mode = Controller && Controller->GetWorld()
        ? Controller->GetWorld()->GetAuthGameMode<ANSBoardGameMode>() : nullptr;
    if (!Mode || !CardActions ||
        !Controller->GetMousePosition(MouseX, MouseY)) return;
    const FVector2D ScreenPosition(MouseX, MouseY);
    const ANSBoardHUD* BoardHUD = Cast<ANSBoardHUD>(Controller->GetHUD());
    if (BoardHUD && BoardHUD->BlocksWorldInputAt(ScreenPosition)) return;
    ANSBoardUnit* Unit = ResolvePrimitiveHit(Controller, ScreenPosition);
    if (!Unit)
    {
        int32 Row = INDEX_NONE;
        int32 Column = INDEX_NONE;
        if (!Controller->ResolveBoardCellAtScreenPosition(
                ScreenPosition, Row, Column)) return;
        Unit = Mode->GetBoardState()->FindUnitAt(
            Row, Column, ENSBoardUnitTeam::Player);
    }
    const FGuid InstanceId = Unit && Unit->GetUnitKind() == ENSBoardUnitKind::Warrior
        && Unit->GetUnitTeam() == ENSBoardUnitTeam::Player
        ? Unit->GetSourceCardInstanceId() : FGuid();
    const int32 Value = CardActions->CalculateSaleValue(InstanceId);
    if (!InstanceId.IsValid() || Value <= 0)
    {
        PendingSaleInstanceId.Invalidate();
        OutMessage = TEXT("Aponte para um Guerreiro proprio para vender");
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
}
