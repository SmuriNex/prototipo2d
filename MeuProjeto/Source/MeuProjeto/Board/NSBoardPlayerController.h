#pragma once

#include "CoreMinimal.h"
#include "Cards/NSCardTypes.h"
#include "GameFramework/PlayerController.h"
#include "NSBoardPlayerController.generated.h"

class UNSDeckComponent;
class ANSBoardUnit;

UCLASS()
class MEUPROJETO_API ANSBoardPlayerController : public APlayerController
{
    GENERATED_BODY()

public:
    ANSBoardPlayerController();

    UNSDeckComponent* GetDeckComponent() const { return DeckComponent; }
    bool IsDraggingCard() const { return bDraggingCard; }
    int32 GetDraggedHandIndex() const { return DraggedHandIndex; }
    bool HasValidHoveredCell() const { return bHoveredCellValid; }
    int32 GetHoveredRow() const { return HoveredRow; }
    int32 GetHoveredColumn() const { return HoveredColumn; }
    int32 GetHoveredMergeHandIndex() const { return HoveredMergeHandIndex; }
    bool IsHoveredCellMerge() const { return bHoveredCellMerge; }
    const FString& GetInteractionMessage() const { return InteractionMessage; }
    bool TryDeployWarriorCard(int32 HandIndex, int32 Row, int32 Column);
    bool IsAwaitingDeckSelection() const { return bAwaitingDeckSelection; }
    ENSDeckTheme GetSelectedDeckTheme() const { return SelectedDeckTheme; }
    bool SelectDeck(ENSDeckTheme DeckTheme);

protected:
    virtual void BeginPlay() override;
    virtual void SetupInputComponent() override;
    virtual void PlayerTick(float DeltaTime) override;

private:
    void ConfigureMouseInteraction();
    void HandleLeftMousePressed();
    void HandleLeftMouseReleased();
    void UpdateDragFromMouse();
    bool BeginDragAtScreenPosition(const FVector2D& ScreenPosition);
    bool EndDragAtScreenPosition(const FVector2D& ScreenPosition);
    bool IsCellOccupied(int32 Row, int32 Column) const;
    ANSBoardUnit* FindPlayerUnitAtCell(int32 Row, int32 Column) const;
    bool TryMergeHandCards(int32 SourceIndex, int32 TargetIndex);
    bool TryMergeWarriorIntoUnit(int32 SourceIndex, ANSBoardUnit* TargetUnit);
    void RunAutomatedCardDragTest();
    void RunAutomatedDeckSelectionTest();
    void RunAutomatedEvolutionTest();
    bool ChooseDeckAtScreenPosition(const FVector2D& ScreenPosition);

    UPROPERTY(VisibleAnywhere, Category = "Cartas")
    TObjectPtr<UNSDeckComponent> DeckComponent;

    bool bDraggingCard = false;
    int32 DraggedHandIndex = INDEX_NONE;
    bool bHoveredCellValid = false;
    int32 HoveredRow = INDEX_NONE;
    int32 HoveredColumn = INDEX_NONE;
    int32 HoveredMergeHandIndex = INDEX_NONE;
    bool bHoveredCellMerge = false;
    FString InteractionMessage;
    bool bAwaitingDeckSelection = true;
    ENSDeckTheme SelectedDeckTheme = ENSDeckTheme::None;
    ENSDeckTheme AutomatedDeckTheme = ENSDeckTheme::LandsOfPharaoh;
    FString AutomatedEvolutionMode;
};
