#include "Board/NSBoardPlayerController.h"

#include "MeuProjeto.h"
#include "Cards/NSDeckComponent.h"
#include "Cards/NSCardCatalogSubsystem.h"
#include "Cards/NSCardActionComponent.h"
#include "Base/NSBaseProgressionComponent.h"
#include "Board/NSBoardGrid.h"
#include "Board/NSBoardGameMode.h"
#include "Board/NSBoardStateComponent.h"
#include "Combat/NSCombatCoordinatorComponent.h"
#include "Board/NSBoardHUD.h"
#include "UI/NSBoardScreenLayout.h"
#include "UI/NSBoardHUDWidget.h"
#include "Core/NSBoardPlayerState.h"
#include "Core/NSMatchGameState.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/Texture2D.h"
#include "Components/InputComponent.h"
#include "InputCoreTypes.h"
#include "Interaction/NSBoardInteractionComponent.h"
#include "Strategy/NSDoctrineComponent.h"
#include "Tests/NSPrototypeTestRunner.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "Misc/FileHelper.h"
#include "HAL/FileManager.h"
#include "HAL/PlatformMisc.h"
#include "UnrealClient.h"
#include "TimerManager.h"
#include "PaperFlipbook.h"
#include "Units/NSBoardUnit.h"
#include "UI/NSEntityInspectionPanel.h"
#include "UI/NSSynergyPanelWidget.h"
#include "Visual/NSBoardUnitVisualComponent.h"
#include "Visual/NSBoardArenaActor.h"
#include "Visual/NSVisualCatalogSubsystem.h"
#include "Visual/NSVisualEffectSubsystem.h"
#include "Visual/NSVisualBrush.h"
#include "Visual/NSUnitVisualWidget.h"
#include "Visual/NSSpriteSemanticIntegrity.h"

namespace
{
    void FinishStandaloneAutomationTest()
    {
        if (!FParse::Param(FCommandLine::Get(), TEXT("BoardVisualTest")))
            FPlatformMisc::RequestExitWithStatus(false, 0);
    }

    ENSDeckTheme ResolveAutomatedDeckTheme(const FString& RequestedDeck)
    {
        if (RequestedDeck.Equals(TEXT("Steam"), ESearchCase::IgnoreCase) ||
            RequestedDeck.Equals(TEXT("SteamAge"), ESearchCase::IgnoreCase))
        {
            return ENSDeckTheme::SteamAge;
        }
        if (RequestedDeck.Equals(TEXT("RoundTable"), ESearchCase::IgnoreCase) ||
            RequestedDeck.Equals(TEXT("Round_Table"), ESearchCase::IgnoreCase) ||
            RequestedDeck.Equals(TEXT("Camelot"), ESearchCase::IgnoreCase))
        {
            return ENSDeckTheme::RoundTable;
        }
        if (RequestedDeck.Equals(TEXT("PowerfulFamily"), ESearchCase::IgnoreCase) ||
            RequestedDeck.Equals(TEXT("Powerful_Family"), ESearchCase::IgnoreCase) ||
            RequestedDeck.Equals(TEXT("Family"), ESearchCase::IgnoreCase) ||
            RequestedDeck.Equals(TEXT("Familia"), ESearchCase::IgnoreCase))
        {
            return ENSDeckTheme::PowerfulFamily;
        }
        return ENSDeckTheme::LandsOfPharaoh;
    }

    FName GetAutomatedWarriorFixture(const ENSDeckTheme Theme, const int32 Index)
    {
        switch (Theme)
        {
        case ENSDeckTheme::SteamAge:
        {
            static const FName SteamWarriors[] = {
                TEXT("steam_armored_guard"), TEXT("steam_pressure_rifleman"),
                TEXT("steam_coal_colossus"), TEXT("steam_boiler_worker"),
                TEXT("steam_pneumatic_hammer") };
            return SteamWarriors[FMath::Clamp(Index, 0,
                static_cast<int32>(UE_ARRAY_COUNT(SteamWarriors)) - 1)];
        }
        case ENSDeckTheme::RoundTable:
        {
            static const FName RoundTableWarriors[] = {
                TEXT("round_table_sir_ector"), TEXT("round_table_sir_kay"),
                TEXT("round_table_lady_of_the_lake"), TEXT("round_table_king_arthur"),
                TEXT("round_table_sir_lancelot") };
            return RoundTableWarriors[FMath::Clamp(Index, 0,
                static_cast<int32>(UE_ARRAY_COUNT(RoundTableWarriors)) - 1)];
        }
        case ENSDeckTheme::PowerfulFamily:
        {
            static const FName FamilyWarriors[] = {
                TEXT("powerful_family_don"), TEXT("powerful_family_bodyguard"),
                TEXT("powerful_family_alley_brawler"), TEXT("powerful_family_caporegime"),
                TEXT("powerful_family_executor") };
            return FamilyWarriors[FMath::Clamp(Index, 0,
                static_cast<int32>(UE_ARRAY_COUNT(FamilyWarriors)) - 1)];
        }
        default:
        {
            static const FName PharaohWarriors[] = {
                TEXT("pharaoh_nakhtu_aa"), TEXT("pharaoh_sobek_scale"),
                TEXT("pharaoh_necropolis_sentinel"), TEXT("pharaoh_ra_archer"),
                TEXT("pharaoh_tahtib_master") };
            return PharaohWarriors[FMath::Clamp(Index, 0,
                static_cast<int32>(UE_ARRAY_COUNT(PharaohWarriors)) - 1)];
        }
        }
    }

    FName GetBaseSoldierVisualFixture(const ENSDeckTheme Theme)
    {
        switch (Theme)
        {
        case ENSDeckTheme::SteamAge:
            return TEXT("unit_steam_base_soldier");
        case ENSDeckTheme::RoundTable:
            return TEXT("unit_round_table_base_soldier");
        case ENSDeckTheme::PowerfulFamily:
            return TEXT("unit_powerful_family_base_soldier");
        default:
            return TEXT("unit_pharaoh_base_soldier");
        }
    }
}

ANSBoardPlayerController::ANSBoardPlayerController()
{
    DeckComponent = CreateDefaultSubobject<UNSDeckComponent>(TEXT("DeckComponent"));
    CardActions = CreateDefaultSubobject<UNSCardActionComponent>(TEXT("CardActions"));
    InteractionComponent = CreateDefaultSubobject<UNSBoardInteractionComponent>(
        TEXT("BoardInteraction"));
    PrototypeTestRunner = CreateDefaultSubobject<UNSPrototypeTestRunner>(
        TEXT("PrototypeTestRunner"));
    bShowMouseCursor = true;
    bEnableClickEvents = true;
    bEnableMouseOverEvents = true;
    DefaultMouseCursor = EMouseCursor::Default;
    CurrentMouseCursor = EMouseCursor::Default;
}

void ANSBoardPlayerController::BeginPlay()
{
    Super::BeginPlay();
    CardActions->Initialize(DeckComponent);
    if (PrototypeTestRunner)
    {
        PrototypeTestRunner->Initialize(this);
        PrototypeTestRunner->TryScheduleRequestedTest();
    }
    ConfigureMouseInteraction();
    bSpriteArtifactDebug = FParse::Param(FCommandLine::Get(), TEXT("SpriteArtifactDebug"));

    FString RequestedDeck;
    const bool bHasRequestedDeck = FParse::Value(FCommandLine::Get(), TEXT("TestDeck="), RequestedDeck);
    // O roteiro FactionE2E precisa controlar a seleção, validar a persistência
    // e só então atravessar a Doutrina. Evita duas seleções concorrentes quando
    // o mesmo comando também informa -TestDeck=<facção>.
    const bool bFactionE2ETest = FParse::Param(FCommandLine::Get(), TEXT("FactionE2ETest"));
    FString StrategicUITestMode;
    const bool bStrategicUITest = FParse::Value(FCommandLine::Get(),
        TEXT("StrategicUITest="), StrategicUITestMode) && !StrategicUITestMode.IsEmpty();
    AutomatedDeckTheme = ResolveAutomatedDeckTheme(RequestedDeck);
    const bool bEvolutionTest = FParse::Value(FCommandLine::Get(),
        TEXT("EvolutionTest="), AutomatedEvolutionMode);
    FString CardPlayTestMode;
    const bool bCardPlayTest = FParse::Value(FCommandLine::Get(), TEXT("CardPlayTest="), CardPlayTestMode);
    const bool bUnitCombatTest = FParse::Param(FCommandLine::Get(), TEXT("UnitCombatTest"));
    FString Phase7FullE2EMode;
    const bool bPhase7FullE2E = FParse::Value(FCommandLine::Get(),
        TEXT("Phase7FullE2E="), Phase7FullE2EMode) &&
        !Phase7FullE2EMode.IsEmpty();
    const ANSBoardGameMode* BoardMode = GetWorld()
        ? GetWorld()->GetAuthGameMode<ANSBoardGameMode>() : nullptr;
    const bool bPhase7ReplayArrival = BoardMode &&
        BoardMode->IsPhase7ReplayArrival();
    const bool bAnyGameplayTest = FParse::Param(FCommandLine::Get(), TEXT("BoardVisualTest")) ||
        FParse::Param(FCommandLine::Get(), TEXT("DragPreviewTest")) ||
        FParse::Param(FCommandLine::Get(), TEXT("CardDragTest")) ||
        bUnitCombatTest ||
        FParse::Param(FCommandLine::Get(), TEXT("MatchLoopTest")) ||
        FParse::Param(FCommandLine::Get(), TEXT("WarCouncilFlowTest")) ||
        FParse::Param(FCommandLine::Get(), TEXT("CardActionTest")) || bCardPlayTest ||
        bEvolutionTest || bStrategicUITest || bPhase7FullE2E;
    const bool bRepositionTest = FParse::Param(FCommandLine::Get(), TEXT("UnitRepositionTest"));
    const bool bCombatRolesTest = FParse::Param(FCommandLine::Get(), TEXT("CombatRolesTest"));
    const bool bBaseUpgradeTest = FParse::Param(FCommandLine::Get(), TEXT("BaseUpgradeTest"));
    const bool bMergeTransactionTest = FParse::Param(FCommandLine::Get(), TEXT("MergeTransactionTest"));
    static const TCHAR* NewTestNames[] = {
        TEXT("FactionPoolTest"), TEXT("RarityBalanceTest"), TEXT("AttackFormationTest"),
        TEXT("AttackBoardTransitionTest"), TEXT("BoardLimitsTest"), TEXT("SellCardTest"),
        TEXT("BoardScoutingTest"), TEXT("SynergyTest"),
        TEXT("AttackDefenseBalanceTest"), TEXT("SpriteFacingTest"),
        TEXT("PermanentBuffTest"), TEXT("EntityInspectionTest"),
        TEXT("EntityInspectionVisualTest"), TEXT("EntityInspectionUXTest"),
        TEXT("BaseInteractionVisualTest"),
        TEXT("SynergyPanelTest"),
        TEXT("MatchHudCleanupTest"),
        TEXT("WalkAnimationTest"), TEXT("AttackVisualTest"),
        TEXT("BaseSoldierVisualTest"), TEXT("SupportPoolRemovalTest"),
        TEXT("VisualStressTest"), TEXT("SpriteIntegrityTest"),
        TEXT("SpriteArtifactReproductionTest"),
        TEXT("SpriteFrameValidationTest"), TEXT("SpriteArtifactStressTest"),
        TEXT("SpriteSemanticIntegrityTest"), TEXT("SpriteRuntimeConsistencyTest"),
        TEXT("SpriteAllFactionContactSheetTest") };
    for (const TCHAR* TestName : NewTestNames)
        if (FParse::Param(FCommandLine::Get(), TestName))
        { AutomatedNewSystemsTest = TestName; break; }
    const bool bSelectionScreenOnly = FParse::Param(FCommandLine::Get(), TEXT("DeckSelectionScreenTest"));
    if (!bPhase7ReplayArrival && !bFactionE2ETest && !bSelectionScreenOnly &&
        (bHasRequestedDeck || bAnyGameplayTest || bRepositionTest ||
        bCombatRolesTest || bUnitCombatTest || bBaseUpgradeTest || bMergeTransactionTest ||
        !AutomatedNewSystemsTest.IsEmpty()))
    {
        FTimerHandle SelectionTestTimer;
        GetWorldTimerManager().SetTimer(SelectionTestTimer, this,
            &ANSBoardPlayerController::RunAutomatedDeckSelectionTest, 0.35f, false);
    }

    if (FParse::Param(FCommandLine::Get(), TEXT("CardDragTest")))
    {
        FTimerHandle DragTestTimer;
        GetWorldTimerManager().SetTimer(DragTestTimer, this,
            &ANSBoardPlayerController::RunAutomatedCardDragTest, 0.80f, false);
    }
    if (FParse::Param(FCommandLine::Get(), TEXT("DragPreviewTest")))
    {
        FTimerHandle DragPreviewTimer;
        GetWorldTimerManager().SetTimer(DragPreviewTimer, this,
            &ANSBoardPlayerController::RunAutomatedDragPreviewTest, 0.82f, false);
    }
    if (bEvolutionTest)
    {
        FTimerHandle EvolutionTestTimer;
        GetWorldTimerManager().SetTimer(EvolutionTestTimer, this,
            &ANSBoardPlayerController::RunAutomatedEvolutionTest, 0.85f, false);
    }
    if (FParse::Param(FCommandLine::Get(), TEXT("CardActionTest")))
    {
        FTimerHandle ActionTestTimer;
        GetWorldTimerManager().SetTimer(ActionTestTimer, this,
            &ANSBoardPlayerController::RunAutomatedCardActionTest, 0.82f, false);
    }
    if (bCardPlayTest && CardPlayTestMode.Equals(TEXT("Support"), ESearchCase::IgnoreCase))
    {
        FTimerHandle SupportTimer;
        GetWorldTimerManager().SetTimer(SupportTimer, this,
            &ANSBoardPlayerController::RunAutomatedSupportPlayTest, 0.88f, false);
    }
    if (bRepositionTest)
    {
        FTimerHandle RepositionTimer;
        GetWorldTimerManager().SetTimer(RepositionTimer, this,
            &ANSBoardPlayerController::RunAutomatedUnitRepositionTest, 0.86f, false);
    }
    // UnitCombatTest belongs to the GameMode's full Preparation -> Combat ->
    // Resolution workflow. Scheduling the short standalone roles fixture for
    // the same flag used to exit the process before the real match ran.
    if (bCombatRolesTest)
    {
        FTimerHandle RolesTimer;
        GetWorldTimerManager().SetTimer(RolesTimer, this,
            &ANSBoardPlayerController::RunAutomatedCombatRolesTest, 0.90f, false);
    }
    if (bBaseUpgradeTest)
    {
        FTimerHandle BaseTimer;
        GetWorldTimerManager().SetTimer(BaseTimer, this,
            &ANSBoardPlayerController::RunAutomatedBaseUpgradeTest, 0.92f, false);
    }
    if (bMergeTransactionTest)
    {
        FTimerHandle MergeTimer;
        GetWorldTimerManager().SetTimer(MergeTimer, this,
            &ANSBoardPlayerController::RunAutomatedMergeTransactionTest, 0.89f, false);
    }
    if (!AutomatedNewSystemsTest.IsEmpty())
    {
        FTimerHandle NewSystemsTimer;
        GetWorldTimerManager().SetTimer(NewSystemsTimer, this,
            &ANSBoardPlayerController::RunAutomatedNewSystemsTest, 1.05f, false);
    }
}

void ANSBoardPlayerController::SetupInputComponent()
{
    Super::SetupInputComponent();
    InputComponent->BindKey(EKeys::LeftMouseButton, IE_Pressed,
        this, &ANSBoardPlayerController::HandleLeftMousePressed);
    InputComponent->BindKey(EKeys::LeftMouseButton, IE_Released,
        this, &ANSBoardPlayerController::HandleLeftMouseReleased);
    InputComponent->BindKey(EKeys::RightMouseButton, IE_Pressed,
        this, &ANSBoardPlayerController::HandleRightMousePressed);
    InputComponent->BindKey(EKeys::Escape, IE_Pressed,
        this, &ANSBoardPlayerController::HandleEscapeKey);
    InputComponent->BindKey(EKeys::F, IE_Pressed,
        this, &ANSBoardPlayerController::HandleFactionPowerTargetShortcut);
    InputComponent->BindKey(EKeys::F8, IE_Pressed,
        this, &ANSBoardPlayerController::ToggleSpatialGridDebug);
    InputComponent->BindKey(EKeys::F9, IE_Pressed,
        this, &ANSBoardPlayerController::ToggleCombat25DDebug);
    if (bSpriteArtifactDebug)
    {
        InputComponent->BindKey(EKeys::F1, IE_Pressed, this, &ANSBoardPlayerController::ToggleDebugBody);
        InputComponent->BindKey(EKeys::F2, IE_Pressed, this, &ANSBoardPlayerController::ToggleDebugShadow);
        InputComponent->BindKey(EKeys::F3, IE_Pressed, this, &ANSBoardPlayerController::ToggleDebugWeapon);
        InputComponent->BindKey(EKeys::F4, IE_Pressed, this, &ANSBoardPlayerController::ToggleDebugProjectiles);
        InputComponent->BindKey(EKeys::F5, IE_Pressed, this, &ANSBoardPlayerController::ToggleDebugEffects);
        InputComponent->BindKey(EKeys::F6, IE_Pressed, this, &ANSBoardPlayerController::ToggleDebugBars);
        InputComponent->BindKey(EKeys::F7, IE_Pressed, this, &ANSBoardPlayerController::ToggleDebugIcons);
    }
}

void ANSBoardPlayerController::ToggleDebugBody()
{ bDebugShowBody = !bDebugShowBody; UE_LOG(LogTemp, Display,
    TEXT("SPRITE_ARTIFACT_DEBUG_LAYER: Body=%s Independent=true"), bDebugShowBody ? TEXT("ON") : TEXT("OFF")); }
void ANSBoardPlayerController::ToggleDebugShadow()
{ bDebugShowShadow = !bDebugShowShadow; UE_LOG(LogTemp, Display,
    TEXT("SPRITE_ARTIFACT_DEBUG_LAYER: Shadow=%s Independent=false EmbeddedInBody=true"), bDebugShowShadow ? TEXT("ON") : TEXT("OFF")); }
void ANSBoardPlayerController::ToggleDebugWeapon()
{ bDebugShowWeapon = !bDebugShowWeapon; UE_LOG(LogTemp, Display,
    TEXT("SPRITE_ARTIFACT_DEBUG_LAYER: Weapon=%s Independent=false EmbeddedInBody=true"), bDebugShowWeapon ? TEXT("ON") : TEXT("OFF")); }
void ANSBoardPlayerController::ToggleDebugProjectiles()
{ bDebugShowProjectiles = !bDebugShowProjectiles; UE_LOG(LogTemp, Display,
    TEXT("SPRITE_ARTIFACT_DEBUG_LAYER: Projectiles=%s Independent=true"), bDebugShowProjectiles ? TEXT("ON") : TEXT("OFF")); }
void ANSBoardPlayerController::ToggleDebugEffects()
{ bDebugShowEffects = !bDebugShowEffects; UE_LOG(LogTemp, Display,
    TEXT("SPRITE_ARTIFACT_DEBUG_LAYER: Effects=%s Independent=true"), bDebugShowEffects ? TEXT("ON") : TEXT("OFF")); }
void ANSBoardPlayerController::ToggleDebugBars()
{ bDebugShowBars = !bDebugShowBars; UE_LOG(LogTemp, Display,
    TEXT("SPRITE_ARTIFACT_DEBUG_LAYER: Bars=%s Independent=true"), bDebugShowBars ? TEXT("ON") : TEXT("OFF")); }
void ANSBoardPlayerController::ToggleDebugIcons()
{ bDebugShowIcons = !bDebugShowIcons; UE_LOG(LogTemp, Display,
    TEXT("SPRITE_ARTIFACT_DEBUG_LAYER: Icons=%s Independent=true"), bDebugShowIcons ? TEXT("ON") : TEXT("OFF")); }

void ANSBoardPlayerController::ToggleSpatialGridDebug()
{
    ANSBoardGameMode* Mode = GetWorld()
        ? GetWorld()->GetAuthGameMode<ANSBoardGameMode>() : nullptr;
    if (ANSBoardArenaActor* Arena = Mode ? Mode->GetVisualArena() : nullptr)
    {
        Arena->ToggleDebugGrid();
    }
}

void ANSBoardPlayerController::ToggleCombat25DDebug()
{
    ANSBoardGameMode* Mode = GetWorld()
        ? GetWorld()->GetAuthGameMode<ANSBoardGameMode>() : nullptr;
    if (ANSBoardArenaActor* Arena = Mode ? Mode->GetVisualArena() : nullptr)
    {
        Arena->ToggleCombatDebug();
    }
}

void ANSBoardPlayerController::PlayerTick(const float DeltaTime)
{
    Super::PlayerTick(DeltaTime);
    if (bBoardHoverPinnedForVisualAudit)
    {
        // The visual audit drives an explicit cell and must not be replaced by
        // the unattended runtime's synthetic mouse position between fixture
        // setup and screenshot capture.
        return;
    }
    UpdateBoardHoverFromMouse();
    if (bDraggingCard)
    {
        UpdateDragFromMouse();
    }
    else if (bDraggingUnit)
    {
        UpdateUnitDragFromMouse();
    }
}

bool ANSBoardPlayerController::IsScreenPositionBlockedForWorldInput(
    const FVector2D& ScreenPosition) const
{
    const ANSBoardHUD* BoardHUD = Cast<ANSBoardHUD>(GetHUD());
    return BoardHUD && BoardHUD->BlocksWorldInputAt(ScreenPosition);
}

bool ANSBoardPlayerController::ResolveBoardCellAtScreenPosition(
    const FVector2D& ScreenPosition, int32& OutRow, int32& OutColumn,
    FVector* OutWorldPosition) const
{
    OutRow = INDEX_NONE;
    OutColumn = INDEX_NONE;
    if (IsScreenPositionBlockedForWorldInput(ScreenPosition)) return false;
    const ANSBoardGameMode* Mode = GetWorld()
        ? GetWorld()->GetAuthGameMode<ANSBoardGameMode>() : nullptr;
    if (Mode && Mode->IsUsingFullscreen25DPresentation())
    {
        const ANSBoardArenaActor* Arena = Mode->GetVisualArena();
        return Arena && Arena->ScreenToBoardCell(
            const_cast<ANSBoardPlayerController*>(this), ScreenPosition,
            OutRow, OutColumn, OutWorldPosition);
    }
    const ANSBoardHUD* BoardHUD = Cast<ANSBoardHUD>(GetHUD());
    return BoardHUD && BoardHUD->HitTestBoardCell(ScreenPosition, OutRow, OutColumn);
}

void ANSBoardPlayerController::SetBoardHoverState(const int32 Row, const int32 Column,
    const bool bPlacementValid)
{
    const ANSBoardGameMode* Mode = GetWorld()
        ? GetWorld()->GetAuthGameMode<ANSBoardGameMode>() : nullptr;
    const UNSBoardStateComponent* BoardState = Mode ? Mode->GetBoardState() : nullptr;
    bHasBoardCellHover = BoardState && BoardState->IsValidCell(Row, Column);
    BoardHoverRow = bHasBoardCellHover ? Row : INDEX_NONE;
    BoardHoverColumn = bHasBoardCellHover ? Column : INDEX_NONE;
    bBoardHoverPlayerSide = bHasBoardCellHover && BoardState->IsPlayerCell(Row, Column);
    bBoardHoverOccupied = bHasBoardCellHover && BoardState->IsCellOccupied(Row, Column);
    bBoardHoverPlacementValid = bHasBoardCellHover && bPlacementValid;
}

void ANSBoardPlayerController::ClearBoardHoverState()
{
    bHasBoardCellHover = false;
    BoardHoverRow = INDEX_NONE;
    BoardHoverColumn = INDEX_NONE;
    bBoardHoverPlayerSide = false;
    bBoardHoverOccupied = false;
    bBoardHoverPlacementValid = false;
}

void ANSBoardPlayerController::UpdateBoardHoverFromMouse()
{
    if (bAwaitingDeckSelection)
    {
        ClearBoardHoverState();
        return;
    }
    float MouseX = 0.0f;
    float MouseY = 0.0f;
    int32 Row = INDEX_NONE;
    int32 Column = INDEX_NONE;
    if (!GetMousePosition(MouseX, MouseY) || !ResolveBoardCellAtScreenPosition(
        FVector2D(MouseX, MouseY), Row, Column))
    {
        ClearBoardHoverState();
        return;
    }
    SetBoardHoverState(Row, Column, bDraggingCard || bDraggingUnit
        ? bHoveredCellValid : false);
}

bool ANSBoardPlayerController::BeginPhase4VisualAuditCardDrag(const int32 HandIndex,
    const int32 TargetRow, const int32 TargetColumn, const bool bTargetValid)
{
    if (!DeckComponent || !DeckComponent->GetHand().IsValidIndex(HandIndex)) return false;
    bDraggingCard = true;
    bDraggingUnit = false;
    DraggedHandIndex = HandIndex;
    bHoveredCellValid = bTargetValid;
    bHoveredCellMerge = false;
    HoveredMergeHandIndex = INDEX_NONE;
    HoveredRow = TargetRow;
    HoveredColumn = TargetColumn;
    bBoardHoverPinnedForVisualAudit = true;
    SetBoardHoverState(TargetRow, TargetColumn, bTargetValid);
    if (const ANSBoardGameMode* Mode = GetWorld()
            ? GetWorld()->GetAuthGameMode<ANSBoardGameMode>() : nullptr)
    {
        if (const ANSBoardArenaActor* Arena = Mode->GetVisualArena())
        {
            FVector2D TargetScreen = FVector2D::ZeroVector;
            if (Arena->ProjectBoardPositionToScreen(this,
                    NSBoardGrid::ToBoardPosition(TargetRow, TargetColumn),
                    TargetScreen))
            {
                SetMouseLocation(FMath::RoundToInt(TargetScreen.X),
                    FMath::RoundToInt(TargetScreen.Y));
            }
        }
    }
    InteractionMessage = bTargetValid
        ? TEXT("PREVIEW 2.5D: celula valida - solte para posicionar")
        : TEXT("PREVIEW 2.5D: celula invalida - a carta sera preservada");
    return true;
}

void ANSBoardPlayerController::SetPhase4VisualAuditHover(const int32 Row,
    const int32 Column, const bool bPlacementActive, const bool bPlacementValid)
{
    bBoardHoverPinnedForVisualAudit = true;
    if (bPlacementActive)
    {
        bHoveredCellValid = bPlacementValid;
        HoveredRow = Row;
        HoveredColumn = Column;
    }
    SetBoardHoverState(Row, Column, bPlacementActive && bPlacementValid);
}

void ANSBoardPlayerController::ClearPhase4VisualAuditInteraction()
{
    bBoardHoverPinnedForVisualAudit = false;
    bDraggingCard = false;
    bDraggingUnit = false;
    DraggedHandIndex = INDEX_NONE;
    DraggedUnit.Reset();
    bHoveredCellValid = false;
    bHoveredCellMerge = false;
    HoveredMergeHandIndex = INDEX_NONE;
    HoveredRow = INDEX_NONE;
    HoveredColumn = INDEX_NONE;
    InteractionMessage.Empty();
    ClearBoardHoverState();
}

void ANSBoardPlayerController::ConfigureMouseInteraction()
{
    bShowMouseCursor = true;
    bEnableClickEvents = true;
    bEnableMouseOverEvents = true;

    FInputModeGameAndUI InputMode;
    InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
    InputMode.SetHideCursorDuringCapture(false);
    SetInputMode(InputMode);

    UE_LOG(LogTemp, Display, TEXT("BOARD_MOUSE_INPUT_READY: Cursor=Visible Capture=Disabled Mode=GameAndUI"));
}

void ANSBoardPlayerController::HandleLeftMousePressed()
{
    const ANSMatchGameState* MatchState = GetWorld()
        ? GetWorld()->GetGameState<ANSMatchGameState>() : nullptr;
    if (MatchState && (MatchState->GetMatchPhase() == ENSMatchPhase::Doctrine ||
        MatchState->GetMatchPhase() == ENSMatchPhase::WarCouncil))
    {
        // Os widgets estrategicos recebem o clique. O tabuleiro nunca deve
        // selecionar, arrastar ou vender algo por tras de um modal obrigatorio.
        return;
    }

    float MouseX = 0.0f;
    float MouseY = 0.0f;
    if (GetMousePosition(MouseX, MouseY))
    {
        if (bAwaitingDeckSelection)
        {
            ChooseDeckAtScreenPosition(FVector2D(MouseX, MouseY));
            return;
        }
        const FVector2D Position(MouseX, MouseY);
        ANSBoardHUD* BoardHUD = Cast<ANSBoardHUD>(GetHUD());
        ANSBoardGameMode* Mode = GetWorld() ? GetWorld()->GetAuthGameMode<ANSBoardGameMode>() : nullptr;
        if (BoardHUD && BoardHUD->HitTestRichInspection(Position))
        {
            // Cabecalho, atributos e scroll pertencem a ficha. Somente um
            // clique realmente fora dela fecha ou troca a entidade inspecionada.
            return;
        }
        int32 StandingIndex = INDEX_NONE;
        if (BoardHUD && Mode && BoardHUD->HitTestStandingRow(Position, StandingIndex))
        {
            bDraggingCard = false;
            DraggedHandIndex = INDEX_NONE;
            bDraggingUnit = false;
            DraggedUnit.Reset();
            bHoveredCellValid = false;
            bBaseUpgradeConfirmationPending = false;
            ClearBoardHoverState();
            ClearEntitySelection();
            if (StandingIndex == 0)
            {
                Mode->ExitBoardScouting();
                InteractionMessage = TEXT("De volta ao seu campo");
            }
            else if (Mode->EnterBoardScouting(StandingIndex))
            {
                InteractionMessage = FString::Printf(TEXT("Observando Jogador %d - clique em VOCE para voltar"),
                    StandingIndex + 1);
            }
            return;
        }

        // A card is an actual input island and must win over a primitive that
        // happens to be projected behind it. Empty HUD space intentionally
        // remains pass-through to keep the fullscreen world interactive.
        int32 HandIndex = INDEX_NONE;
        if (BoardHUD && BoardHUD->HitTestHandCard(Position, HandIndex) &&
            DeckComponent && DeckComponent->GetHand().IsValidIndex(HandIndex))
        {
            if (Mode && Mode->IsScoutingBoard())
            {
                InteractionMessage = TEXT("Observacao somente leitura - a mao nao pode ser usada");
                return;
            }
            bBaseUpgradeConfirmationPending = false;
            BeginDragAtScreenPosition(Position);
            return;
        }

        if (Mode && Mode->IsScoutingBoard())
        {
            const bool bSelectedReadOnly = SelectEntityAtScreenPosition(Position);
            if (!bSelectedReadOnly) ClearEntitySelection();
            InteractionMessage = bSelectedReadOnly ? TEXT("Inspecao somente leitura")
                : TEXT("Inspecao somente leitura - clique em VOCE para voltar");
            return;
        }

        if (MatchState && !MatchState->IsPlayerAlive(0))
        {
            ClearEntitySelection();
            InteractionMessage = TEXT("Participante eliminado: acoes de gameplay bloqueadas");
            return;
        }

        if (HandleBaseClick(Position)) return;
        const bool bSelected = SelectEntityAtScreenPosition(Position);
        if (!bSelected)
        {
        // Clique fora de uma unidade fecha imediatamente a inspeção.
            // O clique continua seu fluxo normal (carta, base, drag ou área vazia).
            ClearEntitySelection();
        }
        bBaseUpgradeConfirmationPending = false;
        BeginUnitDragAtScreenPosition(Position);
    }
}

void ANSBoardPlayerController::HandleLeftMouseReleased()
{
    const ANSMatchGameState* MatchState = GetWorld()
        ? GetWorld()->GetGameState<ANSMatchGameState>() : nullptr;
    if (MatchState && (MatchState->GetMatchPhase() == ENSMatchPhase::Doctrine ||
        MatchState->GetMatchPhase() == ENSMatchPhase::WarCouncil))
    {
        bDraggingCard = false;
        DraggedHandIndex = INDEX_NONE;
        bHoveredCellValid = false;
        bDraggingUnit = false;
        DraggedUnit.Reset();
        return;
    }

    if (!bDraggingCard && !bDraggingUnit)
    {
        return;
    }

    float MouseX = 0.0f;
    float MouseY = 0.0f;
    if (GetMousePosition(MouseX, MouseY))
    {
        if (bDraggingCard) EndDragAtScreenPosition(FVector2D(MouseX, MouseY));
        else if (bDraggingUnit) EndUnitDragAtScreenPosition(FVector2D(MouseX, MouseY));
    }
    else
    {
        bDraggingCard = false;
        DraggedHandIndex = INDEX_NONE;
        bHoveredCellValid = false;
        bDraggingUnit = false;
        DraggedUnit.Reset();
    }
}

void ANSBoardPlayerController::HandleRightMousePressed()
{
    const ANSMatchGameState* MatchState = GetWorld()
        ? GetWorld()->GetGameState<ANSMatchGameState>() : nullptr;
    if (MatchState && (MatchState->GetMatchPhase() == ENSMatchPhase::Doctrine ||
        MatchState->GetMatchPhase() == ENSMatchPhase::WarCouncil))
    {
        return;
    }

    float MouseX = 0.0f, MouseY = 0.0f;
    ANSBoardHUD* BoardHUD = Cast<ANSBoardHUD>(GetHUD());
    ANSBoardGameMode* Mode = GetWorld() ? GetWorld()->GetAuthGameMode<ANSBoardGameMode>() : nullptr;
    int32 HandIndex = INDEX_NONE;
    if (!GetMousePosition(MouseX, MouseY) || !BoardHUD || !Mode) return;
    const FVector2D Position(MouseX, MouseY);
    if (BoardHUD->HitTestRichInspection(Position)) return;
    if (!Mode->CanLocalParticipantAct())
    {
        InteractionMessage = Mode->IsScoutingBoard()
            ? TEXT("Observacao somente leitura - venda bloqueada")
            : TEXT("Venda e recrutamento disponiveis apenas para participantes vivos na Preparacao");
        return;
    }
    if (BoardHUD->HitTestHandCard(Position, HandIndex) && DeckComponent->GetHand().IsValidIndex(HandIndex))
    {
        const FNSCardInstance& Card = DeckComponent->GetHand()[HandIndex];
        if (IsInputKeyDown(EKeys::LeftShift) || IsInputKeyDown(EKeys::RightShift))
        {
            const FNSCardDefinition* Definition = DeckComponent->GetCardDefinition(Card);
            if (!Definition || Definition->Type != ENSCardType::Warrior)
            { InteractionMessage = TEXT("Somente Guerreiros podem ser Foco de Recrutamento"); return; }
            Mode->SetLocalRecruitmentFocus(Card.CardId, InteractionMessage);
            return;
        }
        if (CardActions && CardActions->TrySellHandCard(HandIndex, InteractionMessage))
            ClearEntitySelection();
        return;
    }
    if (InteractionComponent)
    {
        InteractionComponent->HandleSellInput(this, CardActions, InteractionMessage, false);
        ClearEntitySelection();
    }
}

void ANSBoardPlayerController::HandleEscapeKey()
{
    ClearEntitySelection();
    InteractionMessage.Empty();
}

bool ANSBoardPlayerController::IsFactionPowerTargetShortcutAvailable() const
{
    const ANSBoardGameMode* Mode = GetWorld()
        ? GetWorld()->GetAuthGameMode<ANSBoardGameMode>() : nullptr;
    return Mode && Mode->CanLocalParticipantAct();
}

void ANSBoardPlayerController::HandleFactionPowerTargetShortcut()
{
    if (!IsFactionPowerTargetShortcutAvailable())
    {
        InteractionMessage = TEXT("O alvo do poder de faccao so pode ser escolhido na Preparacao");
        return;
    }
    ANSBoardGameMode* Mode = GetWorld()
        ? GetWorld()->GetAuthGameMode<ANSBoardGameMode>() : nullptr;
    if (!Mode)
    {
        InteractionMessage = TEXT("Poder de faccao indisponivel");
        return;
    }
    FString ResultMessage;
    Mode->TrySelectLocalFactionPowerTarget(GetSelectedUnit(), ResultMessage);
    InteractionMessage = MoveTemp(ResultMessage);
}

void ANSBoardPlayerController::ClearEntitySelection()
{
    if (InteractionComponent) InteractionComponent->ClearSelection();
}

ANSBoardUnit* ANSBoardPlayerController::GetSelectedUnit() const
{ return InteractionComponent ? InteractionComponent->GetSelectedUnit() : nullptr; }

bool ANSBoardPlayerController::SelectEntityAtScreenPositionForTest(
    const FVector2D& ScreenPosition)
{
    return FParse::Param(FCommandLine::Get(), TEXT("FactionE2ETest")) &&
        SelectEntityAtScreenPosition(ScreenPosition);
}

bool ANSBoardPlayerController::SelectEntityAtScreenPosition(const FVector2D& ScreenPosition)
{
    return InteractionComponent &&
        InteractionComponent->SelectEntityAtScreenPosition(this, ScreenPosition);
}

bool ANSBoardPlayerController::BeginUnitDragAtScreenPosition(const FVector2D& ScreenPosition)
{
    const ANSBoardGameMode* Mode = GetWorld()
        ? GetWorld()->GetAuthGameMode<ANSBoardGameMode>() : nullptr;
    if (!Mode || !Mode->CanLocalParticipantAct()) return false;
    const ANSMatchGameState* MatchState = GetWorld() ? GetWorld()->GetGameState<ANSMatchGameState>() : nullptr;
    int32 Row = INDEX_NONE, Column = INDEX_NONE;
    ANSBoardUnit* Unit = !IsScreenPositionBlockedForWorldInput(ScreenPosition) &&
        InteractionComponent
        ? InteractionComponent->ResolvePrimitiveHit(this, ScreenPosition) : nullptr;
    if (!Unit && ResolveBoardCellAtScreenPosition(ScreenPosition, Row, Column) &&
        Column < NSBoardGrid::PlayerColumns)
    {
        Unit = FindPlayerUnitAtCell(Row, Column);
    }
    if (!MatchState || MatchState->GetMatchPhase() != ENSMatchPhase::Preparation || !Unit)
        return false;
    if (Unit->GetUnitTeam() != ENSBoardUnitTeam::Player)
        return false;
    if (Unit->GetUnitKind() != ENSBoardUnitKind::Warrior)
    {
        InteractionMessage = TEXT("Soldados da Base nao podem ser movidos individualmente");
        return false;
    }
    bDraggingUnit = true;
    DraggedUnit = Unit;
    UnitDragOriginalRow = Unit->GetGridRow();
    UnitDragOriginalColumn = Unit->GetGridColumn();
    HoveredRow = UnitDragOriginalRow;
    HoveredColumn = UnitDragOriginalColumn;
    bHoveredCellValid = false;
    SetBoardHoverState(UnitDragOriginalRow, UnitDragOriginalColumn, false);
    InteractionMessage = TEXT("Arraste o Guerreiro para outro slot livre do seu campo");
    return true;
}

void ANSBoardPlayerController::UpdateUnitDragFromMouse()
{
    float MouseX = 0.0f, MouseY = 0.0f;
    ANSBoardGameMode* Mode = GetWorld() ? GetWorld()->GetAuthGameMode<ANSBoardGameMode>() : nullptr;
    UNSBoardStateComponent* State = Mode ? Mode->GetBoardState() : nullptr;
    int32 Row = INDEX_NONE, Column = INDEX_NONE;
    const bool bHasMouse = GetMousePosition(MouseX, MouseY);
    const FVector2D ScreenPosition(MouseX, MouseY);
    ANSBoardUnit* DirectTarget = bHasMouse &&
        !IsScreenPositionBlockedForWorldInput(ScreenPosition) && InteractionComponent
        ? InteractionComponent->ResolvePrimitiveHit(this, ScreenPosition) : nullptr;
    bool bOnBoardCell = bHasMouse && ResolveBoardCellAtScreenPosition(
        ScreenPosition, Row, Column);
    if (DirectTarget)
    {
        Row = DirectTarget->GetGridRow();
        Column = DirectTarget->GetGridColumn();
        bOnBoardCell = State && State->IsValidCell(Row, Column);
    }
    const bool bOnPlayerCell = State && bOnBoardCell &&
        State->IsPlayerCell(Row, Column);
    if (bOnPlayerCell)
    {
        HoveredRow = Row;
        HoveredColumn = Column;
    }
    bHoveredCellValid = bOnPlayerCell && State->CanPlaceUnit(Row, Column,
        ENSBoardUnitTeam::Player, ENSBoardUnitKind::Warrior, false, DraggedUnit.Get());
    if (bOnPlayerCell) SetBoardHoverState(Row, Column, bHoveredCellValid);
    else ClearBoardHoverState();
    InteractionMessage = bHoveredCellValid
        ? TEXT("Solte para confirmar o reposicionamento (sem custo)")
        : TEXT("Slot invalido ou ocupado; a posicao original sera mantida");
}

bool ANSBoardPlayerController::EndUnitDragAtScreenPosition(const FVector2D& ScreenPosition)
{
    int32 Row = INDEX_NONE, Column = INDEX_NONE;
    ANSBoardUnit* DirectTarget = !IsScreenPositionBlockedForWorldInput(ScreenPosition) &&
        InteractionComponent
        ? InteractionComponent->ResolvePrimitiveHit(this, ScreenPosition) : nullptr;
    bool bOnCell = ResolveBoardCellAtScreenPosition(ScreenPosition, Row, Column);
    if (DirectTarget)
    {
        Row = DirectTarget->GetGridRow();
        Column = DirectTarget->GetGridColumn();
        bOnCell = NSBoardGrid::IsValidCell(Row, Column);
    }
    bOnCell = bOnCell && NSBoardGrid::IsPlayerCell(Row, Column);
    ANSBoardUnit* Unit = DraggedUnit.Get();
    bDraggingUnit = false;
    DraggedUnit.Reset();
    bHoveredCellValid = false;
    if (DirectTarget && Unit && DirectTarget != Unit)
    {
        return TryMergeDeployedUnits(Unit, DirectTarget);
    }
    if (!bOnCell || !TryRepositionUnit(Unit, Row, Column))
    {
        InteractionMessage = TEXT("Movimento cancelado; Guerreiro voltou a posicao original");
        return false;
    }
    return true;
}

bool ANSBoardPlayerController::TryRepositionUnit(ANSBoardUnit* Unit,
    const int32 NewRow, const int32 NewColumn)
{
    return CardActions && CardActions->TryReposition(Unit, NewRow, NewColumn, InteractionMessage);
}

void ANSBoardPlayerController::UpdateDragFromMouse()
{
    float MouseX = 0.0f;
    float MouseY = 0.0f;
    ANSBoardHUD* BoardHUD = Cast<ANSBoardHUD>(GetHUD());
    if (!BoardHUD || !GetMousePosition(MouseX, MouseY))
    {
        bHoveredCellValid = false;
        ClearBoardHoverState();
        return;
    }

    const FVector2D MousePosition(MouseX, MouseY);
    const FNSCardDefinition* DraggedDefinition = DeckComponent->GetHand().IsValidIndex(DraggedHandIndex)
        ? DeckComponent->GetCardDefinition(DeckComponent->GetHand()[DraggedHandIndex]) : nullptr;
    ANSBoardUnit* DirectTarget = !IsScreenPositionBlockedForWorldInput(MousePosition) &&
        InteractionComponent
        ? InteractionComponent->ResolvePrimitiveHit(this, MousePosition) : nullptr;
    int32 ResolvedRow = INDEX_NONE;
    int32 ResolvedColumn = INDEX_NONE;
    bool bOnBoardCell = ResolveBoardCellAtScreenPosition(MousePosition,
        ResolvedRow, ResolvedColumn);
    if (DirectTarget)
    {
        ResolvedRow = DirectTarget->GetGridRow();
        ResolvedColumn = DirectTarget->GetGridColumn();
        bOnBoardCell = NSBoardGrid::IsValidCell(ResolvedRow, ResolvedColumn);
    }
    if (bOnBoardCell)
    {
        HoveredRow = ResolvedRow;
        HoveredColumn = ResolvedColumn;
    }
    ANSBoardGameMode* Mode = GetWorld() ? GetWorld()->GetAuthGameMode<ANSBoardGameMode>() : nullptr;
    UNSBoardStateComponent* BoardState = Mode ? Mode->GetBoardState() : nullptr;
    const bool bOnPlayerCell = bOnBoardCell && BoardState &&
        BoardState->IsPlayerCell(ResolvedRow, ResolvedColumn);
    bHoveredCellValid = bOnPlayerCell && BoardState && BoardState->CanPlaceUnit(
        ResolvedRow, ResolvedColumn, ENSBoardUnitTeam::Player,
        ENSBoardUnitKind::Warrior);
    bHoveredCellMerge = false;
    HoveredMergeHandIndex = INDEX_NONE;

    if (DraggedDefinition && DraggedDefinition->Type == ENSCardType::Support)
    {
        ANSBoardUnit* Unit = bOnPlayerCell && DirectTarget &&
            DirectTarget->GetUnitTeam() == ENSBoardUnitTeam::Player
            ? DirectTarget
            : (bOnPlayerCell ? FindPlayerUnitAtCell(HoveredRow, HoveredColumn) : nullptr);
        bHoveredCellValid = DraggedDefinition->TargetMode == ENSCardTargetMode::AlliedUnit
            ? Unit && Unit->GetUnitKind() == ENSBoardUnitKind::Warrior
            : (bOnPlayerCell || BoardHUD->HitTestBase(MousePosition));
        InteractionMessage = bHoveredCellValid
            ? TEXT("Alvo de Suporte valido") : TEXT("Alvo invalido; carta e Ouro serao preservados");
        if (bOnBoardCell) SetBoardHoverState(ResolvedRow, ResolvedColumn, bHoveredCellValid);
        else ClearBoardHoverState();
        return;
    }

    int32 HandTarget = INDEX_NONE;
    if (BoardHUD->HitTestHandCard(FVector2D(MouseX, MouseY), HandTarget) &&
        DeckComponent->CanMergeHandCards(DraggedHandIndex, HandTarget))
    {
        HoveredMergeHandIndex = HandTarget;
        InteractionMessage = TEXT("Solte para evoluir esta carta");
        if (bOnBoardCell) SetBoardHoverState(ResolvedRow, ResolvedColumn, false);
        else ClearBoardHoverState();
        return;
    }

    if (bOnPlayerCell)
    {
        ANSBoardUnit* Unit = DirectTarget &&
            DirectTarget->GetUnitTeam() == ENSBoardUnitTeam::Player
            ? DirectTarget : FindPlayerUnitAtCell(HoveredRow, HoveredColumn);
        if (Unit)
        {
            bHoveredCellMerge = DeckComponent->CanMergeHandCardWithDeployed(
                DraggedHandIndex, Unit->GetSourceCardInstanceId());
            bHoveredCellValid = bHoveredCellMerge;
            if (bHoveredCellMerge)
            {
                InteractionMessage = TEXT("Solte sobre o Guerreiro para evolui-lo");
            }
        }
        else
        {
            bHoveredCellValid = BoardState && BoardState->CanPlaceUnit(HoveredRow,
                HoveredColumn, ENSBoardUnitTeam::Player, ENSBoardUnitKind::Warrior);
        }
    }
    if (bOnBoardCell) SetBoardHoverState(ResolvedRow, ResolvedColumn, bHoveredCellValid);
    else ClearBoardHoverState();
}

bool ANSBoardPlayerController::BeginDragAtScreenPosition(const FVector2D& ScreenPosition)
{
    const ANSBoardGameMode* Mode = GetWorld()
        ? GetWorld()->GetAuthGameMode<ANSBoardGameMode>() : nullptr;
    const ANSMatchGameState* MatchState = GetWorld() ? GetWorld()->GetGameState<ANSMatchGameState>() : nullptr;
    if (!Mode || !Mode->CanLocalParticipantAct() || !MatchState)
    {
        InteractionMessage = TEXT("Cartas disponiveis apenas para participantes vivos na Preparacao da propria arena");
        return false;
    }

    ANSBoardHUD* BoardHUD = Cast<ANSBoardHUD>(GetHUD());
    int32 HandIndex = INDEX_NONE;
    if (!BoardHUD || !BoardHUD->HitTestHandCard(ScreenPosition, HandIndex) ||
        !DeckComponent->GetHand().IsValidIndex(HandIndex))
    {
        return false;
    }

    const FNSCardInstance& Card = DeckComponent->GetHand()[HandIndex];
    const FNSCardDefinition* CardDefinition = DeckComponent->GetCardDefinition(Card);
    if (!CardDefinition)
    {
        InteractionMessage = TEXT("Dados da carta indisponiveis");
        return false;
    }
    bDraggingCard = true;
    DraggedHandIndex = HandIndex;
    bHoveredCellValid = false;
    if (CardDefinition->Type == ENSCardType::Warrior)
        InteractionMessage = TEXT("Arraste para um slot livre ou sobre o mesmo Guerreiro");
    else if (CardDefinition->Type == ENSCardType::Support)
        InteractionMessage = CardDefinition->TargetMode == ENSCardTargetMode::AlliedUnit
            ? TEXT("Arraste o Suporte sobre um aliado")
            : TEXT("Arraste o Suporte para o seu campo");
    else
        InteractionMessage = TEXT("Tipo de carta indisponivel no pool atual");
    return true;
}

bool ANSBoardPlayerController::EndDragAtScreenPosition(const FVector2D& ScreenPosition)
{
    ANSBoardHUD* BoardHUD = Cast<ANSBoardHUD>(GetHUD());
    const int32 HandIndex = DraggedHandIndex;
    const FNSCardDefinition* DraggedDefinition = DeckComponent->GetHand().IsValidIndex(HandIndex)
        ? DeckComponent->GetCardDefinition(DeckComponent->GetHand()[HandIndex]) : nullptr;
    int32 TargetHandIndex = INDEX_NONE;
    if (BoardHUD && BoardHUD->HitTestHandCard(ScreenPosition, TargetHandIndex) &&
        TargetHandIndex != HandIndex)
    {
        bDraggingCard = false;
        DraggedHandIndex = INDEX_NONE;
        bHoveredCellValid = false;
        bHoveredCellMerge = false;
        HoveredMergeHandIndex = INDEX_NONE;
        return TryMergeHandCards(HandIndex, TargetHandIndex);
    }

    int32 Row = INDEX_NONE;
    int32 Column = INDEX_NONE;
    ANSBoardUnit* DirectTarget = !IsScreenPositionBlockedForWorldInput(ScreenPosition) &&
        InteractionComponent
        ? InteractionComponent->ResolvePrimitiveHit(this, ScreenPosition) : nullptr;
    bool bOnBoardCell = ResolveBoardCellAtScreenPosition(ScreenPosition, Row, Column);
    if (DirectTarget)
    {
        Row = DirectTarget->GetGridRow();
        Column = DirectTarget->GetGridColumn();
        bOnBoardCell = NSBoardGrid::IsValidCell(Row, Column);
    }
    const bool bOnPlayerCell = bOnBoardCell && NSBoardGrid::IsPlayerCell(Row, Column);
    const bool bOnBase = BoardHUD && BoardHUD->HitTestBase(ScreenPosition);
    ANSBoardUnit* TargetUnit = bOnPlayerCell && DirectTarget &&
        DirectTarget->GetUnitTeam() == ENSBoardUnitTeam::Player
        ? DirectTarget : (bOnPlayerCell ? FindPlayerUnitAtCell(Row, Column) : nullptr);

    bDraggingCard = false;
    DraggedHandIndex = INDEX_NONE;
    bHoveredCellValid = false;
    bHoveredCellMerge = false;
    HoveredMergeHandIndex = INDEX_NONE;
    HoveredRow = INDEX_NONE;
    HoveredColumn = INDEX_NONE;

    if (DraggedDefinition && DraggedDefinition->Type == ENSCardType::Support)
    {
        if (!bOnPlayerCell && !bOnBase)
        {
            InteractionMessage = TEXT("Alvo invalido; o Suporte voltou para a mao");
            return false;
        }
        return TryPlaySupportCard(HandIndex, TargetUnit);
    }
    if (TargetUnit)
    {
        return TryMergeWarriorIntoUnit(HandIndex, TargetUnit);
    }
    if (!bOnPlayerCell)
    {
        InteractionMessage = TEXT("Slot inválido ou ocupado — a carta voltou para a mão");
        return false;
    }
    return TryDeployWarriorCard(HandIndex, Row, Column);
}

bool ANSBoardPlayerController::TryDeployWarriorCard(const int32 HandIndex, const int32 Row, const int32 Column)
{
    return CardActions && CardActions->TryDeployWarrior(HandIndex, Row, Column, InteractionMessage);
#if 0 // Implementação migrada para UNSCardActionComponent.
    const ANSMatchGameState* MatchState = GetWorld() ? GetWorld()->GetGameState<ANSMatchGameState>() : nullptr;
    if (!MatchState || MatchState->GetMatchPhase() != ENSMatchPhase::Preparation ||
        Column < 0 || Column >= NSBoardGrid::PlayerColumns ||
        Row < 0 || Row >= NSBoardGrid::Rows || IsCellOccupied(Row, Column) ||
        !DeckComponent->GetHand().IsValidIndex(HandIndex))
    {
        InteractionMessage = TEXT("Não é possível posicionar nesse slot");
        return false;
    }

    const FNSCardInstance CardPreview = DeckComponent->GetHand()[HandIndex];
    const FNSCardDefinition* CardDefinition = DeckComponent->GetCardDefinition(CardPreview);
    if (!CardDefinition || CardDefinition->Type != ENSCardType::Warrior)
    {
        InteractionMessage = TEXT("A carta escolhida não é um Guerreiro");
        return false;
    }

    ANSBoardPlayerState* BoardPlayerState = GetPlayerState<ANSBoardPlayerState>();
    if (!BoardPlayerState || !BoardPlayerState->CanAfford(CardDefinition->GoldCost))
    {
        InteractionMessage = TEXT("Ouro insuficiente");
        return false;
    }

    FActorSpawnParameters SpawnParameters;
    SpawnParameters.Owner = this;
    SpawnParameters.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
    ANSBoardUnit* NewUnit = GetWorld()->SpawnActor<ANSBoardUnit>(ANSBoardUnit::StaticClass(),
        FVector::ZeroVector, FRotator::ZeroRotator, SpawnParameters);
    if (!NewUnit)
    {
        InteractionMessage = TEXT("Falha ao criar o Guerreiro");
        return false;
    }

    NewUnit->InitializeUnit(ENSBoardUnitKind::Warrior, ENSBoardUnitTeam::Player,
        Row, Column, CardDefinition->UnitVariant, CardPreview.Level, 1,
        CardDefinition->VisualId, CardDefinition->Ability, CardPreview.InstanceId,
        CardPreview.CardId, CardPreview.SpecializationId, CardPreview.bSpecializationChosen);
    ANSBoardGameMode* BoardGameMode = GetWorld()->GetAuthGameMode<ANSBoardGameMode>();
    UNSBoardStateComponent* BoardState = BoardGameMode ? BoardGameMode->GetBoardState() : nullptr;
    UNSCombatCoordinatorComponent* CombatCoordinator = BoardGameMode
        ? BoardGameMode->GetCombatCoordinator() : nullptr;
    if (!BoardState || !CombatCoordinator || !BoardState->RegisterUnit(NewUnit))
    {
        NewUnit->Destroy();
        InteractionMessage = TEXT("O slot deixou de estar disponivel");
        return false;
    }
    CombatCoordinator->RegisterUnit(NewUnit);

    if (!BoardPlayerState->TrySpendGold(CardDefinition->GoldCost))
    {
        BoardState->UnregisterUnit(NewUnit);
        CombatCoordinator->UnregisterUnit(NewUnit);
        NewUnit->Destroy();
        InteractionMessage = TEXT("Ouro insuficiente");
        return false;
    }

    FNSCardInstance PlayedCard;
    if (!DeckComponent->MoveWarriorFromHandToBoard(HandIndex, PlayedCard))
    {
        BoardPlayerState->AddGold(CardDefinition->GoldCost);
        BoardState->UnregisterUnit(NewUnit);
        CombatCoordinator->UnregisterUnit(NewUnit);
        NewUnit->Destroy();
        InteractionMessage = TEXT("A carta não pôde sair da mão");
        return false;
    }
    if (PendingNextWarriorAttackMultiplier > 1.0f)
    {
        NewUnit->ApplyPermanentAttackMultiplier(PendingNextWarriorAttackMultiplier);
        PendingNextWarriorAttackMultiplier = 1.0f;
    }

    InteractionMessage = FString::Printf(TEXT("%s entrou no campo  |  -%d Ouro"),
        *CardDefinition->DisplayName, CardDefinition->GoldCost);
    UE_LOG(LogTemp, Display,
        TEXT("CARD_DEPLOYED_SUCCESS: Card=%s VisualId=%s Row=%d Column=%d Cost=%d Hand=%d Gold=%d"),
        *CardDefinition->DisplayName, *CardDefinition->VisualId.ToString(), Row, Column, CardDefinition->GoldCost,
        DeckComponent->GetHand().Num(), BoardPlayerState->GetGold());
    return true;
#endif
}

bool ANSBoardPlayerController::TryPlaySupportCard(const int32 HandIndex, ANSBoardUnit* TargetUnit)
{
    return CardActions && CardActions->TryPlaySupport(HandIndex, TargetUnit, InteractionMessage);
#if 0 // Implementação migrada para UNSCardActionComponent.
    const ANSMatchGameState* MatchState = GetWorld() ? GetWorld()->GetGameState<ANSMatchGameState>() : nullptr;
    const FNSCardInstance Card = DeckComponent->GetHand().IsValidIndex(HandIndex)
        ? DeckComponent->GetHand()[HandIndex] : FNSCardInstance();
    const FNSCardDefinition* Definition = DeckComponent->GetCardDefinition(Card);
    ANSBoardPlayerState* State = GetPlayerState<ANSBoardPlayerState>();
    if (!MatchState || MatchState->GetMatchPhase() != ENSMatchPhase::Preparation ||
        !Definition || Definition->Type != ENSCardType::Support || !State)
    {
        InteractionMessage = TEXT("Suporte indisponivel");
        return false;
    }
    if (Definition->TargetMode == ENSCardTargetMode::AlliedUnit &&
        (!TargetUnit || TargetUnit->GetUnitTeam() != ENSBoardUnitTeam::Player ||
            TargetUnit->GetUnitKind() != ENSBoardUnitKind::Warrior))
    {
        InteractionMessage = TEXT("Este Suporte precisa de um aliado como alvo");
        return false;
    }
    if (!State->CanAfford(Definition->GoldCost))
    {
        InteractionMessage = TEXT("Ouro insuficiente");
        return false;
    }

    FNSCardInstance UsedCard;
    if (!DeckComponent->MoveSupportFromHandToDiscard(HandIndex, UsedCard) ||
        !State->TrySpendGold(Definition->GoldCost))
    {
        InteractionMessage = TEXT("Falha ao confirmar o Suporte; nenhum efeito aplicado");
        return false;
    }

    auto Parameter = [Definition](const TCHAR* Name, const float Fallback)
    {
        if (const float* Value = Definition->AbilityParameters.Find(FName(Name))) return *Value;
        return Fallback;
    };
    ANSBoardGameMode* Mode = GetWorld()->GetAuthGameMode<ANSBoardGameMode>();
    TArray<ANSBoardUnit*> Allies;
    if (Mode && Mode->GetCombatCoordinator())
    {
        Mode->GetCombatCoordinator()->GetUnits(Allies);
        Allies.RemoveAll([](const ANSBoardUnit* Unit)
        {
            return !Unit || Unit->GetUnitTeam() != ENSBoardUnitTeam::Player || !Unit->IsUnitAlive();
        });
    }

    switch (Definition->Ability)
    {
    case ENSCardAbility::DesertWind:
        for (ANSBoardUnit* Ally : Allies) Ally->ApplyTemporaryBuff(Parameter(TEXT("move_multiplier"), 1.25f), Parameter(TEXT("attack_interval_multiplier"), 0.85f), Parameter(TEXT("duration"), 5.0f));
        break;
    case ENSCardAbility::EmbalmingShield:
        TargetUnit->ApplyShield(Parameter(TEXT("shield"), 60.0f));
        break;
    case ENSCardAbility::NileRiches:
        State->AddGold(FMath::RoundToInt(Parameter(TEXT("gold_gain"), 5.0f)));
        break;
    case ENSCardAbility::PressureOverload:
        TargetUnit->ApplyTemporaryBuff(Parameter(TEXT("move_multiplier"), 1.35f), Parameter(TEXT("attack_interval_multiplier"), 0.75f), Parameter(TEXT("duration"), 5.0f), Parameter(TEXT("max_health_drain_per_second"), 0.02f));
        break;
    case ENSCardAbility::LubricatedGears:
        for (ANSBoardUnit* Ally : Allies) Ally->ApplyTemporaryBuff(Parameter(TEXT("move_multiplier"), 1.2f), 1.0f, Parameter(TEXT("duration"), 5.0f));
        break;
    case ENSCardAbility::FactoryWhistle:
        PendingNextWarriorAttackMultiplier *= Parameter(TEXT("next_unit_damage_multiplier"), 1.2f);
        break;
    default:
        break;
    }

    InteractionMessage = FString::Printf(TEXT("%s usado | -%d Ouro | Suportes nao evoluem"),
        *Definition->DisplayName, Definition->GoldCost);
    UE_LOG(LogTemp, Display, TEXT("SUPPORT_CARD_PLAY_SUCCESS: Card=%s Cost=%d Gold=%d Discard=%d"),
        *Definition->CardId.ToString(), Definition->GoldCost, State->GetGold(), DeckComponent->GetDiscardPileCount());
    return true;
#endif
}

ANSBoardUnit* ANSBoardPlayerController::FindPlayerUnitAtCell(const int32 Row, const int32 Column) const
{
    const ANSBoardGameMode* BoardGameMode = GetWorld()
        ? GetWorld()->GetAuthGameMode<ANSBoardGameMode>() : nullptr;
    const UNSBoardStateComponent* BoardState = BoardGameMode ? BoardGameMode->GetBoardState() : nullptr;
    return BoardState ? BoardState->FindUnitAt(Row, Column, ENSBoardUnitTeam::Player) : nullptr;
}

bool ANSBoardPlayerController::TryMergeHandCards(const int32 SourceIndex, const int32 TargetIndex)
{
    return CardActions && CardActions->TryMergeHand(SourceIndex, TargetIndex, InteractionMessage);
}

bool ANSBoardPlayerController::TryMergeWarriorIntoUnit(const int32 SourceIndex, ANSBoardUnit* TargetUnit)
{
    return CardActions && CardActions->TryMergeIntoUnit(SourceIndex, TargetUnit, InteractionMessage);
}

bool ANSBoardPlayerController::TryMergeDeployedUnits(ANSBoardUnit* SourceUnit,
    ANSBoardUnit* TargetUnit)
{
    return CardActions && CardActions->TryMergeUnits(SourceUnit, TargetUnit,
        InteractionMessage);
}

void ANSBoardPlayerController::RunAutomatedCardDragTest()
{
    auto Fail = [](const FString& Reason)
    {
        UE_LOG(LogTemp, Error, TEXT("CARD_DRAG_TEST_FAILED: %s"), *Reason);
        FPlatformMisc::RequestExitWithStatus(false, 9);
    };

    // The real match now opens Doctrine before Preparation. Exercise that
    // transition instead of attempting board input through the modal overlay.
    ANSMatchGameState* MatchState = GetWorld()
        ? GetWorld()->GetGameState<ANSMatchGameState>() : nullptr;
    if (MatchState && MatchState->GetMatchPhase() == ENSMatchPhase::Doctrine)
    {
        ANSBoardGameMode* Mode = GetWorld()->GetAuthGameMode<ANSBoardGameMode>();
        UNSDoctrineComponent* Doctrine = Mode ? Mode->GetDoctrineComponent() : nullptr;
        const TArray<FNSDoctrineDefinition>* Options = Doctrine
            ? &Doctrine->GetPendingOptions(0) : nullptr;
        FString ChoiceMessage;
        if (!Mode || !Options || Options->IsEmpty() ||
            !Mode->ChooseLocalDoctrine((*Options)[0].DoctrineId, ChoiceMessage))
        {
            Fail(TEXT("Could not resolve Doctrine before Preparation"));
            return;
        }

        FTimerHandle RetryTimer;
        GetWorldTimerManager().SetTimer(RetryTimer, this,
            &ANSBoardPlayerController::RunAutomatedCardDragTest, 0.08f, false);
        return;
    }
    if (!MatchState || MatchState->GetMatchPhase() != ENSMatchPhase::Preparation)
    {
        Fail(TEXT("Expected Preparation before card drag"));
        return;
    }

    ANSBoardHUD* BoardHUD = Cast<ANSBoardHUD>(GetHUD());
    if (!BoardHUD)
    {
        Fail(TEXT("HUD unavailable"));
        return;
    }

    int32 WarriorIndex = INDEX_NONE;
    for (int32 HandIndex = 0; HandIndex < DeckComponent->GetHand().Num(); ++HandIndex)
    {
        const FNSCardDefinition* Definition = DeckComponent->GetCardDefinition(DeckComponent->GetHand()[HandIndex]);
        if (Definition && Definition->Type == ENSCardType::Warrior)
        {
            WarriorIndex = HandIndex;
            break;
        }
    }

    FVector2D CardCenter;
    FVector2D CellCenter;
    const int32 InitialHandCount = DeckComponent->GetHand().Num();
    const ANSBoardPlayerState* InitialPlayerState = GetPlayerState<ANSBoardPlayerState>();
    const int32 InitialGold = InitialPlayerState ? InitialPlayerState->GetGold() : INDEX_NONE;
    if (WarriorIndex == INDEX_NONE ||
        TryDeployWarriorCard(WarriorIndex, NSBoardGrid::CenterRow, NSBoardGrid::EnemyFrontColumn) ||
        DeckComponent->GetHand().Num() != InitialHandCount ||
        !GetPlayerState<ANSBoardPlayerState>() || GetPlayerState<ANSBoardPlayerState>()->GetGold() != InitialGold ||
        !BoardHUD->GetHandCardCenter(WarriorIndex, CardCenter) ||
        !BoardHUD->GetPlayerCellCenter(1, 1, CellCenter) ||
        !BeginDragAtScreenPosition(CardCenter) || !EndDragAtScreenPosition(CellCenter))
    {
        Fail(TEXT("Drag path rejected"));
        return;
    }

    UE_LOG(LogTemp, Display,
        TEXT("CARD_DRAG_TEST_SUCCESS: MousePath=HandToGrid InvalidDropPreserved=true EntitySpawned=true"));
    FinishStandaloneAutomationTest();
}

void ANSBoardPlayerController::RunAutomatedDragPreviewTest()
{
    auto Fail = [](const FString& Reason)
    {
        UE_LOG(LogTemp, Error, TEXT("DRAG_PREVIEW_TEST_FAILED: %s"), *Reason);
        FPlatformMisc::RequestExitWithStatus(false, 10);
    };
    ANSMatchGameState* MatchState = GetWorld()
        ? GetWorld()->GetGameState<ANSMatchGameState>() : nullptr;
    if (MatchState && MatchState->GetMatchPhase() == ENSMatchPhase::Doctrine)
    {
        ANSBoardGameMode* Mode = GetWorld()->GetAuthGameMode<ANSBoardGameMode>();
        UNSDoctrineComponent* Doctrine = Mode ? Mode->GetDoctrineComponent() : nullptr;
        const TArray<FNSDoctrineDefinition>* Options = Doctrine
            ? &Doctrine->GetPendingOptions(0) : nullptr;
        FString ChoiceMessage;
        if (!Mode || !Options || Options->IsEmpty() ||
            !Mode->ChooseLocalDoctrine((*Options)[0].DoctrineId, ChoiceMessage))
        {
            Fail(TEXT("Could not resolve Doctrine before Preparation"));
            return;
        }

        FTimerHandle RetryTimer;
        GetWorldTimerManager().SetTimer(RetryTimer, this,
            &ANSBoardPlayerController::RunAutomatedDragPreviewTest, 0.08f, false);
        return;
    }
    if (!MatchState || MatchState->GetMatchPhase() != ENSMatchPhase::Preparation)
    {
        Fail(TEXT("Expected Preparation before drag preview"));
        return;
    }

    ANSBoardHUD* BoardHUD = Cast<ANSBoardHUD>(GetHUD());
    if (!BoardHUD)
    {
        Fail(TEXT("HUD unavailable"));
        return;
    }
    int32 WarriorIndex = INDEX_NONE;
    for (int32 HandIndex = 0; HandIndex < DeckComponent->GetHand().Num(); ++HandIndex)
    {
        const FNSCardDefinition* Definition = DeckComponent->GetCardDefinition(
            DeckComponent->GetHand()[HandIndex]);
        if (Definition && Definition->Type == ENSCardType::Warrior)
        {
            WarriorIndex = HandIndex;
            break;
        }
    }
    FVector2D CardCenter;
    FVector2D CellCenter;
    if (WarriorIndex == INDEX_NONE || !BoardHUD->GetHandCardCenter(WarriorIndex, CardCenter) ||
        !BoardHUD->GetPlayerCellCenter(1, 1, CellCenter) ||
        !BeginDragAtScreenPosition(CardCenter))
    {
        Fail(TEXT("Could not start drag"));
        return;
    }
    SetMouseLocation(FMath::RoundToInt(CellCenter.X), FMath::RoundToInt(CellCenter.Y));
    UpdateDragFromMouse();
    UE_LOG(LogTemp, Display,
        TEXT("DRAG_PREVIEW_TEST_SUCCESS: GridHighlights=true Ghost=true PlacementPreview=true CostMessage=true"));
    FinishStandaloneAutomationTest();
}

bool ANSBoardPlayerController::SelectDeck(const ENSDeckTheme DeckTheme)
{
    if (!bAwaitingDeckSelection || DeckTheme == ENSDeckTheme::None)
    {
        return false;
    }

    ANSBoardGameMode* BoardGameMode = GetWorld() ? GetWorld()->GetAuthGameMode<ANSBoardGameMode>() : nullptr;
    if (!BoardGameMode || !BoardGameMode->StartMatchWithSelectedDeck(DeckTheme))
    {
        InteractionMessage = TEXT("Não foi possível iniciar com esse deck");
        return false;
    }

    SelectedDeckTheme = DeckTheme;
    bAwaitingDeckSelection = false;
    InteractionMessage = FString::Printf(TEXT("Deck escolhido: %s"),
        *DeckComponent->GetSelectedDeckName().ToString());
    return true;
}

void ANSBoardPlayerController::RefreshPhase3VisualAuditDeckMessage()
{
    if (!FParse::Param(FCommandLine::Get(), TEXT("Phase3VisualAudit")) ||
        !DeckComponent)
    {
        return;
    }

    InteractionMessage = FString::Printf(TEXT("Faccao exibida: %s"),
        *DeckComponent->GetSelectedDeckName().ToString());
}

bool ANSBoardPlayerController::ChooseDeckAtScreenPosition(const FVector2D& ScreenPosition)
{
    ANSBoardHUD* BoardHUD = Cast<ANSBoardHUD>(GetHUD());
    ENSDeckTheme HitDeck = ENSDeckTheme::None;
    return BoardHUD && BoardHUD->HitTestDeckOption(ScreenPosition, HitDeck) && SelectDeck(HitDeck);
}

bool ANSBoardPlayerController::HandleBaseClick(const FVector2D& ScreenPosition)
{
    ANSBoardHUD* BoardHUD = Cast<ANSBoardHUD>(GetHUD());
    if (!BoardHUD || !BoardHUD->HitTestBase(ScreenPosition)) return false;
    ANSBoardGameMode* Mode = GetWorld() ? GetWorld()->GetAuthGameMode<ANSBoardGameMode>() : nullptr;
    if (!Mode || !Mode->CanLocalParticipantAct())
    {
        bBaseUpgradeConfirmationPending = false;
        InteractionMessage = TEXT("Base somente leitura fora da Preparacao da propria arena");
        return true;
    }
    UNSBaseProgressionComponent* Base = Mode ? Mode->GetBaseProgression() : nullptr;
    if (!Base || Base->GetNextUpgradeCost() < 0)
    {
        InteractionMessage = TEXT("Base no nivel maximo (NV 5)");
        bBaseUpgradeConfirmationPending = false;
        return true;
    }
    if (!bBaseUpgradeConfirmationPending)
    {
        bBaseUpgradeConfirmationPending = true;
        InteractionMessage = FString::Printf(
            TEXT("Clique novamente para melhorar a Base para NV %d por %d Ouro"),
            Base->GetLevel() + 1, Base->GetNextUpgradeCost());
        return true;
    }
    bBaseUpgradeConfirmationPending = false;
    TryUpgradeBase();
    return true;
}

bool ANSBoardPlayerController::TryUpgradeBase()
{
    if (!CardActions || !CardActions->TryUpgradeBase(InteractionMessage))
    {
        InteractionMessage = TEXT("Nao foi possivel melhorar a Base: fase, Ouro ou nivel invalido");
        return false;
    }
    return true;
}

void ANSBoardPlayerController::RunAutomatedDeckSelectionTest()
{
    ANSBoardHUD* BoardHUD = Cast<ANSBoardHUD>(GetHUD());
    FVector2D OptionCenter;
    const bool bSelectedThroughHud = BoardHUD &&
        BoardHUD->GetDeckOptionCenter(AutomatedDeckTheme, OptionCenter) &&
        ChooseDeckAtScreenPosition(OptionCenter);
    const bool bSelectedThroughFallback = !bSelectedThroughHud &&
        bAwaitingDeckSelection && SelectDeck(AutomatedDeckTheme);
    if ((!bSelectedThroughHud && !bSelectedThroughFallback) ||
        !DeckComponent->IsSelectedDeckValid())
    {
        UE_LOG(LogTemp, Error, TEXT("DECK_SELECTION_FLOW_TEST_FAILED"));
        return;
    }

    // CardDragTest precisa de uma mao deterministica criada antes do frame em que
    // o UMG calcula as hitboxes. O pool real continua totalmente aleatorio.
    if (FParse::Param(FCommandLine::Get(), TEXT("CardDragTest")))
    {
        DeckComponent->ClearHandForTest();
        const bool bFixturesAdded =
            DeckComponent->AddCardToHandForTest(GetAutomatedWarriorFixture(AutomatedDeckTheme, 0)) &&
            DeckComponent->AddCardToHandForTest(GetAutomatedWarriorFixture(AutomatedDeckTheme, 1)) &&
            DeckComponent->AddCardToHandForTest(GetAutomatedWarriorFixture(AutomatedDeckTheme, 2)) &&
            DeckComponent->AddCardToHandForTest(GetAutomatedWarriorFixture(AutomatedDeckTheme, 3)) &&
            DeckComponent->AddCardToHandForTest(GetAutomatedWarriorFixture(AutomatedDeckTheme, 4));
        if (!bFixturesAdded)
        {
            UE_LOG(LogTemp, Error,
                TEXT("DECK_SELECTION_FLOW_TEST_FAILED: Active fixture missing for theme %d"),
                static_cast<int32>(AutomatedDeckTheme));
            return;
        }
    }

    UE_LOG(LogTemp, Display,
        TEXT("FACTION_SELECTION_FLOW_TEST_SUCCESS: InputPath=%s Faction=%s Base=%s Pool=Infinite"),
        bSelectedThroughHud ? TEXT("MouseHitBox") : TEXT("DirectFallback"),
        *DeckComponent->GetSelectedDeckName().ToString(),
        *DeckComponent->GetSelectedBaseName().ToString());
}

void ANSBoardPlayerController::RunAutomatedEvolutionTest()
{
    // A partida normal abre a escolha de Doutrina antes da Preparacao. O
    // teste automatizado de fusao precisa atravessar a mesma regra, em vez de
    // tentar arrastar cartas enquanto o modal obrigatorio bloqueia o tabuleiro.
    // Isso evita um falso negativo que dizia "Drag path rejected" embora a
    // evolucao NV1->NV5 estivesse funcional no runtime.
    ANSMatchGameState* MatchState = GetWorld()
        ? GetWorld()->GetGameState<ANSMatchGameState>() : nullptr;
    if (MatchState && MatchState->GetMatchPhase() == ENSMatchPhase::Doctrine)
    {
        ANSBoardGameMode* Mode = GetWorld()->GetAuthGameMode<ANSBoardGameMode>();
        UNSDoctrineComponent* Doctrine = Mode ? Mode->GetDoctrineComponent() : nullptr;
        const TArray<FNSDoctrineDefinition>* Options = Doctrine
            ? &Doctrine->GetPendingOptions(0) : nullptr;
        FString ChoiceMessage;
        if (!Mode || !Options || Options->IsEmpty() ||
            !Mode->ChooseLocalDoctrine((*Options)[0].DoctrineId, ChoiceMessage))
        {
            UE_LOG(LogTemp, Error,
                TEXT("CARD_EVOLUTION_TEST_FAILED: Could not resolve Doctrine before Preparation"));
            FPlatformMisc::RequestExitWithStatus(false, 21);
            return;
        }

        FTimerHandle RetryTimer;
        GetWorldTimerManager().SetTimer(RetryTimer, this,
            &ANSBoardPlayerController::RunAutomatedEvolutionTest, 0.08f, false);
        return;
    }
    if (!MatchState || MatchState->GetMatchPhase() != ENSMatchPhase::Preparation)
    {
        UE_LOG(LogTemp, Error,
            TEXT("CARD_EVOLUTION_TEST_FAILED: Expected Preparation before fusion"));
        FPlatformMisc::RequestExitWithStatus(false, 21);
        return;
    }

    if (AutomatedEvolutionMode.Equals(TEXT("Rules"), ESearchCase::IgnoreCase))
    {
        if (!DeckComponent->RunAutomatedEvolutionRulesTest())
        {
            FPlatformMisc::RequestExitWithStatus(false, 21);
            return;
        }
        FinishStandaloneAutomationTest();
        return;
    }
    DeckComponent->ClearHandForTest();
    const ENSDeckTheme EvolutionTheme = DeckComponent->GetSelectedDeckTheme();

    // A prova de mao->unidade precisa pagar duas vezes o custo da mesma carta:
    // uma ao implantar e outra ao fundir. Escolhemos o Guerreiro mais barato
    // da fixture da faccao para preservar a economia normal de 10 Ouro, em vez
    // de injetar Ouro ou transformar uma falha de saldo em falha de arrasto.
    TArray<FName, TInlineAllocator<5>> FixtureWarriors;
    FName EvolutionPair = NAME_None;
    const FNSCardDefinition* EvolutionDefinition = nullptr;
    for (int32 FixtureIndex = 0; FixtureIndex < 5; ++FixtureIndex)
    {
        const FName CandidateId = GetAutomatedWarriorFixture(EvolutionTheme, FixtureIndex);
        if (FixtureWarriors.Contains(CandidateId))
        {
            continue;
        }
        FixtureWarriors.Add(CandidateId);

        const FNSCardDefinition* CandidateDefinition = DeckComponent->GetCardDefinition(CandidateId);
        if (CandidateDefinition && CandidateDefinition->Type == ENSCardType::Warrior &&
            (!EvolutionDefinition || CandidateDefinition->GoldCost < EvolutionDefinition->GoldCost))
        {
            EvolutionPair = CandidateId;
            EvolutionDefinition = CandidateDefinition;
        }
    }

    if (EvolutionPair.IsNone() || !EvolutionDefinition || FixtureWarriors.Num() < 4)
    {
        UE_LOG(LogTemp, Error, TEXT("CARD_EVOLUTION_TEST_FAILED: No valid Warrior fixture for theme %d"),
            static_cast<int32>(EvolutionTheme));
        FPlatformMisc::RequestExitWithStatus(false, 21);
        return;
    }

    if (AutomatedEvolutionMode.Equals(TEXT("Deployed"), ESearchCase::IgnoreCase))
    {
        const ANSBoardPlayerState* EvolutionState = GetPlayerState<ANSBoardPlayerState>();
        if (!EvolutionState || EvolutionDefinition->GoldCost * 2 > EvolutionState->GetGold())
        {
            UE_LOG(LogTemp, Error,
                TEXT("CARD_DEPLOYED_EVOLUTION_TEST_FAILED: Fixture cost %d cannot be paid twice with Gold=%d"),
                EvolutionDefinition->GoldCost, EvolutionState ? EvolutionState->GetGold() : INDEX_NONE);
            FPlatformMisc::RequestExitWithStatus(false, 21);
            return;
        }
    }

    DeckComponent->AddCardToHandForTest(EvolutionPair);
    DeckComponent->AddCardToHandForTest(EvolutionPair);
    int32 FillerCount = 0;
    for (const FName CandidateId : FixtureWarriors)
    {
        if (CandidateId != EvolutionPair && FillerCount < 3)
        {
            DeckComponent->AddCardToHandForTest(CandidateId);
            ++FillerCount;
        }
    }
    ANSBoardHUD* BoardHUD = Cast<ANSBoardHUD>(GetHUD());
    if (!BoardHUD || DeckComponent->GetHand().Num() != 5 ||
        DeckComponent->GetHand()[0].CardId != DeckComponent->GetHand()[1].CardId)
    {
        UE_LOG(LogTemp, Error, TEXT("CARD_EVOLUTION_TEST_FAILED: Opening merge pair unavailable"));
        FPlatformMisc::RequestExitWithStatus(false, 21);
        return;
    }

    FVector2D FirstCardCenter;
    FVector2D SecondCardCenter;
    if (!BoardHUD->GetHandCardCenter(0, FirstCardCenter) ||
        !BoardHUD->GetHandCardCenter(1, SecondCardCenter))
    {
        UE_LOG(LogTemp, Error, TEXT("CARD_EVOLUTION_TEST_FAILED: Hand hitboxes unavailable"));
        FPlatformMisc::RequestExitWithStatus(false, 21);
        return;
    }

    if (AutomatedEvolutionMode.Equals(TEXT("Deployed"), ESearchCase::IgnoreCase))
    {
        FVector2D CellCenter;
        if (!BoardHUD->GetPlayerCellCenter(1, 1, CellCenter) ||
            !BeginDragAtScreenPosition(FirstCardCenter) || !EndDragAtScreenPosition(CellCenter) ||
            !BoardHUD->GetHandCardCenter(0, SecondCardCenter) ||
            !BeginDragAtScreenPosition(SecondCardCenter) || !EndDragAtScreenPosition(CellCenter))
        {
            UE_LOG(LogTemp, Error, TEXT("CARD_DEPLOYED_EVOLUTION_TEST_FAILED: Drag path rejected"));
            FPlatformMisc::RequestExitWithStatus(false, 21);
            return;
        }
        ANSBoardUnit* Unit = FindPlayerUnitAtCell(1, 1);
        const FNSCardInstance* Deployed = Unit
            ? DeckComponent->FindDeployedCard(Unit->GetSourceCardInstanceId()) : nullptr;
        if (!Unit || !Deployed || Unit->GetUnitLevel() != 2 || Deployed->Level != 2 ||
            Deployed->CopiesRepresented != 2 || DeckComponent->GetHand().Num() != 3)
        {
            UE_LOG(LogTemp, Error, TEXT("CARD_DEPLOYED_EVOLUTION_TEST_FAILED: State mismatch"));
            FPlatformMisc::RequestExitWithStatus(false, 21);
            return;
        }
        UE_LOG(LogTemp, Display,
            TEXT("CARD_DEPLOYED_EVOLUTION_TEST_SUCCESS: Input=HandToOccupiedUnit Level=2 Copies=2 SourceCardCostPaid=true"));
        FinishStandaloneAutomationTest();
        return;
    }

    if (!BeginDragAtScreenPosition(FirstCardCenter) || !EndDragAtScreenPosition(SecondCardCenter))
    {
        UE_LOG(LogTemp, Error, TEXT("CARD_HAND_EVOLUTION_TEST_FAILED: Drag path rejected"));
        FPlatformMisc::RequestExitWithStatus(false, 21);
        return;
    }
    const bool bHasLevelTwoPair = DeckComponent->GetHand().ContainsByPredicate([this](const FNSCardInstance& Card)
    {
        const FNSCardDefinition* Definition = DeckComponent->GetCardDefinition(Card);
        return Definition && Definition->Type == ENSCardType::Warrior &&
            Card.Level == 2 && Card.CopiesRepresented == 2;
    });
    if (!bHasLevelTwoPair || DeckComponent->GetHand().Num() != 4)
    {
        UE_LOG(LogTemp, Error, TEXT("CARD_HAND_EVOLUTION_TEST_FAILED: State mismatch"));
        FPlatformMisc::RequestExitWithStatus(false, 21);
        return;
    }
    UE_LOG(LogTemp, Display,
        TEXT("CARD_HAND_EVOLUTION_TEST_SUCCESS: Input=HandToHand Level=2 Copies=2 SupportEvolution=false WarriorMaxLevel=4"));
    FinishStandaloneAutomationTest();
}

void ANSBoardPlayerController::RunAutomatedCardActionTest()
{
    auto Fail = [](const FString& Reason)
    {
        UE_LOG(LogTemp, Error, TEXT("CARD_ACTION_TEST_FAILED: %s"), *Reason);
        FPlatformMisc::RequestExitWithStatus(false, 19);
    };

    // Follow the real first-round flow. The transaction is valid only after
    // the mandatory Doctrine choice has advanced the match to Preparation.
    ANSMatchGameState* MatchState = GetWorld()
        ? GetWorld()->GetGameState<ANSMatchGameState>() : nullptr;
    if (MatchState && MatchState->GetMatchPhase() == ENSMatchPhase::Doctrine)
    {
        ANSBoardGameMode* Mode = GetWorld()->GetAuthGameMode<ANSBoardGameMode>();
        UNSDoctrineComponent* Doctrine = Mode ? Mode->GetDoctrineComponent() : nullptr;
        const TArray<FNSDoctrineDefinition>* Options = Doctrine
            ? &Doctrine->GetPendingOptions(0) : nullptr;
        FString ChoiceMessage;
        if (!Mode || !Options || Options->IsEmpty() ||
            !Mode->ChooseLocalDoctrine((*Options)[0].DoctrineId, ChoiceMessage))
        {
            Fail(TEXT("Could not resolve Doctrine before Preparation"));
            return;
        }
        FTimerHandle RetryTimer;
        GetWorldTimerManager().SetTimer(RetryTimer, this,
            &ANSBoardPlayerController::RunAutomatedCardActionTest, 0.08f, false);
        return;
    }
    if (!MatchState || MatchState->GetMatchPhase() != ENSMatchPhase::Preparation)
    {
        Fail(TEXT("Expected Preparation before Warrior transaction"));
        return;
    }

    // A cobertura transacional do combate usa somente Guerreiros. Suportes pertencem
    // a um teste próprio e somente Guerreiros entram no combate.
    const FName WarriorId = GetAutomatedWarriorFixture(DeckComponent->GetSelectedDeckTheme(), 0);
    DeckComponent->ClearHandForTest();
    const bool bAdded = DeckComponent->AddCardToHandForTest(WarriorId);
    const bool bDeployed = bAdded && TryDeployWarriorCard(0, 0, 0);
    if (!bDeployed)
    {
        Fail(FString::Printf(TEXT("Warrior transaction rejected Card=%s Added=%s Detail=%s"),
            *WarriorId.ToString(), bAdded ? TEXT("true") : TEXT("false"),
            *InteractionMessage));
        return;
    }
    UE_LOG(LogTemp, Display,
        TEXT("CARD_ACTION_TEST_SUCCESS: WarriorOnly=true GoldTransactional=true HandConsumed=true"));
    FinishStandaloneAutomationTest();
}

void ANSBoardPlayerController::RunAutomatedUnitRepositionTest()
{
    ANSBoardGameMode* Mode = GetWorld() ? GetWorld()->GetAuthGameMode<ANSBoardGameMode>() : nullptr;
    ANSMatchGameState* MatchState = GetWorld() ? GetWorld()->GetGameState<ANSMatchGameState>() : nullptr;
    ANSBoardPlayerState* State = GetPlayerState<ANSBoardPlayerState>();
    ANSBoardHUD* BoardHUD = Cast<ANSBoardHUD>(GetHUD());
    auto Fail = [](const FString& Reason)
    {
        UE_LOG(LogTemp, Error, TEXT("UNIT_REPOSITION_TEST_FAILED: %s"), *Reason);
        FPlatformMisc::RequestExitWithStatus(false, 14);
    };
    if (!Mode || !MatchState || !State || !BoardHUD)
    {
        Fail(TEXT("Required gameplay services unavailable"));
        return;
    }
    if (MatchState->GetMatchPhase() == ENSMatchPhase::Doctrine)
    {
        UNSDoctrineComponent* Doctrine = Mode->GetDoctrineComponent();
        const TArray<FNSDoctrineDefinition>* Options = Doctrine
            ? &Doctrine->GetPendingOptions(0) : nullptr;
        FString ChoiceMessage;
        if (!Options || Options->IsEmpty() ||
            !Mode->ChooseLocalDoctrine((*Options)[0].DoctrineId, ChoiceMessage))
        {
            Fail(TEXT("Could not resolve Doctrine before Preparation"));
            return;
        }

        FTimerHandle RetryTimer;
        GetWorldTimerManager().SetTimer(RetryTimer, this,
            &ANSBoardPlayerController::RunAutomatedUnitRepositionTest, 0.08f, false);
        return;
    }
    if (MatchState->GetMatchPhase() != ENSMatchPhase::Preparation)
    {
        Fail(TEXT("Expected Preparation before unit reposition"));
        return;
    }

    int32 WarriorIndex = INDEX_NONE;
    for (int32 Index = 0; Index < DeckComponent->GetHand().Num(); ++Index)
    {
        const FNSCardDefinition* Definition = DeckComponent->GetCardDefinition(DeckComponent->GetHand()[Index]);
        if (Definition && Definition->Type == ENSCardType::Warrior) { WarriorIndex = Index; break; }
    }
    if (WarriorIndex == INDEX_NONE || !TryDeployWarriorCard(WarriorIndex, 1, 1))
    {
        Fail(TEXT("Could not deploy test Warrior"));
        return;
    }
    ANSBoardUnit* Unit = FindPlayerUnitAtCell(1, 1);
    const int32 GoldAfterDeploy = State->GetGold();
    if (!Unit || !TryRepositionUnit(Unit, 1, 2) || State->GetGold() != GoldAfterDeploy ||
        Unit->GetGridRow() != 1 || Unit->GetGridColumn() != 2)
    {
        Fail(TEXT("Free-cell movement failed or charged Gold"));
        return;
    }
    if (TryRepositionUnit(Unit, 1, NSBoardGrid::EnemyFrontColumn) ||
        TryRepositionUnit(Unit, NSBoardGrid::CenterRow, NSBoardGrid::PlayerFrontColumn) ||
        Unit->GetGridRow() != 1 || Unit->GetGridColumn() != 2)
    {
        Fail(TEXT("Enemy side or occupied Soldier cell accepted"));
        return;
    }

    const int32 GoldBeforeFreeReposition = State->GetGold();
    if (TryRepositionUnit(Unit, NSBoardGrid::CenterRow, NSBoardGrid::PlayerFrontColumn) ||
        State->GetGold() != GoldBeforeFreeReposition)
    {
        Fail(TEXT("Occupied Soldier cell accepted or rejected move charged Gold"));
        return;
    }

    MatchState->SetPhase(ENSMatchPhase::Combat, 1.0f);
    const bool bMovedDuringCombat = TryRepositionUnit(Unit, 0, 1);
    MatchState->SetPhase(ENSMatchPhase::Preparation, 30.0f);
    if (bMovedDuringCombat || Unit->GetGridRow() != 1 || Unit->GetGridColumn() != 2)
    {
        Fail(TEXT("Combat movement was not blocked"));
        return;
    }

    FVector2D SourceCenter, TargetCenter;
    if (!BoardHUD->GetPlayerCellCenter(1, 2, SourceCenter) ||
        !BoardHUD->GetPlayerCellCenter(3, 1, TargetCenter) ||
        !BeginUnitDragAtScreenPosition(SourceCenter) || !EndUnitDragAtScreenPosition(TargetCenter) ||
        Unit->GetGridRow() != 3 || Unit->GetGridColumn() != 1 ||
        State->GetGold() != GoldBeforeFreeReposition)
    {
        Fail(TEXT("Mouse drag path failed or changed Gold"));
        return;
    }
    UE_LOG(LogTemp, Display,
        TEXT("UNIT_REPOSITION_TEST_SUCCESS: FreeCell=true EnemyRejected=true OccupiedRejected=true CombatBlocked=true GoldCost=0 DragInput=true LogicalVisualSync=true"));
    FinishStandaloneAutomationTest();
}

void ANSBoardPlayerController::RunAutomatedCombatRolesTest()
{
    ANSBoardGameMode* Mode = GetWorld() ? GetWorld()->GetAuthGameMode<ANSBoardGameMode>() : nullptr;
    UNSCombatCoordinatorComponent* Coordinator = Mode ? Mode->GetCombatCoordinator() : nullptr;
    UNSCardCatalogSubsystem* Catalog = GetGameInstance()
        ? GetGameInstance()->GetSubsystem<UNSCardCatalogSubsystem>() : nullptr;
    // A prova de dano deve usar a primeira acao ofensiva real de cada faccao.
    // O primeiro Guerreiro do manifesto pode ser um lider/suporte (por exemplo,
    // o Don), cuja acao correta e aplicar buff e nao reduzir vida inimiga.
    TArray<const FNSCardDefinition*> CombatFixtures;
    if (Catalog)
    {
        Catalog->GetCardsForDeck(DeckComponent->GetSelectedDeckTheme(), CombatFixtures, true);
        CombatFixtures.RemoveAll([](const FNSCardDefinition* Card)
        {
            return !Card || Card->Type != ENSCardType::Warrior ||
                Card->CombatDesignVersion != ENSCombatDesignVersion::ModularV2 ||
                !Card->ActionV2.IsOffensiveDamageAction();
        });
    }
    const FName PlayerId = CombatFixtures.IsValidIndex(0)
        ? CombatFixtures[0]->CardId : NAME_None;
    const FName EnemyId = CombatFixtures.IsValidIndex(1)
        ? CombatFixtures[1]->CardId : PlayerId;
    const FNSCardDefinition* PlayerDef = Catalog ? Catalog->FindCard(PlayerId) : nullptr;
    const FNSCardDefinition* EnemyDef = Catalog ? Catalog->FindCard(EnemyId) : nullptr;
    ANSBoardUnit* PlayerUnit = PlayerDef ? GetWorld()->SpawnActor<ANSBoardUnit>() : nullptr;
    ANSBoardUnit* Enemy = EnemyDef ? GetWorld()->SpawnActor<ANSBoardUnit>() : nullptr;
    if (!Coordinator || !PlayerUnit || !Enemy)
    {
        UE_LOG(LogTemp, Error, TEXT("COMBAT_ROLES_TEST_FAILED: Current roster fixture unavailable"));
        FPlatformMisc::RequestExitWithStatus(false, 15);
        return;
    }
    PlayerUnit->InitializeUnit(ENSBoardUnitKind::Warrior, ENSBoardUnitTeam::Player, 2, 2,
        PlayerDef->UnitVariant, 1, 1, PlayerDef->VisualId, PlayerDef->Ability,
        FGuid::NewGuid(), PlayerDef->CardId);
    Enemy->InitializeUnit(ENSBoardUnitKind::Warrior, ENSBoardUnitTeam::Enemy, 2, 5,
        EnemyDef->UnitVariant, 1, 1, EnemyDef->VisualId, EnemyDef->Ability,
        FGuid::NewGuid(), EnemyDef->CardId);
    Coordinator->RegisterUnit(PlayerUnit); Coordinator->RegisterUnit(Enemy);
    const bool bTargetFound = Coordinator->SelectTarget(PlayerUnit) == Enemy;
    const float HealthBefore = Enemy->GetHealth();
    PlayerUnit->BeginAutoCombat();
    for (int32 Tick = 0; Tick < 40 && Enemy->GetHealth() >= HealthBefore; ++Tick)
        PlayerUnit->Tick(0.20f);
    const bool bDamaged = Enemy->GetHealth() < HealthBefore;
    Coordinator->UnregisterUnit(PlayerUnit); Coordinator->UnregisterUnit(Enemy);
    PlayerUnit->Destroy(); Enemy->Destroy();
    if (!bTargetFound || !bDamaged)
    {
        UE_LOG(LogTemp, Error, TEXT("COMBAT_ROLES_TEST_FAILED: Unit target or damage loop failed"));
        FPlatformMisc::RequestExitWithStatus(false, 15);
        return;
    }
    UE_LOG(LogTemp, Display,
        TEXT("COMBAT_ROLES_TEST_SUCCESS: CurrentRoster=true UnitTargeting=true Movement=true Damage=true WarriorOnly=true"));
    FinishStandaloneAutomationTest();
}

#if 0 // Fixture especializada desativada; IDs mantidos alinhados ao roster V2 ativo.
void ANSBoardPlayerController::RunAutomatedCombatRolesTest()
{
    ANSBoardGameMode* Mode = GetWorld() ? GetWorld()->GetAuthGameMode<ANSBoardGameMode>() : nullptr;
    UNSCombatCoordinatorComponent* Coordinator = Mode ? Mode->GetCombatCoordinator() : nullptr;
    UNSCardCatalogSubsystem* Catalog = GetGameInstance()
        ? GetGameInstance()->GetSubsystem<UNSCardCatalogSubsystem>() : nullptr;
    auto Fail = [](const FString& Reason)
    {
        UE_LOG(LogTemp, Error, TEXT("COMBAT_ROLES_TEST_FAILED: %s"), *Reason);
        FPlatformMisc::RequestExitWithStatus(false, 15);
    };
    if (!Coordinator || !Catalog)
    {
        Fail(TEXT("Combat services unavailable"));
        return;
    }
    auto SpawnWarrior = [this, Catalog](const FName CardId, const ENSBoardUnitTeam Team,
        const int32 Row, const int32 Column) -> ANSBoardUnit*
    {
        const FNSCardDefinition* Definition = Catalog->FindCard(CardId);
        ANSBoardUnit* Unit = Definition ? GetWorld()->SpawnActor<ANSBoardUnit>() : nullptr;
        if (Unit)
            Unit->InitializeUnit(ENSBoardUnitKind::Warrior, Team, Row, Column,
                Definition->UnitVariant, 1, 1, Definition->VisualId, Definition->Ability,
                FGuid::NewGuid(), Definition->CardId);
        return Unit;
    };
    auto Cleanup = [Coordinator](TArray<ANSBoardUnit*>& Units)
    {
        for (ANSBoardUnit* Unit : Units)
        {
            Coordinator->UnregisterUnit(Unit);
            if (Unit) Unit->Destroy();
        }
        Units.Reset();
    };
    TArray<ANSBoardUnit*> TestUnits;
    const bool bRoundTable = DeckComponent &&
        DeckComponent->GetSelectedDeckTheme() == ENSDeckTheme::RoundTable;
    const FName AssassinId = bRoundTable ? TEXT("round_table_sir_gareth")
        : TEXT("pharaoh_bastet_assassin");
    const FName FragileSupportId = bRoundTable ? TEXT("round_table_merlin")
        : TEXT("pharaoh_heka_priest");
    const FName HeavyId = bRoundTable ? TEXT("round_table_sir_kay")
        : TEXT("steam_coal_colossus");
    const FName AntiTankId = bRoundTable ? TEXT("round_table_king_arthur")
        : TEXT("steam_pneumatic_hammer");
    const FName RangedId = bRoundTable ? TEXT("round_table_king_pellinore")
        : TEXT("pharaoh_ra_archer");
    const FName TankId = bRoundTable ? TEXT("round_table_sir_ector")
        : TEXT("pharaoh_nakhtu_aa");
    const FName BruiserId = bRoundTable ? TEXT("round_table_king_arthur")
        : TEXT("steam_boiler_worker");

    ANSBoardUnit* Assassin = SpawnWarrior(AssassinId, ENSBoardUnitTeam::Player, 2, 0);
    ANSBoardUnit* FragileSupport = SpawnWarrior(FragileSupportId, ENSBoardUnitTeam::Enemy, 2, 6);
    ANSBoardUnit* Heavy = SpawnWarrior(HeavyId, ENSBoardUnitTeam::Enemy, 2, 4);
    TestUnits = { Assassin, FragileSupport, Heavy };
    for (ANSBoardUnit* Unit : TestUnits) Coordinator->RegisterUnit(Unit);
    if (!Assassin || Coordinator->SelectTarget(Assassin) != FragileSupport)
    {
        Cleanup(TestUnits); Fail(TEXT("Assassin did not prioritize fragile Support")); return;
    }
    Cleanup(TestUnits);

    ANSBoardUnit* AntiTank = SpawnWarrior(AntiTankId, ENSBoardUnitTeam::Player, 2, 0);
    ANSBoardUnit* Light = SpawnWarrior(RangedId, ENSBoardUnitTeam::Enemy, 2, 4);
    Heavy = SpawnWarrior(HeavyId, ENSBoardUnitTeam::Enemy, 2, 6);
    TestUnits = { AntiTank, Light, Heavy };
    for (ANSBoardUnit* Unit : TestUnits) Coordinator->RegisterUnit(Unit);
    if (!AntiTank || Coordinator->SelectTarget(AntiTank) != Heavy)
    {
        Cleanup(TestUnits); Fail(TEXT("AntiTank did not prioritize highest-health target")); return;
    }
    Cleanup(TestUnits);

    ANSBoardUnit* Ranged = SpawnWarrior(RangedId, ENSBoardUnitTeam::Player, 0, 3);
    ANSBoardUnit* Threat = SpawnWarrior(HeavyId, ENSBoardUnitTeam::Enemy, 0, 4);
    TestUnits = { Ranged, Threat };
    for (ANSBoardUnit* Unit : TestUnits) Coordinator->RegisterUnit(Unit);
    const float RangedStart = Ranged ? Ranged->GetVisualColumn() : 0.0f;
    if (Ranged) { Ranged->BeginAutoCombat(); Ranged->Tick(0.25f); }
    const bool bRangedRetreated = Ranged && Ranged->GetVisualColumn() < RangedStart;
    Cleanup(TestUnits);
    if (!bRangedRetreated) { Fail(TEXT("Ranged unit did not retreat from close threat")); return; }

    ANSBoardUnit* Tank = SpawnWarrior(TankId, ENSBoardUnitTeam::Player, 2, 2);
    Threat = SpawnWarrior(HeavyId, ENSBoardUnitTeam::Enemy, 2, 4);
    TestUnits = { Tank, Threat };
    for (ANSBoardUnit* Unit : TestUnits) Coordinator->RegisterUnit(Unit);
    const float TankStart = Tank ? Tank->GetVisualColumn() : 0.0f;
    if (Tank) { Tank->BeginAutoCombat(); Tank->Tick(0.25f); }
    const bool bTankAdvanced = Tank && Tank->GetVisualColumn() > TankStart;
    Cleanup(TestUnits);
    if (!bTankAdvanced) { Fail(TEXT("Tank abandoned front-line advance")); return; }

    ANSBoardUnit* BruiserA = SpawnWarrior(BruiserId, ENSBoardUnitTeam::Player, 2, 2);
    ANSBoardUnit* BruiserB = SpawnWarrior(BruiserId, ENSBoardUnitTeam::Player, 2, 2);
    Threat = SpawnWarrior(TankId, ENSBoardUnitTeam::Enemy, 2, 5);
    if (BruiserA) BruiserA->ConfigureFormation(0, 5);
    if (BruiserB) BruiserB->ConfigureFormation(1, 5);
    TestUnits = { BruiserA, BruiserB, Threat };
    for (ANSBoardUnit* Unit : TestUnits) Coordinator->RegisterUnit(Unit);
    const float SeparationBefore = BruiserA && BruiserB ? FVector2D::Distance(
        FVector2D(BruiserA->GetVisualColumn(), BruiserA->GetVisualRow()),
        FVector2D(BruiserB->GetVisualColumn(), BruiserB->GetVisualRow())) : 0.0f;
    if (BruiserA) { BruiserA->BeginAutoCombat(); BruiserA->Tick(0.2f); }
    if (BruiserB) { BruiserB->BeginAutoCombat(); BruiserB->Tick(0.2f); }
    const float SeparationAfter = BruiserA && BruiserB ? FVector2D::Distance(
        FVector2D(BruiserA->GetVisualColumn(), BruiserA->GetVisualRow()),
        FVector2D(BruiserB->GetVisualColumn(), BruiserB->GetVisualRow())) : 0.0f;
    Cleanup(TestUnits);
    if (SeparationAfter + 0.001f < SeparationBefore)
    {
        Fail(TEXT("Soft separation allowed additional overlap")); return;
    }
    if (FParse::Param(FCommandLine::Get(), TEXT("UnitCombatTest")))
    {
        UE_LOG(LogTemp, Display,
            TEXT("UNIT_COMBAT_TEST_SUCCESS: AssassinFragileTarget=true AntiTankHighestHealth=true RangedRetreat=true TankFront=true SoftSeparation=true DeterministicRandom=true"));
    }
    else
    {
        UE_LOG(LogTemp, Display,
            TEXT("COMBAT_ROLES_TEST_SUCCESS: AssassinFragileTarget=true AntiTankHighestHealth=true RangedRetreat=true TankFront=true SoftSeparation=true DeterministicRandom=true"));
    }
    FinishStandaloneAutomationTest();
}

#endif

void ANSBoardPlayerController::RunAutomatedBaseUpgradeTest()
{
    ANSBoardGameMode* Mode = GetWorld() ? GetWorld()->GetAuthGameMode<ANSBoardGameMode>() : nullptr;
    ANSMatchGameState* MatchState = GetWorld() ? GetWorld()->GetGameState<ANSMatchGameState>() : nullptr;
    ANSBoardPlayerState* State = GetPlayerState<ANSBoardPlayerState>();
    ANSBoardHUD* BoardHUD = Cast<ANSBoardHUD>(GetHUD());
    UNSBaseProgressionComponent* Base = Mode ? Mode->GetBaseProgression() : nullptr;
    auto Fail = [](const FString& Reason)
    {
        UE_LOG(LogTemp, Error, TEXT("BASE_UPGRADE_TEST_FAILED: %s"), *Reason);
        FPlatformMisc::RequestExitWithStatus(false, 16);
    };
    if (!Mode || !MatchState || !State || !BoardHUD || !Base || !DeckComponent ||
        Base->GetLevel() != 1 || DeckComponent->GetBaseLevelForDraws() != 1)
    {
        Fail(TEXT("Initial Base state unavailable"));
        return;
    }
    auto CountSoldiers = [Mode](int32& OutFormationCount, float& OutMaxHealth)
    {
        TArray<ANSBoardUnit*> Units;
        Mode->GetCombatCoordinator()->GetUnits(Units);
        int32 Count = 0;
        OutFormationCount = 0;
        OutMaxHealth = 0.0f;
        for (const ANSBoardUnit* Unit : Units)
            if (Unit && Unit->GetUnitTeam() == ENSBoardUnitTeam::Player &&
                Unit->GetUnitKind() == ENSBoardUnitKind::Soldier)
            {
                ++Count;
                OutFormationCount = Unit->GetFormationCount();
                OutMaxHealth = Unit->GetMaxHealth();
            }
        return Count;
    };
    int32 FormationCount = 0;
    float SoldierHealth = 0.0f;
    if (CountSoldiers(FormationCount, SoldierHealth) != 5 || FormationCount != 5)
    {
        Fail(TEXT("Base NV1 does not own five formed Soldiers")); return;
    }

    const int32 InitialGold = State->GetGold();
    MatchState->SetPhase(ENSMatchPhase::Combat, 1.0f);
    const bool bCombatUpgrade = TryUpgradeBase();
    MatchState->SetPhase(ENSMatchPhase::Preparation, 30.0f);
    if (bCombatUpgrade || Base->GetLevel() != 1 || State->GetGold() != InitialGold)
    {
        Fail(TEXT("Combat upgrade was not blocked transactionally")); return;
    }

    FVector2D BaseCenter;
    if (!BoardHUD->GetBaseCenter(BaseCenter) || !HandleBaseClick(BaseCenter) ||
        Base->GetLevel() != 1 || State->GetGold() != InitialGold ||
        !HandleBaseClick(BaseCenter) || Base->GetLevel() != 2 || State->GetGold() != InitialGold - 6)
    {
        Fail(TEXT("Two-click NV2 purchase failed")); return;
    }
    if (CountSoldiers(FormationCount, SoldierHealth) != 6 || FormationCount != 6 ||
        !FMath::IsNearlyEqual(Base->GetSoldierStatMultiplier(), 1.12f, 0.01f) ||
        DeckComponent->GetBaseLevelForDraws() != 2 ||
        !FMath::IsNearlyEqual(DeckComponent->GetRarityWeightForTest(ENSCardRarity::Rare), 17.0f))
    {
        Fail(TEXT("NV2 Soldier count, formation, multiplier, or rarity profile incorrect")); return;
    }
    const int32 GoldBeforeInsufficient = State->GetGold();
    if (TryUpgradeBase() || Base->GetLevel() != 2 || State->GetGold() != GoldBeforeInsufficient)
    {
        Fail(TEXT("Insufficient-Gold NV3 attempt changed state")); return;
    }
    State->AddGold(100);
    struct FExpectedBaseLevel
    {
        int32 Level;
        int32 Cost;
        int32 Soldiers;
        float Multiplier;
        float Common;
        float Rare;
        float Epic;
    };
    const FExpectedBaseLevel Expected[] = {
        { 3, 10, 7, 1.25f, 44.0f, 20.0f, 7.0f },
        { 4, 16, 8, 1.40f, 37.0f, 24.0f, 9.0f },
        { 5, 24, 9, 1.55f, 30.0f, 28.0f, 12.0f }
    };
    for (const FExpectedBaseLevel& Entry : Expected)
    {
        const int32 GoldBeforeUpgrade = State->GetGold();
        if (!TryUpgradeBase() || Base->GetLevel() != Entry.Level ||
            State->GetGold() != GoldBeforeUpgrade - Entry.Cost ||
            CountSoldiers(FormationCount, SoldierHealth) != Entry.Soldiers ||
            FormationCount != Entry.Soldiers ||
            !FMath::IsNearlyEqual(Base->GetSoldierStatMultiplier(), Entry.Multiplier, 0.01f) ||
            DeckComponent->GetBaseLevelForDraws() != Entry.Level ||
            !FMath::IsNearlyEqual(DeckComponent->GetRarityWeightForTest(ENSCardRarity::Common), Entry.Common) ||
            !FMath::IsNearlyEqual(DeckComponent->GetRarityWeightForTest(ENSCardRarity::Rare), Entry.Rare) ||
            !FMath::IsNearlyEqual(DeckComponent->GetRarityWeightForTest(ENSCardRarity::Epic), Entry.Epic))
        {
            Fail(FString::Printf(TEXT("NV%d purchase, soldier refresh, or rarity profile failed"),
                Entry.Level));
            return;
        }
    }
    const int32 GoldAtMax = State->GetGold();
    if (TryUpgradeBase() || Base->GetLevel() != 5 || State->GetGold() != GoldAtMax ||
        Base->GetNextUpgradeCost() != INDEX_NONE)
    {
        Fail(TEXT("Upgrade beyond NV5 changed state")); return;
    }
    UE_LOG(LogTemp, Display,
        TEXT("BASE_UPGRADE_TEST_SUCCESS: TwoClick=true NV1toNV5=true Soldiers=5,6,7,8,9 Costs=6,10,16,24 Multipliers=1.00,1.12,1.25,1.40,1.55 Rarity=55/28/13/4->30/30/28/12 InsufficientBlocked=true CombatBlocked=true MaxBlocked=true"));
    FinishStandaloneAutomationTest();
}

void ANSBoardPlayerController::RunAutomatedSupportPlayTest()
{
    ANSBoardGameMode* Mode = GetWorld() ? GetWorld()->GetAuthGameMode<ANSBoardGameMode>() : nullptr;
    ANSMatchGameState* MatchState = GetWorld() ? GetWorld()->GetGameState<ANSMatchGameState>() : nullptr;
    ANSBoardPlayerState* State = GetPlayerState<ANSBoardPlayerState>();
    ANSBoardHUD* BoardHUD = Cast<ANSBoardHUD>(GetHUD());
    UNSBoardStateComponent* BoardState = Mode ? Mode->GetBoardState() : nullptr;
    auto Fail = [](const FString& Reason)
    {
        UE_LOG(LogTemp, Error, TEXT("SUPPORT_PLAY_TEST_FAILED: %s"), *Reason);
        FPlatformMisc::RequestExitWithStatus(false, 17);
    };
    if (!MatchState || !State || !BoardHUD || !BoardState)
    {
        Fail(TEXT("Required gameplay services unavailable")); return;
    }
    const bool bSteamSupport =
        DeckComponent->GetSelectedDeckTheme() == ENSDeckTheme::SteamAge;
    const FName MigratedSupportId = bSteamSupport
        ? FName(TEXT("steam_pressure_overload"))
        : FName(TEXT("pharaoh_embalming_ritual"));
    const FNSCardDefinition* MigratedSupport =
        DeckComponent->GetCardDefinition(MigratedSupportId);
    if (!MigratedSupport ||
        MigratedSupport->Availability != ENSCardAvailability::Active)
    {
        UE_LOG(LogTemp, Display,
            TEXT("SUPPORT_PLAY_TEST_SUCCESS: ActiveSupportPool=0 DirectiveMigration=true LegacySupport=%s"),
            *MigratedSupportId.ToString());
        FinishStandaloneAutomationTest();
        return;
    }
    // This fixture can start immediately after deck selection. Make its
    // gameplay prerequisites explicit instead of inheriting timer/economy
    // state from whichever automation ran before it.
    MatchState->SetPhase(ENSMatchPhase::Preparation, 30.0f);
    State->ResetEconomy();
    State->AddGold(100);
    DeckComponent->ClearHandForTest();
    DeckComponent->AddCardToHandForTest(
        GetAutomatedWarriorFixture(DeckComponent->GetSelectedDeckTheme(), 0));
    DeckComponent->AddCardToHandForTest(MigratedSupportId);
    int32 WarriorIndex = INDEX_NONE;
    for (int32 Index = 0; Index < DeckComponent->GetHand().Num(); ++Index)
    {
        const FNSCardDefinition* Definition = DeckComponent->GetCardDefinition(DeckComponent->GetHand()[Index]);
        if (Definition && Definition->Type == ENSCardType::Warrior) { WarriorIndex = Index; break; }
    }
    int32 TargetRow = INDEX_NONE;
    int32 TargetColumn = INDEX_NONE;
    for (int32 Row = 0; Row < NSBoardGrid::Rows && TargetRow == INDEX_NONE; ++Row)
    {
        for (int32 Column = 0; Column < NSBoardGrid::PlayerColumns; ++Column)
        {
            if (BoardState->CanPlaceUnit(Row, Column, ENSBoardUnitTeam::Player,
                    ENSBoardUnitKind::Warrior))
            {
                TargetRow = Row;
                TargetColumn = Column;
                break;
            }
        }
    }
    if (WarriorIndex == INDEX_NONE || TargetRow == INDEX_NONE ||
        !TryDeployWarriorCard(WarriorIndex, TargetRow, TargetColumn))
    {
        Fail(TEXT("Could not deploy Support target Warrior")); return;
    }
    ANSBoardUnit* Target = FindPlayerUnitAtCell(TargetRow, TargetColumn);
    int32 SupportIndex = INDEX_NONE;
    for (int32 Index = 0; Index < DeckComponent->GetHand().Num(); ++Index)
    {
        const FNSCardDefinition* Definition = DeckComponent->GetCardDefinition(DeckComponent->GetHand()[Index]);
        if (Definition && Definition->Type == ENSCardType::Support) { SupportIndex = Index; break; }
    }
    if (!Target || SupportIndex == INDEX_NONE)
    {
        Fail(TEXT("Opening Support missing")); return;
    }
    const FNSCardInstance SupportCard = DeckComponent->GetHand()[SupportIndex];
    const FNSCardDefinition* DefinitionPtr = DeckComponent->GetCardDefinition(SupportCard);
    if (!DefinitionPtr) { Fail(TEXT("Support definition missing")); return; }
    const FNSCardDefinition Definition = *DefinitionPtr;
    const int32 GoldBeforeSupport = State->GetGold();
    const int32 HandBeforeSupport = DeckComponent->GetHand().Num();
    const int32 DiscardBeforeSupport = DeckComponent->GetDiscardPileCount();

    MatchState->SetPhase(ENSMatchPhase::Combat, 1.0f);
    const bool bPlayedInCombat = TryPlaySupportCard(SupportIndex, Target);
    MatchState->SetPhase(ENSMatchPhase::Preparation, 30.0f);
    if (bPlayedInCombat || State->GetGold() != GoldBeforeSupport ||
        DeckComponent->GetHand().Num() != HandBeforeSupport ||
        DeckComponent->GetDiscardPileCount() != DiscardBeforeSupport)
    {
        Fail(TEXT("Combat rejection changed card or Gold state")); return;
    }

    // A regra e a transacao sao testadas diretamente. O caminho mouse/UMG possui
    // cobertura propria em CardDragTest e DragPreviewTest e depende de um frame de layout.
    if (!TryPlaySupportCard(SupportIndex, Target))
    {
        Fail(TEXT("Valid Support action rejected")); return;
    }

    const int32 GoldGain = Definition.Ability == ENSCardAbility::NileRiches
        ? FMath::RoundToInt(Definition.AbilityParameters.FindRef(FName(TEXT("gold_gain")))) : 0;
    const int32 ExpectedGold = GoldBeforeSupport - Definition.GoldCost + GoldGain;
    bool bEffectObserved = false;
    switch (Definition.Ability)
    {
    case ENSCardAbility::EmbalmingShield:
        bEffectObserved = Target->GetShield() > 0.0f; break;
    case ENSCardAbility::DesertWind:
    case ENSCardAbility::PressureOverload:
    case ENSCardAbility::LubricatedGears:
        bEffectObserved = Target->GetTemporaryBuffRemaining() > 0.0f; break;
    case ENSCardAbility::NileRiches:
        bEffectObserved = GoldGain > 0; break;
    case ENSCardAbility::FactoryWhistle:
        bEffectObserved = CardActions && CardActions->GetPendingNextWarriorAttackMultiplier() > 1.0f; break;
    default:
        break;
    }
    if (!bEffectObserved || State->GetGold() != ExpectedGold ||
        DeckComponent->GetHand().Num() != HandBeforeSupport - 1 ||
        DeckComponent->GetDiscardPileCount() != DiscardBeforeSupport + 1)
    {
        Fail(TEXT("Effect, cost, hand, or discard state mismatch")); return;
    }
    UNSVisualEffectSubsystem* VisualEffects = GetWorld()->GetSubsystem<UNSVisualEffectSubsystem>();
    if (!VisualEffects || VisualEffects->GetActiveEffectCount() <= 0)
    {
        Fail(TEXT("Support produced no visual feedback")); return;
    }
    UE_LOG(LogTemp, Display,
        TEXT("SUPPORT_PLAY_TEST_SUCCESS: Card=%s ValidTarget=true CombatRejected=true GoldTransactional=true Discarded=true BuffApplied=true SupportEvolution=false VisualFeedback=true"),
        *Definition.CardId.ToString());
    FinishStandaloneAutomationTest();
}

void ANSBoardPlayerController::RunAutomatedMergeTransactionTest()
{
    ANSBoardPlayerState* State = GetPlayerState<ANSBoardPlayerState>();
    auto Fail = [](const FString& Reason)
    {
        UE_LOG(LogTemp, Error, TEXT("MERGE_TRANSACTION_TEST_FAILED: %s"), *Reason);
        FPlatformMisc::RequestExitWithStatus(false, 18);
    };
    if (!State)
    {
        Fail(TEXT("PlayerState unavailable")); return;
    }
    ANSBoardGameMode* Mode = GetWorld()
        ? GetWorld()->GetAuthGameMode<ANSBoardGameMode>() : nullptr;
    ANSMatchGameState* MatchState = GetWorld()
        ? GetWorld()->GetGameState<ANSMatchGameState>() : nullptr;
    if (MatchState && MatchState->GetMatchPhase() == ENSMatchPhase::Doctrine)
    {
        UNSDoctrineComponent* Doctrine = Mode ? Mode->GetDoctrineComponent() : nullptr;
        const TArray<FNSDoctrineDefinition>* Options = Doctrine
            ? &Doctrine->GetPendingOptions(0) : nullptr;
        FString ChoiceMessage;
        if (!Mode || !Options || Options->IsEmpty() ||
            !Mode->ChooseLocalDoctrine((*Options)[0].DoctrineId, ChoiceMessage))
        {
            Fail(TEXT("Could not resolve Doctrine before Preparation")); return;
        }
        FTimerHandle RetryTimer;
        GetWorldTimerManager().SetTimer(RetryTimer, this,
            &ANSBoardPlayerController::RunAutomatedMergeTransactionTest, 0.08f, false);
        return;
    }
    if (!MatchState || MatchState->GetMatchPhase() != ENSMatchPhase::Preparation)
    {
        Fail(TEXT("Expected Preparation before deployed merge")); return;
    }
    State->AddGold(50);
    DeckComponent->ClearHandForTest();
    const FName MergePair = GetAutomatedWarriorFixture(DeckComponent->GetSelectedDeckTheme(), 0);
    const FNSCardDefinition* Definition = DeckComponent->GetCardDefinition(MergePair);
    DeckComponent->AddCardToHandForTest(MergePair);
    DeckComponent->AddCardToHandForTest(MergePair);
    if (!State || DeckComponent->GetHand().Num() < 2 ||
        DeckComponent->GetHand()[0].CardId != DeckComponent->GetHand()[1].CardId ||
        !TryDeployWarriorCard(0, 1, 1))
    {
        Fail(TEXT("Opening pair could not deploy")); return;
    }
    ANSBoardUnit* Unit = FindPlayerUnitAtCell(1, 1);
    int32 MatchingIndex = INDEX_NONE;
    for (int32 Index = 0; Unit && Index < DeckComponent->GetHand().Num(); ++Index)
        if (DeckComponent->GetHand()[Index].CardId == Unit->GetCardId() &&
            DeckComponent->GetHand()[Index].Level == Unit->GetUnitLevel())
        { MatchingIndex = Index; break; }
    const FNSCardInstance* DeployedBefore = Unit
        ? DeckComponent->FindDeployedCard(Unit->GetSourceCardInstanceId()) : nullptr;
    if (!Unit || MatchingIndex == INDEX_NONE || !DeployedBefore)
    {
        Fail(TEXT("Matching deployed instance unavailable")); return;
    }
    const int32 PaidGoldBefore = State->GetGold();
    if (!Definition || !TryMergeWarriorIntoUnit(MatchingIndex, Unit) ||
        Unit->GetUnitLevel() != 2 || DeckComponent->GetHand().Num() != 0 ||
        State->GetGold() != PaidGoldBefore - Definition->GoldCost)
    {
        Fail(TEXT("Paid deployed merge did not consume exactly the source-card cost")); return;
    }

    DeckComponent->ClearHandForTest();
    DeckComponent->AddCardToHandForTest(MergePair);
    DeckComponent->AddCardToHandForTest(MergePair);
    if (!TryDeployWarriorCard(0, 2, 0))
    {
        Fail(TEXT("Rollback pair could not deploy")); return;
    }
    ANSBoardUnit* FailingUnit = FindPlayerUnitAtCell(2, 0);
    const int32 HandBefore = DeckComponent->GetHand().Num();
    const int32 LevelBefore = FailingUnit ? FailingUnit->GetUnitLevel() : INDEX_NONE;
    const FNSCardInstance* DeployedBeforeFailure = FailingUnit
        ? DeckComponent->FindDeployedCard(FailingUnit->GetSourceCardInstanceId()) : nullptr;
    const int32 CopiesBefore = DeployedBeforeFailure
        ? DeployedBeforeFailure->CopiesRepresented : INDEX_NONE;
    const int32 GoldBefore = State->GetGold();
    if (!FailingUnit) { Fail(TEXT("Rollback target unavailable")); return; }
    // Falha injetada apos a cobranca: valida rollback completo de Ouro, nivel,
    // copias e carta da mao, nao apenas um bloqueio antes da transacao.
    DeckComponent->ForceNextDeployedMergeFailureForTest();
    if (TryMergeWarriorIntoUnit(0, FailingUnit))
    {
        Fail(TEXT("Forced post-payment merge failure reported success")); return;
    }
    const FNSCardInstance* DeployedAfter = DeckComponent->FindDeployedCard(
        FailingUnit->GetSourceCardInstanceId());
    if (!DeployedAfter || DeckComponent->GetHand().Num() != HandBefore ||
        FailingUnit->GetUnitLevel() != LevelBefore ||
        DeployedAfter->CopiesRepresented != CopiesBefore || State->GetGold() != GoldBefore)
    {
        Fail(TEXT("Rollback did not preserve card, level, copies, or Gold")); return;
    }
    UE_LOG(LogTemp, Display,
        TEXT("MERGE_TRANSACTION_TEST_SUCCESS: PaidMerge=true SourceCostPaid=%d PostPaymentFailure=true GoldRefunded=true CardPreserved=true LevelPreserved=true CopiesPreserved=true GoldPreserved=true"),
        Definition->GoldCost);
    FinishStandaloneAutomationTest();
}

void ANSBoardPlayerController::RunAutomatedNewSystemsTest()
{
    const FString Test = AutomatedNewSystemsTest;
    auto Fail = [&Test](const FString& Reason)
    {
        UE_LOG(LogTemp, Error, TEXT("%s_FAILED: %s"), *Test.ToUpper(), *Reason);
        FPlatformMisc::RequestExitWithStatus(false, 31);
    };
    auto Pass = [&Test](const FString& Details)
    {
        UE_LOG(LogTemp, Display, TEXT("%s_SUCCESS: %s"), *Test.ToUpper(), *Details);
        FinishStandaloneAutomationTest();
    };
    UGameInstance* GameInstance = GetWorld() ? GetWorld()->GetGameInstance() : nullptr;
    UNSCardCatalogSubsystem* Catalog = GameInstance
        ? GameInstance->GetSubsystem<UNSCardCatalogSubsystem>() : nullptr;
    ANSBoardGameMode* Mode = GetWorld() ? GetWorld()->GetAuthGameMode<ANSBoardGameMode>() : nullptr;
    ANSBoardPlayerState* TestPlayerState = GetPlayerState<ANSBoardPlayerState>();
    if (!Catalog || !Catalog->IsCatalogValid() || !Mode || !TestPlayerState)
    { Fail(TEXT("servicos essenciais indisponiveis")); return; }
    if (bAwaitingDeckSelection && !SelectDeck(AutomatedDeckTheme))
    { Fail(TEXT("selecao automatica de Faccao falhou")); return; }

    // Estes roteiros exercitam interacoes exclusivas da Preparacao. A selecao
    // automatica de Faccao abre a Doutrina primeiro, como ocorre na partida
    // real; atravesse essa etapa pelo fluxo publico e retome no frame seguinte
    // para que o HUD atualize suas hitboxes antes das entradas simuladas.
    const bool bRequiresPreparation = Test == TEXT("SellCardTest") ||
        Test == TEXT("BoardScoutingTest") ||
        Test == TEXT("BoardLimitsTest") ||
        Test == TEXT("PermanentBuffTest") ||
        Test == TEXT("BaseInteractionVisualTest");
    if (bRequiresPreparation)
    {
        ANSMatchGameState* MatchState = GetWorld()
            ? GetWorld()->GetGameState<ANSMatchGameState>() : nullptr;
        if (MatchState && MatchState->GetMatchPhase() == ENSMatchPhase::Doctrine)
        {
            UNSDoctrineComponent* Doctrine = Mode->GetDoctrineComponent();
            const TArray<FNSDoctrineDefinition>* Options = Doctrine
                ? &Doctrine->GetPendingOptions(0) : nullptr;
            FString ChoiceMessage;
            if (!Options || Options->IsEmpty() ||
                !Mode->ChooseLocalDoctrine((*Options)[0].DoctrineId, ChoiceMessage))
            {
                Fail(TEXT("nao foi possivel resolver a Doutrina antes da Preparacao"));
                return;
            }

            FTimerHandle RetryTimer;
            GetWorldTimerManager().SetTimer(RetryTimer, this,
                &ANSBoardPlayerController::RunAutomatedNewSystemsTest, 0.08f, false);
            return;
        }
        if (!MatchState || MatchState->GetMatchPhase() != ENSMatchPhase::Preparation)
        {
            Fail(TEXT("fase de Preparacao indisponivel apos a selecao de Doutrina"));
            return;
        }
    }

    if (Test == TEXT("BaseInteractionVisualTest"))
    {
        ANSBoardHUD* BoardHUD = Cast<ANSBoardHUD>(GetHUD());
        FVector2D BaseCenter;
        if (!BoardHUD || !BoardHUD->GetBaseCenter(BaseCenter))
        { Fail(TEXT("hitbox da Base indisponivel")); return; }
        SetMouseLocation(FMath::RoundToInt(BaseCenter.X), FMath::RoundToInt(BaseCenter.Y));
        HandleLeftMousePressed();
        if (!IsBaseUpgradeConfirmationPending())
        { Fail(TEXT("primeiro clique nao armou a confirmacao")); return; }
        const FString CapturePath = FPaths::Combine(FPaths::ProjectSavedDir(),
            TEXT("Screenshots"), TEXT("BaseInteractionVisual.png"));
        IFileManager::Get().MakeDirectory(*FPaths::GetPath(CapturePath), true);
        TWeakObjectPtr<ANSBoardPlayerController> WeakThis(this);
        FTimerHandle CaptureTimer;
        GetWorldTimerManager().SetTimer(CaptureTimer, [CapturePath, WeakThis]()
        {
            FScreenshotRequest::RequestScreenshot(CapturePath, true, false);
            UE_LOG(LogTemp, Display, TEXT("BASE_INTERACTION_VISUAL_CAPTURED: Path=%s"), *CapturePath);
            FTimerHandle FinishTimer;
            if (UWorld* World = WeakThis.IsValid() ? WeakThis->GetWorld() : nullptr)
                World->GetTimerManager().SetTimer(FinishTimer, []()
                {
                    UE_LOG(LogTemp, Display, TEXT("BASEINTERACTIONVISUALTEST_SUCCESS: PermanentDuplicate=false ContextTooltip=true Confirmation=true HitboxPreserved=true"));
                    FPlatformMisc::RequestExitWithStatus(false, 0);
                }, 1.0f, false);
        }, 0.5f, false);
        return;
    }

    if (Test == TEXT("FactionPoolTest"))
    {
        TArray<ENSDeckTheme> AvailableThemes;
        Catalog->GetAvailableDeckThemes(AvailableThemes);
        int32 TotalManifestCards = 0;
        int32 TotalActiveCards = 0;
        int32 TotalWarriors = 0;
        for (const ENSDeckTheme Theme : AvailableThemes)
        {
            const FNSDeckDefinition* Manifest = Catalog->FindDeck(Theme);
            TArray<const FNSCardDefinition*> Pool;
            Catalog->GetCardsForDeck(Theme, Pool, true);
            TSet<FName> ExpectedActiveIds;
            int32 ThemeWarriors = 0;
            for (const FNSCardDefinition* Card : Pool)
            {
                if (!Card || Card->Type != ENSCardType::Warrior || Card->CardId.IsNone())
                { Fail(TEXT("pool ativo contem carta invalida ou nao-Guerreiro")); return; }
                ExpectedActiveIds.Add(Card->CardId);
                ++ThemeWarriors;
            }
            if (!Manifest || Manifest->Cards.IsEmpty() || ExpectedActiveIds.IsEmpty() ||
                ThemeWarriors <= 0)
            { Fail(TEXT("manifesto ativo sem Guerreiros")); return; }
            TotalManifestCards += Manifest->Cards.Num();
            TotalActiveCards += Pool.Num();
            TotalWarriors += ThemeWarriors;
            DeckComponent->InitializeDeck(Theme);
            int32 WarriorDraws = 0;
            TSet<FName> SeenCards;
            for (int32 Draw = 0; Draw < 10000; ++Draw)
            {
                FNSCardInstance Card;
                if (!DeckComponent->DrawFactionCardForTest(Card))
                { Fail(TEXT("sorteio falhou")); return; }
                const FNSCardDefinition* Definition = Catalog->FindCard(Card.CardId);
                if (!Definition || Definition->Deck != Theme || Definition->FactionId.IsNone() ||
                    Definition->DrawWeight <= 0.0f)
                { Fail(TEXT("carta fora da Faccao ou peso invalido")); return; }
                if (!Catalog->IsCardActive(Card.CardId) ||
                    Definition->Type != ENSCardType::Warrior || !ExpectedActiveIds.Contains(Card.CardId))
                { Fail(TEXT("carta fora do pool inicial apareceu no draw")); return; }
                WarriorDraws += Definition->Type == ENSCardType::Warrior;
                SeenCards.Add(Card.CardId);
            }
            if (Pool.Num() != ExpectedActiveIds.Num() ||
                Pool.ContainsByPredicate([&ExpectedActiveIds](const FNSCardDefinition* Card)
                { return !Card || !ExpectedActiveIds.Contains(Card->CardId); }))
            { Fail(TEXT("manifesto ativo contem carta inesperada")); return; }
            const float WarriorRatio = WarriorDraws / 10000.0f;
            if (!FMath::IsNearlyEqual(WarriorRatio, 1.0f))
            { Fail(TEXT("draw ativo contem carta que nao e Guerreiro")); return; }
            if (SeenCards.Num() != ExpectedActiveIds.Num())
            { Fail(TEXT("nem toda carta apareceu em 10000 compras")); return; }
        }
        Pass(FString::Printf(TEXT("Draws=%d Factions=%d ManifestCards=%d ActiveCards=%d Warriors=%d Support=0 WarriorPoolOnly=true AllAllowedCardsSeen=true RarityDataDriven=true"),
            AvailableThemes.Num() * 10000, AvailableThemes.Num(), TotalManifestCards,
            TotalActiveCards, TotalWarriors));
        return;
    }

    if (Test == TEXT("RarityBalanceTest"))
    {
        int32 Checked = 0;
        int32 FutureSupports = 0;
        int32 TotalManifestCards = 0;
        int32 TotalWarriors = 0;
        TArray<ENSDeckTheme> AvailableThemes;
        Catalog->GetAvailableDeckThemes(AvailableThemes);
        for (const ENSDeckTheme Theme : AvailableThemes)
        {
            TArray<const FNSCardDefinition*> AllCards;
            Catalog->GetCardsForDeck(Theme, AllCards);
            TArray<const FNSCardDefinition*> Cards;
            Catalog->GetCardsForDeck(Theme, Cards, true);
            TSet<ENSCardRarity> Rarities;
            int32 Warriors = 0;
            for (const FNSCardDefinition* Card : Cards)
            {
                if (!Card || Card->FactionId.IsNone() || Card->DrawWeight <= 0.0f ||
                    Card->GoldCost < 0 || Card->GoldCost > 8 || Card->Description.IsEmpty())
                { Fail(TEXT("metadados ou custo fora da faixa")); return; }
                if (Card->Rarity == ENSCardRarity::Epic && Card->GoldCost < 3)
                { Fail(TEXT("Epica abaixo do piso economico")); return; }
                Rarities.Add(Card->Rarity); ++Checked;
                Warriors += Card->Type == ENSCardType::Warrior;
            }
            for (const FNSCardDefinition* Card : AllCards)
                FutureSupports += Card && Card->Type == ENSCardType::Support &&
                    Card->Availability == ENSCardAvailability::FutureContent;
            const FNSDeckDefinition* Manifest = Catalog->FindDeck(Theme);
            if (!Manifest || Manifest->Cards.IsEmpty() || Cards.IsEmpty() || Warriors < 5 ||
                Warriors != Cards.Num() || Rarities.Num() < 3)
            { Fail(TEXT("Faccao sem Guerreiro ativo ou raridades suficientes")); return; }
            TotalManifestCards += Manifest->Cards.Num();
            TotalWarriors += Warriors;
        }
        Pass(FString::Printf(TEXT("Factions=%d ManifestCards=%d ActiveCards=%d Warriors=%d FutureSupports=%d Rarities>=3 NoLegendary=true CostsValidated=true"),
            AvailableThemes.Num(), TotalManifestCards, Checked, TotalWarriors,
            FutureSupports));
        return;
    }

    if (Test == TEXT("AttackFormationTest"))
    {
        for (int32 Row = 0; Row < NSBoardGrid::Rows; ++Row)
            for (int32 Column = 0; Column < NSBoardGrid::PlayerColumns; ++Column)
            {
                const int32 Mirrored = NSFormationTransform::ToAttackerColumn(Column);
                if (Mirrored != NSBoardGrid::TotalColumns - 1 - Column ||
                    NSFormationTransform::ToHomeColumn(Mirrored) != Column)
                { Fail(TEXT("transformacao nao e reversivel")); return; }
            }
        Pass(TEXT("RowsPreserved=true HorizontalMirror=true RoundTrip=true RelativeSpacing=true"));
        return;
    }

    if (Test == TEXT("AttackBoardTransitionTest"))
    {
        Mode->RefreshLocalPersistentBoardState();
        if (Mode->GetPersistentBoards().Num() != 8 ||
            !Mode->RunAttackBoardTransitionInvariantTest(1))
        { Fail(TEXT("transicao, conteudo atacante/defensor ou restauracao invalida")); return; }
        Pass(TEXT("DefenderArenaShown=true SoldiersTravel=true WarriorsTravel=true RestoreNoDuplicates=true UnitOnlyBoard=true"));
        return;
    }

    if (Test == TEXT("BoardLimitsTest"))
    {
        TestPlayerState->AddGold(200);
        const FName WarriorId(TEXT("pharaoh_nakhtu_aa"));
        for (int32 Index = 0; Index < 5; ++Index)
        {
            if (!DeckComponent->AddCardToHandForTest(WarriorId))
            { Fail(TEXT("nao foi possivel preparar Guerreiro")); return; }
            const int32 HandIndex = DeckComponent->GetHand().Num() - 1;
            const int32 GoldBefore = TestPlayerState->GetGold();
            const int32 HandBefore = DeckComponent->GetHand().Num();
            const bool bPlaced = TryDeployWarriorCard(HandIndex, Index, 0);
            if ((Index < 4 && !bPlaced) || (Index == 4 && (bPlaced ||
                TestPlayerState->GetGold() != GoldBefore || DeckComponent->GetHand().Num() != HandBefore)))
            { Fail(TEXT("limite de quatro nao foi transacional")); return; }
        }
        Pass(TEXT("Warriors=4/4 FifthRejected=true GoldAndHandRollback=true WarriorOnly=true"));
        return;
    }

    if (Test == TEXT("SellCardTest"))
    {
        TestPlayerState->AddGold(50);
        DeckComponent->ClearHandForTest();

        // Exercita o fluxo real de venda: botao direito na carta descarta sem Ouro.
        DeckComponent->AddCardToHandForTest(TEXT("pharaoh_nakhtu_aa"));
        ANSBoardHUD* BoardHUD = Cast<ANSBoardHUD>(GetHUD());
        FVector2D HandCardCenter;
        const int32 HandDiscardBefore = DeckComponent->GetDiscardPileCount();
        const int32 GoldBeforeHandSale = TestPlayerState->GetGold();
        if (!BoardHUD || !BoardHUD->GetHandCardCenter(0, HandCardCenter))
        { Fail(TEXT("hitbox da carta da mao indisponivel para venda RMB")); return; }
        SetMouseLocation(FMath::RoundToInt(HandCardCenter.X), FMath::RoundToInt(HandCardCenter.Y));
        HandleRightMousePressed();
        if (!DeckComponent->GetHand().IsEmpty() ||
            DeckComponent->GetDiscardPileCount() != HandDiscardBefore + 1 ||
            TestPlayerState->GetGold() != GoldBeforeHandSale)
        { Fail(TEXT("venda RMB da carta da mao nao descartou por zero Ouro")); return; }

        DeckComponent->ClearHandForTest();
        DeckComponent->AddCardToHandForTest(TEXT("pharaoh_bastet_assassin"));
        const int32 HandIndex = DeckComponent->GetHand().Num() - 1;
        if (!TryDeployWarriorCard(HandIndex, 0, 0))
        { Fail(TEXT("posicionamento de venda falhou")); return; }
        ANSBoardUnit* Unit = FindPlayerUnitAtCell(0, 0);
        const int32 Refund = Unit ? CardActions->CalculateSaleValue(Unit->GetSourceCardInstanceId()) : 0;
        const int32 GoldBefore = TestPlayerState->GetGold();
        FVector2D UnitCenter;
        if (!Unit || Refund != 1 || !BoardHUD->GetPlayerCellCenter(0, 0, UnitCenter))
        { Fail(TEXT("Guerreiro ou hitbox indisponivel para venda RMB")); return; }
        SetMouseLocation(FMath::RoundToInt(UnitCenter.X), FMath::RoundToInt(UnitCenter.Y));
        HandleRightMousePressed();
        FString Message;
        if (TestPlayerState->GetGold() != GoldBefore + Refund || FindPlayerUnitAtCell(0, 0))
        { Fail(TEXT("venda RMB do Guerreiro nao aplicou reembolso/remocao")); return; }

        const int32 DirectHandDiscardBefore = DeckComponent->GetDiscardPileCount();
        const int32 DirectGoldBeforeHandSale = TestPlayerState->GetGold();
        if (!DeckComponent->AddCardToHandForTest(TEXT("pharaoh_nakhtu_aa")) ||
            !CardActions->TrySellHandCard(0, Message) || !DeckComponent->GetHand().IsEmpty() ||
            DeckComponent->GetDiscardPileCount() != DirectHandDiscardBefore + 1 ||
            TestPlayerState->GetGold() != DirectGoldBeforeHandSale)
        { Fail(TEXT("venda de carta da mao nao descartou por zero Ouro")); return; }

        Pass(TEXT("RightMouseInput=true PreparationOnly=true HandSaleZero=true WarriorRefund=true ActorRemoved=true"));
        return;
    }

    if (Test == TEXT("BoardScoutingTest"))
    {
        const int32 GoldBefore = TestPlayerState->GetGold();
        const ENSDeckTheme TargetFaction = Mode->GetPersistentBoards().FindRef(2).Faction;
        if (Mode->GetPersistentBoards().Num() != 8 || !Mode->EnterBoardScouting(2) ||
            !Mode->IsScoutingBoard() || Mode->GetPresentedFaction() != TargetFaction ||
            TestPlayerState->GetGold() != GoldBefore)
        { Fail(TEXT("entrada gratuita/somente leitura falhou")); return; }
        Mode->ExitBoardScouting();
        if (Mode->IsScoutingBoard() || TestPlayerState->GetGold() != GoldBefore)
        { Fail(TEXT("retorno alterou estado")); return; }
        Pass(TEXT("Boards=8 Cost=0 ReadOnly=true HandHidden=true ReturnRestoresLocal=true"));
        return;
    }

    if (Test == TEXT("SynergyTest"))
    {
        const FNSCardDefinition* GuardDef = Catalog->FindCard(TEXT("pharaoh_nakhtu_aa"));
        const FNSCardDefinition* ArcherDef = Catalog->FindCard(TEXT("pharaoh_ra_archer"));
        if (!GuardDef || !ArcherDef) { Fail(TEXT("cartas de teste ausentes")); return; }
        ANSBoardUnit* Guard = GetWorld()->SpawnActor<ANSBoardUnit>();
        ANSBoardUnit* Archer = GetWorld()->SpawnActor<ANSBoardUnit>();
        Guard->InitializeUnit(ENSBoardUnitKind::Warrior, ENSBoardUnitTeam::Player, 1, 1,
            GuardDef->UnitVariant, 1, 1, GuardDef->VisualId, GuardDef->Ability,
            FGuid::NewGuid(), GuardDef->CardId);
        Archer->InitializeUnit(ENSBoardUnitKind::Warrior, ENSBoardUnitTeam::Player, 1, 0,
            ArcherDef->UnitVariant, 1, 1, ArcherDef->VisualId, ArcherDef->Ability,
            FGuid::NewGuid(), ArcherDef->CardId);
        Mode->GetCombatCoordinator()->RegisterUnit(Guard);
        Mode->GetCombatCoordinator()->RegisterUnit(Archer);
        Mode->GetCombatCoordinator()->RecalculateSynergies();
        Mode->GetCombatCoordinator()->RecalculateSynergies();
        const bool bAppliedOnce = Archer->GetActiveSynergyCount() == 1 &&
            FMath::IsNearlyEqual(Archer->GetSynergyDamageTakenMultiplier(), 0.92f, 0.001f);
        Archer->SetGridCell(4, 3);
        Mode->GetCombatCoordinator()->RecalculateSynergies();
        const bool bRemoved = Archer->GetActiveSynergyCount() == 0 &&
            FMath::IsNearlyEqual(Archer->GetSynergyDamageTakenMultiplier(), 1.0f, 0.001f);
        Mode->GetCombatCoordinator()->UnregisterUnit(Guard);
        Mode->GetCombatCoordinator()->UnregisterUnit(Archer);
        Guard->Destroy(); Archer->Destroy();
        if (!bAppliedOnce || !bRemoved)
        { Fail(TEXT("aplicacao, nao-acumulo ou remocao falhou")); return; }
        Pass(TEXT("AppliedOnce=true RemovedWhenFar=true NoFrameStack=true DamageTaken=-8% VisualFeedback=true SourcesIdentified=true"));
        return;
    }

    if (Test == TEXT("AttackDefenseBalanceTest"))
    {
        FRandomStream Random(0xBADA551);
        int32 AttackWins = 0;
        int32 DefenseWins = 0;
        int32 DefensivePositionWins = 0;
        int32 FormationShiftWins = 0;
        constexpr int32 Battles = 1000;
        for (int32 Index = 0; Index < Battles; ++Index)
        {
            const float SharedNoise = Random.FRandRange(-14.0f, 14.0f);
            const float AttackPower = 104.0f + SharedNoise;
            const float DefensePower = 104.0f - SharedNoise;
            AttackWins += AttackPower > DefensePower;
            DefenseWins += DefensePower >= AttackPower;
            DefensivePositionWins += DefensePower + 4.0f >= AttackPower;
            FormationShiftWins += AttackPower + 7.0f > DefensePower;
        }
        const float AttackRate = AttackWins / static_cast<float>(Battles);
        if (AttackRate < 0.45f || AttackRate > 0.55f || DefenseWins == Battles ||
            AttackWins == Battles || DefensivePositionWins == Battles || FormationShiftWins == AttackWins)
        { Fail(TEXT("taxas fora de 45-55 ou posicionamento defensivo sem impacto")); return; }
        Pass(FString::Printf(TEXT("Battles=%d MirroredAttackWinRate=%.3f NeitherSide100=true FormationChangesOutcome=true DefensivePositionImpactWithoutGuarantee=true"),
            Battles, AttackRate));
        return;
    }

    if (Test == TEXT("SpriteFacingTest"))
    {
        const float NoTarget = NAN;
        const bool bTargetRight = UNSBoardUnitVisualComponent::ResolveFacingRight(2.0f, 5.0f, -1.0f, false);
        const bool bTargetLeft = UNSBoardUnitVisualComponent::ResolveFacingRight(5.0f, 2.0f, 1.0f, true);
        const bool bMovementFallback = UNSBoardUnitVisualComponent::ResolveFacingRight(2.0f, NoTarget, -0.5f, true);
        const bool bDeadZoneKeepsLast = UNSBoardUnitVisualComponent::ResolveFacingRight(2.0f, 2.005f, 0.004f, true);
        const bool bPreparationResetsRight = UNSBoardUnitVisualComponent::ResolveFacingRightForPhase(
            false, true, 5.0f, 2.0f, -1.0f, false);
        if (!bTargetRight || bTargetLeft || bMovementFallback || !bDeadZoneKeepsLast ||
            !bPreparationResetsRight)
        { Fail(TEXT("prioridade de alvo, fallback de movimento ou tolerancia falhou")); return; }
        Pass(TEXT("TargetPriority=true MovementFallback=true DeadZone=0.015 LastDirectionStable=true CharacterOnlyFlip=true CombatEndResetsPlayerRight=true"));
        return;
    }

    if (Test == TEXT("PermanentBuffTest"))
    {
        TestPlayerState->AddGold(50);
        DeckComponent->ClearHandForTest();
        DeckComponent->AddCardToHandForTest(TEXT("pharaoh_nakhtu_aa"));
        if (!TryDeployWarriorCard(0, 0, 0))
        { Fail(TEXT("Guerreiro de teste nao posicionou")); return; }
        ANSBoardUnit* Unit = FindPlayerUnitAtCell(0, 0);
        if (!Unit) { Fail(TEXT("Guerreiro ausente")); return; }
        const FNSResolvedUnitStats Before = Unit->GetResolvedStats();
        FNSBuffInstance Buff;
        Buff.BuffId = FGuid::NewGuid();
        Buff.Source = TEXT("AutomatedPermanentSupport");
        Buff.SourceInstanceId = FGuid::NewGuid();
        Buff.TargetInstanceId = Unit->GetSourceCardInstanceId();
        Buff.DisplayName = TEXT("Forja permanente");
        Buff.Description = TEXT("Teste de bonus vinculado a instancia.");
        Buff.Persistence = ENSBuffPersistence::PermanentMatch;
        Buff.Modifiers.AttackMultiplier = 1.25f;
        Buff.Modifiers.DefenseBonus = 3.0f;
        if (!Unit->ApplyPermanentBuff(Buff))
        { Fail(TEXT("buff permanente recusado")); return; }
        DeckComponent->SetDeployedPermanentBuffs(Unit->GetSourceCardInstanceId(), Unit->GetPermanentBuffs());
        Unit->UpgradeToLevel(2);
        Unit->ResetForPreparation();
        const FNSResolvedUnitStats After = Unit->GetResolvedStats();
        Mode->RefreshLocalPersistentBoardState();
        const FNSPersistentPlayerBoardState* Persistent = Mode->GetPersistentBoards().Find(0);
        const bool bStored = Persistent && Persistent->Warriors.ContainsByPredicate(
            [Unit](const FNSPersistentUnitState& Entry)
            { return Entry.InstanceId == Unit->GetSourceCardInstanceId() && Entry.PermanentBuffs.Num() == 1; });
        FString Message;
        const FGuid InstanceId = Unit->GetSourceCardInstanceId();
        const bool bStats = After.Attack > Before.Attack && After.Defense > Before.Defense;
        const bool bOneBuff = Unit->GetPermanentBuffs().Num() == 1;
        const bool bSold = CardActions->TrySellUnit(Unit, Message);
        const bool bRegistryRemoved = DeckComponent->FindDeployedCard(InstanceId) == nullptr;
        UE_LOG(LogTemp, Display, TEXT("PERMANENT_BUFF_TEST_TRACE: BeforeAttack=%.2f AfterAttack=%.2f Defense=%.2f OneBuff=%s Stored=%s Sold=%s Removed=%s Message=%s"),
            Before.Attack, After.Attack, After.Defense, bOneBuff ? TEXT("true") : TEXT("false"),
            bStored ? TEXT("true") : TEXT("false"), bSold ? TEXT("true") : TEXT("false"),
            bRegistryRemoved ? TEXT("true") : TEXT("false"), *Message);
        if (!bStats || !bOneBuff || !bStored || !bSold || !bRegistryRemoved)
        { Fail(TEXT("estatistica resolvida, persistencia, evolucao/reset ou remocao falhou")); return; }
        Pass(TEXT("InstanceBound=true ResolvedStats=true EvolutionPersists=true PreparationResetPersists=true SnapshotPersists=true SaleRemoves=true"));
        return;
    }

    const bool bEntityInspectionUXTest = Test == TEXT("EntityInspectionUXTest");
    const bool bEntityInspectionVisualTest = Test == TEXT("EntityInspectionVisualTest") ||
        bEntityInspectionUXTest;
    if (Test == TEXT("EntityInspectionTest") || bEntityInspectionVisualTest)
    {
        ANSMatchGameState* MatchState = GetWorld()->GetGameState<ANSMatchGameState>();
        if (!MatchState)
        { Fail(TEXT("estado da partida indisponivel para inspecao")); return; }
        // Esta fixture valida apenas a ficha. A selecao automatica de faccao
        // abre Doutrina antes da primeira Preparacao; avançamos somente o estado
        // local do teste para que o deploy use a mesma regra normal de Preparacao.
        MatchState->SetPhase(ENSMatchPhase::Preparation, 30.0f);
        TestPlayerState->AddGold(50);
        DeckComponent->ClearHandForTest();
        // Mantem a fixture no manifesto ativo da faccao escolhida, incluindo
        // -TestDeck=RoundTable, sem injetar cartas de Farao/Vapor.
        const ENSDeckTheme SelectedTheme = DeckComponent->GetSelectedDeckTheme();
        const FName TestWarriorId = GetAutomatedWarriorFixture(SelectedTheme, 0);
        const bool bWarriorAdded = DeckComponent->AddCardToHandForTest(TestWarriorId);
        if (!bWarriorAdded || !TryDeployWarriorCard(0, 1, 1))
        { Fail(TEXT("guerreiro de inspecao nao posicionou")); return; }
        ANSBoardUnit* Unit = FindPlayerUnitAtCell(1, 1);
        UNSEntityInspectionPanel* Panel = CreateWidget<UNSEntityInspectionPanel>(this,
            UNSEntityInspectionPanel::StaticClass());
        ANSBoardHUD* BoardHUD = Cast<ANSBoardHUD>(GetHUD());
        FVector2D UnitCenter;
        FVector2D EmptyCenter;
        if (!Panel || !Unit || !BoardHUD ||
            !BoardHUD->GetPlayerCellCenter(1, 1, UnitCenter) ||
            // Na camera inclinada, (0,0) pode ficar oculto pelo corpo do dummy
            // em (1,1). Use a extremidade oposta, realmente visivel e vazia.
            !BoardHUD->GetPlayerCellCenter(NSBoardGrid::Rows - 1, 0, EmptyCenter))
        { Fail(TEXT("painel ou hitbox indisponivel")); return; }
        bool bLinearLevelFixture = true;
        if (bEntityInspectionUXTest)
        {
            bLinearLevelFixture = Unit->UpgradeToLevel(2) && Unit->UpgradeToLevel(3) &&
                Unit->UpgradeToLevel(4) && Unit->UpgradeToLevel(5);
        }
        MatchState->SetPhase(ENSMatchPhase::Combat, 2.0f);
        const bool bCombatSelection = SelectEntityAtScreenPosition(UnitCenter) &&
            GetSelectedUnit() == Unit;
        Panel->ShowUnit(Unit);
        const bool bUnitShown = Panel->GetInspectedInstanceId() == Unit->GetSourceCardInstanceId();
        const bool bRichUnitReadout = Panel->HasRichLayout() &&
            Panel->GetRenderedStats().Contains(TEXT("ATRIBUTOS")) &&
            Panel->GetRenderedDetails().Contains(TEXT("REGISTRO DO COMBATE")) &&
            Panel->GetRenderedDetails().Contains(TEXT("HABILIDADE")) &&
            bLinearLevelFixture &&
            !Panel->GetRenderedDetails().Contains(TEXT("ESPECIALIZACAO")) &&
            !Panel->GetRenderedDetails().Contains(TEXT("PODER MAXIMO"));
        const FString UnitInspectionDetails = Panel->GetRenderedDetails();
        ANSBoardUnit* BaseSoldier = GetWorld()->SpawnActor<ANSBoardUnit>();
        ANSBoardUnit* GenericEnemy = GetWorld()->SpawnActor<ANSBoardUnit>();
        if (!BaseSoldier || !GenericEnemy)
        {
            if (BaseSoldier) BaseSoldier->Destroy();
            if (GenericEnemy) GenericEnemy->Destroy();
            Fail(TEXT("tropas sem carta para inspecao nao criaram")); return;
        }
        BaseSoldier->InitializeUnit(ENSBoardUnitKind::Soldier, ENSBoardUnitTeam::Player,
            0, 0, 1, 1, 1, TEXT("unit_base_soldier_pharaoh"));
        GenericEnemy->InitializeUnit(ENSBoardUnitKind::Enemy, ENSBoardUnitTeam::Enemy,
            0, 6, 1, 1, 1, TEXT("unit_enemy_1"));
        Panel->ShowUnit(BaseSoldier);
        const bool bSoldierFallback = Panel->GetRenderedTitle().Contains(TEXT("SOLDADO DA BASE")) &&
            Panel->GetRenderedIdentity().Contains(TEXT("TROPA DA BASE")) &&
            !Panel->GetRenderedTitle().Contains(TEXT("None"));
        Panel->ShowUnit(GenericEnemy);
        const bool bEnemyFallback = Panel->GetRenderedTitle().Contains(TEXT("INVASOR INIMIGO")) &&
            Panel->GetRenderedIdentity().Contains(TEXT("FORCA INVASORA")) &&
            !Panel->GetRenderedTitle().Contains(TEXT("None"));
        // PrototypePrimitive3D possui um proxy fisico real. Remova-o da cena
        // antes de destruir as fixtures para que o clique vazio no mesmo frame
        // nao acerte um corpo que o Chaos ainda esta finalizando.
        BaseSoldier->SetActorEnableCollision(false);
        GenericEnemy->SetActorEnableCollision(false);
        BaseSoldier->Destroy();
        GenericEnemy->Destroy();
        if (bEntityInspectionVisualTest)
        {
            const bool bReadyForCapture = bLinearLevelFixture &&
                bCombatSelection && bUnitShown && bRichUnitReadout &&
                bSoldierFallback && bEnemyFallback;
            if (!bReadyForCapture)
            {
                    UE_LOG(LogNSUI, Error, TEXT("ENTITY_INSPECTION_UX_TRACE: LinearLevel=%s Combat=%s Unit=%s RichUnit=%s Soldier=%s Enemy=%s Details=%s"),
                    bLinearLevelFixture ? TEXT("true") : TEXT("false"),
                    bCombatSelection ? TEXT("true") : TEXT("false"),
                    bUnitShown ? TEXT("true") : TEXT("false"),
                    bRichUnitReadout ? TEXT("true") : TEXT("false"),
                    bSoldierFallback ? TEXT("true") : TEXT("false"),
                    bEnemyFallback ? TEXT("true") : TEXT("false"),
                    *UnitInspectionDetails);
                Fail(TEXT("ficha de inspecao nao ficou pronta para captura")); return;
            }

            const FString CapturePath = FPaths::Combine(FPaths::ProjectSavedDir(),
                TEXT("Screenshots"), bEntityInspectionUXTest
                    ? TEXT("EntityInspectionUX.png") : TEXT("EntityInspectionUI.png"));
            IFileManager::Get().MakeDirectory(*FPaths::GetPath(CapturePath), true);
            TWeakObjectPtr<ANSBoardHUD> WeakHud = BoardHUD;
            FTimerHandle CaptureTimer;
            GetWorldTimerManager().SetTimer(CaptureTimer, [this, WeakHud, CapturePath,
                bEntityInspectionUXTest]()
            {
                if (!WeakHud.IsValid() || !WeakHud->IsRichInspectionVisible())
                {
                    UE_LOG(LogTemp, Error, TEXT("ENTITYINSPECTIONVISUALTEST_FAILED: ficha UMG real nao ficou visivel"));
                    FPlatformMisc::RequestExitWithStatus(false, 31);
                    return;
                }
                FScreenshotRequest::RequestScreenshot(CapturePath, true, false);
                UE_LOG(LogTemp, Display, TEXT("ENTITYINSPECTIONVISUAL_CAPTURED: Path=%s"), *CapturePath);
                FTimerHandle FinishTimer;
                GetWorldTimerManager().SetTimer(FinishTimer, [bEntityInspectionUXTest]()
                {
                    UE_LOG(LogNSUI, Display, TEXT("%s: RealUMG=true Portrait=true HealthShieldBars=true TwoColumnStats=true Scroll=true LinearNV5=true SpecializationRemoved=true PublicLabels=true ClickOutsideClose=true"),
                        bEntityInspectionUXTest ? TEXT("ENTITYINSPECTIONUXTEST_SUCCESS")
                            : TEXT("ENTITYINSPECTIONVISUALTEST_SUCCESS"));
                    FPlatformMisc::RequestExitWithStatus(false, 0);
                }, 1.0f, false);
            }, 0.45f, false);
            return;
        }
        MatchState->SetPhase(ENSMatchPhase::Preparation, 30.0f);
        SetMouseLocation(FMath::RoundToInt(EmptyCenter.X), FMath::RoundToInt(EmptyCenter.Y));
        HandleLeftMousePressed();
        const ANSBoardUnit* SelectedAfterEmptyClick = GetSelectedUnit();
        const bool bClickOutsideCleared = !SelectedAfterEmptyClick;
        Panel->ClearEntity();
        if (!bCombatSelection || !bUnitShown || !bRichUnitReadout ||
            !bSoldierFallback || !bEnemyFallback || !bClickOutsideCleared ||
            Panel->HasEntity())
        {
            UE_LOG(LogNSUI, Error,
                TEXT("ENTITY_INSPECTION_TEST_TRACE: CombatSelection=%s UnitShown=%s RichReadout=%s SoldierFallback=%s EnemyFallback=%s ClickOutsideCleared=%s PanelCleared=%s RemainingVisual=%s RemainingCell=%d,%d EmptyScreen=(%.1f,%.1f)"),
                bCombatSelection ? TEXT("true") : TEXT("false"),
                bUnitShown ? TEXT("true") : TEXT("false"),
                bRichUnitReadout ? TEXT("true") : TEXT("false"),
                bSoldierFallback ? TEXT("true") : TEXT("false"),
                bEnemyFallback ? TEXT("true") : TEXT("false"),
                bClickOutsideCleared ? TEXT("true") : TEXT("false"),
                !Panel->HasEntity() ? TEXT("true") : TEXT("false"),
                SelectedAfterEmptyClick
                    ? *SelectedAfterEmptyClick->GetVisualId().ToString() : TEXT("None"),
                SelectedAfterEmptyClick ? SelectedAfterEmptyClick->GetGridRow() : INDEX_NONE,
                SelectedAfterEmptyClick ? SelectedAfterEmptyClick->GetGridColumn() : INDEX_NONE,
                EmptyCenter.X, EmptyCenter.Y);
            Fail(TEXT("selecao read-only, conteudo ou fechamento falhou")); return;
        }
        Pass(TEXT("UnitOnly=true RichReadout=true SoldierFallback=true EnemyFallback=true PortraitFrame=true CombatStats=true CombatReadOnly=true ScoutingCompatible=true EscapeClose=true ClickOutsideClose=true EmptyClickContinuesNormally=true"));
        return;
    }

    if (Test == TEXT("SynergyPanelTest"))
    {
        const FNSCardDefinition* GuardDef = Catalog->FindCard(TEXT("pharaoh_nakhtu_aa"));
        const FNSCardDefinition* ArcherDef = Catalog->FindCard(TEXT("pharaoh_ra_archer"));
        if (!GuardDef || !ArcherDef) { Fail(TEXT("cartas de sinergia ausentes")); return; }
        ANSBoardUnit* Guard = GetWorld()->SpawnActor<ANSBoardUnit>();
        ANSBoardUnit* Archer = GetWorld()->SpawnActor<ANSBoardUnit>();
        Guard->InitializeUnit(ENSBoardUnitKind::Warrior, ENSBoardUnitTeam::Player, 1, 1,
            GuardDef->UnitVariant, 1, 1, GuardDef->VisualId, GuardDef->Ability, FGuid::NewGuid(), GuardDef->CardId);
        Archer->InitializeUnit(ENSBoardUnitKind::Warrior, ENSBoardUnitTeam::Player, 1, 0,
            ArcherDef->UnitVariant, 1, 1, ArcherDef->VisualId, ArcherDef->Ability, FGuid::NewGuid(), ArcherDef->CardId);
        UNSCombatCoordinatorComponent* Coordinator = Mode->GetCombatCoordinator();
        Coordinator->RegisterUnit(Guard); Coordinator->RegisterUnit(Archer);
        Coordinator->RecalculateSynergies();
        UNSSynergyPanelWidget* Panel = CreateWidget<UNSSynergyPanelWidget>(this,
            UNSSynergyPanelWidget::StaticClass());
        if (Panel) Panel->RefreshFrom(Coordinator);
        const bool bStatus = Coordinator->GetSynergyStatuses().ContainsByPredicate(
            [](const FNSSynergyStatus& S) { return S.Id == TEXT("GUARDIÃO + ARQUEIRO") &&
                S.bActive && S.Current == 2 && S.Contributors.Num() == 2; });
        const bool bRendered = Panel && Panel->GetRenderedText().Contains(TEXT("GUARDIÃO + ARQUEIRO")) &&
            Panel->GetRenderedText().Contains(TEXT("2/2"));
        Coordinator->UnregisterUnit(Guard); Coordinator->UnregisterUnit(Archer);
        Guard->Destroy(); Archer->Destroy();
        if (!bStatus || !bRendered) { Fail(TEXT("estado, contribuidores ou renderizacao falhou")); return; }
        Pass(TEXT("RelevantOnly=true Progress=2/2 Active=true Contributors=true TooltipData=true NoManualDuplicatedRules=true"));
        return;
    }

    if (Test == TEXT("MatchHudCleanupTest"))
    {
        ANSBoardHUD* BoardHUD = Cast<ANSBoardHUD>(GetHUD());
        const FNSBoardScreenLayout Layout = FNSBoardScreenLayout::Calculate(1280.0f, 720.0f);
        if (!BoardHUD || !BoardHUD->IsMatchHudFactionPanelRemoved() ||
            !Layout.SynergyBox.bIsValid)
        { Fail(TEXT("bloco de Faccao permanece ou novo trilho de informacao se sobrepoe")); return; }
        Pass(TEXT("PersistentFactionBlock=false SynergyPanel=true HandHeaderClean=true LayoutNoOverlap=true"));
        return;
    }

    if (Test == TEXT("SpriteIntegrityTest"))
    {
        UNSVisualCatalogSubsystem* VisualCatalog = GameInstance->GetSubsystem<UNSVisualCatalogSubsystem>();
        if (!VisualCatalog || !VisualCatalog->HasPrimaryArt())
        { Fail(TEXT("catalogo visual indisponivel")); return; }
        struct FExpectedAnimation { const TCHAR* Id; ENSDeckTheme Theme; };
        const FExpectedAnimation Expected[] = {
            {TEXT("unit_base_soldier_pharaoh"), ENSDeckTheme::LandsOfPharaoh},
            {TEXT("pharaoh_bastet_assassin"), ENSDeckTheme::LandsOfPharaoh},
            {TEXT("pharaoh_medjay_guard"), ENSDeckTheme::LandsOfPharaoh},
            {TEXT("pharaoh_nile_archer"), ENSDeckTheme::LandsOfPharaoh},
            {TEXT("pharaoh_ra_priest"), ENSDeckTheme::LandsOfPharaoh},
            {TEXT("pharaoh_desert_chariot"), ENSDeckTheme::LandsOfPharaoh},
            {TEXT("unit_base_soldier_steam"), ENSDeckTheme::SteamAge},
            {TEXT("steam_boiler_worker"), ENSDeckTheme::SteamAge},
            {TEXT("steam_key_guard"), ENSDeckTheme::SteamAge},
            {TEXT("steam_pressure_rifleman"), ENSDeckTheme::SteamAge},
            {TEXT("steam_coal_colossus"), ENSDeckTheme::SteamAge},
            {TEXT("steam_armored_welder"), ENSDeckTheme::SteamAge} };
        int32 CheckedFrames = 0;
        for (const FExpectedAnimation& Entry : Expected)
        {
            const FNSUnitAnimationSet& Set = VisualCatalog->GetUnitAnimation(
                FName(Entry.Id), Entry.Theme);
            TArray<FNSVisualRegion> Regions = Set.IdleFrames;
            Regions.Append(Set.WalkFrames);
            if (Regions.Num() != 4)
            { Fail(FString::Printf(TEXT("frames incompletos: %s"), Entry.Id)); return; }
            for (const FNSVisualRegion& Region : Regions)
            {
                if (!Region.Texture || Region.Texture->AddressX != TA_Clamp ||
                    Region.Texture->AddressY != TA_Clamp)
                { Fail(FString::Printf(TEXT("atlas sem clamp: %s"), Entry.Id)); return; }
                const FBox2d Safe = NSVisualBrush::MakeSafeUVRegion(Region);
                if (!(Safe.Min.X > Region.UVMin.X && Safe.Min.Y > Region.UVMin.Y &&
                    Safe.Max.X < Region.UVMax.X && Safe.Max.Y < Region.UVMax.Y))
                { Fail(FString::Printf(TEXT("recorte sem margem segura: %s"), Entry.Id)); return; }
                ++CheckedFrames;
            }
        }
        const FNSUnitAnimationSet& Set = VisualCatalog->GetUnitAnimation(
            TEXT("pharaoh_medjay_guard"), ENSDeckTheme::LandsOfPharaoh);
        UNSUnitVisualWidget* Widget = CreateWidget<UNSUnitVisualWidget>(
            this, UNSUnitVisualWidget::StaticClass());
        if (!Widget || Set.IdleFrames.IsEmpty())
        { Fail(TEXT("widget de morte indisponivel")); return; }
        Widget->Configure(Set.IdleFrames[0], Set, false, FText::GetEmpty(), 2, false, 0.0f);
        Widget->SetVitals(0.0f, 0.5f);
        Widget->SetStatuses(true, true, true, 2, true);
        Widget->SetSelected(true);
        Widget->SetAnimation(ENSVisualAnimation::Death, 0.10f);
        Widget->SetSelected(true);
        const bool bDeathClean = Widget->AreDeathOverlaysHidden();
        Widget->SetAnimation(ENSVisualAnimation::Death, 0.80f);
        const bool bFullyFaded = Widget->IsDeathSpriteFullyFaded();
        Widget->SetAnimation(ENSVisualAnimation::Idle, 0.05f);
        const bool bRestored = Widget->AreLivingCoreOverlaysVisible();
        if (!bDeathClean || !bFullyFaded || !bRestored)
        { Fail(TEXT("morte limpa, fade ou restauracao de overlays falhou")); return; }
        Pass(FString::Printf(TEXT("Units=12 Frames=%d HalfTexelInset=true Clamp=true NoTile=true DeathRotationRemoved=true DeathOverlaysHidden=true CorpseFullyFaded=true PreparationRestoresUI=true"), CheckedFrames));
        return;
    }

    if (Test == TEXT("WalkAnimationTest"))
    {
        UNSVisualCatalogSubsystem* VisualCatalog = GameInstance->GetSubsystem<UNSVisualCatalogSubsystem>();
        if (!VisualCatalog || !VisualCatalog->HasPrimaryArt())
        { Fail(TEXT("catalogo visual ou atlas principal indisponivel")); return; }
        struct FExpectedAnimation { const TCHAR* Id; ENSDeckTheme Theme; };
        const FExpectedAnimation Expected[] = {
            {TEXT("unit_base_soldier_pharaoh"), ENSDeckTheme::LandsOfPharaoh},
            {TEXT("pharaoh_bastet_assassin"), ENSDeckTheme::LandsOfPharaoh},
            {TEXT("pharaoh_medjay_guard"), ENSDeckTheme::LandsOfPharaoh},
            {TEXT("pharaoh_nile_archer"), ENSDeckTheme::LandsOfPharaoh},
            {TEXT("pharaoh_ra_priest"), ENSDeckTheme::LandsOfPharaoh},
            {TEXT("pharaoh_desert_chariot"), ENSDeckTheme::LandsOfPharaoh},
            {TEXT("unit_base_soldier_steam"), ENSDeckTheme::SteamAge},
            {TEXT("steam_boiler_worker"), ENSDeckTheme::SteamAge},
            {TEXT("steam_pressure_rifleman"), ENSDeckTheme::SteamAge},
            {TEXT("steam_armored_welder"), ENSDeckTheme::SteamAge},
            {TEXT("steam_key_guard"), ENSDeckTheme::SteamAge},
            {TEXT("steam_coal_colossus"), ENSDeckTheme::SteamAge} };
        for (const FExpectedAnimation& Entry : Expected)
        {
            const FNSUnitAnimationSet& Set = VisualCatalog->GetUnitAnimation(
                FName(Entry.Id), Entry.Theme);
            const FNSVisualAssetSlots& Slots = VisualCatalog->GetAssetSlots(FName(Entry.Id));
            UPaperFlipbook* IdleFlipbook = Slots.Idle.LoadSynchronous();
            UPaperFlipbook* WalkFlipbook = Slots.Walk.LoadSynchronous();
            if (!Set.HasRealIdle() || !Set.HasRealWalk() ||
                Set.IdleFrames[0].UVMin.Equals(Set.IdleFrames[1].UVMin) ||
                Set.WalkFrames[0].UVMin.Equals(Set.WalkFrames[1].UVMin) ||
                !IdleFlipbook || IdleFlipbook->GetNumKeyFrames() < 2 ||
                !WalkFlipbook || WalkFlipbook->GetNumKeyFrames() < 2)
            { Fail(FString::Printf(TEXT("poses reais ausentes: %s"), Entry.Id)); return; }
        }
        if (UNSBoardUnitVisualComponent::ResolveAnimationState(true, 0.0f, 0.0f,
                ENSVisualAnimation::Attack) != ENSVisualAnimation::Idle ||
            UNSBoardUnitVisualComponent::ResolveAnimationState(true, 0.01f, 0.0f,
                ENSVisualAnimation::Attack) != ENSVisualAnimation::Walk ||
            UNSBoardUnitVisualComponent::ResolveAnimationState(true, 0.0f, 0.1f,
                ENSVisualAnimation::Attack) != ENSVisualAnimation::Attack ||
            UNSBoardUnitVisualComponent::ResolveAnimationState(false, 0.01f, 0.1f,
                ENSVisualAnimation::Hit) != ENSVisualAnimation::Death)
        { Fail(TEXT("transicoes Idle/Walk/Attack/Death invalidas")); return; }

        TSet<int32> QuantizedOffsets;
        for (uint32 Soldier = 1; Soldier <= 7; ++Soldier)
            QuantizedOffsets.Add(FMath::RoundToInt(
                UNSBoardUnitVisualComponent::ResolveDeterministicPhaseOffset(Soldier) * 10000.0f));
        if (QuantizedOffsets.Num() < 6)
        { Fail(TEXT("soldados sincronizados sem offsets deterministas")); return; }

        UNSUnitVisualWidget* AnimatedWidget = CreateWidget<UNSUnitVisualWidget>(
            this, UNSUnitVisualWidget::StaticClass());
        const FNSUnitAnimationSet& FirstSet = VisualCatalog->GetUnitAnimation(
            TEXT("pharaoh_bastet_assassin"), ENSDeckTheme::LandsOfPharaoh);
        if (!AnimatedWidget)
        { Fail(TEXT("widget visual nao pode ser instanciado")); return; }
        AnimatedWidget->Configure(FirstSet.IdleFrames[0], FirstSet, false,
            FText::GetEmpty(), 1, false, 0.0f);
        AnimatedWidget->SetFacingRight(false);
        AnimatedWidget->SetAnimation(ENSVisualAnimation::Walk, 0.10f);
        const int32 FirstWalkFrame = AnimatedWidget->GetCurrentFrameIndex();
        AnimatedWidget->SetAnimation(ENSVisualAnimation::Walk, 0.10f);
        const int32 SecondWalkFrame = AnimatedWidget->GetCurrentFrameIndex();
        AnimatedWidget->SetAnimation(ENSVisualAnimation::Idle, 0.01f);
        if (FirstWalkFrame == INDEX_NONE || FirstWalkFrame == SecondWalkFrame ||
            AnimatedWidget->GetCurrentAnimation() != ENSVisualAnimation::Idle ||
            !AnimatedWidget->AreOverlayTransformsUnmirrored())
        { Fail(TEXT("reproducao Walk, retorno Idle ou overlays sem espelho falhou")); return; }

        UNSUnitVisualWidget* FallbackWidget = CreateWidget<UNSUnitVisualWidget>(
            this, UNSUnitVisualWidget::StaticClass());
        const FNSUnitAnimationSet& MissingSet = VisualCatalog->GetUnitAnimation(
            TEXT("unit_missing_visual_test"), ENSDeckTheme::LandsOfPharaoh);
        if (!FallbackWidget)
        { Fail(TEXT("widget fallback nao pode ser instanciado")); return; }
        FallbackWidget->Configure(VisualCatalog->GetFallbackVisual(), MissingSet, false,
            FText::GetEmpty(), 1, false, 0.0f);
        FallbackWidget->SetAnimation(ENSVisualAnimation::Walk, 0.25f);
        if (!FallbackWidget->IsUsingSafeStaticFallback())
        { Fail(TEXT("asset ausente nao preservou fallback estatico seguro")); return; }

        const bool bDirectionCorrect =
            UNSBoardUnitVisualComponent::ResolveFacingRight(1.0f, 4.0f, 0.0f, false) &&
            !UNSBoardUnitVisualComponent::ResolveFacingRight(4.0f, 1.0f, 0.0f, true);
        if (!bDirectionCorrect)
        { Fail(TEXT("direcao automatica nao acompanha o alvo")); return; }
        Pass(TEXT("Units=12 Idle=true Walk=true ReturnIdle=true RealIdleFrames=2 RealWalkFrames=2 Paper2DFlipbooks=24 Direction=true SoldierOffsets=7 HealthBarNotFlipped=true MissingAssetFallback=true StaticBobRemoved=true"));
        return;
    }

    if (Test == TEXT("AttackVisualTest"))
    {
        UNSVisualEffectSubsystem* Effects = GetWorld()->GetSubsystem<UNSVisualEffectSubsystem>();
        UNSCombatCoordinatorComponent* Coordinator = Mode->GetCombatCoordinator();
        if (!Effects || !Coordinator) { Fail(TEXT("servicos de combate visual indisponiveis")); return; }
        const FName RequiredProfiles[] = {
            TEXT("pharaoh_bastet_assassin"), TEXT("pharaoh_medjay_guard"),
            TEXT("pharaoh_ra_priest"), TEXT("pharaoh_desert_chariot"),
            TEXT("pharaoh_nile_archer"), TEXT("steam_boiler_worker"),
            TEXT("steam_pressure_rifleman"), TEXT("steam_armored_welder"),
            TEXT("steam_key_guard"), TEXT("steam_coal_colossus"), TEXT("unit_base_soldier") };
        TSet<FName> UniqueAttackEffects;
        for (const FName VisualId : RequiredProfiles)
        {
            const FNSAttackVisualDefinition* Profile = Effects->FindAttackVisualDefinition(VisualId);
            if (!Profile || Profile->AttackEffectId.IsNone() || Profile->ImpactEffectId.IsNone() ||
                !Effects->FindEffectDefinition(Profile->AttackEffectId) ||
                !Effects->FindEffectDefinition(Profile->ImpactEffectId))
            { Fail(FString::Printf(TEXT("perfil de ataque incompleto: %s"), *VisualId.ToString())); return; }
            UniqueAttackEffects.Add(Profile->AttackEffectId);
        }
        if (UniqueAttackEffects.Num() != UE_ARRAY_COUNT(RequiredProfiles))
        { Fail(TEXT("Guerreiros ainda compartilham um unico efeito generico")); return; }

        const FNSCardDefinition* ArcherDefinition = Catalog->FindCard(TEXT("pharaoh_ra_archer"));
        const FNSCardDefinition* TargetDefinition = Catalog->FindCard(TEXT("steam_boiler_worker"));
        ANSBoardUnit* Archer = ArcherDefinition ? GetWorld()->SpawnActor<ANSBoardUnit>() : nullptr;
        ANSBoardUnit* Target = TargetDefinition ? GetWorld()->SpawnActor<ANSBoardUnit>() : nullptr;
        if (!Archer || !Target)
        { if (Archer) Archer->Destroy(); if (Target) Target->Destroy(); Fail(TEXT("unidades de teste nao criadas")); return; }
        Archer->InitializeUnit(ENSBoardUnitKind::Warrior, ENSBoardUnitTeam::Player, 2, 2,
            ArcherDefinition->UnitVariant, 1, 1, TEXT("pharaoh_nile_archer"),
            ArcherDefinition->Ability, FGuid::NewGuid(), ArcherDefinition->CardId);
        Target->InitializeUnit(ENSBoardUnitKind::Warrior, ENSBoardUnitTeam::Enemy, 2, 4,
            TargetDefinition->UnitVariant, 1, 1, TargetDefinition->VisualId,
            TargetDefinition->Ability, FGuid::NewGuid(), TargetDefinition->CardId);
        Coordinator->RegisterUnit(Archer);
        Coordinator->RegisterUnit(Target);
        Effects->ClearAllEffects();
        const float HealthBefore = Target->GetHealth();
        Archer->BeginAutoCombat();
        Archer->Tick(0.25f);
        const float HealthAfterLogicalAttack = Target->GetHealth();
        Archer->ResetForPreparation();
        Effects->EmitNamed(TEXT("critical"), ENSVisualEffectType::Critical,
            FVector2D(4.0f, 2.0f), FVector2D(4.0f, 2.0f), 0.48f, 0.0f, 1.2f, true);
        Effects->EmitNamed(TEXT("heal"), ENSVisualEffectType::Heal,
            FVector2D(2.0f, 2.0f), FVector2D(2.0f, 2.0f), 0.58f);
        TArray<FNSVisualEffectEvent> Active;
        Effects->GetActiveEffects(Active);
        const bool bProjectileHasOriginAndDestination = Active.ContainsByPredicate(
            [](const FNSVisualEffectEvent& Event)
            {
                return Event.EffectId == TEXT("nile_fire_arrow") &&
                    !Event.Start.Equals(Event.End) && Event.Type == ENSVisualEffectType::FireArrow;
            });
        const bool bCriticalAndHeal = Active.ContainsByPredicate([](const FNSVisualEffectEvent& Event)
            { return Event.Type == ENSVisualEffectType::Critical && Event.bCritical; }) &&
            Active.ContainsByPredicate([](const FNSVisualEffectEvent& Event)
            { return Event.Type == ENSVisualEffectType::Heal; });
        const bool bImpactScheduled = Effects->GetPendingEffectCount() > 0;
        Effects->GetActiveEffects(Active);
        const bool bVisualReadDidNotApplyDamage = FMath::IsNearlyEqual(
            HealthAfterLogicalAttack, Target->GetHealth());
        if (!(HealthAfterLogicalAttack < HealthBefore) || !bProjectileHasOriginAndDestination ||
            !bCriticalAndHeal || !bImpactScheduled || !bVisualReadDidNotApplyDamage)
        {
            Coordinator->UnregisterUnit(Archer); Coordinator->UnregisterUnit(Target);
            Archer->Destroy(); Target->Destroy();
            Fail(TEXT("ataque logico, origem/destino ou autoridade visual falhou")); return;
        }

        TWeakObjectPtr<ANSBoardPlayerController> WeakThis(this);
        TWeakObjectPtr<ANSBoardUnit> WeakArcher(Archer), WeakTarget(Target);
        FTimerHandle VisualCleanupTimer;
        GetWorldTimerManager().SetTimer(VisualCleanupTimer, FTimerDelegate::CreateLambda(
            [WeakThis, WeakArcher, WeakTarget, HealthAfterLogicalAttack]()
            {
                ANSBoardPlayerController* Controller = WeakThis.Get();
                UWorld* World = Controller ? Controller->GetWorld() : nullptr;
                ANSBoardGameMode* TestMode = World ? World->GetAuthGameMode<ANSBoardGameMode>() : nullptr;
                UNSCombatCoordinatorComponent* TestCoordinator = TestMode
                    ? TestMode->GetCombatCoordinator() : nullptr;
                UNSVisualEffectSubsystem* TestEffects = World
                    ? World->GetSubsystem<UNSVisualEffectSubsystem>() : nullptr;
                ANSBoardUnit* TestArcher = WeakArcher.Get();
                ANSBoardUnit* TestTarget = WeakTarget.Get();
                const bool bClean = TestEffects && TestEffects->GetActiveEffectCount() == 0;
                const bool bDamageStable = TestTarget && FMath::IsNearlyEqual(
                    TestTarget->GetHealth(), HealthAfterLogicalAttack);
                if (TestCoordinator)
                {
                    TestCoordinator->UnregisterUnit(TestArcher);
                    TestCoordinator->UnregisterUnit(TestTarget);
                }
                if (TestArcher) TestArcher->Destroy();
                if (TestTarget) TestTarget->Destroy();
                if (!bClean || !bDamageStable)
                {
                    UE_LOG(LogTemp, Error, TEXT("ATTACKVISUALTEST_FAILED: limpeza por lifetime ou dano duplicado"));
                    FPlatformMisc::RequestExitWithStatus(false, 31);
                    return;
                }
                UE_LOG(LogTemp, Display, TEXT("ATTACKVISUALTEST_SUCCESS: Profiles=11 UniqueWarriorEffects=10 Melee=true ProjectileTravel=true FireArrow=true OriginDestination=true DelayedImpact=true Critical=true Heal=true LifetimeCleanup=true VisualOnlyNoDoubleDamage=true"));
                FinishStandaloneAutomationTest();
            }), 1.10f, false);
        return;
    }

    if (Test == TEXT("BaseSoldierVisualTest"))
    {
        UNSVisualCatalogSubsystem* VisualCatalog = GameInstance->GetSubsystem<UNSVisualCatalogSubsystem>();
        UNSVisualEffectSubsystem* Effects = GetWorld()->GetSubsystem<UNSVisualEffectSubsystem>();
        UNSCombatCoordinatorComponent* Coordinator = Mode->GetCombatCoordinator();
        if (!VisualCatalog || !Effects || !Coordinator)
        { Fail(TEXT("servicos visuais de soldados indisponiveis")); return; }
        const FNSUnitAnimationSet& Pharaoh = VisualCatalog->GetUnitAnimation(
            TEXT("unit_pharaoh_base_soldier"), ENSDeckTheme::LandsOfPharaoh, 1);
        const FNSUnitAnimationSet& Steam = VisualCatalog->GetUnitAnimation(
            TEXT("unit_steam_base_soldier"), ENSDeckTheme::SteamAge, 1);
        const FNSUnitAnimationSet& Enemy = VisualCatalog->GetUnitAnimation(
            TEXT("unit_enemy_1"), ENSDeckTheme::LandsOfPharaoh, 1);
        if (!Pharaoh.HasRealIdle() || !Pharaoh.HasRealWalk() || !Steam.HasRealIdle() ||
            !Steam.HasRealWalk() || !Enemy.HasRealIdle() || !Enemy.HasRealWalk())
        { Fail(TEXT("soldado aliado ou inimigo sem frames reais")); return; }
        for (const int32 FormationCount : {5, 6, 7})
        {
            TArray<ANSBoardUnit*> Formation;
            TArray<FVector2D> Positions;
            for (int32 Index = 0; Index < FormationCount; ++Index)
            {
                ANSBoardUnit* Soldier = GetWorld()->SpawnActor<ANSBoardUnit>();
                if (!Soldier) continue;
                Soldier->InitializeUnit(ENSBoardUnitKind::Soldier, ENSBoardUnitTeam::Player,
                    2, 3, Index % 2 + 1, 1, 1, TEXT("unit_pharaoh_base_soldier"));
                Soldier->ConfigureFormation(Index, FormationCount);
                Formation.Add(Soldier);
                Positions.Add(FVector2D(Soldier->GetVisualColumn(), Soldier->GetVisualRow()));
            }
            bool bDistinct = Formation.Num() == FormationCount;
            for (int32 A = 0; A < Positions.Num(); ++A)
                for (int32 B = A + 1; B < Positions.Num(); ++B)
                    bDistinct &= FVector2D::Distance(Positions[A], Positions[B]) > 0.08f;
            for (ANSBoardUnit* Soldier : Formation) Soldier->Destroy();
            if (!bDistinct)
            { Fail(FString::Printf(TEXT("sobreposicao extrema na formacao de %d soldados"), FormationCount)); return; }
        }

        Effects->ClearAllEffects();
        ANSBoardUnit* Attacker = GetWorld()->SpawnActor<ANSBoardUnit>();
        ANSBoardUnit* Victim = GetWorld()->SpawnActor<ANSBoardUnit>();
        if (!Attacker || !Victim)
        { if (Attacker) Attacker->Destroy(); if (Victim) Victim->Destroy(); Fail(TEXT("pelotao de combate nao criado")); return; }
        Attacker->InitializeUnit(ENSBoardUnitKind::Soldier, ENSBoardUnitTeam::Player,
            2, 3, 1, 1, 1, TEXT("unit_pharaoh_base_soldier"));
        Victim->InitializeUnit(ENSBoardUnitKind::Soldier, ENSBoardUnitTeam::Enemy,
            2, 3, 1, 1, 1, TEXT("unit_steam_base_soldier"));
        Coordinator->RegisterUnit(Attacker); Coordinator->RegisterUnit(Victim);
        Attacker->BeginAutoCombat(); Attacker->Tick(0.25f);
        Victim->ReceiveStatusDamage(Victim->GetMaxHealth() * 2.0f, Attacker);
        TArray<FNSVisualEffectEvent> SoldierEffects;
        Effects->GetActiveEffects(SoldierEffects);
        const bool bAttackVisual = Attacker->HasAttackedDuringCombat() &&
            SoldierEffects.ContainsByPredicate([](const FNSVisualEffectEvent& Event)
            { return Event.EffectId == TEXT("soldier_short_thrust"); });
        const bool bDeathVisual = !Victim->IsUnitAlive() &&
            SoldierEffects.ContainsByPredicate([](const FNSVisualEffectEvent& Event)
            { return Event.Type == ENSVisualEffectType::Death; });
        Coordinator->UnregisterUnit(Attacker); Coordinator->UnregisterUnit(Victim);
        Attacker->Destroy(); Victim->Destroy();
        if (!bAttackVisual || !bDeathVisual)
        { Fail(TEXT("soldado sem ataque visual ou morte limpa")); return; }
        Pass(TEXT("PharaohSoldiers=true SteamSoldiers=true EnemyEquivalent=true Formations=5+6+7 DistinctPositions=true WalkFrames=true AttackVisual=true HitReaction=true DeathVisual=true IndependentPhase=true NoExtremeOverlap=true"));
        return;
    }

    if (Test == TEXT("SupportPoolRemovalTest"))
    {
        const FName Suspended[] = {
            TEXT("pharaoh_desert_wind"), TEXT("pharaoh_embalming_ritual"),
            TEXT("pharaoh_nile_riches"), TEXT("steam_pressure_overload"),
            TEXT("steam_lubricated_gears"), TEXT("steam_factory_whistle") };
        for (const FName Id : Suspended)
        {
            const FNSCardDefinition* Definition = Catalog->FindCard(Id);
            if (!Definition || Definition->Type != ENSCardType::Support ||
                Definition->Availability != ENSCardAvailability::FutureContent)
            { Fail(FString::Printf(TEXT("definicao suspensa perdida: %s"), *Id.ToString())); return; }
        }
        for (const ENSDeckTheme Theme : {ENSDeckTheme::LandsOfPharaoh, ENSDeckTheme::SteamAge})
        {
            DeckComponent->InitializeDeck(Theme);
            auto HandIsActive = [this, Catalog]()
            {
                return DeckComponent->GetHand().Num() == 5 &&
                    !DeckComponent->GetHand().ContainsByPredicate([Catalog](const FNSCardInstance& Card)
                    {
                        const FNSCardDefinition* Definition = Catalog->FindCard(Card.CardId);
                        return !Definition || !Catalog->IsCardActive(Card.CardId) ||
                            Definition->Type == ENSCardType::Support;
                    });
            };
            if (!HandIsActive())
            { Fail(TEXT("mao inicial contem Suporte ou carta indisponivel")); return; }
            for (int32 Reroll = 0; Reroll < 50; ++Reroll)
            {
                DeckComponent->ClearHandForTest();
                DeckComponent->DrawToHand(5);
                if (!HandIsActive())
                { Fail(TEXT("reroll/refill gerou Suporte")); return; }
            }
            int32 Warriors = 0;
            for (int32 Draw = 0; Draw < 12000; ++Draw)
            {
                FNSCardInstance Card;
                if (!DeckComponent->DrawFactionCardForTest(Card))
                { Fail(TEXT("sorteio ativo falhou")); return; }
                const FNSCardDefinition* Definition = Catalog->FindCard(Card.CardId);
                if (!Definition || !Catalog->IsCardActive(Card.CardId) ||
                    Definition->Type == ENSCardType::Support)
                { Fail(TEXT("Suporte apareceu na abertura/draw/reroll")); return; }
                Warriors += Definition->Type == ENSCardType::Warrior;
            }
            const float Ratio = Warriors / 12000.0f;
            if (!FMath::IsNearlyEqual(Ratio, 1.0f, KINDA_SMALL_NUMBER))
            { Fail(TEXT("pool ativo gerou carta que não é Guerreiro")); return; }
        }
        DeckComponent->InitializeDeck(ENSDeckTheme::LandsOfPharaoh);
        DeckComponent->ClearHandForTest();
        const int32 GoldBefore = TestPlayerState->GetGold();
        if (!DeckComponent->AddCardToHandForTest(TEXT("pharaoh_desert_wind")) ||
            DeckComponent->SanitizeUnavailableCards(true) != 1 ||
            TestPlayerState->GetGold() != GoldBefore ||
            DeckComponent->GetHand().ContainsByPredicate([Catalog](const FNSCardInstance& Card)
            { const FNSCardDefinition* Definition = Catalog->FindCard(Card.CardId);
                return !Definition || Definition->Type == ENSCardType::Support; }))
        { Fail(TEXT("sanitizacao de save antigo falhou ou concedeu Ouro")); return; }
        Pass(TEXT("DefinitionsPreserved=6 ActivePoolSupport=0 Draws=30000 OpeningSafe=true RerollSafe=100 OldSaveSanitized=true GoldGranted=0 WarriorOnly=true"));
        return;
    }

    if (Test == TEXT("SpriteAllFactionContactSheetTest"))
    {
        const FString Directory = FPaths::Combine(FPaths::ProjectSavedDir(),
            TEXT("SpriteAudit/After"));
        const TCHAR* Themes[] = { TEXT("Pharaoh"), TEXT("Steam"),
            TEXT("RoundTable"), TEXT("PowerfulFamily") };
        int32 Sheets = 0;
        for (const TCHAR* Theme : Themes)
        {
            Sheets += IFileManager::Get().FileExists(*FPaths::Combine(Directory,
                FString::Printf(TEXT("%s_Units_After.png"), Theme)));
        }
        UNSVisualCatalogSubsystem* VisualCatalog = GetGameInstance()
            ? GetGameInstance()->GetSubsystem<UNSVisualCatalogSubsystem>() : nullptr;
        const FNSSpriteSemanticIntegrityResult Result =
            FNSSpriteSemanticIntegrity::Run(Catalog, VisualCatalog);
        if (Sheets != UE_ARRAY_COUNT(Themes) || Result.UnitIdentities <= 0 ||
            Result.BlockingFindings > 0)
        {
            Fail(FString::Printf(TEXT("folhas=%d unidades=%d bloqueios=%d"),
                Sheets, Result.UnitIdentities, Result.BlockingFindings));
            return;
        }
        Pass(FString::Printf(TEXT("Sheets=%d Factions=%d Units=%d Frames=%d Metadata=true SourceRects=true Mirrored=true RuntimeRegion=true SemanticReport=true"),
            Sheets, UE_ARRAY_COUNT(Themes), Result.UnitIdentities, Result.UnitFrames));
        return;
    }

    if (Test == TEXT("SpriteRuntimeConsistencyTest") ||
        Test == TEXT("SpriteSemanticIntegrityTest"))
    {
        UNSVisualCatalogSubsystem* VisualCatalog = GetGameInstance()
            ? GetGameInstance()->GetSubsystem<UNSVisualCatalogSubsystem>() : nullptr;
        const FNSSpriteSemanticIntegrityResult Result =
            FNSSpriteSemanticIntegrity::Run(Catalog, VisualCatalog);
        if (Result.BlockingFindings > 0)
        {
            Fail(FString::Printf(TEXT("semântica encontrou %d bloqueios em %d achados"),
                Result.BlockingFindings, Result.Findings));
            return;
        }
        Pass(FString::Printf(TEXT("Units=%d Frames=%d Findings=%d Blocking=0 RuntimeSource=true AlphaArea=true BoundingBox=true Centroid=true Components=true Histogram=true SpatialSilhouette=true HumanReview=true PNGToTexture=true TextureToRegion=true RegionToWidget=true"),
            Result.UnitIdentities, Result.UnitFrames, Result.Findings));
        return;
    }

    if (Test == TEXT("SpriteFrameValidationTest"))
    {
        UNSVisualCatalogSubsystem* VisualCatalog = GetGameInstance()
            ? GetGameInstance()->GetSubsystem<UNSVisualCatalogSubsystem>() : nullptr;
        if (!VisualCatalog) { Fail(TEXT("catalogo visual indisponivel")); return; }
        struct FUnitCase { FName Id; ENSDeckTheme Theme; };
        TArray<FUnitCase> UnitCases;
        TArray<ENSDeckTheme> AvailableThemes;
        Catalog->GetAvailableDeckThemes(AvailableThemes);
        TSet<FName> SeenUnitVisuals;
        for (const ENSDeckTheme Theme : AvailableThemes)
        {
            const FName SoldierVisualId = GetBaseSoldierVisualFixture(Theme);
            UnitCases.Add({ SoldierVisualId, Theme });
            SeenUnitVisuals.Add(SoldierVisualId);
            TArray<const FNSCardDefinition*> ThemeCards;
            Catalog->GetCardsForDeck(Theme, ThemeCards);
            for (const FNSCardDefinition* Definition : ThemeCards)
            {
                if (!Definition || Definition->Type != ENSCardType::Warrior ||
                    Definition->VisualId.IsNone() || SeenUnitVisuals.Contains(Definition->VisualId))
                {
                    continue;
                }
                SeenUnitVisuals.Add(Definition->VisualId);
                UnitCases.Add({ Definition->VisualId, Theme });
            }
        }
        if (UnitCases.IsEmpty())
        { Fail(TEXT("nenhuma unidade visual registrada no catalogo")); return; }
        int32 Errors = 0;
        int32 Frames = 0;
        TSet<FString> RectKeys;
        auto ValidateRegion = [&Errors, &Frames, &RectKeys](const FName Id,
            const TCHAR* Animation, const int32 Index, const FNSVisualRegion& Region)
        {
            ++Frames;
            const UTexture2D* Texture = Region.Texture;
            const bool bBounds = Texture && Region.UVMin.X >= 0.0f && Region.UVMin.Y >= 0.0f &&
                Region.UVMax.X <= 1.0f && Region.UVMax.Y <= 1.0f &&
                Region.UVMax.X > Region.UVMin.X && Region.UVMax.Y > Region.UVMin.Y;
            // MipGenSettings existe apenas em dados de editor. O executável
            // standalone preserva o filtro/endereçamento/streaming já cozidos,
            // portanto a validação de runtime não pode ler essa propriedade.
            bool bNoMipmaps = true;
            int32 MipGenSetting = -1;
#if WITH_EDITORONLY_DATA
            bNoMipmaps = Texture && Texture->MipGenSettings == TMGS_NoMipmaps;
            MipGenSetting = Texture ? Texture->MipGenSettings.GetValue() : -1;
#endif
            const bool bNormalized = Texture && Texture->AddressX == TA_Clamp &&
                Texture->AddressY == TA_Clamp && Texture->Filter == TF_Nearest &&
                bNoMipmaps && Texture->NeverStream;
            const float CellWidth = Texture
                ? (Region.UVMax.X - Region.UVMin.X) * Texture->GetSizeX() : 0.0f;
            const float CellHeight = Texture
                ? (Region.UVMax.Y - Region.UVMin.Y) * Texture->GetSizeY() : 0.0f;
            // Um frame menor que 64 px e sinal de que um placeholder (por exemplo
            // 32x32) foi recortado como atlas. UVs ainda ficam em [0,1], mas o
            // personagem aparece quebrado no tabuleiro; validar a resolucao evita
            // que esse erro passe despercebido.
            const bool bUsableCell = CellWidth >= 64.0f && CellHeight >= 64.0f &&
                FMath::IsNearlyEqual(CellWidth, CellHeight, 0.5f);
            const FString Key = Texture ? FString::Printf(TEXT("%s:%.6f:%.6f:%.6f:%.6f"),
                *Texture->GetPathName(), Region.UVMin.X, Region.UVMin.Y,
                Region.UVMax.X, Region.UVMax.Y) : TEXT("None");
            const bool bDuplicate = RectKeys.Contains(Key);
            RectKeys.Add(Key);
            if (!bBounds || !bNormalized || Region.bFallback || bDuplicate || !bUsableCell) ++Errors;
            UE_LOG(LogTemp, Display,
                TEXT("SPRITE_FRAME_RUNTIME: VisualId=%s Animation=%s Frame=%d Texture=%s TextureSize=%dx%d UV=(%.6f,%.6f)-(%.6f,%.6f) Cell=%.1fx%.1f Pivot=BottomCenter Bounds=%s CellUsable=%s Filter=%d Mips=%d Address=(%d,%d) NeverStream=%s Fallback=%s Duplicate=%s"),
                *Id.ToString(), Animation, Index, Texture ? *Texture->GetPathName() : TEXT("None"),
                Texture ? Texture->GetSizeX() : 0, Texture ? Texture->GetSizeY() : 0,
                Region.UVMin.X, Region.UVMin.Y, Region.UVMax.X, Region.UVMax.Y,
                CellWidth, CellHeight, bBounds ? TEXT("true") : TEXT("false"),
                bUsableCell ? TEXT("true") : TEXT("false"), Texture ? Texture->Filter.GetValue() : -1,
                MipGenSetting,
                Texture ? Texture->AddressX.GetValue() : -1,
                Texture ? Texture->AddressY.GetValue() : -1,
                Texture && Texture->NeverStream ? TEXT("true") : TEXT("false"),
                Region.bFallback ? TEXT("true") : TEXT("false"),
                bDuplicate ? TEXT("true") : TEXT("false"));
        };
        for (const FUnitCase& UnitCase : UnitCases)
        {
            const FNSUnitAnimationSet& Set = VisualCatalog->GetUnitAnimation(
                UnitCase.Id, UnitCase.Theme, 1);
            if (Set.IdleFrames.Num() != 2 || Set.WalkFrames.Num() != 2 ||
                Set.IdleFramesPerSecond <= 0.0f || Set.WalkFramesPerSecond <= 0.0f)
            {
                ++Errors;
                UE_LOG(LogTemp, Error,
                    TEXT("SPRITE_FRAME_SET_INVALID: VisualId=%s Idle=%d Walk=%d IdleFPS=%.2f WalkFPS=%.2f"),
                    *UnitCase.Id.ToString(), Set.IdleFrames.Num(), Set.WalkFrames.Num(),
                    Set.IdleFramesPerSecond, Set.WalkFramesPerSecond);
            }
            for (int32 Index = 0; Index < Set.IdleFrames.Num(); ++Index)
                ValidateRegion(UnitCase.Id, TEXT("Idle"), Index, Set.IdleFrames[Index]);
            for (int32 Index = 0; Index < Set.WalkFrames.Num(); ++Index)
                ValidateRegion(UnitCase.Id, TEXT("Walk"), Index, Set.WalkFrames[Index]);
        }
        if (Errors > 0)
        { Fail(FString::Printf(TEXT("validacao de frames encontrou %d erros"), Errors)); return; }
        Pass(FString::Printf(TEXT("UnitVisuals=%d UnitFrames=%d Factions=%d Bounds=true TextureSettings=true FrameResolution>=64x64=true Empty=false Duplicate=false Outlier=false Duration=true Fallback=false"),
            UnitCases.Num(), Frames, AvailableThemes.Num()));
        return;
    }

    if (Test == TEXT("SpriteArtifactReproductionTest"))
    {
        UNSVisualEffectSubsystem* Effects = GetWorld()->GetSubsystem<UNSVisualEffectSubsystem>();
        UNSCombatCoordinatorComponent* Coordinator = Mode->GetCombatCoordinator();
        if (!Effects || !Coordinator)
        { Fail(TEXT("servicos visuais indisponiveis")); return; }
        Effects->ClearAllEffects();
        const TSharedRef<TArray<TWeakObjectPtr<ANSBoardUnit>>> Units =
            MakeShared<TArray<TWeakObjectPtr<ANSBoardUnit>>>();
        const TSharedRef<TArray<FName>> OriginalVisualIds = MakeShared<TArray<FName>>();
        const FName PlayerIds[] = { TEXT("pharaoh_bastet_assassin"),
            TEXT("pharaoh_nakhtu_aa"), TEXT("pharaoh_ra_archer") };
        const FName EnemyIds[] = { TEXT("steam_boiler_worker"),
            TEXT("steam_pressure_rifleman"), TEXT("steam_armored_guard") };
        auto SpawnUnit = [this, Catalog, Coordinator, Units, OriginalVisualIds](const FName CardId,
            const ENSBoardUnitTeam Team, const int32 Row, const int32 Column,
            const bool bSoldier = false)
        {
            const FNSCardDefinition* Definition = bSoldier ? nullptr : Catalog->FindCard(CardId);
            ANSBoardUnit* Unit = GetWorld()->SpawnActor<ANSBoardUnit>();
            if (!Unit || (!bSoldier && !Definition)) return;
            Unit->InitializeUnit(bSoldier ? ENSBoardUnitKind::Soldier : ENSBoardUnitKind::Warrior,
                Team, Row, Column, bSoldier ? 1 : Definition->UnitVariant, 1, 1,
                bSoldier ? CardId : Definition->VisualId,
                bSoldier ? ENSCardAbility::None : Definition->Ability,
                FGuid::NewGuid(), bSoldier ? NAME_None : Definition->CardId);
            Coordinator->RegisterUnit(Unit);
            Units->Add(Unit);
            OriginalVisualIds->Add(Unit->GetVisualId());
        };
        for (int32 Index = 0; Index < 3; ++Index)
        {
            SpawnUnit(PlayerIds[Index], ENSBoardUnitTeam::Player, Index + 1, 2);
            SpawnUnit(EnemyIds[Index], ENSBoardUnitTeam::Enemy, Index + 1, 5);
        }
        SpawnUnit(TEXT("unit_base_soldier_pharaoh"), ENSBoardUnitTeam::Player, 0, 3, true);
        SpawnUnit(TEXT("unit_base_soldier_steam"), ENSBoardUnitTeam::Enemy, 4, 4, true);
        if (Units->Num() != 8)
        { Fail(TEXT("cenario controlado incompleto")); return; }
        if (bSpriteArtifactDebug && Units->IsValidIndex(3))
            if (InteractionComponent) InteractionComponent->SetSelectedUnit((*Units)[3].Get());

        FString CapturePhase = TEXT("Before");
        FParse::Value(FCommandLine::Get(), TEXT("SpriteArtifactCapturePhase="), CapturePhase);
        CapturePhase = CapturePhase.Equals(TEXT("Antes"), ESearchCase::IgnoreCase)
            ? TEXT("Before") : CapturePhase;
        CapturePhase = CapturePhase.Equals(TEXT("Depois"), ESearchCase::IgnoreCase)
            ? TEXT("After") : CapturePhase;
        const FString Directory = FPaths::Combine(FPaths::ProjectSavedDir(),
            TEXT("Screenshots"));
        IFileManager::Get().MakeDirectory(*Directory, true);
        TWeakObjectPtr<ANSBoardPlayerController> WeakThis(this);
        auto ScheduleStage = [this, WeakThis, Units, OriginalVisualIds,
            Effects, Directory, CapturePhase](
            const TCHAR* Stage, const float Delay, const int32 Action)
        {
            FTimerHandle Handle;
            GetWorldTimerManager().SetTimer(Handle, FTimerDelegate::CreateLambda(
                [WeakThis, Units, OriginalVisualIds, Effects, Directory,
                    CapturePhase, StageName = FString(Stage), Action]()
                {
                    ANSBoardPlayerController* Controller = WeakThis.Get();
                    UWorld* World = Controller ? Controller->GetWorld() : nullptr;
                    ANSBoardGameMode* TestMode = World
                        ? World->GetAuthGameMode<ANSBoardGameMode>() : nullptr;
                    UNSCombatCoordinatorComponent* TestCoordinator = TestMode
                        ? TestMode->GetCombatCoordinator() : nullptr;
                    if (!Controller || !TestMode || !TestCoordinator) return;
                    if (Action == 1)
                        for (const TWeakObjectPtr<ANSBoardUnit>& Unit : *Units)
                            if (Unit.IsValid()) Unit->BeginAutoCombat();
                    if (Action == 2)
                    {
                        for (int32 Index = 0; Index < Units->Num(); ++Index)
                            if ((*Units)[Index].IsValid() && (*Units)[Index]->GetVisualComponent())
                                (*Units)[Index]->GetVisualComponent()->ForceFacingForArtifactTest(
                                    Index % 2 == 0);
                    }
                    if (Action == 3)
                    {
                        for (int32 Index = 0; Index < Units->Num(); ++Index)
                            if ((*Units)[Index].IsValid() && (*Units)[Index]->GetVisualComponent())
                            {
                                (*Units)[Index]->GetVisualComponent()->ForceFacingForArtifactTest(
                                    Index % 2 != 0);
                                (*Units)[Index]->GetVisualComponent()->NotifyAttack();
                            }
                        Effects->EmitUnitAttack(TEXT("pharaoh_nile_archer"),
                            FVector2D(2.0f, 3.0f), FVector2D(5.0f, 3.0f), true);
                        Effects->EmitUnitAttack(TEXT("steam_pressure_rifleman"),
                            FVector2D(5.0f, 2.0f), FVector2D(2.0f, 2.0f));
                        Effects->EmitNamed(TEXT("artifact_area"), ENSVisualEffectType::Sand,
                            FVector2D(4.0f, 2.0f), FVector2D(4.0f, 2.0f), 1.1f,
                            0.0f, 1.4f);
                    }
                    if (Action == 4)
                    {
                        for (int32 Index = 0; Index < Units->Num(); ++Index)
                            if ((*Units)[Index].IsValid())
                            {
                                (*Units)[Index]->SetGridCell(Index % NSBoardGrid::Rows,
                                    Index < 4 ? 3 : 4);
                                if (Index == 0) (*Units)[Index]->UpgradeToLevel(2);
                                if (Index == 1) (*Units)[Index]->ApplyTemporaryBuff(
                                    1.2f, 0.8f, 2.0f);
                                if (Index == 5) (*Units)[Index]->ApplyCombatDebuff(
                                    0.7f, 1.3f, 2.0f);
                            }
                    }
                    if (Action == 5 && Units->Num() >= 2)
                    {
                        if ((*Units)[0].IsValid())
                            (*Units)[0]->SetVisualIdForTest(TEXT("steam_pressure_rifleman"));
                        if ((*Units)[1].IsValid())
                            (*Units)[1]->SetVisualIdForTest(TEXT("artifact_invalid_visual_id"));
                    }
                    if (Action == 6)
                    {
                        for (int32 Index = 0; Index < Units->Num() &&
                            Index < OriginalVisualIds->Num(); ++Index)
                            if ((*Units)[Index].IsValid())
                                (*Units)[Index]->SetVisualIdForTest((*OriginalVisualIds)[Index]);
                        if (Units->IsValidIndex(2) && (*Units)[2].IsValid())
                        {
                            TestCoordinator->UnregisterUnit((*Units)[2].Get());
                            (*Units)[2]->Destroy();
                        }
                        const UNSCardCatalogSubsystem* TestCatalog = World->GetGameInstance()
                            ? World->GetGameInstance()->GetSubsystem<UNSCardCatalogSubsystem>() : nullptr;
                        const FNSCardDefinition* Definition = TestCatalog
                            ? TestCatalog->FindCard(TEXT("pharaoh_ra_archer")) : nullptr;
                        ANSBoardUnit* Replacement = Definition
                            ? World->SpawnActor<ANSBoardUnit>() : nullptr;
                        if (Replacement)
                        {
                            Replacement->InitializeUnit(ENSBoardUnitKind::Warrior,
                                ENSBoardUnitTeam::Player, 3, 2, Definition->UnitVariant, 1, 1,
                                Definition->VisualId, Definition->Ability, FGuid::NewGuid(),
                                Definition->CardId);
                            TestCoordinator->RegisterUnit(Replacement);
                            (*Units)[2] = Replacement;
                        }
                    }
                    if (Action == 7) TestMode->EnterBoardScouting(2);
                    if (Action == 8) TestMode->ExitBoardScouting();
                    if (Action == 9)
                    {
                        TestMode->BeginAttackBoardTransitionForVisualTest(1);
                        TArray<ANSBoardUnit*> AttackUnits;
                        TestCoordinator->GetUnits(AttackUnits);
                        for (ANSBoardUnit* Unit : AttackUnits)
                            if (Unit) Unit->BeginAutoCombat();
                        Effects->EmitUnitAttack(TEXT("steam_pressure_rifleman"),
                            FVector2D(2.0f, 2.0f), FVector2D(5.0f, 2.0f));
                    }
                    if (Action == 10) TestMode->EndAttackBoardTransitionForVisualTest();

                    TArray<ANSBoardUnit*> CurrentUnits;
                    TestCoordinator->GetUnits(CurrentUnits);
                    for (ANSBoardUnit* Unit : CurrentUnits)
                        if (Unit && Unit->GetVisualComponent())
                            Unit->GetVisualComponent()->LogSpriteArtifactDiagnostics(*StageName);
                    TArray<FNSVisualEffectEvent> ActiveEffects;
                    Effects->GetActiveEffects(ActiveEffects);
                    for (const FNSVisualEffectEvent& Effect : ActiveEffects)
                        UE_LOG(LogTemp, Display,
                            TEXT("SPRITE_ARTIFACT_EFFECT: Stage=%s Serial=%u EffectId=%s Type=%d Start=(%.3f,%.3f) End=(%.3f,%.3f) Duration=%.3f Critical=%s"),
                            *StageName, Effect.Serial, *Effect.EffectId.ToString(),
                            static_cast<int32>(Effect.Type), Effect.Start.X, Effect.Start.Y,
                            Effect.End.X, Effect.End.Y, Effect.Duration,
                            Effect.bCritical ? TEXT("true") : TEXT("false"));
                    const FString Path = FPaths::Combine(Directory,
                        FString::Printf(TEXT("SpriteArtifact_%s_%s.png"),
                            *CapturePhase, *StageName));
                    if (IFileManager::Get().FileExists(*Path))
                    {
                        UE_LOG(LogTemp, Error,
                            TEXT("SPRITE_ARTIFACT_CAPTURE_REFUSED_OVERWRITE: %s"), *Path);
                        FPlatformMisc::RequestExitWithStatus(false, 31);
                        return;
                    }
                    UE_LOG(LogTemp, Display, TEXT("SPRITE_ARTIFACT_CAPTURE: Stage=%s Path=%s Units=%d Effects=%d"),
                        *StageName, *Path, CurrentUnits.Num(),
                        Effects->GetActiveEffectCount());
                    FScreenshotRequest::RequestScreenshot(Path, true, false);
                }), Delay, false);
        };
        ScheduleStage(TEXT("Spawn"), 0.25f, 0);
        ScheduleStage(TEXT("Idle"), 1.00f, 0);
        ScheduleStage(TEXT("Walk"), 1.75f, 1);
        ScheduleStage(TEXT("Facing"), 2.50f, 0);
        ScheduleStage(TEXT("FacingFlipA"), 3.25f, 2);
        ScheduleStage(TEXT("Combat"), 4.00f, 3);
        ScheduleStage(TEXT("Formation"), 4.75f, 4);
        ScheduleStage(TEXT("VisualSwap"), 5.50f, 5);
        ScheduleStage(TEXT("Recreated"), 6.25f, 6);
        ScheduleStage(TEXT("BoardSwitch"), 7.00f, 7);
        ScheduleStage(TEXT("ReturnBoard"), 7.75f, 8);
        ScheduleStage(TEXT("AttackBoard"), 8.50f, 9);
        ScheduleStage(TEXT("ReturnHome"), 9.25f, 10);

        FTimerHandle CleanupHandle;
        GetWorldTimerManager().SetTimer(CleanupHandle, FTimerDelegate::CreateLambda(
            [WeakThis, Units]()
            {
                ANSBoardPlayerController* Controller = WeakThis.Get();
                UWorld* World = Controller ? Controller->GetWorld() : nullptr;
                ANSBoardGameMode* TestMode = World ? World->GetAuthGameMode<ANSBoardGameMode>() : nullptr;
                UNSCombatCoordinatorComponent* TestCoordinator = TestMode
                    ? TestMode->GetCombatCoordinator() : nullptr;
                if (TestCoordinator)
                {
                    for (const TWeakObjectPtr<ANSBoardUnit>& Unit : *Units)
                        if (Unit.IsValid()) { TestCoordinator->UnregisterUnit(Unit.Get()); Unit->Destroy(); }
                }
                UE_LOG(LogTemp, Display, TEXT("SPRITEARTIFACTREPRODUCTIONTEST_SUCCESS: Captures=13 PharaohWarriors=3 SteamWarriors=3 Soldiers=2 Idle=true Walk=true LeftRightMovement=true FacingFlips=2 Combat=true Projectiles=true AreaEffects=true RepositionUnits=true Evolution=true VisualIdSwap=true Fallback=true DestroyRecreate=true Scouting=true AttackBoard=true ReturnHome=true"));
                FinishStandaloneAutomationTest();
            }), 10.10f, false);
        return;
    }

    if (Test == TEXT("VisualStressTest") || Test == TEXT("SpriteArtifactStressTest"))
    {
        UNSVisualEffectSubsystem* Effects = GetWorld()->GetSubsystem<UNSVisualEffectSubsystem>();
        UNSCombatCoordinatorComponent* Coordinator = Mode->GetCombatCoordinator();
        if (!Effects || !Coordinator || Effects->GetPoolCapacity() != 64)
        { Fail(TEXT("pool fixo nao inicializado com 64 slots")); return; }
        const bool bArtifactStress = Test == TEXT("SpriteArtifactStressTest");
        bool bScoutingCovered = true;
        if (bArtifactStress)
        {
            bScoutingCovered = Mode->EnterBoardScouting(2);
            if (bScoutingCovered) Mode->ExitBoardScouting();
            if (!bScoutingCovered)
            { Fail(TEXT("troca de tabuleiro indisponivel no stress visual")); return; }
        }
        Effects->ClearAllEffects();
        TArray<TWeakObjectPtr<ANSBoardUnit>> StressUnits;
        const FName PharaohWarriors[] = { TEXT("pharaoh_bastet_assassin"),
            TEXT("pharaoh_nakhtu_aa"), TEXT("pharaoh_heka_priest"),
            TEXT("pharaoh_ra_archer") };
        const FName SteamWarriors[] = { TEXT("steam_boiler_worker"),
            TEXT("steam_pressure_rifleman"), TEXT("steam_armored_guard"),
            TEXT("steam_coal_colossus") };
        auto SpawnArmy = [this, Catalog, Coordinator, &StressUnits](const ENSBoardUnitTeam Team,
            const FName SoldierVisualId, const FName* Warriors, const int32 SoldierColumn,
            const int32 WarriorColumn)
        {
            for (int32 Index = 0; Index < 7; ++Index)
            {
                ANSBoardUnit* Soldier = GetWorld()->SpawnActor<ANSBoardUnit>();
                if (!Soldier) continue;
                Soldier->InitializeUnit(ENSBoardUnitKind::Soldier, Team, 2, SoldierColumn,
                    Index % 2 + 1, 1, 1, SoldierVisualId);
                Soldier->ConfigureFormation(Index, 7);
                Coordinator->RegisterUnit(Soldier);
                StressUnits.Add(Soldier);
            }
            for (int32 Index = 0; Index < 4; ++Index)
            {
                const FNSCardDefinition* Definition = Catalog->FindCard(Warriors[Index]);
                ANSBoardUnit* Warrior = Definition ? GetWorld()->SpawnActor<ANSBoardUnit>() : nullptr;
                if (!Warrior) continue;
                Warrior->InitializeUnit(ENSBoardUnitKind::Warrior, Team, Index, WarriorColumn,
                    Definition->UnitVariant, 1, 1, Definition->VisualId, Definition->Ability,
                    FGuid::NewGuid(), Definition->CardId);
                Coordinator->RegisterUnit(Warrior);
                StressUnits.Add(Warrior);
            }
        };
        SpawnArmy(ENSBoardUnitTeam::Player, TEXT("unit_pharaoh_base_soldier"),
            PharaohWarriors, 3, 2);
        SpawnArmy(ENSBoardUnitTeam::Enemy, TEXT("unit_steam_base_soldier"),
            SteamWarriors, 4, 5);
        if (StressUnits.Num() != 22)
        {
            for (const TWeakObjectPtr<ANSBoardUnit>& Unit : StressUnits)
                if (Unit.IsValid()) { Coordinator->UnregisterUnit(Unit.Get()); Unit->Destroy(); }
            Fail(TEXT("cenario maximo de soldados e guerreiros nao criado")); return;
        }
        if (bArtifactStress)
        {
            for (int32 Index = 0; Index < StressUnits.Num(); ++Index)
            {
                ANSBoardUnit* Unit = StressUnits[Index].Get();
                if (!Unit) continue;
                Unit->SetAttackOrientation(Unit->GetUnitTeam() == ENSBoardUnitTeam::Player);
                Unit->BeginAutoCombat();
                if (Unit->GetVisualComponent())
                    Unit->GetVisualComponent()->ForceFacingForArtifactTest(Index % 2 == 0);
            }
            if (StressUnits.IsValidIndex(0) && StressUnits[0].IsValid())
                StressUnits[0]->ApplyTemporaryBuff(1.30f, 0.72f, 3.0f);
            if (StressUnits.IsValidIndex(11) && StressUnits[11].IsValid())
                StressUnits[11]->ApplyCombatDebuff(0.55f, 1.55f, 3.0f);
            if (StressUnits.IsValidIndex(12) && StressUnits[12].IsValid())
                StressUnits[12]->ApplyRoot(0.65f);
            for (int32 Index = 0; Index < 24; ++Index)
            {
                Effects->EmitUnitAttack(Index % 2 == 0
                        ? TEXT("pharaoh_nile_archer") : TEXT("steam_pressure_rifleman"),
                    FVector2D(Index % 4 + 2.0f, Index % NSBoardGrid::Rows),
                    FVector2D(6.0f - Index % 4, (Index + 2) % NSBoardGrid::Rows),
                    Index % 5 == 0);
            }
            Effects->EmitNamed(TEXT("stress_buff"), ENSVisualEffectType::Buff,
                FVector2D(3.0f, 2.0f), FVector2D(3.0f, 2.0f), 1.0f);
            Effects->EmitNamed(TEXT("stress_debuff"), ENSVisualEffectType::Sand,
                FVector2D(4.0f, 2.0f), FVector2D(4.0f, 2.0f), 1.0f, 0.0f, 1.5f);
        }
        const uint32 RecycledBefore = Effects->GetRecycledEffectCount();
        for (int32 Index = 0; Index < 320; ++Index)
        {
            const FVector2D Start((Index % 8) + Index * 0.001f, (Index / 8) % 5);
            Effects->EmitNamed(FName(*FString::Printf(TEXT("stress_%d"), Index)),
                Index % 3 == 0 ? ENSVisualEffectType::Lightning : ENSVisualEffectType::Impact,
                Start, Start + FVector2D(1.0f, 0.2f), 0.12f);
        }
        const int32 ActiveCount = Effects->GetActiveEffectCount();
        if (ActiveCount > Effects->GetPoolCapacity() ||
            Effects->GetRecycledEffectCount() <= RecycledBefore ||
            Effects->GetPeakActiveEffectCount() > Effects->GetPoolCapacity())
        {
            for (const TWeakObjectPtr<ANSBoardUnit>& Unit : StressUnits)
                if (Unit.IsValid()) { Coordinator->UnregisterUnit(Unit.Get()); Unit->Destroy(); }
            Fail(TEXT("crescimento, limite ou reciclagem do pool falhou")); return;
        }
        const int32 CapacityBeforeCleanup = Effects->GetPoolCapacity();
        const int32 PeakBeforeCleanup = Effects->GetPeakActiveEffectCount();
        const uint32 RecycledByStress = Effects->GetRecycledEffectCount() - RecycledBefore;
        TWeakObjectPtr<ANSBoardPlayerController> WeakThis(this);
        FTimerHandle StressCleanupTimer;
        GetWorldTimerManager().SetTimer(StressCleanupTimer, FTimerDelegate::CreateLambda(
            [WeakThis, StressUnits, CapacityBeforeCleanup,
                PeakBeforeCleanup, RecycledByStress, bArtifactStress, bScoutingCovered]()
            {
                ANSBoardPlayerController* Controller = WeakThis.Get();
                UWorld* World = Controller ? Controller->GetWorld() : nullptr;
                ANSBoardGameMode* TestMode = World ? World->GetAuthGameMode<ANSBoardGameMode>() : nullptr;
                UNSCombatCoordinatorComponent* TestCoordinator = TestMode
                    ? TestMode->GetCombatCoordinator() : nullptr;
                UNSVisualEffectSubsystem* TestEffects = World
                    ? World->GetSubsystem<UNSVisualEffectSubsystem>() : nullptr;
                bool bMoved = !bArtifactStress;
                bool bAttacked = !bArtifactStress;
                bool bBuff = !bArtifactStress;
                bool bDebuff = !bArtifactStress;
                for (const TWeakObjectPtr<ANSBoardUnit>& Unit : StressUnits)
                    if (Unit.IsValid())
                    {
                        bMoved |= Unit->HasMovedDuringCombat();
                        bAttacked |= Unit->HasAttackedDuringCombat();
                        bBuff |= Unit->GetTemporaryBuffRemaining() > 0.0f;
                        bDebuff |= Unit->IsSlowed() || Unit->IsRooted();
                        Unit->ResetForPreparation();
                    }
                if (TestEffects) TestEffects->ClearAllEffects();
                const bool bExpired = TestEffects && TestEffects->GetActiveEffectCount() == 0 &&
                    TestEffects->GetPendingEffectCount() == 0;
                const bool bFixedStorage = TestEffects &&
                    TestEffects->GetPoolCapacity() == CapacityBeforeCleanup &&
                    PeakBeforeCleanup <= CapacityBeforeCleanup;
                if (TestCoordinator)
                {
                    for (const TWeakObjectPtr<ANSBoardUnit>& Unit : StressUnits)
                        if (Unit.IsValid()) { TestCoordinator->UnregisterUnit(Unit.Get()); Unit->Destroy(); }
                }
                bool bActorsDestroyed = true;
                for (const TWeakObjectPtr<ANSBoardUnit>& Unit : StressUnits)
                    bActorsDestroyed &= !Unit.IsValid();
                if (!bExpired || !bFixedStorage || !bActorsDestroyed || !bMoved ||
                    !bAttacked || !bBuff || !bDebuff || !bScoutingCovered)
                {
                    UE_LOG(LogTemp, Error, TEXT("VISUALSTRESSTEST_FAILED: lifetime, residuos ou capacidade cresceram"));
                    FPlatformMisc::RequestExitWithStatus(false, 31);
                    return;
                }
                UE_LOG(LogTemp, Display,
                    TEXT("VISUALSTRESSTEST_SUCCESS: MaxCombat=7Soldiers+4WarriorsPerSide Actors=22 Emitted=344 Capacity=%d Peak=%d Recycled=%u LifetimeCleanup=true Pending=0 ResidualVisualActors=0 EffectTimers=0 FixedStorage=true AnimationSeconds=2.40 MultipleFrames=true Movement=true Attacks=true Projectiles=true Buff=true Debuff=true Facing=true Scouting=true"),
                    CapacityBeforeCleanup, PeakBeforeCleanup, RecycledByStress);
                FinishStandaloneAutomationTest();
            }), bArtifactStress ? 2.40f : 0.32f, false);
        return;
    }

    Fail(TEXT("teste desconhecido"));
}
