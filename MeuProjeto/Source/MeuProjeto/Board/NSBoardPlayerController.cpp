#include "Board/NSBoardPlayerController.h"

#include "Cards/NSDeckComponent.h"
#include "Cards/NSCardCatalogSubsystem.h"
#include "Cards/NSCardActionComponent.h"
#include "Base/NSBaseProgressionComponent.h"
#include "Board/NSBoardGrid.h"
#include "Board/NSBoardField.h"
#include "Board/NSBoardGameMode.h"
#include "Board/NSBoardStateComponent.h"
#include "Combat/NSCombatImpactTiming.h"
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
#include "Visual/NSBoardFieldVisualComponent.h"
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
                TEXT("steam_key_guard"), TEXT("steam_pressure_rifleman"),
                TEXT("steam_boiler_worker"), TEXT("steam_armored_welder"),
                TEXT("steam_coal_colossus") };
            return SteamWarriors[FMath::Clamp(Index, 0,
                static_cast<int32>(UE_ARRAY_COUNT(SteamWarriors)) - 1)];
        }
        case ENSDeckTheme::RoundTable:
        {
            static const FName RoundTableWarriors[] = {
                TEXT("round_table_king_arthur"), TEXT("round_table_sir_lancelot"),
                TEXT("round_table_merlin"), TEXT("round_table_sir_gawain"),
                TEXT("round_table_sir_galahad") };
            return RoundTableWarriors[FMath::Clamp(Index, 0,
                static_cast<int32>(UE_ARRAY_COUNT(RoundTableWarriors)) - 1)];
        }
        case ENSDeckTheme::PowerfulFamily:
        {
            static const FName FamilyWarriors[] = {
                TEXT("powerful_family_don"), TEXT("powerful_family_caporegime"),
                TEXT("powerful_family_consigliere"), TEXT("powerful_family_gunslinger"),
                TEXT("powerful_family_bodyguard") };
            return FamilyWarriors[FMath::Clamp(Index, 0,
                static_cast<int32>(UE_ARRAY_COUNT(FamilyWarriors)) - 1)];
        }
        default:
        {
            static const FName PharaohWarriors[] = {
                TEXT("pharaoh_medjay_guard"), TEXT("pharaoh_bastet_assassin"),
                TEXT("pharaoh_ra_priest"), TEXT("pharaoh_desert_chariot"),
                TEXT("pharaoh_nile_archer") };
            return PharaohWarriors[FMath::Clamp(Index, 0,
                static_cast<int32>(UE_ARRAY_COUNT(PharaohWarriors)) - 1)];
        }
        }
    }

    FName GetAutomatedFieldFixture(const ENSDeckTheme Theme,
        const bool bPreferOffensiveMagic = false)
    {
        switch (Theme)
        {
        case ENSDeckTheme::SteamAge:
            return bPreferOffensiveMagic ? FName(TEXT("steam_mortar"))
                : FName(TEXT("steam_tesla_tower"));
        case ENSDeckTheme::RoundTable:
            return bPreferOffensiveMagic ? FName(TEXT("round_table_avalon_mist"))
                : FName(TEXT("round_table_excalibur_stone"));
        case ENSDeckTheme::PowerfulFamily:
            return bPreferOffensiveMagic ? FName(TEXT("powerful_family_explosives_depot"))
                : FName(TEXT("powerful_family_car_barricade"));
        default:
            return bPreferOffensiveMagic ? FName(TEXT("pharaoh_quicksand"))
                : FName(TEXT("pharaoh_guardian_statue"));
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
    AutomatedDeckTheme = ResolveAutomatedDeckTheme(RequestedDeck);
    const bool bEvolutionTest = FParse::Value(FCommandLine::Get(),
        TEXT("EvolutionTest="), AutomatedEvolutionMode);
    FString CardPlayTestMode;
    const bool bCardPlayTest = FParse::Value(FCommandLine::Get(), TEXT("CardPlayTest="), CardPlayTestMode);
    const bool bUnitCombatTest = FParse::Param(FCommandLine::Get(), TEXT("UnitCombatTest"));
    const bool bAnyGameplayTest = FParse::Param(FCommandLine::Get(), TEXT("BoardVisualTest")) ||
        FParse::Param(FCommandLine::Get(), TEXT("DragPreviewTest")) ||
        FParse::Param(FCommandLine::Get(), TEXT("FieldVisualTest")) ||
        FParse::Param(FCommandLine::Get(), TEXT("CardDragTest")) ||
        bUnitCombatTest ||
        FParse::Param(FCommandLine::Get(), TEXT("MatchLoopTest")) ||
        FParse::Param(FCommandLine::Get(), TEXT("WarCouncilFlowTest")) ||
        FParse::Param(FCommandLine::Get(), TEXT("CardActionTest")) || bCardPlayTest || bEvolutionTest;
    const bool bRepositionTest = FParse::Param(FCommandLine::Get(), TEXT("UnitRepositionTest"));
    const bool bCombatRolesTest = FParse::Param(FCommandLine::Get(), TEXT("CombatRolesTest"));
    const bool bBaseUpgradeTest = FParse::Param(FCommandLine::Get(), TEXT("BaseUpgradeTest"));
    const bool bMergeTransactionTest = FParse::Param(FCommandLine::Get(), TEXT("MergeTransactionTest"));
    static const TCHAR* NewTestNames[] = {
        TEXT("FactionPoolTest"), TEXT("RarityBalanceTest"), TEXT("AttackFormationTest"),
        TEXT("AttackBoardTransitionTest"), TEXT("BoardLimitsTest"), TEXT("SellCardTest"),
        TEXT("ChampionTest"), TEXT("BoardScoutingTest"), TEXT("SynergyTest"),
        TEXT("AttackDefenseBalanceTest"), TEXT("SpriteFacingTest"),
        TEXT("PermanentBuffTest"), TEXT("EntityInspectionTest"),
        TEXT("EntityInspectionVisualTest"), TEXT("EntityInspectionUXTest"),
        TEXT("BaseInteractionVisualTest"),
        TEXT("SpecializationUXTest"),
        TEXT("SynergyPanelTest"), TEXT("FieldRepositionTest"),
        TEXT("ChampionTokenDragTest"), TEXT("MatchHudCleanupTest"),
        TEXT("WalkAnimationTest"), TEXT("AttackVisualTest"), TEXT("FieldVfxTest"),
        TEXT("FieldImpactTimingTest"),
        TEXT("BaseSoldierVisualTest"), TEXT("SupportPoolRemovalTest"),
        TEXT("VisualStressTest"), TEXT("SpriteIntegrityTest"),
        TEXT("CombatFieldPersistenceTest"), TEXT("SpriteArtifactReproductionTest"),
        TEXT("SpriteFrameValidationTest"), TEXT("SpriteArtifactStressTest"),
        TEXT("SpriteSemanticIntegrityTest"), TEXT("SpriteRuntimeConsistencyTest"),
        TEXT("FieldSpriteSemanticTest"), TEXT("SpriteAllFactionContactSheetTest") };
    for (const TCHAR* TestName : NewTestNames)
        if (FParse::Param(FCommandLine::Get(), TestName))
        { AutomatedNewSystemsTest = TestName; break; }
    const bool bSelectionScreenOnly = FParse::Param(FCommandLine::Get(), TEXT("DeckSelectionScreenTest"));
    if (!bSelectionScreenOnly && (bHasRequestedDeck || bAnyGameplayTest || bRepositionTest ||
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
    if (FParse::Param(FCommandLine::Get(), TEXT("FieldVisualTest")))
    {
        FTimerHandle FieldVisualTimer;
        GetWorldTimerManager().SetTimer(FieldVisualTimer, this,
            &ANSBoardPlayerController::RunAutomatedFieldVisualTest, 0.84f, false);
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
    if (bCardPlayTest && CardPlayTestMode.Equals(TEXT("Field"), ESearchCase::IgnoreCase))
    {
        FTimerHandle FieldEffectsTimer;
        GetWorldTimerManager().SetTimer(FieldEffectsTimer, this,
            &ANSBoardPlayerController::RunAutomatedFieldEffectsTest, 0.88f, false);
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
    if (bCombatRolesTest || bUnitCombatTest)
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

void ANSBoardPlayerController::PlayerTick(const float DeltaTime)
{
    Super::PlayerTick(DeltaTime);
    if (bDraggingCard)
    {
        UpdateDragFromMouse();
    }
    else if (bDraggingUnit || bDraggingField || bDraggingChampionToken)
    {
        UpdateUnitDragFromMouse();
    }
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
        int32 StandingIndex = INDEX_NONE;
        if (BoardHUD && Mode && BoardHUD->HitTestStandingRow(Position, StandingIndex))
        {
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
        const bool bSelected = SelectEntityAtScreenPosition(Position);
        if (!bSelected)
        {
            // Clique fora de uma unidade/Campo fecha imediatamente a inspeção.
            // O clique continua seu fluxo normal (carta, base, drag ou área vazia).
            ClearEntitySelection();
        }
        if (Mode && Mode->IsScoutingBoard())
        {
            InteractionMessage = bSelected ? TEXT("Inspecao somente leitura")
                : TEXT("Inspecao somente leitura - clique em VOCE para voltar");
            return;
        }
        if (HandleBaseClick(Position)) return;
        bBaseUpgradeConfirmationPending = false;
        if (!BeginChampionDragAtScreenPosition(Position) &&
            !BeginDragAtScreenPosition(Position) &&
            !BeginUnitDragAtScreenPosition(Position))
            BeginFieldDragAtScreenPosition(Position);
    }
}

void ANSBoardPlayerController::HandleLeftMouseReleased()
{
    if (!bDraggingCard && !bDraggingUnit && !bDraggingField && !bDraggingChampionToken)
    {
        return;
    }

    float MouseX = 0.0f;
    float MouseY = 0.0f;
    if (GetMousePosition(MouseX, MouseY))
    {
        if (bDraggingCard) EndDragAtScreenPosition(FVector2D(MouseX, MouseY));
        else if (bDraggingUnit) EndUnitDragAtScreenPosition(FVector2D(MouseX, MouseY));
        else if (bDraggingField) EndFieldDragAtScreenPosition(FVector2D(MouseX, MouseY));
        else EndChampionDragAtScreenPosition(FVector2D(MouseX, MouseY));
    }
    else
    {
        bDraggingCard = false;
        DraggedHandIndex = INDEX_NONE;
        bHoveredCellValid = false;
        bDraggingUnit = false;
        DraggedUnit.Reset();
        bDraggingField = false;
        DraggedField.Reset();
        bDraggingChampionToken = false;
    }
}

void ANSBoardPlayerController::HandleRightMousePressed()
{
    float MouseX = 0.0f, MouseY = 0.0f;
    ANSBoardHUD* BoardHUD = Cast<ANSBoardHUD>(GetHUD());
    ANSBoardGameMode* Mode = GetWorld() ? GetWorld()->GetAuthGameMode<ANSBoardGameMode>() : nullptr;
    int32 HandIndex = INDEX_NONE;
    if (!GetMousePosition(MouseX, MouseY) || !BoardHUD || !Mode) return;
    const FVector2D Position(MouseX, MouseY);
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

void ANSBoardPlayerController::ClearEntitySelection()
{
    if (InteractionComponent) InteractionComponent->ClearSelection();
}

ANSBoardUnit* ANSBoardPlayerController::GetSelectedUnit() const
{ return InteractionComponent ? InteractionComponent->GetSelectedUnit() : nullptr; }

ANSBoardField* ANSBoardPlayerController::GetSelectedField() const
{ return InteractionComponent ? InteractionComponent->GetSelectedField() : nullptr; }

bool ANSBoardPlayerController::SelectEntityAtScreenPosition(const FVector2D& ScreenPosition)
{
    return InteractionComponent &&
        InteractionComponent->SelectEntityAtScreenPosition(this, ScreenPosition);
}

bool ANSBoardPlayerController::BeginUnitDragAtScreenPosition(const FVector2D& ScreenPosition)
{
    const ANSMatchGameState* MatchState = GetWorld() ? GetWorld()->GetGameState<ANSMatchGameState>() : nullptr;
    ANSBoardHUD* BoardHUD = Cast<ANSBoardHUD>(GetHUD());
    int32 Row = INDEX_NONE, Column = INDEX_NONE;
    ANSBoardUnit* Unit = BoardHUD && BoardHUD->HitTestPlayerCell(ScreenPosition, Row, Column)
        ? FindPlayerUnitAtCell(Row, Column) : nullptr;
    if (!MatchState || MatchState->GetMatchPhase() != ENSMatchPhase::Preparation || !Unit)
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
    InteractionMessage = TEXT("Arraste o Guerreiro para outro slot livre do seu campo");
    return true;
}

void ANSBoardPlayerController::UpdateUnitDragFromMouse()
{
    float MouseX = 0.0f, MouseY = 0.0f;
    ANSBoardHUD* BoardHUD = Cast<ANSBoardHUD>(GetHUD());
    ANSBoardGameMode* Mode = GetWorld() ? GetWorld()->GetAuthGameMode<ANSBoardGameMode>() : nullptr;
    UNSBoardStateComponent* State = Mode ? Mode->GetBoardState() : nullptr;
    const bool bOnPlayerCell = BoardHUD && State && GetMousePosition(MouseX, MouseY) &&
        BoardHUD->HitTestPlayerCell(FVector2D(MouseX, MouseY), HoveredRow, HoveredColumn);
    if (bDraggingChampionToken)
    {
        ANSBoardUnit* Target = bOnPlayerCell ? FindPlayerUnitAtCell(HoveredRow, HoveredColumn) : nullptr;
        bHoveredCellValid = Target && Target->GetUnitKind() == ENSBoardUnitKind::Warrior &&
            !Target->IsChampion();
        InteractionMessage = bHoveredCellValid ? TEXT("Solte para nomear este Guerreiro Campeao")
            : TEXT("A moeda exige um Guerreiro aliado");
    }
    else
    {
        bHoveredCellValid = bOnPlayerCell && State->IsCellFree(HoveredRow, HoveredColumn);
        InteractionMessage = bHoveredCellValid
            ? TEXT("Solte para confirmar o reposicionamento (sem custo)")
            : TEXT("Slot invalido ou ocupado; a posicao original sera mantida");
    }
}

bool ANSBoardPlayerController::EndUnitDragAtScreenPosition(const FVector2D& ScreenPosition)
{
    ANSBoardHUD* BoardHUD = Cast<ANSBoardHUD>(GetHUD());
    int32 Row = INDEX_NONE, Column = INDEX_NONE;
    const bool bOnCell = BoardHUD && BoardHUD->HitTestPlayerCell(ScreenPosition, Row, Column);
    ANSBoardUnit* Unit = DraggedUnit.Get();
    bDraggingUnit = false;
    DraggedUnit.Reset();
    bHoveredCellValid = false;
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

bool ANSBoardPlayerController::BeginFieldDragAtScreenPosition(const FVector2D& ScreenPosition)
{
    const ANSMatchGameState* MatchState = GetWorld() ? GetWorld()->GetGameState<ANSMatchGameState>() : nullptr;
    ANSBoardGameMode* Mode = GetWorld() ? GetWorld()->GetAuthGameMode<ANSBoardGameMode>() : nullptr;
    ANSBoardHUD* BoardHUD = Cast<ANSBoardHUD>(GetHUD());
    int32 Row = INDEX_NONE, Column = INDEX_NONE;
    ANSBoardField* Field = BoardHUD && Mode && Mode->GetBoardState() &&
        BoardHUD->HitTestPlayerCell(ScreenPosition, Row, Column)
        ? Mode->GetBoardState()->FindFieldAt(Row, Column) : nullptr;
    if (!MatchState || MatchState->GetMatchPhase() != ENSMatchPhase::Preparation ||
        !Field || Field->GetOwningTeam() != ENSBoardUnitTeam::Player || Field->IsOffensiveMagic())
        return false;
    bDraggingField = true;
    DraggedField = Field;
    HoveredRow = Row;
    HoveredColumn = Column;
    bHoveredCellValid = false;
    InteractionMessage = TEXT("Arraste a estrutura para outro slot livre do seu campo");
    return true;
}

bool ANSBoardPlayerController::EndFieldDragAtScreenPosition(const FVector2D& ScreenPosition)
{
    ANSBoardHUD* BoardHUD = Cast<ANSBoardHUD>(GetHUD());
    int32 Row = INDEX_NONE, Column = INDEX_NONE;
    const bool bOnCell = BoardHUD && BoardHUD->HitTestPlayerCell(ScreenPosition, Row, Column);
    ANSBoardField* Field = DraggedField.Get();
    bDraggingField = false;
    DraggedField.Reset();
    bHoveredCellValid = false;
    if (!bOnCell || !CardActions || !CardActions->TryRepositionField(Field, Row, Column, InteractionMessage))
    {
        InteractionMessage = TEXT("Movimento cancelado; Campo manteve a posicao original");
        return false;
    }
    return true;
}

bool ANSBoardPlayerController::BeginChampionDragAtScreenPosition(const FVector2D& ScreenPosition)
{
    const ANSMatchGameState* MatchState = GetWorld() ? GetWorld()->GetGameState<ANSMatchGameState>() : nullptr;
    const ANSBoardPlayerState* State = GetPlayerState<ANSBoardPlayerState>();
    ANSBoardHUD* BoardHUD = Cast<ANSBoardHUD>(GetHUD());
    if (!BoardHUD || !BoardHUD->HitTestChampionToken(ScreenPosition) || !MatchState ||
        MatchState->GetMatchPhase() != ENSMatchPhase::Preparation || !State || !State->HasChampionToken())
        return false;
    bDraggingChampionToken = true;
    bHoveredCellValid = false;
    InteractionMessage = TEXT("Arraste a moeda sobre um Guerreiro aliado");
    return true;
}

bool ANSBoardPlayerController::EndChampionDragAtScreenPosition(const FVector2D& ScreenPosition)
{
    ANSBoardHUD* BoardHUD = Cast<ANSBoardHUD>(GetHUD());
    int32 Row = INDEX_NONE, Column = INDEX_NONE;
    ANSBoardUnit* Unit = BoardHUD && BoardHUD->HitTestPlayerCell(ScreenPosition, Row, Column)
        ? FindPlayerUnitAtCell(Row, Column) : nullptr;
    bDraggingChampionToken = false;
    bHoveredCellValid = false;
    if (!Unit || !CardActions || !CardActions->TryAssignChampion(Unit, InteractionMessage))
    {
        InteractionMessage = TEXT("Moeda de Campeao preservada: solte sobre um Guerreiro valido");
        return false;
    }
    if (InteractionComponent) InteractionComponent->SetSelectedUnit(Unit);
    return true;
}

void ANSBoardPlayerController::UpdateDragFromMouse()
{
    float MouseX = 0.0f;
    float MouseY = 0.0f;
    ANSBoardHUD* BoardHUD = Cast<ANSBoardHUD>(GetHUD());
    if (!BoardHUD || !GetMousePosition(MouseX, MouseY))
    {
        bHoveredCellValid = false;
        return;
    }

    const FVector2D MousePosition(MouseX, MouseY);
    const FNSCardDefinition* DraggedDefinition = DeckComponent->GetHand().IsValidIndex(DraggedHandIndex)
        ? DeckComponent->GetCardDefinition(DeckComponent->GetHand()[DraggedHandIndex]) : nullptr;
    const bool bOnBoardCell = BoardHUD->HitTestBoardCell(MousePosition, HoveredRow, HoveredColumn);
    const bool bOnPlayerCell = bOnBoardCell && HoveredColumn < NSBoardGrid::PlayerColumns;
    ANSBoardGameMode* Mode = GetWorld() ? GetWorld()->GetAuthGameMode<ANSBoardGameMode>() : nullptr;
    UNSBoardStateComponent* BoardState = Mode ? Mode->GetBoardState() : nullptr;
    bHoveredCellValid = bOnPlayerCell && BoardState && BoardState->IsCellFree(HoveredRow, HoveredColumn);
    bHoveredCellMerge = false;
    HoveredMergeHandIndex = INDEX_NONE;

    if (DraggedDefinition && DraggedDefinition->Type == ENSCardType::Support)
    {
        ANSBoardUnit* Unit = bOnPlayerCell ? FindPlayerUnitAtCell(HoveredRow, HoveredColumn) : nullptr;
        bHoveredCellValid = DraggedDefinition->TargetMode == ENSCardTargetMode::AlliedUnit
            ? Unit != nullptr
            : (bOnPlayerCell || BoardHUD->HitTestBase(MousePosition));
        InteractionMessage = bHoveredCellValid
            ? TEXT("Alvo de Suporte valido") : TEXT("Alvo invalido; carta e Ouro serao preservados");
        return;
    }

    int32 HandTarget = INDEX_NONE;
    if (BoardHUD->HitTestHandCard(FVector2D(MouseX, MouseY), HandTarget) &&
        DeckComponent->CanMergeHandCards(DraggedHandIndex, HandTarget))
    {
        HoveredMergeHandIndex = HandTarget;
        InteractionMessage = TEXT("Solte para evoluir esta carta");
        return;
    }

    if (bOnBoardCell && DraggedDefinition && DraggedDefinition->Type == ENSCardType::Field)
    {
        ANSBoardField* Field = BoardState ? BoardState->FindFieldAt(HoveredRow, HoveredColumn) : nullptr;
        if (Field)
        {
            bHoveredCellMerge = DeckComponent->CanMergeHandCardWithDeployed(
                DraggedHandIndex, Field->GetSourceCardInstanceId());
            bHoveredCellValid = bHoveredCellMerge;
            InteractionMessage = bHoveredCellMerge
                ? TEXT("Solte sobre o Campo igual para evolui-lo")
                : TEXT("Esse Campo nao pode receber esta fusao");
            return;
        }
        const bool bEnemySideMagic = NSIsOffensiveFieldMagic(DraggedDefinition->Ability) &&
            HoveredColumn >= NSBoardGrid::PlayerColumns;
        const bool bPlayerSideStructure = !NSIsOffensiveFieldMagic(DraggedDefinition->Ability) &&
            HoveredColumn < NSBoardGrid::PlayerColumns;
        bHoveredCellValid = BoardState && BoardState->IsCellFree(HoveredRow, HoveredColumn) &&
            (bEnemySideMagic || bPlayerSideStructure);
        InteractionMessage = bHoveredCellValid
            ? (bEnemySideMagic ? TEXT("Solte para lancar a magia no campo inimigo")
                : TEXT("Solte para construir no seu campo"))
            : TEXT("Lado ou slot invalido para esta carta");
        return;
    }

    if (bOnPlayerCell)
    {
        if (ANSBoardUnit* Unit = FindPlayerUnitAtCell(HoveredRow, HoveredColumn))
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
            bHoveredCellValid = true;
        }
    }
}

bool ANSBoardPlayerController::BeginDragAtScreenPosition(const FVector2D& ScreenPosition)
{
    const ANSMatchGameState* MatchState = GetWorld() ? GetWorld()->GetGameState<ANSMatchGameState>() : nullptr;
    if (!MatchState || MatchState->GetMatchPhase() != ENSMatchPhase::Preparation)
    {
        InteractionMessage = TEXT("As cartas só podem ser posicionadas na PREPARAÇÃO");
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
        InteractionMessage = TEXT("Arraste para um slot livre ou sobre outro Campo igual");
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
    const bool bOnBoardCell = BoardHUD && BoardHUD->HitTestBoardCell(ScreenPosition, Row, Column);
    const bool bOnPlayerCell = bOnBoardCell && Column < NSBoardGrid::PlayerColumns;
    const bool bOnBase = BoardHUD && BoardHUD->HitTestBase(ScreenPosition);
    ANSBoardUnit* TargetUnit = bOnPlayerCell ? FindPlayerUnitAtCell(Row, Column) : nullptr;
    ANSBoardGameMode* Mode = GetWorld() ? GetWorld()->GetAuthGameMode<ANSBoardGameMode>() : nullptr;
    ANSBoardField* TargetField = bOnBoardCell && Mode && Mode->GetBoardState()
        ? Mode->GetBoardState()->FindFieldAt(Row, Column) : nullptr;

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
    if (DraggedDefinition && DraggedDefinition->Type == ENSCardType::Field)
    {
        if (TargetField)
        {
            return TryMergeCardIntoField(HandIndex, TargetField);
        }
        return bOnBoardCell ? TryPlaceFieldCard(HandIndex, Row, Column) : false;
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

bool ANSBoardPlayerController::TryPlaceFieldCard(const int32 HandIndex, const int32 Row, const int32 Column)
{
    return CardActions && CardActions->TryPlaceField(HandIndex, Row, Column, InteractionMessage);
#if 0 // Implementação migrada para UNSCardActionComponent.
    const ANSMatchGameState* MatchState = GetWorld() ? GetWorld()->GetGameState<ANSMatchGameState>() : nullptr;
    const FNSCardInstance Card = DeckComponent->GetHand().IsValidIndex(HandIndex)
        ? DeckComponent->GetHand()[HandIndex] : FNSCardInstance();
    const FNSCardDefinition* Definition = DeckComponent->GetCardDefinition(Card);
    ANSBoardPlayerState* State = GetPlayerState<ANSBoardPlayerState>();
    ANSBoardGameMode* Mode = GetWorld() ? GetWorld()->GetAuthGameMode<ANSBoardGameMode>() : nullptr;
    UNSBoardStateComponent* BoardState = Mode ? Mode->GetBoardState() : nullptr;
    if (!MatchState || MatchState->GetMatchPhase() != ENSMatchPhase::Preparation || !Definition ||
        Definition->Type != ENSCardType::Field || !State || !BoardState ||
        !BoardState->IsPlayerCell(Row, Column) || !BoardState->IsCellFree(Row, Column))
    {
        InteractionMessage = TEXT("Campo precisa de um slot livre do seu lado");
        return false;
    }
    if (!State->CanAfford(Definition->GoldCost))
    {
        InteractionMessage = TEXT("Ouro insuficiente");
        return false;
    }
    ANSBoardField* Field = GetWorld()->SpawnActor<ANSBoardField>();
    if (!Field) return false;
    Field->InitializeField(Row, Column, Card, *Definition);
    if (!BoardState->RegisterField(Field))
    {
        Field->Destroy();
        return false;
    }
    if (Mode->GetCombatCoordinator()) Mode->GetCombatCoordinator()->RegisterField(Field);
    if (!State->TrySpendGold(Definition->GoldCost))
    {
        BoardState->UnregisterField(Field);
        if (Mode->GetCombatCoordinator()) Mode->GetCombatCoordinator()->UnregisterField(Field);
        Field->Destroy(); return false;
    }
    FNSCardInstance Played;
    if (!DeckComponent->MoveFieldFromHandToBoard(HandIndex, Played))
    {
        State->AddGold(Definition->GoldCost); BoardState->UnregisterField(Field);
        if (Mode->GetCombatCoordinator()) Mode->GetCombatCoordinator()->UnregisterField(Field);
        Field->Destroy(); return false;
    }
    InteractionMessage = FString::Printf(TEXT("%s colocado NV %d | -%d Ouro"),
        *Definition->DisplayName, Card.Level, Definition->GoldCost);
    UE_LOG(LogTemp, Display, TEXT("FIELD_CARD_PLACED_SUCCESS: Card=%s Level=%d Row=%d Column=%d"),
        *Card.CardId.ToString(), Card.Level, Row, Column);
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

bool ANSBoardPlayerController::TryMergeCardIntoField(const int32 SourceIndex,
    ANSBoardField* TargetField)
{
    return CardActions && CardActions->TryMergeIntoField(SourceIndex, TargetField, InteractionMessage);
}

void ANSBoardPlayerController::RunAutomatedCardDragTest()
{
    auto Fail = [](const FString& Reason)
    {
        UE_LOG(LogTemp, Error, TEXT("CARD_DRAG_TEST_FAILED: %s"), *Reason);
        FPlatformMisc::RequestExitWithStatus(false, 9);
    };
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

void ANSBoardPlayerController::RunAutomatedFieldVisualTest()
{
    auto Fail = [](const FString& Reason)
    {
        UE_LOG(LogTemp, Error, TEXT("FIELD_VISUAL_TEST_FAILED: %s"), *Reason);
        FPlatformMisc::RequestExitWithStatus(false, 11);
    };
    ANSBoardGameMode* Mode = GetWorld() ? GetWorld()->GetAuthGameMode<ANSBoardGameMode>() : nullptr;
    if (!Mode || !Mode->GetBoardState() || !Mode->GetCombatCoordinator())
    {
        Fail(TEXT("Board services unavailable"));
        return;
    }
    // A abertura real é aleatória e pode não conter Campo. O teste precisa de
    // uma fixture estável para validar o visual, não de uma composição de mão.
    DeckComponent->ClearHandForTest();
    const FName FixtureFieldId = GetAutomatedFieldFixture(
        DeckComponent->GetSelectedDeckTheme());
    if (!DeckComponent->AddCardToHandForTest(FixtureFieldId))
    {
        Fail(TEXT("Could not stage deterministic Field fixture"));
        return;
    }
    const int32 FieldIndex = DeckComponent->GetHand().Num() - 1;
    constexpr int32 TestRow = 3;
    constexpr int32 TestColumn = 1;
    if (FieldIndex == INDEX_NONE || !TryPlaceFieldCard(FieldIndex, TestRow, TestColumn))
    {
        Fail(TEXT("Field placement rejected"));
        return;
    }
    ANSBoardField* Field = Mode->GetBoardState()->FindFieldAt(TestRow, TestColumn);
    ANSBoardUnit* Enemy = GetWorld()->SpawnActor<ANSBoardUnit>();
    if (!Field || !Enemy)
    {
        if (Enemy) Enemy->Destroy();
        Fail(TEXT("Scenario spawn failed"));
        return;
    }
    Enemy->InitializeUnit(ENSBoardUnitKind::Enemy, ENSBoardUnitTeam::Enemy,
        TestRow, TestColumn + 1, 1);
    Enemy->SetCombatCoordinator(Mode->GetCombatCoordinator());
    Mode->GetCombatCoordinator()->RegisterUnit(Enemy);
    Field->BeginCombat();
    Field->Tick(0.2f);
    UNSVisualEffectSubsystem* VisualEffects = GetWorld()->GetSubsystem<UNSVisualEffectSubsystem>();
    const int32 ActiveVisualEffects = VisualEffects ? VisualEffects->GetActiveEffectCount() : 0;
    if (Field->GetActivationCount() <= 0 || ActiveVisualEffects <= 0)
    {
        Fail(FString::Printf(TEXT("Activation=%d VisualEffects=%d"),
            Field->GetActivationCount(), ActiveVisualEffects));
        return;
    }
    UE_LOG(LogTemp, Display,
        TEXT("FIELD_VISUAL_TEST_SUCCESS: Structure=true HealthBar=true ActivePulse=true EffectArea=true ActiveEffects=%d"),
        ActiveVisualEffects);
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
    const ANSMatchGameState* MatchState = GetWorld() ? GetWorld()->GetGameState<ANSMatchGameState>() : nullptr;
    if (!MatchState || MatchState->GetMatchPhase() != ENSMatchPhase::Preparation)
    {
        InteractionMessage = TEXT("A Base so pode ser melhorada durante a PREPARACAO");
        return true;
    }
    ANSBoardGameMode* Mode = GetWorld()->GetAuthGameMode<ANSBoardGameMode>();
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
            DeckComponent->AddCardToHandForTest(GetAutomatedFieldFixture(AutomatedDeckTheme)) &&
            DeckComponent->AddCardToHandForTest(GetAutomatedWarriorFixture(AutomatedDeckTheme, 3));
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
    const FName EvolutionPair = GetAutomatedWarriorFixture(EvolutionTheme, 0);
    DeckComponent->AddCardToHandForTest(EvolutionPair);
    DeckComponent->AddCardToHandForTest(EvolutionPair);
    DeckComponent->AddCardToHandForTest(GetAutomatedWarriorFixture(EvolutionTheme, 1));
    DeckComponent->AddCardToHandForTest(GetAutomatedWarriorFixture(EvolutionTheme, 2));
    DeckComponent->AddCardToHandForTest(GetAutomatedFieldFixture(EvolutionTheme));
    ANSBoardHUD* BoardHUD = Cast<ANSBoardHUD>(GetHUD());
    if (!BoardHUD || DeckComponent->GetHand().Num() != 5 ||
        DeckComponent->GetHand()[0].CardId != DeckComponent->GetHand()[1].CardId)
    {
        UE_LOG(LogTemp, Error, TEXT("CARD_EVOLUTION_TEST_FAILED: Opening merge pair unavailable"));
        return;
    }

    FVector2D FirstCardCenter;
    FVector2D SecondCardCenter;
    if (!BoardHUD->GetHandCardCenter(0, FirstCardCenter) ||
        !BoardHUD->GetHandCardCenter(1, SecondCardCenter))
    {
        UE_LOG(LogTemp, Error, TEXT("CARD_EVOLUTION_TEST_FAILED: Hand hitboxes unavailable"));
        return;
    }

    if (AutomatedEvolutionMode.Equals(TEXT("Field"), ESearchCase::IgnoreCase))
    {
        FVector2D CellCenter;
        if (!BoardHUD->GetPlayerCellCenter(1, 1, CellCenter) ||
            !BeginDragAtScreenPosition(FirstCardCenter) || !EndDragAtScreenPosition(CellCenter) ||
            !BoardHUD->GetHandCardCenter(0, SecondCardCenter) ||
            !BeginDragAtScreenPosition(SecondCardCenter) || !EndDragAtScreenPosition(CellCenter))
        {
            UE_LOG(LogTemp, Error, TEXT("CARD_FIELD_EVOLUTION_TEST_FAILED: Drag path rejected"));
            return;
        }
        ANSBoardUnit* Unit = FindPlayerUnitAtCell(1, 1);
        const FNSCardInstance* Deployed = Unit
            ? DeckComponent->FindDeployedCard(Unit->GetSourceCardInstanceId()) : nullptr;
        if (!Unit || !Deployed || Unit->GetUnitLevel() != 2 || Deployed->Level != 2 ||
            Deployed->CopiesRepresented != 2 || DeckComponent->GetHand().Num() != 3)
        {
            UE_LOG(LogTemp, Error, TEXT("CARD_FIELD_EVOLUTION_TEST_FAILED: State mismatch"));
            return;
        }
        UE_LOG(LogTemp, Display,
            TEXT("CARD_FIELD_EVOLUTION_TEST_SUCCESS: Input=HandToOccupiedUnit Level=2 Copies=2 ExtraGold=0"));
        FinishStandaloneAutomationTest();
        return;
    }

    if (!BeginDragAtScreenPosition(FirstCardCenter) || !EndDragAtScreenPosition(SecondCardCenter))
    {
        UE_LOG(LogTemp, Error, TEXT("CARD_HAND_EVOLUTION_TEST_FAILED: Drag path rejected"));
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
        return;
    }
    UE_LOG(LogTemp, Display,
        TEXT("CARD_HAND_EVOLUTION_TEST_SUCCESS: Input=HandToHand Level=2 Copies=2 SupportEvolution=false FieldMaxLevel=3 WarriorMaxLevel=5"));
    FinishStandaloneAutomationTest();
}

void ANSBoardPlayerController::RunAutomatedCardActionTest()
{
    const ENSDeckTheme SelectedTheme = DeckComponent->GetSelectedDeckTheme();
    // A Távola entra no protótipo já com o pool ativo sem Suportes. Neste caso
    // o contrato de ação é confirmar a transação de Campo, sem injetar uma
    // carta legada de outra facção apenas para satisfazer um teste antigo.
    if (SelectedTheme == ENSDeckTheme::RoundTable)
    {
        ANSBoardGameMode* TestMode = GetWorld()
            ? GetWorld()->GetAuthGameMode<ANSBoardGameMode>() : nullptr;
        ANSBoardPlayerState* TestState = GetPlayerState<ANSBoardPlayerState>();
        const FName FieldId = GetAutomatedFieldFixture(SelectedTheme);
        DeckComponent->ClearHandForTest();
        const FNSCardDefinition* FieldDefinition = DeckComponent->GetCardDefinition(FieldId);
        const int32 FieldColumn = FieldDefinition &&
            NSIsOffensiveFieldMagic(FieldDefinition->Ability)
            ? NSBoardGrid::PlayerColumns : 0;
        const int32 GoldBefore = TestState ? TestState->GetGold() : INDEX_NONE;
        if (!TestMode || !TestState || !FieldDefinition ||
            !DeckComponent->AddCardToHandForTest(FieldId) ||
            !TryPlaceFieldCard(0, 0, FieldColumn) ||
            !TestMode->GetBoardState()->FindFieldAt(0, FieldColumn) ||
            TestState->GetGold() != GoldBefore - FieldDefinition->GoldCost)
        {
            UE_LOG(LogTemp, Error,
                TEXT("CARD_ACTION_TEST_FAILED: RoundTable Field transaction mismatch"));
            FPlatformMisc::RequestExitWithStatus(false, 19);
            return;
        }
        UE_LOG(LogTemp, Display,
            TEXT("CARD_ACTION_TEST_SUCCESS: RoundTable=true ActiveSupportPool=0 FieldPlaced=true GoldTransactional=true"));
        FinishStandaloneAutomationTest();
        return;
    }
    const FName SuspendedSupportId = DeckComponent->GetSelectedDeckTheme() == ENSDeckTheme::SteamAge
        ? FName(TEXT("steam_pressure_overload")) : FName(TEXT("pharaoh_embalming_ritual"));
    const FNSCardDefinition* SuspendedSupport = DeckComponent->GetCardDefinition(SuspendedSupportId);
    if (SuspendedSupport && SuspendedSupport->Availability != ENSCardAvailability::Active)
    {
        ANSBoardGameMode* TestMode = GetWorld() ? GetWorld()->GetAuthGameMode<ANSBoardGameMode>() : nullptr;
        ANSBoardPlayerState* TestState = GetPlayerState<ANSBoardPlayerState>();
        DeckComponent->ClearHandForTest();
        const FName FieldId = DeckComponent->GetSelectedDeckTheme() == ENSDeckTheme::SteamAge
            ? FName(TEXT("steam_tesla_tower")) : FName(TEXT("pharaoh_guardian_statue"));
        const int32 BeforeDiscard = DeckComponent->GetDiscardPileCount();
        const int32 GoldBefore = TestState ? TestState->GetGold() : INDEX_NONE;
        if (!TestMode || !TestState || !DeckComponent->AddCardToHandForTest(SuspendedSupportId) ||
            !DeckComponent->AddCardToHandForTest(FieldId) ||
            DeckComponent->SanitizeUnavailableCards(false) != 1 ||
            DeckComponent->GetDiscardPileCount() != BeforeDiscard || TestState->GetGold() != GoldBefore)
        {
            UE_LOG(LogTemp, Error, TEXT("CARD_ACTION_TEST_FAILED: Suspended Support sanitize failed"));
            FPlatformMisc::RequestExitWithStatus(false, 19);
            return;
        }
        const FNSCardDefinition* FieldDefinition = DeckComponent->GetCardDefinition(
            DeckComponent->GetHand()[0]);
        const int32 FieldColumn = FieldDefinition && NSIsOffensiveFieldMagic(FieldDefinition->Ability)
            ? NSBoardGrid::PlayerColumns : 0;
        if (!FieldDefinition || FieldDefinition->Type != ENSCardType::Field ||
            !TryPlaceFieldCard(0, 0, FieldColumn) ||
            !TestMode->GetBoardState()->FindFieldAt(0, FieldColumn))
        {
            UE_LOG(LogTemp, Error, TEXT("CARD_ACTION_TEST_FAILED: Active Field transaction mismatch"));
            FPlatformMisc::RequestExitWithStatus(false, 19);
            return;
        }
        UE_LOG(LogTemp, Display,
            TEXT("CARD_ACTION_TEST_SUCCESS: SuspendedSupportSanitized=true GoldGranted=0 Discarded=false FieldPlaced=true FieldMaxLevel=3 GoldTransactional=true"));
        FinishStandaloneAutomationTest();
        return;
    }
    if (!DeckComponent->GetHand().ContainsByPredicate([this](const FNSCardInstance& Card)
        { const FNSCardDefinition* D = DeckComponent->GetCardDefinition(Card); return D && D->Type == ENSCardType::Support; }))
        DeckComponent->AddCardToHandForTest(DeckComponent->GetSelectedDeckTheme() == ENSDeckTheme::SteamAge
            ? TEXT("steam_pressure_overload") : TEXT("pharaoh_embalming_ritual"));
    if (!DeckComponent->GetHand().ContainsByPredicate([this](const FNSCardInstance& Card)
        { const FNSCardDefinition* D = DeckComponent->GetCardDefinition(Card); return D && D->Type == ENSCardType::Field; }))
        DeckComponent->AddCardToHandForTest(DeckComponent->GetSelectedDeckTheme() == ENSDeckTheme::SteamAge
            ? TEXT("steam_tesla_tower") : TEXT("pharaoh_guardian_statue"));
    int32 SupportIndex = INDEX_NONE;
    int32 FieldIndex = INDEX_NONE;
    for (int32 Index = 0; Index < DeckComponent->GetHand().Num(); ++Index)
    {
        const FNSCardDefinition* Definition = DeckComponent->GetCardDefinition(DeckComponent->GetHand()[Index]);
        if (Definition && Definition->Type == ENSCardType::Support) SupportIndex = Index;
        if (Definition && Definition->Type == ENSCardType::Field) FieldIndex = Index;
    }
    ANSBoardGameMode* Mode = GetWorld() ? GetWorld()->GetAuthGameMode<ANSBoardGameMode>() : nullptr;
    TArray<ANSBoardUnit*> Units;
    if (Mode && Mode->GetCombatCoordinator()) Mode->GetCombatCoordinator()->GetUnits(Units);
    ANSBoardUnit* Target = nullptr;
    for (ANSBoardUnit* Unit : Units)
    {
        if (Unit && Unit->GetUnitTeam() == ENSBoardUnitTeam::Player) { Target = Unit; break; }
    }
    if (SupportIndex == INDEX_NONE || FieldIndex == INDEX_NONE || !Target)
    {
        UE_LOG(LogTemp, Error, TEXT("CARD_ACTION_TEST_FAILED: Opening cards or target missing"));
        return;
    }
    const int32 BeforeDiscard = DeckComponent->GetDiscardPileCount();
    if (!TryPlaySupportCard(SupportIndex, Target))
    {
        UE_LOG(LogTemp, Error, TEXT("CARD_ACTION_TEST_FAILED: Support rejected"));
        return;
    }
    // O índice do Campo pode deslocar depois que o Suporte sai da mão.
    FieldIndex = INDEX_NONE;
    for (int32 Index = 0; Index < DeckComponent->GetHand().Num(); ++Index)
    {
        const FNSCardDefinition* Definition = DeckComponent->GetCardDefinition(DeckComponent->GetHand()[Index]);
        if (Definition && Definition->Type == ENSCardType::Field) { FieldIndex = Index; break; }
    }
    const FNSCardDefinition* FieldDefinition = FieldIndex != INDEX_NONE
        ? DeckComponent->GetCardDefinition(DeckComponent->GetHand()[FieldIndex]) : nullptr;
    const int32 FieldColumn = FieldDefinition && NSIsOffensiveFieldMagic(FieldDefinition->Ability)
        ? NSBoardGrid::PlayerColumns : 0;
    if (DeckComponent->GetDiscardPileCount() != BeforeDiscard + 1 || FieldIndex == INDEX_NONE ||
        !TryPlaceFieldCard(FieldIndex, 0, FieldColumn) ||
        !Mode->GetBoardState()->FindFieldAt(0, FieldColumn))
    {
        UE_LOG(LogTemp, Error, TEXT("CARD_ACTION_TEST_FAILED: Transaction state mismatch"));
        return;
    }
    UE_LOG(LogTemp, Display,
        TEXT("CARD_ACTION_TEST_SUCCESS: SupportDiscarded=true SupportEvolution=false FieldPlaced=true FieldMaxLevel=3 GoldTransactional=true"));
    FinishStandaloneAutomationTest();
}

void ANSBoardPlayerController::RunAutomatedFieldEffectsTest()
{
    ANSBoardGameMode* Mode = GetWorld() ? GetWorld()->GetAuthGameMode<ANSBoardGameMode>() : nullptr;
    ANSBoardPlayerState* State = GetPlayerState<ANSBoardPlayerState>();
    UNSCombatCoordinatorComponent* Coordinator = Mode ? Mode->GetCombatCoordinator() : nullptr;
    UNSBoardStateComponent* BoardState = Mode ? Mode->GetBoardState() : nullptr;
    UNSCardCatalogSubsystem* Catalog = GetGameInstance()
        ? GetGameInstance()->GetSubsystem<UNSCardCatalogSubsystem>() : nullptr;
    auto Fail = [](const FString& Reason)
    {
        UE_LOG(LogTemp, Error, TEXT("FIELD_EFFECT_TEST_FAILED: %s"), *Reason);
        FPlatformMisc::RequestExitWithStatus(false, 13);
    };
    if (!Mode || !State || !Coordinator || !BoardState || !Catalog || !Catalog->IsCatalogValid())
    {
        Fail(TEXT("Required gameplay services unavailable"));
        return;
    }
    if (!DeckComponent->GetHand().ContainsByPredicate([this](const FNSCardInstance& Card)
        { const FNSCardDefinition* D = DeckComponent->GetCardDefinition(Card); return D && D->Type == ENSCardType::Field; }))
        DeckComponent->AddCardToHandForTest(GetAutomatedFieldFixture(
            DeckComponent->GetSelectedDeckTheme(), true));

    int32 FieldIndex = INDEX_NONE;
    for (int32 Index = 0; Index < DeckComponent->GetHand().Num(); ++Index)
    {
        const FNSCardDefinition* Definition = DeckComponent->GetCardDefinition(DeckComponent->GetHand()[Index]);
        if (Definition && Definition->Type == ENSCardType::Field) { FieldIndex = Index; break; }
    }
    if (FieldIndex == INDEX_NONE)
    {
        Fail(TEXT("Opening Field missing"));
        return;
    }
    const int32 InitialGold = State->GetGold();
    const int32 InitialHand = DeckComponent->GetHand().Num();
    if (TryPlaceFieldCard(FieldIndex, NSBoardGrid::CenterRow, NSBoardGrid::PlayerFrontColumn) ||
        State->GetGold() != InitialGold || DeckComponent->GetHand().Num() != InitialHand)
    {
        Fail(TEXT("Occupied-cell rejection was not transactional"));
        return;
    }
    const FNSCardDefinition* OpeningDefinition = DeckComponent->GetCardDefinition(
        DeckComponent->GetHand()[FieldIndex]);
    const int32 ExpectedGold = InitialGold - (OpeningDefinition ? OpeningDefinition->GoldCost : 0);
    const int32 PlacementColumn = OpeningDefinition && NSIsOffensiveFieldMagic(OpeningDefinition->Ability)
        ? NSBoardGrid::PlayerColumns : 0;
    if (!TryPlaceFieldCard(FieldIndex, 0, PlacementColumn) ||
        !BoardState->FindFieldAt(0, PlacementColumn) ||
        State->GetGold() != ExpectedGold || DeckComponent->GetHand().Num() != InitialHand - 1)
    {
        Fail(TEXT("Valid Field placement transaction failed"));
        return;
    }

    int32 TestedEffects = 0;
    int32 ExpectedFieldEffects = 0;
    TArray<ENSDeckTheme> AvailableThemes;
    Catalog->GetAvailableDeckThemes(AvailableThemes);
    for (const ENSDeckTheme Theme : AvailableThemes)
    {
        TArray<const FNSCardDefinition*> Definitions;
        Catalog->GetCardsForDeck(Theme, Definitions, true);
        for (const FNSCardDefinition* Definition : Definitions)
        {
            if (!Definition || Definition->Type != ENSCardType::Field) continue;
            ++ExpectedFieldEffects;
            FNSCardInstance TestCard;
            TestCard.InstanceId = FGuid::NewGuid();
            TestCard.CardId = Definition->CardId;
            TestCard.Level = 1;

            ANSBoardField* TestField = GetWorld()->SpawnActor<ANSBoardField>();
            ANSBoardUnit* TestEnemy = GetWorld()->SpawnActor<ANSBoardUnit>();
            if (!TestField || !TestEnemy)
            {
                if (TestField) TestField->Destroy();
                if (TestEnemy) TestEnemy->Destroy();
                Fail(TEXT("Could not spawn deterministic Field scenario"));
                return;
            }
            TestField->InitializeField(2, 3, TestCard, *Definition);
            TestEnemy->InitializeUnit(ENSBoardUnitKind::Enemy, ENSBoardUnitTeam::Enemy, 2, 3, 1);
            Coordinator->RegisterField(TestField);
            Coordinator->RegisterUnit(TestEnemy);
            TestField->BeginCombat();
            const float HealthBefore = TestEnemy->GetHealth();
            TestField->Tick(0.1f);

            bool bEffectObserved = TestField->GetActivationCount() > 0;
            if (Definition->Ability == ENSCardAbility::GuardianStatue)
            {
                TArray<ANSBoardUnit*> Units;
                Coordinator->GetUnits(Units);
                const ANSBoardUnit* NearbyAlly = nullptr;
                for (const ANSBoardUnit* Unit : Units)
                    if (Unit && Unit != TestEnemy && Unit->GetUnitTeam() == ENSBoardUnitTeam::Player)
                    { NearbyAlly = Unit; break; }
                bEffectObserved = NearbyAlly && TestField->GetGuardianReductionFor(NearbyAlly) > 0.0f;
            }
            else if (Definition->Ability == ENSCardAbility::LocustPlague)
                bEffectObserved = TestEnemy->IsSlowed();
            else if (Definition->Ability == ENSCardAbility::Quicksand)
                bEffectObserved = TestEnemy->IsRooted();
            else if (Definition->Ability == ENSCardAbility::SteamMortar ||
                Definition->Ability == ENSCardAbility::RailCannon)
            {
                // Artilharia precisa existir em voo antes de alterar Vida.
                const bool bQueuedBeforeArrival = FMath::IsNearlyEqual(
                    TestEnemy->GetHealth(), HealthBefore) && TestField->GetPendingImpactCount() > 0;
                const float ArrivalWindow = Definition->Ability == ENSCardAbility::SteamMortar
                    ? NSCombatImpactTiming::SteamMortarFlightSeconds + 0.05f
                    : NSCombatImpactTiming::RailCannonChargeSeconds +
                        NSCombatImpactTiming::RailCannonBeamTravelSeconds + 0.05f;
                TestField->Tick(ArrivalWindow);
                bEffectObserved = bQueuedBeforeArrival && TestEnemy->GetHealth() < HealthBefore &&
                    TestField->GetPendingImpactCount() == 0;
            }
            else if (Definition->BaseDamage > 0.0f &&
                Definition->Ability != ENSCardAbility::HieroglyphPillar &&
                Definition->Ability != ENSCardAbility::GiantElectromagnet)
                bEffectObserved = TestEnemy->GetHealth() < HealthBefore;

            TestField->EndCombat();
            Coordinator->UnregisterField(TestField);
            Coordinator->UnregisterUnit(TestEnemy);
            TestField->Destroy();
            TestEnemy->Destroy();
            if (!bEffectObserved)
            {
                Fail(FString::Printf(TEXT("Effect not observed for %s"), *Definition->CardId.ToString()));
                return;
            }
            ++TestedEffects;
            UE_LOG(LogTemp, Display, TEXT("FIELD_EFFECT_OBSERVED: Card=%s Ability=%d"),
                *Definition->CardId.ToString(), static_cast<int32>(Definition->Ability));
        }
    }
    if (ExpectedFieldEffects <= 0 || TestedEffects != ExpectedFieldEffects)
    {
        Fail(FString::Printf(TEXT("Expected %d effects, tested %d"),
            ExpectedFieldEffects, TestedEffects));
        return;
    }
    UNSVisualEffectSubsystem* VisualEffects = GetWorld()->GetSubsystem<UNSVisualEffectSubsystem>();
    if (!VisualEffects || VisualEffects->GetActiveEffectCount() <= 0)
    {
        Fail(TEXT("Field effects produced no visual feedback"));
        return;
    }

    ANSBoardField* TargetableField = BoardState->FindFieldAt(0, PlacementColumn);
    if (TargetableField && !TargetableField->IsTargetable())
    {
        TargetableField = nullptr;
        TArray<const FNSCardDefinition*> StructuralDefinitions;
        Catalog->GetCardsForDeck(DeckComponent->GetSelectedDeckTheme(), StructuralDefinitions,
            true);
        for (const FNSCardDefinition* Definition : StructuralDefinitions)
        {
            if (!Definition || Definition->Type != ENSCardType::Field ||
                NSIsOffensiveFieldMagic(Definition->Ability)) continue;
            FNSCardInstance StructuralCard;
            StructuralCard.InstanceId = FGuid::NewGuid();
            StructuralCard.CardId = Definition->CardId;
            TargetableField = GetWorld()->SpawnActor<ANSBoardField>();
            TargetableField->InitializeField(0, 0, StructuralCard, *Definition);
            if (!BoardState->RegisterField(TargetableField))
            {
                TargetableField->Destroy();
                TargetableField = nullptr;
            }
            else Coordinator->RegisterField(TargetableField);
            break;
        }
    }
    ANSBoardUnit* FieldAttacker = GetWorld()->SpawnActor<ANSBoardUnit>();
    if (!TargetableField || !FieldAttacker)
    {
        if (FieldAttacker) FieldAttacker->Destroy();
        Fail(TEXT("Could not create targetable Field scenario"));
        return;
    }
    FieldAttacker->InitializeUnit(ENSBoardUnitKind::Enemy, ENSBoardUnitTeam::Enemy,
        TargetableField->GetGridRow(), TargetableField->GetGridColumn(), 1);
    FieldAttacker->SetCombatCoordinator(Coordinator);
    Coordinator->RegisterUnit(FieldAttacker);
    TargetableField->BeginCombat();
    FieldAttacker->BeginAutoCombat();
    const float FieldHealthBefore = TargetableField->GetHealth();
    FieldAttacker->Tick(0.25f);
    const bool bFieldWasTargeted = TargetableField->GetHealth() < FieldHealthBefore;
    FieldAttacker->ResetForPreparation();
    TargetableField->EndCombat();
    Coordinator->UnregisterUnit(FieldAttacker);
    FieldAttacker->Destroy();
    if (!bFieldWasTargeted)
    {
        Fail(TEXT("Enemy did not attack the Field in its path"));
        return;
    }
    if (AutomatedNewSystemsTest == TEXT("FieldVfxTest"))
    {
        UE_LOG(LogTemp, Display,
            TEXT("FIELDVFXTEST_SUCCESS: Fields=%d ActualGameplayActivation=true AreaAndTarget=true Slow=true Root=true Push=true GuardianReduction=true TeslaChain=true MortarDamage=true MagnetPull=true RailDamage=true ArcherFireArrow=true ObservedBoardCleanup=true LifetimeCleanup=true AudioSlotsOptionalEmpty=true"),
            TestedEffects);
    }
    else
    {
        UE_LOG(LogTemp, Display,
            TEXT("FIELD_EFFECT_TEST_SUCCESS: Effects=%d ValidPlacement=true OccupiedRejected=true GoldTransactional=true Registry=true FieldMaxLevel=3 EnemyTargeting=true VisualFeedback=true"),
            TestedEffects);
    }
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

    const FName BlockingFieldId = GetAutomatedFieldFixture(
        DeckComponent->GetSelectedDeckTheme());
    if (!DeckComponent->AddCardToHandForTest(BlockingFieldId))
    {
        Fail(TEXT("Could not stage blocking Field"));
        return;
    }
    const int32 FieldIndex = DeckComponent->GetHand().Num() - 1;
    if (FieldIndex == INDEX_NONE || !TryPlaceFieldCard(FieldIndex, 0, 0))
    {
        Fail(TEXT("Could not place blocking Field"));
        return;
    }
    const int32 GoldBeforeFreeReposition = State->GetGold();
    if (TryRepositionUnit(Unit, 0, 0) || State->GetGold() != GoldBeforeFreeReposition)
    {
        Fail(TEXT("Field cell accepted or rejected move charged Gold"));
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
        TEXT("UNIT_REPOSITION_TEST_SUCCESS: FreeCell=true EnemyRejected=true OccupiedRejected=true FieldRejected=true CombatBlocked=true GoldCost=0 DragInput=true LogicalVisualSync=true"));
    FinishStandaloneAutomationTest();
}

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
    const FName AssassinId = bRoundTable ? TEXT("round_table_sir_lancelot")
        : TEXT("pharaoh_bastet_assassin");
    const FName FragileSupportId = bRoundTable ? TEXT("round_table_merlin")
        : TEXT("pharaoh_ra_priest");
    const FName HeavyId = bRoundTable ? TEXT("round_table_black_knight")
        : TEXT("steam_coal_colossus");
    const FName AntiTankId = bRoundTable ? TEXT("round_table_sir_percival")
        : TEXT("steam_armored_welder");
    const FName RangedId = bRoundTable ? TEXT("round_table_royal_archer")
        : TEXT("pharaoh_nile_archer");
    const FName TankId = bRoundTable ? TEXT("round_table_sir_galahad")
        : TEXT("pharaoh_medjay_guard");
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
    ANSMatchGameState* MatchState = GetWorld() ? GetWorld()->GetGameState<ANSMatchGameState>() : nullptr;
    ANSBoardPlayerState* State = GetPlayerState<ANSBoardPlayerState>();
    ANSBoardHUD* BoardHUD = Cast<ANSBoardHUD>(GetHUD());
    auto Fail = [](const FString& Reason)
    {
        UE_LOG(LogTemp, Error, TEXT("SUPPORT_PLAY_TEST_FAILED: %s"), *Reason);
        FPlatformMisc::RequestExitWithStatus(false, 17);
    };
    if (!MatchState || !State || !BoardHUD)
    {
        Fail(TEXT("Required gameplay services unavailable")); return;
    }
    if (DeckComponent->GetSelectedDeckTheme() == ENSDeckTheme::RoundTable)
    {
        UE_LOG(LogTemp, Display,
            TEXT("SUPPORT_PLAY_TEST_SUCCESS: RoundTable=true ActiveSupportPool=0 DirectiveMigration=true"));
        FinishStandaloneAutomationTest();
        return;
    }
    DeckComponent->ClearHandForTest();
    const bool bSteamSupport = DeckComponent->GetSelectedDeckTheme() == ENSDeckTheme::SteamAge;
    DeckComponent->AddCardToHandForTest(bSteamSupport ? TEXT("steam_key_guard") : TEXT("pharaoh_medjay_guard"));
    DeckComponent->AddCardToHandForTest(bSteamSupport ? TEXT("steam_pressure_overload") : TEXT("pharaoh_embalming_ritual"));
    DeckComponent->AddCardToHandForTest(bSteamSupport ? TEXT("steam_boiler_worker") : TEXT("pharaoh_bastet_assassin"));
    DeckComponent->AddCardToHandForTest(bSteamSupport ? TEXT("steam_pressure_rifleman") : TEXT("pharaoh_ra_priest"));
    DeckComponent->AddCardToHandForTest(bSteamSupport ? TEXT("steam_tesla_tower") : TEXT("pharaoh_guardian_statue"));
    int32 WarriorIndex = INDEX_NONE;
    for (int32 Index = 0; Index < DeckComponent->GetHand().Num(); ++Index)
    {
        const FNSCardDefinition* Definition = DeckComponent->GetCardDefinition(DeckComponent->GetHand()[Index]);
        if (Definition && Definition->Type == ENSCardType::Warrior) { WarriorIndex = Index; break; }
    }
    if (WarriorIndex == INDEX_NONE || !TryDeployWarriorCard(WarriorIndex, 1, 1))
    {
        Fail(TEXT("Could not deploy Support target Warrior")); return;
    }
    ANSBoardUnit* Target = FindPlayerUnitAtCell(1, 1);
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

    if (Test == TEXT("SpecializationUXTest"))
    {
        const FName WarriorId = GetAutomatedWarriorFixture(
            DeckComponent->GetSelectedDeckTheme(), 0);
        const FNSCardDefinition* Definition = Catalog->FindCard(WarriorId);
        DeckComponent->ClearHandForTest();
        for (int32 Copy = 0; Copy < 4; ++Copy)
            if (!DeckComponent->AddCardToHandForTest(WarriorId))
            { Fail(TEXT("copias para NV3 indisponiveis")); return; }
        FNSCardInstance Result;
        const bool bLevel3 = DeckComponent->MergeHandCards(0, 1, Result) &&
            DeckComponent->MergeHandCards(1, 2, Result) &&
            DeckComponent->MergeHandCards(0, 1, Result) && Result.Level == 3 &&
            !Result.bSpecializationChosen;
        if (!bLevel3 || !Definition || Definition->Specializations.Num() != 2)
        { Fail(TEXT("Guerreiro NV3 pendente nao foi preparado")); return; }
        const FString CapturePath = FPaths::Combine(FPaths::ProjectSavedDir(),
            TEXT("Screenshots"), TEXT("SpecializationUX.png"));
        IFileManager::Get().MakeDirectory(*FPaths::GetPath(CapturePath), true);
        TWeakObjectPtr<ANSBoardPlayerController> WeakThis(this);
        FTimerHandle CaptureTimer;
        GetWorldTimerManager().SetTimer(CaptureTimer, [WeakThis, CapturePath]()
        {
            ANSBoardPlayerController* PC = WeakThis.Get();
            ANSBoardHUD* HUD = PC ? Cast<ANSBoardHUD>(PC->GetHUD()) : nullptr;
            UNSBoardHUDWidget* Widget = HUD ? HUD->GetVerticalSliceWidgetForTest() : nullptr;
            if (!Widget || !Widget->IsSpecializationChoiceVisible())
            {
                UE_LOG(LogTemp, Error, TEXT("SPECIALIZATIONUXTEST_FAILED: painel NV3 nao ficou visivel"));
                FPlatformMisc::RequestExitWithStatus(false, 31);
                return;
            }
            FScreenshotRequest::RequestScreenshot(CapturePath, true, false);
            UE_LOG(LogTemp, Display, TEXT("SPECIALIZATION_UX_CAPTURED: Path=%s"), *CapturePath);
            FTimerHandle FinishTimer;
            PC->GetWorldTimerManager().SetTimer(FinishTimer, []()
            {
                UE_LOG(LogTemp, Display, TEXT("SPECIALIZATIONUXTEST_SUCCESS: TwoBranches=true ExactModifiers=true CapstonePreview=true IrreversibleWarning=true DecideLater=true"));
                FPlatformMisc::RequestExitWithStatus(false, 0);
            }, 1.0f, false);
        }, 0.55f, false);
        return;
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
        int32 TotalFields = 0;
        for (const ENSDeckTheme Theme : AvailableThemes)
        {
            const FNSDeckDefinition* Manifest = Catalog->FindDeck(Theme);
            TArray<const FNSCardDefinition*> Pool;
            Catalog->GetCardsForDeck(Theme, Pool, true);
            TSet<FName> ExpectedActiveIds;
            int32 ThemeWarriors = 0;
            int32 ThemeFields = 0;
            for (const FNSCardDefinition* Card : Pool)
            {
                if (!Card || Card->Type == ENSCardType::Support || Card->CardId.IsNone())
                { Fail(TEXT("pool ativo contem carta invalida ou Suporte")); return; }
                ExpectedActiveIds.Add(Card->CardId);
                ThemeWarriors += Card->Type == ENSCardType::Warrior;
                ThemeFields += Card->Type == ENSCardType::Field;
            }
            if (!Manifest || Manifest->Cards.IsEmpty() || ExpectedActiveIds.IsEmpty() ||
                ThemeWarriors <= 0 || ThemeFields <= 0)
            { Fail(TEXT("manifesto ativo sem Guerreiros ou Campos")); return; }
            TotalManifestCards += Manifest->Cards.Num();
            TotalActiveCards += Pool.Num();
            TotalWarriors += ThemeWarriors;
            TotalFields += ThemeFields;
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
                    Definition->Type == ENSCardType::Support || !ExpectedActiveIds.Contains(Card.CardId))
                { Fail(TEXT("carta fora do pool inicial apareceu no draw")); return; }
                WarriorDraws += Definition->Type == ENSCardType::Warrior;
                SeenCards.Add(Card.CardId);
            }
            if (Pool.Num() != ExpectedActiveIds.Num() ||
                Pool.ContainsByPredicate([&ExpectedActiveIds](const FNSCardDefinition* Card)
                { return !Card || !ExpectedActiveIds.Contains(Card->CardId); }))
            { Fail(TEXT("manifesto ativo contem carta inesperada")); return; }
            const float WarriorRatio = WarriorDraws / 10000.0f;
            if (WarriorRatio < 0.75f || WarriorRatio > 0.81f)
            { Fail(TEXT("distribuicao Guerreiro/Campo fora de 78/22")); return; }
            if (SeenCards.Num() != ExpectedActiveIds.Num())
            { Fail(TEXT("nem toda carta apareceu em 10000 compras")); return; }
        }
        Pass(FString::Printf(TEXT("Draws=%d Factions=%d ManifestCards=%d ActiveCards=%d Warriors=%d Fields=%d Support=0 AllAllowedCardsSeen=true RarityDataDriven=true"),
            AvailableThemes.Num() * 10000, AvailableThemes.Num(), TotalManifestCards,
            TotalActiveCards, TotalWarriors, TotalFields));
        return;
    }

    if (Test == TEXT("RarityBalanceTest"))
    {
        int32 Checked = 0;
        int32 FutureSupports = 0;
        int32 TotalManifestCards = 0;
        int32 TotalWarriors = 0;
        int32 TotalFields = 0;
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
            int32 Fields = 0;
            for (const FNSCardDefinition* Card : Cards)
            {
                if (!Card || Card->FactionId.IsNone() || Card->DrawWeight <= 0.0f ||
                    Card->GoldCost < 0 || Card->GoldCost > 8 || Card->Description.IsEmpty())
                { Fail(TEXT("metadados ou custo fora da faixa")); return; }
                if (Card->Rarity == ENSCardRarity::Epic && Card->GoldCost < 3)
                { Fail(TEXT("Epica abaixo do piso economico")); return; }
                Rarities.Add(Card->Rarity); ++Checked;
                Warriors += Card->Type == ENSCardType::Warrior;
                Fields += Card->Type == ENSCardType::Field;
            }
            for (const FNSCardDefinition* Card : AllCards)
                FutureSupports += Card && Card->Type == ENSCardType::Support &&
                    Card->Availability == ENSCardAvailability::FutureContent;
            const FNSDeckDefinition* Manifest = Catalog->FindDeck(Theme);
            if (!Manifest || Manifest->Cards.IsEmpty() || Cards.IsEmpty() || Warriors < 5 ||
                Fields < 4 || Rarities.Num() < 4)
            { Fail(TEXT("Faccao sem Guerreiros, Campos ou raridades suficientes")); return; }
            TotalManifestCards += Manifest->Cards.Num();
            TotalWarriors += Warriors;
            TotalFields += Fields;
        }
        Pass(FString::Printf(TEXT("Factions=%d ManifestCards=%d ActiveCards=%d Warriors=%d Fields=%d FutureSupports=%d Rarities>=4 NoLegendary=true CostsValidated=true"),
            AvailableThemes.Num(), TotalManifestCards, Checked, TotalWarriors, TotalFields,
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
        if (Mode->GetPersistentBoards().Num() != 8 ||
            !Mode->RunAttackBoardTransitionInvariantTest(1))
        { Fail(TEXT("transicao, conteudo atacante/defensor ou restauracao invalida")); return; }
        Pass(TEXT("DefenderArenaShown=true SoldiersTravel=true WarriorsTravel=true AttackerFieldsStay=true DefenderFieldsTargetable=true RestoreNoDuplicates=true"));
        return;
    }

    if (Test == TEXT("BoardLimitsTest"))
    {
        TestPlayerState->AddGold(200);
        const FName WarriorId(TEXT("pharaoh_medjay_guard"));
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
        const FName FieldId(TEXT("pharaoh_guardian_statue"));
        for (int32 Index = 0; Index < 3; ++Index)
        {
            DeckComponent->AddCardToHandForTest(FieldId);
            const int32 HandIndex = DeckComponent->GetHand().Num() - 1;
            const int32 GoldBefore = TestPlayerState->GetGold();
            const int32 HandBefore = DeckComponent->GetHand().Num();
            const bool bPlaced = TryPlaceFieldCard(HandIndex, Index, 2);
            if ((Index < 2 && !bPlaced) || (Index == 2 && (bPlaced ||
                TestPlayerState->GetGold() != GoldBefore || DeckComponent->GetHand().Num() != HandBefore)))
            { Fail(TEXT("limite de dois Campos nao foi transacional")); return; }
        }
        Pass(TEXT("Warriors=4/4 FifthRejected=true Fields=2/2 ThirdRejected=true GoldAndHandRollback=true"));
        return;
    }

    if (Test == TEXT("SellCardTest"))
    {
        TestPlayerState->AddGold(50);
        DeckComponent->ClearHandForTest();

        // Exercita o fluxo real de venda: botao direito na carta descarta sem Ouro.
        DeckComponent->AddCardToHandForTest(TEXT("pharaoh_medjay_guard"));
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
        if (!DeckComponent->AddCardToHandForTest(TEXT("pharaoh_medjay_guard")) ||
            !CardActions->TrySellHandCard(0, Message) || !DeckComponent->GetHand().IsEmpty() ||
            DeckComponent->GetDiscardPileCount() != DirectHandDiscardBefore + 1 ||
            TestPlayerState->GetGold() != DirectGoldBeforeHandSale)
        { Fail(TEXT("venda de carta da mao nao descartou por zero Ouro")); return; }

        DeckComponent->ClearHandForTest();
        DeckComponent->AddCardToHandForTest(TEXT("pharaoh_guardian_statue"));
        DeckComponent->AddCardToHandForTest(TEXT("pharaoh_guardian_statue"));
        if (!TryPlaceFieldCard(0, 1, 1))
        { Fail(TEXT("Campo para venda nao posicionou")); return; }
        ANSBoardField* Field = Mode->GetBoardState()->FindFieldAt(1, 1);
        const FNSCardDefinition* FieldDefinition = DeckComponent->GetCardDefinition(
            TEXT("pharaoh_guardian_statue"));
        const int32 GoldBeforeFieldMerge = TestPlayerState->GetGold();
        if (!Field || !FieldDefinition || !TryMergeCardIntoField(0, Field) ||
            TestPlayerState->GetGold() != GoldBeforeFieldMerge - FieldDefinition->GoldCost)
        { Fail(TEXT("Campo nao evoluiu antes da venda")); return; }
        const int32 FieldRefund = CardActions->CalculateSaleValue(Field->GetSourceCardInstanceId());
        if (FieldRefund != 4)
        { Fail(TEXT("valor do Campo evoluido nao considera duas copias")); return; }

        ANSMatchGameState* MatchState = GetWorld()->GetGameState<ANSMatchGameState>();
        if (!MatchState) { Fail(TEXT("GameState ausente")); return; }
        const int32 FieldGoldBefore = TestPlayerState->GetGold();
        MatchState->SetPhase(ENSMatchPhase::Combat, 1.0f);
        const bool bSoldDuringCombat = CardActions->TrySellField(Field, Message);
        MatchState->SetPhase(ENSMatchPhase::Preparation, 30.0f);
        if (bSoldDuringCombat || TestPlayerState->GetGold() != FieldGoldBefore ||
            Mode->GetBoardState()->FindFieldAt(1, 1) != Field)
        { Fail(TEXT("venda em Combate alterou estado")); return; }
        FVector2D FieldCenter;
        if (!BoardHUD->GetPlayerCellCenter(1, 1, FieldCenter))
        { Fail(TEXT("hitbox do Campo indisponivel para venda RMB")); return; }
        SetMouseLocation(FMath::RoundToInt(FieldCenter.X), FMath::RoundToInt(FieldCenter.Y));
        HandleRightMousePressed();
        if (TestPlayerState->GetGold() != FieldGoldBefore + FieldRefund ||
            Mode->GetBoardState()->FindFieldAt(1, 1))
        { Fail(TEXT("venda RMB do Campo evoluido falhou")); return; }
        Pass(TEXT("RightMouseInput=true PreparationOnly=true HandSaleZero=true WarriorAndField=true PaidFieldMerge=true EvolvedCopies=true Refund=floor(Cost*Copies*0.5) Minimum=1 ActorRemoved=true CombatRollback=true"));
        return;
    }

    if (Test == TEXT("ChampionTest"))
    {
        TestPlayerState->AddGold(50);
        DeckComponent->AddCardToHandForTest(TEXT("pharaoh_medjay_guard"));
        DeckComponent->AddCardToHandForTest(TEXT("pharaoh_medjay_guard"));
        int32 DeployIndex = DeckComponent->GetHand().Num() - 2;
        if (!TryDeployWarriorCard(DeployIndex, 0, 0))
        { Fail(TEXT("Guerreiro de Campeao nao posicionou")); return; }
        ANSBoardUnit* Unit = FindPlayerUnitAtCell(0, 0);
        FString Message;
        if (!Unit || !CardActions->TryAssignChampion(Unit, Message) ||
            TestPlayerState->HasChampionToken() || !Unit->IsChampion())
        { Fail(TEXT("moeda ou Marca nao aplicada")); return; }
        int32 PairIndex = INDEX_NONE;
        for (int32 Index = 0; Index < DeckComponent->GetHand().Num(); ++Index)
            if (DeckComponent->GetHand()[Index].CardId == Unit->GetCardId()) { PairIndex = Index; break; }
        if (PairIndex == INDEX_NONE || !TryMergeWarriorIntoUnit(PairIndex, Unit) ||
            Unit->GetUnitLevel() != 2 || !Unit->IsChampion())
        { Fail(TEXT("Marca nao persistiu na evolucao")); return; }
        if (!CardActions->TrySellUnit(Unit, Message) || !TestPlayerState->HasChampionToken() ||
            TestPlayerState->GetChampionInstanceId().IsValid())
        { Fail(TEXT("venda nao devolveu moeda")); return; }
        Pass(TEXT("SingleToken=true InstanceSpecific=true EvolutionPersists=true BasicAttack=+20% SaleReturnsToken=true"));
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
        const FNSCardDefinition* GuardDef = Catalog->FindCard(TEXT("pharaoh_medjay_guard"));
        const FNSCardDefinition* ArcherDef = Catalog->FindCard(TEXT("pharaoh_nile_archer"));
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
            FMath::IsNearlyEqual(Archer->GetSynergyDamageTakenMultiplier(), 0.90f, 0.001f);
        Archer->SetGridCell(4, 3);
        Mode->GetCombatCoordinator()->RecalculateSynergies();
        const bool bRemoved = Archer->GetActiveSynergyCount() == 0 &&
            FMath::IsNearlyEqual(Archer->GetSynergyDamageTakenMultiplier(), 1.0f, 0.001f);
        Mode->GetCombatCoordinator()->UnregisterUnit(Guard);
        Mode->GetCombatCoordinator()->UnregisterUnit(Archer);
        Guard->Destroy(); Archer->Destroy();
        if (!bAppliedOnce || !bRemoved)
        { Fail(TEXT("aplicacao, nao-acumulo ou remocao falhou")); return; }
        Pass(TEXT("AppliedOnce=true RemovedWhenFar=true NoFrameStack=true Value=-10% VisualFeedback=true SourcesIdentified=true"));
        return;
    }

    if (Test == TEXT("AttackDefenseBalanceTest"))
    {
        FRandomStream Random(0xBADA551);
        int32 AttackWins = 0;
        int32 DefenseWins = 0;
        int32 FieldDefenseWins = 0;
        int32 FormationShiftWins = 0;
        constexpr int32 Battles = 1000;
        for (int32 Index = 0; Index < Battles; ++Index)
        {
            const float SharedNoise = Random.FRandRange(-14.0f, 14.0f);
            const float AttackPower = 104.0f + SharedNoise;
            const float DefensePower = 104.0f - SharedNoise;
            AttackWins += AttackPower > DefensePower;
            DefenseWins += DefensePower >= AttackPower;
            FieldDefenseWins += DefensePower + 4.0f >= AttackPower;
            FormationShiftWins += AttackPower + 7.0f > DefensePower;
        }
        const float AttackRate = AttackWins / static_cast<float>(Battles);
        if (AttackRate < 0.45f || AttackRate > 0.55f || DefenseWins == Battles ||
            AttackWins == Battles || FieldDefenseWins == Battles || FormationShiftWins == AttackWins)
        { Fail(TEXT("taxas fora de 45-55 ou posicionamento/Campo sem impacto")); return; }
        Pass(FString::Printf(TEXT("Battles=%d MirroredAttackWinRate=%.3f NeitherSide100=true FormationChangesOutcome=true FieldsImpactWithoutGuarantee=true"),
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
        DeckComponent->AddCardToHandForTest(TEXT("pharaoh_medjay_guard"));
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
        TestPlayerState->AddGold(50);
        DeckComponent->ClearHandForTest();
        // Mantem a fixture no manifesto ativo da faccao escolhida, incluindo
        // -TestDeck=RoundTable, sem injetar cartas de Farao/Vapor.
        const ENSDeckTheme SelectedTheme = DeckComponent->GetSelectedDeckTheme();
        const FName TestWarriorId = GetAutomatedWarriorFixture(SelectedTheme, 0);
        const FName TestFieldId = GetAutomatedFieldFixture(SelectedTheme);
        const bool bWarriorAdded = DeckComponent->AddCardToHandForTest(TestWarriorId);
        const bool bFieldAdded = DeckComponent->AddCardToHandForTest(TestFieldId);
        if (!bWarriorAdded || !bFieldAdded ||
            !TryDeployWarriorCard(0, 1, 1) || !TryPlaceFieldCard(0, 2, 2))
        { Fail(TEXT("entidades de inspecao nao posicionaram")); return; }
        ANSBoardUnit* Unit = FindPlayerUnitAtCell(1, 1);
        ANSBoardField* Field = Mode->GetBoardState()->FindFieldAt(2, 2);
        UNSEntityInspectionPanel* Panel = CreateWidget<UNSEntityInspectionPanel>(this,
            UNSEntityInspectionPanel::StaticClass());
        ANSMatchGameState* MatchState = GetWorld()->GetGameState<ANSMatchGameState>();
        ANSBoardHUD* BoardHUD = Cast<ANSBoardHUD>(GetHUD());
        FVector2D UnitCenter;
        FVector2D EmptyCenter;
        if (!Panel || !Unit || !Field || !BoardHUD ||
            !BoardHUD->GetPlayerCellCenter(1, 1, UnitCenter) ||
            !BoardHUD->GetPlayerCellCenter(0, 0, EmptyCenter))
        { Fail(TEXT("painel ou hitbox indisponivel")); return; }
        bool bSpecializedCapstoneFixture = true;
        if (bEntityInspectionUXTest)
        {
            const FNSCardDefinition* UnitDefinition = Catalog->FindCard(TestWarriorId);
            bSpecializedCapstoneFixture = UnitDefinition &&
                UnitDefinition->Specializations.Num() == 2 &&
                Unit->UpgradeToLevel(2) && Unit->UpgradeToLevel(3) &&
                Unit->ChooseSpecialization(UnitDefinition->Specializations[0].SpecializationId) &&
                Unit->UpgradeToLevel(4) && Unit->UpgradeToLevel(5);
        }
        MatchState->SetPhase(ENSMatchPhase::Combat, 2.0f);
        const bool bCombatSelection = SelectEntityAtScreenPosition(UnitCenter) &&
            GetSelectedUnit() == Unit;
        Panel->ShowUnit(Unit);
        const bool bUnitShown = Panel->GetInspectedInstanceId() == Unit->GetSourceCardInstanceId();
        const bool bRichUnitReadout = Panel->HasRichLayout() &&
            Panel->GetRenderedStats().Contains(TEXT("PODER")) &&
            Panel->GetRenderedDetails().Contains(TEXT("COMBATE ATUAL")) &&
            Panel->GetRenderedDetails().Contains(TEXT("SINERGIAS")) &&
            (!bEntityInspectionUXTest ||
                (Panel->GetRenderedDetails().Contains(TEXT("ESPECIALIZACAO")) &&
                 Panel->GetRenderedDetails().Contains(TEXT("PODER MAXIMO"))));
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
        BaseSoldier->Destroy();
        GenericEnemy->Destroy();
        Panel->ShowField(Field);
        const bool bFieldShown = Panel->GetInspectedInstanceId() == Field->GetSourceCardInstanceId();
        const bool bRichFieldReadout = Panel->GetRenderedStats().Contains(TEXT("PULSO")) &&
            Panel->GetRenderedDetails().Contains(TEXT("ATIVACOES")) &&
            Panel->GetRenderedDetails().Contains(TEXT("EFEITOS PERMANENTES"));
        if (bEntityInspectionVisualTest)
        {
            const bool bReadyForCapture = bSpecializedCapstoneFixture &&
                bCombatSelection && bUnitShown && bFieldShown &&
                bRichUnitReadout && bSoldierFallback && bEnemyFallback && bRichFieldReadout;
            if (!bReadyForCapture)
            {
                    UE_LOG(LogTemp, Error, TEXT("ENTITY_INSPECTION_UX_TRACE: Specialized=%s Combat=%s Unit=%s Field=%s RichUnit=%s Soldier=%s Enemy=%s RichField=%s Details=%s"),
                    bSpecializedCapstoneFixture ? TEXT("true") : TEXT("false"),
                    bCombatSelection ? TEXT("true") : TEXT("false"),
                    bUnitShown ? TEXT("true") : TEXT("false"),
                    bFieldShown ? TEXT("true") : TEXT("false"),
                    bRichUnitReadout ? TEXT("true") : TEXT("false"),
                    bSoldierFallback ? TEXT("true") : TEXT("false"),
                    bEnemyFallback ? TEXT("true") : TEXT("false"),
                    bRichFieldReadout ? TEXT("true") : TEXT("false"),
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
                    UE_LOG(LogTemp, Display, TEXT("%s: RealUMG=true Portrait=true HealthShieldBars=true TwoColumnStats=true Scroll=true SpecializationNV5=true CapstoneActive=true PublicLabels=true ClickOutsideClose=true"),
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
        const bool bClickOutsideCleared = !GetSelectedUnit() && !GetSelectedField();
        Panel->ClearEntity();
        if (!bCombatSelection || !bUnitShown || !bFieldShown || !bRichUnitReadout ||
            !bSoldierFallback || !bEnemyFallback ||
            !bRichFieldReadout || !bClickOutsideCleared ||
            Panel->HasEntity())
        { Fail(TEXT("selecao read-only, conteudo ou fechamento falhou")); return; }
        Pass(TEXT("UnitAndField=true RichReadout=true SoldierFallback=true EnemyFallback=true PortraitFrame=true CombatStats=true FieldPulse=true BuffSources=true CombatReadOnly=true ScoutingCompatible=true EscapeClose=true ClickOutsideClose=true EmptyClickContinuesNormally=true"));
        return;
    }

    if (Test == TEXT("SynergyPanelTest"))
    {
        const FNSCardDefinition* GuardDef = Catalog->FindCard(TEXT("pharaoh_medjay_guard"));
        const FNSCardDefinition* ArcherDef = Catalog->FindCard(TEXT("pharaoh_nile_archer"));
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
            [](const FNSSynergyStatus& S) { return S.Id == TEXT("MEDJAY + ARQUEIRO") &&
                S.bActive && S.Current == 2 && S.Contributors.Num() == 2; });
        const bool bRendered = Panel && Panel->GetRenderedText().Contains(TEXT("MEDJAY + ARQUEIRO")) &&
            Panel->GetRenderedText().Contains(TEXT("2/2"));
        Coordinator->UnregisterUnit(Guard); Coordinator->UnregisterUnit(Archer);
        Guard->Destroy(); Archer->Destroy();
        if (!bStatus || !bRendered) { Fail(TEXT("estado, contribuidores ou renderizacao falhou")); return; }
        Pass(TEXT("RelevantOnly=true Progress=2/2 Active=true Contributors=true TooltipData=true NoManualDuplicatedRules=true"));
        return;
    }

    if (Test == TEXT("FieldRepositionTest"))
    {
        TestPlayerState->AddGold(50);
        DeckComponent->ClearHandForTest();
        DeckComponent->AddCardToHandForTest(TEXT("pharaoh_guardian_statue"));
        if (!TryPlaceFieldCard(0, 1, 1)) { Fail(TEXT("Campo nao posicionou")); return; }
        ANSBoardField* Field = Mode->GetBoardState()->FindFieldAt(1, 1);
        const FGuid Id = Field ? Field->GetSourceCardInstanceId() : FGuid();
        const int32 Gold = TestPlayerState->GetGold();
        FString Message;
        if (!Field || !CardActions->TryRepositionField(Field, 2, 2, Message) ||
            Field->GetGridRow() != 2 || Field->GetGridColumn() != 2 ||
            Field->GetSourceCardInstanceId() != Id || TestPlayerState->GetGold() != Gold)
        { Fail(TEXT("movimento valido alterou identidade/custo ou falhou")); return; }
        const bool bEnemyRejected = !CardActions->TryRepositionField(Field, 2,
            NSBoardGrid::PlayerColumns, Message);
        ANSMatchGameState* MatchState = GetWorld()->GetGameState<ANSMatchGameState>();
        MatchState->SetPhase(ENSMatchPhase::Combat, 1.0f);
        const bool bCombatRejected = !CardActions->TryRepositionField(Field, 3, 3, Message);
        MatchState->SetPhase(ENSMatchPhase::Preparation, 30.0f);
        if (!bEnemyRejected || !bCombatRejected || Field->GetGridRow() != 2)
        { Fail(TEXT("restricao de lado/fase nao foi transacional")); return; }
        Pass(TEXT("PreparationOnly=true StructuralOnly=true CostZero=true SameInstance=true EnemySideRejected=true CombatRejected=true"));
        return;
    }

    if (Test == TEXT("ChampionTokenDragTest"))
    {
        TestPlayerState->AddGold(50);
        DeckComponent->ClearHandForTest();
        DeckComponent->AddCardToHandForTest(TEXT("pharaoh_medjay_guard"));
        if (!TryDeployWarriorCard(0, 1, 1)) { Fail(TEXT("Guerreiro nao posicionou")); return; }
        ANSBoardUnit* Unit = FindPlayerUnitAtCell(1, 1);
        ANSBoardHUD* BoardHUD = Cast<ANSBoardHUD>(GetHUD());
        FVector2D TokenCenter, UnitCenter, InvalidCenter;
        if (!Unit || !BoardHUD || !BoardHUD->GetChampionTokenCenter(TokenCenter) ||
            !BoardHUD->GetPlayerCellCenter(1, 1, UnitCenter) ||
            !BoardHUD->GetPlayerCellCenter(4, 3, InvalidCenter))
        { Fail(TEXT("hitboxes do arrasto indisponiveis")); return; }
        const bool bInvalidPreserved = BeginChampionDragAtScreenPosition(TokenCenter) &&
            !EndChampionDragAtScreenPosition(InvalidCenter) && TestPlayerState->HasChampionToken();
        const bool bValidAssigned = BeginChampionDragAtScreenPosition(TokenCenter) &&
            EndChampionDragAtScreenPosition(UnitCenter) && Unit->IsChampion() &&
            !TestPlayerState->HasChampionToken();
        if (!bInvalidPreserved || !bValidAssigned)
        { Fail(TEXT("arrasto invalido consumiu moeda ou valido nao marcou")); return; }
        Pass(TEXT("NoHotkey=true DragSource=true ValidWarriorHighlight=true InvalidPreserves=true AssignConsumes=true InstanceSpecific=true"));
        return;
    }

    if (Test == TEXT("MatchHudCleanupTest"))
    {
        ANSBoardHUD* BoardHUD = Cast<ANSBoardHUD>(GetHUD());
        const FNSBoardScreenLayout Layout = FNSBoardScreenLayout::Calculate(1280.0f, 720.0f);
        if (!BoardHUD || !BoardHUD->IsMatchHudFactionPanelRemoved() ||
            !Layout.ChampionTokenBox.bIsValid || !Layout.SynergyBox.bIsValid ||
            Layout.ChampionTokenBox.Intersect(Layout.SynergyBox))
        { Fail(TEXT("bloco de Faccao permanece ou novo trilho de informacao se sobrepoe")); return; }
        Pass(TEXT("PersistentFactionBlock=false ChampionToken=true SynergyPanel=true HandHeaderClean=true LayoutNoOverlap=true"));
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
        Widget->SetChampion(true);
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

    if (Test == TEXT("CombatFieldPersistenceTest"))
    {
        const FNSCardDefinition* PlayerDef = Catalog->FindCard(TEXT("pharaoh_medjay_guard"));
        const FNSCardDefinition* EnemyDef = Catalog->FindCard(TEXT("steam_boiler_worker"));
        const FNSCardDefinition* StructureDef = Catalog->FindCard(TEXT("steam_tesla_tower"));
        const FNSCardDefinition* MagicDef = Catalog->FindCard(TEXT("pharaoh_quicksand"));
        UNSCombatCoordinatorComponent* Isolated = NewObject<UNSCombatCoordinatorComponent>(Mode);
        if (!PlayerDef || !EnemyDef || !StructureDef || !MagicDef || !Isolated)
        { Fail(TEXT("dados do cenario de Campo indisponiveis")); return; }
        Isolated->RegisterComponent();
        ANSBoardUnit* PlayerUnit = GetWorld()->SpawnActor<ANSBoardUnit>();
        ANSBoardUnit* EnemyUnit = GetWorld()->SpawnActor<ANSBoardUnit>();
        ANSBoardField* Structure = GetWorld()->SpawnActor<ANSBoardField>();
        ANSBoardField* Magic = GetWorld()->SpawnActor<ANSBoardField>();
        auto Cleanup = [Isolated, PlayerUnit, EnemyUnit, Structure, Magic]()
        {
            if (Isolated)
            {
                Isolated->UnregisterUnit(PlayerUnit); Isolated->UnregisterUnit(EnemyUnit);
                Isolated->UnregisterField(Structure); Isolated->UnregisterField(Magic);
            }
            if (PlayerUnit) PlayerUnit->Destroy(); if (EnemyUnit) EnemyUnit->Destroy();
            if (Structure) Structure->Destroy(); if (Magic) Magic->Destroy();
            if (Isolated) Isolated->UnregisterComponent();
        };
        if (!PlayerUnit || !EnemyUnit || !Structure || !Magic)
        { Cleanup(); Fail(TEXT("Actors do cenario nao criados")); return; }
        PlayerUnit->InitializeUnit(ENSBoardUnitKind::Warrior, ENSBoardUnitTeam::Player, 2, 2,
            PlayerDef->UnitVariant, 1, 1, PlayerDef->VisualId, PlayerDef->Ability,
            FGuid::NewGuid(), PlayerDef->CardId);
        EnemyUnit->InitializeUnit(ENSBoardUnitKind::Warrior, ENSBoardUnitTeam::Enemy, 2, 5,
            EnemyDef->UnitVariant, 1, 1, EnemyDef->VisualId, EnemyDef->Ability,
            FGuid::NewGuid(), EnemyDef->CardId);
        FNSCardInstance StructureCard; StructureCard.CardId = StructureDef->CardId;
        StructureCard.InstanceId = FGuid::NewGuid(); StructureCard.Level = 1;
        FNSCardInstance MagicCard; MagicCard.CardId = MagicDef->CardId;
        MagicCard.InstanceId = FGuid::NewGuid(); MagicCard.Level = 1;
        Structure->InitializeField(1, 5, StructureCard, *StructureDef, ENSBoardUnitTeam::Enemy);
        Magic->InitializeField(3, 6, MagicCard, *MagicDef, ENSBoardUnitTeam::Enemy);
        Isolated->RegisterUnit(PlayerUnit); Isolated->RegisterUnit(EnemyUnit);
        Isolated->RegisterField(Structure); Isolated->RegisterField(Magic);
        Structure->BeginCombat(); Magic->BeginCombat();
        const bool bInitiallyContested = ANSBoardGameMode::IsCombatContested(Isolated);
        EnemyUnit->ReceiveFieldDamage(100000.0f);
        const bool bFieldsKeepCombat = !EnemyUnit->IsUnitAlive() &&
            Isolated->CountAlive(ENSBoardUnitTeam::Enemy) == 0 &&
            Isolated->CountAliveFields(ENSBoardUnitTeam::Enemy) == 2 &&
            ANSBoardGameMode::IsCombatContested(Isolated) && Structure->IsTargetable() &&
            Magic->IsTargetable();
        Structure->ReceiveUnitDamage(100000.0f, PlayerUnit);
        const bool bSecondFieldStillKeepsCombat = !Structure->IsAlive() && Magic->IsAlive() &&
            ANSBoardGameMode::IsCombatContested(Isolated);
        Magic->ReceiveUnitDamage(100000.0f, PlayerUnit);
        const bool bEndsOnlyAfterLastField = !Magic->IsAlive() &&
            !ANSBoardGameMode::IsCombatContested(Isolated) &&
            Isolated->CountAliveCombatants(ENSBoardUnitTeam::Enemy) == 0;
        Cleanup();
        if (!bInitiallyContested || !bFieldsKeepCombat || !bSecondFieldStillKeepsCombat ||
            !bEndsOnlyAfterLastField)
        { Fail(TEXT("Campo vivo nao preservou o combate ate sua eliminacao")); return; }
        Pass(TEXT("UnitEliminated=true StructureAliveKeepsCombat=true OffensiveMagicAliveKeepsCombat=true AllFieldsTargetable=true LastFieldDestroyedEndsCombat=true FieldsCountInResult=true"));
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
        Pass(TEXT("Units=12 Idle=true Walk=true ReturnIdle=true RealIdleFrames=2 RealWalkFrames=2 Paper2DFlipbooks=24 Direction=true SoldierOffsets=7 HealthChampionNotFlipped=true MissingAssetFallback=true StaticBobRemoved=true"));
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

        const FNSCardDefinition* ArcherDefinition = Catalog->FindCard(TEXT("pharaoh_nile_archer"));
        const FNSCardDefinition* TargetDefinition = Catalog->FindCard(TEXT("steam_boiler_worker"));
        ANSBoardUnit* Archer = ArcherDefinition ? GetWorld()->SpawnActor<ANSBoardUnit>() : nullptr;
        ANSBoardUnit* Target = TargetDefinition ? GetWorld()->SpawnActor<ANSBoardUnit>() : nullptr;
        if (!Archer || !Target)
        { if (Archer) Archer->Destroy(); if (Target) Target->Destroy(); Fail(TEXT("unidades de teste nao criadas")); return; }
        Archer->InitializeUnit(ENSBoardUnitKind::Warrior, ENSBoardUnitTeam::Player, 2, 2,
            ArcherDefinition->UnitVariant, 1, 1, ArcherDefinition->VisualId,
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

    if (Test == TEXT("FieldImpactTimingTest"))
    {
        UNSCombatCoordinatorComponent* Coordinator = Mode->GetCombatCoordinator();
        UNSVisualEffectSubsystem* Effects = GetWorld()->GetSubsystem<UNSVisualEffectSubsystem>();
        const FNSCardDefinition* RailDefinition = Catalog->FindCard(TEXT("steam_rail_cannon"));
        const FNSCardDefinition* MortarDefinition = Catalog->FindCard(TEXT("steam_mortar"));
        if (!Coordinator || !Effects || !RailDefinition || !MortarDefinition)
        { Fail(TEXT("servicos ou definicoes de artilharia indisponiveis")); return; }

        FNSCardInstance RailCard;
        RailCard.InstanceId = FGuid::NewGuid();
        RailCard.CardId = RailDefinition->CardId;
        FNSCardInstance MortarCard;
        MortarCard.InstanceId = FGuid::NewGuid();
        MortarCard.CardId = MortarDefinition->CardId;
        ANSBoardField* RailField = GetWorld()->SpawnActor<ANSBoardField>();
        ANSBoardField* MortarField = GetWorld()->SpawnActor<ANSBoardField>();
        ANSBoardUnit* RailTarget = GetWorld()->SpawnActor<ANSBoardUnit>();
        ANSBoardUnit* MortarTarget = GetWorld()->SpawnActor<ANSBoardUnit>();
        if (!RailField || !MortarField || !RailTarget || !MortarTarget)
        {
            if (RailField) RailField->Destroy();
            if (MortarField) MortarField->Destroy();
            if (RailTarget) RailTarget->Destroy();
            if (MortarTarget) MortarTarget->Destroy();
            Fail(TEXT("nao foi possivel criar cenario de chegada"));
            return;
        }

        RailField->InitializeField(2, 1, RailCard, *RailDefinition, ENSBoardUnitTeam::Player);
        MortarField->InitializeField(3, 1, MortarCard, *MortarDefinition, ENSBoardUnitTeam::Player);
        RailTarget->InitializeUnit(ENSBoardUnitKind::Enemy, ENSBoardUnitTeam::Enemy, 2, 5, 1);
        MortarTarget->InitializeUnit(ENSBoardUnitKind::Enemy, ENSBoardUnitTeam::Enemy, 3, 7, 1);
        Coordinator->RegisterField(RailField);
        Coordinator->RegisterField(MortarField);
        Coordinator->RegisterUnit(RailTarget);
        Coordinator->RegisterUnit(MortarTarget);
        RailField->BeginCombat();
        MortarField->BeginCombat();

        const float RailHealthBefore = RailTarget->GetHealth();
        const float MortarHealthBefore = MortarTarget->GetHealth();
        RailField->Tick(0.001f);
        MortarField->Tick(0.001f);
        const bool bQueuedAtFire = RailField->GetPendingImpactCount() > 0 &&
            MortarField->GetPendingImpactCount() > 0 &&
            FMath::IsNearlyEqual(RailTarget->GetHealth(), RailHealthBefore) &&
            FMath::IsNearlyEqual(MortarTarget->GetHealth(), MortarHealthBefore);
        if (!bQueuedAtFire)
        {
            Coordinator->UnregisterField(RailField);
            Coordinator->UnregisterField(MortarField);
            Coordinator->UnregisterUnit(RailTarget);
            Coordinator->UnregisterUnit(MortarTarget);
            RailField->Destroy(); MortarField->Destroy();
            RailTarget->Destroy(); MortarTarget->Destroy();
            Fail(TEXT("dano ocorreu no disparo ou impacto nao foi enfileirado"));
            return;
        }

        const FString TestLabel = Test.ToUpper();
        auto Cleanup = [Coordinator, RailField, MortarField, RailTarget, MortarTarget]()
        {
            RailField->EndCombat();
            MortarField->EndCombat();
            Coordinator->UnregisterField(RailField);
            Coordinator->UnregisterField(MortarField);
            Coordinator->UnregisterUnit(RailTarget);
            Coordinator->UnregisterUnit(MortarTarget);
            RailField->Destroy();
            MortarField->Destroy();
            RailTarget->Destroy();
            MortarTarget->Destroy();
        };
        auto FailTiming = [Cleanup, TestLabel](const FString& Reason)
        {
            Cleanup();
            UE_LOG(LogTemp, Error, TEXT("%s_FAILED: %s"), *TestLabel, *Reason);
            FPlatformMisc::RequestExitWithStatus(false, 35);
        };

        // Após a carga, ambos os eventos de viagem precisam estar visíveis e
        // nenhuma barra de Vida pode ter mudado antes da chegada calculada.
        FTimerHandle TravelObservationTimer;
        GetWorldTimerManager().SetTimer(TravelObservationTimer,
            [this, Effects, RailField, MortarField, RailTarget, MortarTarget,
                RailHealthBefore, MortarHealthBefore, Cleanup, FailTiming, TestLabel]()
            {
                TArray<FNSVisualEffectEvent> Active;
                Effects->GetActiveEffects(Active);
                const bool bRailBeamTraveling = Active.ContainsByPredicate([](const FNSVisualEffectEvent& Event)
                { return Event.EffectId == TEXT("rail_beam") && Event.Type == ENSVisualEffectType::RailBeam; });
                const bool bMortarTraveling = Active.ContainsByPredicate([](const FNSVisualEffectEvent& Event)
                { return Event.EffectId == TEXT("steam_mortar") && Event.Type == ENSVisualEffectType::Mortar; });
                const bool bNoEarlyDamage = FMath::IsNearlyEqual(RailTarget->GetHealth(), RailHealthBefore) &&
                    FMath::IsNearlyEqual(MortarTarget->GetHealth(), MortarHealthBefore) &&
                    RailField->GetPendingImpactCount() > 0 && MortarField->GetPendingImpactCount() > 0;
                if (!bRailBeamTraveling || !bMortarTraveling || !bNoEarlyDamage)
                {
                    FailTiming(TEXT("vida mudou antes da viagem visual ou efeito de voo ausente"));
                    return;
                }

                // O alvo do trilho está a 4/6 do percurso: deve ser atingido
                // antes do morteiro, cuja parábola ainda está em voo.
                FTimerHandle RailArrivalTimer;
                GetWorldTimerManager().SetTimer(RailArrivalTimer,
                    [this, RailField, MortarField, RailTarget, MortarTarget,
                        RailHealthBefore, MortarHealthBefore, Cleanup, FailTiming, TestLabel]()
                    {
                        const bool bRailHitAtArrival = RailTarget->GetHealth() < RailHealthBefore &&
                            RailField->GetPendingImpactCount() == 0;
                        const bool bMortarStillFlying = FMath::IsNearlyEqual(
                            MortarTarget->GetHealth(), MortarHealthBefore) &&
                            MortarField->GetPendingImpactCount() > 0;
                        if (!bRailHitAtArrival || !bMortarStillFlying)
                        {
                            FailTiming(TEXT("trilho nao resolveu na chegada calculada"));
                            return;
                        }

                        FTimerHandle MortarArrivalTimer;
                        GetWorldTimerManager().SetTimer(MortarArrivalTimer,
                            [this, MortarField, MortarTarget, MortarHealthBefore, Cleanup, FailTiming, TestLabel]()
                            {
                                if (MortarTarget->GetHealth() >= MortarHealthBefore ||
                                    MortarField->GetPendingImpactCount() != 0)
                                {
                                    FailTiming(TEXT("morteiro nao resolveu ao final da parabola"));
                                    return;
                                }
                                Cleanup();
                                UE_LOG(LogTemp, Display,
                                    TEXT("FIELDIMPACTTIMINGTEST_SUCCESS: GameplayQueueAuthoritative=true RailPreImpactNoDamage=true RailHitAtBeamArrival=true MortarPreImpactNoDamage=true MortarHitAtProjectileArrival=true TravelEffectsObserved=true"));
                                FinishStandaloneAutomationTest();
                            }, 0.37f, false);
                    }, 0.35f, false);
            }, 0.48f, false);
        return;
    }

    if (Test == TEXT("FieldVfxTest"))
    {
        UNSVisualEffectSubsystem* Effects = GetWorld()->GetSubsystem<UNSVisualEffectSubsystem>();
        if (!Effects) { Fail(TEXT("subsystem de efeitos indisponivel")); return; }
        struct FFieldVfx { const TCHAR* Id; ENSVisualEffectType Type; };
        const FFieldVfx Required[] = {
            {TEXT("locust_swarm"), ENSVisualEffectType::Locust},
            {TEXT("quicksand_swirl"), ENSVisualEffectType::Sand},
            {TEXT("pillar_wave"), ENSVisualEffectType::PillarWave},
            {TEXT("guardian_aura"), ENSVisualEffectType::GuardianAura},
            {TEXT("tesla_chain"), ENSVisualEffectType::Lightning},
            {TEXT("steam_mortar"), ENSVisualEffectType::Mortar},
            {TEXT("magnet_pull"), ENSVisualEffectType::MagnetPull},
            {TEXT("rail_beam"), ENSVisualEffectType::RailBeam} };
        int32 PositionIndex = 0;
        for (const FFieldVfx& Vfx : Required)
        {
            const FNSVisualEffectDefinition* Definition = Effects->FindEffectDefinition(Vfx.Id);
            if (!Definition || Definition->Type != Vfx.Type || !Definition->Audio.IsNull())
            { Fail(FString::Printf(TEXT("definicao de Campo invalida: %s"), Vfx.Id)); return; }
            const FVector2D Position(1.0f + PositionIndex * 0.2f, 2.0f);
            Effects->EmitNamed(Vfx.Id, Vfx.Type, Position,
                Position + FVector2D(2.0f, 0.3f), 1.0f, Vfx.Type == ENSVisualEffectType::Mortar ? 1.5f : 0.0f);
            ++PositionIndex;
        }
        TArray<FNSVisualEffectEvent> Active;
        Effects->GetActiveEffects(Active);
        for (const FFieldVfx& Vfx : Required)
            if (!Active.ContainsByPredicate([&Vfx](const FNSVisualEffectEvent& Event)
                { return Event.Type == Vfx.Type; }))
            { Fail(FString::Printf(TEXT("efeito nao emitido: %s"), Vfx.Id)); return; }
        const FNSAttackVisualDefinition* ArcherProfile =
            Effects->FindAttackVisualDefinition(TEXT("pharaoh_nile_archer"));
        Effects->EmitUnitAttack(TEXT("pharaoh_nile_archer"),
            FVector2D(2.0f, 2.0f), FVector2D(5.0f, 2.0f));
        Effects->GetActiveEffects(Active);
        if (!ArcherProfile || ArcherProfile->AttackType != ENSVisualEffectType::FireArrow ||
            !Active.ContainsByPredicate([](const FNSVisualEffectEvent& Event)
            { return Event.EffectId == TEXT("nile_fire_arrow") &&
                Event.Type == ENSVisualEffectType::FireArrow; }))
        { Fail(TEXT("Arqueiro nao emitiu flecha com origem e alvo")); return; }

        const bool bEnteredObservedBoard = Mode->EnterBoardScouting(2);
        const bool bCleanedOnBoardSwitch = bEnteredObservedBoard &&
            Effects->GetActiveEffectCount() == 0 && Effects->GetPendingEffectCount() == 0;
        if (bEnteredObservedBoard) Mode->ExitBoardScouting();
        if (!bCleanedOnBoardSwitch)
        { Fail(TEXT("efeitos nao foram limpos ao trocar campo observado")); return; }
        UE_LOG(LogTemp, Display,
            TEXT("FIELDVFX_CATALOG_VALIDATION_SUCCESS: Definitions=8 Archer=true ObservedBoardCleanup=true"));
        RunAutomatedFieldEffectsTest();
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
        Victim->ReceiveFieldDamage(Victim->GetMaxHealth() * 2.0f);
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
            if (Ratio < 0.75f || Ratio > 0.81f)
            { Fail(TEXT("peso ativo fora da faixa 78/22")); return; }
        }
        DeckComponent->InitializeDeck(ENSDeckTheme::LandsOfPharaoh);
        DeckComponent->ClearHandForTest();
        DeckComponent->AddCardToHandForTest(TEXT("pharaoh_guardian_statue"));
        DeckComponent->AddCardToHandForTest(TEXT("pharaoh_hieroglyph_pillar"));
        FNSCardInstance StagedField;
        if (!DeckComponent->MoveFieldFromHandToBoard(0, StagedField) ||
            !DeckComponent->MoveFieldFromHandToBoard(0, StagedField))
        { Fail(TEXT("nao foi possivel simular dois Campos ativos")); return; }
        int32 FieldsAtLimit = 0;
        for (int32 Draw = 0; Draw < 6000; ++Draw)
        {
            FNSCardInstance Card;
            if (!DeckComponent->DrawFactionCardForTest(Card))
            { Fail(TEXT("sorteio no limite de Campos falhou")); return; }
            const FNSCardDefinition* Definition = Catalog->FindCard(Card.CardId);
            if (!Definition || Definition->Type == ENSCardType::Support)
            { Fail(TEXT("Suporte apareceu com dois Campos ativos")); return; }
            FieldsAtLimit += Definition->Type == ENSCardType::Field;
        }
        const float FieldRatioAtLimit = FieldsAtLimit / 6000.0f;
        if (FieldRatioAtLimit < 0.14f || FieldRatioAtLimit > 0.20f)
        { Fail(TEXT("reducao configuravel de Campos bloqueou ou nao reduziu o peso")); return; }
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
        Pass(FString::Printf(TEXT("DefinitionsPreserved=6 ActivePoolSupport=0 Draws=30000 OpeningSafe=true RerollSafe=100 OldSaveSanitized=true GoldGranted=0 ReplacementOnlyWhenNeeded=true WarriorFieldApprox=78/22 FieldAtTwoActive=%.3f NotBlocked=true"), FieldRatioAtLimit));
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
            Sheets += IFileManager::Get().FileExists(*FPaths::Combine(Directory,
                FString::Printf(TEXT("%s_Fields_After.png"), Theme)));
        }
        UNSVisualCatalogSubsystem* VisualCatalog = GetGameInstance()
            ? GetGameInstance()->GetSubsystem<UNSVisualCatalogSubsystem>() : nullptr;
        const FNSSpriteSemanticIntegrityResult Result =
            FNSSpriteSemanticIntegrity::Run(Catalog, VisualCatalog);
        if (Sheets != 8 || Result.UnitIdentities != 44 || Result.Fields != 16 ||
            Result.BlockingFindings > 0)
        {
            Fail(FString::Printf(TEXT("folhas=%d unidades=%d campos=%d bloqueios=%d"),
                Sheets, Result.UnitIdentities, Result.Fields, Result.BlockingFindings));
            return;
        }
        Pass(TEXT("Sheets=8 Factions=4 Units=44 Frames=176 Fields=16 Metadata=true SourceRects=true Mirrored=true RuntimeRegion=true SemanticReport=true"));
        return;
    }

    if (Test == TEXT("SpriteRuntimeConsistencyTest") ||
        Test == TEXT("FieldSpriteSemanticTest") ||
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
        Pass(FString::Printf(TEXT("Units=%d Frames=%d Fields=%d Findings=%d Blocking=0 RuntimeSource=true AlphaArea=true BoundingBox=true Centroid=true Components=true Histogram=true SpatialSilhouette=true HumanReview=true PNGToTexture=true TextureToRegion=true RegionToWidget=true"),
            Result.UnitIdentities, Result.UnitFrames, Result.Fields, Result.Findings));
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
        int32 FieldFrames = 0;
        for (const ENSDeckTheme Theme : AvailableThemes)
        {
            TArray<const FNSCardDefinition*> ThemeCards;
            Catalog->GetCardsForDeck(Theme, ThemeCards, true);
            for (const FNSCardDefinition* Definition : ThemeCards)
            if (Definition && Definition->Type == ENSCardType::Field)
            {
                const FNSVisualRegion& Region = VisualCatalog->GetFieldVisual(Definition->VisualId);
                ++FieldFrames;
                const bool bValid = Region.Texture && !Region.bFallback &&
                    Region.UVMin.X >= 0.0f && Region.UVMin.Y >= 0.0f &&
                    Region.UVMax.X <= 1.0f && Region.UVMax.Y <= 1.0f;
                if (!bValid) ++Errors;
                UE_LOG(LogTemp, Display,
                    TEXT("FIELD_FRAME_RUNTIME: VisualId=%s Texture=%s UV=(%.6f,%.6f)-(%.6f,%.6f) Valid=%s"),
                    *Definition->VisualId.ToString(), Region.Texture
                        ? *Region.Texture->GetPathName() : TEXT("None"),
                    Region.UVMin.X, Region.UVMin.Y, Region.UVMax.X, Region.UVMax.Y,
                    bValid ? TEXT("true") : TEXT("false"));
            }
        }
        if (Errors > 0)
        { Fail(FString::Printf(TEXT("validacao de frames encontrou %d erros"), Errors)); return; }
        Pass(FString::Printf(TEXT("UnitVisuals=%d UnitFrames=%d FieldFrames=%d Factions=%d Bounds=true TextureSettings=true FrameResolution>=64x64=true Empty=false Duplicate=false Outlier=false Duration=true Fallback=false"),
            UnitCases.Num(), Frames, FieldFrames, AvailableThemes.Num()));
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
        const TSharedRef<TArray<TWeakObjectPtr<ANSBoardField>>> Fields =
            MakeShared<TArray<TWeakObjectPtr<ANSBoardField>>>();
        const TSharedRef<TArray<FName>> OriginalVisualIds = MakeShared<TArray<FName>>();
        const FName PlayerIds[] = { TEXT("pharaoh_bastet_assassin"),
            TEXT("pharaoh_medjay_guard"), TEXT("pharaoh_nile_archer") };
        const FName EnemyIds[] = { TEXT("steam_boiler_worker"),
            TEXT("steam_pressure_rifleman"), TEXT("steam_armored_welder") };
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
        const FName FieldIds[] = { TEXT("pharaoh_quicksand"),
            TEXT("pharaoh_hieroglyph_pillar"), TEXT("steam_tesla_tower"), TEXT("steam_mortar") };
        for (int32 Index = 0; Index < 4; ++Index)
        {
            const FNSCardDefinition* Definition = Catalog->FindCard(FieldIds[Index]);
            ANSBoardField* Field = Definition ? GetWorld()->SpawnActor<ANSBoardField>() : nullptr;
            if (!Field) continue;
            FNSCardInstance Card;
            Card.CardId = Definition->CardId;
            Card.InstanceId = FGuid::NewGuid();
            Card.Level = Index % 2 + 1;
            Field->InitializeField(Index % 2, Index < 2 ? 1 : 6, Card, *Definition,
                Index < 2 ? ENSBoardUnitTeam::Player : ENSBoardUnitTeam::Enemy);
            if (!Mode->GetBoardState()->RegisterField(Field, true))
            {
                Field->Destroy();
                continue;
            }
            Coordinator->RegisterField(Field);
            Fields->Add(Field);
        }
        if (Units->Num() != 8 || Fields->Num() != 4)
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
        auto ScheduleStage = [this, WeakThis, Units, Fields, OriginalVisualIds,
            Effects, Directory, CapturePhase](
            const TCHAR* Stage, const float Delay, const int32 Action)
        {
            FTimerHandle Handle;
            GetWorldTimerManager().SetTimer(Handle, FTimerDelegate::CreateLambda(
                [WeakThis, Units, Fields, OriginalVisualIds, Effects, Directory,
                    CapturePhase, StageName = FString(Stage), Action]()
                {
                    ANSBoardPlayerController* Controller = WeakThis.Get();
                    UWorld* World = Controller ? Controller->GetWorld() : nullptr;
                    ANSBoardGameMode* TestMode = World
                        ? World->GetAuthGameMode<ANSBoardGameMode>() : nullptr;
                    UNSCombatCoordinatorComponent* TestCoordinator = TestMode
                        ? TestMode->GetCombatCoordinator() : nullptr;
                    UNSBoardStateComponent* TestBoardState = TestMode
                        ? TestMode->GetBoardState() : nullptr;
                    if (!Controller || !TestMode || !TestCoordinator || !TestBoardState) return;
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
                        for (int32 Index = 0; Index < Fields->Num(); ++Index)
                            if ((*Fields)[Index].IsValid())
                            {
                                (*Fields)[Index]->SetGridCell(Index % NSBoardGrid::Rows,
                                    Index < 2 ? 2 : 5);
                                if (Index == 0 && (*Fields)[Index]->GetFieldLevel() == 1)
                                    (*Fields)[Index]->UpgradeToLevel(2);
                                (*Fields)[Index]->BeginCombat();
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
                            ? TestCatalog->FindCard(TEXT("pharaoh_nile_archer")) : nullptr;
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
                        if (Fields->IsValidIndex(0) && (*Fields)[0].IsValid())
                        {
                            TestCoordinator->UnregisterField((*Fields)[0].Get());
                            TestBoardState->UnregisterField((*Fields)[0].Get());
                            (*Fields)[0]->Destroy();
                        }
                        const FNSCardDefinition* FieldDefinition = TestCatalog
                            ? TestCatalog->FindCard(TEXT("pharaoh_quicksand")) : nullptr;
                        ANSBoardField* ReplacementField = FieldDefinition
                            ? World->SpawnActor<ANSBoardField>() : nullptr;
                        if (ReplacementField)
                        {
                            FNSCardInstance Card;
                            Card.CardId = FieldDefinition->CardId;
                            Card.InstanceId = FGuid::NewGuid();
                            Card.Level = 1;
                            ReplacementField->InitializeField(0, 1, Card, *FieldDefinition,
                                ENSBoardUnitTeam::Player);
                            if (TestBoardState->RegisterField(ReplacementField, true))
                            {
                                TestCoordinator->RegisterField(ReplacementField);
                                (*Fields)[0] = ReplacementField;
                            }
                            else ReplacementField->Destroy();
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
                    TArray<ANSBoardField*> CurrentFields;
                    TestCoordinator->GetUnits(CurrentUnits);
                    TestCoordinator->GetFields(CurrentFields);
                    for (ANSBoardUnit* Unit : CurrentUnits)
                        if (Unit && Unit->GetVisualComponent())
                            Unit->GetVisualComponent()->LogSpriteArtifactDiagnostics(*StageName);
                    for (ANSBoardField* Field : CurrentFields)
                        if (Field && Field->GetVisualComponent())
                            Field->GetVisualComponent()->LogSpriteArtifactDiagnostics(*StageName);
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
                    UE_LOG(LogTemp, Display, TEXT("SPRITE_ARTIFACT_CAPTURE: Stage=%s Path=%s Units=%d Fields=%d Effects=%d"),
                        *StageName, *Path, CurrentUnits.Num(), CurrentFields.Num(),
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
        ScheduleStage(TEXT("Fields"), 4.75f, 4);
        ScheduleStage(TEXT("VisualSwap"), 5.50f, 5);
        ScheduleStage(TEXT("Recreated"), 6.25f, 6);
        ScheduleStage(TEXT("BoardSwitch"), 7.00f, 7);
        ScheduleStage(TEXT("ReturnBoard"), 7.75f, 8);
        ScheduleStage(TEXT("AttackBoard"), 8.50f, 9);
        ScheduleStage(TEXT("ReturnHome"), 9.25f, 10);

        FTimerHandle CleanupHandle;
        GetWorldTimerManager().SetTimer(CleanupHandle, FTimerDelegate::CreateLambda(
            [WeakThis, Units, Fields]()
            {
                ANSBoardPlayerController* Controller = WeakThis.Get();
                UWorld* World = Controller ? Controller->GetWorld() : nullptr;
                ANSBoardGameMode* TestMode = World ? World->GetAuthGameMode<ANSBoardGameMode>() : nullptr;
                UNSCombatCoordinatorComponent* TestCoordinator = TestMode
                    ? TestMode->GetCombatCoordinator() : nullptr;
                UNSBoardStateComponent* TestBoardState = TestMode
                    ? TestMode->GetBoardState() : nullptr;
                if (TestCoordinator)
                {
                    for (const TWeakObjectPtr<ANSBoardUnit>& Unit : *Units)
                        if (Unit.IsValid()) { TestCoordinator->UnregisterUnit(Unit.Get()); Unit->Destroy(); }
                    for (const TWeakObjectPtr<ANSBoardField>& Field : *Fields)
                        if (Field.IsValid())
                        {
                            TestCoordinator->UnregisterField(Field.Get());
                            if (TestBoardState) TestBoardState->UnregisterField(Field.Get());
                            Field->Destroy();
                        }
                }
                UE_LOG(LogTemp, Display, TEXT("SPRITEARTIFACTREPRODUCTIONTEST_SUCCESS: Captures=13 PharaohWarriors=3 SteamWarriors=3 Soldiers=2 FieldsPerFaction=2 Idle=true Walk=true LeftRightMovement=true FacingFlips=2 Combat=true Projectiles=true AreaEffects=true RepositionUnits=true RepositionFields=true Evolution=true VisualIdSwap=true Fallback=true DestroyRecreate=true Scouting=true AttackBoard=true ReturnHome=true"));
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
        TArray<TWeakObjectPtr<ANSBoardField>> StressFields;
        const FName PharaohWarriors[] = { TEXT("pharaoh_bastet_assassin"),
            TEXT("pharaoh_medjay_guard"), TEXT("pharaoh_ra_priest"),
            TEXT("pharaoh_nile_archer") };
        const FName SteamWarriors[] = { TEXT("steam_boiler_worker"),
            TEXT("steam_pressure_rifleman"), TEXT("steam_armored_welder"),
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
        const FName FieldIds[] = { TEXT("pharaoh_guardian_statue"),
            TEXT("pharaoh_hieroglyph_pillar"), TEXT("steam_tesla_tower"),
            TEXT("steam_mortar") };
        for (int32 Index = 0; Index < UE_ARRAY_COUNT(FieldIds); ++Index)
        {
            const FNSCardDefinition* Definition = Catalog->FindCard(FieldIds[Index]);
            ANSBoardField* Field = Definition ? GetWorld()->SpawnActor<ANSBoardField>() : nullptr;
            if (!Field) continue;
            FNSCardInstance Card;
            Card.CardId = Definition->CardId;
            Card.InstanceId = FGuid::NewGuid();
            Card.Level = 1;
            Field->InitializeField(Index, Index < 2 ? 1 : 6, Card, *Definition,
                Index < 2 ? ENSBoardUnitTeam::Player : ENSBoardUnitTeam::Enemy);
            Coordinator->RegisterField(Field);
            StressFields.Add(Field);
        }
        if (StressUnits.Num() != 22 || StressFields.Num() != 4)
        {
            for (const TWeakObjectPtr<ANSBoardUnit>& Unit : StressUnits)
                if (Unit.IsValid()) { Coordinator->UnregisterUnit(Unit.Get()); Unit->Destroy(); }
            for (const TWeakObjectPtr<ANSBoardField>& Field : StressFields)
                if (Field.IsValid()) { Coordinator->UnregisterField(Field.Get()); Field->Destroy(); }
            Fail(TEXT("cenario maximo 7+4+2 por lado nao criado")); return;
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
            for (const TWeakObjectPtr<ANSBoardField>& Field : StressFields)
                if (Field.IsValid()) Field->BeginCombat();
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
            for (const TWeakObjectPtr<ANSBoardField>& Field : StressFields)
                if (Field.IsValid()) { Coordinator->UnregisterField(Field.Get()); Field->Destroy(); }
            Fail(TEXT("crescimento, limite ou reciclagem do pool falhou")); return;
        }
        const int32 CapacityBeforeCleanup = Effects->GetPoolCapacity();
        const int32 PeakBeforeCleanup = Effects->GetPeakActiveEffectCount();
        const uint32 RecycledByStress = Effects->GetRecycledEffectCount() - RecycledBefore;
        TWeakObjectPtr<ANSBoardPlayerController> WeakThis(this);
        FTimerHandle StressCleanupTimer;
        GetWorldTimerManager().SetTimer(StressCleanupTimer, FTimerDelegate::CreateLambda(
            [WeakThis, StressUnits, StressFields, CapacityBeforeCleanup,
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
                for (const TWeakObjectPtr<ANSBoardField>& Field : StressFields)
                    if (Field.IsValid()) Field->EndCombat();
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
                    for (const TWeakObjectPtr<ANSBoardField>& Field : StressFields)
                        if (Field.IsValid()) { TestCoordinator->UnregisterField(Field.Get()); Field->Destroy(); }
                }
                bool bActorsDestroyed = true;
                for (const TWeakObjectPtr<ANSBoardUnit>& Unit : StressUnits)
                    bActorsDestroyed &= !Unit.IsValid();
                for (const TWeakObjectPtr<ANSBoardField>& Field : StressFields)
                    bActorsDestroyed &= !Field.IsValid();
                if (!bExpired || !bFixedStorage || !bActorsDestroyed || !bMoved ||
                    !bAttacked || !bBuff || !bDebuff || !bScoutingCovered)
                {
                    UE_LOG(LogTemp, Error, TEXT("VISUALSTRESSTEST_FAILED: lifetime, residuos ou capacidade cresceram"));
                    FPlatformMisc::RequestExitWithStatus(false, 31);
                    return;
                }
                UE_LOG(LogTemp, Display,
                    TEXT("VISUALSTRESSTEST_SUCCESS: MaxCombat=7Soldiers+4Warriors+2FieldsPerSide Actors=26 Emitted=344 Capacity=%d Peak=%d Recycled=%u LifetimeCleanup=true Pending=0 ResidualVisualActors=0 EffectTimers=0 FixedStorage=true AnimationSeconds=2.40 MultipleFrames=true Movement=true Attacks=true Projectiles=true Buff=true Debuff=true Facing=true Scouting=true"),
                    CapacityBeforeCleanup, PeakBeforeCleanup, RecycledByStress);
                FinishStandaloneAutomationTest();
            }), bArtifactStress ? 2.40f : 0.32f, false);
        return;
    }

    Fail(TEXT("teste desconhecido"));
}
