#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "NSBoardInteractionComponent.generated.h"

class ANSBoardPlayerController;
class ANSBoardUnit;
class ANSBoardField;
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
    void SetSelectedField(ANSBoardField* Field);
    void HandleSellInput(ANSBoardPlayerController* Controller,
        UNSCardActionComponent* CardActions, FString& OutMessage,
        bool bRequireConfirmation = true);
    ANSBoardUnit* GetSelectedUnit() const { return SelectedUnit.Get(); }
    ANSBoardField* GetSelectedField() const { return SelectedField.Get(); }

private:
    TWeakObjectPtr<ANSBoardUnit> SelectedUnit;
    TWeakObjectPtr<ANSBoardField> SelectedField;
    FGuid PendingSaleInstanceId;
};
