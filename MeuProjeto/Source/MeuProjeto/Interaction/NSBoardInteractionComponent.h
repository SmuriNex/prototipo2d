#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "NSBoardInteractionComponent.generated.h"

class ANSBoardPlayerController;
class ANSBoardUnit;
class UNSCardActionComponent;

UCLASS(ClassGroup=(Interaction), meta=(BlueprintSpawnableComponent))
class MEUPROJETO_API UNSBoardInteractionComponent : public UActorComponent
{
    GENERATED_BODY()
public:
    UNSBoardInteractionComponent();
    bool SelectEntityAtScreenPosition(ANSBoardPlayerController* Controller,
        const FVector2D& ScreenPosition);
    void ClearSelection();
    void SetSelectedUnit(ANSBoardUnit* Unit);
    void HandleSellInput(ANSBoardPlayerController* Controller,
        UNSCardActionComponent* CardActions, FString& OutMessage,
        bool bRequireConfirmation = true);
    ANSBoardUnit* GetSelectedUnit() const { return SelectedUnit.Get(); }
    // Direct world-space primitive hit used consistently by selection, drag,
    // merge/support drops and sale. Callers may fall back to the ground cell
    // only when no pickable dummy was hit.
    ANSBoardUnit* ResolvePrimitiveHit(ANSBoardPlayerController* Controller,
        const FVector2D& ScreenPosition) const;

private:
    bool SelectResolvedUnit(ANSBoardPlayerController* Controller,
        ANSBoardUnit* Unit, const FVector2D& EventBoardPosition);

    TWeakObjectPtr<ANSBoardUnit> SelectedUnit;
    FGuid PendingSaleInstanceId;
};
