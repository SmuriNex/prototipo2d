#pragma once

#include "CoreMinimal.h"
#include "Cards/NSCardTypes.h"
#include "GameFramework/PlayerController.h"
#include "NSBoardPlayerController.generated.h"

class UNSDeckComponent;
class ANSBoardUnit;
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
    ANSBoardUnit* GetDraggedUnit() const { return DraggedUnit.Get(); }
    int32 GetDraggedHandIndex() const { return DraggedHandIndex; }
    bool HasValidHoveredCell() const { return bHoveredCellValid; }
    bool HasBoardCellHover() const { return bHasBoardCellHover; }
    int32 GetBoardHoverRow() const { return BoardHoverRow; }
    int32 GetBoardHoverColumn() const { return BoardHoverColumn; }
    bool IsBoardHoverOnPlayerSide() const { return bBoardHoverPlayerSide; }
    bool IsBoardHoverOccupied() const { return bBoardHoverOccupied; }
    bool HasActiveBoardPlacementPreview() const { return bDraggingCard || bDraggingUnit; }
    bool IsHoveredCellValidForActivePlacement() const
    { return HasActiveBoardPlacementPreview() && bBoardHoverPlacementValid; }
    int32 GetHoveredRow() const { return HoveredRow; }
    int32 GetHoveredColumn() const { return HoveredColumn; }
    int32 GetHoveredMergeHandIndex() const { return HoveredMergeHandIndex; }
    bool IsHoveredCellMerge() const { return bHoveredCellMerge; }
    int32 GetUnitDragOriginalRow() const { return UnitDragOriginalRow; }
    int32 GetUnitDragOriginalColumn() const { return UnitDragOriginalColumn; }
    const FString& GetInteractionMessage() const { return InteractionMessage; }
    bool IsFactionPowerTargetShortcutAvailable() const;
    bool TryDeployWarriorCard(int32 HandIndex, int32 Row, int32 Column);
    bool TryPlaySupportCard(int32 HandIndex, ANSBoardUnit* TargetUnit);
    bool IsAwaitingDeckSelection() const { return bAwaitingDeckSelection; }
    ENSDeckTheme GetSelectedDeckTheme() const { return SelectedDeckTheme; }
    bool SelectDeck(ENSDeckTheme DeckTheme);
    // Mantem a mensagem do HUD coerente com a fixture exibida sem alterar o
    // deck real do jogador. Fora de -Phase3VisualAudit, este gancho nao age.
    void RefreshPhase3VisualAuditDeckMessage();
    bool TryUpgradeBase();
    bool IsBaseUpgradeConfirmationPending() const { return bBaseUpgradeConfirmationPending; }
    ANSBoardUnit* GetSelectedUnit() const;
    UNSBoardInteractionComponent* GetInteractionComponent() const { return InteractionComponent; }
    void ClearEntitySelection();
    // The controller owns the one runtime route from raw screen coordinates
    // to a logical cell. In 2.5D this delegates to the arena's deprojected
    // ground-plane ray; Legacy2D retains the HUD fallback.
    bool ResolveBoardCellAtScreenPosition(const FVector2D& ScreenPosition,
        int32& OutRow, int32& OutColumn, FVector* OutWorldPosition = nullptr) const;
    // Scoped helpers used exclusively by the real-runtime Phase 4 visual
    // audit. They change feedback state only; all deployment/move commits
    // still go through CardAction and BoardState.
    bool BeginPhase4VisualAuditCardDrag(int32 HandIndex, int32 TargetRow,
        int32 TargetColumn, bool bTargetValid);
    void SetPhase4VisualAuditHover(int32 Row, int32 Column,
        bool bPlacementActive = false, bool bPlacementValid = false);
    void ClearPhase4VisualAuditInteraction();
    // Mantém o hit-test de produção encapsulado, mas permite ao roteiro E2E
    // provar o mesmo clique de inspeção quando iniciado explicitamente por
    // -FactionE2ETest.
    bool SelectEntityAtScreenPositionForTest(const FVector2D& ScreenPosition);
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
    void HandleFactionPowerTargetShortcut();
    void ToggleDebugBody();
    void ToggleDebugShadow();
    void ToggleDebugWeapon();
    void ToggleDebugProjectiles();
    void ToggleDebugEffects();
    void ToggleDebugBars();
    void ToggleDebugIcons();
    void ToggleSpatialGridDebug();
    void ToggleCombat25DDebug();
    void UpdateBoardHoverFromMouse();
    void SetBoardHoverState(int32 Row, int32 Column, bool bPlacementValid = false);
    void ClearBoardHoverState();
    bool IsScreenPositionBlockedForWorldInput(const FVector2D& ScreenPosition) const;
    void UpdateDragFromMouse();
    bool BeginDragAtScreenPosition(const FVector2D& ScreenPosition);
    bool EndDragAtScreenPosition(const FVector2D& ScreenPosition);
    bool BeginUnitDragAtScreenPosition(const FVector2D& ScreenPosition);
    bool EndUnitDragAtScreenPosition(const FVector2D& ScreenPosition);
    bool SelectEntityAtScreenPosition(const FVector2D& ScreenPosition);
    void UpdateUnitDragFromMouse();
    bool TryRepositionUnit(ANSBoardUnit* Unit, int32 NewRow, int32 NewColumn);
    ANSBoardUnit* FindPlayerUnitAtCell(int32 Row, int32 Column) const;
    bool TryMergeHandCards(int32 SourceIndex, int32 TargetIndex);
    bool TryMergeWarriorIntoUnit(int32 SourceIndex, ANSBoardUnit* TargetUnit);
    bool TryMergeDeployedUnits(ANSBoardUnit* SourceUnit, ANSBoardUnit* TargetUnit);
    void RunAutomatedCardDragTest();
    void RunAutomatedDragPreviewTest();
    void RunAutomatedDeckSelectionTest();
    void RunAutomatedEvolutionTest();
    void RunAutomatedCardActionTest();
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
    bool bHasBoardCellHover = false;
    int32 BoardHoverRow = INDEX_NONE;
    int32 BoardHoverColumn = INDEX_NONE;
    bool bBoardHoverPlayerSide = false;
    bool bBoardHoverOccupied = false;
    bool bBoardHoverPlacementValid = false;
    bool bBoardHoverPinnedForVisualAudit = false;
    bool bDraggingUnit = false;
    TWeakObjectPtr<ANSBoardUnit> DraggedUnit;
    int32 UnitDragOriginalRow = INDEX_NONE;
    int32 UnitDragOriginalColumn = INDEX_NONE;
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
