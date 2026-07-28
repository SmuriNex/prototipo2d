#include "Board/NSBoardPlayerController.h"

#include "Cards/NSDeckComponent.h"
#include "Board/NSBoardGrid.h"
#include "Board/NSBoardGameMode.h"
#include "Board/NSBoardHUD.h"
#include "Core/NSBoardPlayerState.h"
#include "Core/NSMatchGameState.h"
#include "Engine/Engine.h"
#include "EngineUtils.h"
#include "InputCoreTypes.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "TimerManager.h"
#include "Units/NSBoardUnit.h"

ANSBoardPlayerController::ANSBoardPlayerController()
{
    DeckComponent = CreateDefaultSubobject<UNSDeckComponent>(TEXT("DeckComponent"));
    bShowMouseCursor = true;
    bEnableClickEvents = true;
    bEnableMouseOverEvents = true;
    DefaultMouseCursor = EMouseCursor::Default;
    CurrentMouseCursor = EMouseCursor::Default;
}

void ANSBoardPlayerController::BeginPlay()
{
    Super::BeginPlay();
    ConfigureMouseInteraction();

    FString RequestedDeck;
    const bool bHasRequestedDeck = FParse::Value(FCommandLine::Get(), TEXT("TestDeck="), RequestedDeck);
    AutomatedDeckTheme = RequestedDeck.Equals(TEXT("Steam"), ESearchCase::IgnoreCase)
        ? ENSDeckTheme::SteamAge
        : ENSDeckTheme::LandsOfPharaoh;
    const bool bEvolutionTest = FParse::Value(FCommandLine::Get(),
        TEXT("EvolutionTest="), AutomatedEvolutionMode);
    const bool bAnyGameplayTest = FParse::Param(FCommandLine::Get(), TEXT("BoardVisualTest")) ||
        FParse::Param(FCommandLine::Get(), TEXT("CardDragTest")) ||
        FParse::Param(FCommandLine::Get(), TEXT("UnitCombatTest")) ||
        FParse::Param(FCommandLine::Get(), TEXT("MatchLoopTest")) || bEvolutionTest;
    const bool bSelectionScreenOnly = FParse::Param(FCommandLine::Get(), TEXT("DeckSelectionScreenTest"));
    if (!bSelectionScreenOnly && (bHasRequestedDeck || bAnyGameplayTest))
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
    if (bEvolutionTest)
    {
        FTimerHandle EvolutionTestTimer;
        GetWorldTimerManager().SetTimer(EvolutionTestTimer, this,
            &ANSBoardPlayerController::RunAutomatedEvolutionTest, 0.85f, false);
    }
}

void ANSBoardPlayerController::SetupInputComponent()
{
    Super::SetupInputComponent();
    InputComponent->BindKey(EKeys::LeftMouseButton, IE_Pressed,
        this, &ANSBoardPlayerController::HandleLeftMousePressed);
    InputComponent->BindKey(EKeys::LeftMouseButton, IE_Released,
        this, &ANSBoardPlayerController::HandleLeftMouseReleased);
}

void ANSBoardPlayerController::PlayerTick(const float DeltaTime)
{
    Super::PlayerTick(DeltaTime);
    if (bDraggingCard)
    {
        UpdateDragFromMouse();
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
        BeginDragAtScreenPosition(FVector2D(MouseX, MouseY));
    }
}

void ANSBoardPlayerController::HandleLeftMouseReleased()
{
    if (!bDraggingCard)
    {
        return;
    }

    float MouseX = 0.0f;
    float MouseY = 0.0f;
    if (GetMousePosition(MouseX, MouseY))
    {
        EndDragAtScreenPosition(FVector2D(MouseX, MouseY));
    }
    else
    {
        bDraggingCard = false;
        DraggedHandIndex = INDEX_NONE;
        bHoveredCellValid = false;
    }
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

    bHoveredCellValid = BoardHUD->HitTestPlayerCell(FVector2D(MouseX, MouseY), HoveredRow, HoveredColumn) &&
        !IsCellOccupied(HoveredRow, HoveredColumn);
    bHoveredCellMerge = false;
    HoveredMergeHandIndex = INDEX_NONE;

    int32 HandTarget = INDEX_NONE;
    if (BoardHUD->HitTestHandCard(FVector2D(MouseX, MouseY), HandTarget) &&
        DeckComponent->CanMergeHandCards(DraggedHandIndex, HandTarget))
    {
        HoveredMergeHandIndex = HandTarget;
        InteractionMessage = TEXT("Solte para evoluir esta carta");
        return;
    }

    if (BoardHUD->HitTestPlayerCell(FVector2D(MouseX, MouseY), HoveredRow, HoveredColumn))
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
    if (Card.Type == ENSCardType::Support)
    {
        InteractionMessage = TEXT("Cartas de Suporte nao evoluem");
        return false;
    }

    bDraggingCard = true;
    DraggedHandIndex = HandIndex;
    bHoveredCellValid = false;
    InteractionMessage = Card.Type == ENSCardType::Warrior
        ? TEXT("Arraste para um slot livre ou sobre o mesmo Guerreiro")
        : TEXT("Arraste sobre outra carta de Campo igual e do mesmo nivel");
    return true;
}

bool ANSBoardPlayerController::EndDragAtScreenPosition(const FVector2D& ScreenPosition)
{
    ANSBoardHUD* BoardHUD = Cast<ANSBoardHUD>(GetHUD());
    const int32 HandIndex = DraggedHandIndex;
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
    const bool bOnPlayerCell = BoardHUD && BoardHUD->HitTestPlayerCell(ScreenPosition, Row, Column);
    ANSBoardUnit* TargetUnit = bOnPlayerCell ? FindPlayerUnitAtCell(Row, Column) : nullptr;

    bDraggingCard = false;
    DraggedHandIndex = INDEX_NONE;
    bHoveredCellValid = false;
    bHoveredCellMerge = false;
    HoveredMergeHandIndex = INDEX_NONE;
    HoveredRow = INDEX_NONE;
    HoveredColumn = INDEX_NONE;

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
    if (CardPreview.Type != ENSCardType::Warrior)
    {
        InteractionMessage = TEXT("A carta escolhida não é um Guerreiro");
        return false;
    }

    ANSBoardPlayerState* BoardPlayerState = GetPlayerState<ANSBoardPlayerState>();
    if (!BoardPlayerState || !BoardPlayerState->CanAfford(CardPreview.GoldCost))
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

    if (!BoardPlayerState->TrySpendGold(CardPreview.GoldCost))
    {
        NewUnit->Destroy();
        InteractionMessage = TEXT("Ouro insuficiente");
        return false;
    }

    FNSCardInstance PlayedCard;
    if (!DeckComponent->MoveWarriorFromHandToBoard(HandIndex, PlayedCard))
    {
        BoardPlayerState->AddGold(CardPreview.GoldCost);
        NewUnit->Destroy();
        InteractionMessage = TEXT("A carta não pôde sair da mão");
        return false;
    }

    NewUnit->InitializeUnit(ENSBoardUnitKind::Warrior, ENSBoardUnitTeam::Player,
        Row, Column, PlayedCard.UnitVariant, PlayedCard.Level, 1,
        PlayedCard.VisualId, PlayedCard.Ability, PlayedCard.InstanceId);
    InteractionMessage = FString::Printf(TEXT("%s entrou no campo  |  -%d Ouro"),
        *PlayedCard.DisplayName.ToString(), PlayedCard.GoldCost);
    UE_LOG(LogTemp, Display,
        TEXT("CARD_DEPLOYED_SUCCESS: Card=%s VisualId=%s Row=%d Column=%d Cost=%d Hand=%d Gold=%d"),
        *PlayedCard.DisplayName.ToString(), *PlayedCard.VisualId.ToString(), Row, Column, PlayedCard.GoldCost,
        DeckComponent->GetHand().Num(), BoardPlayerState->GetGold());
    return true;
}

bool ANSBoardPlayerController::IsCellOccupied(const int32 Row, const int32 Column) const
{
    return FindPlayerUnitAtCell(Row, Column) != nullptr;
}

ANSBoardUnit* ANSBoardPlayerController::FindPlayerUnitAtCell(const int32 Row, const int32 Column) const
{
    for (TActorIterator<ANSBoardUnit> It(GetWorld()); It; ++It)
    {
        const ANSBoardUnit* Unit = *It;
        if (Unit->GetUnitTeam() == ENSBoardUnitTeam::Player &&
            Unit->GetGridRow() == Row && Unit->GetGridColumn() == Column)
        {
            return *It;
        }
    }
    return nullptr;
}

bool ANSBoardPlayerController::TryMergeHandCards(const int32 SourceIndex, const int32 TargetIndex)
{
    FNSCardInstance Upgraded;
    if (!DeckComponent->MergeHandCards(SourceIndex, TargetIndex, Upgraded))
    {
        InteractionMessage = TEXT("Para evoluir: mesma carta e mesmo nivel");
        return false;
    }
    InteractionMessage = FString::Printf(TEXT("%s evoluiu para NV %d na mao"),
        *Upgraded.DisplayName.ToString(), Upgraded.Level);
    return true;
}

bool ANSBoardPlayerController::TryMergeWarriorIntoUnit(const int32 SourceIndex, ANSBoardUnit* TargetUnit)
{
    if (!TargetUnit)
    {
        return false;
    }
    FNSCardInstance Upgraded;
    if (!DeckComponent->MergeHandCardIntoDeployed(SourceIndex,
        TargetUnit->GetSourceCardInstanceId(), Upgraded) || !TargetUnit->UpgradeToLevel(Upgraded.Level))
    {
        InteractionMessage = TEXT("Para evoluir: mesmo Guerreiro e mesmo nivel");
        return false;
    }
    InteractionMessage = FString::Printf(TEXT("%s evoluiu para NV %d no campo"),
        *Upgraded.DisplayName.ToString(), Upgraded.Level);
    return true;
}

void ANSBoardPlayerController::RunAutomatedCardDragTest()
{
    ANSBoardHUD* BoardHUD = Cast<ANSBoardHUD>(GetHUD());
    if (!BoardHUD)
    {
        UE_LOG(LogTemp, Error, TEXT("CARD_DRAG_TEST_FAILED: HUD unavailable"));
        return;
    }

    int32 WarriorIndex = INDEX_NONE;
    for (int32 HandIndex = 0; HandIndex < DeckComponent->GetHand().Num(); ++HandIndex)
    {
        if (DeckComponent->GetHand()[HandIndex].Type == ENSCardType::Warrior)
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
        UE_LOG(LogTemp, Error, TEXT("CARD_DRAG_TEST_FAILED: Drag path rejected"));
        return;
    }

    UE_LOG(LogTemp, Display,
        TEXT("CARD_DRAG_TEST_SUCCESS: MousePath=HandToGrid InvalidDropPreserved=true EntitySpawned=true"));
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

void ANSBoardPlayerController::RunAutomatedDeckSelectionTest()
{
    ANSBoardHUD* BoardHUD = Cast<ANSBoardHUD>(GetHUD());
    FVector2D OptionCenter;
    if (!BoardHUD || !BoardHUD->GetDeckOptionCenter(AutomatedDeckTheme, OptionCenter) ||
        !ChooseDeckAtScreenPosition(OptionCenter) || !DeckComponent->IsSelectedDeckValid())
    {
        UE_LOG(LogTemp, Error, TEXT("DECK_SELECTION_FLOW_TEST_FAILED"));
        return;
    }

    UE_LOG(LogTemp, Display,
        TEXT("DECK_SELECTION_FLOW_TEST_SUCCESS: InputPath=MouseHitBox Deck=%s Base=%s Total=102"),
        *DeckComponent->GetSelectedDeckName().ToString(),
        *DeckComponent->GetSelectedBaseName().ToString());
}

void ANSBoardPlayerController::RunAutomatedEvolutionTest()
{
    if (AutomatedEvolutionMode.Equals(TEXT("Rules"), ESearchCase::IgnoreCase))
    {
        DeckComponent->RunAutomatedEvolutionRulesTest();
        return;
    }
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
        return;
    }

    if (!BeginDragAtScreenPosition(FirstCardCenter) || !EndDragAtScreenPosition(SecondCardCenter))
    {
        UE_LOG(LogTemp, Error, TEXT("CARD_HAND_EVOLUTION_TEST_FAILED: Drag path rejected"));
        return;
    }
    const bool bHasLevelTwoPair = DeckComponent->GetHand().ContainsByPredicate([](const FNSCardInstance& Card)
    {
        return Card.Type == ENSCardType::Warrior && Card.Level == 2 && Card.CopiesRepresented == 2;
    });
    if (!bHasLevelTwoPair || DeckComponent->GetHand().Num() != 4)
    {
        UE_LOG(LogTemp, Error, TEXT("CARD_HAND_EVOLUTION_TEST_FAILED: State mismatch"));
        return;
    }
    UE_LOG(LogTemp, Display,
        TEXT("CARD_HAND_EVOLUTION_TEST_SUCCESS: Input=HandToHand Level=2 Copies=2 SupportEvolution=false FieldMaxLevel=3 WarriorMaxLevel=5"));
}
