#pragma once

#include "CoreMinimal.h"
#include "Cards/NSCardTypes.h"
#include "GameFramework/PlayerController.h"
#include "NSBoardPlayerController.generated.h"

class UNSDeckComponent;
class ANSBoardUnit;
class ANSBoardField;
class UNSCardActionComponent;
class UNSBoardInteractionComponent;
class UNSPrototypeTestRunner;

UCLASS()
class MEUPROJETO_API ANSBoardPlayerController : public APlayerController
{
    GENERATED_BODY()

public:
    ANSBoardPlayerController();

    UNSDeckComponent* GetDeckComponent() const { return DeckComponent; }
    UNSCardActionComponent* GetCardActionComponent() const { return CardActions; }
    bool IsDraggingCard() const { return bDraggingCard; }
    bool IsDraggingUnit() const { return bDraggingUnit; }
    bool IsDraggingField() const { return bDraggingField; }
    bool IsDraggingChampionToken() const { return bDraggingChampionToken; }
    int32 GetDraggedHandIndex() const { return DraggedHandIndex; }
    bool HasValidHoveredCell() const { return bHoveredCellValid; }
    int32 GetHoveredRow() const { return HoveredRow; }
    int32 GetHoveredColumn() const { return HoveredColumn; }
    int32 GetHoveredMergeHandIndex() const { return HoveredMergeHandIndex; }
    bool IsHoveredCellMerge() const { return bHoveredCellMerge; }
    int32 GetUnitDragOriginalRow() const { return UnitDragOriginalRow; }
    int32 GetUnitDragOriginalColumn() const { return UnitDragOriginalColumn; }
    const FString& GetInteractionMessage() const { return InteractionMessage; }
    bool TryDeployWarriorCard(int32 HandIndex, int32 Row, int32 Column);
    bool TryPlaySupportCard(int32 HandIndex, ANSBoardUnit* TargetUnit);
    bool TryPlaceFieldCard(int32 HandIndex, int32 Row, int32 Column);
    bool IsAwaitingDeckSelection() const { return bAwaitingDeckSelection; }
    ENSDeckTheme GetSelectedDeckTheme() const { return SelectedDeckTheme; }
    bool SelectDeck(ENSDeckTheme DeckTheme);
    bool TryUpgradeBase();
    bool IsBaseUpgradeConfirmationPending() const { return bBaseUpgradeConfirmationPending; }
    ANSBoardUnit* GetSelectedUnit() const;
    ANSBoardField* GetSelectedField() const;
    UNSBoardInteractionComponent* GetInteractionComponent() const { return InteractionComponent; }
    void ClearEntitySelection();
    bool IsSpriteArtifactDebugEnabled() const { return bSpriteArtifactDebug; }
    bool DebugShowsBody() const { return bDebugShowBody; }
    bool DebugShowsProjectiles() const { return bDebugShowProjectiles; }
    bool DebugShowsEffects() const { return bDebugShowEffects; }
    bool DebugShowsBars() const { return bDebugShowBars; }
    bool DebugShowsIcons() const { return bDebugShowIcons; }
    bool DebugShowsEmbeddedShadow() const { return bDebugShowShadow; }
    bool DebugShowsEmbeddedWeapon() const { return bDebugShowWeapon; }

protected:
    virtual void BeginPlay() override;
    virtual void SetupInputComponent() override;
    virtual void PlayerTick(float DeltaTime) override;

private:
    void ConfigureMouseInteraction();
    void HandleLeftMousePressed();
    void HandleLeftMouseReleased();
    void HandleRightMousePressed();
    void HandleEscapeKey();
    void ToggleDebugBody();
    void ToggleDebugShadow();
    void ToggleDebugWeapon();
    void ToggleDebugProjectiles();
    void ToggleDebugEffects();
    void ToggleDebugBars();
    void ToggleDebugIcons();
    void UpdateDragFromMouse();
    bool BeginDragAtScreenPosition(const FVector2D& ScreenPosition);
    bool EndDragAtScreenPosition(const FVector2D& ScreenPosition);
    bool BeginUnitDragAtScreenPosition(const FVector2D& ScreenPosition);
    bool EndUnitDragAtScreenPosition(const FVector2D& ScreenPosition);
    bool BeginFieldDragAtScreenPosition(const FVector2D& ScreenPosition);
    bool EndFieldDragAtScreenPosition(const FVector2D& ScreenPosition);
    bool BeginChampionDragAtScreenPosition(const FVector2D& ScreenPosition);
    bool EndChampionDragAtScreenPosition(const FVector2D& ScreenPosition);
    bool SelectEntityAtScreenPosition(const FVector2D& ScreenPosition);
    void UpdateUnitDragFromMouse();
    bool TryRepositionUnit(ANSBoardUnit* Unit, int32 NewRow, int32 NewColumn);
    ANSBoardUnit* FindPlayerUnitAtCell(int32 Row, int32 Column) const;
    bool TryMergeHandCards(int32 SourceIndex, int32 TargetIndex);
    bool TryMergeWarriorIntoUnit(int32 SourceIndex, ANSBoardUnit* TargetUnit);
    bool TryMergeCardIntoField(int32 SourceIndex, ANSBoardField* TargetField);
    void RunAutomatedCardDragTest();
    void RunAutomatedDragPreviewTest();
    void RunAutomatedFieldVisualTest();
    void RunAutomatedDeckSelectionTest();
    void RunAutomatedEvolutionTest();
    void RunAutomatedCardActionTest();
    void RunAutomatedFieldEffectsTest();
    void RunAutomatedUnitRepositionTest();
    void RunAutomatedCombatRolesTest();
    void RunAutomatedBaseUpgradeTest();
    void RunAutomatedSupportPlayTest();
    void RunAutomatedMergeTransactionTest();
    void RunAutomatedNewSystemsTest();
    bool ChooseDeckAtScreenPosition(const FVector2D& ScreenPosition);
    bool HandleBaseClick(const FVector2D& ScreenPosition);

    UPROPERTY(VisibleAnywhere, Category = "Cartas")
    TObjectPtr<UNSDeckComponent> DeckComponent;
    UPROPERTY(VisibleAnywhere, Category = "Cartas")
    TObjectPtr<UNSCardActionComponent> CardActions;
    UPROPERTY(VisibleAnywhere, Category = "Interacao")
    TObjectPtr<UNSBoardInteractionComponent> InteractionComponent;
    UPROPERTY(VisibleAnywhere, Category = "Testing")
    TObjectPtr<UNSPrototypeTestRunner> PrototypeTestRunner;

    bool bDraggingCard = false;
    int32 DraggedHandIndex = INDEX_NONE;
    bool bHoveredCellValid = false;
    int32 HoveredRow = INDEX_NONE;
    int32 HoveredColumn = INDEX_NONE;
    int32 HoveredMergeHandIndex = INDEX_NONE;
    bool bHoveredCellMerge = false;
    bool bDraggingUnit = false;
    TWeakObjectPtr<ANSBoardUnit> DraggedUnit;
    int32 UnitDragOriginalRow = INDEX_NONE;
    int32 UnitDragOriginalColumn = INDEX_NONE;
    bool bDraggingField = false;
    TWeakObjectPtr<ANSBoardField> DraggedField;
    bool bDraggingChampionToken = false;
    FString InteractionMessage;
    bool bAwaitingDeckSelection = true;
    ENSDeckTheme SelectedDeckTheme = ENSDeckTheme::None;
    ENSDeckTheme AutomatedDeckTheme = ENSDeckTheme::LandsOfPharaoh;
    FString AutomatedEvolutionMode;
    FString AutomatedNewSystemsTest;
    bool bBaseUpgradeConfirmationPending = false;
    bool bSpriteArtifactDebug = false;
    bool bDebugShowBody = true;
    bool bDebugShowShadow = true;
    bool bDebugShowWeapon = true;
    bool bDebugShowProjectiles = true;
    bool bDebugShowEffects = true;
    bool bDebugShowBars = true;
    bool bDebugShowIcons = true;
};
