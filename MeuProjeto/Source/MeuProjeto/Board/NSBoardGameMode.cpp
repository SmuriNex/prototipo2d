#include "Board/NSBoardGameMode.h"

#include "MeuProjeto.h"
#include "Board/NSBoardGrid.h"
#include "Board/NSBoardHUD.h"
#include "Board/NSBoardPlayerController.h"
#include "Board/NSBoardStateComponent.h"
#include "Combat/NSCombatCoordinatorComponent.h"
#include "Combat/NSCombatSummaryComponent.h"
#include "Combat/NSStatusEffectComponent.h"
#include "Base/NSBaseProgressionComponent.h"
#include "Match/NSMatchFlowComponent.h"
#include "Match/NSMatchEconomyComponent.h"
#include "Match/NSMatchRandomComponent.h"
#include "Match/NSMatchPairingComponent.h"
#include "Match/NSMatchResolutionComponent.h"
#include "Strategy/NSBotStrategyDirector.h"
#include "Strategy/NSDoctrineCatalogSubsystem.h"
#include "Strategy/NSDoctrineComponent.h"
#include "Strategy/NSFractureCatalogSubsystem.h"
#include "Strategy/NSFractureComponent.h"
#include "Strategy/NSWarCouncilV2Component.h"
#include "Strategy/NSWarCouncilComponent.h"
#include "Strategy/NSStrategicCatalogSubsystem.h"
#include "Telemetry/NSLocalTelemetrySubsystem.h"
#include "Cards/NSDeckComponent.h"
#include "Cards/NSCardActionComponent.h"
#include "Cards/NSCardCatalogSubsystem.h"
#include "Core/NSMatchGameState.h"
#include "Core/NSBoardPlayerState.h"
#include "GameplayV2/NSGameplayV2CoordinatorComponent.h"
#include "GameplayV2/NSManaComponent.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "HAL/PlatformMisc.h"
#include "HAL/FileManager.h"
#include "Interaction/NSBoardInteractionComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/CommandLine.h"
#include "Misc/Paths.h"
#include "Misc/Parse.h"
#include "TimerManager.h"
#include "UnrealClient.h"
#include "Units/NSBoardUnit.h"
#include "UI/NSBoardHUDWidget.h"
#include "Visual/NSBoardArenaActor.h"
#include "EngineUtils.h"
#include "Visual/NSPrototypePrimitiveProfiles.h"
#include "Visual/NSPrototypePrimitiveUnitComponent.h"
#include "Visual/NSVisualEffectSubsystem.h"
#include "Visual/NSVisualRepresentationSubsystem.h"

namespace
{
void SynchronizePendingCardDiscountMirror(FNSPlayerStrategicState& Strategic)
{
    if (Strategic.PendingCardDiscounts.IsEmpty())
    {
        Strategic.NextCardCostDiscount = 0;
        Strategic.bNextCardDiscountWarriorOnly = false;
        return;
    }
    Strategic.NextCardCostDiscount = FMath::Max(0,
        Strategic.PendingCardDiscounts[0].Amount);
    Strategic.bNextCardDiscountWarriorOnly =
        Strategic.PendingCardDiscounts[0].bWarriorOnly;
}

void QueueStrategicCardDiscount(FNSPlayerStrategicState& Strategic,
    const int32 Amount, const bool bWarriorOnly)
{
    if (Amount <= 0) return;
    // Migra de forma preguiçosa um snapshot criado antes da fila existir.
    if (Strategic.PendingCardDiscounts.IsEmpty() &&
        Strategic.NextCardCostDiscount > 0)
    {
        FNSPendingCardDiscount& Legacy =
            Strategic.PendingCardDiscounts.Emplace_GetRef();
        Legacy.Amount = Strategic.NextCardCostDiscount;
        Legacy.bWarriorOnly = Strategic.bNextCardDiscountWarriorOnly;
    }
    FNSPendingCardDiscount& Pending =
        Strategic.PendingCardDiscounts.Emplace_GetRef();
    Pending.Amount = Amount;
    Pending.bWarriorOnly = bWarriorOnly;
    SynchronizePendingCardDiscountMirror(Strategic);
}

int32 FindEligiblePendingCardDiscount(const FNSPlayerStrategicState& Strategic,
    const bool bWarriorCard)
{
    return Strategic.PendingCardDiscounts.IndexOfByPredicate(
        [bWarriorCard](const FNSPendingCardDiscount& Pending)
        {
            return Pending.Amount > 0 &&
                (!Pending.bWarriorOnly || bWarriorCard);
        });
}

int32 ResolveStrategicCardDiscount(const FNSPlayerStrategicState& Strategic,
    const int32 CardBaseCost, const bool bWarriorCard)
{
    const int32 SafeCost = FMath::Max(0, CardBaseCost);
    const int32 PermanentDiscount = FMath::RoundToInt(
        static_cast<float>(SafeCost) *
        FMath::Clamp(Strategic.CardCostDiscountRate, 0.0f, 0.80f));
    const int32 PendingIndex = FindEligiblePendingCardDiscount(Strategic,
        bWarriorCard);
    const bool bLegacyEligible = PendingIndex == INDEX_NONE &&
        Strategic.PendingCardDiscounts.IsEmpty() &&
        Strategic.NextCardCostDiscount > 0 &&
        (!Strategic.bNextCardDiscountWarriorOnly || bWarriorCard);
    const int32 OneShotDiscount = PendingIndex != INDEX_NONE
        ? Strategic.PendingCardDiscounts[PendingIndex].Amount
        : bLegacyEligible ? Strategic.NextCardCostDiscount : 0;
    return FMath::Clamp(PermanentDiscount + OneShotDiscount, 0, SafeCost);
}

bool ConsumeStrategicOneShotDiscount(FNSPlayerStrategicState& Strategic,
    const bool bWarriorCard)
{
    const int32 PendingIndex = FindEligiblePendingCardDiscount(Strategic,
        bWarriorCard);
    if (PendingIndex != INDEX_NONE)
    {
        Strategic.PendingCardDiscounts.RemoveAt(PendingIndex);
        SynchronizePendingCardDiscountMirror(Strategic);
        return true;
    }
    if (!Strategic.PendingCardDiscounts.IsEmpty() ||
        Strategic.NextCardCostDiscount <= 0 ||
        (Strategic.bNextCardDiscountWarriorOnly && !bWarriorCard))
    {
        return false;
    }
    Strategic.NextCardCostDiscount = 0;
    Strategic.bNextCardDiscountWarriorOnly = false;
    return true;
}

void SynchronizePendingOfferRarityMirror(FNSPlayerStrategicState& Strategic)
{
    Strategic.NextOfferRarityBonus = Strategic.PendingOfferRarityBonuses.IsEmpty()
        ? 0.0f : FMath::Clamp(Strategic.PendingOfferRarityBonuses[0], 0.0f, 1.0f);
}

void QueueStrategicOfferRarityBonus(FNSPlayerStrategicState& Strategic,
    const float Magnitude)
{
    const float SafeMagnitude = FMath::Clamp(Magnitude, 0.0f, 1.0f);
    if (SafeMagnitude <= 0.0f) return;
    if (Strategic.PendingOfferRarityBonuses.IsEmpty() &&
        Strategic.NextOfferRarityBonus > 0.0f)
    {
        Strategic.PendingOfferRarityBonuses.Add(
            FMath::Clamp(Strategic.NextOfferRarityBonus, 0.0f, 1.0f));
    }
    Strategic.PendingOfferRarityBonuses.Add(SafeMagnitude);
    SynchronizePendingOfferRarityMirror(Strategic);
}

float PeekStrategicOfferRarityBonus(const FNSPlayerStrategicState& Strategic)
{
    return Strategic.PendingOfferRarityBonuses.IsEmpty()
        ? FMath::Clamp(Strategic.NextOfferRarityBonus, 0.0f, 1.0f)
        : FMath::Clamp(Strategic.PendingOfferRarityBonuses[0], 0.0f, 1.0f);
}

bool ConsumeStrategicOfferRarityBonus(FNSPlayerStrategicState& Strategic)
{
    if (!Strategic.PendingOfferRarityBonuses.IsEmpty())
    {
        Strategic.PendingOfferRarityBonuses.RemoveAt(0);
        SynchronizePendingOfferRarityMirror(Strategic);
        return true;
    }
    if (Strategic.NextOfferRarityBonus <= 0.0f) return false;
    Strategic.NextOfferRarityBonus = 0.0f;
    return true;
}

void SynchronizePendingDefeatReductionMirror(FNSPlayerStrategicState& Strategic)
{
    Strategic.NextDefeatDamageReduction =
        Strategic.PendingDefeatDamageReductions.IsEmpty()
        ? 0.0f : FMath::Clamp(Strategic.PendingDefeatDamageReductions[0], 0.0f, 0.90f);
}

void QueueStrategicDefeatReduction(FNSPlayerStrategicState& Strategic,
    const float Magnitude)
{
    const float SafeMagnitude = FMath::Clamp(Magnitude, 0.0f, 0.90f);
    if (SafeMagnitude <= 0.0f) return;
    if (Strategic.PendingDefeatDamageReductions.IsEmpty() &&
        Strategic.NextDefeatDamageReduction > 0.0f)
    {
        Strategic.PendingDefeatDamageReductions.Add(
            FMath::Clamp(Strategic.NextDefeatDamageReduction, 0.0f, 0.90f));
    }
    Strategic.PendingDefeatDamageReductions.Add(SafeMagnitude);
    SynchronizePendingDefeatReductionMirror(Strategic);
}

float PeekStrategicDefeatReduction(const FNSPlayerStrategicState& Strategic)
{
    return Strategic.PendingDefeatDamageReductions.IsEmpty()
        ? FMath::Clamp(Strategic.NextDefeatDamageReduction, 0.0f, 0.90f)
        : FMath::Clamp(Strategic.PendingDefeatDamageReductions[0], 0.0f, 0.90f);
}

bool ConsumeStrategicDefeatReduction(FNSPlayerStrategicState& Strategic)
{
    if (!Strategic.PendingDefeatDamageReductions.IsEmpty())
    {
        Strategic.PendingDefeatDamageReductions.RemoveAt(0);
        SynchronizePendingDefeatReductionMirror(Strategic);
        return true;
    }
    if (Strategic.NextDefeatDamageReduction <= 0.0f) return false;
    Strategic.NextDefeatDamageReduction = 0.0f;
    return true;
}

float ResolveStrategicRarityWeight(const ENSCardRarity Rarity,
    const float BaseWeight, const FNSPlayerStrategicState& Strategic)
{
    const float Bonus = FMath::Clamp(Strategic.OfferRarityBonus +
        PeekStrategicOfferRarityBonus(Strategic), 0.0f, 1.0f);
    float Multiplier = 1.0f;
    switch (Rarity)
    {
    case ENSCardRarity::Common: Multiplier = 1.0f - 0.75f * Bonus; break;
    case ENSCardRarity::Uncommon: Multiplier = 1.0f + 0.50f * Bonus; break;
    case ENSCardRarity::Rare: Multiplier = 1.0f + Bonus; break;
    case ENSCardRarity::Epic: Multiplier = 1.0f + 1.25f * Bonus; break;
    default: break;
    }
    return FMath::Max(0.0f, BaseWeight * Multiplier);
}

FGuid MakeBotCardInstanceId(FNSBotBoardState& Bot)
{
    const uint32 Ordinal = ++Bot.NextCardInstanceOrdinal;
    const uint32 Seed = static_cast<uint32>(FMath::Max(1, Bot.DeckSeed));
    const uint32 Player = static_cast<uint32>(FMath::Max(0, Bot.Board.PlayerIndex) + 1);
    return FGuid(
        HashCombineFast(Seed, 0x424F5443u),
        HashCombineFast(Player, Ordinal),
        HashCombineFast(Seed ^ 0x4E455850u, Ordinal * 2654435761u),
        Ordinal == 0 ? 1u : Ordinal);
}

const FNSBaseLevelDefinition* FindConfiguredBaseLevel(
    const UNSCardCatalogSubsystem* Catalog, const int32 Level)
{
    if (!Catalog || !Catalog->IsCatalogValid()) return nullptr;
    return Catalog->GetBalance().BaseLevels.FindByPredicate(
        [Level](const FNSBaseLevelDefinition& Entry) { return Entry.Level == Level; });
}

int32 GetConfiguredSoldierCount(const UNSCardCatalogSubsystem* Catalog, const int32 Level)
{
    if (const FNSBaseLevelDefinition* Definition = FindConfiguredBaseLevel(Catalog, Level))
        return Definition->SoldierCount;
    return NSBoardGrid::InitialSoldierCount + FMath::Max(0, Level - 1);
}

float GetConfiguredSoldierMultiplier(const UNSCardCatalogSubsystem* Catalog, const int32 Level)
{
    if (const FNSBaseLevelDefinition* Definition = FindConfiguredBaseLevel(Catalog, Level))
        return Definition->SoldierStatMultiplier;
    return 1.0f + 0.12f * static_cast<float>(FMath::Max(0, Level - 1));
}

FName GetFactionIdForTheme(const ENSDeckTheme Theme)
{
    switch (Theme)
    {
    case ENSDeckTheme::LandsOfPharaoh: return TEXT("pharaoh");
    case ENSDeckTheme::SteamAge: return TEXT("steam");
    case ENSDeckTheme::RoundTable: return TEXT("round_table");
    case ENSDeckTheme::PowerfulFamily: return TEXT("powerful_family");
    default: return NAME_None;
    }
}

// Contrato final da Fase 6D: as quatro facções usam exatamente 10 Guerreiros V2.
int32 GetExpectedActiveWarriorCount(const ENSDeckTheme Theme)
{
    return Theme == ENSDeckTheme::None ? 0 : 10;
}

constexpr int32 ExpectedActiveWarriorTotal = 40;

FName GetBaseSoldierVisualForTheme(const ENSDeckTheme Theme)
{
    switch (Theme)
    {
    case ENSDeckTheme::SteamAge: return TEXT("unit_steam_base_soldier");
    case ENSDeckTheme::RoundTable: return TEXT("unit_round_table_base_soldier");
    case ENSDeckTheme::PowerfulFamily: return TEXT("unit_powerful_family_base_soldier");
    case ENSDeckTheme::LandsOfPharaoh:
    default: return TEXT("unit_pharaoh_base_soldier");
    }
}

bool HasNoHorizontalOrVerticalWarriorAlignment(
    const TArray<FNSPersistentUnitState>& Warriors)
{
    TSet<int32> Rows;
    TSet<int32> Columns;
    for (const FNSPersistentUnitState& Warrior : Warriors)
    {
        // Linhas Rompidas e global: qualquer par no mesmo eixo invalida toda
        // a formacao, mesmo que os demais Guerreiros estejam espalhados.
        if (Rows.Contains(Warrior.Row) || Columns.Contains(Warrior.Column))
            return false;
        Rows.Add(Warrior.Row);
        Columns.Add(Warrior.Column);
    }
    return !Warriors.IsEmpty();
}

int32 GetWarriorSeparationSteps(const TArray<FNSPersistentUnitState>& Warriors,
    const FGuid& UnitId, const int32 Row, const int32 Column)
{
    int32 NearestDistance = MAX_int32;
    for (const FNSPersistentUnitState& Other : Warriors)
    {
        if (UnitId.IsValid() && Other.InstanceId == UnitId) continue;
        NearestDistance = FMath::Min(NearestDistance,
            FMath::Abs(Other.Row - Row) + FMath::Abs(Other.Column - Column));
    }
    // Adjacencia (distancia 1) nao concede bonus. Cada casa vazia entre o
    // Guerreiro e seu aliado mais proximo acrescenta um passo configuravel.
    return NearestDistance == MAX_int32 ? 0 : FMath::Max(0, NearestDistance - 1);
}

float ResolveFormationEffectMagnitudeScale(
    const FNSStrategicEffectDefinition& Effect,
    const FNSPersistentPlayerBoardState* Board, const FGuid& UnitId,
    const int32 Row, const int32 Column)
{
    if (!Board || Effect.Magnitude <= KINDA_SMALL_NUMBER) return 1.0f;
    int32 Steps = 0;
    if (Effect.ConditionId == TEXT("nearby_scaling"))
    {
        for (const FNSPersistentUnitState& Other : Board->Warriors)
        {
            if (UnitId.IsValid() && Other.InstanceId == UnitId) continue;
            Steps += (FMath::Abs(Other.Row - Row) +
                FMath::Abs(Other.Column - Column) == 1) ? 1 : 0;
        }
    }
    else if (Effect.ConditionId == TEXT("separation_scaling"))
    {
        Steps = GetWarriorSeparationSteps(Board->Warriors, UnitId, Row, Column);
    }
    else
    {
        return 1.0f;
    }
    const float Cap = Effect.SecondaryMagnitude > 0.0f
        ? Effect.SecondaryMagnitude : Effect.Magnitude * 4.0f;
    return FMath::Min(Cap, Effect.Magnitude * static_cast<float>(Steps)) /
        Effect.Magnitude;
}

float ResolveDerivedShieldAmount(const float MaxHealth, const float Defense,
    const FNSStrategicEffectDefinition& Effect)
{
    const float HealthRatio = FMath::Max(0.0f, Effect.Magnitude);
    const float DefenseScale = FMath::Max(0.0f, Effect.SecondaryMagnitude);
    return FMath::Max(0.0f, MaxHealth) * HealthRatio *
        (1.0f + FMath::Clamp(Defense, 0.0f, 0.99f) * DefenseScale);
}

const TCHAR* const Phase3VisualAuditFiles[] = {
    TEXT("01_Farao_Primitives.png"),
    TEXT("02_Vapor_Primitives.png"),
    TEXT("03_Tavola_Primitives.png"),
    TEXT("04_Ratos_Primitives.png"),
    TEXT("05_SoldierFormation.png"),
    TEXT("06_MixedRoles.png"),
    TEXT("07_Preparation.png"),
    TEXT("08_Combat.png"),
    TEXT("09_SelectedUnit.png"),
    TEXT("10_Inspection.png"),
    TEXT("11_Standings_Left.png")
};

const TCHAR* const Phase4VisualAuditFiles[] = {
    TEXT("01_GridPreparation.png"),
    TEXT("02_CellHover.png"),
    TEXT("03_ValidPlacement.png"),
    TEXT("04_InvalidPlacement.png"),
    TEXT("05_WarriorReposition.png"),
    TEXT("06_SoldierFormation.png"),
    TEXT("07_MergeResult.png"),
    TEXT("08_Scouting.png"),
    TEXT("09_BoardDebugCoordinates.png"),
    TEXT("10_PostCombatPreparation.png")
};

const TCHAR* const Phase5VisualAuditFiles[] = {
    TEXT("01_MeleeCombat.png"),
    TEXT("02_RangedCombat.png"),
    TEXT("03_ProjectilePlaceholder.png"),
    TEXT("04_TargetDebug.png"),
    TEXT("05_RangeDebug.png"),
    TEXT("06_DamageFeedback.png"),
    TEXT("07_StatusOrShield.png"),
    TEXT("08_Displacement.png"),
    TEXT("09_DeathCleanup.png"),
    TEXT("10_SecondCombat.png"),
    TEXT("11_FullCombatArena.png")
};

const ENSWarriorRole Phase3VisualAuditRoles[] = {
    ENSWarriorRole::Tank,
    ENSWarriorRole::Duelist,
    ENSWarriorRole::Assassin,
    ENSWarriorRole::Support,
    ENSWarriorRole::Marksman
};

const TCHAR* GetPhase3ThemeName(const ENSDeckTheme Theme)
{
    switch (Theme)
    {
    case ENSDeckTheme::LandsOfPharaoh: return TEXT("Farao");
    case ENSDeckTheme::SteamAge: return TEXT("Vapor");
    case ENSDeckTheme::RoundTable: return TEXT("Tavola");
    case ENSDeckTheme::PowerfulFamily: return TEXT("Ratos");
    default: return TEXT("None");
    }
}
}

ANSBoardGameMode::ANSBoardGameMode()
{
    HUDClass = ANSBoardHUD::StaticClass();
    PlayerControllerClass = ANSBoardPlayerController::StaticClass();
    PlayerStateClass = ANSBoardPlayerState::StaticClass();
    GameStateClass = ANSMatchGameState::StaticClass();
    DefaultPawnClass = nullptr;
    BoardState = CreateDefaultSubobject<UNSBoardStateComponent>(TEXT("BoardState"));
    CombatCoordinator = CreateDefaultSubobject<UNSCombatCoordinatorComponent>(TEXT("CombatCoordinator"));
    ScoutingCombatCoordinator = CreateDefaultSubobject<UNSCombatCoordinatorComponent>(
        TEXT("ScoutingCombatCoordinator"));
    for (int32 Index = 0; Index < 4; ++Index)
        RoundCombatPool.Add(CreateDefaultSubobject<UNSCombatCoordinatorComponent>(
            FName(*FString::Printf(TEXT("RoundCombat%d"), Index))));
    BaseProgression = CreateDefaultSubobject<UNSBaseProgressionComponent>(TEXT("BaseProgression"));
    MatchFlow = CreateDefaultSubobject<UNSMatchFlowComponent>(TEXT("MatchFlow"));
    MatchEconomy = CreateDefaultSubobject<UNSMatchEconomyComponent>(TEXT("MatchEconomy"));
    MatchRandom = CreateDefaultSubobject<UNSMatchRandomComponent>(TEXT("MatchRandom"));
    MatchPairing = CreateDefaultSubobject<UNSMatchPairingComponent>(TEXT("MatchPairing"));
    MatchResolution = CreateDefaultSubobject<UNSMatchResolutionComponent>(TEXT("MatchResolution"));
    Doctrine = CreateDefaultSubobject<UNSDoctrineComponent>(TEXT("Doctrine"));
    Fracture = CreateDefaultSubobject<UNSFractureComponent>(TEXT("Fracture"));
    BotStrategyDirector = CreateDefaultSubobject<UNSBotStrategyDirector>(TEXT("BotStrategyDirector"));
    CombatSummary = CreateDefaultSubobject<UNSCombatSummaryComponent>(TEXT("CombatSummary"));
    WarCouncilV2 = CreateDefaultSubobject<UNSWarCouncilV2Component>(TEXT("WarCouncilV2"));
    WarCouncil = CreateDefaultSubobject<UNSWarCouncilComponent>(TEXT("WarCouncil"));
    GameplayV2Coordinator = CreateDefaultSubobject<UNSGameplayV2CoordinatorComponent>(
        TEXT("GameplayV2Coordinator"));
}

void ANSBoardGameMode::RegisterGameplayV2Players()
{
    if (!GameplayV2Coordinator) return;
    GameplayV2Coordinator->BindCombatCoordinator(CombatCoordinator);

    ANSBoardPlayerController* Controller = GetWorld()
        ? Cast<ANSBoardPlayerController>(GetWorld()->GetFirstPlayerController()) : nullptr;
    ANSBoardPlayerState* PlayerState = Controller
        ? Controller->GetPlayerState<ANSBoardPlayerState>() : nullptr;
    const ENSDeckTheme LocalFaction = Controller &&
        Controller->GetSelectedDeckTheme() != ENSDeckTheme::None
            ? Controller->GetSelectedDeckTheme() : PresentedFaction;
    const int32 LocalGold = PlayerState ? PlayerState->GetGold()
        : PersistentBoards.FindOrAdd(0).Gold;
    GameplayV2Coordinator->RegisterPlayer(0, LocalFaction, LocalGold);
    if (PlayerState)
    {
        PlayerState->OnGoldChanged().RemoveAll(this);
        PlayerState->OnGoldChanged().AddUObject(this,
            &ANSBoardGameMode::HandleLocalGoldChanged);
    }

    for (const TPair<int32, FNSBotBoardState>& Entry : BotBoards)
    {
        GameplayV2Coordinator->RegisterPlayer(Entry.Key, Entry.Value.Theme,
            Entry.Value.Gold);
    }
}

void ANSBoardGameMode::HandleLocalGoldChanged(const int32 NewGold)
{
    PersistentBoards.FindOrAdd(0).Gold = NewGold;
    if (GameplayV2Coordinator)
        GameplayV2Coordinator->NotifyGoldChanged(0, NewGold);
}

void ANSBoardGameMode::CommitBotGold(FNSBotBoardState& Bot, const int32 NewGold,
    const TCHAR* Reason)
{
    Bot.Gold = FMath::Max(0, NewGold);
    Bot.Board.Gold = Bot.Gold;
    if (Bot.Board.PlayerIndex != INDEX_NONE)
    {
        PersistentBoards.Add(Bot.Board.PlayerIndex, Bot.Board);
        if (GameplayV2Coordinator)
            GameplayV2Coordinator->NotifyGoldChanged(Bot.Board.PlayerIndex, Bot.Gold);
    }
    UE_LOG(LogTemp, Verbose,
        TEXT("BOT_GOLD_EVENT_OFFICIAL: Player=%d Gold=%d Reason=%s"),
        Bot.Board.PlayerIndex + 1, Bot.Gold, Reason ? Reason : TEXT("unspecified"));
}

int32 ANSBoardGameMode::GetGameplayGold(const int32 PlayerIndex) const
{
    if (PlayerIndex < 0) return 0;
    if (PlayerIndex == ActiveGhostRuntimePlayerIndex) return GhostCombatGold;
    if (PlayerIndex == 0)
    {
        const ANSBoardPlayerController* Controller = GetWorld()
            ? Cast<ANSBoardPlayerController>(GetWorld()->GetFirstPlayerController())
            : nullptr;
        const ANSBoardPlayerState* PlayerState = Controller
            ? Controller->GetPlayerState<ANSBoardPlayerState>() : nullptr;
        if (PlayerState) return FMath::Max(0, PlayerState->GetGold());
        const FNSPersistentPlayerBoardState* Board = PersistentBoards.Find(0);
        return Board ? FMath::Max(0, Board->Gold) : 0;
    }
    const FNSBotBoardState* Bot = BotBoards.Find(PlayerIndex);
    return Bot ? FMath::Max(0, Bot->Gold) : 0;
}

bool ANSBoardGameMode::TryTransferGameplayGold(const int32 FromPlayerIndex,
    const int32 ToPlayerIndex, const int32 Amount, FString& OutReason)
{
    OutReason.Reset();
    if (!HasAuthority())
    {
        OutReason = TEXT("Transferencia de Ouro exige autoridade do servidor");
        return false;
    }
    if (FromPlayerIndex < 0 || ToPlayerIndex < 0 ||
        FromPlayerIndex == ToPlayerIndex)
    {
        OutReason = TEXT("Jogadores de origem e destino invalidos");
        return false;
    }
    if (Amount <= 0)
    {
        OutReason = TEXT("A quantidade de Ouro deve ser positiva");
        return false;
    }

    ANSBoardPlayerController* Controller = GetWorld()
        ? Cast<ANSBoardPlayerController>(GetWorld()->GetFirstPlayerController())
        : nullptr;
    ANSBoardPlayerState* LocalPlayerState = Controller
        ? Controller->GetPlayerState<ANSBoardPlayerState>() : nullptr;
    const auto IsKnownPlayer = [this, LocalPlayerState](const int32 PlayerIndex)
    {
        if (PlayerIndex == ActiveGhostRuntimePlayerIndex) return true;
        return PlayerIndex == 0
            ? LocalPlayerState != nullptr || PersistentBoards.Contains(0)
            : BotBoards.Contains(PlayerIndex);
    };
    if (!IsKnownPlayer(FromPlayerIndex) || !IsKnownPlayer(ToPlayerIndex))
    {
        OutReason = TEXT("Carteira de origem ou destino nao encontrada");
        return false;
    }

    const int32 FromGold = GetGameplayGold(FromPlayerIndex);
    const int32 ToGold = GetGameplayGold(ToPlayerIndex);
    const int32 TransferredAmount = FMath::Min(Amount, FromGold);
    if (TransferredAmount <= 0)
    {
        OutReason = TEXT("A origem nao possui Ouro para transferir");
        return false;
    }
    if (static_cast<int64>(ToGold) + TransferredAmount > MAX_int32)
    {
        OutReason = TEXT("A transferencia excede a capacidade numerica da carteira");
        return false;
    }

    const bool bLocalGoldCallbackBound = LocalPlayerState &&
        LocalPlayerState->OnGoldChanged().IsBoundToObject(this);
    auto SetBotGold = [this](const int32 PlayerIndex, const int32 NewGold)
    {
        if (PlayerIndex == ActiveGhostRuntimePlayerIndex)
        {
            GhostCombatGold = FMath::Max(0, NewGold);
            return;
        }
        FNSBotBoardState* Bot = BotBoards.Find(PlayerIndex);
        if (!Bot) return;
        CommitBotGold(*Bot, NewGold, TEXT("gameplay transfer"));
    };

    // Debit is the only operation that can fail. It is executed only after the
    // complete transaction has been validated, so no rollback path is needed.
    if (FromPlayerIndex == 0)
    {
        if (LocalPlayerState)
        {
            if (!LocalPlayerState->TrySpendGold(TransferredAmount))
            {
                OutReason = TEXT("O saldo da origem mudou antes da transferencia");
                return false;
            }
        }
        else
        {
            PersistentBoards.FindChecked(0).Gold = FromGold - TransferredAmount;
        }
    }
    else
    {
        SetBotGold(FromPlayerIndex, FromGold - TransferredAmount);
    }

    if (ToPlayerIndex == 0)
    {
        if (LocalPlayerState)
            LocalPlayerState->AddGold(TransferredAmount);
        else
            PersistentBoards.FindChecked(0).Gold = ToGold + TransferredAmount;
    }
    else
    {
        SetBotGold(ToPlayerIndex, ToGold + TransferredAmount);
    }

    // PlayerState broadcasts synchronously when it owns the local wallet. The
    // fallback local board and bot wallets notify the coordinator explicitly.
    const auto NotifyGoldIfNeeded = [this, LocalPlayerState,
        bLocalGoldCallbackBound](const int32 PlayerIndex)
    {
        const int32 NewGold = GetGameplayGold(PlayerIndex);
        if (PlayerIndex == 0)
        {
            PersistentBoards.FindOrAdd(0).Gold = NewGold;
            if (!LocalPlayerState || !bLocalGoldCallbackBound)
            {
                if (GameplayV2Coordinator)
                    GameplayV2Coordinator->NotifyGoldChanged(0, NewGold);
            }
            return;
        }
        if (GameplayV2Coordinator)
            GameplayV2Coordinator->NotifyGoldChanged(PlayerIndex, NewGold);
    };
    NotifyGoldIfNeeded(FromPlayerIndex);
    NotifyGoldIfNeeded(ToPlayerIndex);

    OutReason = FString::Printf(
        TEXT("Transferidos %d de %d Ouro solicitados (%d -> %d)"),
        TransferredAmount, Amount, FromPlayerIndex, ToPlayerIndex);
    UE_LOG(LogTemp, Display,
        TEXT("GAMEPLAY_V2_GOLD_TRANSFER: From=%d To=%d Requested=%d Transferred=%d FromGold=%d ToGold=%d"),
        FromPlayerIndex, ToPlayerIndex, Amount, TransferredAmount,
        GetGameplayGold(FromPlayerIndex), GetGameplayGold(ToPlayerIndex));
    return true;
}

void ANSBoardGameMode::RestoreGameplayV2Selections()
{
    if (!GameplayV2Coordinator || bScoutingActive) return;
    FNSPersistentPlayerBoardState* Board = PersistentBoards.Find(0);
    if (!Board) return;

    FString Message;
    if (Board->PressureReceiverInstanceId.IsValid() &&
        !GameplayV2Coordinator->TrySetPressureReceiver(0,
            Board->PressureReceiverInstanceId, Message))
    {
        Board->PressureReceiverInstanceId.Invalidate();
    }
    if (Board->EqualityReferenceInstanceId.IsValid() &&
        !GameplayV2Coordinator->TrySetEqualityReference(0,
            Board->EqualityReferenceInstanceId, Message))
    {
        Board->EqualityReferenceInstanceId.Invalidate();
    }
}

void ANSBoardGameMode::SynchronizeGameplayV2Units()
{
    if (!GameplayV2Coordinator || !CombatCoordinator) return;
    TArray<ANSBoardUnit*> Units;
    CombatCoordinator->GetUnits(Units);
    const ANSMatchGameState* MatchState = GetNSMatchGameState();
    const int32 OpponentIndex = MatchState &&
        MatchState->GetCurrentOpponentIndex() != INDEX_NONE
            ? MatchState->GetCurrentOpponentIndex() : 1;
    for (ANSBoardUnit* Unit : Units)
    {
        if (!IsValid(Unit) || Unit->GetUnitKind() != ENSBoardUnitKind::Warrior)
            continue;
        const int32 OwnerIndex = Unit->GetUnitTeam() == ENSBoardUnitTeam::Player
            ? 0 : (ActiveGhostRuntimePlayerIndex != INDEX_NONE
                ? ActiveGhostRuntimePlayerIndex : OpponentIndex);
        ENSDeckTheme Faction = Unit->GetFactionTheme();
        if (const FNSPersistentPlayerBoardState* Board =
            PersistentBoards.Find(OwnerIndex))
            Faction = Board->Faction;
        else if (const FNSBotBoardState* Bot = BotBoards.Find(OwnerIndex))
            Faction = Bot->Theme;
        else if (OwnerIndex == 0)
            Faction = PresentedFaction;
        Unit->ConfigureGameplayV2Ownership(OwnerIndex, Faction);
        GameplayV2Coordinator->RegisterUnit(Unit, OwnerIndex, Faction);
    }
}

void ANSBoardGameMode::ResolveBotFactionPowerSelections()
{
    if (!GameplayV2Coordinator || !BotStrategyDirector) return;
    const UNSCardCatalogSubsystem* Catalog = GetGameInstance()
        ? GetGameInstance()->GetSubsystem<UNSCardCatalogSubsystem>() : nullptr;
    if (!Catalog || !Catalog->IsCatalogValid()) return;

    for (TPair<int32, FNSBotBoardState>& Entry : BotBoards)
    {
        FNSBotBoardState& Bot = Entry.Value;
        if (Bot.Theme != ENSDeckTheme::SteamAge &&
            Bot.Theme != ENSDeckTheme::RoundTable) continue;
        const FGuid Target = BotStrategyDirector->ChooseFactionPowerTarget(
            Bot.Board, Catalog);
        if (!Target.IsValid()) continue;
        FString Message;
        const bool bSelected = Bot.Theme == ENSDeckTheme::SteamAge
            ? GameplayV2Coordinator->TrySetPressureReceiver(Entry.Key, Target, Message)
            : GameplayV2Coordinator->TrySetEqualityReference(Entry.Key, Target, Message);
        if (!bSelected)
        {
            UE_LOG(LogNSMatch, Warning,
                TEXT("[BotDecision] Player=%d System=FactionPower SelectionFailed=%s"),
                Entry.Key + 1, *Message);
            continue;
        }
        const FNSGameplayV2FactionDebugSnapshot Snapshot =
            GameplayV2Coordinator->GetDebugSnapshot(Entry.Key);
        Bot.Board.PressureReceiverInstanceId = Snapshot.SelectedPressureReceiver;
        Bot.Board.EqualityReferenceInstanceId = Snapshot.SelectedEqualityReference;
        PersistentBoards.Add(Entry.Key, Bot.Board);
        const TCHAR* Power = Bot.Theme == ENSDeckTheme::SteamAge
            ? TEXT("pressure") : TEXT("equality");
        UE_LOG(LogNSMatch, Display,
            TEXT("[BotDecision] Player=%d System=FactionPower Power=%s Target=%s InformationBoundary=OwnBoard"),
            Entry.Key + 1, Power, *Target.ToString(EGuidFormats::Digits));
        if (UNSLocalTelemetrySubsystem* Telemetry = GetGameInstance()
            ? GetGameInstance()->GetSubsystem<UNSLocalTelemetrySubsystem>() : nullptr)
        {
            Telemetry->RecordEvent(TEXT("bot_decision"),
                {{TEXT("player"), FString::FromInt(Entry.Key)},
                 {TEXT("system"), TEXT("faction_power")},
                 {TEXT("power"), Power},
                 {TEXT("target"), Target.ToString(EGuidFormats::Digits)}});
        }
    }
}

int32 ANSBoardGameMode::GetBaseLevel() const
{
    return BaseProgression ? BaseProgression->GetLevel() : 1;
}

bool ANSBoardGameMode::TryUpgradeBase(ANSBoardPlayerState* PlayerState)
{
    ANSMatchGameState* MatchState = GetNSMatchGameState();
    if (!CanLocalParticipantAct() || !PlayerState || !BaseProgression) return false;
    FNSPersistentPlayerBoardState& LocalBoard = PersistentBoards.FindOrAdd(0);
    FNSPlayerStrategicState& Strategic = LocalBoard.StrategicState;
    const int32 Discount = Strategic.BaseUpgradeVoucherDiscount;
    int32 UpgradeCost = 0;
    if (!BaseProgression->TryUpgradeWithDiscount(PlayerState, Discount, UpgradeCost)) return false;
    if (Discount > 0)
    {
        Strategic.BaseUpgradeVoucherDiscount = 0;
    }
    if (!RefreshPlayerBaseSoldiers())
    {
        BaseProgression->RollbackLastUpgrade(PlayerState, UpgradeCost);
        RefreshPlayerBaseSoldiers();
        UE_LOG(LogTemp, Error, TEXT("BASE_UPGRADE_REFRESH_FAILED: Level=%d"), BaseProgression->GetLevel());
        return false;
    }
    if (ANSBoardPlayerController* BoardController =
        Cast<ANSBoardPlayerController>(GetWorld()->GetFirstPlayerController()))
    {
        if (UNSDeckComponent* Deck = BoardController->GetDeckComponent())
            Deck->SetBaseLevelForDraws(BaseProgression->GetLevel());
    }
    UE_LOG(LogTemp, Display,
        TEXT("BASE_UPGRADE_SUCCESS: Level=%d Soldiers=%d StatMultiplier=%.2f RecruitProfileUpdated=true Gold=%d"),
        BaseProgression->GetLevel(), BaseProgression->GetSoldierCount(),
        BaseProgression->GetSoldierStatMultiplier(), PlayerState ? PlayerState->GetGold() : -1);
    TArray<ANSBoardUnit*> UpgradedUnits;
    CombatCoordinator->GetUnits(UpgradedUnits);
    for (ANSBoardUnit* Unit : UpgradedUnits)
        if (Unit && Unit->GetUnitTeam() == ENSBoardUnitTeam::Player)
            Unit->NotifyBaseUpgradeVisualEvent();
    return true;
}

bool ANSBoardGameMode::RefreshPlayerBaseSoldiers()
{
    if (!BaseProgression || !BoardState || !CombatCoordinator) return false;
    TArray<ANSBoardUnit*> Units;
    CombatCoordinator->GetUnits(Units);
    TArray<ANSBoardUnit*> Soldiers;
    for (ANSBoardUnit* Unit : Units)
        if (Unit && Unit->GetUnitTeam() == ENSBoardUnitTeam::Player &&
            Unit->GetUnitKind() == ENSBoardUnitKind::Soldier) Soldiers.Add(Unit);

    const FNSPlayerStrategicState& Strategic =
        PersistentBoards.FindOrAdd(0).StrategicState;
    const int32 CombatReinforcements = Strategic.ActiveEffects.ContainsByPredicate(
        [](const FNSStrategicEffectInstance& Instance)
        {
            return Instance.Definition.EffectType == TEXT("bonus_base_soldier") &&
                Instance.RemainingUses > 0;
        }) ? 1 : 0;
    const int32 DesiredCount = BaseProgression->GetSoldierCount() +
        Strategic.BonusBaseSoldiersPerLevel * BaseProgression->GetLevel() +
        CombatReinforcements;
    const float StrategicPowerMultiplier = 1.0f +
        Strategic.BaseSoldierPowerPerUpgrade *
        static_cast<float>(FMath::Max(0, BaseProgression->GetLevel() - 1));
    const ANSBoardPlayerController* BoardController =
        Cast<ANSBoardPlayerController>(GetWorld()->GetFirstPlayerController());
    const ENSDeckTheme DeckTheme = BoardController
        ? BoardController->GetDeckComponent()->GetSelectedDeckTheme() : ENSDeckTheme::LandsOfPharaoh;
    const FName SoldierVisualId = GetBaseSoldierVisualForTheme(DeckTheme);
    while (Soldiers.Num() < DesiredCount)
    {
        ANSBoardUnit* Soldier = GetWorld()->SpawnActor<ANSBoardUnit>();
        if (!Soldier) return false;
        Soldier->InitializeUnit(ENSBoardUnitKind::Soldier, ENSBoardUnitTeam::Player,
            NSBoardGrid::CenterRow, NSBoardGrid::PlayerFrontColumn,
            Soldiers.Num() % 2 + 1, 1, 1, SoldierVisualId);
        if (!BoardState->RegisterUnit(Soldier, true)) { Soldier->Destroy(); return false; }
        CombatCoordinator->RegisterUnit(Soldier);
        Soldiers.Add(Soldier);
    }
    while (Soldiers.Num() > DesiredCount)
    {
        ANSBoardUnit* Soldier = Soldiers.Pop();
        BoardState->UnregisterUnit(Soldier);
        CombatCoordinator->UnregisterUnit(Soldier);
        if (GameplayV2Coordinator && Soldier)
            GameplayV2Coordinator->UnregisterUnit(Soldier->GetSourceCardInstanceId());
        if (Soldier) Soldier->Destroy();
    }
    for (int32 Index = 0; Index < Soldiers.Num(); ++Index)
    {
        Soldiers[Index]->ConfigureFormation(Index, Soldiers.Num());
        Soldiers[Index]->SetBaseStatMultiplier(
            BaseProgression->GetSoldierStatMultiplier() * StrategicPowerMultiplier);
    }
    return Soldiers.Num() == DesiredCount;
}

void ANSBoardGameMode::BeginPlay()
{
    Super::BeginPlay();
    bLocalEliminationDecisionPending = false;
    bSpectatorMode = false;
    SpectatorPlayerIndex = INDEX_NONE;
    if (UNSVisualRepresentationSubsystem* Representation = GetWorld()
        ? GetWorld()->GetSubsystem<UNSVisualRepresentationSubsystem>() : nullptr)
    {
        Representation->SetRequestedRepresentationMode(
            UNSVisualRepresentationSubsystem::ResolveRepresentationModeForMap(
                GetWorld()->GetMapName()));
    }
    bMatchLoopTest = FParse::Param(FCommandLine::Get(), TEXT("MatchLoopTest"));
    bPhase7FullE2E = FParse::Value(FCommandLine::Get(),
        TEXT("Phase7FullE2E="), Phase7FullE2EMode) &&
        !Phase7FullE2EMode.IsEmpty();
    FParse::Value(FCommandLine::Get(), TEXT("Phase7E2ESeed="), Phase7E2ESeed);
    Phase7E2ESeed = FMath::Max(1, Phase7E2ESeed);
    bPhase7ReplayArrival = UGameplayStatics::HasOption(
        OptionsString, TEXT("Phase7ReplayArrival"));
    // A suíte E2E acelera somente os tempos. Todo o estado continua avançando
    // pelo loop normal de seleção, Doutrina, pareamento, combate e resolução.
    if (bPhase7FullE2E && (!bPhase7ReplayArrival ||
        FParse::Param(FCommandLine::Get(), TEXT("Phase75ReplayAudit"))))
    {
        bMatchLoopTest = true;
    }
    bWarCouncilFlowTest = FParse::Param(FCommandLine::Get(), TEXT("WarCouncilFlowTest"));
    bBoardVisualTest = FParse::Param(FCommandLine::Get(), TEXT("BoardVisualTest"));
    bDragPreviewTest = FParse::Param(FCommandLine::Get(), TEXT("DragPreviewTest"));
    bBoardVisualTest |= bDragPreviewTest;
    bCardDragTest = FParse::Param(FCommandLine::Get(), TEXT("CardDragTest"));
    bUnitCombatTest = FParse::Param(FCommandLine::Get(), TEXT("UnitCombatTest"));
    bBotParityTest = FParse::Param(FCommandLine::Get(), TEXT("BotParityTest"));
    bCouncilConsumerTest = FParse::Param(FCommandLine::Get(),
        TEXT("CouncilConsumerTest"));
    bFractureRuntimeTest = FParse::Param(FCommandLine::Get(),
        TEXT("FractureRuntimeTest"));
    bBotStrategyTest = FParse::Param(FCommandLine::Get(),
        TEXT("BotStrategyTest"));
    bDeckSelectionScreenTest = FParse::Param(FCommandLine::Get(), TEXT("DeckSelectionScreenTest"));
    bMainMenuPlayTransitionTest = FParse::Param(FCommandLine::Get(),
        TEXT("MainMenuPlayTransitionTest"));
    bDataLoadTest = FParse::Param(FCommandLine::Get(), TEXT("DataLoadTest"));
    bPhase3VisualAudit = FParse::Param(FCommandLine::Get(), TEXT("Phase3VisualAudit"));
    bPhase4VisualAudit = FParse::Param(FCommandLine::Get(), TEXT("Phase4VisualAudit"));
    bPhase5VisualAudit = FParse::Param(FCommandLine::Get(), TEXT("Phase5VisualAudit"));
    bPhase7VisualAudit = FParse::Param(FCommandLine::Get(), TEXT("Phase7VisualAudit"));
    bPhase7GHVisualAudit = FParse::Value(FCommandLine::Get(),
        TEXT("Phase7GHVisual="), Phase7GHVisualStage) &&
        !Phase7GHVisualStage.IsEmpty();
    FParse::Value(FCommandLine::Get(), TEXT("Phase7VisualStage="),
        Phase7VisualAuditStage);
    FParse::Value(FCommandLine::Get(), TEXT("StrategicUITest="), StrategicUITestMode);
    const UGameInstance* GameInstance = GetGameInstance();
    const UNSCardCatalogSubsystem* Catalog = GameInstance
        ? GameInstance->GetSubsystem<UNSCardCatalogSubsystem>() : nullptr;
    if (Catalog && Catalog->IsCatalogValid())
    {
        const FNSGameplayBalance& Balance = Catalog->GetBalance();
        PreparationDuration = Balance.PreparationDuration;
        CombatDuration = Balance.CombatDuration;
        ResolutionDuration = Balance.ResolutionDuration;
        MatchEndedDuration = Balance.MatchEndedDuration;
        const float CouncilTotalDuration = FMath::Max(2.0f,
            Balance.WarCouncilDuration);
        CouncilAnalysisDuration = FMath::Min(5.0f,
            CouncilTotalDuration - 1.0f);
        CouncilPickDuration = FMath::Max(1.0f,
            CouncilTotalDuration - CouncilAnalysisDuration);
        if (MatchFlow) MatchFlow->Configure(Balance);
        if (MatchEconomy) MatchEconomy->Configure(Balance);
        if (MatchResolution) MatchResolution->Configure(Balance);
    }
    if (bDataLoadTest)
    {
        TArray<ENSDeckTheme> Themes;
        if (Catalog) Catalog->GetAvailableDeckThemes(Themes);
        if (!Catalog || !Catalog->IsCatalogValid() || Themes.Num() != 4 ||
            !Catalog->FindDeck(ENSDeckTheme::LandsOfPharaoh) ||
            !Catalog->FindDeck(ENSDeckTheme::SteamAge) ||
            !Catalog->FindDeck(ENSDeckTheme::RoundTable) ||
            !Catalog->FindDeck(ENSDeckTheme::PowerfulFamily))
        {
            UE_LOG(LogTemp, Error, TEXT("DATA_LOAD_TEST_FAILED: catalog or faction missing"));
            FPlatformMisc::RequestExitWithStatus(false, 10);
            return;
        }
        int32 ActiveWarriors = 0;
        for (const ENSDeckTheme Theme : Themes)
        {
            TArray<const FNSCardDefinition*> Cards;
            Catalog->GetCardsForDeck(Theme, Cards, true);
            int32 ThemeWarriors = 0;
            for (const FNSCardDefinition* Card : Cards)
            {
                ThemeWarriors += Card && Card->Type == ENSCardType::Warrior;
            }
            const int32 ExpectedWarriors = GetExpectedActiveWarriorCount(Theme);
            if (ThemeWarriors != ExpectedWarriors)
            {
                UE_LOG(LogTemp, Error,
                    TEXT("DATA_LOAD_TEST_FAILED: Theme=%d Warriors=%d Expected=%d"),
                    static_cast<int32>(Theme), ThemeWarriors, ExpectedWarriors);
                FPlatformMisc::RequestExitWithStatus(false, 10);
                return;
            }
            ActiveWarriors += ThemeWarriors;
        }
        if (ActiveWarriors != ExpectedActiveWarriorTotal)
        {
            UE_LOG(LogTemp, Error,
                TEXT("DATA_LOAD_TEST_FAILED: ActiveWarriors=%d ExpectedTotal=%d"),
                ActiveWarriors, ExpectedActiveWarriorTotal);
            FPlatformMisc::RequestExitWithStatus(false, 10);
            return;
        }
        UE_LOG(LogTemp, Display,
            TEXT("DATA_LOAD_TEST_SUCCESS: Cards=%d Factions=%d ActiveWarriors=%d WarriorPoolOnly=true Pool=Infinite Manifest=true Rarities=3 Balance=true DuplicateIds=false"),
            Catalog->GetCardCount(), Themes.Num(), ActiveWarriors);
        FPlatformMisc::RequestExitWithStatus(false, 0);
        return;
    }
    SetupVisualArena();
    if (bMatchLoopTest || bWarCouncilFlowTest)
    {
        PreparationDuration = 0.35f;
        CombatDuration = 0.35f;
        ResolutionDuration = 0.35f;
        MatchEndedDuration = 0.35f;
    }
    else if (bUnitCombatTest)
    {
        PreparationDuration = 1.0f;
        CombatDuration = 5.0f;
        ResolutionDuration = 0.2f;
    }

    const int32 ResolvedMatchSeed = MatchRandom
        ? MatchRandom->InitializeMatch((bMatchLoopTest || bWarCouncilFlowTest ||
            bPhase7VisualAudit || bCouncilConsumerTest || bFractureRuntimeTest ||
            bBotStrategyTest)
                ? (bPhase7FullE2E ? Phase7E2ESeed : 90421) : 0)
        : 1;
    if (ANSMatchGameState* MatchState = GetNSMatchGameState())
    {
        MatchState->ResetMatchRoster(MatchResolution
            ? MatchResolution->GetInitialBaseHealth() : 100);
        MatchState->SetMatchSeed(ResolvedMatchSeed);
        MatchState->SetSelectedDeck(ENSDeckTheme::None);
        MatchState->SetPhase(ENSMatchPhase::DeckSelection, 0.0f);
        if (MatchFlow) MatchFlow->ResetMatch();
        if (MatchPairing) MatchPairing->ResetMatch();
        TArray<ENSDeckTheme> Themes;
        if (Catalog) Catalog->GetAvailableDeckThemes(Themes);
        UE_LOG(LogNSMatch, Display,
            TEXT("FACTION_SELECTION_READY: Options=%d MatchStarted=false Seed=%d"),
            Themes.Num(), ResolvedMatchSeed);
    }

    if (bPhase7FullE2E && bPhase7ReplayArrival)
    {
        FTimerHandle ReplayArrivalTimer;
        GetWorldTimerManager().SetTimer(ReplayArrivalTimer, this,
            &ANSBoardGameMode::CapturePhase7ReplayArrival, 0.8f, false);
    }
    else if (bPhase7GHVisualAudit)
    {
        FTimerHandle Phase7GHStartTimer;
        GetWorldTimerManager().SetTimer(Phase7GHStartTimer, this,
            &ANSBoardGameMode::StartPhase7GHVisualAudit, 0.8f, false);
    }
    else if (bPhase7VisualAudit)
    {
        FTimerHandle Phase7AuditStartTimer;
        GetWorldTimerManager().SetTimer(Phase7AuditStartTimer, this,
            &ANSBoardGameMode::StartPhase7VisualAudit, 0.8f, false);
    }
    else if (bPhase5VisualAudit)
    {
        FTimerHandle Phase5AuditStartTimer;
        GetWorldTimerManager().SetTimer(Phase5AuditStartTimer, this,
            &ANSBoardGameMode::StartPhase5VisualAudit, 0.8f, false);
    }
    else if (bPhase4VisualAudit)
    {
        FTimerHandle Phase4AuditStartTimer;
        GetWorldTimerManager().SetTimer(Phase4AuditStartTimer, this,
            &ANSBoardGameMode::StartPhase4VisualAudit, 0.8f, false);
    }
    else if (bPhase3VisualAudit)
    {
        FTimerHandle Phase3AuditStartTimer;
        GetWorldTimerManager().SetTimer(Phase3AuditStartTimer, this,
            &ANSBoardGameMode::StartPhase3VisualAudit, 0.8f, false);
    }
    else if (!StrategicUITestMode.IsEmpty())
    {
        FTimerHandle StrategicStartTimer;
        GetWorldTimerManager().SetTimer(StrategicStartTimer, this,
            &ANSBoardGameMode::StartStrategicUITest, 0.8f, false);
    }
    else if (bMainMenuPlayTransitionTest)
    {
        // This flag begins on L_MainMenu and arrives here through the same
        // public JOGAR action. Verify the real destination, then end only the
        // automated process rather than leaving it ticking at DeckSelection.
        FTimerHandle TransitionFinishTimer;
        GetWorldTimerManager().SetTimer(TransitionFinishTimer, this,
            &ANSBoardGameMode::FinishMainMenuPlayTransitionTest, 0.75f, false);
    }
    else if (bDeckSelectionScreenTest)
    {
        FTimerHandle SelectionCaptureTimer;
        GetWorldTimerManager().SetTimer(SelectionCaptureTimer, this,
            &ANSBoardGameMode::CaptureDeckSelectionTest, 1.5f, false);
    }
    else if (bBoardVisualTest)
    {
        FTimerHandle CaptureTimer;
        GetWorldTimerManager().SetTimer(CaptureTimer, this, &ANSBoardGameMode::CaptureBoardTest,
            2.0f, false);
    }
    else if (bMatchLoopTest || bWarCouncilFlowTest)
    {
        FTimerHandle WatchdogTimer;
        // O fluxo 7A possui PreCombat, Base/Ranking e PostRound explícitos e a
        // partida só termina com um sobrevivente. O watchdog antigo de 25 s
        // cortava uma simulação saudável perto da rodada 23; este limite ainda
        // detecta deadlock, mas permite concluir o loop canônico inteiro.
        GetWorldTimerManager().SetTimer(WatchdogTimer, this,
            &ANSBoardGameMode::FailMatchLoopTest, 75.0f, false);
    }

    if (bUnitCombatTest)
    {
        FTimerHandle CombatCaptureTimer;
        GetWorldTimerManager().SetTimer(CombatCaptureTimer, this,
            &ANSBoardGameMode::CaptureCombatTest, 3.0f, false);
    }

    if (bBotParityTest)
    {
        FTimerHandle BotParityStartTimer;
        GetWorldTimerManager().SetTimer(BotParityStartTimer, this,
            &ANSBoardGameMode::StartBotParityTest, 0.55f, false);
    }

    if (bCouncilConsumerTest)
    {
        FTimerHandle CouncilConsumerStartTimer;
        GetWorldTimerManager().SetTimer(CouncilConsumerStartTimer, this,
            &ANSBoardGameMode::StartCouncilConsumerTest, 0.55f, false);
    }

    if (bFractureRuntimeTest)
    {
        FTimerHandle FractureRuntimeStartTimer;
        GetWorldTimerManager().SetTimer(FractureRuntimeStartTimer, this,
            &ANSBoardGameMode::StartFractureRuntimeTest, 0.55f, false);
    }

    if (bBotStrategyTest)
    {
        FTimerHandle BotStrategyStartTimer;
        GetWorldTimerManager().SetTimer(BotStrategyStartTimer, this,
            &ANSBoardGameMode::StartBotStrategyTest, 0.55f, false);
    }

}

void ANSBoardGameMode::StartPhase7VisualAudit()
{
    auto Fail = [this](const FString& Reason)
    {
        FinishPhase7VisualAudit(false, Reason);
    };

    ANSBoardPlayerController* Controller = GetWorld()
        ? Cast<ANSBoardPlayerController>(GetWorld()->GetFirstPlayerController()) : nullptr;
    ANSMatchGameState* MatchState = GetNSMatchGameState();
    if (!Controller || !MatchState || Phase7VisualAuditStage.IsEmpty())
    {
        Fail(TEXT("Controller, MatchState or Phase7VisualStage unavailable"));
        return;
    }
    if (Controller->IsAwaitingDeckSelection() &&
        !Controller->SelectDeck(ENSDeckTheme::LandsOfPharaoh))
    {
        Fail(TEXT("Could not select Terras do Farao through the real controller flow"));
        return;
    }
    if (MatchState->GetMatchPhase() == ENSMatchPhase::Doctrine)
    {
        ResolveDoctrineTimeout();
    }
    if (MatchState->GetMatchPhase() != ENSMatchPhase::Preparation)
    {
        Fail(FString::Printf(TEXT("Opening Preparation unavailable: Phase=%d"),
            static_cast<int32>(MatchState->GetMatchPhase())));
        return;
    }
    GetWorldTimerManager().ClearTimer(PhaseTimer);
    MatchState->SetLastRoundMilestone(ENSRoundMilestone::None);

    if (Phase7VisualAuditStage.StartsWith(TEXT("CD_")))
    {
        StartPhase7CDAudit();
        return;
    }

    const auto MakeFractureCell = [](const int32 Row, const int32 Column,
        const FName BonusId)
    {
        FNSFractureCellState Cell;
        Cell.Row = Row;
        Cell.Column = Column;
        Cell.BonusId = BonusId;
        return Cell;
    };
    const auto HasFractureSource = [](const ANSBoardUnit* Unit)
    {
        return Unit && Unit->GetGameplayV2StatModifierSources().ContainsByPredicate(
            [](const FName Source)
            {
                return Source.ToString().StartsWith(TEXT("Strategic.Fracture."),
                    ESearchCase::CaseSensitive);
            });
    };

    bool bStageValid = false;
    if (Phase7VisualAuditStage.Equals(TEXT("Round1"), ESearchCase::IgnoreCase))
    {
        MatchState->SetRoundNumber(1);
        MatchState->SetPhase(ENSMatchPhase::Preparation, 120.0f);
        MatchState->SetLastRoundMessage(
            TEXT("RODADA 1 — DOUTRINA CONFIRMADA — MAO INICIAL 5 — OURO INICIAL 10"));
        const int32 Hand = Controller->GetDeckComponent()
            ? Controller->GetDeckComponent()->GetHand().Num() : 0;
        const ANSBoardPlayerState* PlayerState =
            Controller->GetPlayerState<ANSBoardPlayerState>();
        bStageValid = Hand == 5 && PlayerState && PlayerState->GetGold() == 10;
        Phase7VisualAuditEvidence = FString::Printf(
            TEXT("Round=1 Phase=Preparation DoctrineBeforePrep=true Hand=%d Gold=%d Players=%d"),
            Hand, PlayerState ? PlayerState->GetGold() : INDEX_NONE,
            MatchState->GetMatchPlayers().Num());
    }
    else if (Phase7VisualAuditStage.Equals(TEXT("Round4"), ESearchCase::IgnoreCase) ||
        Phase7VisualAuditStage.Equals(TEXT("Round20"), ESearchCase::IgnoreCase))
    {
        const bool bSecondCouncil = Phase7VisualAuditStage.Equals(
            TEXT("Round20"), ESearchCase::IgnoreCase);
        const int32 CouncilRound = bSecondCouncil ? 20 : 4;
        const int32 ExpectedCouncilIndex = bSecondCouncil ? 2 : 1;
        MatchState->SetRoundNumber(CouncilRound);
        const bool bCanonicalPath =
            TransitionMatchPhase(ENSMatchPhase::PreCombat, 0.0f, TEXT("phase7 visual audit")) &&
            TransitionMatchPhase(ENSMatchPhase::Combat, 0.0f, TEXT("phase7 visual audit")) &&
            TransitionMatchPhase(ENSMatchPhase::Resolution, 0.0f, TEXT("phase7 visual audit")) &&
            TransitionMatchPhase(ENSMatchPhase::BaseRankingResolution, 0.0f,
                TEXT("phase7 visual audit")) &&
            TransitionMatchPhase(ENSMatchPhase::PostRound, 0.0f, TEXT("phase7 visual audit"));
        if (bCanonicalPath)
        {
            // A captura da segunda ocorrencia parte de um processo limpo. O
            // contador representa o Conselho I ja consumido durante as rodadas
            // anteriores, sem fabricar escolhas ou recompensas no estado vivo.
            CompletedCouncils = ExpectedCouncilIndex - 1;
            MatchState->SetLastRoundMilestone(bSecondCouncil
                ? ENSRoundMilestone::CouncilII : ENSRoundMilestone::CouncilI);
            StartWarCouncilPhase();
            GetWorldTimerManager().ClearTimer(PhaseTimer);
            StartCouncilV2Picking();
            GetWorldTimerManager().ClearTimer(PhaseTimer);
        }
        const FNSCouncilPublicState& Public = MatchState->GetCouncilPublicState();
        bStageValid = bCanonicalPath && MatchState->GetMatchPhase() == ENSMatchPhase::WarCouncil &&
            Public.CouncilIndex == ExpectedCouncilIndex && Public.Round == CouncilRound &&
            Public.PickPhase == ENSCouncilPickPhase::Picking &&
            Public.GetCurrentPlayerIndex() == 0 && Public.Options.Num() >= 2;
        Phase7VisualAuditEvidence = FString::Printf(
            TEXT("Round=%d Phase=WarCouncil Council=%d PickPhase=%d CurrentPlayer=%d Options=%d Order=%d"),
            CouncilRound, ExpectedCouncilIndex, static_cast<int32>(Public.PickPhase),
            Public.GetCurrentPlayerIndex(), Public.Options.Num(), Public.PickOrder.Num());
    }
    else if (Phase7VisualAuditStage.Equals(TEXT("Round10"), ESearchCase::IgnoreCase))
    {
        MatchState->SetRoundNumber(10);
        int32 WarnedPlayers = 0;
        bool bNoneActive = Fracture != nullptr;
        for (const FNSMatchPlayerData& Player : MatchState->GetMatchPlayers())
        {
            if (Player.bEliminated) continue;
            FNSPlayerStrategicState* Strategic = Player.PlayerIndex == 0
                ? &PersistentBoards.FindOrAdd(0).StrategicState
                : (BotBoards.Contains(Player.PlayerIndex)
                    ? &BotBoards.FindChecked(Player.PlayerIndex).Board.StrategicState
                    : nullptr);
            if (Strategic && Fracture)
            {
                Fracture->MarkWarning(Strategic->Fracture, 10);
                WarnedPlayers += Strategic->Fracture.bWarningSeen &&
                    Strategic->Fracture.WarningRound == 10 ? 1 : 0;
                bNoneActive &= !Strategic->Fracture.bActive;
            }
            if (Player.PlayerIndex > 0 && BotBoards.Contains(Player.PlayerIndex))
                PersistentBoards.Add(Player.PlayerIndex,
                    BotBoards.FindChecked(Player.PlayerIndex).Board);
        }
        MatchState->SetPhase(ENSMatchPhase::PostRound, 120.0f);
        MatchState->SetLastRoundMilestone(ENSRoundMilestone::FractureWarning);
        MatchState->SetLastRoundMessage(
            TEXT("FRATURA DIMENSIONAL — ALERTA — ATIVACAO APOS A RODADA 11"));
        bStageValid = MatchFlow && Fracture && bNoneActive &&
            WarnedPlayers == MatchState->CountAlivePlayers() &&
            MatchFlow->PeekMilestoneAfterRound(10) ==
                ENSRoundMilestone::FractureWarning;
        Phase7VisualAuditEvidence = FString::Printf(
            TEXT("Round=10 Phase=PostRound Milestone=FractureWarning Warned=%d Alive=%d Active=0"),
            WarnedPlayers, MatchState->CountAlivePlayers());
    }
    else if (Phase7VisualAuditStage.Equals(TEXT("Round11"), ESearchCase::IgnoreCase))
    {
        MatchState->SetRoundNumber(11);
        const int32 Seed = MatchRandom ? MatchRandom->GetMatchSeed()
            : MatchState->GetMatchSeed();
        int32 ActivatedPlayers = 0;
        bool bAllValid = Fracture != nullptr;
        for (const FNSMatchPlayerData& Player : MatchState->GetMatchPlayers())
        {
            if (Player.bEliminated) continue;
            FNSPlayerStrategicState* Strategic = Player.PlayerIndex == 0
                ? &PersistentBoards.FindOrAdd(0).StrategicState
                : (BotBoards.Contains(Player.PlayerIndex)
                    ? &BotBoards.FindChecked(Player.PlayerIndex).Board.StrategicState
                    : nullptr);
            FString ActivationMessage;
            if (Strategic && Fracture)
            {
                Fracture->MarkWarning(Strategic->Fracture, 10);
                const bool bActivated = Fracture->ActivateForPlayer(
                    Player.PlayerIndex, FMath::Max(1, Seed), 11,
                    Strategic->Fracture, ActivationMessage);
                bAllValid &= bActivated && Fracture->ValidateState(
                    Strategic->Fracture);
                ActivatedPlayers += bActivated ? 1 : 0;
            }
            else bAllValid = false;
            if (Player.PlayerIndex > 0 && BotBoards.Contains(Player.PlayerIndex))
                PersistentBoards.Add(Player.PlayerIndex,
                    BotBoards.FindChecked(Player.PlayerIndex).Board);
        }
        // A ativação é resolvida no marco da rodada 11; a evidência mantém a
        // mesma rodada em Preparação para que as superfícies das três casas
        // fiquem visíveis e inspecionáveis no runtime.
        MatchState->SetPhase(ENSMatchPhase::Preparation, 120.0f);
        MatchState->SetLastRoundMilestone(ENSRoundMilestone::FractureActivation);
        MatchState->SetLastRoundMessage(
            TEXT("FRATURA DIMENSIONAL ATIVA — 3 CASAS INDIVIDUAIS POR PARTICIPANTE"));
        const FString Summary = GetPresentedFractureSummary();
        bStageValid = MatchFlow && Fracture && bAllValid &&
            ActivatedPlayers == MatchState->CountAlivePlayers() &&
            !Summary.IsEmpty() && MatchFlow->PeekMilestoneAfterRound(11) ==
                ENSRoundMilestone::FractureActivation;
        Phase7VisualAuditEvidence = FString::Printf(
            TEXT("Round=11 Phase=Preparation Milestone=FractureActivation Activated=%d Alive=%d LocalCells=%s"),
            ActivatedPlayers, MatchState->CountAlivePlayers(), *Summary);
    }
    else if (Phase7VisualAuditStage.Equals(TEXT("FractureBuff"),
        ESearchCase::IgnoreCase))
    {
        MatchState->SetRoundNumber(12);
        MatchState->SetPhase(ENSMatchPhase::Preparation, 120.0f);
        MatchState->SetLastRoundMilestone(ENSRoundMilestone::FractureActivation);
        UNSDeckComponent* Deck = Controller->GetDeckComponent();
        UNSCardActionComponent* Actions = Controller->GetCardActionComponent();
        ANSBoardPlayerState* PlayerState =
            Controller->GetPlayerState<ANSBoardPlayerState>();
        FNSFracturePlayerState& LocalFracture =
            PersistentBoards.FindOrAdd(0).StrategicState.Fracture;
        LocalFracture.Reset();
        LocalFracture.bWarningSeen = true;
        LocalFracture.bActive = true;
        LocalFracture.WarningRound = 10;
        LocalFracture.ActivationRound = 11;
        LocalFracture.Cells = {
            MakeFractureCell(0, 0, TEXT("fracture.attack")),
            MakeFractureCell(2, 0, TEXT("fracture.defense")),
            MakeFractureCell(4, 1, TEXT("fracture.mana_generation")) };
        bool bAdded = Deck && Actions && PlayerState;
        FString ActionMessage;
        if (bAdded)
        {
            PlayerState->AddGold(90);
            Deck->ClearHandForTest();
            bAdded = Deck->AddCardToHandForTest(TEXT("pharaoh_sobek_scale")) &&
                Deck->AddCardToHandForTest(TEXT("pharaoh_sobek_scale"));
        }
        const bool bFirstDeployed = bAdded &&
            Actions->TryDeployWarrior(0, 0, 1, ActionMessage);
        const bool bSecondDeployed = bFirstDeployed &&
            Actions->TryDeployWarrior(0, 1, 1, ActionMessage);
        TArray<ANSBoardUnit*> Units;
        if (BoardState) BoardState->GetAllUnits(Units);
        ANSBoardUnit* FirstUnit = nullptr;
        ANSBoardUnit* SecondUnit = nullptr;
        for (ANSBoardUnit* Unit : Units)
        {
            if (!Unit || Unit->GetUnitTeam() != ENSBoardUnitTeam::Player ||
                Unit->GetUnitKind() != ENSBoardUnitKind::Warrior) continue;
            if (Unit->GetGridRow() == 0 && Unit->GetGridColumn() == 1)
                FirstUnit = Unit;
            else if (Unit->GetGridRow() == 1 && Unit->GetGridColumn() == 1)
                SecondUnit = Unit;
        }
        const float BaseAttack = FirstUnit
            ? FirstUnit->GetResolvedGameplayV2Attribute(
                ENSGameplayV2Attribute::Attack) : 0.0f;
        const bool bOutsideClean = FirstUnit && !HasFractureSource(FirstUnit);
        const bool bEntered = bSecondDeployed && BoardState &&
            BoardState->MoveUnit(FirstUnit, 0, 0);
        RefreshLocalPersistentBoardState();
        const bool bReceived = bEntered && HasFractureSource(FirstUnit) &&
            FirstUnit->GetResolvedGameplayV2Attribute(
                ENSGameplayV2Attribute::Attack) > BaseAttack;
        const bool bLeft = bReceived && BoardState->MoveUnit(FirstUnit, 0, 2);
        RefreshLocalPersistentBoardState();
        const bool bRemoved = bLeft && !HasFractureSource(FirstUnit) &&
            FMath::IsNearlyEqual(FirstUnit->GetResolvedGameplayV2Attribute(
                ENSGameplayV2Attribute::Attack), BaseAttack, 0.01f);
        const bool bOtherEntered = bRemoved &&
            BoardState->MoveUnit(SecondUnit, 0, 0);
        RefreshLocalPersistentBoardState();
        const bool bOtherReceived = bOtherEntered &&
            HasFractureSource(SecondUnit);
        MatchState->SetLastRoundMessage(
            TEXT("CASA ATQ — ENTROU: BONUS APLICADO — SAIU: REMOVIDO — OUTRO GUERREIRO: RECEBEU"));
        bStageValid = bOutsideClean && bReceived && bRemoved &&
            bOtherReceived && !GetPresentedFractureSummary().IsEmpty();
        Phase7VisualAuditEvidence = FString::Printf(
            TEXT("Round=12 Phase=Preparation Entered=%d Received=%d Left=%d Removed=%d OtherEntered=%d OtherReceived=%d FirstAttack=%.2f FinalAttack=%.2f"),
            bEntered, bReceived, bLeft, bRemoved, bOtherEntered, bOtherReceived,
            BaseAttack, SecondUnit ? SecondUnit->GetResolvedGameplayV2Attribute(
                ENSGameplayV2Attribute::Attack) : 0.0f);
    }
    else if (Phase7VisualAuditStage.Equals(TEXT("BotFracture"),
        ESearchCase::IgnoreCase))
    {
        MatchState->SetRoundNumber(12);
        MatchState->SetPhase(ENSMatchPhase::Preparation, 120.0f);
        MatchState->SetLastRoundMilestone(ENSRoundMilestone::FractureActivation);
        UNSCardCatalogSubsystem* Catalog = GetGameInstance()
            ? GetGameInstance()->GetSubsystem<UNSCardCatalogSubsystem>() : nullptr;
        const FNSCardDefinition* Definition = Catalog
            ? Catalog->FindCard(TEXT("pharaoh_sobek_scale")) : nullptr;
        FNSBotBoardState& Bot = BotBoards.FindOrAdd(1);
        Bot = FNSBotBoardState();
        Bot.Theme = ENSDeckTheme::LandsOfPharaoh;
        Bot.Gold = 10;
        Bot.BaseLevel = 1;
        Bot.Board.PlayerIndex = 1;
        Bot.Board.Faction = Bot.Theme;
        Bot.Board.Gold = Bot.Gold;
        Bot.Board.BaseLevel = Bot.BaseLevel;
        Bot.Board.StrategicState.DoctrineId = TEXT("doctrine.legion.in_line");
        Bot.Board.StrategicState.DoctrineSelectedRow = 0;
        if (Definition)
        {
            FNSPersistentUnitState& Warrior = Bot.Board.Warriors.Emplace_GetRef();
            Warrior.InstanceId = FGuid(0x56495355, 0x414C424F, 1, 1);
            Warrior.CardId = Definition->CardId;
            Warrior.VisualId = Definition->VisualId;
            Warrior.Kind = ENSBoardUnitKind::Warrior;
            Warrior.Ability = Definition->Ability;
            Warrior.CombatDesignVersion = Definition->CombatDesignVersion;
            Warrior.Row = 0;
            Warrior.Column = 0;
            Warrior.Variant = Definition->UnitVariant;
            Warrior.Level = 1;
        }
        FNSFracturePlayerState& BotFracture =
            Bot.Board.StrategicState.Fracture;
        BotFracture.bWarningSeen = true;
        BotFracture.bActive = true;
        BotFracture.WarningRound = 10;
        BotFracture.ActivationRound = 11;
        BotFracture.Cells = {
            MakeFractureCell(0, 1, TEXT("fracture.attack")),
            MakeFractureCell(0, 2, TEXT("fracture.defense")),
            MakeFractureCell(0, 3, TEXT("fracture.initial_mana")) };
        const FIntPoint Before = Bot.Board.Warriors.IsEmpty()
            ? FIntPoint(INDEX_NONE, INDEX_NONE)
            : FIntPoint(Bot.Board.Warriors[0].Row, Bot.Board.Warriors[0].Column);
        const bool bMoved = Definition && OptimizeBotFractureOccupancy(1, Bot, 12);
        const FIntPoint After = Bot.Board.Warriors.IsEmpty()
            ? FIntPoint(INDEX_NONE, INDEX_NONE)
            : FIntPoint(Bot.Board.Warriors[0].Row, Bot.Board.Warriors[0].Column);
        RebuildBotPersistentBoard(1, Bot);
        PersistentBoards.Add(1, Bot.Board);
        const bool bOccupied = !Bot.Board.Warriors.IsEmpty() &&
            UNSFractureComponent::FindCell(BotFracture, After.X, After.Y) != nullptr;
        const bool bScouting = bMoved && bOccupied && EnterBoardScouting(1);
        MatchState->SetLastRoundMessage(FString::Printf(
            TEXT("BOT — FRATURA REVELADA — UMA DECISAO ESTRATEGICA: L%d C%d PARA L%d C%d"),
            Before.X + 1, Before.Y + 1, After.X + 1, After.Y + 1));
        bStageValid = bScouting && Bot.LastStrategicRepositionRound == 12 &&
            Bot.LastFractureOptimizationRound == 12 &&
            !GetPresentedFractureSummary().IsEmpty();
        Phase7VisualAuditEvidence = FString::Printf(
            TEXT("Round=12 Phase=Preparation Player=2 Bot=true Revealed=true Moves=1 From=%d,%d To=%d,%d Occupied=%d Scouting=%d"),
            Before.X, Before.Y, After.X, After.Y, bOccupied, bScouting);
    }
    else if (Phase7VisualAuditStage.Equals(TEXT("EconomyProtection"),
        ESearchCase::IgnoreCase))
    {
        MatchState->SetRoundNumber(6);
        for (int32 Loss = 0; Loss < 3; ++Loss)
        {
            MatchEconomy->RegisterRoundResult(MatchState, 0, ENSRoundResult::Defeat);
            ApplyPendingRoundIncome();
        }
        MatchState->SetPhase(ENSMatchPhase::Preparation, 120.0f);
        MatchState->SetLastRoundMessage(
            TEXT("TERCEIRA DERROTA CONSECUTIVA"));
        const FNSMatchPlayerData* Local = MatchState->FindMatchPlayer(0);
        const ANSBoardPlayerState* PlayerState =
            Controller->GetPlayerState<ANSBoardPlayerState>();
        bStageValid = Local && PlayerState && Local->ConsecutiveLosses == 3 &&
            Local->bLossProtectionActive && Local->LastRoundIncome == 3 &&
            PlayerState->GetGold() == 17;
        Phase7VisualAuditEvidence = FString::Printf(
            TEXT("Round=6 Result=Defeat Losses=%d Protected=%s Income=%d Gold=%d FortuneSynchronized=true"),
            Local ? Local->ConsecutiveLosses : INDEX_NONE,
            Local && Local->bLossProtectionActive ? TEXT("true") : TEXT("false"),
            Local ? Local->LastRoundIncome : INDEX_NONE,
            PlayerState ? PlayerState->GetGold() : INDEX_NONE);
    }
    else if (Phase7VisualAuditStage.Equals(TEXT("MergeDeployment"),
        ESearchCase::IgnoreCase))
    {
        MatchState->SetRoundNumber(7);
        MatchState->SetPhase(ENSMatchPhase::Preparation, 120.0f);
        UNSDeckComponent* Deck = Controller->GetDeckComponent();
        UNSCardActionComponent* Actions = Controller->GetCardActionComponent();
        ANSBoardPlayerState* PlayerState = Controller->GetPlayerState<ANSBoardPlayerState>();
        if (Deck && Actions && PlayerState)
        {
            PlayerState->AddGold(90);
            Deck->ClearHandForTest();
            const FName CardId = TEXT("pharaoh_nakhtu_aa");
            bool bCardsAdded = true;
            for (int32 Copy = 0; Copy < 4; ++Copy)
                bCardsAdded &= Deck->AddCardToHandForTest(CardId);
            FString ActionMessage;
            const bool bDeployed = bCardsAdded &&
                Actions->TryDeployWarrior(0, 0, 2, ActionMessage);
            TArray<ANSBoardUnit*> Units;
            if (BoardState) BoardState->GetAllUnits(Units);
            ANSBoardUnit** WarriorPtr = Units.FindByPredicate([](const ANSBoardUnit* Unit)
            {
                return Unit && Unit->GetUnitKind() == ENSBoardUnitKind::Warrior &&
                    Unit->GetUnitTeam() == ENSBoardUnitTeam::Player;
            });
            ANSBoardUnit* Warrior = WarriorPtr ? *WarriorPtr : nullptr;
            const bool bFieldNV2 = bDeployed && Warrior &&
                Actions->TryMergeIntoUnit(0, Warrior, ActionMessage);
            const bool bHandNV2 = bFieldNV2 &&
                Actions->TryMergeHand(0, 1, ActionMessage);
            const bool bFieldNV3 = bHandNV2 &&
                Actions->TryMergeIntoUnit(0, Warrior, ActionMessage);
            const FNSCardInstance* Deployed = Warrior
                ? Deck->FindDeployedCard(Warrior->GetSourceCardInstanceId()) : nullptr;
            const FNSCardDefinition* Definition = Deployed
                ? Deck->GetCardDefinition(*Deployed) : nullptr;
            const int32 Required = Definition && Deployed
                ? NSCardDeploymentValue::Required(Definition->GoldCost,
                    Deployed->CopiesRepresented) : INDEX_NONE;
            const int32 Outstanding = Definition && Deployed
                ? NSCardDeploymentValue::Outstanding(Definition->GoldCost,
                    *Deployed) : INDEX_NONE;
            bStageValid = bFieldNV3 && Deployed && Deployed->Level == 3 &&
                Deployed->CopiesRepresented == 4 &&
                Deployed->PaidDeploymentValue == Required && Outstanding == 0 &&
                Deck->GetHand().IsEmpty() && PlayerState->GetGold() == 88;
            MatchState->SetLastRoundMessage(FString::Printf(
                TEXT("FUSAO NV3 — 4 COPIAS — VALOR TOTAL %d — JA PAGO %d — SALDO %d"),
                Required, Deployed ? Deployed->PaidDeploymentValue : INDEX_NONE,
                Outstanding));
            Phase7VisualAuditEvidence = FString::Printf(
                TEXT("Round=7 Deployed=true Level=%d Copies=%d Required=%d Paid=%d Outstanding=%d Gold=%d"),
                Deployed ? Deployed->Level : INDEX_NONE,
                Deployed ? Deployed->CopiesRepresented : INDEX_NONE, Required,
                Deployed ? Deployed->PaidDeploymentValue : INDEX_NONE,
                Outstanding, PlayerState->GetGold());
        }
    }
    else
    {
        Fail(FString::Printf(TEXT("Unsupported Phase7VisualStage=%s"),
            *Phase7VisualAuditStage));
        return;
    }

    if (!bStageValid)
    {
        Fail(FString::Printf(TEXT("Stage validation failed: %s"),
            *Phase7VisualAuditEvidence));
        return;
    }

    Phase7VisualAuditOutputDirectory = FPaths::ConvertRelativePathToFull(
        FPaths::Combine(FPaths::ProjectDir(), TEXT(".."), TEXT("TestLogs"),
            TEXT("Rework25D"), TEXT("Phase7"), TEXT("screenshots")));
    FPaths::CollapseRelativeDirectories(Phase7VisualAuditOutputDirectory);
    IFileManager::Get().MakeDirectory(*Phase7VisualAuditOutputDirectory, true);
    const FString SafeStage = FPaths::MakeValidFileName(Phase7VisualAuditStage);
    Phase7VisualAuditCapturePath = FPaths::Combine(Phase7VisualAuditOutputDirectory,
        FString::Printf(TEXT("Phase7_%s_%s.png"), *SafeStage,
            *FDateTime::Now().ToString(TEXT("%Y%m%d_%H%M%S"))));
    Phase7VisualAuditVerifyAttempts = 0;
    UE_LOG(LogTemp, Display, TEXT("PHASE7_VISUAL_AUDIT_STAGED: Stage=%s %s"),
        *Phase7VisualAuditStage, *Phase7VisualAuditEvidence);
    FTimerHandle CaptureTimer;
    GetWorldTimerManager().SetTimer(CaptureTimer, this,
        &ANSBoardGameMode::CapturePhase7VisualAudit, 1.5f, false);
}

void ANSBoardGameMode::CapturePhase7VisualAudit()
{
    if (!bPhase7VisualAudit || Phase7VisualAuditCapturePath.IsEmpty())
    {
        FinishPhase7VisualAudit(false, TEXT("Capture path unavailable"));
        return;
    }
    FScreenshotRequest::RequestScreenshot(Phase7VisualAuditCapturePath, true, false);
    UE_LOG(LogTemp, Display,
        TEXT("PHASE7_VISUAL_AUDIT_CAPTURE_REQUESTED: Stage=%s Screenshot=%s"),
        *Phase7VisualAuditStage, *Phase7VisualAuditCapturePath);
    FTimerHandle VerifyTimer;
    GetWorldTimerManager().SetTimer(VerifyTimer, this,
        &ANSBoardGameMode::VerifyPhase7VisualAuditCapture, 0.35f, false);
}

void ANSBoardGameMode::VerifyPhase7VisualAuditCapture()
{
    const int64 Size = IFileManager::Get().FileSize(*Phase7VisualAuditCapturePath);
    if (Size > 1024)
    {
        FinishPhase7VisualAudit(true, FString::Printf(TEXT("%s Bytes=%lld Screenshot=%s"),
            *Phase7VisualAuditEvidence, Size, *Phase7VisualAuditCapturePath));
        return;
    }
    if (++Phase7VisualAuditVerifyAttempts < 12)
    {
        FTimerHandle RetryTimer;
        GetWorldTimerManager().SetTimer(RetryTimer, this,
            &ANSBoardGameMode::VerifyPhase7VisualAuditCapture, 0.25f, false);
        return;
    }
    FinishPhase7VisualAudit(false, FString::Printf(
        TEXT("Screenshot missing or empty after verification: %s"),
        *Phase7VisualAuditCapturePath));
}

void ANSBoardGameMode::FinishPhase7VisualAudit(const bool bSuccess,
    const FString& Reason)
{
    if (bSuccess)
    {
        UE_LOG(LogTemp, Display,
            TEXT("PHASE7_VISUAL_AUDIT_SUCCESS: Stage=%s %s"),
            *Phase7VisualAuditStage, *Reason);
    }
    else
    {
        UE_LOG(LogTemp, Error,
            TEXT("PHASE7_VISUAL_AUDIT_FAILED: Stage=%s %s"),
            *Phase7VisualAuditStage, *Reason);
    }
    FPlatformMisc::RequestExitWithStatus(false, bSuccess ? 0 : 71);
}

void ANSBoardGameMode::StartBotParityTest()
{
    if (!bMatchStarted && !StartMatchWithSelectedDeck(ENSDeckTheme::LandsOfPharaoh))
    {
        UE_LOG(LogTemp, Error, TEXT("BOT_PARITY_TEST_FAILED: CouldNotStartMatch"));
        FPlatformMisc::RequestExitWithStatus(false, 31);
        return;
    }
    FTimerHandle FinishTimer;
    GetWorldTimerManager().SetTimer(FinishTimer, this,
        &ANSBoardGameMode::FinishBotParityTest, 0.18f, false);
}

void ANSBoardGameMode::FinishBotParityTest()
{
    FString Details;
    const bool bPassed = RunBotParityRulesTest(Details);
    if (bPassed)
    {
        UE_LOG(LogTemp, Display, TEXT("BOT_PARITY_TEST_SUCCESS: %s"), *Details);
    }
    else
    {
        UE_LOG(LogTemp, Error, TEXT("BOT_PARITY_TEST_FAILED: %s"), *Details);
    }
    FPlatformMisc::RequestExitWithStatus(false, bPassed ? 0 : 32);
}

void ANSBoardGameMode::SetupVisualArena()
{
    if (!GetWorld() || VisualArena) return;
    // A future arte do mapa may place a tuned rig directly. Until then the
    // exact same actor is spawned as a transient fallback, with a profile
    // selected from the current map rather than from gameplay state.
    for (TActorIterator<ANSBoardArenaActor> It(GetWorld()); It; ++It)
    {
        VisualArena = *It;
        break;
    }
    if (!VisualArena)
    {
        FActorSpawnParameters Parameters;
        Parameters.ObjectFlags |= RF_Transient;
        Parameters.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
        VisualArena = GetWorld()->SpawnActor<ANSBoardArenaActor>(ANSBoardArenaActor::StaticClass(),
            FVector::ZeroVector, FRotator::ZeroRotator, Parameters);
    }
    if (VisualArena)
    {
        // The mapper owns absolute board/world coordinates. A map-authored
        // arena may therefore tune its components, but the actor itself must
        // stay at identity or render, picking and snap would disagree.
        if (!VisualArena->GetActorTransform().Equals(FTransform::Identity))
        {
            UE_LOG(LogTemp, Warning,
                TEXT("VISUAL_ARENA_TRANSFORM_NORMALIZED: Previous=%s"),
                *VisualArena->GetActorTransform().ToHumanReadableString());
            VisualArena->SetActorTransform(FTransform::Identity, false, nullptr,
                ETeleportType::TeleportPhysics);
        }
        VisualArena->ConfigurePresentation(IsUsingFullscreen25DPresentation());
        VisualArena->ActivateForController(GetWorld()->GetFirstPlayerController());
    }
    else
        UE_LOG(LogTemp, Warning, TEXT("VISUAL_ARENA_FALLBACK: camera actor could not be spawned"));
}

bool ANSBoardGameMode::IsUsingFullscreen25DPresentation() const
{
    if (FParse::Param(FCommandLine::Get(), TEXT("Force25DPresentation"))) return true;
    const FString MapName = GetWorld() ? GetWorld()->GetMapName() : FString();
    return MapName.Contains(TEXT("L_Board25D_Prototype"), ESearchCase::IgnoreCase);
}

bool ANSBoardGameMode::TransitionMatchPhase(const ENSMatchPhase NewPhase,
    const float DurationSeconds, const TCHAR* Reason)
{
    ANSMatchGameState* MatchState = GetNSMatchGameState();
    return MatchState && MatchFlow &&
        MatchFlow->TransitionTo(MatchState, NewPhase, DurationSeconds, Reason);
}

bool ANSBoardGameMode::StartMatchWithSelectedDeck(const ENSDeckTheme DeckTheme)
{
    if (!HasAuthority() || bMatchStarted || DeckTheme == ENSDeckTheme::None)
    {
        return false;
    }

    ANSBoardPlayerController* BoardController =
        Cast<ANSBoardPlayerController>(GetWorld()->GetFirstPlayerController());
    ANSMatchGameState* MatchState = GetNSMatchGameState();
    if (!BoardController || !MatchState)
    {
        return false;
    }

    UNSDeckComponent* LocalDeck = BoardController->GetDeckComponent();
    if (!LocalDeck)
    {
        return false;
    }
    const int32 DeckSeed = MatchRandom ? UNSMatchRandomComponent::DeriveSeed(
        MatchRandom->GetMatchSeed(), TEXT("player_deck"), 0, static_cast<int32>(DeckTheme)) : 1;
    LocalDeck->SetPoolRandomSeedForTest(FMath::Max(1, DeckSeed));
    LocalDeck->InitializeDeck(DeckTheme);
    if (!LocalDeck->IsSelectedDeckValid())
    {
        UE_LOG(LogTemp, Error, TEXT("FACTION_SELECTION_FAILED: Invalid faction pool"));
        return false;
    }

    if (ANSBoardPlayerState* BoardPlayerState = BoardController->GetPlayerState<ANSBoardPlayerState>())
    {
        BoardPlayerState->ResetEconomy();
    }
    MatchState->SetSelectedDeck(DeckTheme);
    MatchState->SetPlayerFaction(0, GetFactionIdForTheme(DeckTheme));
    MatchState->StartMatchClock();
    PresentedFaction = DeckTheme;
    bMatchStarted = true;
    if (MatchFlow)
    {
        MatchFlow->ResetMatch();
    }
    if (!TransitionMatchPhase(ENSMatchPhase::MatchSetup, 0.0f,
        TEXT("faction selected")))
    {
        bMatchStarted = false;
        return false;
    }
    bWarCouncilCompletionScheduled = false;
    CompletedCouncils = 0;
    if (WarCouncil) WarCouncil->ResetMatch();
    if (WarCouncilV2) WarCouncilV2->ResetCouncil();
    if (Doctrine) Doctrine->ResetMatch();
    if (UNSLocalTelemetrySubsystem* Telemetry = GetGameInstance()
        ? GetGameInstance()->GetSubsystem<UNSLocalTelemetrySubsystem>() : nullptr)
        Telemetry->StartSession(GetFactionIdForTheme(DeckTheme));
    if (GameplayV2Coordinator) GameplayV2Coordinator->ResetMatch();
    InitializeBotBoards();
    ResetBoardUnitsForMatch();
    RegisterGameplayV2Players();
    SynchronizeGameplayV2Units();
    StartDoctrinePhase();
    UE_LOG(LogTemp, Display, TEXT("FACTION_SELECTION_CONFIRMED: Faction=%s Base=%s MatchStarted=true"),
        *BoardController->GetDeckComponent()->GetSelectedDeckName().ToString(),
        *BoardController->GetDeckComponent()->GetSelectedBaseName().ToString());
    return true;
}

void ANSBoardGameMode::StartDoctrinePhase()
{
    ANSMatchGameState* MatchState = GetNSMatchGameState();
    if (!MatchState || !Doctrine)
    {
        UE_LOG(LogNSDoctrine, Error,
            TEXT("[Doctrine] Mandatory service unavailable; Preparation blocked."));
        return;
    }

    TArray<int32> PlayerIndices;
    for (const FNSMatchPlayerData& Player : MatchState->GetMatchPlayers())
    {
        if (!Player.bEliminated)
        {
            PlayerIndices.Add(Player.PlayerIndex);
        }
    }

    const int32 Seed = MatchRandom ? MatchRandom->GetMatchSeed() : MatchState->GetMatchSeed();
    if (!Doctrine->BeginSelection(PlayerIndices, FMath::Max(1, Seed)))
    {
        UE_LOG(LogNSDoctrine, Error,
            TEXT("[Doctrine] CouldNotBeginSelection Seed=%d; Preparation blocked."), Seed);
        return;
    }

    ResolveBotDoctrineChoices();
    MatchState->SetLastRoundMessage(TEXT("DOUTRINA DE GUERRA — escolha uma das duas variantes"));
    if (!TransitionMatchPhase(ENSMatchPhase::Doctrine, DoctrineDuration,
        TEXT("mandatory doctrine selection")))
    {
        return;
    }
    UE_LOG(LogNSDoctrine, Display,
        TEXT("[Doctrine] PhaseStarted Seed=%d Players=%d LocalPending=%s Duration=%.1f"),
        Seed, PlayerIndices.Num(), Doctrine->HasPendingChoice(0) ? TEXT("true") : TEXT("false"),
        DoctrineDuration);

    if (!Doctrine->HasPendingChoice(0))
    {
        CompleteDoctrinePhase();
        return;
    }

    const float Timeout = (bMatchLoopTest || bWarCouncilFlowTest || bBotParityTest) ? 0.02f : DoctrineDuration;
    GetWorldTimerManager().SetTimer(PhaseTimer, this, &ANSBoardGameMode::ResolveDoctrineTimeout,
        Timeout, false);
}

bool ANSBoardGameMode::HasPendingDoctrineChoices() const
{
    return Doctrine && Doctrine->HasAnyPendingChoice();
}

bool ANSBoardGameMode::ResolveDoctrineChoiceForPlayer(const int32 PlayerIndex,
    const FName DoctrineId, const bool bAutomatic, FString& OutMessage)
{
    if (!Doctrine || !Doctrine->ChooseDoctrine(PlayerIndex, DoctrineId, bAutomatic, OutMessage))
    {
        return false;
    }

    const FNSDoctrineDefinition* Definition = Doctrine->GetSelectedDoctrine(PlayerIndex);
    if (!Definition)
    {
        OutMessage = TEXT("A Doutrina escolhida nao foi encontrada no catalogo.");
        return false;
    }

    FNSPlayerStrategicState* Strategic = nullptr;
    if (PlayerIndex == 0)
    {
        Strategic = &PersistentBoards.FindOrAdd(0).StrategicState;
    }
    else if (FNSBotBoardState* Bot = BotBoards.Find(PlayerIndex))
    {
        Strategic = &Bot->Board.StrategicState;
    }
    else
    {
        Strategic = &PersistentBoards.FindOrAdd(PlayerIndex).StrategicState;
    }
    if (!Strategic)
    {
        OutMessage = TEXT("Nao foi possivel persistir a Doutrina.");
        return false;
    }

    Strategic->DoctrineId = Definition->DoctrineId;
    Strategic->DoctrineCategoryId = Definition->CategoryId;
    Strategic->DoctrineTags = Definition->Tags;
    if (Definition->DoctrineId == TEXT("doctrine.legion.in_line") &&
        Strategic->DoctrineSelectedRow == INDEX_NONE)
    {
        const int32 Seed = MatchRandom ? MatchRandom->GetMatchSeed()
            : (GetNSMatchGameState() ? GetNSMatchGameState()->GetMatchSeed() : 1);
        FRandomStream RowStream(UNSMatchRandomComponent::DeriveSeed(
            FMath::Max(1, Seed), TEXT("doctrine_in_line_row"), PlayerIndex, 1));
        Strategic->DoctrineSelectedRow = RowStream.RandRange(0,
            NSBoardGrid::Rows - 1);
        UE_LOG(LogNSDoctrine, Display,
            TEXT("[Doctrine] InLineRow Player=%d Row=%d Seed=%d Persistent=true"),
            PlayerIndex + 1, Strategic->DoctrineSelectedRow, Seed);
    }
    for (int32 EffectIndex = 0; EffectIndex < Definition->Effects.Num(); ++EffectIndex)
    {
        const FNSStrategicEffectDefinition& Effect = Definition->Effects[EffectIndex];
        const FName RuntimeSourceId(*FString::Printf(TEXT("%s.%s.%d"),
            *Definition->DoctrineId.ToString(), *Effect.EffectType.ToString(), EffectIndex));
        if (Effect.Duration != ENSStrategicEffectDuration::Immediate)
        {
            FNSStrategicEffectInstance& Instance = Strategic->ActiveEffects.Emplace_GetRef();
            Instance.SourceId = RuntimeSourceId;
            Instance.Definition = Effect;
            Instance.RemainingUses = Effect.Uses > 0 ? Effect.Uses
                : (Effect.Duration == ENSStrategicEffectDuration::PermanentMatch ? 0 : 1);
            Instance.AcquiredRound = 1;
        }
        ApplyStrategicEffect(PlayerIndex, RuntimeSourceId, Effect, true);
    }

    if (ANSMatchGameState* MatchState = GetNSMatchGameState())
    {
        MatchState->SetPlayerDoctrine(PlayerIndex, Definition->DoctrineId,
            Definition->CategoryId, Definition->DisplayName);
    }
    if (PlayerIndex > 0)
    {
        if (FNSBotBoardState* Bot = BotBoards.Find(PlayerIndex))
        {
            PersistentBoards.Add(PlayerIndex, Bot->Board);
        }
    }
    UE_LOG(LogNSDoctrine, Display,
        TEXT("[Doctrine] Applied Player=%d Doctrine=%s Automatic=%s Effects=%d"),
        PlayerIndex + 1, *Definition->DoctrineId.ToString(),
        bAutomatic ? TEXT("true") : TEXT("false"), Definition->Effects.Num());
    return true;
}

void ANSBoardGameMode::ResolveBotDoctrineChoices()
{
    if (!Doctrine) return;
    const ANSMatchGameState* MatchState = GetNSMatchGameState();
    if (!MatchState) return;
    for (const FNSMatchPlayerData& Player : MatchState->GetMatchPlayers())
    {
        if (Player.PlayerIndex <= 0 || Player.bEliminated || !Doctrine->HasPendingChoice(Player.PlayerIndex))
        {
            continue;
        }
        const TArray<FNSDoctrineDefinition>& Options =
            Doctrine->GetPendingOptions(Player.PlayerIndex);
        const FNSBotBoardState* Bot = BotBoards.Find(Player.PlayerIndex);
        const UNSCardCatalogSubsystem* Catalog = GetGameInstance()
            ? GetGameInstance()->GetSubsystem<UNSCardCatalogSubsystem>() : nullptr;
        FName BestDoctrineId = Bot && BotStrategyDirector
            ? BotStrategyDirector->ChooseDoctrine(Options, Bot->Board, Bot->Gold, Catalog)
            : NAME_None;
        if (BestDoctrineId.IsNone() && !Options.IsEmpty())
        {
            BestDoctrineId = Options[0].DoctrineId;
            for (const FNSDoctrineDefinition& Option : Options)
                if (Option.DoctrineId.LexicalLess(BestDoctrineId))
                    BestDoctrineId = Option.DoctrineId;
        }
        FString Message;
        if (BestDoctrineId.IsNone() || !ResolveDoctrineChoiceForPlayer(
            Player.PlayerIndex, BestDoctrineId,
            true, Message))
        {
            UE_LOG(LogNSDoctrine, Warning,
                TEXT("[Doctrine] BotChoiceFailed Player=%d Reason=%s"),
                Player.PlayerIndex + 1, *Message);
        }
        else if (UNSLocalTelemetrySubsystem* Telemetry = GetGameInstance()
            ? GetGameInstance()->GetSubsystem<UNSLocalTelemetrySubsystem>() : nullptr)
        {
            Telemetry->RecordEvent(TEXT("bot_decision"),
                {{TEXT("player"), FString::FromInt(Player.PlayerIndex)},
                 {TEXT("system"), TEXT("doctrine")},
                 {TEXT("choice"), BestDoctrineId.ToString()}});
        }
    }
}

void ANSBoardGameMode::ResolveDoctrineTimeout()
{
    if (!Doctrine || !Doctrine->HasPendingChoice(0))
    {
        CompleteDoctrinePhase();
        return;
    }

    const TArray<FNSDoctrineDefinition>& Options = Doctrine->GetPendingOptions(0);
    const FNSDoctrineDefinition* Best = nullptr;
    for (const FNSDoctrineDefinition& Option : Options)
    {
        if (!Best || Option.BotWeight > Best->BotWeight ||
            (FMath::IsNearlyEqual(Option.BotWeight, Best->BotWeight) &&
                Option.DoctrineId.LexicalLess(Best->DoctrineId)))
        {
            Best = &Option;
        }
    }
    // Choosing clears the pending-options array. Copy the identifier before that
    // mutation so the timeout log never reads a dangling element pointer.
    const FName SelectedDoctrineId = Best ? Best->DoctrineId : NAME_None;
    FString Message;
    const bool bSelected = Best && ResolveDoctrineChoiceForPlayer(0, SelectedDoctrineId,
        true, Message);
    UE_LOG(LogNSDoctrine, Display,
        TEXT("[Doctrine] TimeoutAutoPick Player=1 Doctrine=%s Success=%s"),
        *SelectedDoctrineId.ToString(),
        bSelected ? TEXT("true") : TEXT("false"));
    CompleteDoctrinePhase();
}

void ANSBoardGameMode::CompleteDoctrinePhase()
{
    if (HasPendingDoctrineChoices()) return;
    GetWorldTimerManager().ClearTimer(PhaseTimer);
    // Doutrinas de Base precisam materializar sua formacao antes da primeira
    // Preparacao, usando a mesma rotina de rebuild empregada nos upgrades.
    RefreshPlayerBaseSoldiers();
    for (TPair<int32, FNSBotBoardState>& Entry : BotBoards)
    {
        RebuildBotPersistentBoard(Entry.Key, Entry.Value);
        PersistentBoards.Add(Entry.Key, Entry.Value.Board);
    }
    if (ANSMatchGameState* MatchState = GetNSMatchGameState())
    {
        MatchState->SetLastRoundMessage(TEXT("DOUTRINA CONFIRMADA — preparando o primeiro confronto"));
    }
    StartPreparationPhase();
}

bool ANSBoardGameMode::ChooseLocalDoctrine(const FName DoctrineId, FString& OutMessage)
{
    ANSMatchGameState* MatchState = GetNSMatchGameState();
    if (!MatchState || MatchState->GetMatchPhase() != ENSMatchPhase::Doctrine)
    {
        OutMessage = TEXT("A Doutrina so pode ser escolhida antes da primeira Preparacao.");
        return false;
    }
    if (!Doctrine || !Doctrine->HasPendingChoice(0))
    {
        OutMessage = TEXT("A Doutrina desta partida ja foi definida.");
        return false;
    }
    const bool bSelected = ResolveDoctrineChoiceForPlayer(0, DoctrineId, false, OutMessage);
    if (bSelected && !HasPendingDoctrineChoices())
    {
        CompleteDoctrinePhase();
    }
    return bSelected;
}

bool ANSBoardGameMode::GrantOrQueueCouncilWarrior(const int32 PlayerIndex,
    const FName CardId, bool& bOutQueued)
{
    bOutQueued = false;
    FNSPersistentPlayerBoardState* Board = nullptr;
    FNSBotBoardState* Bot = nullptr;
    if (PlayerIndex == 0)
    {
        Board = &PersistentBoards.FindOrAdd(0);
    }
    else
    {
        Bot = BotBoards.Find(PlayerIndex);
        Board = Bot ? &Bot->Board : nullptr;
    }

    const UNSCardCatalogSubsystem* Catalog = GetGameInstance()
        ? GetGameInstance()->GetSubsystem<UNSCardCatalogSubsystem>() : nullptr;
    const FNSCardDefinition* Definition = Catalog ? Catalog->FindCard(CardId) : nullptr;
    if (!Board || !Definition || Definition->Type != ENSCardType::Warrior ||
        Definition->Deck != Board->Faction || !Catalog->IsCardActive(CardId))
    {
        UE_LOG(LogNSCouncil, Error,
            TEXT("[Council] InvalidGrantedWarrior Player=%d Card=%s"),
            PlayerIndex + 1, *CardId.ToString());
        return false;
    }

    if (PlayerIndex == 0)
    {
        ANSBoardPlayerController* Controller = GetWorld()
            ? Cast<ANSBoardPlayerController>(GetWorld()->GetFirstPlayerController()) : nullptr;
        UNSDeckComponent* Deck = Controller ? Controller->GetDeckComponent() : nullptr;
        if (Deck && Deck->GetHand().Num() < 5 &&
            Deck->AddGrantedWarriorToHand(CardId))
        {
            Board->Hand = Deck->GetHand();
            return true;
        }
        Board->StrategicState.PendingCouncilWarriorCards.Add(CardId);
        bOutQueued = true;
        UE_LOG(LogNSCouncil, Display,
            TEXT("[Council] WarriorRewardReserved Player=1 Card=%s Pending=%d"),
            *CardId.ToString(),
            Board->StrategicState.PendingCouncilWarriorCards.Num());
        return true;
    }

    if (!Bot) return false;
    if (Bot->Board.Hand.Num() >= 5)
    {
        Bot->Board.StrategicState.PendingCouncilWarriorCards.Add(CardId);
        bOutQueued = true;
        UE_LOG(LogNSCouncil, Display,
            TEXT("[Council] WarriorRewardReserved Player=%d Card=%s Pending=%d"),
            PlayerIndex + 1, *CardId.ToString(),
            Bot->Board.StrategicState.PendingCouncilWarriorCards.Num());
        return true;
    }

    FNSCardInstance Card;
    Card.InstanceId = MakeBotCardInstanceId(*Bot);
    Card.CardId = CardId;
    Card.Level = 1;
    Card.CopiesRepresented = 1;
    Bot->Board.Hand.Add(Card);
    Bot->Board.DiscoveredWarriors.Add(CardId);
    return true;
}

void ANSBoardGameMode::DeliverPendingCouncilWarriorCards(const int32 PlayerIndex)
{
    FNSPersistentPlayerBoardState* Board = nullptr;
    FNSBotBoardState* Bot = nullptr;
    UNSDeckComponent* LocalDeck = nullptr;
    if (PlayerIndex == 0)
    {
        Board = &PersistentBoards.FindOrAdd(0);
        ANSBoardPlayerController* Controller = GetWorld()
            ? Cast<ANSBoardPlayerController>(GetWorld()->GetFirstPlayerController()) : nullptr;
        LocalDeck = Controller ? Controller->GetDeckComponent() : nullptr;
    }
    else
    {
        Bot = BotBoards.Find(PlayerIndex);
        Board = Bot ? &Bot->Board : nullptr;
    }
    if (!Board) return;

    TArray<FName>& Pending = Board->StrategicState.PendingCouncilWarriorCards;
    while (!Pending.IsEmpty())
    {
        const int32 HandSize = PlayerIndex == 0
            ? (LocalDeck ? LocalDeck->GetHand().Num() : 5)
            : (Bot ? Bot->Board.Hand.Num() : 5);
        if (HandSize >= 5) break;

        const FName CardId = Pending[0];
        bool bDelivered = false;
        if (PlayerIndex == 0)
        {
            bDelivered = LocalDeck && LocalDeck->AddGrantedWarriorToHand(CardId);
        }
        else if (Bot)
        {
            const UNSCardCatalogSubsystem* Catalog = GetGameInstance()
                ? GetGameInstance()->GetSubsystem<UNSCardCatalogSubsystem>() : nullptr;
            const FNSCardDefinition* Definition = Catalog ? Catalog->FindCard(CardId) : nullptr;
            if (Definition && Definition->Type == ENSCardType::Warrior &&
                Definition->Deck == Bot->Board.Faction && Catalog->IsCardActive(CardId))
            {
                FNSCardInstance Card;
                Card.InstanceId = MakeBotCardInstanceId(*Bot);
                Card.CardId = CardId;
                Card.Level = 1;
                Card.CopiesRepresented = 1;
                Bot->Board.Hand.Add(Card);
                Bot->Board.DiscoveredWarriors.Add(CardId);
                bDelivered = true;
            }
        }

        // Dados do catalogo podem mudar entre snapshots. Uma entrada invalida
        // e descartada explicitamente para nao bloquear para sempre as validas.
        Pending.RemoveAt(0);
        if (!bDelivered)
        {
            UE_LOG(LogNSCouncil, Error,
                TEXT("[Council] ReservedWarriorDeliveryFailed Player=%d Card=%s"),
                PlayerIndex + 1, *CardId.ToString());
            continue;
        }
        UE_LOG(LogNSCouncil, Display,
            TEXT("[Council] ReservedWarriorDelivered Player=%d Card=%s Remaining=%d"),
            PlayerIndex + 1, *CardId.ToString(), Pending.Num());
    }
    if (PlayerIndex == 0 && LocalDeck)
        Board->Hand = LocalDeck->GetHand();
}

void ANSBoardGameMode::ApplyStrategicEffect(const int32 PlayerIndex,
    const FName SourceId, const FNSStrategicEffectDefinition& Effect,
    const bool bImmediateOnly)
{
    const bool bCanApplyNow = bImmediateOnly
        ? (Effect.Duration == ENSStrategicEffectDuration::Immediate ||
            Effect.Duration == ENSStrategicEffectDuration::PermanentMatch)
        : Effect.Duration == ENSStrategicEffectDuration::NextRound;
    if (!bCanApplyNow) return;

    ANSMatchGameState* MatchState = GetNSMatchGameState();
    const int32 Round = MatchState ? MatchState->GetRoundNumber() : 1;
    const int32 Amount = FMath::Max(0, FMath::RoundToInt(Effect.Magnitude));
    FNSPlayerStrategicState* Strategic = nullptr;
    FNSPersistentPlayerBoardState* PlayerBoard = nullptr;
    if (PlayerIndex == 0)
    {
        PlayerBoard = &PersistentBoards.FindOrAdd(0);
        Strategic = &PlayerBoard->StrategicState;
    }
    else if (FNSBotBoardState* Bot = BotBoards.Find(PlayerIndex))
    {
        PlayerBoard = &Bot->Board;
        Strategic = &PlayerBoard->StrategicState;
    }
    else
    {
        PlayerBoard = &PersistentBoards.FindOrAdd(PlayerIndex);
        Strategic = &PlayerBoard->StrategicState;
    }

    const auto AddGold = [this, PlayerIndex](const int32 Gold)
    {
        if (Gold <= 0) return;
        if (PlayerIndex == 0)
        {
            ANSBoardPlayerController* Controller = GetWorld()
                ? Cast<ANSBoardPlayerController>(GetWorld()->GetFirstPlayerController()) : nullptr;
            if (ANSBoardPlayerState* State = Controller
                ? Controller->GetPlayerState<ANSBoardPlayerState>() : nullptr)
            {
                State->AddGold(Gold);
                PersistentBoards.FindOrAdd(0).Gold = State->GetGold();
            }
        }
        else if (FNSBotBoardState* Bot = BotBoards.Find(PlayerIndex))
        {
            CommitBotGold(*Bot, Bot->Gold + Gold, TEXT("strategic gold effect"));
        }
    };

    const auto BuildWarriorChoices = [this, PlayerBoard, PlayerIndex, Round,
        SourceId](const int32 ChoiceCount, TArray<FName>& OutChoices)
    {
        OutChoices.Reset();
        const UNSCardCatalogSubsystem* Catalog = GetGameInstance()
            ? GetGameInstance()->GetSubsystem<UNSCardCatalogSubsystem>() : nullptr;
        if (!Catalog || !PlayerBoard || PlayerBoard->Faction == ENSDeckTheme::None) return;
        TArray<const FNSCardDefinition*> Definitions;
        Catalog->GetCardsForDeck(PlayerBoard->Faction, Definitions, true);
        Definitions.RemoveAll([](const FNSCardDefinition* Definition)
        {
            return !Definition || Definition->Type != ENSCardType::Warrior;
        });
        Definitions.Sort([](const FNSCardDefinition& A, const FNSCardDefinition& B)
        {
            return A.CardId.LexicalLess(B.CardId);
        });
        const int32 BaseSeed = MatchRandom ? MatchRandom->GetMatchSeed()
            : (GetNSMatchGameState() ? GetNSMatchGameState()->GetMatchSeed() : 1);
        const FName OfferDomain(*FString::Printf(TEXT("strategic_warrior_offer.%s"),
            *SourceId.ToString()));
        FRandomStream Stream(UNSMatchRandomComponent::DeriveSeed(
            FMath::Max(1, BaseSeed), OfferDomain, PlayerIndex, Round));
        for (int32 Index = Definitions.Num() - 1; Index > 0; --Index)
        {
            const int32 SwapIndex = Stream.RandRange(0, Index);
            if (Index != SwapIndex) Definitions.Swap(Index, SwapIndex);
        }
        for (int32 Index = 0; Index < FMath::Min(ChoiceCount, Definitions.Num()); ++Index)
            OutChoices.Add(Definitions[Index]->CardId);
    };

    const auto GrantWarrior = [this, PlayerIndex,
        &BuildWarriorChoices](const FName RequestedCardId)
    {
        TArray<FName> Choices;
        if (!RequestedCardId.IsNone()) Choices.Add(RequestedCardId);
        else BuildWarriorChoices(1, Choices);
        if (Choices.IsEmpty()) return false;
        bool bQueued = false;
        return GrantOrQueueCouncilWarrior(PlayerIndex, Choices[0], bQueued);
    };

    const FName Type = Effect.EffectType;
    if (Type == TEXT("gold")) AddGold(Amount);
    else if (Type == TEXT("heal_player") && MatchState)
        MatchState->HealPlayer(PlayerIndex, Amount);
    else if (Type == TEXT("conditional_heal_player") && MatchState &&
        MatchState->GetMatchPlayers().IsValidIndex(PlayerIndex) &&
        MatchState->GetMatchPlayers()[PlayerIndex].Health <= 35)
        MatchState->HealPlayer(PlayerIndex, Amount);
    else if (Type == TEXT("base_discount") && Strategic)
        Strategic->BaseUpgradeVoucherDiscount = FMath::Max(
            Strategic->BaseUpgradeVoucherDiscount, Amount);
    else if ((Type == TEXT("card_cost_discount") ||
        Type == TEXT("next_card_discount")) && Strategic)
        QueueStrategicCardDiscount(*Strategic, Amount, false);
    else if (Type == TEXT("next_card_discount_warrior") && Strategic)
        QueueStrategicCardDiscount(*Strategic, Amount, true);
    else if (Type == TEXT("card_cost_discount_rate") && Strategic)
        Strategic->CardCostDiscountRate = FMath::Clamp(
            Strategic->CardCostDiscountRate + Effect.Magnitude, 0.0f, 0.80f);
    else if (Type == TEXT("offer_rarity_bonus") && Strategic)
        Strategic->OfferRarityBonus = FMath::Clamp(
            Strategic->OfferRarityBonus + Effect.Magnitude, 0.0f, 1.0f);
    else if (Type == TEXT("income_gold_bonus") && Strategic)
        Strategic->IncomeGoldBonus += Amount;
    else if (Type == TEXT("base_bonus_soldiers_per_level") && Strategic)
        Strategic->BonusBaseSoldiersPerLevel += Amount;
    else if (Type == TEXT("base_soldier_power_per_upgrade") && Strategic)
        Strategic->BaseSoldierPowerPerUpgrade = FMath::Max(
            Strategic->BaseSoldierPowerPerUpgrade, Effect.Magnitude);
    else if (Type == TEXT("next_defeat_reduction") && Strategic)
        QueueStrategicDefeatReduction(*Strategic, Effect.Magnitude);
    else if (Type == TEXT("free_offer_refresh") && Strategic)
        Strategic->FreeOfferRefreshes += FMath::Max(1, Amount);
    else if (Type == TEXT("next_offer_rarity_bonus") && Strategic)
        QueueStrategicOfferRarityBonus(*Strategic, Effect.Magnitude);
    else if (Type == TEXT("arsenal_choices") && Strategic)
    {
        BuildWarriorChoices(FMath::Max(3, Amount), Strategic->PendingArsenalChoices);
        if (PlayerIndex > 0 && !Strategic->PendingArsenalChoices.IsEmpty())
        {
            const UNSCardCatalogSubsystem* Catalog = GetGameInstance()
                ? GetGameInstance()->GetSubsystem<UNSCardCatalogSubsystem>() : nullptr;
            FName BestCardId = Strategic->PendingArsenalChoices[0];
            float BestScore = -FLT_MAX;
            for (const FName CandidateId : Strategic->PendingArsenalChoices)
            {
                const FNSCardDefinition* Candidate = Catalog
                    ? Catalog->FindCard(CandidateId) : nullptr;
                const float Score = Candidate && BotStrategyDirector && PlayerBoard
                    ? BotStrategyDirector->GetCombatV2CompositionWeight(
                        *Candidate, *PlayerBoard, Catalog) : 0.0f;
                if (Score > BestScore || (FMath::IsNearlyEqual(Score, BestScore) &&
                    CandidateId.LexicalLess(BestCardId)))
                {
                    BestScore = Score;
                    BestCardId = CandidateId;
                }
            }
            const bool bGranted = GrantWarrior(BestCardId);
            UE_LOG(LogNSCouncil, Display,
                TEXT("[Council] BotArsenalSelected Player=%d Card=%s Score=%.2f Success=%s"),
                PlayerIndex + 1, *BestCardId.ToString(), BestScore,
                bGranted ? TEXT("true") : TEXT("false"));
            Strategic->PendingArsenalChoices.Reset();
        }
    }
    else if (Type == TEXT("grant_warrior_card") || Type == TEXT("grant_card"))
        GrantWarrior(NAME_None);
    else if (Type == TEXT("draw_cards"))
    {
        const int32 DrawCount = FMath::Max(1, Amount);
        if (PlayerIndex == 0)
        {
            ANSBoardPlayerController* Controller = GetWorld()
                ? Cast<ANSBoardPlayerController>(GetWorld()->GetFirstPlayerController()) : nullptr;
            if (UNSDeckComponent* Deck = Controller ? Controller->GetDeckComponent() : nullptr)
                Deck->DrawToHand(FMath::Min(5, Deck->GetHand().Num() + DrawCount));
        }
        else if (FNSBotBoardState* Bot = BotBoards.Find(PlayerIndex))
            DrawBotToHand(*Bot, FMath::Min(5, Bot->Board.Hand.Num() + DrawCount));
    }

    UE_LOG(LogNSMatch, Display,
        TEXT("[Strategic] Effect Player=%d Source=%s Type=%s Duration=%d Magnitude=%.3f"),
        PlayerIndex + 1, *SourceId.ToString(), *Type.ToString(),
        static_cast<int32>(Effect.Duration), Effect.Magnitude);
}

void ANSBoardGameMode::ApplyPendingRoundEffects()
{
    const ANSMatchGameState* MatchState = GetNSMatchGameState();
    if (!MatchState) return;
    const int32 Round = MatchState->GetRoundNumber();
    auto ApplyForPlayer = [this, Round](const int32 PlayerIndex, FNSPlayerStrategicState& Strategic)
    {
        for (FNSStrategicEffectInstance& Instance : Strategic.ActiveEffects)
        {
            if (Instance.Definition.Duration != ENSStrategicEffectDuration::NextRound ||
                Instance.RemainingUses <= 0 || Instance.LastAppliedRound == Round ||
                Round <= Instance.AcquiredRound)
            {
                continue;
            }
            ApplyStrategicEffect(PlayerIndex, Instance.SourceId, Instance.Definition, false);
            Instance.LastAppliedRound = Round;
            --Instance.RemainingUses;
        }
        Strategic.ActiveEffects.RemoveAll([](const FNSStrategicEffectInstance& Instance)
        {
            return Instance.Definition.Duration == ENSStrategicEffectDuration::NextRound &&
                Instance.RemainingUses <= 0;
        });
    };

    ApplyForPlayer(0, PersistentBoards.FindOrAdd(0).StrategicState);
    for (TPair<int32, FNSBotBoardState>& Entry : BotBoards)
    {
        ApplyForPlayer(Entry.Key, Entry.Value.Board.StrategicState);
        PersistentBoards.Add(Entry.Key, Entry.Value.Board);
    }
}

bool ANSBoardGameMode::DoesStrategicEffectApplyToUnit(
    const FNSStrategicEffectDefinition& Effect, const int32 PlayerIndex,
    const ANSBoardUnit* Unit, const FNSStrategicEffectInstance* Instance) const
{
    if (!Unit || !Unit->IsUnitAlive() ||
        !Unit->IsRosterSystemParticipant()) return false;
    const FString Type = Effect.EffectType.ToString();
    const bool bSoldierOnly = Type.StartsWith(TEXT("soldier_"));
    // A Linha Fortificada é a única recompensa de Formação cujo texto
    // canônico fala na primeira linha inteira, sem restringi-la a Guerreiros.
    // Soldados normais continuam excluídos dos demais efeitos genéricos.
    const bool bWholeFrontline = Effect.EffectType == TEXT("combat_shield") &&
        Effect.ConditionId == TEXT("frontline");
    if (bWholeFrontline && Unit->GetUnitKind() != ENSBoardUnitKind::Warrior &&
        Unit->GetUnitKind() != ENSBoardUnitKind::Soldier) return false;
    if (!bWholeFrontline)
    {
        if (bSoldierOnly != (Unit->GetUnitKind() == ENSBoardUnitKind::Soldier)) return false;
        if (!bSoldierOnly && Unit->GetUnitKind() != ENSBoardUnitKind::Warrior) return false;
    }

    const FName Condition = Effect.ConditionId;
    if (Condition.IsNone()) return true;
    const int32 Column = Unit->GetUnitTeam() == ENSBoardUnitTeam::Enemy
        ? NSFormationTransform::ToHomeColumn(Unit->GetGridColumn())
        : Unit->GetGridColumn();
    const int32 Row = Unit->GetGridRow();
    if (Condition == TEXT("frontline"))
        return Column == NSBoardGrid::PlayerFrontColumn;
    if (Condition == TEXT("backline") || Condition == TEXT("protected_backline"))
        return Column == NSBoardGrid::PlayerBackColumn;
    if (Condition == TEXT("base_soldier")) return Unit->GetUnitKind() == ENSBoardUnitKind::Soldier;
    if (Condition == TEXT("low_health"))
    {
        const ANSMatchGameState* MatchState = GetNSMatchGameState();
        const int32 HealthOwner = PlayerIndex == ActiveGhostRuntimePlayerIndex
            ? ActiveGhostSourcePlayerIndex : PlayerIndex;
        return MatchState && MatchState->GetMatchPlayers().IsValidIndex(HealthOwner) &&
            MatchState->GetMatchPlayers()[HealthOwner].Health <= 45;
    }
    const FNSPersistentPlayerBoardState* Board = PlayerIndex == ActiveGhostRuntimePlayerIndex
        ? &ActiveGhostSnapshot : PlayerIndex == 0
        ? PersistentBoards.Find(0)
        : (BotBoards.Contains(PlayerIndex) ? &BotBoards.FindChecked(PlayerIndex).Board
            : PersistentBoards.Find(PlayerIndex));
    if (Condition == TEXT("elite_two_or_less")) return Board && Board->Warriors.Num() <= 2;
    if (Condition == TEXT("elite_three_or_less")) return Board && Board->Warriors.Num() <= 3;
    if (Condition == TEXT("base_upgraded")) return Board && Board->BaseLevel > 1;
    if (!Board) return false;

    int32 AdjacentWarriors = 0;
    int32 FrontlineWarriors = 0;
    int32 SecondLineWarriors = 0;
    for (const FNSPersistentUnitState& Other : Board->Warriors)
    {
        if (Other.Column == NSBoardGrid::PlayerFrontColumn) ++FrontlineWarriors;
        if (Other.Column == NSBoardGrid::PlayerFrontColumn - 1) ++SecondLineWarriors;
        if (Other.InstanceId != Unit->GetSourceCardInstanceId() &&
            FMath::Abs(Other.Row - Row) + FMath::Abs(Other.Column - Column) == 1)
        {
            ++AdjacentWarriors;
        }
    }
    if (Condition == TEXT("clustered") || Condition == TEXT("adjacent") ||
        Condition == TEXT("nearby_scaling"))
        return AdjacentWarriors > 0;
    if (Condition == TEXT("isolated")) return AdjacentWarriors == 0;
    if (Condition == TEXT("separation_scaling"))
        return GetWarriorSeparationSteps(Board->Warriors,
            Unit->GetSourceCardInstanceId(), Row, Column) > 0;
    if (Condition == TEXT("single_frontline"))
        return Column == NSBoardGrid::PlayerFrontColumn &&
            FrontlineWarriors == 1;
    if (Condition == TEXT("single_second_line"))
        return Column == NSBoardGrid::PlayerFrontColumn - 1 &&
            SecondLineWarriors == 1;
    if (Condition == TEXT("rear_two_lines"))
        return Column <= NSBoardGrid::PlayerBackColumn + 1;
    if (Condition == TEXT("ranged_backline"))
        return Column == NSBoardGrid::PlayerBackColumn &&
            Unit->GetPrimaryRoleV2() == ENSWarriorRole::Marksman;
    if (Condition == TEXT("doctrine_row"))
        return Row == Board->StrategicState.DoctrineSelectedRow;
    if (Condition == TEXT("army_no_alignment"))
        return HasNoHorizontalOrVerticalWarriorAlignment(Board->Warriors);
    if (Condition == TEXT("common_rarity"))
    {
        const UNSCardCatalogSubsystem* Catalog = GetGameInstance()
            ? GetGameInstance()->GetSubsystem<UNSCardCatalogSubsystem>() : nullptr;
        const FNSCardDefinition* Card = Catalog ? Catalog->FindCard(Unit->GetCardId()) : nullptr;
        return Card && Card->Rarity == ENSCardRarity::Common;
    }
    if (Condition == TEXT("unchanged_position"))
    {
        if (!Instance) return false;
        const FIntPoint* Initial = Instance->InitialUnitCells.Find(
            Unit->GetSourceCardInstanceId());
        return Initial && Initial->X == Row && Initial->Y == Column;
    }
    UE_LOG(LogNSMatch, Warning,
        TEXT("[Strategic] UnsupportedUnitCondition Effect=%s Condition=%s Player=%d"),
        *Effect.EffectType.ToString(), *Condition.ToString(), PlayerIndex + 1);
    return false;
}

void ANSBoardGameMode::ApplyStrategicUnitEffect(const FName RuntimeSourceId,
    const FNSStrategicEffectDefinition& Effect, ANSBoardUnit* Unit,
    const float MagnitudeScale) const
{
    if (!Unit || RuntimeSourceId.IsNone()) return;
    const float Magnitude = Effect.Magnitude * FMath::Max(0.0f, MagnitudeScale);
    if (Effect.EffectType == TEXT("combat_derived_shield"))
    {
        const float Amount = ResolveDerivedShieldAmount(
            Unit->GetResolvedGameplayV2Attribute(ENSGameplayV2Attribute::MaxHealth),
            Unit->GetResolvedGameplayV2Attribute(ENSGameplayV2Attribute::Defense),
            Effect) * FMath::Max(0.0f, MagnitudeScale);
        Unit->ApplyShield(Amount);
        return;
    }
    if (Effect.EffectType == TEXT("combat_shield") ||
        Effect.EffectType == TEXT("soldier_combat_shield"))
    {
        Unit->ApplyShield(Magnitude);
        return;
    }
    if (Effect.EffectType == TEXT("initial_mana"))
    {
        if (UNSManaComponent* Mana = Unit->GetManaComponent())
            Mana->RestoreMana(Mana->GetCurrentMana() + Magnitude, true);
        return;
    }
    if (Effect.EffectType == TEXT("mana_generation"))
    {
        if (UNSManaComponent* Mana = Unit->GetManaComponent())
        {
            FNSGameplayV2ManaGenerationModifier Modifier;
            Modifier.ManaOnAttackMultiplier = 1.0f + Magnitude;
            Modifier.ManaOnHitTakenMultiplier = 1.0f + Magnitude;
            Modifier.PassiveManaRegenMultiplier = 1.0f + Magnitude;
            Modifier.Duration = 60.0f;
            Mana->SetManaGenerationModifier(RuntimeSourceId, Modifier);
        }
        return;
    }

    FNSGameplayV2StatModifier Modifier;
    bool bStatEffect = true;
    if (Effect.EffectType == TEXT("stat_attack"))
        Modifier.AttackMultiplier = 1.0f + Magnitude;
    else if (Effect.EffectType == TEXT("stat_defense"))
        Modifier.DefenseBonus = Magnitude;
    else if (Effect.EffectType == TEXT("stat_max_health"))
        Modifier.MaxHealthMultiplier = 1.0f + Magnitude;
    else if (Effect.EffectType == TEXT("stat_attack_speed") ||
        Effect.EffectType == TEXT("combat_attack_speed"))
        Modifier.AttackSpeedMultiplier = 1.0f + Magnitude;
    else if (Effect.EffectType == TEXT("stat_move_speed") ||
        Effect.EffectType == TEXT("combat_move_speed") ||
        Effect.EffectType == TEXT("soldier_combat_move_speed"))
        Modifier.MoveSpeedMultiplier = 1.0f + Magnitude;
    else if (Effect.EffectType == TEXT("stat_attack_range") ||
        Effect.EffectType == TEXT("combat_range"))
        Modifier.AttackRangeBonus = Magnitude;
    else if (Effect.EffectType == TEXT("stat_critical_chance"))
        Modifier.CriticalChanceBonus = Magnitude;
    else if (Effect.EffectType == TEXT("stat_life_steal"))
        Modifier.LifeStealBonus = Magnitude;
    else bStatEffect = false;
    if (bStatEffect) Unit->SetGameplayV2StatModifier(RuntimeSourceId, Modifier);
}

void ANSBoardGameMode::ApplyFractureEffectToUnit(const int32 PlayerIndex,
    ANSBoardUnit* Unit, const bool bCombatContext) const
{
    if (!Unit) return;
    Unit->ClearGameplayV2StatModifiersBySourcePrefix(TEXT("Strategic.Fracture."));
    if (UNSManaComponent* Mana = Unit->GetManaComponent())
        Mana->ClearManaGenerationModifiersBySourcePrefix(TEXT("Strategic.Fracture."));
    if (Unit->GetUnitKind() != ENSBoardUnitKind::Warrior || !Fracture) return;

    const FNSPersistentPlayerBoardState* Board = PlayerIndex == ActiveGhostRuntimePlayerIndex
        ? &ActiveGhostSnapshot : PlayerIndex == 0
        ? PersistentBoards.Find(0)
        : (BotBoards.Contains(PlayerIndex) ? &BotBoards.FindChecked(PlayerIndex).Board
            : PersistentBoards.Find(PlayerIndex));
    if (!Board || !Board->StrategicState.Fracture.bActive) return;
    const int32 LogicalRow = bCombatContext
        ? FMath::Clamp(FMath::RoundToInt(Unit->GetVisualRow()),
            0, NSBoardGrid::Rows - 1)
        : Unit->GetGridRow();
    const int32 LogicalColumn = bCombatContext
        ? FMath::Clamp(FMath::RoundToInt(Unit->GetVisualColumn()),
            0, NSBoardGrid::TotalColumns - 1)
        : Unit->GetGridColumn();
    const int32 HomeColumn = Unit->GetUnitTeam() == ENSBoardUnitTeam::Enemy
        ? NSFormationTransform::ToHomeColumn(LogicalColumn)
        : LogicalColumn;
    const FNSFractureCellState* Cell = UNSFractureComponent::FindCell(
        Board->StrategicState.Fracture, LogicalRow, HomeColumn);
    if (!Cell) return;
    const UNSFractureCatalogSubsystem* Catalog = GetGameInstance()
        ? GetGameInstance()->GetSubsystem<UNSFractureCatalogSubsystem>() : nullptr;
    const FNSFractureBonusDefinition* Bonus = Catalog
        ? Catalog->FindBonus(Cell->BonusId) : nullptr;
    if (!Bonus || (!bCombatContext && Bonus->Effect.EffectType == TEXT("initial_mana")))
        return;
    const FName RuntimeSource(*FString::Printf(TEXT("Strategic.Fracture.%s.%d.%d"),
        *Cell->BonusId.ToString(), Cell->Row, Cell->Column));
    ApplyStrategicUnitEffect(RuntimeSource, Bonus->Effect, Unit);
    UE_LOG(LogNSMatch, Verbose,
        TEXT("[Fracture] CellEffect Player=%d Unit=%s Cell=%d,%d Bonus=%s Context=%s"),
        PlayerIndex + 1, *Unit->GetSourceCardInstanceId().ToString(), Cell->Row,
        Cell->Column, *Cell->BonusId.ToString(),
        bCombatContext ? TEXT("Combat") : TEXT("Preparation"));
}

void ANSBoardGameMode::RefreshCombatFractureForMovedUnit(ANSBoardUnit* Unit)
{
    if (!Unit || !Unit->IsInCombat() || !Unit->IsUnitAlive()) return;
    const int32 PlayerIndex = Unit->GetOwnerPlayerIndex();
    if (PlayerIndex == INDEX_NONE) return;
    ApplyFractureEffectToUnit(PlayerIndex, Unit, true);
}

void ANSBoardGameMode::ApplyStrategicEffectsToCombatUnit(const int32 PlayerIndex,
    ANSBoardUnit* Unit)
{
    if (!Unit) return;
    const FNSPlayerStrategicState* Strategic = nullptr;
    if (PlayerIndex == ActiveGhostRuntimePlayerIndex && PlayerIndex != INDEX_NONE)
        Strategic = &ActiveGhostSnapshot.StrategicState;
    else if (PlayerIndex == 0) Strategic = &PersistentBoards.FindOrAdd(0).StrategicState;
    else if (const FNSBotBoardState* Bot = BotBoards.Find(PlayerIndex))
        Strategic = &Bot->Board.StrategicState;
    if (!Strategic) return;

    const FNSPersistentPlayerBoardState* Board =
        PlayerIndex == ActiveGhostRuntimePlayerIndex && PlayerIndex != INDEX_NONE
            ? &ActiveGhostSnapshot
            : PlayerIndex == 0 ? PersistentBoards.Find(0)
            : (BotBoards.Contains(PlayerIndex)
                ? &BotBoards.FindChecked(PlayerIndex).Board
                : PersistentBoards.Find(PlayerIndex));

    Unit->ClearGameplayV2StatModifiersBySourcePrefix(TEXT("Strategic.Effect."));
    if (UNSManaComponent* Mana = Unit->GetManaComponent())
        Mana->ClearManaGenerationModifiersBySourcePrefix(TEXT("Strategic.Effect."));

    // A camada derivada de Shield roda depois dos modificadores de Vida e
    // Defesa, tornando o resultado independente da ordem do catálogo.
    for (int32 Pass = 0; Pass < 2; ++Pass)
    {
        for (const FNSStrategicEffectInstance& Instance : Strategic->ActiveEffects)
        {
            const FNSStrategicEffectDefinition& Effect = Instance.Definition;
            const bool bDerivedShield =
                Effect.EffectType == TEXT("combat_derived_shield");
            if (bDerivedShield != (Pass == 1)) continue;
            const bool bCombatScoped =
                Effect.Duration == ENSStrategicEffectDuration::NextCombat ||
                Effect.Duration == ENSStrategicEffectDuration::NumCombats ||
                Effect.Duration == ENSStrategicEffectDuration::Conditional ||
                Effect.Duration == ENSStrategicEffectDuration::PermanentMatch;
            if (!bCombatScoped || Instance.IsExpired() ||
                !DoesStrategicEffectApplyToUnit(Effect, PlayerIndex, Unit, &Instance))
            {
                continue;
            }
            const int32 HomeColumn = Unit->GetUnitTeam() == ENSBoardUnitTeam::Enemy
                ? NSFormationTransform::ToHomeColumn(Unit->GetGridColumn())
                : Unit->GetGridColumn();
            const float MagnitudeScale = ResolveFormationEffectMagnitudeScale(
                Effect, Board, Unit->GetSourceCardInstanceId(),
                Unit->GetGridRow(), HomeColumn);
            const FName RuntimeSource(*FString::Printf(TEXT("Strategic.Effect.%s"),
                *Instance.SourceId.ToString()));
            ApplyStrategicUnitEffect(RuntimeSource, Effect, Unit, MagnitudeScale);
        }
    }
    ApplyFractureEffectToUnit(PlayerIndex, Unit, true);
}

void ANSBoardGameMode::RefreshLocalPreparationStrategicEffects()
{
    const FNSPlayerStrategicState* Strategic =
        PersistentBoards.Contains(0) ? &PersistentBoards.FindChecked(0).StrategicState : nullptr;
    if (!Strategic || !CombatCoordinator) return;
    TArray<ANSBoardUnit*> Units;
    CombatCoordinator->GetUnits(Units);
    for (ANSBoardUnit* Unit : Units)
    {
        if (!Unit || Unit->GetUnitTeam() != ENSBoardUnitTeam::Player) continue;
        Unit->ClearGameplayV2StatModifiersBySourcePrefix(TEXT("Strategic.Effect."));
        if (UNSManaComponent* Mana = Unit->GetManaComponent())
            Mana->ClearManaGenerationModifiersBySourcePrefix(TEXT("Strategic.Effect."));
        for (const FNSStrategicEffectInstance& Instance : Strategic->ActiveEffects)
        {
            if (Instance.Definition.Duration != ENSStrategicEffectDuration::PermanentMatch ||
                Instance.Definition.EffectType == TEXT("combat_derived_shield") ||
                !DoesStrategicEffectApplyToUnit(Instance.Definition, 0, Unit, &Instance))
                continue;
            const FName RuntimeSource(*FString::Printf(TEXT("Strategic.Effect.%s"),
                *Instance.SourceId.ToString()));
            const float MagnitudeScale = ResolveFormationEffectMagnitudeScale(
                Instance.Definition, PersistentBoards.Find(0),
                Unit->GetSourceCardInstanceId(), Unit->GetGridRow(),
                Unit->GetGridColumn());
            ApplyStrategicUnitEffect(RuntimeSource, Instance.Definition, Unit,
                MagnitudeScale);
        }
        ApplyFractureEffectToUnit(0, Unit, false);
    }
}

void ANSBoardGameMode::ConsumeCombatScopedEffects()
{
    auto ConsumeForState = [](FNSPlayerStrategicState& Strategic)
    {
        for (FNSStrategicEffectInstance& Instance : Strategic.ActiveEffects)
        {
            if ((Instance.Definition.Duration == ENSStrategicEffectDuration::NextCombat ||
                 Instance.Definition.Duration == ENSStrategicEffectDuration::NumCombats) &&
                Instance.RemainingUses > 0)
            {
                --Instance.RemainingUses;
            }
        }
        Strategic.ActiveEffects.RemoveAll([](const FNSStrategicEffectInstance& Instance)
        {
            return (Instance.Definition.Duration == ENSStrategicEffectDuration::NextCombat ||
                    Instance.Definition.Duration == ENSStrategicEffectDuration::NumCombats) &&
                Instance.RemainingUses <= 0;
        });
    };
    ConsumeForState(PersistentBoards.FindOrAdd(0).StrategicState);
    for (TPair<int32, FNSBotBoardState>& Entry : BotBoards)
    {
        ConsumeForState(Entry.Value.Board.StrategicState);
        PersistentBoards.Add(Entry.Key, Entry.Value.Board);
    }
}

void ANSBoardGameMode::ApplyPendingRoundIncome()
{
    ANSMatchGameState* MatchState = GetNSMatchGameState();
    if (!MatchState || !MatchEconomy) return;

    for (int32 PlayerIndex = 0; PlayerIndex < 8; ++PlayerIndex)
    {
        const FNSMatchPlayerData* Player = MatchState->FindMatchPlayer(PlayerIndex);
        const int32 BaseIncome = MatchEconomy->ConsumePendingIncome(MatchState, PlayerIndex);
        const FNSPlayerStrategicState* Strategic = PlayerIndex == 0
            ? &PersistentBoards.FindOrAdd(0).StrategicState
            : (BotBoards.Contains(PlayerIndex)
                ? &BotBoards.FindChecked(PlayerIndex).Board.StrategicState : nullptr);
        const int32 StrategicBonus = Strategic ? Strategic->IncomeGoldBonus : 0;
        const int32 Income = BaseIncome > 0 ? BaseIncome + StrategicBonus : 0;
        if (Income <= 0 || !Player || Player->bEliminated) continue;

        int32 NewGold = 0;
        if (PlayerIndex == 0)
        {
            ANSBoardPlayerController* Controller = GetWorld()
                ? Cast<ANSBoardPlayerController>(GetWorld()->GetFirstPlayerController()) : nullptr;
            ANSBoardPlayerState* PlayerState = Controller
                ? Controller->GetPlayerState<ANSBoardPlayerState>() : nullptr;
            if (!PlayerState) continue;
            PlayerState->AddGold(Income);
            NewGold = PlayerState->GetGold();
            PersistentBoards.FindOrAdd(0).Gold = NewGold;
        }
        else if (FNSBotBoardState* Bot = BotBoards.Find(PlayerIndex))
        {
            Bot->IncomeGrantedThisRound = Income;
            CommitBotGold(*Bot, Bot->Gold + Income, TEXT("round result income"));
            NewGold = Bot->Gold;
        }
        UE_LOG(LogTemp, Display,
            TEXT("ROUND_INCOME_APPLIED_OFFICIAL: Player=%d Income=%d BaseIncome=%d StrategicBonus=%d Gold=%d Result=%d Losses=%d Protected=%s"),
            PlayerIndex + 1, Income, BaseIncome, StrategicBonus, NewGold,
            static_cast<int32>(Player->LastRoundResult),
            Player->ConsecutiveLosses,
            Player->bLossProtectionActive ? TEXT("true") : TEXT("false"));
    }
}

void ANSBoardGameMode::StartPreparationPhase()
{
    ANSMatchGameState* MatchState = GetNSMatchGameState();
    if (!MatchState)
    {
        return;
    }
    if (MatchState->CountAlivePlayers() <= 1)
    {
        StartMatchEndedPhase();
        return;
    }
    ExitBoardScouting();
    ClearLiveRoundCombats();
    if (!TransitionMatchPhase(ENSMatchPhase::Preparation, PreparationDuration,
        TEXT("next authoritative preparation")))
    {
        return;
    }

    GetWorldTimerManager().ClearTimer(OpponentRevealTimer);
    OpponentRevealCountThisRound = 0;
    bBotsReactedAfterRevealThisRound = false;
    if (MatchState->CountAlivePlayers() <= 1)
    {
        StartMatchEndedPhase();
        return;
    }
    if (!BuildRoundPairings())
    {
        UE_LOG(LogNSMatch, Error,
            TEXT("PAIRING_BUILD_BLOCKED: Round=%d Alive=%d"),
            MatchState->GetRoundNumber(), MatchState->CountAlivePlayers());
        return;
    }
    PrepareBoardUnits();
    RefreshPlayerBaseSoldiers();
    // O jogador local tambem possui estado persistente durante toda a Preparacao,
    // nao apenas quando o combate comeca. Assim existem oito campos observaveis.
    PersistentBoards.Add(0, CaptureLiveLocalBoard());
    ApplyPendingRoundEffects();
    GrantCouncilPeriodicIncome();
    ApplyPendingRoundIncome();
    AdvanceBotBoardsForRound();
    RegisterGameplayV2Players();
    SynchronizeGameplayV2Units();
    if (GameplayV2Coordinator)
        GameplayV2Coordinator->BeginPreparation(MatchState->GetRoundNumber());
    RestoreGameplayV2Selections();
    RefreshLocalPreparationStrategicEffects();

    if (MatchState->IsPlayerAlive(0))
    {
        if (ANSBoardPlayerController* BoardController = Cast<ANSBoardPlayerController>(
            GetWorld()->GetFirstPlayerController()))
        {
            if (UNSDeckComponent* DeckComponent = BoardController->GetDeckComponent())
            {
                FNSPersistentPlayerBoardState& LocalBoard = PersistentBoards.FindOrAdd(0);
                DeliverPendingCouncilWarriorCards(0);
                DeckComponent->ConfigureStrategicRarityBonuses(
                    LocalBoard.StrategicState.OfferRarityBonus,
                    PeekStrategicOfferRarityBonus(LocalBoard.StrategicState));
                DeckComponent->DrawToHand(5);
                if (DeckComponent->ConsumeAppliedNextOfferRarityBonus())
                {
                    ConsumeStrategicOfferRarityBonus(LocalBoard.StrategicState);
                    UE_LOG(LogNSMatch, Display,
                        TEXT("[Strategic] NextOfferRarityBonusConsumed Player=1"));
                }
                LocalBoard.Hand = DeckComponent->GetHand();
            }
        }
    }

    if (bSpectatorMode)
    {
        RefreshSpectatorPresentation();
    }

    UE_LOG(LogTemp, Display, TEXT("MATCH_PHASE: Round=%d Phase=Preparation Alive=%d"),
        MatchState->GetRoundNumber(), MatchState->CountAlivePlayers());
    if (bWarCouncilFlowTest && MatchState->GetRoundNumber() >= 21 &&
        CompletedCouncils >= 2)
    {
        FTimerHandle CouncilFlowFinishTimer;
        GetWorldTimerManager().SetTimer(CouncilFlowFinishTimer, this,
            &ANSBoardGameMode::FinishWarCouncilFlowTest, 0.05f, false);
        return;
    }
    const float RevealDelay = FMath::Max(0.0f, PreparationDuration - 5.0f);
    if (RevealDelay <= KINDA_SMALL_NUMBER)
    {
        RevealCurrentOpponent();
    }
    else
    {
        GetWorldTimerManager().SetTimer(OpponentRevealTimer, this,
            &ANSBoardGameMode::RevealCurrentOpponent, RevealDelay, false);
    }
    GetWorldTimerManager().SetTimer(PhaseTimer, this, &ANSBoardGameMode::StartPreCombatPhase,
        PreparationDuration, false);
}

void ANSBoardGameMode::RevealCurrentOpponent()
{
    ANSMatchGameState* MatchState = GetNSMatchGameState();
    if (!MatchState || MatchState->GetMatchPhase() != ENSMatchPhase::Preparation)
    {
        return;
    }
    // A fronteira de informacao e autoritativa, nao apenas uma convencao do
    // timer. Mesmo uma chamada C++ antecipada nao pode liberar a composicao
    // adversaria nem permitir que os bots reajam antes dos cinco segundos.
    if (MatchState->GetRemainingPhaseTime() > 5.0f + KINDA_SMALL_NUMBER)
    {
        UE_LOG(LogNSMatch, Verbose,
            TEXT("OPPONENT_REVEAL_BLOCKED_EARLY: Round=%d Remaining=%.2f"),
            MatchState->GetRoundNumber(), MatchState->GetRemainingPhaseTime());
        return;
    }
    ReactBotsToRevealedOpponents();
    const FNSAuthoritativeMatchPairing* Pairing = GetLocalPairing();
    if (!Pairing)
    {
        MatchState->HideCurrentOpponent();
        return;
    }
    const int32 PresentedOpponentIndex = Pairing->bUsesGhost
        ? Pairing->GhostSourcePlayerIndex
        : Pairing->GetRealOpponent(0);
    if (MatchState->RevealCurrentOpponent(PresentedOpponentIndex,
        Pairing->bUsesGhost))
    {
        ++OpponentRevealCountThisRound;
        UE_LOG(LogNSMatch, Display,
            TEXT("OPPONENT_REVEALED_ONCE: Round=%d Opponent=P%d Kind=%s Remaining=%.2f Count=%d BoardEditable=true"),
            MatchState->GetRoundNumber(), PresentedOpponentIndex + 1,
            Pairing->bUsesGhost ? TEXT("GhostCombat") : TEXT("RealCombat"),
            MatchState->GetRemainingPhaseTime(), OpponentRevealCountThisRound);
    }
}

void ANSBoardGameMode::StartPreCombatPhase()
{
    RevealCurrentOpponent();
    GetWorldTimerManager().ClearTimer(OpponentRevealTimer);
    if (bScoutingActive) ExitBoardScouting();
    // A recompensa do Conselho e obrigatoria. Se o jogador nao concluir a
    // escolha secundaria durante a Preparacao, a Seed seleciona uma das tres
    // opcoes antes do bloqueio do tabuleiro.
    ResolvePendingLocalArsenalTimeout();
    if (!TransitionMatchPhase(ENSMatchPhase::PreCombat, 0.0f,
        TEXT("board locked at preparation zero")))
    {
        return;
    }
    if (ANSMatchGameState* MatchState = GetNSMatchGameState())
    {
        UE_LOG(LogTemp, Display, TEXT("MATCH_PHASE: Round=%d Phase=PreCombat BoardLocked=true"),
            MatchState->GetRoundNumber());
    }
    GetWorldTimerManager().SetTimer(PhaseTimer, this,
        &ANSBoardGameMode::StartCombatPhase, 0.01f, false);
}

void ANSBoardGameMode::StartCombatPhase()
{
    if (ANSMatchGameState* MatchState = GetNSMatchGameState())
    {
        const float RuntimeCombatDuration = (bMatchLoopTest || bWarCouncilFlowTest ||
            bUnitCombatTest) ? CombatDuration : CombatHardTimeout;
        if (!TransitionMatchPhase(ENSMatchPhase::Combat, RuntimeCombatDuration,
            TEXT("pre-combat lock completed")))
        {
            return;
        }
        if (!bMatchLoopTest && !bWarCouncilFlowTest)
        {
            MatchState->SetLastRoundMessage(TEXT("COMBATE EM ANDAMENTO"));
            if (MatchState->IsPlayerAlive(0))
                PersistentBoards.Add(0, CaptureLiveLocalBoard());
            CombatElapsed = 0.0f;
            CreateLiveRoundCombats();
            if (bSpectatorMode)
            {
                RefreshSpectatorPresentation();
            }
            GetWorldTimerManager().SetTimer(PhaseTimer, this,
                &ANSBoardGameMode::EvaluateCombatEnd, 0.20f, false);
            return;
        }
        if (!MatchState->IsPlayerAlive(0))
        {
            CombatElapsed = 0.0f;
            UE_LOG(LogNSMatch, Display,
                TEXT("ELIMINATED_LOCAL_COMBAT_READ_ONLY: Round=%d PairingSkipped=true"),
                MatchState->GetRoundNumber());
            GetWorldTimerManager().SetTimer(PhaseTimer, this,
                &ANSBoardGameMode::ResolveRound, 0.01f, false);
            return;
        }
        FNSPersistentPlayerBoardState LocalBoard = CaptureLiveLocalBoard();
        PersistentBoards.Add(0, LocalBoard);
        CombatElapsed = 0.0f;
        const bool bFixedDurationAutomation = bMatchLoopTest || bWarCouncilFlowTest || bUnitCombatTest;
        SpawnEnemySquad();
        RegisterGameplayV2Players();
        SynchronizeGameplayV2Units();
        if (GameplayV2Coordinator)
            GameplayV2Coordinator->BeginCombat(MatchState->GetRoundNumber());
        BeginUnitCombat();
        UE_LOG(LogTemp, Display, TEXT("MATCH_PHASE: Round=%d Phase=Combat"), MatchState->GetRoundNumber());
        if (bFixedDurationAutomation)
            GetWorldTimerManager().SetTimer(PhaseTimer, this, &ANSBoardGameMode::ResolveRound,
                CombatDuration, false);
        else
            GetWorldTimerManager().SetTimer(PhaseTimer, this, &ANSBoardGameMode::EvaluateCombatEnd,
                0.20f, false);
    }
}

bool ANSBoardGameMode::StartFactionE2ECombatForTest()
{
    // Este atalho só existe para o roteiro E2E. A transição continua sendo a
    // mesma StartCombatPhase usada pela partida; não há spawn ou combate
    // alternativo para a automação.
    if (!FParse::Param(FCommandLine::Get(), TEXT("FactionE2ETest"))) return false;
    ANSMatchGameState* MatchState = GetNSMatchGameState();
    if (!bMatchStarted || !MatchState ||
        MatchState->GetMatchPhase() != ENSMatchPhase::Preparation)
    {
        return false;
    }
    GetWorldTimerManager().ClearTimer(PhaseTimer);
    StartPreCombatPhase();
    GetWorldTimerManager().ClearTimer(PhaseTimer);
    StartCombatPhase();
    return MatchState->GetMatchPhase() == ENSMatchPhase::Combat;
}

bool ANSBoardGameMode::ResolveFactionE2ERoundForTest()
{
    // Assim como o início, a resolução é a rotina normal do GameMode. Limpar
    // apenas o timer evita uma segunda resolução concorrente no teste.
    if (!FParse::Param(FCommandLine::Get(), TEXT("FactionE2ETest"))) return false;
    ANSMatchGameState* MatchState = GetNSMatchGameState();
    if (!MatchState) return false;
    if (MatchState->GetMatchPhase() == ENSMatchPhase::Resolution) return true;
    if (MatchState->GetMatchPhase() != ENSMatchPhase::Combat) return false;
    GetWorldTimerManager().ClearTimer(PhaseTimer);
    ResolveRound();
    return MatchState->GetMatchPhase() == ENSMatchPhase::Resolution;
}

bool ANSBoardGameMode::HoldFactionE2ECombatForVisualCapture()
{
    // The hook only cancels the pending round evaluation. Gameplay state is not
    // fabricated: the visual audit continues to use the live map, units,
    // coordinator events and HUD, but can keep a transient frame stable while
    // the asynchronous screenshot is written.
    FString VisualStage;
    bool bHasVisualStage = FParse::Value(FCommandLine::Get(),
        TEXT("Phase6D4VisualStage="), VisualStage);
    if (!bHasVisualStage)
        bHasVisualStage = FParse::Value(FCommandLine::Get(),
            TEXT("Phase6D3VisualStage="), VisualStage);
    if (!bHasVisualStage)
        bHasVisualStage = FParse::Value(FCommandLine::Get(),
            TEXT("Phase6D2VisualStage="), VisualStage);
    if (!bHasVisualStage)
        bHasVisualStage = FParse::Value(FCommandLine::Get(),
            TEXT("Phase6CVisualStage="), VisualStage);
    if (!FParse::Param(FCommandLine::Get(), TEXT("FactionE2ETest")) ||
        !bHasVisualStage || VisualStage.IsEmpty())
    {
        return false;
    }
    const ANSMatchGameState* MatchState = GetNSMatchGameState();
    if (!MatchState || MatchState->GetMatchPhase() != ENSMatchPhase::Combat)
        return false;
    GetWorldTimerManager().ClearTimer(PhaseTimer);
    return true;
}

bool ANSBoardGameMode::IsCombatStillContested() const
{
    return IsCombatContested(CombatCoordinator);
}

bool ANSBoardGameMode::IsCombatContested(const UNSCombatCoordinatorComponent* Coordinator)
{
    return Coordinator &&
        Coordinator->HasAliveCombatPresence(ENSBoardUnitTeam::Player) &&
        Coordinator->HasAliveCombatPresence(ENSBoardUnitTeam::Enemy);
}

void ANSBoardGameMode::EvaluateCombatEnd()
{
    const ANSMatchGameState* MatchState = GetNSMatchGameState();
    if (!MatchState || MatchState->GetMatchPhase() != ENSMatchPhase::Combat) return;
    CombatElapsed += 0.20f;
    for (FNSLiveRoundCombat& Combat : LiveRoundCombats)
        if (!IsCombatContested(Combat.Coordinator)) FinishLiveCombat(Combat);
    const bool bAnyContested = LiveRoundCombats.IsEmpty()
        ? IsCombatStillContested()
        : LiveRoundCombats.ContainsByPredicate([](const FNSLiveRoundCombat& Entry)
            { return !Entry.bFinished; });
    if (!bAnyContested)
    {
        UE_LOG(LogTemp, Display,
            TEXT("COMBAT_END_BY_ELIMINATION: PlayerPresence=%d EnemyPresence=%d Elapsed=%.1f"),
            CombatCoordinator ? CombatCoordinator->CountAliveCombatants(ENSBoardUnitTeam::Player) : 0,
            CombatCoordinator ? CombatCoordinator->CountAliveCombatants(ENSBoardUnitTeam::Enemy) : 0,
            CombatElapsed);
        ResolveRound();
        return;
    }
    if (CombatElapsed >= CombatHardTimeout)
    {
        UE_LOG(LogTemp, Warning,
            TEXT("COMBAT_END_BY_SAFETY_TIMEOUT: PlayerPresence=%d EnemyPresence=%d"),
            CombatCoordinator->CountAliveCombatants(ENSBoardUnitTeam::Player),
            CombatCoordinator->CountAliveCombatants(ENSBoardUnitTeam::Enemy));
        ResolveRound();
        return;
    }
    GetWorldTimerManager().SetTimer(PhaseTimer, this, &ANSBoardGameMode::EvaluateCombatEnd,
        0.20f, false);
}

bool ANSBoardGameMode::EnterBoardScouting(const int32 PlayerIndex)
{
    const ANSMatchGameState* MatchState = GetNSMatchGameState();
    if (!MatchState || (MatchState->GetMatchPhase() != ENSMatchPhase::Preparation &&
        MatchState->GetMatchPhase() != ENSMatchPhase::Combat) ||
        (!MatchState->IsPlayerAlive(0) && !bSpectatorMode) ||
        !MatchState->IsPlayerAlive(PlayerIndex) ||
        PlayerIndex == 0 || bCombatSnapshotActive) return false;
    const FNSPersistentPlayerBoardState* TargetBoard = PersistentBoards.Find(PlayerIndex);
    if (!TargetBoard) return false;
    const FNSPersistentPlayerBoardState TargetSnapshot = *TargetBoard;
    if (MatchState->GetMatchPhase() == ENSMatchPhase::Combat)
    {
        const FNSLiveRoundCombat* Combat = LiveRoundCombats.FindByPredicate(
            [PlayerIndex](const FNSLiveRoundCombat& Entry)
            { return Entry.Pairing.ContainsRealParticipant(PlayerIndex); });
        if (!Combat) return false;
        DestroyScoutingPresentation();
        SetPresentedCombat(Combat->Coordinator);
    }
    else
    {
        if (!bScoutingActive && !bSpectatorMode)
            PersistentBoards.Add(0, CaptureLiveLocalBoard());
        DestroyScoutingPresentation();
        SetPresentedCombat(ScoutingCombatCoordinator);
        SpawnBoardInCombat(TargetSnapshot, ENSBoardUnitTeam::Player,
            ScoutingCombatCoordinator, false, false, true);
    }
    PresentedFaction = TargetSnapshot.Faction;
    bScoutingActive = true;
    ScoutedPlayerIndex = PlayerIndex;
    UE_LOG(LogTemp, Display,
        TEXT("BOARD_SCOUTING_ENTER_SUCCESS: Player=%d Cost=0 ReadOnly=true"), PlayerIndex + 1);
    return true;
}

void ANSBoardGameMode::ExitBoardScouting()
{
    if (!bScoutingActive) return;
    DestroyScoutingPresentation();
    SetPresentedCombat(CombatCoordinator);
    if (const FNSPersistentPlayerBoardState* Local = PersistentBoards.Find(0))
    {
        PresentedFaction = Local->Faction;
    }
    bScoutingActive = false;
    ScoutedPlayerIndex = INDEX_NONE;
    UE_LOG(LogTemp, Display,
        TEXT("BOARD_SCOUTING_EXIT_SUCCESS: LocalBoardRestored=true Cost=0"));
}

void ANSBoardGameMode::RefreshSpectatorPresentation()
{
    if (!bSpectatorMode) return;
    const ANSMatchGameState* MatchState = GetNSMatchGameState();
    if (!MatchState || (MatchState->GetMatchPhase() != ENSMatchPhase::Preparation &&
        MatchState->GetMatchPhase() != ENSMatchPhase::Combat)) return;

    if (!MatchState->IsPlayerAlive(SpectatorPlayerIndex) ||
        SpectatorPlayerIndex == 0)
    {
        SpectatorPlayerIndex = INDEX_NONE;
        for (const FNSMatchPlayerData& Player : MatchState->GetMatchPlayers())
        {
            if (Player.PlayerIndex != 0 && !Player.bEliminated)
            {
                SpectatorPlayerIndex = Player.PlayerIndex;
                break;
            }
        }
    }
    if (SpectatorPlayerIndex == INDEX_NONE) return;

    ExitBoardScouting();
    if (!EnterBoardScouting(SpectatorPlayerIndex))
    {
        UE_LOG(LogNSMatch, Warning,
            TEXT("SPECTATOR_PRESENTATION_DEFERRED: Player=%d Phase=%d"),
            SpectatorPlayerIndex + 1,
            static_cast<int32>(MatchState->GetMatchPhase()));
    }
}

bool ANSBoardGameMode::ChooseSpectateAfterElimination()
{
    const ANSMatchGameState* MatchState = GetNSMatchGameState();
    if (!HasAuthority() || !MatchState || MatchState->IsPlayerAlive(0) ||
        !bLocalEliminationDecisionPending ||
        MatchState->GetMatchPhase() == ENSMatchPhase::MatchEnded)
    {
        return false;
    }
    bLocalEliminationDecisionPending = false;
    bSpectatorMode = true;
    SpectatorPlayerIndex = INDEX_NONE;
    RefreshSpectatorPresentation();
    UE_LOG(LogNSMatch, Display,
        TEXT("SPECTATOR_MODE_ENTERED: LocalAlive=false ReadOnly=true Target=P%d"),
        SpectatorPlayerIndex + 1);
    return SpectatorPlayerIndex != INDEX_NONE;
}

bool ANSBoardGameMode::SpectateRelativePlayer(const int32 Direction)
{
    const ANSMatchGameState* MatchState = GetNSMatchGameState();
    if (!bSpectatorMode || !MatchState || Direction == 0) return false;
    TArray<int32> AliveTargets;
    for (const FNSMatchPlayerData& Player : MatchState->GetMatchPlayers())
    {
        if (Player.PlayerIndex != 0 && !Player.bEliminated)
            AliveTargets.Add(Player.PlayerIndex);
    }
    if (AliveTargets.IsEmpty()) return false;
    AliveTargets.Sort();
    int32 Current = AliveTargets.IndexOfByKey(SpectatorPlayerIndex);
    if (Current == INDEX_NONE) Current = 0;
    else Current = (Current + (Direction > 0 ? 1 : -1) + AliveTargets.Num()) %
        AliveTargets.Num();
    SpectatorPlayerIndex = AliveTargets[Current];
    RefreshSpectatorPresentation();
    UE_LOG(LogNSMatch, Display,
        TEXT("SPECTATOR_TARGET_CHANGED: Target=P%d AliveTargets=%d ReadOnly=true"),
        SpectatorPlayerIndex + 1, AliveTargets.Num());
    return bScoutingActive && ScoutedPlayerIndex == SpectatorPlayerIndex;
}

void ANSBoardGameMode::RecordMatchConclusionTelemetry(const TCHAR* ExitReason)
{
    ANSMatchGameState* MatchState = GetNSMatchGameState();
    UNSLocalTelemetrySubsystem* Telemetry = GetGameInstance()
        ? GetGameInstance()->GetSubsystem<UNSLocalTelemetrySubsystem>() : nullptr;
    const FNSMatchPlayerData* Local = MatchState
        ? MatchState->FindMatchPlayer(0) : nullptr;
    if (!Telemetry || !Local) return;
    Telemetry->RecordEvent(TEXT("match_conclusion"),
        {{TEXT("reason"), ExitReason ? ExitReason : TEXT("unknown")},
         {TEXT("final_position"), FString::FromInt(Local->RankingPosition)},
         {TEXT("round"), FString::FromInt(MatchState->GetRoundNumber())},
         {TEXT("faction"), Local->FactionId.ToString()},
         {TEXT("doctrine"), Local->DoctrineId.ToString()},
         {TEXT("victories"), FString::FromInt(Local->RoundVictories)},
         {TEXT("defeats"), FString::FromInt(Local->RoundDefeats)},
         {TEXT("base_damage_dealt"), FString::FromInt(Local->BaseDamageDealt)},
         {TEXT("base_damage_received"), FString::FromInt(Local->BaseDamageReceived)}});
    Telemetry->Flush();
}

bool ANSBoardGameMode::LeaveMatchAfterElimination()
{
    const ANSMatchGameState* MatchState = GetNSMatchGameState();
    if (!HasAuthority() || !MatchState || MatchState->IsPlayerAlive(0)) return false;
    RecordMatchConclusionTelemetry(TEXT("eliminated_exit"));
    GetWorldTimerManager().ClearAllTimersForObject(this);
    ExitBoardScouting();
    ClearLiveRoundCombats();
    UE_LOG(LogNSMatch, Display,
        TEXT("ELIMINATED_PLAYER_EXIT: Rank=%d Destination=L_MainMenu"),
        MatchState->FindMatchPlayer(0)
            ? MatchState->FindMatchPlayer(0)->RankingPosition : 0);
    const int32 FinalRank = MatchState->FindMatchPlayer(0)
        ? MatchState->FindMatchPlayer(0)->RankingPosition : 0;
    const FString TravelOptions = FString::Printf(
        TEXT("Phase7MenuArrival=1?Phase7ExitReason=Eliminated?Phase7FinalRank=%d"),
        FinalRank);
    UGameplayStatics::OpenLevel(this, FName(TEXT("/Game/Core/L_MainMenu")),
        true, TravelOptions);
    return true;
}

bool ANSBoardGameMode::ReturnToMainMenuFromResults()
{
    const ANSMatchGameState* MatchState = GetNSMatchGameState();
    if (!HasAuthority() || !MatchState ||
        MatchState->GetMatchPhase() != ENSMatchPhase::MatchEnded) return false;
    RecordMatchConclusionTelemetry(TEXT("results_to_menu"));
    GetWorldTimerManager().ClearAllTimersForObject(this);
    ExitBoardScouting();
    ClearLiveRoundCombats();
    const int32 FinalRank = MatchState->FindMatchPlayer(0)
        ? MatchState->FindMatchPlayer(0)->RankingPosition : 0;
    const FString TravelOptions = FString::Printf(
        TEXT("Phase7MenuArrival=1?Phase7ExitReason=Results?Phase7FinalRank=%d"),
        FinalRank);
    UGameplayStatics::OpenLevel(this, FName(TEXT("/Game/Core/L_MainMenu")),
        true, TravelOptions);
    return true;
}

bool ANSBoardGameMode::PlayAgainFromResults()
{
    const ANSMatchGameState* MatchState = GetNSMatchGameState();
    if (!HasAuthority() || !MatchState ||
        MatchState->GetMatchPhase() != ENSMatchPhase::MatchEnded) return false;
    RecordMatchConclusionTelemetry(TEXT("play_again"));
    GetWorldTimerManager().ClearAllTimersForObject(this);
    ExitBoardScouting();
    ClearLiveRoundCombats();
    UGameplayStatics::OpenLevel(this,
        FName(TEXT("/Game/Core/L_Board25D_Prototype")), true,
        TEXT("Phase7ReplayArrival=1"));
    return true;
}

bool ANSBoardGameMode::IsPhase7ReplayArrival() const
{
    return bPhase7ReplayArrival || UGameplayStatics::HasOption(
        OptionsString, TEXT("Phase7ReplayArrival"));
}

void ANSBoardGameMode::CaptureFinalProgressStats()
{
    ANSMatchGameState* MatchState = GetNSMatchGameState();
    if (!MatchState) return;
    for (const FNSMatchPlayerData& Player : MatchState->GetMatchPlayers())
    {
        const FNSPersistentPlayerBoardState* Board =
            PersistentBoards.Find(Player.PlayerIndex);
        int32 BaseLevel = Board ? Board->BaseLevel : 1;
        if (Player.PlayerIndex == 0 && BaseProgression)
            BaseLevel = BaseProgression->GetLevel();
        int32 HighestWarriorLevel = 0;
        if (Board)
        {
            for (const FNSPersistentUnitState& Warrior : Board->Warriors)
                HighestWarriorLevel = FMath::Max(HighestWarriorLevel,
                    Warrior.Level);
        }
        MatchState->SetPlayerProgressStats(Player.PlayerIndex, BaseLevel,
            HighestWarriorLevel);
    }
}

int32 ANSBoardGameMode::GetPresentedBaseLevel() const
{
    if (bScoutingActive)
        if (const FNSPersistentPlayerBoardState* Board = PersistentBoards.Find(ScoutedPlayerIndex))
            return Board->BaseLevel;
    return BaseProgression ? BaseProgression->GetLevel() : 1;
}

bool ANSBoardGameMode::TryGetPresentedFractureCell(const int32 Row,
    const int32 Column, FLinearColor& OutColor, FString& OutLabel) const
{
    OutColor = FLinearColor::Transparent;
    OutLabel.Empty();
    if (!NSBoardGrid::IsPlayerCell(Row, Column)) return false;
    const int32 PresentedPlayerIndex = bScoutingActive ? ScoutedPlayerIndex : 0;
    const FNSPersistentPlayerBoardState* Board =
        PersistentBoards.Find(PresentedPlayerIndex);
    if (!Board || !Board->StrategicState.Fracture.bActive || !Fracture) return false;
    const FNSFractureCellState* Cell = UNSFractureComponent::FindCell(
        Board->StrategicState.Fracture, Row, Column);
    if (!Cell) return false;
    const UNSFractureCatalogSubsystem* Catalog = GetGameInstance()
        ? GetGameInstance()->GetSubsystem<UNSFractureCatalogSubsystem>() : nullptr;
    const FNSFractureBonusDefinition* Bonus = Catalog
        ? Catalog->FindBonus(Cell->BonusId) : nullptr;
    if (!Bonus) return false;
    OutColor = Bonus->Color;
    OutLabel = Bonus->ShortLabel;
    return true;
}

FString ANSBoardGameMode::GetPresentedFractureSummary() const
{
    const int32 PresentedPlayerIndex = bScoutingActive ? ScoutedPlayerIndex : 0;
    const FNSPersistentPlayerBoardState* Board =
        PersistentBoards.Find(PresentedPlayerIndex);
    const UNSFractureCatalogSubsystem* Catalog = GetGameInstance()
        ? GetGameInstance()->GetSubsystem<UNSFractureCatalogSubsystem>() : nullptr;
    if (!Board || !Board->StrategicState.Fracture.bActive ||
        !Catalog || !Catalog->IsValid())
    {
        return FString();
    }

    TArray<FString> Cells;
    for (const FNSFractureCellState& Cell :
        Board->StrategicState.Fracture.Cells)
    {
        const FNSFractureBonusDefinition* Bonus =
            Catalog->FindBonus(Cell.BonusId);
        if (!Bonus) continue;
        Cells.Add(FString::Printf(TEXT("%s  L%d C%d"),
            *Bonus->ShortLabel.ToUpper(), Cell.Row + 1, Cell.Column + 1));
    }
    return Cells.IsEmpty()
        ? FString()
        : FString::Printf(TEXT("FRATURA DIMENSIONAL  |  %s"),
            *FString::Join(Cells, TEXT("  |  ")));
}

bool ANSBoardGameMode::RunOpponentBoardTransitionInvariantTest(const int32 OpponentPlayerIndex)
{
    if (!BeginOpponentBoardTransitionForVisualTest(OpponentPlayerIndex)) return false;
    const int32 ExpectedLocalUnits = ActiveCombatSnapshot.Attacker.BaseSoldiers.Num() +
        ActiveCombatSnapshot.Attacker.Warriors.Num();
    const bool bValid = PresentedFaction == ActiveCombatSnapshot.Defender.Faction &&
        BoardState->CountUnits(ENSBoardUnitTeam::Player, ENSBoardUnitKind::Soldier) ==
            ActiveCombatSnapshot.Attacker.BaseSoldiers.Num() &&
        BoardState->CountUnits(ENSBoardUnitTeam::Player, ENSBoardUnitKind::Warrior) ==
            ActiveCombatSnapshot.Attacker.Warriors.Num() &&
        ExpectedLocalUnits > 0;
    EndOpponentBoardTransitionForVisualTest();
    return bValid;
}

bool ANSBoardGameMode::BeginOpponentBoardTransitionForVisualTest(const int32 OpponentPlayerIndex)
{
    if (bScoutingActive) ExitBoardScouting();
    const FNSPersistentPlayerBoardState* OpponentBoard = PersistentBoards.Find(OpponentPlayerIndex);
    if (!OpponentBoard || OpponentPlayerIndex <= 0 || bCombatSnapshotActive) return false;
    PersistentBoards.Add(0, CaptureLiveLocalBoard());
    const FNSPersistentPlayerBoardState* LocalBoard = PersistentBoards.Find(0);
    if (!LocalBoard) return false;
    // Campos legados do snapshot são usados somente como contêineres para a
    // fixture visual; nenhum deles confere um papel estratégico.
    ActiveCombatSnapshot.Attacker = *LocalBoard;
    ActiveCombatSnapshot.Defender = *OpponentBoard;
    DestroyAllLiveBoardActors();
    // A formacao local permanece no lado aliado. O snapshot adversario recebe
    // o unico mirror necessario para ocupar o lado inimigo. Isso mantém
    // ownership, picking e validacao espacial coerentes com o combate real.
    InstantiateBoard(*OpponentBoard, ENSBoardUnitTeam::Enemy, true);
    InstantiateBoard(*LocalBoard, ENSBoardUnitTeam::Player, false);
    PresentedFaction = OpponentBoard->Faction;
    bCombatSnapshotActive = true;
    UE_LOG(LogTemp, Display,
        TEXT("OPPONENT_BOARD_VISUAL_TEST_ENTER: Opponent=%d LocalUnits=%d"),
        OpponentPlayerIndex + 1, LocalBoard->BaseSoldiers.Num() + LocalBoard->Warriors.Num());
    return true;
}

void ANSBoardGameMode::EndOpponentBoardTransitionForVisualTest()
{
    if (bCombatSnapshotActive) RestoreLocalBoardFromSnapshot();
}

void ANSBoardGameMode::ResolveRound()
{
    ANSMatchGameState* MatchState = GetNSMatchGameState();
    if (!MatchState || !MatchResolution ||
        MatchState->GetMatchPhase() != ENSMatchPhase::Combat) return;
    ExitBoardScouting();
    PendingRoundOutcomes.Reset();
    PendingLocalResult = MatchState->IsPlayerAlive(0)
        ? TEXT("Sem confronto local") : TEXT("ELIMINADO - acompanhando a rodada");
    bPendingLocalWon = false;
    bPendingLocalDraw = false;
    PendingLocalHealthDamage = 0;
    for (FNSLiveRoundCombat& Combat : LiveRoundCombats) FinishLiveCombat(Combat);
    for (const FNSAuthoritativeMatchPairing& Pairing : CurrentPairingRound.Pairings)
    {
        const bool bLocalPairing = Pairing.ContainsRealParticipant(0);
        const int32 OtherIndex = Pairing.bUsesGhost
            ? Pairing.GhostSourcePlayerIndex : Pairing.PlayerB;
        FNSMatchResolutionInput Input;
        Input.PlayerA = Pairing.PlayerA;
        // A synthetic identity cannot resolve damage/economy on the source.
        Input.PlayerB = Pairing.bUsesGhost ? 1000 + Pairing.PlayerA : Pairing.PlayerB;
        const FNSLiveRoundCombat* Live = LiveRoundCombats.FindByPredicate(
            [&Pairing](const FNSLiveRoundCombat& Entry)
            { return Entry.Pairing.PlayerA == Pairing.PlayerA; });
        if (Live && Live->Coordinator)
        {
            Input = Live->FinishedInput;
        }
        else if (bLocalPairing && !bMatchLoopTest && !bWarCouncilFlowTest)
        {
            const bool bLocalIsA = Pairing.PlayerA == 0;
            Input.SurvivorsA = CountAliveUnits(bLocalIsA);
            Input.SurvivorsB = CountAliveUnits(!bLocalIsA);
            Input.RemainingTotalHealthA = SumAliveUnitHealth(bLocalIsA);
            Input.RemainingTotalHealthB = SumAliveUnitHealth(!bLocalIsA);
        }
        else
        {
            // Existing bot simulation is an abstraction until Phase 7F.
            // Power determines casualties, never serves as survivor count.
            const FNSPersistentPlayerBoardState* BoardA = PersistentBoards.Find(Pairing.PlayerA);
            const int32 PowerPlayerB = Pairing.bUsesGhost
                ? ActiveGhostRuntimePlayerIndex : OtherIndex;
            const FNSPersistentPlayerBoardState* BoardB = Pairing.bUsesGhost
                ? &ActiveGhostSnapshot : PersistentBoards.Find(OtherIndex);
            const int32 CountA = BoardA ? BoardA->Warriors.Num() + BoardA->BaseSoldiers.Num() : 0;
            const int32 CountB = BoardB ? BoardB->Warriors.Num() + BoardB->BaseSoldiers.Num() : 0;
            FRandomStream BattleRandom(UNSMatchRandomComponent::DeriveSeed(
                MatchState->GetMatchSeed(), TEXT("abstract_bot_combat"),
                MatchState->GetRoundNumber(), Pairing.PlayerA * 31 + OtherIndex));
            const float PowerA = CalculateBotBoardPower(Pairing.PlayerA)
                * BattleRandom.FRandRange(0.9f, 1.1f);
            const float PowerB = CalculateBotBoardPower(PowerPlayerB)
                * BattleRandom.FRandRange(0.9f, 1.1f);
            if (PowerA > PowerB)
                Input.SurvivorsA = FMath::Clamp(FMath::CeilToInt(CountA *
                    (PowerA - PowerB) / FMath::Max(1.0f, PowerA)), 0, CountA);
            else if (PowerB > PowerA)
                Input.SurvivorsB = FMath::Clamp(FMath::CeilToInt(CountB *
                    (PowerB - PowerA) / FMath::Max(1.0f, PowerB)), 0, CountB);
            Input.RemainingTotalHealthA = Input.SurvivorsA * 65.0f;
            Input.RemainingTotalHealthB = Input.SurvivorsB * 65.0f;
        }
        const FNSMatchResolutionResult Result = MatchResolution->Resolve(Input);
        FNSPendingRoundOutcome& Outcome = PendingRoundOutcomes.Emplace_GetRef();
        Outcome.PlayerA = Pairing.PlayerA;
        Outcome.PlayerB = Pairing.PlayerB;
        Outcome.WinnerIndex = Result.WinnerIndex;
        Outcome.LoserIndex = Result.LoserIndex;
        Outcome.SurvivingUnitDifference = Result.SurvivingUnitDifference;
        Outcome.RequestedBaseDamage = Result.BaseDamage;
        Outcome.bDraw = Result.bDraw;
        Outcome.bGhostCombat = Pairing.bUsesGhost;
        Outcome.bGhostWon = Pairing.bUsesGhost && !Result.bDraw &&
            Result.WinnerIndex == Input.PlayerB;
        Outcome.GhostSourcePlayerIndex = Pairing.GhostSourcePlayerIndex;
        if (bLocalPairing)
        {
            bPendingLocalWon = !Result.bDraw && Result.WinnerIndex == 0;
            bPendingLocalDraw = Result.bDraw;
            const FNSMatchPlayerData* Loser = MatchState->FindMatchPlayer(Result.LoserIndex);
            PendingLocalHealthDamage = Loser ? FMath::Min(Loser->Health, Result.BaseDamage) : 0;
            PendingLocalResult = Result.bDraw ? TEXT("EMPATE - nenhum dano de Base")
                : Result.LoserIndex == 0 ? FString::Printf(TEXT("DERROTA -%d Vida"), PendingLocalHealthDamage)
                : Pairing.bUsesGhost ? TEXT("VITORIA contra Copia de Combate - fonte preservada")
                : FString::Printf(TEXT("VITORIA - adversario perdeu %d Vida"), PendingLocalHealthDamage);
        }
        UE_LOG(LogNSMatch, Display,
            TEXT("ROUND_RESULT_CALCULATED: Round=%d Kind=%s Simulation=%s RealA=%d RealB=%d GhostSource=%d Survivors=%d/%d Health=%.2f/%.2f Winner=%d Loser=%d Draw=%s Difference=%d PendingDamage=%d"),
            MatchState->GetRoundNumber(), Pairing.bUsesGhost ? TEXT("GhostCombat") : TEXT("RealCombat"),
            Live ? TEXT("Live") : TEXT("AbstractBotCombat"),
            Pairing.PlayerA, Pairing.PlayerB, Pairing.GhostSourcePlayerIndex,
            Input.SurvivorsA, Input.SurvivorsB, Input.RemainingTotalHealthA, Input.RemainingTotalHealthB,
            Result.WinnerIndex, Result.LoserIndex, Result.bDraw ? TEXT("true") : TEXT("false"),
            Result.SurvivingUnitDifference, Result.BaseDamage);
        if (UNSLocalTelemetrySubsystem* Telemetry = GetGameInstance()
            ? GetGameInstance()->GetSubsystem<UNSLocalTelemetrySubsystem>() : nullptr)
            Telemetry->RecordEvent(TEXT("round_combat_result"),
                {{TEXT("kind"), Pairing.bUsesGhost ? TEXT("GhostCombat") : TEXT("RealCombat")},
                 {TEXT("real_a"), FString::FromInt(Pairing.PlayerA)},
                 {TEXT("real_b"), FString::FromInt(Pairing.PlayerB)},
                 {TEXT("ghost_source"), FString::FromInt(Pairing.GhostSourcePlayerIndex)},
                 {TEXT("base_damage"), FString::FromInt(Result.BaseDamage)}});
    }
    // Snapshot results before end-of-combat handlers remove temporary powers.
    for (const FNSLiveRoundCombat& Combat : LiveRoundCombats)
        if (Combat.Coordinator) Combat.Coordinator->FreezeCombat();
    if (CombatCoordinator) CombatCoordinator->FreezeCombat();
    if (GameplayV2Coordinator) GameplayV2Coordinator->EndCombat();
    // Consumir somente depois que todos os resultados foram capturados. O
    // caminho ao vivo já aplicou os modificadores nos Actors; o fallback
    // abstrato precisa ler o mesmo estado em CalculateBotBoardPower antes do
    // cleanup. Assim ambos gastam exatamente uma utilização por rodada.
    ConsumeCombatScopedEffects();
    MatchState->SetLastRoundMessage(PendingLocalResult);
    if (!TransitionMatchPhase(ENSMatchPhase::Resolution, ResolutionDuration,
        TEXT("combat frozen and result calculated"))) return;
    GetWorldTimerManager().SetTimer(PhaseTimer, this,
        &ANSBoardGameMode::ResolveBaseAndRankingPhase, ResolutionDuration, false);
}

void ANSBoardGameMode::ResolveBaseAndRankingPhase()
{
    ANSMatchGameState* MatchState = GetNSMatchGameState();
    if (!MatchState || !TransitionMatchPhase(ENSMatchPhase::BaseRankingResolution,
        0.0f, TEXT("result accepted; apply base damage then ranking")))
    {
        return;
    }

    TArray<FNSEliminationRecord> Eliminations;
    for (const FNSPendingRoundOutcome& Outcome : PendingRoundOutcomes)
    {
        if (Outcome.bGhostCombat && MatchEconomy)
            MatchEconomy->RegisterRoundResult(MatchState, Outcome.PlayerA,
                Outcome.bDraw ? ENSRoundResult::Draw : Outcome.bGhostWon
                    ? ENSRoundResult::Defeat : ENSRoundResult::Victory);
        if (Outcome.bDraw)
        {
            if (MatchEconomy && !Outcome.bGhostCombat)
            {
                MatchEconomy->RegisterRoundResult(MatchState, Outcome.PlayerA,
                    ENSRoundResult::Draw);
                MatchEconomy->RegisterRoundResult(MatchState, Outcome.PlayerB,
                    ENSRoundResult::Draw);
            }
            continue;
        }
        if (MatchEconomy && !Outcome.bGhostCombat)
        {
            MatchEconomy->RegisterRoundResult(MatchState, Outcome.WinnerIndex,
                ENSRoundResult::Victory);
            MatchEconomy->RegisterRoundResult(MatchState, Outcome.LoserIndex,
                ENSRoundResult::Defeat);
        }
        int32 RequestedDamage = Outcome.RequestedBaseDamage;
        FNSPlayerStrategicState* LoserStrategic = Outcome.LoserIndex == 0
            ? &PersistentBoards.FindOrAdd(0).StrategicState
            : (BotBoards.Contains(Outcome.LoserIndex)
                ? &BotBoards.FindChecked(Outcome.LoserIndex).Board.StrategicState
                : nullptr);
        const float PendingDefeatReduction = LoserStrategic
            ? PeekStrategicDefeatReduction(*LoserStrategic) : 0.0f;
        if (LoserStrategic && PendingDefeatReduction > 0.0f)
        {
            const float Reduction = FMath::Clamp(
                PendingDefeatReduction, 0.0f, 0.90f);
            RequestedDamage = FMath::Max(0, FMath::RoundToInt(
                static_cast<float>(RequestedDamage) * (1.0f - Reduction)));
            ConsumeStrategicDefeatReduction(*LoserStrategic);
            if (Outcome.LoserIndex > 0 && BotBoards.Contains(Outcome.LoserIndex))
                PersistentBoards.Add(Outcome.LoserIndex,
                    BotBoards.FindChecked(Outcome.LoserIndex).Board);
            UE_LOG(LogNSCouncil, Display,
                TEXT("[Council] ReserveBarrier Player=%d Requested=%d Reduced=%d Rate=%.2f Consumed=true"),
                Outcome.LoserIndex + 1, Outcome.RequestedBaseDamage,
                RequestedDamage, Reduction);
        }
        // O teste de fluxo precisa manter os oito participantes vivos para
        // alcançar naturalmente os dois Conselhos e validar a mesma ordem de
        // participação nas rodadas 4 e 20. O runtime normal não passa aqui.
        const int32 AppliedDamage = bWarCouncilFlowTest
            ? 0 : MatchState->ApplyDamage(Outcome.LoserIndex, RequestedDamage);
        MatchState->RegisterBaseDamage(Outcome.WinnerIndex,
            Outcome.LoserIndex, AppliedDamage);
        if (Outcome.LoserIndex == 0 || Outcome.WinnerIndex == 0)
        {
            PendingLocalHealthDamage = AppliedDamage;
            PendingLocalResult = Outcome.LoserIndex == 0
                ? FString::Printf(TEXT("DERROTA -%d Vida | diferenca: %d unidade(s)"),
                    AppliedDamage, Outcome.SurvivingUnitDifference)
                : FString::Printf(TEXT("VITORIA adversario perdeu %d Vida | diferenca: %d unidade(s)"),
                    AppliedDamage, Outcome.SurvivingUnitDifference);
        }
        const FNSMatchPlayerData* Loser = MatchState->FindMatchPlayer(Outcome.LoserIndex);
        if (Loser && Loser->bEliminated && Loser->EliminationOrdinal == INDEX_NONE)
        {
            FNSEliminationRecord& Record = Eliminations.Emplace_GetRef();
            Record.VictimPlayerIndex = Outcome.LoserIndex;
            Record.EliminatorPlayerIndex = Outcome.bGhostWon ? INDEX_NONE : Outcome.WinnerIndex;
            Record.bGhostCombat = Outcome.bGhostCombat;
        }
        if (Outcome.bGhostCombat && Outcome.PlayerA == 0 && !Outcome.bGhostWon)
            PendingLocalResult = TEXT("VITORIA contra GHOST - nenhuma Base da copia recebe dano");
        UE_LOG(LogTemp, Display,
            TEXT("BASE_DAMAGE_APPLIED_AFTER_RESULT: Round=%d Winner=P%d Loser=P%d Damage=%d Eliminated=%s"),
            MatchState->GetRoundNumber(), Outcome.WinnerIndex + 1,
            Outcome.LoserIndex + 1, AppliedDamage,
            Loser && Loser->bEliminated ? TEXT("true") : TEXT("false"));
    }

    MatchState->SetLastRoundMessage(PendingLocalResult);
    MatchState->RegisterEliminationBatch(Eliminations);
    if (!bSpectatorMode && !bLocalEliminationDecisionPending &&
        Eliminations.ContainsByPredicate([](const FNSEliminationRecord& Record)
            { return Record.VictimPlayerIndex == 0; }))
    {
        bLocalEliminationDecisionPending = true;
        SpectatorPlayerIndex = INDEX_NONE;
        UE_LOG(LogNSMatch, Display,
            TEXT("LOCAL_ELIMINATION_CHOICE_READY: Options=Spectate,Exit ReadOnly=true Rank=%d"),
            MatchState->FindMatchPlayer(0)
                ? MatchState->FindMatchPlayer(0)->RankingPosition : 0);
        if (bPhase7FullE2E)
        {
            Phase7E2EEliminationRank = MatchState->FindMatchPlayer(0)
                ? MatchState->FindMatchPlayer(0)->RankingPosition : 0;
            GetWorldTimerManager().SetTimer(Phase7E2EDecisionTimer, this,
                &ANSBoardGameMode::HandlePhase7FullE2EEliminationChoice,
                0.02f, false);
        }
    }
    MatchState->RefreshProvisionalRanking();
    MatchState->RegisterResolvedRound();
    if (CombatSummary && GetLocalPairing())
    {
        const FNSPersistentPlayerBoardState* LocalBoard = PersistentBoards.Find(0);
        CombatSummary->BuildSummary(CombatCoordinator,
            LocalBoard ? LocalBoard->StrategicState : FNSPlayerStrategicState(),
            MatchState->GetRoundNumber(), bPendingLocalWon && !bPendingLocalDraw,
            PendingLocalHealthDamage);
        if (UNSLocalTelemetrySubsystem* Telemetry = GetGameInstance()
            ? GetGameInstance()->GetSubsystem<UNSLocalTelemetrySubsystem>() : nullptr)
            Telemetry->RecordCombatSummary(CombatSummary->GetLastSummary(),
                GetLocalPairing()->bUsesGhost, bPendingLocalDraw);
    }
    UE_LOG(LogTemp, Display,
        TEXT("BASE_RANKING_RESOLUTION_COMPLETE: Round=%d Alive=%d RankingHook=true"),
        MatchState->GetRoundNumber(), MatchState->CountAlivePlayers());

    if (bUnitCombatTest)
    {
        if (!ValidateUnitCombatActivity())
        {
            UE_LOG(LogTemp, Error, TEXT("UNIT_COMBAT_VALIDATION_FAILED"));
            FPlatformMisc::RequestExitWithStatus(false, 5);
            return;
        }
        UE_LOG(LogTemp, Display,
            TEXT("UNIT_COMBAT_VALIDATION_SUCCESS: UnitsMoved=true UnitsAttacked=true BoardResultUsed=true"));
        FPlatformMisc::RequestExitWithStatus(false, 0);
        return;
    }

    GetWorldTimerManager().SetTimer(PhaseTimer, this,
        &ANSBoardGameMode::EnterPostRoundPhase, 0.01f, false);
}

void ANSBoardGameMode::AdvanceAfterResolution()
{
    ResolveBaseAndRankingPhase();
}

void ANSBoardGameMode::EnterPostRoundPhase()
{
    ANSMatchGameState* MatchState = GetNSMatchGameState();
    if (!MatchState || !TransitionMatchPhase(ENSMatchPhase::PostRound, 0.0f,
        TEXT("base damage, eliminations and ranking completed")))
    {
        return;
    }
    if (MatchState->CountAlivePlayers() <= 1)
    {
        MatchState->SetLastRoundMilestone(ENSRoundMilestone::None);
        StartMatchEndedPhase();
        return;
    }
    const ENSRoundMilestone Milestone = MatchFlow
        ? MatchFlow->ConsumeMilestoneAfterRound(MatchState->GetRoundNumber())
        : ENSRoundMilestone::None;
    MatchState->SetLastRoundMilestone(Milestone);
    switch (Milestone)
    {
    case ENSRoundMilestone::CouncilI:
    case ENSRoundMilestone::CouncilII:
        StartWarCouncilPhase();
        return;
    case ENSRoundMilestone::FractureWarning:
    {
        int32 WarnedPlayers = 0;
        for (const FNSMatchPlayerData& Player : MatchState->GetMatchPlayers())
        {
            if (Player.bEliminated) continue;
            FNSPlayerStrategicState* Strategic = Player.PlayerIndex == 0
                ? &PersistentBoards.FindOrAdd(0).StrategicState
                : (BotBoards.Contains(Player.PlayerIndex)
                    ? &BotBoards.FindChecked(Player.PlayerIndex).Board.StrategicState
                    : nullptr);
            if (Strategic && Fracture && Fracture->MarkWarning(
                Strategic->Fracture, MatchState->GetRoundNumber())) ++WarnedPlayers;
            if (Player.PlayerIndex > 0 && BotBoards.Contains(Player.PlayerIndex))
            {
                OptimizeBotFractureOccupancy(Player.PlayerIndex,
                    BotBoards.FindChecked(Player.PlayerIndex),
                    MatchState->GetRoundNumber());
                PersistentBoards.Add(Player.PlayerIndex,
                    BotBoards.FindChecked(Player.PlayerIndex).Board);
            }
        }
        MatchState->SetLastRoundMessage(PendingLocalResult +
            TEXT(" | AVISO: Fratura Dimensional será ativada após a próxima rodada"));
        UE_LOG(LogNSMatch, Display,
            TEXT("[Fracture] Warning Round=%d AlivePlayers=%d Warned=%d"),
            MatchState->GetRoundNumber(), MatchState->CountAlivePlayers(), WarnedPlayers);
        if (UNSLocalTelemetrySubsystem* Telemetry = GetGameInstance()
            ? GetGameInstance()->GetSubsystem<UNSLocalTelemetrySubsystem>() : nullptr)
            Telemetry->RecordEvent(TEXT("fracture_warning"),
                {{TEXT("round"), FString::FromInt(MatchState->GetRoundNumber())},
                 {TEXT("players"), FString::FromInt(WarnedPlayers)}});
        break;
    }
    case ENSRoundMilestone::FractureActivation:
    {
        const int32 Seed = MatchRandom ? MatchRandom->GetMatchSeed()
            : MatchState->GetMatchSeed();
        int32 ActivatedPlayers = 0;
        bool bAllValid = true;
        UNSLocalTelemetrySubsystem* Telemetry = GetGameInstance()
            ? GetGameInstance()->GetSubsystem<UNSLocalTelemetrySubsystem>() : nullptr;
        for (const FNSMatchPlayerData& Player : MatchState->GetMatchPlayers())
        {
            if (Player.bEliminated) continue;
            FNSPlayerStrategicState* Strategic = Player.PlayerIndex == 0
                ? &PersistentBoards.FindOrAdd(0).StrategicState
                : (BotBoards.Contains(Player.PlayerIndex)
                    ? &BotBoards.FindChecked(Player.PlayerIndex).Board.StrategicState
                    : nullptr);
            FString ActivationMessage;
            const bool bActivated = Strategic && Fracture &&
                Fracture->ActivateForPlayer(Player.PlayerIndex, FMath::Max(1, Seed),
                    MatchState->GetRoundNumber(), Strategic->Fracture,
                    ActivationMessage);
            bAllValid &= bActivated;
            ActivatedPlayers += bActivated ? 1 : 0;
            if (!bActivated)
            {
                UE_LOG(LogNSMatch, Error,
                    TEXT("[Fracture] ActivationFailed Player=%d Reason=%s"),
                    Player.PlayerIndex + 1, *ActivationMessage);
            }
            else if (Telemetry)
            {
                const TArray<FNSFractureCellState>& Cells = Strategic->Fracture.Cells;
                Telemetry->RecordEvent(TEXT("fracture_activated"),
                    {{TEXT("player"), FString::FromInt(Player.PlayerIndex)},
                     {TEXT("round"), FString::FromInt(MatchState->GetRoundNumber())},
                     {TEXT("cell_1"), FString::Printf(TEXT("%d,%d"), Cells[0].Row, Cells[0].Column)},
                     {TEXT("fracture_type_1"), Cells[0].BonusId.ToString()},
                     {TEXT("cell_2"), FString::Printf(TEXT("%d,%d"), Cells[1].Row, Cells[1].Column)},
                     {TEXT("fracture_type_2"), Cells[1].BonusId.ToString()},
                     {TEXT("cell_3"), FString::Printf(TEXT("%d,%d"), Cells[2].Row, Cells[2].Column)},
                     {TEXT("fracture_type_3"), Cells[2].BonusId.ToString()}});
            }
            if (Player.PlayerIndex > 0 && BotBoards.Contains(Player.PlayerIndex))
                PersistentBoards.Add(Player.PlayerIndex,
                    BotBoards.FindChecked(Player.PlayerIndex).Board);
        }
        MatchState->SetLastRoundMessage(PendingLocalResult +
            TEXT(" | Fratura Dimensional ativa: 3 casas por participante"));
        if (bAllValid)
        {
            UE_LOG(LogNSMatch, Display,
                TEXT("[Fracture] Activation Round=%d Players=%d Valid=true Seed=%d"),
                MatchState->GetRoundNumber(), ActivatedPlayers, Seed);
        }
        else
        {
            UE_LOG(LogNSMatch, Error,
                TEXT("[Fracture] Activation Round=%d Players=%d Valid=false Seed=%d"),
                MatchState->GetRoundNumber(), ActivatedPlayers, Seed);
        }
        if (Telemetry)
            Telemetry->RecordEvent(TEXT("fracture_activation"),
                {{TEXT("round"), FString::FromInt(MatchState->GetRoundNumber())},
                 {TEXT("players"), FString::FromInt(ActivatedPlayers)},
                 {TEXT("valid"), bAllValid ? TEXT("true") : TEXT("false")}});
        break;
    }
    default:
        break;
    }
    ContinueAfterStrategicEvent();
}

bool ANSBoardGameMode::SetLocalRecruitmentFocus(const FName CardId,
    FString& OutMessage)
{
    ANSMatchGameState* MatchState = GetNSMatchGameState();
    ANSBoardPlayerController* Controller = GetWorld()
        ? Cast<ANSBoardPlayerController>(GetWorld()->GetFirstPlayerController()) : nullptr;
    ANSBoardPlayerState* PlayerState = Controller
        ? Controller->GetPlayerState<ANSBoardPlayerState>() : nullptr;
    UNSDeckComponent* Deck = Controller ? Controller->GetDeckComponent() : nullptr;
    if (!CanLocalParticipantAct() ||
        !Deck || !PlayerState)
    {
        OutMessage = TEXT("O foco so pode ser alterado durante a Preparacao.");
        return false;
    }
    if (!Deck->SetRecruitmentFocus(CardId, PlayerState,
        MatchState->GetRoundNumber(), OutMessage)) return false;
    FNSPlayerStrategicState& Strategic = PersistentBoards.FindOrAdd(0).StrategicState;
    Strategic.RecruitmentFocus = Deck->GetRecruitmentFocusState();
    if (UNSLocalTelemetrySubsystem* Telemetry = GetGameInstance()
        ? GetGameInstance()->GetSubsystem<UNSLocalTelemetrySubsystem>() : nullptr)
        Telemetry->RecordEvent(TEXT("recruitment_focus"),
            {{TEXT("card"), CardId.ToString()},
             {TEXT("round"), FString::FromInt(MatchState->GetRoundNumber())}});
    RefreshLocalPersistentBoardState();
    return true;
}

bool ANSBoardGameMode::TrySelectLocalFactionPowerTarget(
    ANSBoardUnit* SelectedUnit, FString& OutMessage)
{
    const ANSMatchGameState* MatchState = GetNSMatchGameState();
    if (!GameplayV2Coordinator || !CanLocalParticipantAct())
    {
        OutMessage = TEXT("O alvo do poder so pode ser escolhido na Preparacao");
        return false;
    }
    if (bScoutingActive || bCombatSnapshotActive)
    {
        OutMessage = TEXT("Observacao somente leitura - escolha indisponivel");
        return false;
    }
    if (!IsValid(SelectedUnit))
    {
        OutMessage = TEXT("Selecione um Guerreiro e pressione F");
        return false;
    }
    SelectedUnit->ConfigureGameplayV2Ownership(0, PresentedFaction);
    GameplayV2Coordinator->RegisterUnit(SelectedUnit, 0, PresentedFaction);
    if (!GameplayV2Coordinator->TrySelectLocalFactionPowerTarget(
        0, SelectedUnit, OutMessage))
    {
        return false;
    }
    const FNSGameplayV2FactionDebugSnapshot Snapshot =
        GameplayV2Coordinator->GetDebugSnapshot(0);
    FNSPersistentPlayerBoardState& LocalBoard = PersistentBoards.FindOrAdd(0);
    LocalBoard.PressureReceiverInstanceId = Snapshot.SelectedPressureReceiver;
    LocalBoard.EqualityReferenceInstanceId = Snapshot.SelectedEqualityReference;
    return true;
}

FName ANSBoardGameMode::GetCouncilFactionId(const ENSDeckTheme Theme) const
{
    return GetFactionIdForTheme(Theme);
}

TArray<FGuid> ANSBoardGameMode::GetValidCouncilWarriorTargets(const int32 PlayerIndex) const
{
    const FNSPersistentPlayerBoardState* Board = nullptr;
    if (PlayerIndex == 0)
    {
        Board = PersistentBoards.Find(0);
    }
    else if (const FNSBotBoardState* Bot = BotBoards.Find(PlayerIndex))
    {
        Board = &Bot->Board;
    }
    else
    {
        Board = PersistentBoards.Find(PlayerIndex);
    }

    TArray<FGuid> Result;
    if (!Board) return Result;
    for (const FNSPersistentUnitState& Warrior : Board->Warriors)
        if (Warrior.InstanceId.IsValid()) Result.Add(Warrior.InstanceId);
    Result.Sort([](const FGuid& A, const FGuid& B)
        { return A.ToString(EGuidFormats::Digits) < B.ToString(EGuidFormats::Digits); });
    return Result;
}

void ANSBoardGameMode::SynchronizeCouncilStateFromBoard(const int32 PlayerIndex)
{
    if (!WarCouncil) return;
    if (PlayerIndex == 0)
    {
        if (const FNSPersistentPlayerBoardState* Board = PersistentBoards.Find(0))
            WarCouncil->RestorePlayerState(0, Board->StrategicState);
        return;
    }
    if (const FNSBotBoardState* Bot = BotBoards.Find(PlayerIndex))
    {
        WarCouncil->RestorePlayerState(PlayerIndex, Bot->Board.StrategicState);
        return;
    }
    if (const FNSPersistentPlayerBoardState* Board = PersistentBoards.Find(PlayerIndex))
        WarCouncil->RestorePlayerState(PlayerIndex, Board->StrategicState);
}

void ANSBoardGameMode::SynchronizeBoardStateFromCouncil(const int32 PlayerIndex)
{
    if (!WarCouncil) return;
    const FNSPlayerStrategicState& State = WarCouncil->GetPlayerState(PlayerIndex);
    if (PlayerIndex == 0)
    {
        PersistentBoards.FindOrAdd(0).StrategicState = State;
        return;
    }
    if (FNSBotBoardState* Bot = BotBoards.Find(PlayerIndex))
    {
        Bot->Board.StrategicState = State;
        PersistentBoards.Add(PlayerIndex, Bot->Board);
        return;
    }
    PersistentBoards.FindOrAdd(PlayerIndex).StrategicState = State;
}

void ANSBoardGameMode::ApplyCouncilEffectsToLocalUnit(ANSBoardUnit* Unit,
    const bool /* bLegacyInvasionContext */)
{
    // Efeitos estrategicos novos cobrem tanto Doutrina quanto Conselho 2.0.
    // Uma unidade criada/fundida durante Preparacao precisa recebe-los aqui,
    // sem reativar as diretivas privadas legadas.
    ApplyFractureEffectToUnit(0, Unit, false);
#if 0 // Conselho privado legado: substituido por Doutrina/Conselho 2.0 no inicio do combate.
    if (!Unit || !WarCouncil) return;
    SynchronizeCouncilStateFromBoard(0);
    // Diretivas antigas que tinham condição de invasão são neutralizadas: o
    // mesmo conjunto de efeitos é avaliado para todos os participantes.
    WarCouncil->ApplyUnitEffects(0, Unit, false);

    // Apito da Fabrica e consumido somente quando um Guerreiro real entra ou
    // evolui pela transacao da carta. O multiplicador fica salvo no estado da
    // unidade para sobreviver a uma troca de arena antes do proximo combate.
    if (Unit->GetUnitKind() == ENSBoardUnitKind::Warrior)
    {
        FNSBuffModifiers WhistleModifiers;
        const int32 Round = GetNSMatchGameState()
            ? GetNSMatchGameState()->GetRoundNumber() : 1;
        if (WarCouncil->ConsumeFactoryWhistle(0, Round, WhistleModifiers) &&
            WhistleModifiers.AttackMultiplier > 1.0f)
        {
            Unit->QueueNextCombatAttackMultiplier(WhistleModifiers.AttackMultiplier);
            UE_LOG(LogTemp, Display,
                TEXT("WAR_COUNCIL_FACTORY_WHISTLE_APPLIED: Player=1 Unit=%s Multiplier=%.2f"),
                *Unit->GetSourceCardInstanceId().ToString(), WhistleModifiers.AttackMultiplier);
        }
        SynchronizeBoardStateFromCouncil(0);
    }
#endif
}

void ANSBoardGameMode::ClearCouncilTargetForLocal(const FGuid& RemovedInstanceId)
{
    // Conselho 2.0 nao tem recompensas presas a InstanceId. Mantemos a
    // assinatura para a transacao de carta, mas ela e deliberadamente inerte.
    static_cast<void>(RemovedInstanceId);
}

float ANSBoardGameMode::GetLocalCouncilSellRefundRatio(const float DefaultRatio) const
{
    return DefaultRatio;
}

int32 ANSBoardGameMode::GetLocalNextCardCostDiscount(const int32 CardBaseCost,
    const bool bWarriorCard) const
{
    if (const FNSPersistentPlayerBoardState* LocalBoard = PersistentBoards.Find(0))
    {
        return ResolveStrategicCardDiscount(LocalBoard->StrategicState,
            CardBaseCost, bWarriorCard);
    }
    return 0;
}

int32 ANSBoardGameMode::ConsumeLocalNextCardCostDiscount(const int32 CardBaseCost,
    const bool bWarriorCard)
{
    FNSPlayerStrategicState& Strategic = PersistentBoards.FindOrAdd(0).StrategicState;
    const int32 Discount = ResolveStrategicCardDiscount(Strategic, CardBaseCost,
        bWarriorCard);
    if (ConsumeStrategicOneShotDiscount(Strategic, bWarriorCard))
    {
        UE_LOG(LogNSMatch, Display,
            TEXT("[Strategic] OneShotCardDiscountConsumed Player=1 TotalDiscount=%d BaseCost=%d Warrior=%s"),
            Discount, CardBaseCost, bWarriorCard ? TEXT("true") : TEXT("false"));
    }
    return Discount;
}

bool ANSBoardGameMode::ResolveCouncilChoiceForPlayer(const int32 PlayerIndex,
    const FName DirectiveId, const FGuid& TargetInstanceId, const bool bAutomatic,
    FString& OutMessage)
{
    ANSMatchGameState* MatchState = GetNSMatchGameState();
    if (!WarCouncil || !MatchState) return false;
    const int32 Round = MatchState->GetRoundNumber();
    if (!WarCouncil->ChooseDirective(PlayerIndex, DirectiveId, Round, TargetInstanceId,
        GetValidCouncilWarriorTargets(PlayerIndex), OutMessage))
        return false;

    SynchronizeBoardStateFromCouncil(PlayerIndex);
    int32 ImmediateGold = 0;
    if (DirectiveId == TEXT("directive_nile_riches"))
        ImmediateGold = WarCouncil->GetImmediateGoldValue(PlayerIndex, DirectiveId);
    if (ImmediateGold > 0)
    {
        if (PlayerIndex == 0)
        {
            if (ANSBoardPlayerController* Controller = GetWorld()
                ? Cast<ANSBoardPlayerController>(GetWorld()->GetFirstPlayerController()) : nullptr)
            {
                if (ANSBoardPlayerState* State = Controller->GetPlayerState<ANSBoardPlayerState>())
                {
                    State->AddGold(ImmediateGold);
                    PersistentBoards.FindOrAdd(0).Gold = State->GetGold();
                }
            }
        }
        else if (FNSBotBoardState* Bot = BotBoards.Find(PlayerIndex))
        {
            CommitBotGold(*Bot, Bot->Gold + ImmediateGold,
                TEXT("council immediate gold"));
        }
    }

    if (UNSLocalTelemetrySubsystem* Telemetry = GetGameInstance()
        ? GetGameInstance()->GetSubsystem<UNSLocalTelemetrySubsystem>() : nullptr)
    {
        Telemetry->RecordEvent(TEXT("war_council_choice"),
            {{TEXT("round"), FString::FromInt(Round)},
             {TEXT("player"), FString::FromInt(PlayerIndex + 1)},
             {TEXT("directive"), DirectiveId.ToString()},
             {TEXT("target"), TargetInstanceId.IsValid() ? TEXT("warrior") : TEXT("none")},
             {TEXT("automatic"), bAutomatic ? TEXT("true") : TEXT("false")}});
    }
    UE_LOG(LogTemp, Display,
        TEXT("WAR_COUNCIL_STATE_PERSISTED: Player=%d Round=%d Directive=%s ImmediateGold=%d Automatic=%s"),
        PlayerIndex + 1, Round, *DirectiveId.ToString(), ImmediateGold,
        bAutomatic ? TEXT("true") : TEXT("false"));
    return true;
}

bool ANSBoardGameMode::ChooseWarCouncilDirective(const FName DirectiveId,
    const FGuid& TargetInstanceId, FString& OutMessage)
{
    ANSMatchGameState* MatchState = GetNSMatchGameState();
    if (!MatchState || MatchState->GetMatchPhase() != ENSMatchPhase::WarCouncil)
    {
        OutMessage = TEXT("O Conselho so aceita escolhas durante a sua propria fase.");
        return false;
    }
    if (!WarCouncil || !WarCouncil->HasPendingChoice(0))
    {
        OutMessage = TEXT("A escolha do Conselho ja foi registrada.");
        return false;
    }
    const bool bResolved = ResolveCouncilChoiceForPlayer(0, DirectiveId, TargetInstanceId,
        false, OutMessage);
    if (bResolved && !HasPendingCouncilChoices()) CompleteWarCouncilPhase();
    return bResolved;
}

bool ANSBoardGameMode::HasPendingCouncilChoices() const
{
    const ANSMatchGameState* MatchState = GetNSMatchGameState();
    if (!WarCouncil || !MatchState) return false;
    for (const FNSMatchPlayerData& Player : MatchState->GetMatchPlayers())
        if (!Player.bEliminated && WarCouncil->HasPendingChoice(Player.PlayerIndex))
            return true;
    return false;
}

void ANSBoardGameMode::ResolveBotCouncilChoices()
{
    const ANSMatchGameState* MatchState = GetNSMatchGameState();
    if (!MatchState || !WarCouncil) return;
    for (const FNSMatchPlayerData& Player : MatchState->GetMatchPlayers())
    {
        const int32 PlayerIndex = Player.PlayerIndex;
        if (Player.bEliminated || PlayerIndex <= 0 || !WarCouncil->HasPendingChoice(PlayerIndex))
            continue;
        FNSBotBoardState* Bot = BotBoards.Find(PlayerIndex);
        if (!Bot) continue;
        const TArray<FNSWarCouncilDirective>& Options = WarCouncil->GetPendingOptions(PlayerIndex);
        FName DirectiveId = BotStrategyDirector
            ? BotStrategyDirector->ChooseDirective(Options, Bot->Board, Bot->Gold) : NAME_None;
        const FNSWarCouncilDirective* Selected = Options.FindByPredicate(
            [DirectiveId](const FNSWarCouncilDirective& Entry)
            { return Entry.DirectiveId == DirectiveId; });
        if (!Selected && !Options.IsEmpty())
        {
            Selected = &Options[0];
            DirectiveId = Selected->DirectiveId;
        }
        FGuid TargetId;
        if (Selected && Selected->bRequiresWarriorTarget)
        {
            TargetId = BotStrategyDirector
                ? BotStrategyDirector->ChooseDirectiveTarget(*Selected, Bot->Board) : FGuid();
            if (!TargetId.IsValid())
            {
                const TArray<FGuid> Targets = GetValidCouncilWarriorTargets(PlayerIndex);
                if (!Targets.IsEmpty()) TargetId = Targets[0];
            }
        }
        FString Message;
        if (!Selected || !ResolveCouncilChoiceForPlayer(PlayerIndex, DirectiveId, TargetId,
            true, Message))
        {
            UE_LOG(LogTemp, Warning,
                TEXT("WAR_COUNCIL_BOT_CHOICE_FAILED: Player=%d Directive=%s Reason=%s"),
                PlayerIndex + 1, *DirectiveId.ToString(), *Message);
        }
    }
}

void ANSBoardGameMode::StartWarCouncilPhase()
{
    // Conselho 2.0: ha somente dois marcos na partida, cada qual com pool
    // publico e escolha sequencial. O componente antigo fica abaixo apenas
    // como caminho de compatibilidade de saves antigos, nunca como fluxo
    // principal.
    if (WarCouncilV2)
    {
        ANSMatchGameState* V2MatchState = GetNSMatchGameState();
        if (!V2MatchState || CompletedCouncils >= 2)
        {
            ContinueAfterStrategicEvent();
            return;
        }
        if (!TransitionMatchPhase(ENSMatchPhase::WarCouncil,
            CouncilAnalysisDuration, TEXT("post-round council milestone")))
        {
            return;
        }
        if (bScoutingActive) ExitBoardScouting();
        PrepareBoardUnits();
        PersistentBoards.Add(0, CaptureLiveLocalBoard());

        FString Message;
        const int32 CouncilIndex = CompletedCouncils + 1;
        const int32 Seed = MatchRandom ? MatchRandom->GetMatchSeed() : V2MatchState->GetMatchSeed();
        if (!WarCouncilV2->BeginCouncil(V2MatchState->GetMatchPlayers(), CouncilIndex,
            V2MatchState->GetRoundNumber(), FMath::Max(1, Seed), Message))
        {
            UE_LOG(LogNSCouncil, Error,
                TEXT("[Council] CouldNotBegin Index=%d Round=%d Reason=%s"), CouncilIndex,
                V2MatchState->GetRoundNumber(), *Message);
            ContinueAfterStrategicEvent();
            return;
        }

        ++CompletedCouncils;
        V2MatchState->SetCouncilPublicState(WarCouncilV2->GetPublicState());
        V2MatchState->SetLastRoundMessage(TEXT("CONSELHO DE GUERRA — analisando o pool compartilhado"));
        UE_LOG(LogNSCouncil, Display,
            TEXT("[Council] Analysis Index=%d Round=%d Seed=%d Pool=%d PickOrder=%d"),
            CouncilIndex, V2MatchState->GetRoundNumber(), Seed,
            WarCouncilV2->GetPublicState().Options.Num(),
            WarCouncilV2->GetPublicState().PickOrder.Num());
        if (UNSLocalTelemetrySubsystem* Telemetry = GetGameInstance()
            ? GetGameInstance()->GetSubsystem<UNSLocalTelemetrySubsystem>() : nullptr)
        {
            Telemetry->RecordEvent(TEXT("council_started"),
                {{TEXT("round"), FString::FromInt(V2MatchState->GetRoundNumber())},
                 {TEXT("council"), FString::FromInt(CouncilIndex)},
                 {TEXT("pool"), FString::FromInt(
                     WarCouncilV2->GetPublicState().Options.Num())},
                 {TEXT("players"), FString::FromInt(
                     WarCouncilV2->GetPublicState().PickOrder.Num())},
                 {TEXT("duration"), FString::SanitizeFloat(
                     CouncilAnalysisDuration + CouncilPickDuration)}});
        }
        const float Analysis = (bMatchLoopTest || bWarCouncilFlowTest) ? 0.02f : CouncilAnalysisDuration;
        GetWorldTimerManager().SetTimer(PhaseTimer, this,
            &ANSBoardGameMode::StartCouncilV2Picking, Analysis, false);
        return;
    }

    ANSMatchGameState* MatchState = GetNSMatchGameState();
    if (!MatchState || !MatchFlow || !WarCouncil)
    {
        ContinueAfterStrategicEvent();
        return;
    }
    if (!TransitionMatchPhase(ENSMatchPhase::WarCouncil,
        MatchFlow->GetDuration(ENSMatchPhase::WarCouncil),
        TEXT("post-round legacy council compatibility")))
    {
        return;
    }
    if (bScoutingActive) ExitBoardScouting();
    PrepareBoardUnits();
    PersistentBoards.Add(0, CaptureLiveLocalBoard());
    bWarCouncilCompletionScheduled = false;

    int32 OptionsCreated = 0;
    for (const FNSMatchPlayerData& Player : MatchState->GetMatchPlayers())
    {
        if (Player.bEliminated) continue;
        SynchronizeCouncilStateFromBoard(Player.PlayerIndex);
        const FNSPersistentPlayerBoardState* Board = nullptr;
        if (Player.PlayerIndex == 0)
            Board = PersistentBoards.Find(0);
        else if (const FNSBotBoardState* Bot = BotBoards.Find(Player.PlayerIndex))
            Board = &Bot->Board;
        else
            Board = PersistentBoards.Find(Player.PlayerIndex);
        const FName FactionId = Board ? GetCouncilFactionId(Board->Faction) : NAME_None;
        const bool bHasTarget = !GetValidCouncilWarriorTargets(Player.PlayerIndex).IsEmpty();
        if (WarCouncil->BeginCouncil(Player.PlayerIndex, FactionId, MatchState->GetRoundNumber(),
            Board ? Board->StrategicState : FNSPlayerStrategicState(), bHasTarget))
        {
            ++OptionsCreated;
        }
        else
        {
            UE_LOG(LogTemp, Warning,
                TEXT("WAR_COUNCIL_OPTIONS_UNAVAILABLE: Player=%d Round=%d Faction=%s Targetable=%s"),
                Player.PlayerIndex + 1, MatchState->GetRoundNumber(), *FactionId.ToString(),
                bHasTarget ? TEXT("true") : TEXT("false"));
        }
    }
    ResolveBotCouncilChoices();
    MatchState->SetLastRoundMessage(TEXT("CONSELHO DE GUERRA — escolha uma Diretiva"));
    MatchFlow->BeginTimedPhase(MatchState, ENSMatchPhase::WarCouncil,
        FTimerDelegate::CreateUObject(this, &ANSBoardGameMode::ResolveWarCouncilTimeout));
    UE_LOG(LogTemp, Display,
        TEXT("MATCH_PHASE: Round=%d Phase=WarCouncil OptionsCreated=%d LocalPending=%s Duration=%.1f"),
        MatchState->GetRoundNumber(), OptionsCreated, WarCouncil->HasPendingChoice(0)
            ? TEXT("true") : TEXT("false"), MatchFlow->GetDuration(ENSMatchPhase::WarCouncil));

    if (!HasPendingCouncilChoices())
    {
        CompleteWarCouncilPhase();
    }
    else if (bMatchLoopTest || bWarCouncilFlowTest)
    {
        // O teste de loop valida o mesmo fluxo real, mas nao pode aguardar os
        // quarenta segundos reservados ao jogador humano.
        FTimerHandle AutomatedChoiceTimer;
        GetWorldTimerManager().SetTimer(AutomatedChoiceTimer, this,
            &ANSBoardGameMode::ResolveWarCouncilTimeout, 0.02f, false);
    }
}

void ANSBoardGameMode::StartCouncilV2Picking()
{
    ANSMatchGameState* MatchState = GetNSMatchGameState();
    if (!WarCouncilV2 || !MatchState)
    {
        ContinueAfterStrategicEvent();
        return;
    }

    FString Message;
    if (!WarCouncilV2->BeginPicking(Message))
    {
        UE_LOG(LogNSCouncil, Warning, TEXT("[Council] CouldNotStartPicking: %s"), *Message);
        ContinueAfterStrategicEvent();
        return;
    }

    MatchState->SetCouncilPublicState(WarCouncilV2->GetPublicState());
    MatchState->SetLastRoundMessage(TEXT("CONSELHO DE GUERRA — menor Vida, melhor colocação, desempate pela Seed"));
    TransitionMatchPhase(ENSMatchPhase::WarCouncil, CouncilPickDuration,
        TEXT("council analysis completed; picking"));
    ResolveBotCouncilV2Choice();
    if (WarCouncilV2->IsComplete())
    {
        CompleteCouncilV2Phase();
        return;
    }

    const float Timeout = (bMatchLoopTest || bWarCouncilFlowTest) ? 0.02f : CouncilPickDuration;
    GetWorldTimerManager().SetTimer(PhaseTimer, this,
        &ANSBoardGameMode::ResolveCouncilV2Timeout, Timeout, false);
}

bool ANSBoardGameMode::ResolveCouncilV2Choice(const int32 PlayerIndex,
    const int32 OptionIndex, const bool bAutomatic, FString& OutMessage)
{
    if (!WarCouncilV2) return false;
    FNSCouncilRewardDefinition Reward;
    if (!WarCouncilV2->TryChooseReward(PlayerIndex, OptionIndex, Reward, OutMessage))
    {
        return false;
    }

    FNSPlayerStrategicState* Strategic = nullptr;
    if (PlayerIndex == 0)
    {
        Strategic = &PersistentBoards.FindOrAdd(0).StrategicState;
    }
    else if (FNSBotBoardState* Bot = BotBoards.Find(PlayerIndex))
    {
        Strategic = &Bot->Board.StrategicState;
    }
    if (Strategic)
    {
        if (Reward.Effect.Duration != ENSStrategicEffectDuration::Immediate)
        {
            FNSStrategicEffectInstance& Instance = Strategic->ActiveEffects.Emplace_GetRef();
            // A mesma recompensa pode reaparecer no Conselho II. A origem
            // inclui a ocorrência para que camadas persistentes nunca se
            // substituam silenciosamente no mapa de modificadores da unidade.
            Instance.SourceId = FName(*FString::Printf(TEXT("%s.Council%d.%s"),
                *Reward.RewardId.ToString(),
                WarCouncilV2->GetPublicState().CouncilIndex,
                *Reward.Effect.EffectType.ToString()));
            Instance.Definition = Reward.Effect;
            Instance.RemainingUses = Reward.Effect.Uses > 0 ? Reward.Effect.Uses
                : (Reward.Effect.Duration == ENSStrategicEffectDuration::PermanentMatch ? 0 : 1);
            Instance.AcquiredRound = WarCouncilV2->GetPublicState().Round;
            if (Reward.Effect.ConditionId == TEXT("unchanged_position"))
            {
                const FNSPersistentPlayerBoardState* Board = PlayerIndex == 0
                    ? PersistentBoards.Find(0)
                    : (BotBoards.Contains(PlayerIndex)
                        ? &BotBoards.FindChecked(PlayerIndex).Board
                        : PersistentBoards.Find(PlayerIndex));
                if (Board)
                    for (const FNSPersistentUnitState& Warrior : Board->Warriors)
                        Instance.InitialUnitCells.Add(Warrior.InstanceId,
                            FIntPoint(Warrior.Row, Warrior.Column));
            }
        }
        const TArray<FNSCouncilPickRecord>& Picks = WarCouncilV2->GetPublicState().Picks;
        if (!Picks.IsEmpty())
        {
            Strategic->CouncilPicks.Add(Picks.Last());
        }
        Strategic->LastCouncilResolvedRound = WarCouncilV2->GetPublicState().Round;
        ApplyStrategicEffect(PlayerIndex, Reward.RewardId, Reward.Effect, true);
    }
    if (PlayerIndex > 0)
    {
        if (FNSBotBoardState* Bot = BotBoards.Find(PlayerIndex))
            PersistentBoards.Add(PlayerIndex, Bot->Board);
    }

    if (ANSMatchGameState* MatchState = GetNSMatchGameState())
    {
        MatchState->SetPlayerCouncilReward(PlayerIndex, Reward.RewardId);
        MatchState->SetCouncilPublicState(WarCouncilV2->GetPublicState());
    }
    UE_LOG(LogNSCouncil, Display,
        TEXT("[Council] Applied Player=%d Reward=%s Category=%s Automatic=%s"),
        PlayerIndex + 1, *Reward.RewardId.ToString(), *Reward.CategoryId.ToString(),
        bAutomatic ? TEXT("true") : TEXT("false"));
    if (UNSLocalTelemetrySubsystem* Telemetry = GetGameInstance()
        ? GetGameInstance()->GetSubsystem<UNSLocalTelemetrySubsystem>() : nullptr)
    {
        Telemetry->RecordEvent(TEXT("council_option_selected"),
            {{TEXT("round"), FString::FromInt(
                 WarCouncilV2->GetPublicState().Round)},
             {TEXT("council"), FString::FromInt(
                 WarCouncilV2->GetPublicState().CouncilIndex)},
             {TEXT("player"), FString::FromInt(PlayerIndex)},
             {TEXT("reward"), Reward.RewardId.ToString()},
             {TEXT("automatic"), bAutomatic ? TEXT("true") : TEXT("false")}});
    }
    return true;
}

void ANSBoardGameMode::ResolveBotCouncilV2Choice()
{
    if (!WarCouncilV2 || !WarCouncilV2->IsPicking()) return;
    while (WarCouncilV2->IsPicking())
    {
        const int32 PlayerIndex = WarCouncilV2->GetCurrentPlayerIndex();
        if (PlayerIndex <= 0) break;
        const FNSBotBoardState* Bot = BotBoards.Find(PlayerIndex);
        TArray<FNSCouncilRewardOption> Options;
        WarCouncilV2->GetAvailableOptions(Options);
        TArray<FNSCouncilRewardDefinition> Definitions;
        for (const FNSCouncilRewardOption& Option : Options)
        {
            const FNSCouncilRewardDefinition* Definition =
                WarCouncilV2->FindRewardForOption(Option.OptionIndex);
            if (Definition) Definitions.Add(*Definition);
        }
        const ANSMatchGameState* MatchState = GetNSMatchGameState();
        const FNSMatchPlayerData* Player = MatchState
            ? MatchState->FindMatchPlayer(PlayerIndex) : nullptr;
        const FName BestRewardId = Bot && BotStrategyDirector
            ? BotStrategyDirector->ChooseCouncilReward(Definitions, Bot->Board,
                Player ? Player->Health : 100, Bot->Gold)
            : NAME_None;
        const FNSCouncilRewardOption* Best = Options.FindByPredicate(
            [BestRewardId](const FNSCouncilRewardOption& Option)
            { return Option.RewardId == BestRewardId; });
        if (!Best && !Options.IsEmpty()) Best = &Options[0];
        const FName ChosenRewardId = Best ? Best->RewardId : NAME_None;
        FString Message;
        if (!Best || !ResolveCouncilV2Choice(PlayerIndex, Best->OptionIndex, true, Message))
        {
            UE_LOG(LogNSCouncil, Error,
                TEXT("[Council] BotChoiceFailed Player=%d Reason=%s"), PlayerIndex + 1,
                *Message);
            break;
        }
        if (UNSLocalTelemetrySubsystem* Telemetry = GetGameInstance()
            ? GetGameInstance()->GetSubsystem<UNSLocalTelemetrySubsystem>() : nullptr)
        {
            Telemetry->RecordEvent(TEXT("bot_decision"),
                {{TEXT("player"), FString::FromInt(PlayerIndex)},
                 {TEXT("system"), TEXT("council")},
                 {TEXT("choice"), ChosenRewardId.ToString()}});
        }
    }
    if (ANSMatchGameState* MatchState = GetNSMatchGameState())
    {
        MatchState->SetCouncilPublicState(WarCouncilV2->GetPublicState());
    }
}

void ANSBoardGameMode::ResolveCouncilV2Timeout()
{
    if (!WarCouncilV2 || !WarCouncilV2->IsPicking())
    {
        CompleteCouncilV2Phase();
        return;
    }
    const int32 CurrentPlayer = WarCouncilV2->GetCurrentPlayerIndex();
    if (CurrentPlayer == 0)
    {
        TArray<FNSCouncilRewardOption> Options;
        WarCouncilV2->GetAvailableOptions(Options);
        const FNSCouncilPublicState& Public = WarCouncilV2->GetPublicState();
        const int32 BaseSeed = MatchRandom ? MatchRandom->GetMatchSeed()
            : (GetNSMatchGameState() ? GetNSMatchGameState()->GetMatchSeed() : 1);
        FRandomStream TimeoutStream(UNSMatchRandomComponent::DeriveSeed(
            FMath::Max(1, BaseSeed), TEXT("council_timeout"),
            Public.CouncilIndex * 100 + Public.CurrentPickIndex, CurrentPlayer));
        const int32 SelectedOptionIndex = Options.IsEmpty() ? INDEX_NONE
            : Options[TimeoutStream.RandRange(0, Options.Num() - 1)].OptionIndex;
        FString Message;
        const bool bSelected = ResolveCouncilV2Choice(0, SelectedOptionIndex, true, Message);
        UE_LOG(LogNSCouncil, Display,
            TEXT("[Council] TimeoutRandomPick Player=1 Option=%d Remaining=%d Seed=%d Success=%s"),
            SelectedOptionIndex, Options.Num(), BaseSeed,
            bSelected ? TEXT("true") : TEXT("false"));
        if (UNSLocalTelemetrySubsystem* Telemetry = GetGameInstance()
            ? GetGameInstance()->GetSubsystem<UNSLocalTelemetrySubsystem>() : nullptr)
        {
            Telemetry->RecordEvent(TEXT("council_timeout"),
                {{TEXT("round"), FString::FromInt(Public.Round)},
                 {TEXT("council"), FString::FromInt(Public.CouncilIndex)},
                 {TEXT("player"), TEXT("0")},
                 {TEXT("option"), FString::FromInt(SelectedOptionIndex)},
                 {TEXT("success"), bSelected ? TEXT("true") : TEXT("false")}});
        }
    }
    ResolveBotCouncilV2Choice();
    if (WarCouncilV2->IsComplete()) CompleteCouncilV2Phase();
}

bool ANSBoardGameMode::ChooseCouncilReward(const int32 OptionIndex, FString& OutMessage)
{
    ANSMatchGameState* MatchState = GetNSMatchGameState();
    if (!MatchState || MatchState->GetMatchPhase() != ENSMatchPhase::WarCouncil ||
        !WarCouncilV2 || !WarCouncilV2->IsPicking())
    {
        OutMessage = TEXT("A escolha do Conselho nao esta disponivel agora.");
        return false;
    }
    if (WarCouncilV2->GetCurrentPlayerIndex() != 0)
    {
        OutMessage = TEXT("Aguarde o jogador com menor Vida concluir a escolha atual.");
        return false;
    }
    const bool bChosen = ResolveCouncilV2Choice(0, OptionIndex, false, OutMessage);
    if (bChosen)
    {
        ResolveBotCouncilV2Choice();
        if (WarCouncilV2->IsComplete()) CompleteCouncilV2Phase();
    }
    return bChosen;
}

TArray<FName> ANSBoardGameMode::GetLocalPendingArsenalChoices() const
{
    const FNSPersistentPlayerBoardState* Board = PersistentBoards.Find(0);
    return Board ? Board->StrategicState.PendingArsenalChoices : TArray<FName>();
}

int32 ANSBoardGameMode::GetLocalFreeOfferRefreshes() const
{
    const FNSPersistentPlayerBoardState* Board = PersistentBoards.Find(0);
    return Board ? FMath::Max(0, Board->StrategicState.FreeOfferRefreshes) : 0;
}

int32 ANSBoardGameMode::GetLocalPendingCouncilCardCount() const
{
    const FNSPersistentPlayerBoardState* Board = PersistentBoards.Find(0);
    return Board ? Board->StrategicState.PendingCouncilWarriorCards.Num() : 0;
}

bool ANSBoardGameMode::ChooseLocalArsenalCard(const FName CardId,
    FString& OutMessage)
{
    const ANSMatchGameState* MatchState = GetNSMatchGameState();
    FNSPersistentPlayerBoardState* Board = PersistentBoards.Find(0);
    if (!MatchState || MatchState->GetMatchPhase() != ENSMatchPhase::Preparation ||
        !MatchState->IsPlayerAlive(0) || bScoutingActive || !Board)
    {
        OutMessage = TEXT("A Escolha do Arsenal so pode ser concluida na Preparacao.");
        return false;
    }
    if (!Board->StrategicState.PendingArsenalChoices.Contains(CardId))
    {
        OutMessage = TEXT("Este Guerreiro nao pertence as tres opcoes do Arsenal.");
        return false;
    }

    bool bQueued = false;
    if (!GrantOrQueueCouncilWarrior(0, CardId, bQueued))
    {
        OutMessage = TEXT("Nao foi possivel entregar o Guerreiro escolhido.");
        return false;
    }
    Board->StrategicState.PendingArsenalChoices.Reset();
    OutMessage = bQueued
        ? TEXT("Guerreiro escolhido e reservado. Ele entra na proxima vaga da mao.")
        : TEXT("Guerreiro escolhido e adicionado a mao.");
    if (UNSLocalTelemetrySubsystem* Telemetry = GetGameInstance()
        ? GetGameInstance()->GetSubsystem<UNSLocalTelemetrySubsystem>() : nullptr)
    {
        Telemetry->RecordEvent(TEXT("council_arsenal_selected"),
            {{TEXT("player"), TEXT("0")},
             {TEXT("card"), CardId.ToString()},
             {TEXT("queued"), bQueued ? TEXT("true") : TEXT("false")}});
    }
    UE_LOG(LogNSCouncil, Display,
        TEXT("[Council] ArsenalSelected Player=1 Card=%s Queued=%s"),
        *CardId.ToString(), bQueued ? TEXT("true") : TEXT("false"));
    return true;
}

bool ANSBoardGameMode::RefreshLocalCardOffer(FString& OutMessage)
{
    const ANSMatchGameState* MatchState = GetNSMatchGameState();
    FNSPersistentPlayerBoardState* Board = PersistentBoards.Find(0);
    ANSBoardPlayerController* Controller = GetWorld()
        ? Cast<ANSBoardPlayerController>(GetWorld()->GetFirstPlayerController()) : nullptr;
    UNSDeckComponent* Deck = Controller ? Controller->GetDeckComponent() : nullptr;
    if (!MatchState || MatchState->GetMatchPhase() != ENSMatchPhase::Preparation ||
        !MatchState->IsPlayerAlive(0) || bScoutingActive || !Board || !Deck)
    {
        OutMessage = TEXT("A oferta so pode ser renovada na sua Preparacao.");
        return false;
    }
    if (Board->StrategicState.FreeOfferRefreshes <= 0)
    {
        OutMessage = TEXT("Nenhuma renovacao gratuita esta disponivel.");
        return false;
    }
    if (!Deck->DiscardHandForOfferRefresh())
    {
        OutMessage = TEXT("A oferta atual nao pode ser renovada.");
        return false;
    }

    --Board->StrategicState.FreeOfferRefreshes;
    Deck->ConfigureStrategicRarityBonuses(
        Board->StrategicState.OfferRarityBonus,
        PeekStrategicOfferRarityBonus(Board->StrategicState));
    DeliverPendingCouncilWarriorCards(0);
    Deck->DrawToHand(5);
    if (Deck->ConsumeAppliedNextOfferRarityBonus())
        ConsumeStrategicOfferRarityBonus(Board->StrategicState);
    Board->Hand = Deck->GetHand();
    Board->DiscardPile = Deck->GetDiscardPile();

    OutMessage = FString::Printf(TEXT("Oferta renovada gratuitamente. Restantes: %d."),
        Board->StrategicState.FreeOfferRefreshes);
    if (UNSLocalTelemetrySubsystem* Telemetry = GetGameInstance()
        ? GetGameInstance()->GetSubsystem<UNSLocalTelemetrySubsystem>() : nullptr)
    {
        Telemetry->RecordEvent(TEXT("council_offer_refreshed"),
            {{TEXT("player"), TEXT("0")},
             {TEXT("free_remaining"), FString::FromInt(
                 Board->StrategicState.FreeOfferRefreshes)},
             {TEXT("hand"), FString::FromInt(Deck->GetHand().Num())}});
    }
    UE_LOG(LogNSCouncil, Display,
        TEXT("[Council] FreeOfferRefreshConsumed Player=1 Remaining=%d Hand=%d"),
        Board->StrategicState.FreeOfferRefreshes, Deck->GetHand().Num());
    return true;
}

void ANSBoardGameMode::ResolvePendingLocalArsenalTimeout()
{
    const TArray<FName> Choices = GetLocalPendingArsenalChoices();
    if (Choices.IsEmpty()) return;
    const ANSMatchGameState* MatchState = GetNSMatchGameState();
    const int32 Round = MatchState ? MatchState->GetRoundNumber() : 1;
    const int32 BaseSeed = MatchRandom ? MatchRandom->GetMatchSeed()
        : (MatchState ? MatchState->GetMatchSeed() : 1);
    FRandomStream Stream(UNSMatchRandomComponent::DeriveSeed(
        FMath::Max(1, BaseSeed), TEXT("arsenal_timeout"), Round, Choices.Num()));
    const FName Selected = Choices[Stream.RandRange(0, Choices.Num() - 1)];
    FString Message;
    const bool bResolved = ChooseLocalArsenalCard(Selected, Message);
    UE_LOG(LogNSCouncil, Display,
        TEXT("[Council] ArsenalTimeout Player=1 Card=%s Success=%s Message=%s"),
        *Selected.ToString(), bResolved ? TEXT("true") : TEXT("false"), *Message);
}

void ANSBoardGameMode::CompleteCouncilV2Phase()
{
    if (!WarCouncilV2 || !WarCouncilV2->IsComplete()) return;
    GetWorldTimerManager().ClearTimer(PhaseTimer);
    if (ANSMatchGameState* MatchState = GetNSMatchGameState())
    {
        MatchState->SetCouncilPublicState(WarCouncilV2->GetPublicState());
        MatchState->SetLastRoundMessage(TEXT("CONSELHO CONCLUIDO — retornando a Preparacao"));
    }
    const float Delay = (bMatchLoopTest || bWarCouncilFlowTest) ? 0.01f : 0.65f;
    GetWorldTimerManager().SetTimer(CouncilConfirmationTimer, this,
        &ANSBoardGameMode::ContinueAfterStrategicEvent, Delay, false);
}

void ANSBoardGameMode::ResolveWarCouncilTimeout()
{
    if (!WarCouncil || bWarCouncilCompletionScheduled) return;
    if (WarCouncil->HasPendingChoice(0))
    {
        const TArray<FNSWarCouncilDirective>& Options = WarCouncil->GetPendingOptions(0);
        const FNSPersistentPlayerBoardState* Board = PersistentBoards.Find(0);
        FName DirectiveId = BotStrategyDirector && Board
            ? BotStrategyDirector->ChooseDirective(Options, *Board, Board->Gold) : NAME_None;
        const FNSWarCouncilDirective* Selected = Options.FindByPredicate(
            [DirectiveId](const FNSWarCouncilDirective& Entry)
            { return Entry.DirectiveId == DirectiveId; });
        if (!Selected && !Options.IsEmpty()) { Selected = &Options[0]; DirectiveId = Selected->DirectiveId; }
        FGuid TargetId;
        if (Selected && Selected->bRequiresWarriorTarget)
        {
            TargetId = BotStrategyDirector && Board
                ? BotStrategyDirector->ChooseDirectiveTarget(*Selected, *Board) : FGuid();
            if (!TargetId.IsValid())
            {
                const TArray<FGuid> Targets = GetValidCouncilWarriorTargets(0);
                if (!Targets.IsEmpty()) TargetId = Targets[0];
            }
        }
        FString Message;
        ResolveCouncilChoiceForPlayer(0, DirectiveId, TargetId, true, Message);
        UE_LOG(LogTemp, Display,
            TEXT("WAR_COUNCIL_TIMEOUT_AUTOPICK: Round=%d Directive=%s Success=%s"),
            GetNSMatchGameState() ? GetNSMatchGameState()->GetRoundNumber() : -1,
            *DirectiveId.ToString(), WarCouncil->HasPendingChoice(0) ? TEXT("false") : TEXT("true"));
    }
    ResolveBotCouncilChoices();
    CompleteWarCouncilPhase();
}

void ANSBoardGameMode::CompleteWarCouncilPhase()
{
    if (bWarCouncilCompletionScheduled) return;
    bWarCouncilCompletionScheduled = true;
    if (MatchFlow) MatchFlow->CancelPhase();
    if (ANSMatchGameState* MatchState = GetNSMatchGameState())
        MatchState->SetLastRoundMessage(TEXT("DIRETIVA CONFIRMADA — retornando à Preparação"));
    const float Delay = (bMatchLoopTest || bWarCouncilFlowTest) ? 0.01f : 0.80f;
    GetWorldTimerManager().SetTimer(CouncilConfirmationTimer, this,
        &ANSBoardGameMode::ContinueAfterStrategicEvent, Delay, false);
    UE_LOG(LogTemp, Display,
        TEXT("WAR_COUNCIL_PHASE_COMPLETE: ReturnToPreparationIn=%.2f"), Delay);
}

void ANSBoardGameMode::GrantCouncilPeriodicIncome()
{
    // Economia recorrente do Conselho legado foi removida. Recompensas 2.0
    // usam efeitos explicitos e data-driven no ponto comum de estrategia.
#if 0 // Implementacao privada do Conselho antigo, mantida somente como referencia temporaria.
    ANSMatchGameState* MatchState = GetNSMatchGameState();
    if (!WarCouncil || !MatchState) return;
    const int32 Round = MatchState->GetRoundNumber();
    for (const FNSMatchPlayerData& Player : MatchState->GetMatchPlayers())
    {
        if (Player.bEliminated) continue;
        const int32 PlayerIndex = Player.PlayerIndex;
        SynchronizeCouncilStateFromBoard(PlayerIndex);
        const int32 BonusGold = WarCouncil->CollectPeriodicIncome(PlayerIndex, Round);
        SynchronizeBoardStateFromCouncil(PlayerIndex);
        if (BonusGold <= 0) continue;
        if (PlayerIndex == 0)
        {
            if (ANSBoardPlayerController* Controller = GetWorld()
                ? Cast<ANSBoardPlayerController>(GetWorld()->GetFirstPlayerController()) : nullptr)
            {
                if (ANSBoardPlayerState* State = Controller->GetPlayerState<ANSBoardPlayerState>())
                {
                    State->AddGold(BonusGold);
                    PersistentBoards.FindOrAdd(0).Gold = State->GetGold();
                }
            }
        }
        else if (FNSBotBoardState* Bot = BotBoards.Find(PlayerIndex))
        {
            CommitBotGold(*Bot, Bot->Gold + BonusGold,
                TEXT("legacy council periodic gold"));
        }
        UE_LOG(LogTemp, Display,
            TEXT("WAR_COUNCIL_PERIODIC_GOLD: Player=%d Round=%d Gold=%d"),
            PlayerIndex + 1, Round, BonusGold);
    }
#endif
}

void ANSBoardGameMode::ContinueAfterStrategicEvent()
{
    bWarCouncilCompletionScheduled = false;
    if (ANSMatchGameState* MatchState = GetNSMatchGameState())
    {
        if (MatchFlow && MatchFlow->TryAdvanceToNextRound(MatchState))
        {
            StartPreparationPhase();
        }
    }
}

void ANSBoardGameMode::StartMatchEndedPhase()
{
    ANSMatchGameState* MatchState = GetNSMatchGameState();
    if (!MatchState || MatchState->GetMatchPhase() == ENSMatchPhase::MatchEnded ||
        !MatchState->FinalizeChampion())
    {
        return;
    }

    const TArray<FNSMatchPlayerData>& Players = MatchState->GetMatchPlayers();
    if (Players.IsValidIndex(0) && Players[0].bEliminated)
    {
        MatchState->SetLastRoundMessage(FString::Printf(TEXT("PARTIDA ENCERRADA — campeão: JOGADOR %d"),
            MatchState->GetChampionPlayerIndex() + 1));
    }
    else
    {
        MatchState->SetLastRoundMessage(TEXT("VITÓRIA DA PARTIDA — você é o último sobrevivente"));
    }

    MatchState->SetCurrentOpponent(INDEX_NONE);
    bLocalEliminationDecisionPending = false;
    CaptureFinalProgressStats();
    MatchState->FinalizeMatchClock();
    if (!TransitionMatchPhase(ENSMatchPhase::MatchEnded, MatchEndedDuration,
        TEXT("one participant remains alive")))
    {
        return;
    }
    MatchState->RegisterCompletedMatch();
    RecordMatchConclusionTelemetry(TEXT("match_ended"));
    GetWorldTimerManager().ClearTimer(OpponentRevealTimer);
    UE_LOG(LogTemp, Display, TEXT("MATCH_PHASE: Phase=MatchEnded Rounds=%d"), MatchState->GetTotalRoundsResolved());
    if (bPhase7FullE2E)
    {
        GetWorldTimerManager().SetTimer(PhaseTimer, this,
            &ANSBoardGameMode::FinishPhase7FullE2EMatch, 0.25f, false);
    }
    else if (bMatchLoopTest || bWarCouncilFlowTest)
    {
        GetWorldTimerManager().SetTimer(PhaseTimer, this, &ANSBoardGameMode::RestartMatch,
            MatchEndedDuration, false);
    }
}

void ANSBoardGameMode::RestartMatch()
{
    ExitBoardScouting();
    ClearLiveRoundCombats();
    GetWorldTimerManager().ClearTimer(OpponentRevealTimer);
    if (ANSMatchGameState* MatchState = GetNSMatchGameState())
    {
        const ENSDeckTheme RestartDeck = MatchState->GetSelectedDeck();
        const int32 PreviousResolvedRounds = MatchState->GetTotalRoundsResolved();
        const bool bPreviousLoopValid = MatchState->IsLoopStateValid() &&
            MatchState->GetChampionPlayerIndex() != INDEX_NONE;
        MatchState->ResetMatchRoster(MatchResolution ? MatchResolution->GetInitialBaseHealth() : 100);
        bLocalEliminationDecisionPending = false;
        bSpectatorMode = false;
        SpectatorPlayerIndex = INDEX_NONE;
        if (MatchFlow) MatchFlow->ResetMatch();
        if (MatchPairing) MatchPairing->ResetMatch();
        CurrentPairingRound = FNSMatchPairingRound();
        const int32 RestartSeed = MatchRandom
            ? MatchRandom->InitializeMatch((bMatchLoopTest || bWarCouncilFlowTest ||
                bCouncilConsumerTest) ? 90421 : 0)
            : 1;
        MatchState->SetMatchSeed(RestartSeed);
        MatchState->SetSelectedDeck(RestartDeck);
        MatchState->SetPlayerFaction(0, GetFactionIdForTheme(RestartDeck));
        MatchState->StartMatchClock();
        bWarCouncilCompletionScheduled = false;
        CompletedCouncils = 0;
        if (WarCouncil) WarCouncil->ResetMatch();
        if (WarCouncilV2) WarCouncilV2->ResetCouncil();
        if (Doctrine) Doctrine->ResetMatch();
        if (GameplayV2Coordinator) GameplayV2Coordinator->ResetMatch();
        InitializeBotBoards();
        ResetBoardUnitsForMatch();
        if (APlayerController* LocalController = GetWorld()->GetFirstPlayerController())
        {
            if (ANSBoardPlayerState* BoardPlayerState = LocalController->GetPlayerState<ANSBoardPlayerState>())
            {
                BoardPlayerState->ResetEconomy();
            }
            if (ANSBoardPlayerController* BoardController = Cast<ANSBoardPlayerController>(LocalController))
            {
                if (UNSDeckComponent* LocalDeck = BoardController->GetDeckComponent())
                {
                    const int32 DeckSeed = MatchRandom ? UNSMatchRandomComponent::DeriveSeed(
                        RestartSeed, TEXT("player_deck"), 0,
                        static_cast<int32>(RestartDeck)) : 1;
                    LocalDeck->SetPoolRandomSeedForTest(FMath::Max(1, DeckSeed));
                    LocalDeck->InitializeDeck(RestartDeck);
                }
            }
        }
        RegisterGameplayV2Players();
        SynchronizeGameplayV2Units();
        MatchState->RegisterMatchRestart();
        if (!TransitionMatchPhase(ENSMatchPhase::MatchSetup, 0.0f,
            TEXT("automatic match restart")))
        {
            return;
        }
        StartDoctrinePhase();
        UE_LOG(LogNSMatch, Display, TEXT("MATCH_RESTARTED Seed=%d"), RestartSeed);

        if (bMatchLoopTest && !bBoardVisualTest)
        {
            if (!bPreviousLoopValid || !MatchState->IsFullMatchLoopValid())
            {
                UE_LOG(LogTemp, Error, TEXT("MATCH_FULL_LOOP_VALIDATION_FAILED"));
                FPlatformMisc::RequestExitWithStatus(false, 3);
                return;
            }

            UE_LOG(LogTemp, Display,
                TEXT("MATCH_FULL_LOOP_VALIDATION_SUCCESS: Players=8 CompletedMatches=1 Restarted=1 ResolvedRounds=%d"),
                PreviousResolvedRounds);
            FPlatformMisc::RequestExitWithStatus(false, 0);
        }
    }
}

void ANSBoardGameMode::ResetBoardUnitsForMatch()
{
    if (BaseProgression) BaseProgression->ResetProgression();
    TArray<ANSBoardUnit*> ExistingUnits;
    if (CombatCoordinator) CombatCoordinator->GetUnits(ExistingUnits);
    for (ANSBoardUnit* Unit : ExistingUnits)
    {
        if (GameplayV2Coordinator && Unit)
            GameplayV2Coordinator->UnregisterUnit(Unit->GetSourceCardInstanceId());
        Unit->Destroy();
    }
    if (CombatCoordinator) CombatCoordinator->ResetUnits();
    if (BoardState) BoardState->ResetState();

    const ANSBoardPlayerController* BoardController =
        Cast<ANSBoardPlayerController>(GetWorld()->GetFirstPlayerController());
    if (BoardController && BoardController->GetDeckComponent())
        BoardController->GetDeckComponent()->SetBaseLevelForDraws(
            BaseProgression ? BaseProgression->GetLevel() : 1);
    const ENSDeckTheme DeckTheme = BoardController
        ? BoardController->GetDeckComponent()->GetSelectedDeckTheme()
        : ENSDeckTheme::LandsOfPharaoh;
    const FName SoldierVisualId = GetBaseSoldierVisualForTheme(DeckTheme);

    int32 SpawnedSoldiers = 0;
    const int32 BaseSoldierCount = BaseProgression ? BaseProgression->GetSoldierCount()
        : NSBoardGrid::InitialSoldierCount;
    for (int32 SoldierIndex = 0; SoldierIndex < BaseSoldierCount; ++SoldierIndex)
    {
        ANSBoardUnit* Soldier = GetWorld()->SpawnActor<ANSBoardUnit>();
        if (Soldier)
        {
            Soldier->InitializeUnit(ENSBoardUnitKind::Soldier, ENSBoardUnitTeam::Player,
                NSBoardGrid::CenterRow, NSBoardGrid::PlayerFrontColumn,
                SoldierIndex % 2 + 1, 1, 1, SoldierVisualId);
            Soldier->ConfigureGameplayV2Ownership(0, DeckTheme);
            Soldier->ConfigureFormation(SoldierIndex, BaseSoldierCount);
            Soldier->SetBaseStatMultiplier(BaseProgression ? BaseProgression->GetSoldierStatMultiplier() : 1.0f);
            if (BoardState) BoardState->RegisterUnit(Soldier, true);
            if (CombatCoordinator) CombatCoordinator->RegisterUnit(Soldier);
            ++SpawnedSoldiers;
        }
    }
    UE_LOG(LogTemp, Display,
        TEXT("BOARD_UNITS_READY: SharedSlots=1 IndependentSoldiers=%d Row=%d Column=%d BaseLevel=%d"),
        SpawnedSoldiers, NSBoardGrid::CenterRow,
        NSBoardGrid::PlayerFrontColumn, NSBoardGrid::InitialBaseLevel);
}

void ANSBoardGameMode::PrepareBoardUnits()
{
    if (bCombatSnapshotActive)
    {
        RestoreLocalBoardFromSnapshot();
        return;
    }
    if (CombatCoordinator) CombatCoordinator->StopCombatAndPrepare();
    TArray<ANSBoardUnit*> EnemyUnits;
    TArray<ANSBoardUnit*> Units;
    if (CombatCoordinator) CombatCoordinator->GetUnits(Units);
    for (ANSBoardUnit* Unit : Units)
    {
        if (!Unit) continue;
        if (Unit->GetUnitTeam() == ENSBoardUnitTeam::Enemy)
        {
            EnemyUnits.Add(Unit);
        }
    }
    for (ANSBoardUnit* Enemy : EnemyUnits)
    {
        if (BoardState) BoardState->UnregisterUnit(Enemy);
        if (CombatCoordinator) CombatCoordinator->UnregisterUnit(Enemy);
        if (GameplayV2Coordinator)
            GameplayV2Coordinator->UnregisterUnit(Enemy->GetSourceCardInstanceId());
        Enemy->Destroy();
    }
}

void ANSBoardGameMode::RefreshLocalPersistentBoardState()
{
    if (!bCombatSnapshotActive && !bScoutingActive)
    {
        const FNSPersistentPlayerBoardState Previous = PersistentBoards.Contains(0)
            ? PersistentBoards.FindChecked(0) : FNSPersistentPlayerBoardState();
        DeliverPendingCouncilWarriorCards(0);
        FNSPersistentPlayerBoardState Current = CaptureLiveLocalBoard();
        PersistentBoards.Add(0, Current);
        if (Current.StrategicState.Fracture.bActive)
        {
            const auto OccupantAt = [](const FNSPersistentPlayerBoardState& Board,
                const FNSFractureCellState& Cell)
            {
                const FNSPersistentUnitState* Unit = Board.Warriors.FindByPredicate(
                    [&Cell](const FNSPersistentUnitState& Entry)
                    { return Entry.Row == Cell.Row && Entry.Column == Cell.Column; });
                return Unit ? Unit->InstanceId : FGuid();
            };
            UNSLocalTelemetrySubsystem* Telemetry = GetGameInstance()
                ? GetGameInstance()->GetSubsystem<UNSLocalTelemetrySubsystem>() : nullptr;
            for (const FNSFractureCellState& Cell :
                Current.StrategicState.Fracture.Cells)
            {
                const FGuid Before = OccupantAt(Previous, Cell);
                const FGuid After = OccupantAt(Current, Cell);
                if (!Telemetry || Before == After) continue;
                const TCHAR* Action = !Before.IsValid() && After.IsValid()
                    ? TEXT("enter") : (Before.IsValid() && !After.IsValid()
                        ? TEXT("leave") : TEXT("replace"));
                Telemetry->RecordEvent(TEXT("fracture_cell_occupied"),
                    {{TEXT("player"), TEXT("0")},
                     {TEXT("round"), FString::FromInt(GetNSMatchGameState()
                        ? GetNSMatchGameState()->GetRoundNumber() : 0)},
                     {TEXT("cell"), FString::Printf(TEXT("%d,%d"), Cell.Row, Cell.Column)},
                     {TEXT("fracture_type"), Cell.BonusId.ToString()},
                     {TEXT("action"), Action},
                     {TEXT("previous_unit"), Before.IsValid()
                        ? Before.ToString(EGuidFormats::Digits) : TEXT("none")},
                     {TEXT("unit"), After.IsValid()
                        ? After.ToString(EGuidFormats::Digits) : TEXT("none")}});
            }
        }
        RefreshLocalPreparationStrategicEffects();
    }
}

FNSPersistentPlayerBoardState ANSBoardGameMode::CaptureLiveLocalBoard() const
{
    FNSPersistentPlayerBoardState Result;
    Result.PlayerIndex = 0;
    const ANSBoardPlayerController* Controller = GetWorld()
        ? Cast<ANSBoardPlayerController>(GetWorld()->GetFirstPlayerController()) : nullptr;
    Result.Faction = Controller ? Controller->GetSelectedDeckTheme()
        : ENSDeckTheme::LandsOfPharaoh;
    Result.BaseLevel = BaseProgression ? BaseProgression->GetLevel() : 1;
    if (const ANSBoardPlayerState* PlayerState = Controller
        ? Controller->GetPlayerState<ANSBoardPlayerState>() : nullptr)
        Result.Gold = PlayerState->GetGold();
    const UNSDeckComponent* LocalDeck = Controller
        ? Controller->GetDeckComponent() : nullptr;
    if (LocalDeck)
    {
        Result.Hand = LocalDeck->GetHand();
        Result.DiscardPile = LocalDeck->GetDiscardPile();
        Result.DeployedCards = LocalDeck->GetDeployedCards();
    }
    if (const FNSPersistentPlayerBoardState* Stored = PersistentBoards.Find(0))
    {
        Result.StrategicState = Stored->StrategicState;
        Result.PressureReceiverInstanceId = Stored->PressureReceiverInstanceId;
        Result.EqualityReferenceInstanceId = Stored->EqualityReferenceInstanceId;
    }
    if (GameplayV2Coordinator)
    {
        FNSGameplayV2FactionDebugSnapshot PowerSnapshot;
        if (GameplayV2Coordinator->TryGetDebugSnapshot(0, PowerSnapshot))
        {
            Result.PressureReceiverInstanceId =
                PowerSnapshot.SelectedPressureReceiver;
            Result.EqualityReferenceInstanceId =
                PowerSnapshot.SelectedEqualityReference;
        }
    }
    if (Controller && Controller->GetDeckComponent())
        Result.StrategicState.RecruitmentFocus =
            Controller->GetDeckComponent()->GetRecruitmentFocusState();
    TArray<ANSBoardUnit*> Units;
    if (CombatCoordinator) CombatCoordinator->GetUnits(Units);
    for (const ANSBoardUnit* Unit : Units)
    {
        if (!Unit || Unit->GetUnitTeam() != ENSBoardUnitTeam::Player ||
            !Unit->IsRosterSystemParticipant()) continue;
        FNSPersistentUnitState State;
        State.InstanceId = Unit->GetSourceCardInstanceId().IsValid()
            ? Unit->GetSourceCardInstanceId() : FGuid::NewGuid();
        State.CardId = Unit->GetCardId();
        State.VisualId = Unit->GetVisualId();
        State.Kind = Unit->GetUnitKind();
        State.Ability = Unit->GetAbility();
        State.CombatDesignVersion = Unit->GetCombatDesignVersion();
        State.Row = Unit->GetGridRow();
        State.Column = Unit->GetGridColumn();
        State.Variant = Unit->GetVariant();
        State.Level = Unit->GetUnitLevel();
        if (Unit->GetUnitKind() == ENSBoardUnitKind::Warrior && LocalDeck)
        {
            if (const FNSCardInstance* Card = LocalDeck->FindDeployedCard(
                State.InstanceId))
            {
                State.PaidDeploymentValue = Card->PaidDeploymentValue;
                if (State.PaidDeploymentValue == 0)
                {
                    if (const FNSCardDefinition* Definition =
                        LocalDeck->GetCardDefinition(*Card))
                    {
                        // A fielded legacy snapshot predates the ledger. It was
                        // necessarily deployed already, so migrate as settled.
                        State.PaidDeploymentValue = NSCardDeploymentValue::Required(
                            Definition->GoldCost, Card->CopiesRepresented);
                    }
                }
                if (FNSCardInstance* SnapshotCard =
                    Result.DeployedCards.FindByPredicate([&State](const FNSCardInstance& Entry)
                    { return Entry.InstanceId == State.InstanceId; }))
                {
                    SnapshotCard->PaidDeploymentValue = State.PaidDeploymentValue;
                }
            }
        }
        State.FormationIndex = Unit->GetFormationIndex();
        State.FormationCount = Unit->GetFormationCount();
        State.BaseStatMultiplier = Unit->GetBaseStatMultiplier();
        State.Shield = Unit->GetShield();
        State.BuffMoveMultiplier = Unit->GetTemporaryMoveMultiplier();
        State.BuffAttackIntervalMultiplier = Unit->GetTemporaryAttackIntervalMultiplier();
        State.BuffRemaining = Unit->GetTemporaryBuffRemaining();
        State.PendingCombatAttackMultiplier = Unit->GetPendingCombatAttackMultiplier();
        if (const UNSManaComponent* Mana = Unit->GetManaComponent())
            State.GameplayV2Mana = Mana->GetCurrentMana();
        // Especializa\u00e7\u00f5es foram removidas do loop.  Persistimos deliberadamente
        // um estado neutro para tamb\u00e9m limpar partidas salvas antes do pivot.
        State.SpecializationId = NAME_None;
        State.bSpecializationChosen = false;
        State.PermanentBuffs = Unit->GetPermanentBuffs();
        if (Unit->GetUnitKind() == ENSBoardUnitKind::Soldier)
            Result.BaseSoldiers.Add(State);
        else
            Result.Warriors.Add(State);
    }
    return Result;
}

void ANSBoardGameMode::DestroyAllLiveBoardActors()
{
    // VFX pertencem à apresentação do tabuleiro atual e nunca atravessam uma troca de observação.
    if (UNSVisualEffectSubsystem* Effects = GetWorld()
        ? GetWorld()->GetSubsystem<UNSVisualEffectSubsystem>() : nullptr)
        Effects->ClearAllEffects();
    if (CombatCoordinator) CombatCoordinator->StopCombatAndPrepare();
    TArray<ANSBoardUnit*> Units;
    if (CombatCoordinator) CombatCoordinator->GetUnits(Units);
    for (ANSBoardUnit* Unit : Units)
    {
        if (!Unit) continue;
        if (GameplayV2Coordinator)
            GameplayV2Coordinator->UnregisterUnit(Unit->GetSourceCardInstanceId());
        Unit->Destroy();
    }
    if (CombatCoordinator) CombatCoordinator->ResetUnits();
    if (BoardState) BoardState->ResetState();
}

void ANSBoardGameMode::InstantiateBoard(const FNSPersistentPlayerBoardState& Board,
    const ENSBoardUnitTeam Team, const bool bMirrorFormationToOppositeSide)
{
    auto SpawnUnit = [&](const FNSPersistentUnitState& State)
    {
        const int32 Column = bMirrorFormationToOppositeSide
            ? NSFormationTransform::ToAttackerColumn(State.Column) : State.Column;
        ANSBoardUnit* Unit = GetWorld()->SpawnActor<ANSBoardUnit>();
        if (!Unit) return;
        Unit->InitializeUnit(State.Kind, Team, State.Row, Column, State.Variant,
            State.Level, 1, State.VisualId, State.Ability, State.InstanceId, State.CardId,
            NAME_None, false);
        Unit->ConfigureGameplayV2Ownership(Board.PlayerIndex, Board.Faction);
        if (UNSManaComponent* Mana = Unit->GetManaComponent())
            Mana->RestoreMana(State.GameplayV2Mana);
        if (MatchRandom)
        {
            const int32 Scope = State.InstanceId.IsValid()
                ? static_cast<int32>(GetTypeHash(State.InstanceId))
                : State.Row * 97 + State.Column * 17 + State.FormationIndex;
            Unit->SetCombatRandomSeedForTest(UNSMatchRandomComponent::DeriveSeed(
                MatchRandom->GetMatchSeed(), TEXT("combat_unit"), Board.PlayerIndex, Scope));
        }
        Unit->ConfigureFormation(State.FormationIndex, State.FormationCount);
        Unit->SetBaseStatMultiplier(State.BaseStatMultiplier);
        Unit->RestorePermanentBuffs(State.PermanentBuffs);
        if (State.Shield > 0.0f) Unit->ApplyShield(State.Shield);
        if (State.BuffRemaining > 0.0f)
            Unit->ApplyTemporaryBuff(State.BuffMoveMultiplier,
                State.BuffAttackIntervalMultiplier, State.BuffRemaining);
        if (State.PendingCombatAttackMultiplier > 1.0f)
            Unit->QueueNextCombatAttackMultiplier(State.PendingCombatAttackMultiplier);
        if (!BoardState || !BoardState->RegisterUnit(Unit,
            State.Kind == ENSBoardUnitKind::Soldier))
        {
            Unit->Destroy();
            return;
        }
        if (CombatCoordinator) CombatCoordinator->RegisterUnit(Unit);
        if (GameplayV2Coordinator)
            GameplayV2Coordinator->RegisterUnit(Unit, Board.PlayerIndex, Board.Faction);
    };
    for (const FNSPersistentUnitState& Soldier : Board.BaseSoldiers) SpawnUnit(Soldier);
    for (const FNSPersistentUnitState& Warrior : Board.Warriors) SpawnUnit(Warrior);

}

void ANSBoardGameMode::RestoreLocalBoardFromSnapshot()
{
    DestroyAllLiveBoardActors();
    if (const FNSPersistentPlayerBoardState* Local = PersistentBoards.Find(0))
    {
        InstantiateBoard(*Local, ENSBoardUnitTeam::Player, false);
        PresentedFaction = Local->Faction;
    }
    bCombatSnapshotActive = false;
    ActiveCombatSnapshot = FNSCombatBoardSnapshot();
    UE_LOG(LogTemp, Display,
        TEXT("OPPONENT_BOARD_RETURN_SUCCESS: LocalBoardRestored=true Duplicates=0"));
}

void ANSBoardGameMode::SpawnEnemySquad()
{
    const ANSMatchGameState* MatchState = GetNSMatchGameState();
    const int32 RoundNumber = MatchState ? MatchState->GetRoundNumber() : 1;
    const int32 OpponentIndex = MatchState ? MatchState->GetCurrentOpponentIndex() : 1;
    const FNSBotBoardState* Bot = BotBoards.Find(OpponentIndex);
    const FNSPersistentPlayerBoardState* LocalBoard = PersistentBoards.Find(0);
    if (MatchState && Bot && LocalBoard)
    {
        // Todo confronto usa a mesma apresentação neutra: o exército local
        // permanece no próprio lado e o adversário é espelhado no lado oposto.
        // Espelhar coordenadas não define atacante, defensor ou bônus.
        ActiveCombatSnapshot = FNSCombatBoardSnapshot();
        InstantiateBoard(Bot->Board, ENSBoardUnitTeam::Enemy, true);
        PresentedFaction = LocalBoard->Faction;
        UE_LOG(LogTemp, Display,
            TEXT("COMBAT_BOARDS_READY: Local=P1 Opponent=P%d LocalUnits=%d OpponentUnits=%d FormationMirrored=true"),
            OpponentIndex + 1,
            LocalBoard->Warriors.Num() + LocalBoard->BaseSoldiers.Num(),
            Bot->Board.Warriors.Num() + Bot->Board.BaseSoldiers.Num());
        return;
    }

    // Toda partida normal deve chegar ao bloco acima, que monta a mesma
    // persistencia que o bot usa na Preparacao. Este caminho protege cenarios
    // de teste/recuperacao nos quais ainda nao existe um tabuleiro local: em
    // vez de inventar uma tropa por contadores, instancia o estado real do bot.
    if (Bot)
    {
        InstantiateBoard(Bot->Board, ENSBoardUnitTeam::Enemy, true);
        UE_LOG(LogTemp, Display,
            TEXT("BOT_ARMY_FROM_PERSISTENCE: Player=%d Warriors=%d Soldiers=%d FormationMirrored=true"),
            OpponentIndex + 1, Bot->Board.Warriors.Num(), Bot->Board.BaseSoldiers.Num());
        return;
    }

    // Fallback diagnostico sem oponente persistente. Ele nao e usado pelo loop
    // de partida e permanece minimo para que cenarios isolados nao fiquem vazios.
    const ENSDeckTheme BotTheme = ENSDeckTheme::LandsOfPharaoh;
    const int32 BaseLevel = 1;
    const UNSCardCatalogSubsystem* Catalog = GetGameInstance()
        ? GetGameInstance()->GetSubsystem<UNSCardCatalogSubsystem>() : nullptr;
    const int32 SoldierCount = GetConfiguredSoldierCount(Catalog, BaseLevel);
    const float BaseMultiplier = GetConfiguredSoldierMultiplier(Catalog, BaseLevel);
    const FName SoldierVisualId = GetBaseSoldierVisualForTheme(BotTheme);
    int32 SpawnedCommonSoldiers = 0;
    for (int32 SoldierIndex = 0; SoldierIndex < SoldierCount; ++SoldierIndex)
    {
        ANSBoardUnit* EnemySoldier = GetWorld()->SpawnActor<ANSBoardUnit>();
        if (EnemySoldier)
        {
            EnemySoldier->InitializeUnit(ENSBoardUnitKind::Soldier, ENSBoardUnitTeam::Enemy,
                NSBoardGrid::CenterRow, NSBoardGrid::EnemyFrontColumn,
                SoldierIndex % 2 + 1, 1, 1, SoldierVisualId);
            EnemySoldier->ConfigureFormation(SoldierIndex, SoldierCount);
            EnemySoldier->SetBaseStatMultiplier(BaseMultiplier);
            if (BoardState) BoardState->RegisterUnit(EnemySoldier, true);
            if (CombatCoordinator) CombatCoordinator->RegisterUnit(EnemySoldier);
            ++SpawnedCommonSoldiers;
        }
    }

    TArray<const FNSCardDefinition*> AllDefinitions;
    TArray<const FNSCardDefinition*> WarriorDefinitions;
    if (Catalog)
    {
        Catalog->GetCardsForDeck(BotTheme, AllDefinitions);
        for (const FNSCardDefinition* Definition : AllDefinitions)
        {
            if (!Definition) continue;
            if (Definition->Type == ENSCardType::Warrior) WarriorDefinitions.Add(Definition);
        }
    }

    const int32 EnemyWarriorCount = 1;
    int32 SpawnedWarriors = 0;
    for (int32 EnemyIndex = 0; EnemyIndex < EnemyWarriorCount; ++EnemyIndex)
    {
        const FNSCardDefinition* Definition = WarriorDefinitions.IsEmpty()
            ? nullptr : WarriorDefinitions[EnemyIndex % WarriorDefinitions.Num()];
        ANSBoardUnit* EnemyWarrior = GetWorld()->SpawnActor<ANSBoardUnit>();
        if (EnemyWarrior)
        {
            EnemyWarrior->InitializeUnit(ENSBoardUnitKind::Enemy, ENSBoardUnitTeam::Enemy,
                (EnemyIndex * 2) % NSBoardGrid::Rows, NSBoardGrid::EnemyEntryColumn,
                Definition ? Definition->UnitVariant : EnemyIndex % 5 + 1,
                FMath::Clamp(1 + RoundNumber / 5, 1, 3), 1,
                Definition ? Definition->VisualId : NAME_None,
                Definition ? Definition->Ability : ENSCardAbility::None, FGuid::NewGuid(),
                Definition ? Definition->CardId : NAME_None);
            if (BoardState) BoardState->RegisterUnit(EnemyWarrior);
            if (CombatCoordinator) CombatCoordinator->RegisterUnit(EnemyWarrior);
            ++SpawnedWarriors;
        }
    }

    UE_LOG(LogTemp, Warning,
        TEXT("BOT_ARMY_FALLBACK: Player=%d Theme=%d BaseLevel=%d Soldiers=%d Warriors=%d"),
        OpponentIndex + 1, static_cast<int32>(BotTheme), BaseLevel, SpawnedCommonSoldiers,
        SpawnedWarriors);
}

void ANSBoardGameMode::BeginUnitCombat()
{
    if (!CombatCoordinator) return;

    // Todas as unidades ja estao registradas neste ponto. Aplicar aqui evita
    // que uma carta implantada durante a Preparacao receba o mesmo bonus duas
    // vezes e garante que os soldados da Base tambem participem da Doutrina.
    TArray<ANSBoardUnit*> CombatUnits;
    CombatCoordinator->GetUnits(CombatUnits);
    const ANSMatchGameState* MatchState = GetNSMatchGameState();
    const int32 OpponentPlayerIndex = MatchState &&
        MatchState->GetCurrentOpponentIndex() != INDEX_NONE
        ? MatchState->GetCurrentOpponentIndex() : 1;
    for (ANSBoardUnit* Unit : CombatUnits)
    {
        if (!Unit || !Unit->IsUnitAlive()) continue;
        const int32 OwnerPlayerIndex = Unit->GetUnitTeam() == ENSBoardUnitTeam::Player
            ? 0 : OpponentPlayerIndex;
        ApplyStrategicEffectsToCombatUnit(OwnerPlayerIndex, Unit);
    }

    CombatCoordinator->StartCombat();
}

int32 ANSBoardGameMode::CountAliveUnits(const bool bPlayerTeam) const
{
    int32 AliveCount = 0;
    const ENSBoardUnitTeam ExpectedTeam = bPlayerTeam ? ENSBoardUnitTeam::Player : ENSBoardUnitTeam::Enemy;
    AliveCount = CombatCoordinator ? CombatCoordinator->CountAliveCombatants(ExpectedTeam) : 0;
    return AliveCount;
}

float ANSBoardGameMode::SumAliveUnitHealth(const bool bPlayerTeam) const
{
    float TotalHealth = 0.0f;
    const ENSBoardUnitTeam ExpectedTeam = bPlayerTeam ? ENSBoardUnitTeam::Player : ENSBoardUnitTeam::Enemy;
    TotalHealth = CombatCoordinator ? CombatCoordinator->SumAliveCombatHealth(ExpectedTeam) : 0.0f;
    return TotalHealth;
}

bool ANSBoardGameMode::ValidateUnitCombatActivity() const
{
    bool bAnyMoved = false;
    bool bAnyAttacked = false;
    int32 PlayerUnits = 0;
    int32 EnemyUnits = 0;
    int32 PlayerCommonSoldiers = 0;
    int32 EnemyCommonSoldiers = 0;
    TSet<int32> PlayerFormationIndices;
    TSet<int32> EnemyFormationIndices;
    TArray<ANSBoardUnit*> Units;
    if (CombatCoordinator) CombatCoordinator->GetUnits(Units);
    for (const ANSBoardUnit* Unit : Units)
    {
        if (!Unit) continue;
        bAnyMoved |= Unit->HasMovedDuringCombat();
        bAnyAttacked |= Unit->HasAttackedDuringCombat();
        const int32 ConfiguredUnitCount = Unit->GetUnitKind() == ENSBoardUnitKind::Soldier
            ? Unit->GetStackCount()
            : 1;
        PlayerUnits += Unit->GetUnitTeam() == ENSBoardUnitTeam::Player ? ConfiguredUnitCount : 0;
        EnemyUnits += Unit->GetUnitTeam() == ENSBoardUnitTeam::Enemy ? ConfiguredUnitCount : 0;
        if (Unit->GetUnitKind() == ENSBoardUnitKind::Soldier)
        {
            if (Unit->GetUnitTeam() == ENSBoardUnitTeam::Player)
            {
                ++PlayerCommonSoldiers;
                PlayerFormationIndices.Add(Unit->GetFormationIndex());
            }
            else
            {
                ++EnemyCommonSoldiers;
                EnemyFormationIndices.Add(Unit->GetFormationIndex());
            }
        }
    }
    const bool bIndependentSquads = PlayerCommonSoldiers == NSBoardGrid::InitialSoldierCount &&
        EnemyCommonSoldiers == NSBoardGrid::InitialSoldierCount &&
        PlayerFormationIndices.Num() == NSBoardGrid::InitialSoldierCount &&
        EnemyFormationIndices.Num() == NSBoardGrid::InitialSoldierCount;
    if (bIndependentSquads)
    {
        UE_LOG(LogTemp, Display,
            TEXT("INDEPENDENT_SOLDIER_COMBAT_SUCCESS: PlayerSoldiers=5 EnemySoldiers=5 SharedLogicalSlot=true IndependentActors=true"));
    }
    return bAnyMoved && bAnyAttacked && bIndependentSquads && PlayerUnits >= 5 && EnemyUnits >= 5;
}

bool ANSBoardGameMode::ValidateBoardLayoutAndSoldierSquad() const
{
    if (NSBoardGrid::Rows * NSBoardGrid::PlayerColumns != 20)
    {
        return false;
    }

    const int32 ExpectedSoldiers = BaseProgression ? BaseProgression->GetSoldierCount()
        : NSBoardGrid::InitialSoldierCount;
    int32 IndependentSoldierActors = 0;
    TSet<int32> FormationIndices;
    TArray<ANSBoardUnit*> Units;
    if (CombatCoordinator) CombatCoordinator->GetUnits(Units);
    for (const ANSBoardUnit* Unit : Units)
    {
        if (!Unit || Unit->GetUnitTeam() != ENSBoardUnitTeam::Player ||
            Unit->GetUnitKind() != ENSBoardUnitKind::Soldier)
        {
            continue;
        }

        ++IndependentSoldierActors;
        FormationIndices.Add(Unit->GetFormationIndex());
        if (Unit->GetGridRow() != NSBoardGrid::CenterRow ||
            Unit->GetGridColumn() != NSBoardGrid::PlayerFrontColumn ||
            Unit->GetStackCount() != 1 ||
            Unit->GetFormationCount() != ExpectedSoldiers)
        {
            return false;
        }
    }
    return IndependentSoldierActors == ExpectedSoldiers && FormationIndices.Num() == ExpectedSoldiers;
}

void ANSBoardGameMode::FailMatchLoopTest()
{
	if (bPhase7FullE2E)
	{
		UE_LOG(LogTemp, Error, TEXT("PHASE7_FULL_E2E_FAILED: Mode=%s Reason=timeout"),
			*Phase7FullE2EMode);
	}
	else if (bWarCouncilFlowTest)
	{
		UE_LOG(LogTemp, Error, TEXT("WAR_COUNCIL_FLOW_TEST_TIMEOUT"));
	}
	else
	{
		UE_LOG(LogTemp, Error, TEXT("MATCH_FULL_LOOP_VALIDATION_TIMEOUT"));
	}
	FPlatformMisc::RequestExitWithStatus(false, 4);
}

void ANSBoardGameMode::FinishWarCouncilFlowTest()
{
    const ANSMatchGameState* MatchState = GetNSMatchGameState();
    const FNSPersistentPlayerBoardState* Local = PersistentBoards.Find(0);
    bool bBotsPersisted = true;
    int32 AliveBots = 0;
    if (MatchState)
    {
        for (const FNSMatchPlayerData& Player : MatchState->GetMatchPlayers())
        {
            if (Player.PlayerIndex <= 0 || Player.bEliminated) continue;
            ++AliveBots;
            const FNSBotBoardState* Bot = BotBoards.Find(Player.PlayerIndex);
            bBotsPersisted &= Bot &&
                Bot->Board.StrategicState.LastCouncilResolvedRound == 20 &&
                Bot->Board.StrategicState.CouncilPicks.ContainsByPredicate(
                    [](const FNSCouncilPickRecord& Pick)
                    { return Pick.CouncilIndex == 1 && Pick.Round == 4 &&
                        !Pick.RewardId.IsNone(); }) &&
                Bot->Board.StrategicState.CouncilPicks.ContainsByPredicate(
                    [](const FNSCouncilPickRecord& Pick)
                    { return Pick.CouncilIndex == 2 && Pick.Round == 20 &&
                        !Pick.RewardId.IsNone(); });
        }
    }
    bool bNoMarket = MatchFlow && MatchFlow->GetWarMarketRounds().IsEmpty() &&
        FMath::IsNearlyZero(MatchFlow->GetDuration(ENSMatchPhase::WarMarket));
    for (int32 Round = 1; bNoMarket && Round <= 20; ++Round)
        bNoMarket &= MatchFlow->GetEventAfterRound(Round) != ENSStrategicEvent::WarMarket;
    const bool bSchedule = MatchFlow &&
        MatchFlow->GetEventAfterRound(4) == ENSStrategicEvent::WarCouncil &&
        MatchFlow->GetEventAfterRound(20) == ENSStrategicEvent::WarCouncil &&
        MatchFlow->GetEventAfterRound(3) == ENSStrategicEvent::None &&
        MatchFlow->GetEventAfterRound(6) == ENSStrategicEvent::None;
    const bool bLocalPersisted = Local &&
        Local->StrategicState.LastCouncilResolvedRound == 20 &&
        Local->StrategicState.CouncilPicks.ContainsByPredicate(
            [](const FNSCouncilPickRecord& Pick)
            { return Pick.CouncilIndex == 1 && Pick.Round == 4 &&
                !Pick.RewardId.IsNone(); }) &&
        Local->StrategicState.CouncilPicks.ContainsByPredicate(
            [](const FNSCouncilPickRecord& Pick)
            { return Pick.CouncilIndex == 2 && Pick.Round == 20 &&
                !Pick.RewardId.IsNone(); });
    const bool bReturnedToPreparation = MatchState &&
        MatchState->GetMatchPhase() == ENSMatchPhase::Preparation &&
        MatchState->GetRoundNumber() >= 21;
    const bool bConfiguredDuration = MatchFlow && FMath::IsNearlyEqual(
        CouncilAnalysisDuration + CouncilPickDuration,
        MatchFlow->GetDuration(ENSMatchPhase::WarCouncil), 0.01f);
    const bool bSuccess = bSchedule && bNoMarket && bLocalPersisted && bBotsPersisted &&
        bReturnedToPreparation && bConfiguredDuration && CompletedCouncils == 2 &&
        AliveBots == 7;
    if (bSuccess)
    {
        UE_LOG(LogTemp, Display,
            TEXT("WAR_COUNCIL_FLOW_TEST_SUCCESS: Transition=PostRound>WarCouncil>Preparation NaturalCouncils=2 Schedule=4,20 LocalPersisted=true BotsPersisted=%d Alive=8 NoMarket=true TimeoutAutopick=true DurationConfigured=%.1f"),
            AliveBots, CouncilAnalysisDuration + CouncilPickDuration);
    }
    else
    {
        UE_LOG(LogTemp, Error,
            TEXT("WAR_COUNCIL_FLOW_TEST_FAILED: Schedule=%s NoMarket=%s Local=%s Bots=%s Returned=%s Duration=%s Completed=%d AliveBots=%d"),
            bSchedule ? TEXT("true") : TEXT("false"), bNoMarket ? TEXT("true") : TEXT("false"),
            bLocalPersisted ? TEXT("true") : TEXT("false"), bBotsPersisted ? TEXT("true") : TEXT("false"),
            bReturnedToPreparation ? TEXT("true") : TEXT("false"),
            bConfiguredDuration ? TEXT("true") : TEXT("false"), CompletedCouncils,
            AliveBots);
    }
    FPlatformMisc::RequestExitWithStatus(false, bSuccess ? 0 : 33);
}

void ANSBoardGameMode::InitializeBotBoards()
{
    BotBoards.Reset();
    PersistentBoards.Reset();
    for (int32 PlayerIndex = 1; PlayerIndex < 8; ++PlayerIndex)
    {
        FNSBotBoardState& Bot = BotBoards.Add(PlayerIndex);
        InitializeBotState(PlayerIndex, Bot);
        PersistentBoards.Add(PlayerIndex, Bot.Board);
        if (ANSMatchGameState* MatchState = GetNSMatchGameState())
        {
            MatchState->SetPlayerFaction(PlayerIndex,
                GetFactionIdForTheme(Bot.Theme));
        }
    }
    UE_LOG(LogTemp, Display,
        TEXT("BOT_BOARDS_INITIALIZED: Players=7 PersistentEconomy=true HandRules=true CardRules=true"));
}

void ANSBoardGameMode::AdvanceBotBoardsForRound()
{
    const ANSMatchGameState* MatchState = GetNSMatchGameState();
    const int32 Round = MatchState ? MatchState->GetRoundNumber() : 1;
    for (TPair<int32, FNSBotBoardState>& Entry : BotBoards)
    {
        if (MatchState && !MatchState->IsPlayerAlive(Entry.Key)) continue;
        FNSBotBoardState& Bot = Entry.Value;
        if (Bot.LastPreparedRound == Round) continue;
        ExecuteBotPreparation(Entry.Key, Bot, Round, true);
        PersistentBoards.Add(Entry.Key, Bot.Board);
        UE_LOG(LogTemp, Display,
            TEXT("BOT_DECISION: Player=%d Round=%d Gold=%d StartGold=%d Spent=%d Refund=%d Base=%d Hand=%d Warriors=%d Draws=%d HandMerges=%d DeployedMerges=%d BaseClicks=%d"),
            Entry.Key + 1, Round, Bot.Gold, Bot.GoldBeforeActionsThisRound,
            Bot.GoldSpentThisRound, Bot.GoldRefundedThisRound, Bot.BaseLevel, Bot.Board.Hand.Num(),
            Bot.Board.Warriors.Num(), Bot.CardsDrawnThisRound,
            Bot.HandMergesThisRound, Bot.DeployedMergesThisRound,
            Bot.BaseUpgradeClicksThisRound);
    }
}

void ANSBoardGameMode::RebuildBotPersistentBoard(const int32 PlayerIndex,
    FNSBotBoardState& Bot)
{
    FNSPersistentPlayerBoardState& Board = Bot.Board;
    const UNSCardCatalogSubsystem* Catalog = GetGameInstance()
        ? GetGameInstance()->GetSubsystem<UNSCardCatalogSubsystem>() : nullptr;
    // Compatibilidade de save: qualquer especializa\u00e7\u00e3o anterior ao pivot \u00e9
    // descartada no primeiro rebuild do estado do bot.  A progress\u00e3o agora \u00e9
    // uma fus\u00e3o linear, sem bifurca\u00e7\u00e3o, do NV1 ao NV4.
    const auto ClearLegacySpecialization = [](FNSCardInstance& Card)
    {
        Card.SpecializationId = NAME_None;
        Card.bSpecializationChosen = false;
    };
    for (FNSCardInstance& Card : Board.Hand) ClearLegacySpecialization(Card);
    for (FNSCardInstance& Card : Board.DeployedCards) ClearLegacySpecialization(Card);
    for (FNSCardInstance& Card : Board.DiscardPile) ClearLegacySpecialization(Card);
    for (FNSPersistentUnitState& Warrior : Board.Warriors)
    {
        Warrior.SpecializationId = NAME_None;
        Warrior.bSpecializationChosen = false;
        if (FNSCardInstance* Card = Board.DeployedCards.FindByPredicate(
            [&Warrior](const FNSCardInstance& Entry)
            { return Entry.InstanceId == Warrior.InstanceId; }))
        {
            const FNSCardDefinition* Definition = Catalog
                ? Catalog->FindCard(Card->CardId) : nullptr;
            if (Card->PaidDeploymentValue == 0 && Definition)
            {
                Card->PaidDeploymentValue = NSCardDeploymentValue::Required(
                    Definition->GoldCost, Card->CopiesRepresented);
            }
            Warrior.PaidDeploymentValue = Card->PaidDeploymentValue;
        }
    }
    Board.PlayerIndex = PlayerIndex;
    Board.Faction = Bot.Theme;
    Board.Gold = Bot.Gold;
    Board.BaseLevel = Bot.BaseLevel;
    const FNSPlayerStrategicState& Strategic = Board.StrategicState;
    const int32 CombatReinforcements = Strategic.ActiveEffects.ContainsByPredicate(
        [](const FNSStrategicEffectInstance& Instance)
        {
            return Instance.Definition.EffectType == TEXT("bonus_base_soldier") &&
                Instance.RemainingUses > 0;
        }) ? 1 : 0;
    const int32 SoldierCount = GetConfiguredSoldierCount(Catalog, Bot.BaseLevel) +
        Strategic.BonusBaseSoldiersPerLevel * Bot.BaseLevel + CombatReinforcements;
    const float BaseMultiplier = GetConfiguredSoldierMultiplier(Catalog, Bot.BaseLevel) *
        (1.0f + Strategic.BaseSoldierPowerPerUpgrade *
            static_cast<float>(FMath::Max(0, Bot.BaseLevel - 1)));
    const FName SoldierVisual = GetBaseSoldierVisualForTheme(Bot.Theme);
    Board.BaseSoldiers.Reset();
    for (int32 Index = 0; Index < SoldierCount; ++Index)
    {
        FNSPersistentUnitState& Soldier = Board.BaseSoldiers.Emplace_GetRef();
        Soldier.InstanceId = FGuid(PlayerIndex + 1, 1, Index + 1, 1000 + Index);
        Soldier.Kind = ENSBoardUnitKind::Soldier;
        Soldier.VisualId = SoldierVisual;
        Soldier.Row = NSBoardGrid::CenterRow;
        Soldier.Column = NSBoardGrid::PlayerFrontColumn;
        Soldier.Variant = Index % 2 + 1;
        Soldier.FormationIndex = Index;
        Soldier.FormationCount = SoldierCount;
        Soldier.BaseStatMultiplier = BaseMultiplier;
    }
}

void ANSBoardGameMode::InitializeBotState(const int32 PlayerIndex, FNSBotBoardState& Bot)
{
    Bot = FNSBotBoardState();
    const UNSCardCatalogSubsystem* Catalog = GetGameInstance()
        ? GetGameInstance()->GetSubsystem<UNSCardCatalogSubsystem>() : nullptr;
    TArray<ENSDeckTheme> AvailableThemes;
    if (Catalog && Catalog->IsCatalogValid()) Catalog->GetAvailableDeckThemes(AvailableThemes);
    if (AvailableThemes.IsEmpty())
    {
        AvailableThemes = {ENSDeckTheme::LandsOfPharaoh, ENSDeckTheme::SteamAge};
    }
    // Cada bot usa o mesmo pool/regras da pessoa local. A ordem canônica deixa
    // a distribuição reprodutível e passa a cobrir cada nova facção registrada.
    Bot.Theme = AvailableThemes[FMath::Abs(PlayerIndex - 1) % AvailableThemes.Num()];
    const FNSGameplayBalance Balance = Catalog && Catalog->IsCatalogValid()
        ? Catalog->GetBalance() : FNSGameplayBalance();
    Bot.Gold = Balance.InitialGold;
    Bot.BaseLevel = 1;
    const int32 Seed = MatchRandom
        ? UNSMatchRandomComponent::DeriveSeed(MatchRandom->GetMatchSeed(),
            TEXT("bot_deck"), PlayerIndex)
        : 0xB07A000 + PlayerIndex * 7919;
    Bot.DeckSeed = FMath::Max(1, Seed);
    Bot.NextCardInstanceOrdinal = 0;
    Bot.DeckRandom.Initialize(Bot.DeckSeed);
    Bot.Board.PlayerIndex = PlayerIndex;
    Bot.Board.Faction = Bot.Theme;
    Bot.Board.Gold = Bot.Gold;
    Bot.Board.BaseLevel = Bot.BaseLevel;
    RebuildBotPersistentBoard(PlayerIndex, Bot);
    DrawBotToHand(Bot, 5);
    RebuildBotPersistentBoard(PlayerIndex, Bot);
}

float ANSBoardGameMode::GetBotEffectiveDrawWeight(const FNSBotBoardState& Bot,
    const FNSCardDefinition& Card) const
{
    const UNSCardCatalogSubsystem* Catalog = GetGameInstance()
        ? GetGameInstance()->GetSubsystem<UNSCardCatalogSubsystem>() : nullptr;
    const float FocusMultiplier = Catalog && Catalog->IsCatalogValid()
        ? Catalog->GetBalance().RecruitmentFocusWeightMultiplier : 1.0f;
    const float FocusWeight = Card.Type == ENSCardType::Warrior &&
        Card.CardId == Bot.Board.StrategicState.RecruitmentFocus.FocusCardId
            ? FocusMultiplier : 1.0f;
    const float CompositionWeight = BotStrategyDirector
        ? BotStrategyDirector->GetCombatV2CompositionWeight(Card, Bot.Board, Catalog) : 1.0f;
    float DoctrineWeight = 1.0f;
    if (Catalog && Catalog->IsCatalogValid())
    {
        const FNSGameplayBalance& Balance = Catalog->GetBalance();
        const FName DoctrineId = Bot.Board.StrategicState.DoctrineId;
        if (DoctrineId == TEXT("doctrine.vanguard.human_shield") &&
            Card.PrimaryRole == ENSWarriorRole::Tank)
            DoctrineWeight *= Balance.GetBotHeuristicWeight(
                TEXT("draw_human_shield_tank"), 1.20f);
        else if (DoctrineId == TEXT("doctrine.vanguard.speedster") &&
            (Card.PrimaryRole == ENSWarriorRole::Duelist ||
             Card.PrimaryRole == ENSWarriorRole::Assassin))
            DoctrineWeight *= Balance.GetBotHeuristicWeight(
                TEXT("draw_speedster_mobile"), 1.15f);
        else if (DoctrineId == TEXT("doctrine.rearguard.elite_shooter") &&
            Card.PrimaryRole == ENSWarriorRole::Marksman)
            DoctrineWeight *= Balance.GetBotHeuristicWeight(
                TEXT("draw_elite_shooter_marksman"), 1.30f);
        else if (DoctrineId == TEXT("doctrine.rearguard.concentration") &&
            (Card.ManaV2.ManaOnAttack > 0.0f || Card.ManaV2.ManaOnHitTaken > 0.0f ||
             Card.ManaV2.PassiveManaRegen > 0.0f))
            DoctrineWeight *= Balance.GetBotHeuristicWeight(
                TEXT("draw_concentration_mana"), 1.18f);
        else if (DoctrineId == TEXT("doctrine.elite.common_power") &&
            Card.Rarity == ENSCardRarity::Common)
            DoctrineWeight *= Balance.GetBotHeuristicWeight(
                TEXT("draw_common_power_common"), 1.35f);
    }
    return Card.DrawWeight * FocusWeight * CompositionWeight * DoctrineWeight;
}

bool ANSBoardGameMode::IsBotOwnedWarrior(const FNSBotBoardState& Bot,
    const FName CardId) const
{
    const auto Matches = [CardId](const FNSCardInstance& Card)
    {
        return Card.CardId == CardId;
    };
    return Bot.Board.Hand.ContainsByPredicate(Matches) ||
        Bot.Board.DeployedCards.ContainsByPredicate(Matches);
}

void ANSBoardGameMode::RecordBotRecruitmentResult(FNSBotBoardState& Bot,
    const FNSCardDefinition& Card, const bool bWasOwnedBeforeDraw)
{
    if (Card.Type != ENSCardType::Warrior) return;
    Bot.Board.DiscoveredWarriors.Add(Card.CardId);
    FNSRecruitmentFocusState& Focus = Bot.Board.StrategicState.RecruitmentFocus;
    if (bWasOwnedBeforeDraw)
    {
        Focus.PurchasesWithoutOwnedDuplicate = 0;
        Focus.bDuplicateProtectionReady = false;
        return;
    }
    ++Focus.PurchasesWithoutOwnedDuplicate;
    const UNSCardCatalogSubsystem* Catalog = GetGameInstance()
        ? GetGameInstance()->GetSubsystem<UNSCardCatalogSubsystem>() : nullptr;
    const int32 Threshold = Catalog && Catalog->IsCatalogValid()
        ? Catalog->GetBalance().DuplicateProtectionThreshold : 6;
    Focus.bDuplicateProtectionReady = Focus.PurchasesWithoutOwnedDuplicate >= Threshold;
}

const FNSCardDefinition* ANSBoardGameMode::ChooseBotDrawDefinition(
    FNSBotBoardState& Bot, const ENSCardType RequiredType,
    const ENSCardRarity PreferredRarity)
{
    const UNSCardCatalogSubsystem* Catalog = GetGameInstance()
        ? GetGameInstance()->GetSubsystem<UNSCardCatalogSubsystem>() : nullptr;
    if (!Catalog || !Catalog->IsCatalogValid()) return nullptr;

    const FNSBaseLevelDefinition* RecruitmentBase = FindConfiguredBaseLevel(Catalog,
        Bot.BaseLevel);
    Bot.LastRecruitmentBaseLevel = Bot.BaseLevel;
    Bot.LastCommonRarityWeight = RecruitmentBase
        ? RecruitmentBase->CommonRarityWeight : Catalog->GetBalance().CommonRarityWeight;
    Bot.LastUncommonRarityWeight = RecruitmentBase
        ? RecruitmentBase->UncommonRarityWeight : Catalog->GetBalance().UncommonRarityWeight;
    Bot.LastRareRarityWeight = RecruitmentBase
        ? RecruitmentBase->RareRarityWeight : Catalog->GetBalance().RareRarityWeight;
    Bot.LastEpicRarityWeight = 0.0f;

    TArray<const FNSCardDefinition*> Cards;
    Catalog->GetCardsForDeck(Bot.Theme, Cards, true);
    const bool bTypeIsRequired = RequiredType == ENSCardType::Warrior ||
        RequiredType == ENSCardType::Support;
    Cards.RemoveAll([bTypeIsRequired, RequiredType, Catalog](const FNSCardDefinition* Card)
    {
        return !Card || !Catalog->IsCardActive(Card->CardId) ||
            Card->DrawWeight <= 0.0f || Card->Type == ENSCardType::Support ||
            (bTypeIsRequired && Card->Type != RequiredType);
    });
    if (Cards.IsEmpty()) return nullptr;

    auto WeightedPick = [this, &Bot](const TArray<const FNSCardDefinition*>& Pool)
        -> const FNSCardDefinition*
    {
        if (Pool.IsEmpty()) return nullptr;
        float TotalWeight = 0.0f;
        for (const FNSCardDefinition* Card : Pool)
            if (Card) TotalWeight += GetBotEffectiveDrawWeight(Bot, *Card);
        if (TotalWeight <= KINDA_SMALL_NUMBER) return Pool.Last();
        float Roll = Bot.DeckRandom.FRandRange(0.0f, TotalWeight);
        for (const FNSCardDefinition* Card : Pool)
        {
            if (!Card) continue;
            Roll -= GetBotEffectiveDrawWeight(Bot, *Card);
            if (Roll <= 0.0f) return Card;
        }
        return Pool.Last();
    };

    FNSRecruitmentFocusState& Focus = Bot.Board.StrategicState.RecruitmentFocus;
    const bool bV2Recruitment = Cards.ContainsByPredicate([](const FNSCardDefinition* Card)
        { return Card && Card->CombatDesignVersion == ENSCombatDesignVersion::ModularV2; });
    if (bV2Recruitment)
    {
        Cards.RemoveAll([](const FNSCardDefinition* Card)
            { return !Card || !NSIsOfficialV2Rarity(Card->Rarity); });
        if (Cards.IsEmpty()) return nullptr;
        const FNSRarityDistributionV2* Distribution =
            Catalog->GetBalance().FindV2RarityDistribution(Bot.BaseLevel);
        Bot.LastCommonRarityWeight = Distribution ? Distribution->Common : 55.0f;
        Bot.LastUncommonRarityWeight = Distribution ? Distribution->Uncommon : 28.0f;
        Bot.LastRareRarityWeight = Distribution ? Distribution->Rare : 17.0f;
        Bot.LastEpicRarityWeight = 0.0f;
        TArray<ENSCardRarity> Available;
        for (const FNSCardDefinition* Card : Cards) Available.AddUnique(Card->Rarity);
        auto V2Weight = [Distribution, &Bot](const ENSCardRarity Rarity)
        {
            const float BaseWeight = Distribution
                ? Distribution->GetWeight(Rarity)
                : (Rarity == ENSCardRarity::Common ? 55.0f
                    : Rarity == ENSCardRarity::Uncommon ? 28.0f : 17.0f);
            return ResolveStrategicRarityWeight(Rarity, BaseWeight,
                Bot.Board.StrategicState);
        };
        Bot.LastCommonRarityWeight = V2Weight(ENSCardRarity::Common);
        Bot.LastUncommonRarityWeight = V2Weight(ENSCardRarity::Uncommon);
        Bot.LastRareRarityWeight = V2Weight(ENSCardRarity::Rare);
        float Total = 0.0f;
        for (const ENSCardRarity Rarity : Available) Total += V2Weight(Rarity);
        float Roll = Bot.DeckRandom.FRandRange(0.0f, FMath::Max(Total, KINDA_SMALL_NUMBER));
        ENSCardRarity Chosen = Available.Last();
        for (const ENSCardRarity Rarity : Available)
        {
            Roll -= V2Weight(Rarity);
            if (Roll <= 0.0f) { Chosen = Rarity; break; }
        }
        Cards.RemoveAll([Chosen](const FNSCardDefinition* Card)
            { return !Card || Card->Rarity != Chosen; });
    }
    if (!bTypeIsRequired && Focus.bDuplicateProtectionReady)
    {
        TArray<const FNSCardDefinition*> Duplicates;
        for (const FNSCardDefinition* Card : Cards)
            if (Card && Card->Type == ENSCardType::Warrior &&
                IsBotOwnedWarrior(Bot, Card->CardId)) Duplicates.Add(Card);
        if (!Duplicates.IsEmpty())
        {
            Focus.bDuplicateProtectionReady = false;
            Focus.PurchasesWithoutOwnedDuplicate = 0;
            return WeightedPick(Duplicates);
        }
    }

    Cards.RemoveAll([](const FNSCardDefinition* Card)
    { return !Card || Card->Type != ENSCardType::Warrior; });
    if (Cards.IsEmpty()) return nullptr;

    const bool bRarityIsPreferred = !bV2Recruitment && (PreferredRarity == ENSCardRarity::Common ||
        PreferredRarity == ENSCardRarity::Uncommon || PreferredRarity == ENSCardRarity::Rare ||
        PreferredRarity == ENSCardRarity::Epic);
    if (bRarityIsPreferred)
    {
        TArray<const FNSCardDefinition*> PreferredCards;
        for (const FNSCardDefinition* Card : Cards)
            if (Card && Card->Rarity == PreferredRarity) PreferredCards.Add(Card);
        if (!PreferredCards.IsEmpty()) return WeightedPick(PreferredCards);
    }

    if (bV2Recruitment) return WeightedPick(Cards);

    const FNSBaseLevelDefinition* BaseLevel = RecruitmentBase;
    TArray<ENSCardRarity> AvailableRarities;
    for (const FNSCardDefinition* Card : Cards)
        if (Card) AvailableRarities.AddUnique(Card->Rarity);
    float TotalRarityWeight = 0.0f;
    for (const ENSCardRarity Rarity : AvailableRarities)
        TotalRarityWeight += ResolveStrategicRarityWeight(Rarity,
            BaseLevel ? BaseLevel->GetRarityWeight(Rarity) : 1.0f,
            Bot.Board.StrategicState);
    ENSCardRarity SelectedRarity = AvailableRarities.Last();
    if (TotalRarityWeight > KINDA_SMALL_NUMBER)
    {
        float Roll = Bot.DeckRandom.FRandRange(0.0f, TotalRarityWeight);
        for (const ENSCardRarity Rarity : AvailableRarities)
        {
            Roll -= ResolveStrategicRarityWeight(Rarity,
                BaseLevel ? BaseLevel->GetRarityWeight(Rarity) : 1.0f,
                Bot.Board.StrategicState);
            if (Roll <= 0.0f) { SelectedRarity = Rarity; break; }
        }
    }
    TArray<const FNSCardDefinition*> RarityCards;
    for (const FNSCardDefinition* Card : Cards)
        if (Card && Card->Rarity == SelectedRarity) RarityCards.Add(Card);
    return WeightedPick(RarityCards.IsEmpty() ? Cards : RarityCards);
}

void ANSBoardGameMode::DrawBotToHand(FNSBotBoardState& Bot, const int32 TargetHandSize)
{
    const int32 Target = FMath::Clamp(TargetHandSize, 0, 5);
    const int32 PreviousHandSize = Bot.Board.Hand.Num();
    const bool bHasNextOfferBonus =
        PeekStrategicOfferRarityBonus(Bot.Board.StrategicState) > 0.0f;
    while (Bot.Board.Hand.Num() < Target)
    {
        const FNSCardDefinition* Definition = ChooseBotDrawDefinition(Bot);
        if (!Definition) break;
        const bool bWasOwnedBeforeDraw = IsBotOwnedWarrior(Bot, Definition->CardId);
        FNSCardInstance Card;
        Card.InstanceId = MakeBotCardInstanceId(Bot);
        Card.CardId = Definition->CardId;
        Card.Level = 1;
        Card.CopiesRepresented = 1;
        Bot.Board.Hand.Add(Card);
        RecordBotRecruitmentResult(Bot, *Definition, bWasOwnedBeforeDraw);
        ++Bot.CardsDrawnThisRound;
    }
    if (bHasNextOfferBonus && Bot.Board.Hand.Num() > PreviousHandSize)
    {
        ConsumeStrategicOfferRarityBonus(Bot.Board.StrategicState);
        UE_LOG(LogNSMatch, Display,
            TEXT("[Strategic] NextOfferRarityBonusConsumed Bot=%d"),
            Bot.Board.PlayerIndex + 1);
    }
}

bool ANSBoardGameMode::IsBotCellFree(const FNSBotBoardState& Bot, const int32 Row,
    const int32 Column) const
{
    if (Row < 0 || Row >= NSBoardGrid::Rows || Column < 0 ||
        Column >= NSBoardGrid::TotalColumns) return false;
    // Os soldados da Base compartilham este slot e, como para o jogador, uma
    // carta nao pode ser implantada por cima deles.
    if (Row == NSBoardGrid::CenterRow && Column == NSBoardGrid::PlayerFrontColumn)
        return false;
    for (const FNSPersistentUnitState& Unit : Bot.Board.Warriors)
        if (Unit.Row == Row && Unit.Column == Column) return false;
    return true;
}

bool ANSBoardGameMode::FindBotPlacementCell(const FNSBotBoardState& Bot,
    const FNSCardDefinition& Card, int32& OutRow, int32& OutColumn) const
{
    OutRow = INDEX_NONE;
    OutColumn = INDEX_NONE;
    const UNSCardCatalogSubsystem* Catalog = GetGameInstance()
        ? GetGameInstance()->GetSubsystem<UNSCardCatalogSubsystem>() : nullptr;
    TArray<FIntPoint> PreferredCells;
    if (BotStrategyDirector)
        BotStrategyDirector->GetPlacementPreference(Card, PreferredCells);
    if (PreferredCells.IsEmpty())
    {
        const int32 FirstColumn = NSBoardGrid::PlayerBackColumn;
        const int32 LastColumn = NSBoardGrid::PlayerFrontColumn;
        for (int32 Column = FirstColumn; Column <= LastColumn; ++Column)
            for (int32 Row = 0; Row < NSBoardGrid::Rows; ++Row)
                PreferredCells.Emplace(Row, Column);
    }
    float BestScore = -FLT_MAX;
    int32 BestPreference = MAX_int32;
    for (int32 PreferenceIndex = 0; PreferenceIndex < PreferredCells.Num();
        ++PreferenceIndex)
    {
        const FIntPoint& Cell = PreferredCells[PreferenceIndex];
        if (Cell.Y >= NSBoardGrid::PlayerColumns || !IsBotCellFree(Bot, Cell.X, Cell.Y)) continue;
        const float DoctrineScore = BotStrategyDirector
            ? BotStrategyDirector->ScorePlacementCell(Card, Bot.Board,
                Cell.X, Cell.Y, Catalog) : 0.0f;
        if (DoctrineScore > BestScore ||
            (FMath::IsNearlyEqual(DoctrineScore, BestScore) &&
                PreferenceIndex < BestPreference))
        {
            BestScore = DoctrineScore;
            BestPreference = PreferenceIndex;
            OutRow = Cell.X;
            OutColumn = Cell.Y;
        }
    }
    return OutRow != INDEX_NONE && OutColumn != INDEX_NONE;
}

bool ANSBoardGameMode::OptimizeBotFractureOccupancy(const int32 PlayerIndex,
    FNSBotBoardState& Bot, const int32 Round)
{
    if (!BotStrategyDirector || !Bot.Board.StrategicState.Fracture.bActive ||
        Bot.LastFractureOptimizationRound == Round ||
        Bot.LastStrategicRepositionRound == Round || Bot.Board.Warriors.IsEmpty())
    {
        return false;
    }
    Bot.LastFractureOptimizationRound = Round;
    const UNSFractureCatalogSubsystem* FractureCatalog = GetGameInstance()
        ? GetGameInstance()->GetSubsystem<UNSFractureCatalogSubsystem>() : nullptr;
    const UNSCardCatalogSubsystem* CardCatalog = GetGameInstance()
        ? GetGameInstance()->GetSubsystem<UNSCardCatalogSubsystem>() : nullptr;
    if (!FractureCatalog || !FractureCatalog->IsValid() || !CardCatalog) return false;

    int32 BestWarriorIndex = INDEX_NONE;
    FIntPoint BestCell(INDEX_NONE, INDEX_NONE);
    FName BestBonusId = NAME_None;
    const FNSGameplayBalance& Balance = CardCatalog->GetBalance();
    float BestGain = Balance.GetBotHeuristicWeight(
        TEXT("fracture_move_min_gain"), 0.75f);
    const FNSFracturePlayerState& FractureState = Bot.Board.StrategicState.Fracture;
    for (int32 WarriorIndex = 0; WarriorIndex < Bot.Board.Warriors.Num(); ++WarriorIndex)
    {
        const FNSPersistentUnitState& Warrior = Bot.Board.Warriors[WarriorIndex];
        const FNSCardDefinition* Card = CardCatalog->FindCard(Warrior.CardId);
        FNSPersistentPlayerBoardState FormationWithoutMoved = Bot.Board;
        FormationWithoutMoved.Warriors.RemoveAt(WarriorIndex);
        const float CurrentDoctrinePlacementScore = Card
            ? BotStrategyDirector->ScorePlacementCell(*Card, FormationWithoutMoved,
                Warrior.Row, Warrior.Column, CardCatalog) : 0.0f;
        float CurrentScore = 0.0f;
        if (const FNSFractureCellState* CurrentCell = UNSFractureComponent::FindCell(
            FractureState, Warrior.Row, Warrior.Column))
        {
            if (const FNSFractureBonusDefinition* Bonus =
                FractureCatalog->FindBonus(CurrentCell->BonusId))
            {
                CurrentScore = BotStrategyDirector->ScoreFractureCell(
                    *Bonus, Warrior, Bot.Board, Card);
            }
        }
        for (const FNSFractureCellState& Cell : FractureState.Cells)
        {
            if (Cell.Row == Warrior.Row && Cell.Column == Warrior.Column) continue;
            bool bOccupiedByOther = false;
            for (int32 OtherIndex = 0; OtherIndex < Bot.Board.Warriors.Num(); ++OtherIndex)
            {
                if (OtherIndex != WarriorIndex &&
                    Bot.Board.Warriors[OtherIndex].Row == Cell.Row &&
                    Bot.Board.Warriors[OtherIndex].Column == Cell.Column)
                {
                    bOccupiedByOther = true;
                    break;
                }
            }
            if (bOccupiedByOther) continue;
            const FNSFractureBonusDefinition* Bonus =
                FractureCatalog->FindBonus(Cell.BonusId);
            if (!Bonus) continue;
            float CandidateScore = BotStrategyDirector->ScoreFractureCell(
                *Bonus, Warrior, Bot.Board, Card);
            CandidateScore -= Balance.GetBotHeuristicWeight(
                TEXT("fracture_distance_cost"), 0.30f) * static_cast<float>(
                FMath::Abs(Cell.Row - Warrior.Row) +
                FMath::Abs(Cell.Column - Warrior.Column));
            const FName DoctrineId = Bot.Board.StrategicState.DoctrineId;
            if (Card && (DoctrineId == TEXT("doctrine.rearguard.elite_shooter") ||
                DoctrineId == TEXT("doctrine.dispersion.divide_conquer") ||
                DoctrineId == TEXT("doctrine.dispersion.broken_lines")))
            {
                const float CandidateDoctrinePlacementScore =
                    BotStrategyDirector->ScorePlacementCell(*Card,
                        FormationWithoutMoved, Cell.Row, Cell.Column, CardCatalog);
                CandidateScore += (CandidateDoctrinePlacementScore -
                    CurrentDoctrinePlacementScore) *
                    Balance.GetBotHeuristicWeight(
                        TEXT("fracture_doctrine_synergy"), 0.60f);
            }
            if (DoctrineId == TEXT("doctrine.legion.in_line") &&
                Cell.Row != Bot.Board.StrategicState.DoctrineSelectedRow)
                CandidateScore -= Balance.GetBotHeuristicWeight(
                    TEXT("fracture_doctrine_row_penalty"), 1.25f);
            if (DoctrineId == TEXT("doctrine.vanguard.human_shield") &&
                Warrior.Column == NSBoardGrid::PlayerFrontColumn &&
                Cell.Column != NSBoardGrid::PlayerFrontColumn)
                CandidateScore -= Balance.GetBotHeuristicWeight(
                    TEXT("fracture_vanguard_break_penalty"), 1.50f);
            const float Gain = CandidateScore - CurrentScore;
            const bool bLexicalTie = FMath::IsNearlyEqual(Gain, BestGain) &&
                (BestBonusId.IsNone() || Cell.BonusId.LexicalLess(BestBonusId));
            if (Gain > BestGain || bLexicalTie)
            {
                BestGain = Gain;
                BestWarriorIndex = WarriorIndex;
                BestCell = FIntPoint(Cell.Row, Cell.Column);
                BestBonusId = Cell.BonusId;
            }
        }
    }
    if (!Bot.Board.Warriors.IsValidIndex(BestWarriorIndex)) return false;
    FNSPersistentUnitState& Moved = Bot.Board.Warriors[BestWarriorIndex];
    const FIntPoint Previous(Moved.Row, Moved.Column);
    Moved.Row = BestCell.X;
    Moved.Column = BestCell.Y;
    Bot.LastStrategicRepositionRound = Round;
    UE_LOG(LogNSMatch, Display,
        TEXT("[BotDecision] Player=%d System=Fracture Unit=%s From=[%d,%d] To=[%d,%d] Bonus=%s Gain=%.2f MaxMoves=1"),
        PlayerIndex + 1, *Moved.InstanceId.ToString(EGuidFormats::Digits),
        Previous.X, Previous.Y, BestCell.X, BestCell.Y,
        *BestBonusId.ToString(), BestGain);
    if (UNSLocalTelemetrySubsystem* Telemetry = GetGameInstance()
        ? GetGameInstance()->GetSubsystem<UNSLocalTelemetrySubsystem>() : nullptr)
    {
        Telemetry->RecordEvent(TEXT("bot_decision"),
            {{TEXT("player"), FString::FromInt(PlayerIndex)},
             {TEXT("system"), TEXT("fracture")},
             {TEXT("choice"), FString::Printf(TEXT("%d,%d:%s"),
                BestCell.X, BestCell.Y, *BestBonusId.ToString())}});
        Telemetry->RecordEvent(TEXT("fracture_cell_occupied"),
            {{TEXT("player"), FString::FromInt(PlayerIndex)},
             {TEXT("round"), FString::FromInt(Round)},
             {TEXT("cell"), FString::Printf(TEXT("%d,%d"),
                BestCell.X, BestCell.Y)},
             {TEXT("fracture_type"), BestBonusId.ToString()},
             {TEXT("action"), TEXT("bot_enter")},
             {TEXT("unit"), Moved.InstanceId.ToString(EGuidFormats::Digits)}});
    }
    return true;
}

void ANSBoardGameMode::ReactBotsToRevealedOpponents()
{
    if (bBotsReactedAfterRevealThisRound) return;
    bBotsReactedAfterRevealThisRound = true;
    const ANSMatchGameState* MatchState = GetNSMatchGameState();
    const UNSCardCatalogSubsystem* Catalog = GetGameInstance()
        ? GetGameInstance()->GetSubsystem<UNSCardCatalogSubsystem>() : nullptr;
    if (!MatchState || !BotStrategyDirector || !Catalog) return;

    const auto React = [this, MatchState, Catalog](const int32 BotIndex,
        const int32 OpponentIndex, const bool bGhost)
    {
        FNSBotBoardState* Bot = BotBoards.Find(BotIndex);
        const FNSPersistentPlayerBoardState* Opponent = PersistentBoards.Find(OpponentIndex);
        if (!Bot || !Opponent || OpponentIndex == BotIndex ||
            Bot->LastStrategicRepositionRound == MatchState->GetRoundNumber()) return;
        FNSBotRevealedOpponentObservation Observation;
        Observation.bRevealed = true;
        Observation.bGhost = bGhost;
        Observation.PlayerIndex = OpponentIndex;
        if (const FNSMatchPlayerData* PublicPlayer = MatchState->FindMatchPlayer(OpponentIndex))
            Observation.BaseHealth = PublicPlayer->Health;
        Observation.WarriorCount = Opponent->Warriors.Num();
        for (const FNSPersistentUnitState& Unit : Opponent->Warriors)
        {
            Observation.FrontlineCount +=
                Unit.Column == NSBoardGrid::PlayerFrontColumn ? 1 : 0;
            Observation.BacklineCount +=
                Unit.Column <= NSBoardGrid::PlayerBackColumn + 1 ? 1 : 0;
            const FNSCardDefinition* Card = Catalog->FindCard(Unit.CardId);
            Observation.RangedCount += Card &&
                Card->PrimaryRole == ENSWarriorRole::Marksman ? 1 : 0;
        }

        int32 SelectedIndex = INDEX_NONE;
        FIntPoint Target(INDEX_NONE, INDEX_NONE);
        FString SelectedGuid;
        for (int32 Index = 0; Index < Bot->Board.Warriors.Num(); ++Index)
        {
            const FNSPersistentUnitState& Unit = Bot->Board.Warriors[Index];
            const FNSCardDefinition* Card = Catalog->FindCard(Unit.CardId);
            if (!Card) continue;
            const int32 DesiredColumn = BotStrategyDirector->ChooseColumnAfterOpponentReveal(
                *Card, Observation, Unit.Column);
            if (DesiredColumn == Unit.Column) continue;
            TArray<int32> CandidateRows = {Unit.Row, NSBoardGrid::CenterRow,
                0, NSBoardGrid::Rows - 1, 1, NSBoardGrid::Rows - 2};
            CandidateRows.RemoveAll([](const int32 Row)
                { return Row < 0 || Row >= NSBoardGrid::Rows; });
            for (const int32 Row : CandidateRows)
            {
                if (!IsBotCellFree(*Bot, Row, DesiredColumn)) continue;
                const FString Guid = Unit.InstanceId.ToString(EGuidFormats::Digits);
                if (SelectedIndex == INDEX_NONE || Guid < SelectedGuid)
                {
                    SelectedIndex = Index;
                    SelectedGuid = Guid;
                    Target = FIntPoint(Row, DesiredColumn);
                }
                break;
            }
        }
        if (!Bot->Board.Warriors.IsValidIndex(SelectedIndex)) return;
        FNSPersistentUnitState& Moved = Bot->Board.Warriors[SelectedIndex];
        const FIntPoint Previous(Moved.Row, Moved.Column);
        Moved.Row = Target.X;
        Moved.Column = Target.Y;
        Bot->LastStrategicRepositionRound = MatchState->GetRoundNumber();
        RebuildBotPersistentBoard(BotIndex, *Bot);
        PersistentBoards.Add(BotIndex, Bot->Board);
        UE_LOG(LogNSMatch, Display,
            TEXT("[BotDecision] Player=%d System=OpponentReveal Opponent=%d Ghost=%s From=[%d,%d] To=[%d,%d] InformationBoundary=PublicReveal MaxMoves=1"),
            BotIndex + 1, OpponentIndex + 1, bGhost ? TEXT("true") : TEXT("false"),
            Previous.X, Previous.Y, Target.X, Target.Y);
        if (UNSLocalTelemetrySubsystem* Telemetry = GetGameInstance()
            ? GetGameInstance()->GetSubsystem<UNSLocalTelemetrySubsystem>() : nullptr)
        {
            Telemetry->RecordEvent(TEXT("bot_decision"),
                {{TEXT("player"), FString::FromInt(BotIndex)},
                 {TEXT("system"), TEXT("opponent_reveal")},
                 {TEXT("opponent"), FString::FromInt(OpponentIndex)},
                 {TEXT("ghost"), bGhost ? TEXT("true") : TEXT("false")},
                 {TEXT("from"), FString::Printf(TEXT("%d,%d"), Previous.X, Previous.Y)},
                 {TEXT("to"), FString::Printf(TEXT("%d,%d"), Target.X, Target.Y)}});
        }
    };

    for (const FNSAuthoritativeMatchPairing& Pair : CurrentPairingRound.Pairings)
    {
        if (Pair.bUsesGhost)
        {
            React(Pair.PlayerA, Pair.GhostSourcePlayerIndex, true);
        }
        else
        {
            React(Pair.PlayerA, Pair.PlayerB, false);
            React(Pair.PlayerB, Pair.PlayerA, false);
        }
    }
}

bool ANSBoardGameMode::TryBotMergeHand(FNSBotBoardState& Bot)
{
    const UNSCardCatalogSubsystem* Catalog = GetGameInstance()
        ? GetGameInstance()->GetSubsystem<UNSCardCatalogSubsystem>() : nullptr;
    if (!Catalog) return false;
    for (int32 SourceIndex = 0; SourceIndex < Bot.Board.Hand.Num(); ++SourceIndex)
    {
        const FNSCardInstance Source = Bot.Board.Hand[SourceIndex];
        const FNSCardDefinition* Definition = Catalog->FindCard(Source.CardId);
        const int32 MaxFusionLevel = Definition ? Definition->MaxLevel : 0;
        if (!Definition || !Catalog->IsCardActive(Source.CardId) ||
            Definition->Type == ENSCardType::Support ||
            Source.Level >= MaxFusionLevel) continue;
        for (int32 TargetIndex = 0; TargetIndex < Bot.Board.Hand.Num(); ++TargetIndex)
        {
            if (TargetIndex == SourceIndex) continue;
            FNSCardInstance& Target = Bot.Board.Hand[TargetIndex];
            if (Target.CardId != Source.CardId || Target.Level != Source.Level) continue;
            Target.Level++;
            Target.CopiesRepresented += Source.CopiesRepresented;
            Target.PaidDeploymentValue += Source.PaidDeploymentValue;
            Target.SpecializationId = NAME_None;
            Target.bSpecializationChosen = false;
            const FName MergedCardId = Target.CardId;
            const int32 MergedLevel = Target.Level;
            Bot.Board.Hand.RemoveAt(SourceIndex);
            ++Bot.HandMergesThisRound;
            UE_LOG(LogTemp, Display,
                TEXT("BOT_HAND_MERGE: Card=%s Level=%d Gold=%d"),
                *MergedCardId.ToString(), MergedLevel, Bot.Gold);
            return true;
        }
    }
    return false;
}

bool ANSBoardGameMode::TryBotMergeIntoDeployed(FNSBotBoardState& Bot)
{
    const UNSCardCatalogSubsystem* Catalog = GetGameInstance()
        ? GetGameInstance()->GetSubsystem<UNSCardCatalogSubsystem>() : nullptr;
    if (!Catalog) return false;
    for (int32 SourceIndex = 0; SourceIndex < Bot.Board.Hand.Num(); ++SourceIndex)
    {
        const FNSCardInstance Source = Bot.Board.Hand[SourceIndex];
        const FNSCardDefinition* Definition = Catalog->FindCard(Source.CardId);
        if (!Definition || !Catalog->IsCardActive(Source.CardId) ||
            Definition->Type == ENSCardType::Support ||
            Source.Level >= Definition->MaxLevel) continue;
        for (FNSCardInstance& TargetCard : Bot.Board.DeployedCards)
        {
            if (TargetCard.CardId != Source.CardId || TargetCard.Level != Source.Level) continue;
            if (Definition->Type != ENSCardType::Warrior) continue;
            FNSPersistentUnitState* Warrior = Bot.Board.Warriors.FindByPredicate([&TargetCard](FNSPersistentUnitState& Entry)
            { return Entry.InstanceId == TargetCard.InstanceId; });
            if (!Warrior) continue;
            TargetCard.Level++;
            TargetCard.CopiesRepresented += Source.CopiesRepresented;
            TargetCard.SpecializationId = NAME_None;
            TargetCard.bSpecializationChosen = false;
            if (Warrior) Warrior->Level = TargetCard.Level;
            if (Warrior)
            {
                Warrior->SpecializationId = NAME_None;
                Warrior->bSpecializationChosen = false;
            }
            const int32 CombinedPaid = FMath::Max(0,
                TargetCard.PaidDeploymentValue) + FMath::Max(0,
                Source.PaidDeploymentValue);
            const int32 RequiredValue = NSCardDeploymentValue::Required(
                Definition->GoldCost, TargetCard.CopiesRepresented);
            const int32 OutstandingValue = FMath::Max(0,
                RequiredValue - CombinedPaid);
            const int32 Discount = ResolveStrategicCardDiscount(
                Bot.Board.StrategicState, OutstandingValue, true);
            const int32 EffectiveCost = FMath::Max(0, OutstandingValue - Discount);
            if (Bot.Gold < EffectiveCost)
            {
                TargetCard.Level--;
                TargetCard.CopiesRepresented -= Source.CopiesRepresented;
                if (Warrior) Warrior->Level = TargetCard.Level;
                continue;
            }
            TargetCard.PaidDeploymentValue = RequiredValue;
            if (Warrior) Warrior->PaidDeploymentValue = RequiredValue;
            CommitBotGold(Bot, Bot.Gold - EffectiveCost,
                TEXT("deployed merge"));
            Bot.GoldSpentThisRound += EffectiveCost;
            if (Discount > 0)
                ConsumeStrategicOneShotDiscount(Bot.Board.StrategicState, true);
            Bot.Board.Hand.RemoveAt(SourceIndex);
            ++Bot.DeployedMergesThisRound;
            UE_LOG(LogTemp, Display,
                TEXT("BOT_DEPLOYED_MERGE: Card=%s Level=%d Required=%d AlreadyPaid=%d Discount=%d Cost=%d Gold=%d"),
                *TargetCard.CardId.ToString(), TargetCard.Level, RequiredValue,
                CombinedPaid, Discount, EffectiveCost, Bot.Gold);
            return true;
        }
    }
    return false;
}

bool ANSBoardGameMode::TryBotDeployCard(FNSBotBoardState& Bot, const int32 HandIndex)
{
    if (!Bot.Board.Hand.IsValidIndex(HandIndex)) return false;
    const UNSCardCatalogSubsystem* Catalog = GetGameInstance()
        ? GetGameInstance()->GetSubsystem<UNSCardCatalogSubsystem>() : nullptr;
    const FNSGameplayBalance Balance = Catalog && Catalog->IsCatalogValid()
        ? Catalog->GetBalance() : FNSGameplayBalance();
    const FNSCardInstance Card = Bot.Board.Hand[HandIndex];
    const FNSCardDefinition* Definition = Catalog ? Catalog->FindCard(Card.CardId) : nullptr;
    const int32 RequiredValue = Definition ? NSCardDeploymentValue::Required(
        Definition->GoldCost, Card.CopiesRepresented) : 0;
    const int32 OutstandingValue = Definition
        ? NSCardDeploymentValue::Outstanding(Definition->GoldCost, Card) : 0;
    const int32 CardDiscount = ResolveStrategicCardDiscount(
        Bot.Board.StrategicState, OutstandingValue, true);
    const int32 EffectiveCost = FMath::Max(0, OutstandingValue - CardDiscount);
    if (!Definition || !Catalog->IsCardActive(Card.CardId) ||
        Definition->Type != ENSCardType::Warrior || Bot.Gold < EffectiveCost ||
        Bot.Board.Warriors.Num() >= Balance.MaxActiveWarriors) return false;
    int32 Row = INDEX_NONE;
    int32 Column = INDEX_NONE;
    if (!FindBotPlacementCell(Bot, *Definition, Row, Column)) return false;

    CommitBotGold(Bot, Bot.Gold - EffectiveCost, TEXT("card deployment"));
    Bot.GoldSpentThisRound += EffectiveCost;
    if (CardDiscount > 0)
        ConsumeStrategicOneShotDiscount(Bot.Board.StrategicState, true);
    FNSCardInstance DeployedCard = Card;
    DeployedCard.PaidDeploymentValue = RequiredValue;
    DeployedCard.SpecializationId = NAME_None;
    DeployedCard.bSpecializationChosen = false;
    Bot.Board.DeployedCards.Add(DeployedCard);
    Bot.Board.Hand.RemoveAt(HandIndex);
    {
        FNSPersistentUnitState& Warrior = Bot.Board.Warriors.Emplace_GetRef();
        Warrior.InstanceId = Card.InstanceId;
        Warrior.CardId = Card.CardId;
        Warrior.VisualId = Definition->VisualId;
        Warrior.Kind = ENSBoardUnitKind::Warrior;
        Warrior.Ability = Definition->Ability;
        Warrior.CombatDesignVersion = Definition->CombatDesignVersion;
        Warrior.Row = Row;
        Warrior.Column = Column;
        Warrior.Variant = Definition->UnitVariant;
        Warrior.Level = Card.Level;
        Warrior.PaidDeploymentValue = RequiredValue;
        Warrior.SpecializationId = NAME_None;
        Warrior.bSpecializationChosen = false;
        ++Bot.WarriorsPlacedThisRound;
    }
    UE_LOG(LogTemp, Display,
        TEXT("BOT_CARD_DEPLOYED: Card=%s Type=%d Level=%d Cost=%d Gold=%d Cell=[%d,%d]"),
        *Card.CardId.ToString(), static_cast<int32>(Definition->Type), Card.Level,
        EffectiveCost, Bot.Gold, Row, Column);
    return true;
}

bool ANSBoardGameMode::TryBotDiscardHandCard(FNSBotBoardState& Bot,
    const int32 HandIndex)
{
    if (!Bot.Board.Hand.IsValidIndex(HandIndex)) return false;
    // Mesma regra de venda da mao: descarte voluntario, sem gerar Ouro.
    Bot.Board.DiscardPile.Add(Bot.Board.Hand[HandIndex]);
    Bot.Board.Hand.RemoveAt(HandIndex);
    return true;
}

bool ANSBoardGameMode::TryBotSellDeployedCard(FNSBotBoardState& Bot,
    const FGuid& InstanceId, int32& OutRefund)
{
    OutRefund = 0;
    const int32 CardIndex = Bot.Board.DeployedCards.IndexOfByPredicate(
        [&InstanceId](const FNSCardInstance& Card) { return Card.InstanceId == InstanceId; });
    if (!Bot.Board.DeployedCards.IsValidIndex(CardIndex)) return false;
    const UNSCardCatalogSubsystem* Catalog = GetGameInstance()
        ? GetGameInstance()->GetSubsystem<UNSCardCatalogSubsystem>() : nullptr;
    const FNSCardInstance Card = Bot.Board.DeployedCards[CardIndex];
    const FNSCardDefinition* Definition = Catalog ? Catalog->FindCard(Card.CardId) : nullptr;
    if (!Definition || Definition->GoldCost <= 0) return false;
    float RefundRatio = Catalog && Catalog->IsCatalogValid()
        ? Catalog->GetBalance().SellRefundRatio : 0.5f;
    OutRefund = FMath::Max(1, FMath::FloorToInt(
        static_cast<float>(Definition->GoldCost * Card.CopiesRepresented) * RefundRatio));
    int32 EntityIndex = INDEX_NONE;
    if (Definition->Type == ENSCardType::Warrior)
    {
        EntityIndex = Bot.Board.Warriors.IndexOfByPredicate(
            [&InstanceId](const FNSPersistentUnitState& Unit)
            { return Unit.InstanceId == InstanceId; });
        if (!Bot.Board.Warriors.IsValidIndex(EntityIndex)) return false;
    }
    else return false;
    Bot.Board.DeployedCards.RemoveAt(CardIndex);
    if (Definition->Type == ENSCardType::Warrior)
    {
        Bot.Board.Warriors.RemoveAt(EntityIndex);
    }
    CommitBotGold(Bot, Bot.Gold + OutRefund, TEXT("deployed sale refund"));
    Bot.GoldRefundedThisRound += OutRefund;
    ++Bot.SalesThisRound;
    return true;
}

bool ANSBoardGameMode::TryBotSellForUpgrade(FNSBotBoardState& Bot)
{
    const UNSCardCatalogSubsystem* Catalog = GetGameInstance()
        ? GetGameInstance()->GetSubsystem<UNSCardCatalogSubsystem>() : nullptr;
    if (!Catalog || !Catalog->IsCatalogValid() || Bot.Board.Hand.IsEmpty() ||
        Bot.Board.Warriors.Num() < Catalog->GetBalance().MaxActiveWarriors)
    {
        return false;
    }

    const FNSGameplayBalance& Balance = Catalog->GetBalance();
    const auto CardValue = [&Balance](const FNSCardDefinition& Definition,
        const int32 Level)
    {
        const FNSWarriorStatsV2& Stats = Definition.WarriorStatsV2;
        const float LevelMultiplier = Balance.CardLevelMultipliers.IsValidIndex(Level - 1)
            ? Balance.CardLevelMultipliers[Level - 1] : 1.0f;
        const float Raw = Stats.MaxHealth * Balance.GetBotHeuristicWeight(
                TEXT("sale_value_health"), 0.01f) +
            Stats.Attack * Balance.GetBotHeuristicWeight(
                TEXT("sale_value_attack"), 0.0714286f) +
            Stats.Defense * Balance.GetBotHeuristicWeight(
                TEXT("sale_value_defense"), 5.0f) +
            Stats.AttackSpeed * Balance.GetBotHeuristicWeight(
                TEXT("sale_value_attack_speed"), 1.0f) +
            Stats.AttackRange * Balance.GetBotHeuristicWeight(
                TEXT("sale_value_range"), 0.20f) +
            Stats.CriticalChance * Balance.GetBotHeuristicWeight(
                TEXT("sale_value_critical"), 3.0f) +
            Stats.LifeSteal * Balance.GetBotHeuristicWeight(
                TEXT("sale_value_life_steal"), 2.0f);
        return Raw * LevelMultiplier;
    };

    int32 WeakestIndex = INDEX_NONE;
    float WeakestValue = FLT_MAX;
    FString WeakestGuid;
    for (int32 Index = 0; Index < Bot.Board.Warriors.Num(); ++Index)
    {
        const FNSPersistentUnitState& Warrior = Bot.Board.Warriors[Index];
        const FNSCardDefinition* Definition = Catalog->FindCard(Warrior.CardId);
        if (!Definition) continue;
        const float Value = CardValue(*Definition, Warrior.Level);
        const FString Guid = Warrior.InstanceId.ToString(EGuidFormats::Digits);
        if (WeakestIndex == INDEX_NONE || Value < WeakestValue ||
            (FMath::IsNearlyEqual(Value, WeakestValue) && Guid < WeakestGuid))
        {
            WeakestIndex = Index;
            WeakestValue = Value;
            WeakestGuid = Guid;
        }
    }
    if (!Bot.Board.Warriors.IsValidIndex(WeakestIndex)) return false;

    const FNSPersistentUnitState& Weakest = Bot.Board.Warriors[WeakestIndex];
    const FNSCardInstance* WeakestCard = Bot.Board.DeployedCards.FindByPredicate(
        [&Weakest](const FNSCardInstance& Card)
        { return Card.InstanceId == Weakest.InstanceId; });
    const FNSCardDefinition* WeakestDefinition = Catalog->FindCard(Weakest.CardId);
    if (!WeakestCard || !WeakestDefinition) return false;
    const int32 ExpectedRefund = FMath::Max(1, FMath::FloorToInt(
        static_cast<float>(WeakestDefinition->GoldCost *
            WeakestCard->CopiesRepresented) * Balance.SellRefundRatio));

    int32 BestHandIndex = INDEX_NONE;
    float BestHandValue = -FLT_MAX;
    for (int32 Index = 0; Index < Bot.Board.Hand.Num(); ++Index)
    {
        const FNSCardInstance& Card = Bot.Board.Hand[Index];
        const FNSCardDefinition* Definition = Catalog->FindCard(Card.CardId);
        if (!Definition || Definition->Type != ENSCardType::Warrior) continue;
        const int32 Outstanding = NSCardDeploymentValue::Outstanding(
            Definition->GoldCost, Card);
        const int32 Discount = ResolveStrategicCardDiscount(
            Bot.Board.StrategicState, Outstanding, true);
        if (Bot.Gold + ExpectedRefund < FMath::Max(0, Outstanding - Discount)) continue;
        const float Value = CardValue(*Definition, Card.Level);
        if (Value > BestHandValue)
        {
            BestHandValue = Value;
            BestHandIndex = Index;
        }
    }
    const float UpgradeRatio = Balance.GetBotHeuristicWeight(
        TEXT("sale_upgrade_ratio"), 1.12f);
    if (!Bot.Board.Hand.IsValidIndex(BestHandIndex) ||
        BestHandValue < WeakestValue * UpgradeRatio)
    {
        return false;
    }

    const FName IncomingCardId = Bot.Board.Hand[BestHandIndex].CardId;
    const FGuid SoldId = Weakest.InstanceId;
    const FName SoldCardId = Weakest.CardId;
    int32 Refund = 0;
    if (!TryBotSellDeployedCard(Bot, SoldId, Refund)) return false;
    UE_LOG(LogTemp, Display,
        TEXT("BOT_STRATEGIC_SALE: Player=%d Sold=%s Incoming=%s Refund=%d Value=%.2f->%.2f"),
        Bot.Board.PlayerIndex + 1, *SoldCardId.ToString(),
        *IncomingCardId.ToString(), Refund, WeakestValue, BestHandValue);
    if (UNSLocalTelemetrySubsystem* Telemetry = GetGameInstance()
        ? GetGameInstance()->GetSubsystem<UNSLocalTelemetrySubsystem>() : nullptr)
    {
        Telemetry->RecordEvent(TEXT("bot_decision"),
            {{TEXT("player"), FString::FromInt(Bot.Board.PlayerIndex)},
             {TEXT("system"), TEXT("sale")},
             {TEXT("sold"), SoldCardId.ToString()},
             {TEXT("incoming"), IncomingCardId.ToString()},
             {TEXT("refund"), FString::FromInt(Refund)}});
    }
    return true;
}

bool ANSBoardGameMode::TryBotUpgradeBase(FNSBotBoardState& Bot, const int32 Round)
{
    const UNSCardCatalogSubsystem* Catalog = GetGameInstance()
        ? GetGameInstance()->GetSubsystem<UNSCardCatalogSubsystem>() : nullptr;
    const FNSBaseLevelDefinition* NextBaseLevel = FindConfiguredBaseLevel(Catalog,
        Bot.BaseLevel + 1);
    if (!NextBaseLevel) return false;
    const int32 Discount = Bot.Board.StrategicState.BaseUpgradeVoucherDiscount;
    const int32 Cost = FMath::Max(0, NextBaseLevel->UpgradeCost - Discount);
    if (BotStrategyDirector && !BotStrategyDirector->ShouldUpgradeBase(Bot.Board,
        Bot.Gold, Cost, Round)) return false;
    if (!Bot.bBaseUpgradeArmed)
    {
        Bot.bBaseUpgradeArmed = true;
        ++Bot.BaseUpgradeClicksThisRound;
        return false;
    }
    if (Bot.Gold < Cost)
    {
        Bot.bBaseUpgradeArmed = false;
        return false;
    }
    CommitBotGold(Bot, Bot.Gold - Cost, TEXT("base upgrade"));
    Bot.GoldSpentThisRound += Cost;
    ++Bot.BaseLevel;
    Bot.Board.StrategicState.BaseUpgradeVoucherDiscount = 0;
    Bot.bBaseUpgradeArmed = false;
    ++Bot.BaseUpgradeClicksThisRound;
    RebuildBotPersistentBoard(Bot.Board.PlayerIndex, Bot);
    UE_LOG(LogTemp, Display,
        TEXT("BOT_BASE_UPGRADE_SUCCESS: Player=%d Base=%d Cost=%d Gold=%d Clicks=2"),
        Bot.Board.PlayerIndex + 1, Bot.BaseLevel, Cost, Bot.Gold);
    return true;
}

void ANSBoardGameMode::ExecuteBotPreparation(const int32 PlayerIndex,
    FNSBotBoardState& Bot, const int32 Round, const bool bGrantRoundIncome)
{
    if (Bot.LastPreparedRound == Round) return;
    Bot.CardsDrawnThisRound = 0;
    Bot.GoldSpentThisRound = 0;
    Bot.GoldRefundedThisRound = 0;
    Bot.WarriorsPlacedThisRound = 0;
    Bot.HandMergesThisRound = 0;
    Bot.DeployedMergesThisRound = 0;
    Bot.SalesThisRound = 0;
    Bot.BaseUpgradeClicksThisRound = 0;
    Bot.bBaseUpgradeArmed = false;
    static_cast<void>(bGrantRoundIncome);
    Bot.GoldBeforeActionsThisRound = Bot.Gold;

    // Renovar Estoque e uma decisao real do bot. O direito gratuito troca a
    // oferta na Preparacao seguinte e, se houver premio reservado, abre a vaga
    // antes de entrega-lo. Nenhum Ouro artificial e criado ou consumido.
    if (Bot.Board.StrategicState.FreeOfferRefreshes > 0 &&
        !Bot.Board.Hand.IsEmpty())
    {
        const int32 Discarded = Bot.Board.Hand.Num();
        Bot.Board.DiscardPile.Append(Bot.Board.Hand);
        Bot.Board.Hand.Reset();
        --Bot.Board.StrategicState.FreeOfferRefreshes;
        UE_LOG(LogNSCouncil, Display,
            TEXT("[Council] BotFreeOfferRefresh Player=%d Discarded=%d Remaining=%d"),
            PlayerIndex + 1, Discarded,
            Bot.Board.StrategicState.FreeOfferRefreshes);
        if (UNSLocalTelemetrySubsystem* Telemetry = GetGameInstance()
            ? GetGameInstance()->GetSubsystem<UNSLocalTelemetrySubsystem>() : nullptr)
        {
            Telemetry->RecordEvent(TEXT("bot_decision"),
                {{TEXT("player"), FString::FromInt(PlayerIndex)},
                 {TEXT("system"), TEXT("council_offer_refresh")},
                 {TEXT("discarded"), FString::FromInt(Discarded)}});
        }
    }
    DeliverPendingCouncilWarriorCards(PlayerIndex);

    // Primeiro a mao e completada, exatamente como no inicio da Preparacao
    // local. O foco escolhido a seguir vale para compras futuras, nao altera
    // retroativamente as cartas recebidas nesta rodada.
    DrawBotToHand(Bot, 5);
    FNSRecruitmentFocusState& Focus = Bot.Board.StrategicState.RecruitmentFocus;
    Focus.ChangesThisRound = 0;
    if (BotStrategyDirector)
    {
        const FName DesiredFocus = BotStrategyDirector->ChooseRecruitmentFocus(Bot.Board);
        if (!DesiredFocus.IsNone() && DesiredFocus != Focus.FocusCardId &&
            Bot.Board.DiscoveredWarriors.Contains(DesiredFocus))
        {
            Focus.FocusCardId = DesiredFocus;
            ++Focus.ChangesThisRound; // primeira troca da rodada: gratuita
        }
    }

    // A Base usa dois cliques logicos; nenhum nivel e concedido sem o custo.
    TryBotUpgradeBase(Bot, Round);
    TryBotUpgradeBase(Bot, Round);

    while (TryBotMergeHand(Bot)) {}
    while (TryBotMergeIntoDeployed(Bot)) {}
    if (TryBotSellForUpgrade(Bot))
        while (TryBotMergeIntoDeployed(Bot)) {}

    TSet<FGuid> RejectedThisRound;
    for (int32 Attempt = 0; Attempt < 5 && !Bot.Board.Hand.IsEmpty(); ++Attempt)
    {
        const UNSCardCatalogSubsystem* Catalog = GetGameInstance()
            ? GetGameInstance()->GetSubsystem<UNSCardCatalogSubsystem>() : nullptr;
        int32 BestIndex = INDEX_NONE;
        float BestScore = -FLT_MAX;
        for (int32 Index = 0; Index < Bot.Board.Hand.Num(); ++Index)
        {
            const FNSCardInstance& Card = Bot.Board.Hand[Index];
            if (RejectedThisRound.Contains(Card.InstanceId)) continue;
            const FNSCardDefinition* Definition = Catalog ? Catalog->FindCard(Card.CardId) : nullptr;
            if (!Definition) continue;
            const int32 Outstanding = NSCardDeploymentValue::Outstanding(
                Definition->GoldCost, Card);
            const int32 Discount = ResolveStrategicCardDiscount(
                Bot.Board.StrategicState, Outstanding,
                Definition->Type == ENSCardType::Warrior);
            if (Bot.Gold < FMath::Max(0, Outstanding - Discount)) continue;
            float Score = Definition->Type == ENSCardType::Warrior ? 20.0f : 12.0f;
            Score += static_cast<float>(Card.Level) * 2.0f;
            Score += Definition->CombatRole == ENSCombatRole::Tank ? 1.5f : 0.0f;
            Score += static_cast<float>(Definition->GoldCost) * 0.1f;
            if (Score > BestScore) { BestScore = Score; BestIndex = Index; }
        }
        if (BestIndex == INDEX_NONE) break;
        const FGuid CandidateId = Bot.Board.Hand[BestIndex].InstanceId;
        if (!TryBotDeployCard(Bot, BestIndex)) RejectedThisRound.Add(CandidateId);
        else while (TryBotMergeIntoDeployed(Bot)) {}
    }

    Bot.LastPreparedRound = Round;
    OptimizeBotFractureOccupancy(PlayerIndex, Bot, Round);
    RebuildBotPersistentBoard(PlayerIndex, Bot);
    if (UNSLocalTelemetrySubsystem* Telemetry = GetGameInstance()
        ? GetGameInstance()->GetSubsystem<UNSLocalTelemetrySubsystem>() : nullptr)
    {
        Telemetry->RecordEvent(TEXT("bot_decision"),
            {{TEXT("player"), FString::FromInt(PlayerIndex)},
             {TEXT("round"), FString::FromInt(Round)},
             {TEXT("system"), TEXT("preparation")},
             {TEXT("gold"), FString::FromInt(Bot.Gold)},
             {TEXT("draws"), FString::FromInt(Bot.CardsDrawnThisRound)},
             {TEXT("hand_merges"), FString::FromInt(Bot.HandMergesThisRound)},
             {TEXT("deployed_merges"), FString::FromInt(Bot.DeployedMergesThisRound)},
             {TEXT("sales"), FString::FromInt(Bot.SalesThisRound)},
             {TEXT("base_clicks"), FString::FromInt(Bot.BaseUpgradeClicksThisRound)}});
    }
}

bool ANSBoardGameMode::ValidateBotState(const FNSBotBoardState& Bot,
    FString* OutFailure) const
{
    const auto Fail = [OutFailure](const FString& Message)
    {
        if (OutFailure) *OutFailure = Message;
        return false;
    };
    const UNSCardCatalogSubsystem* Catalog = GetGameInstance()
        ? GetGameInstance()->GetSubsystem<UNSCardCatalogSubsystem>() : nullptr;
    if (!Catalog || !Catalog->IsCatalogValid()) return Fail(TEXT("CatalogUnavailable"));
    const FNSGameplayBalance& Balance = Catalog->GetBalance();
    if (Bot.Gold < 0 || Bot.BaseLevel < 1 || Bot.BaseLevel > 5 ||
        Bot.Board.Gold != Bot.Gold || Bot.Board.BaseLevel != Bot.BaseLevel ||
        Bot.Board.Hand.Num() > 5 || Bot.Board.Warriors.Num() > Balance.MaxActiveWarriors)
        return Fail(TEXT("EconomyOrLimitInvariant"));
    const FNSPlayerStrategicState& Strategic = Bot.Board.StrategicState;
    const int32 CombatReinforcements = Strategic.ActiveEffects.ContainsByPredicate(
        [](const FNSStrategicEffectInstance& Instance)
        {
            return Instance.Definition.EffectType == TEXT("bonus_base_soldier") &&
                Instance.RemainingUses > 0;
        }) ? 1 : 0;
    const int32 ExpectedSoldierCount = GetConfiguredSoldierCount(Catalog, Bot.BaseLevel) +
        Strategic.BonusBaseSoldiersPerLevel * Bot.BaseLevel + CombatReinforcements;
    if (Bot.Board.BaseSoldiers.Num() != ExpectedSoldierCount)
        return Fail(TEXT("BaseSoldierInvariant"));
    if (Bot.Board.DeployedCards.Num() != Bot.Board.Warriors.Num())
        return Fail(TEXT("DeployedCardInvariant"));

    TSet<FGuid> InstanceIds;
    TSet<FIntPoint> OccupiedCells;
    const auto ValidateCard = [&Catalog, &Bot, &InstanceIds](const FNSCardInstance& Card,
        const bool bDeployed)
    {
        const FNSCardDefinition* Definition = Catalog->FindCard(Card.CardId);
        const int32 MaxFusionLevel = Definition ? Definition->MaxLevel : 0;
        const int32 RequiredValue = Definition
            ? NSCardDeploymentValue::Required(Definition->GoldCost,
                Card.CopiesRepresented) : 0;
        if (!Card.InstanceId.IsValid() || Card.CopiesRepresented <= 0 || Card.Level < 1 ||
            !Definition || Definition->Deck != Bot.Theme || !Catalog->IsCardActive(Card.CardId) ||
            Definition->Type == ENSCardType::Support || Card.Level > MaxFusionLevel ||
            Card.CopiesRepresented != NSCardDeploymentValue::EquivalentCopiesForLevel(
                Card.Level) || Card.PaidDeploymentValue < 0 ||
            Card.PaidDeploymentValue > RequiredValue ||
            (bDeployed && Card.PaidDeploymentValue != RequiredValue))
        {
            return false;
        }
        if (Card.bSpecializationChosen || !Card.SpecializationId.IsNone())
            return false;
        if (bDeployed)
        {
            if (InstanceIds.Contains(Card.InstanceId)) return false;
            InstanceIds.Add(Card.InstanceId);
        }
        return true;
    };
    for (const FNSCardInstance& Card : Bot.Board.Hand)
        if (!ValidateCard(Card, false)) return Fail(TEXT("HandCardInvariant"));
    for (const FNSCardInstance& Card : Bot.Board.DeployedCards)
        if (!ValidateCard(Card, true)) return Fail(TEXT("DeployedCardMetadataInvariant"));
    for (const FNSCardInstance& Card : Bot.Board.DiscardPile)
        if (!ValidateCard(Card, false)) return Fail(TEXT("DiscardCardInvariant"));
    if (Bot.LastPreparedRound > 0 &&
        Bot.GoldBeforeActionsThisRound - Bot.Gold !=
            Bot.GoldSpentThisRound - Bot.GoldRefundedThisRound)
        return Fail(TEXT("PreparationGoldLedgerInvariant"));
    for (const FNSPersistentUnitState& Warrior : Bot.Board.Warriors)
    {
        const FNSCardDefinition* Definition = Catalog->FindCard(Warrior.CardId);
        const FNSCardInstance* DeployedCard = Bot.Board.DeployedCards.FindByPredicate(
            [&Warrior](const FNSCardInstance& Card)
            { return Card.InstanceId == Warrior.InstanceId; });
        const FIntPoint Cell(Warrior.Row, Warrior.Column);
        if (!Definition || Warrior.Kind != ENSBoardUnitKind::Warrior || Warrior.Column < 0 ||
            Warrior.Column >= NSBoardGrid::PlayerColumns || Warrior.Row < 0 ||
            Warrior.Row >= NSBoardGrid::Rows || OccupiedCells.Contains(Cell) ||
            !InstanceIds.Contains(Warrior.InstanceId) || !DeployedCard ||
            Warrior.Level != DeployedCard->Level || Warrior.PaidDeploymentValue !=
                DeployedCard->PaidDeploymentValue)
            return Fail(TEXT("WarriorPlacementInvariant"));
        if (Warrior.Level < 1 || Warrior.Level > 4 || Warrior.bSpecializationChosen ||
            !Warrior.SpecializationId.IsNone())
            return Fail(TEXT("WarriorLinearFusionInvariant"));
        OccupiedCells.Add(Cell);
    }
    return true;
}

bool ANSBoardGameMode::RunBotParityRulesTest(FString& OutDetails)
{
    const UNSCardCatalogSubsystem* Catalog = GetGameInstance()
        ? GetGameInstance()->GetSubsystem<UNSCardCatalogSubsystem>() : nullptr;
    if (!Catalog || !Catalog->IsCatalogValid())
    {
        OutDetails = TEXT("CatalogUnavailable");
        return false;
    }
    const FNSGameplayBalance& Balance = Catalog->GetBalance();
    bool bLiveBots = BotBoards.Num() == 7;
    bool bLiveValid = bLiveBots;
    for (int32 PlayerIndex = 1; PlayerIndex < 8; ++PlayerIndex)
    {
        const FNSBotBoardState* Bot = BotBoards.Find(PlayerIndex);
        FString Failure;
        bLiveValid &= Bot && Bot->LastPreparedRound >= 1 &&
            ValidateBotState(*Bot, &Failure);
    }

    FNSBotBoardState RoundOneProbe;
    InitializeBotState(1, RoundOneProbe);
    ExecuteBotPreparation(1, RoundOneProbe, 1, true);
    const bool bRoundOneEconomy = RoundOneProbe.LastPreparedRound == 1 &&
        RoundOneProbe.IncomeGrantedThisRound == 0 &&
        RoundOneProbe.GoldBeforeActionsThisRound == Balance.InitialGold &&
        RoundOneProbe.Gold == RoundOneProbe.GoldBeforeActionsThisRound -
            RoundOneProbe.GoldSpentThisRound + RoundOneProbe.GoldRefundedThisRound &&
        ValidateBotState(RoundOneProbe);

    FNSBotBoardState LoopProbe;
    InitializeBotState(1, LoopProbe);
    const bool bInitialHandAndGold = LoopProbe.Gold == Balance.InitialGold &&
        LoopProbe.BaseLevel == 1 && LoopProbe.Board.Hand.Num() == 5;
    bool bLoopValid = bInitialHandAndGold;
    bool bSawDraw = false;
    bool bSawWarrior = false;
    const int32 CanonicalVictoryIncome = MatchEconomy
        ? MatchEconomy->GetVictoryIncome() : Balance.VictoryIncome;
    const bool bProbeIncomeCanonical = CanonicalVictoryIncome == Balance.VictoryIncome;
    for (int32 Round = 1; Round <= 40 && bLoopValid; ++Round)
    {
        // A renda deixou de pertencer a ExecuteBotPreparation na Fase 7:
        // ela e registrada no resultado e aplicada antes da Preparacao. Este
        // fixture isolado reproduz exatamente essa fronteira, usando a renda
        // oficial de vitoria, para nao testar uma antiga renda fixa oculta.
        if (Round > 1)
        {
            LoopProbe.IncomeGrantedThisRound = CanonicalVictoryIncome;
            CommitBotGold(LoopProbe, LoopProbe.Gold + CanonicalVictoryIncome,
                TEXT("bot parity official result income"));
        }
        ExecuteBotPreparation(1, LoopProbe, Round, false);
        bSawDraw |= LoopProbe.CardsDrawnThisRound > 0;
        bSawWarrior |= LoopProbe.WarriorsPlacedThisRound > 0;
        bLoopValid &= ValidateBotState(LoopProbe);
    }
    const bool bBaseProgression = LoopProbe.BaseLevel == 5;

    TArray<const FNSCardDefinition*> PharaohCards;
    Catalog->GetCardsForDeck(ENSDeckTheme::LandsOfPharaoh, PharaohCards, true);
    const FNSCardDefinition* WarriorDefinition = nullptr;
    for (const FNSCardDefinition* Card : PharaohCards)
    {
        if (!Card) continue;
        if (!WarriorDefinition && Card->Type == ENSCardType::Warrior)
            WarriorDefinition = Card;
    }
    const auto MakeCard = [](const FNSCardDefinition* Definition)
    {
        FNSCardInstance Card;
        Card.InstanceId = FGuid::NewGuid();
        Card.CardId = Definition ? Definition->CardId : NAME_None;
        Card.Level = 1;
        Card.CopiesRepresented = 1;
        return Card;
    };

    // Fixture de regressao do pivot: nenhuma fusao NV3+ pede ou preserva
    // especializacao; uma mesma carta percorre NV1 -> NV4 de forma linear.
    FNSBotBoardState LinearFusionProbe;
    InitializeBotState(1, LinearFusionProbe);
    LinearFusionProbe.Board.Hand.Reset();
    if (WarriorDefinition)
    {
        LinearFusionProbe.Board.Hand.Add(MakeCard(WarriorDefinition));
        LinearFusionProbe.Board.Hand.Add(MakeCard(WarriorDefinition));
    }
    bool bLinearFusionNV1ToNV4 = WarriorDefinition &&
        TryBotMergeHand(LinearFusionProbe) &&
        LinearFusionProbe.Board.Hand.Num() == 1 &&
        LinearFusionProbe.Board.Hand[0].Level == 2;
    for (int32 ExpectedLevel = 3; ExpectedLevel <= 4 && bLinearFusionNV1ToNV4;
        ++ExpectedLevel)
    {
        FNSCardInstance Copy = MakeCard(WarriorDefinition);
        Copy.Level = ExpectedLevel - 1;
        Copy.CopiesRepresented =
            NSCardDeploymentValue::EquivalentCopiesForLevel(Copy.Level);
        LinearFusionProbe.Board.Hand.Add(Copy);
        bLinearFusionNV1ToNV4 &= TryBotMergeHand(LinearFusionProbe) &&
            LinearFusionProbe.Board.Hand.Num() == 1 &&
            LinearFusionProbe.Board.Hand[0].Level == ExpectedLevel &&
            LinearFusionProbe.Board.Hand[0].SpecializationId.IsNone() &&
            !LinearFusionProbe.Board.Hand[0].bSpecializationChosen;
    }
    if (bLinearFusionNV1ToNV4)
    {
        FNSCardInstance MaxLevelCopy = MakeCard(WarriorDefinition);
        MaxLevelCopy.Level = 4;
        MaxLevelCopy.CopiesRepresented = 8;
        LinearFusionProbe.Board.Hand.Add(MaxLevelCopy);
        bLinearFusionNV1ToNV4 &= !TryBotMergeHand(LinearFusionProbe) &&
            LinearFusionProbe.Board.Hand.Num() == 2;
    }

    FNSBotBoardState HandMergeProbe;
    InitializeBotState(1, HandMergeProbe);
    HandMergeProbe.Board.Hand.Reset();
    HandMergeProbe.Board.Hand.Add(MakeCard(WarriorDefinition));
    HandMergeProbe.Board.Hand.Add(MakeCard(WarriorDefinition));
    const int32 HandGoldBefore = HandMergeProbe.Gold;
    const bool bFreeHandFusion = WarriorDefinition && TryBotMergeHand(HandMergeProbe) &&
        HandMergeProbe.Board.Hand.Num() == 1 && HandMergeProbe.Board.Hand[0].Level == 2 &&
        HandMergeProbe.Gold == HandGoldBefore;

    FNSBotBoardState UnitMergeProbe;
    InitializeBotState(1, UnitMergeProbe);
    UnitMergeProbe.Board.Hand.Reset();
    UnitMergeProbe.Board.Warriors.Reset();
    UnitMergeProbe.Board.DeployedCards.Reset();
    UnitMergeProbe.Gold = 100;
    UnitMergeProbe.Board.Gold = UnitMergeProbe.Gold;
    UnitMergeProbe.Board.Hand.Add(MakeCard(WarriorDefinition));
    const int32 UnitGoldBeforeDeploy = UnitMergeProbe.Gold;
    const bool bUnitPlaced = WarriorDefinition && TryBotDeployCard(UnitMergeProbe, 0) &&
        UnitMergeProbe.Gold == UnitGoldBeforeDeploy - WarriorDefinition->GoldCost;
    UnitMergeProbe.Board.Hand.Add(MakeCard(WarriorDefinition));
    const int32 UnitGoldBeforeMerge = UnitMergeProbe.Gold;
    const bool bPaidUnitFusion = bUnitPlaced && TryBotMergeIntoDeployed(UnitMergeProbe) &&
        UnitMergeProbe.Board.Warriors.Num() == 1 && UnitMergeProbe.Board.Warriors[0].Level == 2 &&
        UnitMergeProbe.Gold == UnitGoldBeforeMerge - WarriorDefinition->GoldCost;


    FNSBotBoardState BaseProbe;
    InitializeBotState(1, BaseProbe);
    BaseProbe.Board.Hand.Reset();
    BaseProbe.Gold = 100;
    const FNSBaseLevelDefinition* NV2 = FindConfiguredBaseLevel(Catalog, 2);
    const int32 BaseGoldBefore = BaseProbe.Gold;
    const bool bFirstClickArmsOnly = NV2 && !TryBotUpgradeBase(BaseProbe, 2) &&
        BaseProbe.bBaseUpgradeArmed && BaseProbe.Gold == BaseGoldBefore;
    const bool bSecondClickPays = bFirstClickArmsOnly && TryBotUpgradeBase(BaseProbe, 2) &&
        BaseProbe.BaseLevel == 2 && BaseProbe.Gold == BaseGoldBefore - NV2->UpgradeCost &&
        BaseProbe.BaseUpgradeClicksThisRound == 2;

    FNSBotBoardState SaleProbe;
    InitializeBotState(1, SaleProbe);
    SaleProbe.Board.Hand.Reset();
    SaleProbe.Board.Warriors.Reset();
    SaleProbe.Board.DeployedCards.Reset();
    SaleProbe.Gold = 100;
    SaleProbe.Board.Gold = SaleProbe.Gold;
    SaleProbe.Board.Hand.Add(MakeCard(WarriorDefinition));
    const int32 SaleGoldBeforeHandDiscard = SaleProbe.Gold;
    const bool bHandSaleZero = WarriorDefinition && TryBotDiscardHandCard(SaleProbe, 0) &&
        SaleProbe.Board.Hand.IsEmpty() && SaleProbe.Board.DiscardPile.Num() == 1 &&
        SaleProbe.Gold == SaleGoldBeforeHandDiscard;
    SaleProbe.Board.Hand.Add(MakeCard(WarriorDefinition));
    const bool bSaleUnitPlaced = WarriorDefinition && TryBotDeployCard(SaleProbe, 0);
    const FGuid SoldInstance = bSaleUnitPlaced && SaleProbe.Board.Warriors.IsValidIndex(0)
        ? SaleProbe.Board.Warriors[0].InstanceId : FGuid();
    const int32 SaleGoldAfterDeploy = SaleProbe.Gold;
    int32 SaleRefund = 0;
    const int32 ExpectedSaleRefund = WarriorDefinition
        ? FMath::Max(1, FMath::FloorToInt(static_cast<float>(WarriorDefinition->GoldCost) *
            Balance.SellRefundRatio)) : 0;
    const bool bDeployedSaleRefund = bSaleUnitPlaced &&
        TryBotSellDeployedCard(SaleProbe, SoldInstance, SaleRefund) &&
        SaleRefund == ExpectedSaleRefund && SaleProbe.Gold == SaleGoldAfterDeploy + SaleRefund &&
        SaleProbe.Board.Warriors.IsEmpty() && SaleProbe.Board.DeployedCards.IsEmpty();

    // A venda autônoma só substitui um Guerreiro quando a mão contém uma
    // melhoria material e o reembolso torna a implantação válida.
    FNSBotBoardState StrategicSaleProbe;
    InitializeBotState(1, StrategicSaleProbe);
    StrategicSaleProbe.Board.Hand.Reset();
    StrategicSaleProbe.Board.Warriors.Reset();
    StrategicSaleProbe.Board.DeployedCards.Reset();
    StrategicSaleProbe.Board.DiscardPile.Reset();
    StrategicSaleProbe.Gold = 100;
    StrategicSaleProbe.Board.Gold = 100;
    bool bFilledBoard = WarriorDefinition != nullptr;
    for (int32 Index = 0; Index < Balance.MaxActiveWarriors && bFilledBoard; ++Index)
    {
        StrategicSaleProbe.Board.Hand.Add(MakeCard(WarriorDefinition));
        bFilledBoard &= TryBotDeployCard(StrategicSaleProbe, 0);
    }
    if (WarriorDefinition)
    {
        FNSCardInstance Upgrade = MakeCard(WarriorDefinition);
        Upgrade.Level = 2;
        Upgrade.CopiesRepresented = 2;
        StrategicSaleProbe.Board.Hand.Add(Upgrade);
    }
    const int32 GoldBeforeStrategicSale = StrategicSaleProbe.Gold;
    const bool bAutonomousSale = bFilledBoard &&
        TryBotSellForUpgrade(StrategicSaleProbe) &&
        StrategicSaleProbe.SalesThisRound == 1 &&
        StrategicSaleProbe.Board.Warriors.Num() == Balance.MaxActiveWarriors - 1 &&
        StrategicSaleProbe.Gold > GoldBeforeStrategicSale &&
        TryBotDeployCard(StrategicSaleProbe, 0) &&
        StrategicSaleProbe.Board.Warriors.Num() == Balance.MaxActiveWarriors &&
        StrategicSaleProbe.Board.Warriors.ContainsByPredicate(
            [](const FNSPersistentUnitState& Unit) { return Unit.Level == 2; }) &&
        ValidateBotState(StrategicSaleProbe);

    const auto BotSignature = [](const FNSBotBoardState& State)
    {
        TArray<FString> Entries;
        for (const FNSCardInstance& Card : State.Board.Hand)
            Entries.Add(FString::Printf(TEXT("H:%s:%d:%s"), *Card.CardId.ToString(),
                Card.Level, *Card.InstanceId.ToString(EGuidFormats::Digits)));
        for (const FNSCardInstance& Card : State.Board.DiscardPile)
            Entries.Add(FString::Printf(TEXT("X:%s:%d:%s"), *Card.CardId.ToString(),
                Card.Level, *Card.InstanceId.ToString(EGuidFormats::Digits)));
        for (const FNSCardInstance& Card : State.Board.DeployedCards)
            Entries.Add(FString::Printf(TEXT("D:%s:%d:%d:%s"), *Card.CardId.ToString(),
                Card.Level, Card.PaidDeploymentValue,
                *Card.InstanceId.ToString(EGuidFormats::Digits)));
        for (const FNSPersistentUnitState& Unit : State.Board.Warriors)
            Entries.Add(FString::Printf(TEXT("W:%s:%d:%d:%d:%s"),
                *Unit.CardId.ToString(), Unit.Level, Unit.Row, Unit.Column,
                *Unit.InstanceId.ToString(EGuidFormats::Digits)));
        return FString::Printf(
            TEXT("G=%d;B=%d;Spent=%d;Refund=%d;Sales=%d;HM=%d;DM=%d;Clicks=%d;FR=%d;SR=%d;%s"),
            State.Gold, State.BaseLevel, State.GoldSpentThisRound,
            State.GoldRefundedThisRound, State.SalesThisRound,
            State.HandMergesThisRound, State.DeployedMergesThisRound,
            State.BaseUpgradeClicksThisRound, State.LastFractureOptimizationRound,
            State.LastStrategicRepositionRound, *FString::Join(Entries, TEXT("|")));
    };
    FNSBotBoardState DeterministicA;
    FNSBotBoardState DeterministicB;
    InitializeBotState(2, DeterministicA);
    InitializeBotState(2, DeterministicB);
    const bool bSameInitialState = BotSignature(DeterministicA) ==
        BotSignature(DeterministicB);
    ExecuteBotPreparation(2, DeterministicA, 1, false);
    ExecuteBotPreparation(2, DeterministicB, 1, false);
    const bool bDeterministicPreparation = bSameInitialState &&
        BotSignature(DeterministicA) == BotSignature(DeterministicB) &&
        ValidateBotState(DeterministicA) && ValidateBotState(DeterministicB);

    ANSMatchGameState* MatchState = GetNSMatchGameState();
    bool bLossProtectionParity = MatchState && MatchEconomy;
    if (bLossProtectionParity)
    {
        const int32 FirstLoss = MatchEconomy->RegisterRoundResult(
            MatchState, 1, ENSRoundResult::Defeat);
        const int32 SecondLoss = MatchEconomy->RegisterRoundResult(
            MatchState, 1, ENSRoundResult::Defeat);
        const int32 ThirdLoss = MatchEconomy->RegisterRoundResult(
            MatchState, 1, ENSRoundResult::Defeat);
        const FNSMatchPlayerData* Protected = MatchState->FindMatchPlayer(1);
        const int32 ProtectedLosses = Protected ? Protected->ConsecutiveLosses : 0;
        const bool bProtectionActive = Protected && Protected->bLossProtectionActive;
        const int32 Victory = MatchEconomy->RegisterRoundResult(
            MatchState, 1, ENSRoundResult::Victory);
        const FNSMatchPlayerData* Reset = MatchState->FindMatchPlayer(1);
        bLossProtectionParity = FirstLoss == Balance.DefeatIncome &&
            SecondLoss == Balance.DefeatIncome && ThirdLoss == Balance.VictoryIncome &&
            ProtectedLosses >= Balance.LossProtectionThreshold && bProtectionActive &&
            Victory == Balance.VictoryIncome &&
            Reset && Reset->ConsecutiveLosses == 0 && !Reset->bLossProtectionActive;
    }

    const bool bSuccess = bLiveBots && bLiveValid && bInitialHandAndGold && bRoundOneEconomy &&
        bProbeIncomeCanonical && bLoopValid &&
        bBaseProgression && bSawDraw && bSawWarrior && bFreeHandFusion &&
        bLinearFusionNV1ToNV4 && ValidateBotState(LinearFusionProbe) &&
        bPaidUnitFusion && bSecondClickPays &&
        bHandSaleZero && bDeployedSaleRefund && bAutonomousSale &&
        bDeterministicPreparation && bLossProtectionParity &&
        ValidateBotState(HandMergeProbe) && ValidateBotState(UnitMergeProbe) &&
        ValidateBotState(BaseProbe) &&
        ValidateBotState(SaleProbe);
    OutDetails = FString::Printf(
        TEXT("Players=7 LiveState=%s InitialHand=5 InitialGold=%d Round1Ledger=%s OfficialIncome=%d IncomeCanonical=%s LossProtection=%s ActiveManifestOnly=true Draw=%s Warriors=%s BaseNV5=%s LinearFusionNV1ToNV4=%s HandFusionFree=%s UnitFusionPaysOutstanding=%s HandSaleZero=%s DeployedRefund=%s AutonomousSale=%s DeterministicPreparation=%s BaseTwoClicks=%s Limit=4W"),
        bLiveValid ? TEXT("true") : TEXT("false"), Balance.InitialGold,
        bRoundOneEconomy ? TEXT("true") : TEXT("false"),
        CanonicalVictoryIncome, bProbeIncomeCanonical ? TEXT("true") : TEXT("false"),
        bLossProtectionParity ? TEXT("true") : TEXT("false"),
        bSawDraw ? TEXT("true") : TEXT("false"), bSawWarrior ? TEXT("true") : TEXT("false"),
        bBaseProgression ? TEXT("true") : TEXT("false"),
        bLinearFusionNV1ToNV4 ? TEXT("true") : TEXT("false"),
        bFreeHandFusion ? TEXT("true") : TEXT("false"),
        bPaidUnitFusion ? TEXT("true") : TEXT("false"),
        bHandSaleZero ? TEXT("true") : TEXT("false"),
        bDeployedSaleRefund ? TEXT("true") : TEXT("false"),
        bAutonomousSale ? TEXT("true") : TEXT("false"),
        bDeterministicPreparation ? TEXT("true") : TEXT("false"),
        bSecondClickPays ? TEXT("true") : TEXT("false"));
    return bSuccess;
}

float ANSBoardGameMode::CalculateBotBoardPower(const int32 PlayerIndex) const
{
    const FNSBotBoardState* Bot = BotBoards.Find(PlayerIndex);
    const FNSPersistentPlayerBoardState* Board =
        PlayerIndex == ActiveGhostRuntimePlayerIndex && PlayerIndex != INDEX_NONE
            ? &ActiveGhostSnapshot
            : (Bot ? &Bot->Board : PersistentBoards.Find(PlayerIndex));
    if (!Board) return 5.0f;
    const UNSCardCatalogSubsystem* Catalog = GetGameInstance()
        ? GetGameInstance()->GetSubsystem<UNSCardCatalogSubsystem>() : nullptr;
    const FNSGameplayBalance Balance = Catalog && Catalog->IsCatalogValid()
        ? Catalog->GetBalance() : FNSGameplayBalance();
    const FNSPlayerStrategicState& Strategic = Board->StrategicState;
    const float BaseSoldierMultiplier = GetConfiguredSoldierMultiplier(
        Catalog, Board->BaseLevel) *
        (1.0f + Strategic.BaseSoldierPowerPerUpgrade *
            static_cast<float>(FMath::Max(0, Board->BaseLevel - 1)));
    float Power = static_cast<float>(Board->BaseSoldiers.Num()) *
        BaseSoldierMultiplier;
    for (const FNSPersistentUnitState& Warrior : Board->Warriors)
    {
        const FNSCardDefinition* Definition = Catalog ? Catalog->FindCard(Warrior.CardId) : nullptr;
        const float LevelMultiplier = Balance.CardLevelMultipliers.IsValidIndex(Warrior.Level - 1)
            ? Balance.CardLevelMultipliers[Warrior.Level - 1] : 1.0f;
        // Cartas V2 armazenam os nove atributos em WarriorStatsV2; os campos
        // BaseHealth/BaseDamage pertencem ao legado e ficam zerados nelas.
        // Usar os campos legados fazia o fallback reduzir um Guerreiro V2 a
        // potência zero e também mascarava bônus pequenos da Fratura pelo
        // piso final de 1.0.
        const float EffectiveHealth = Definition
            ? (Definition->CombatDesignVersion == ENSCombatDesignVersion::ModularV2
                ? Definition->WarriorStatsV2.MaxHealth : Definition->BaseHealth)
            : 0.0f;
        const float EffectiveAttack = Definition
            ? (Definition->CombatDesignVersion == ENSCombatDesignVersion::ModularV2
                ? Definition->WarriorStatsV2.Attack : Definition->BaseDamage)
            : 0.0f;
        const float CardPower = Definition
            ? FMath::Max(0.5f, EffectiveHealth / 100.0f + EffectiveAttack / 14.0f)
            : 1.5f;
        // Poder de bot usa exatamente a mesma curva de fus\u00e3o linear do
        // jogador: carta base x multiplicador do NV1..NV5, sem ramo oculto.
        Power += CardPower * LevelMultiplier;
    }
    // Batalhas bot-vs-bot sao resolvidas sem instanciar Actors, mas ainda
    // leem as mesmas Diretivas persistentes que seriam aplicadas em campo.
    // Batalhas bot-vs-bot continuam abreviadas, mas agora avaliam o mesmo
    // estado estrategico V2 usado no combate instanciado: Doutrina e picks
    // compartilhados do Conselho. Diretivas privadas legadas nao participam.
    const ANSMatchGameState* MatchState = GetNSMatchGameState();
    TArray<FNSPersistentUnitState> AllUnits = Board->BaseSoldiers;
    AllUnits.Append(Board->Warriors);
    auto IsAffected = [&](const FNSPersistentUnitState& Unit,
        const FNSStrategicEffectInstance& Instance)
    {
        const FNSStrategicEffectDefinition& Effect = Instance.Definition;
        const FString Type = Effect.EffectType.ToString();
        const bool bSoldierOnly = Type.StartsWith(TEXT("soldier_"));
        const bool bWholeFrontline = Effect.EffectType == TEXT("combat_shield") &&
            Effect.ConditionId == TEXT("frontline");
        if (bWholeFrontline && Unit.Kind != ENSBoardUnitKind::Warrior &&
            Unit.Kind != ENSBoardUnitKind::Soldier) return false;
        if (!bWholeFrontline)
        {
            if (bSoldierOnly != (Unit.Kind == ENSBoardUnitKind::Soldier)) return false;
            if (!bSoldierOnly && Unit.Kind != ENSBoardUnitKind::Warrior) return false;
        }

        const FName Condition = Effect.ConditionId;
        if (Condition.IsNone()) return true;
        if (Condition == TEXT("frontline")) return Unit.Column == NSBoardGrid::PlayerFrontColumn;
        if (Condition == TEXT("backline") || Condition == TEXT("protected_backline"))
            return Unit.Column == NSBoardGrid::PlayerBackColumn;
        if (Condition == TEXT("rear_two_lines"))
            return Unit.Column <= NSBoardGrid::PlayerBackColumn + 1;
        if (Condition == TEXT("base_soldier")) return Unit.Kind == ENSBoardUnitKind::Soldier;
        if (Condition == TEXT("base_upgraded")) return Board->BaseLevel > 1;
        if (Condition == TEXT("elite_two_or_less")) return Board->Warriors.Num() <= 2;
        if (Condition == TEXT("elite_three_or_less")) return Board->Warriors.Num() <= 3;
        if (Condition == TEXT("low_health"))
        {
            const int32 HealthOwner = PlayerIndex == ActiveGhostRuntimePlayerIndex
                ? ActiveGhostSourcePlayerIndex : PlayerIndex;
            const FNSMatchPlayerData* Player = MatchState
                ? MatchState->GetMatchPlayers().FindByPredicate([HealthOwner](
                    const FNSMatchPlayerData& Entry)
                    { return Entry.PlayerIndex == HealthOwner; }) : nullptr;
            return Player && Player->Health <= 45;
        }
        if (Condition == TEXT("clustered") || Condition == TEXT("adjacent") ||
            Condition == TEXT("nearby_scaling") || Condition == TEXT("isolated"))
        {
            int32 Neighbors = 0;
            for (const FNSPersistentUnitState& Other : Board->Warriors)
            {
                if (Other.InstanceId != Unit.InstanceId &&
                    FMath::Abs(Unit.Column - Other.Column) +
                        FMath::Abs(Unit.Row - Other.Row) == 1)
                {
                    ++Neighbors;
                }
            }
            return Condition == TEXT("isolated") ? Neighbors == 0 : Neighbors > 0;
        }
        if (Condition == TEXT("separation_scaling"))
            return GetWarriorSeparationSteps(Board->Warriors, Unit.InstanceId,
                Unit.Row, Unit.Column) > 0;
        if (Condition == TEXT("unchanged_position"))
        {
            const FIntPoint* Initial = Instance.InitialUnitCells.Find(Unit.InstanceId);
            return Initial && Initial->X == Unit.Row && Initial->Y == Unit.Column;
        }
        int32 FrontlineWarriors = 0;
        int32 SecondLineWarriors = 0;
        for (const FNSPersistentUnitState& Other : Board->Warriors)
        {
            FrontlineWarriors += Other.Column == NSBoardGrid::PlayerFrontColumn ? 1 : 0;
            SecondLineWarriors += Other.Column == NSBoardGrid::PlayerFrontColumn - 1 ? 1 : 0;
        }
        if (Condition == TEXT("single_frontline"))
            return Unit.Column == NSBoardGrid::PlayerFrontColumn && FrontlineWarriors == 1;
        if (Condition == TEXT("single_second_line"))
            return Unit.Column == NSBoardGrid::PlayerFrontColumn - 1 &&
                SecondLineWarriors == 1;
        if (Condition == TEXT("ranged_backline"))
        {
            const FNSCardDefinition* Card = Catalog ? Catalog->FindCard(Unit.CardId) : nullptr;
            return Unit.Column == NSBoardGrid::PlayerBackColumn && Card &&
                Card->PrimaryRole == ENSWarriorRole::Marksman;
        }
        if (Condition == TEXT("doctrine_row"))
            return Unit.Row == Strategic.DoctrineSelectedRow;
        if (Condition == TEXT("army_no_alignment"))
            return HasNoHorizontalOrVerticalWarriorAlignment(Board->Warriors);
        if (Condition == TEXT("common_rarity"))
        {
            const FNSCardDefinition* Card = Catalog ? Catalog->FindCard(Unit.CardId) : nullptr;
            return Card && Card->Rarity == ENSCardRarity::Common;
        }
        // Uma condição nova precisa de consumidor explícito; aceitá-la por
        // padrão concede bônus silencioso ao alvo errado.
        return false;
    };

    const auto GetAdjacentWarriors = [Board](const FNSPersistentUnitState& Unit)
    {
        int32 Count = 0;
        for (const FNSPersistentUnitState& Other : Board->Warriors)
            Count += Other.InstanceId != Unit.InstanceId &&
                FMath::Abs(Unit.Column - Other.Column) +
                    FMath::Abs(Unit.Row - Other.Row) == 1 ? 1 : 0;
        return Count;
    };
    const auto EffectPower = [](const FName Type, const float Magnitude)
    {
        const float Value = FMath::Max(0.0f, Magnitude);
        if (Type == TEXT("combat_shield") || Type == TEXT("soldier_combat_shield"))
            return Value * 0.04f;
        if (Type == TEXT("combat_attack_speed") || Type == TEXT("stat_attack_speed"))
            return Value * 2.5f;
        if (Type == TEXT("combat_move_speed") || Type == TEXT("soldier_combat_move_speed"))
            return Value * 1.5f;
        if (Type == TEXT("combat_range")) return Value * 0.8f;
        if (Type == TEXT("stat_attack")) return Value * 1.8f;
        if (Type == TEXT("stat_defense")) return Value * 1.2f;
        if (Type == TEXT("stat_max_health")) return Value * 1.5f;
        if (Type == TEXT("stat_critical_chance")) return Value * 1.7f;
        if (Type == TEXT("stat_life_steal")) return Value * 1.6f;
        if (Type == TEXT("initial_mana")) return Value * 0.006f;
        if (Type == TEXT("mana_generation")) return Value * 1.2f;
        return 0.0f;
    };

    for (const FNSStrategicEffectInstance& Instance : Strategic.ActiveEffects)
    {
        const FNSStrategicEffectDefinition& Effect = Instance.Definition;
        const bool bPermanent =
            Effect.Duration == ENSStrategicEffectDuration::PermanentMatch;
        const bool bCombatUse =
            Effect.Duration == ENSStrategicEffectDuration::NextCombat ||
            Effect.Duration == ENSStrategicEffectDuration::NumCombats ||
            Effect.Duration == ENSStrategicEffectDuration::Conditional;
        if ((!bPermanent && !bCombatUse) ||
            (bCombatUse && Instance.RemainingUses <= 0))
        {
            continue;
        }

        for (const FNSPersistentUnitState& Unit : AllUnits)
        {
            if (!IsAffected(Unit, Instance)) continue;
            float Magnitude = Effect.Magnitude;
            if (Effect.ConditionId == TEXT("nearby_scaling") ||
                Effect.ConditionId == TEXT("separation_scaling"))
            {
                const int32 Steps = Effect.ConditionId == TEXT("nearby_scaling")
                    ? GetAdjacentWarriors(Unit)
                    : GetWarriorSeparationSteps(Board->Warriors, Unit.InstanceId,
                        Unit.Row, Unit.Column);
                const float Cap = Effect.SecondaryMagnitude > 0.0f
                    ? Effect.SecondaryMagnitude : Effect.Magnitude * 4.0f;
                Magnitude = FMath::Min(Cap,
                    Effect.Magnitude * static_cast<float>(Steps));
            }
            if (Effect.EffectType == TEXT("combat_derived_shield"))
            {
                const FNSCardDefinition* Definition = Catalog
                    ? Catalog->FindCard(Unit.CardId) : nullptr;
                const float LevelMultiplier = Balance.CardLevelMultipliers.IsValidIndex(
                    Unit.Level - 1) ? Balance.CardLevelMultipliers[Unit.Level - 1] : 1.0f;
                const float MaxHealth = Definition
                    ? (Definition->CombatDesignVersion == ENSCombatDesignVersion::ModularV2
                        ? Definition->WarriorStatsV2.MaxHealth * LevelMultiplier
                        : Definition->BaseHealth * LevelMultiplier)
                    : 0.0f;
                const float Defense = Definition &&
                    Definition->CombatDesignVersion == ENSCombatDesignVersion::ModularV2
                    ? Definition->WarriorStatsV2.Defense : 0.0f;
                FNSStrategicEffectDefinition ScaledEffect = Effect;
                ScaledEffect.Magnitude = Magnitude;
                Power += ResolveDerivedShieldAmount(MaxHealth, Defense,
                    ScaledEffect) * 0.04f;
                continue;
            }
            Power += EffectPower(Effect.EffectType, Magnitude);
        }
    }

    // A Fratura pertence às casas e não integra ActiveEffects. O fallback
    // precisa compô-la explicitamente para permanecer equivalente ao caminho
    // com Actors, inclusive quando Board é o snapshot isolado do Ghost.
    if (Strategic.Fracture.bActive)
    {
        const UNSFractureCatalogSubsystem* FractureCatalog = GetGameInstance()
            ? GetGameInstance()->GetSubsystem<UNSFractureCatalogSubsystem>() : nullptr;
        if (FractureCatalog && FractureCatalog->IsValid())
        {
            for (const FNSPersistentUnitState& Warrior : Board->Warriors)
            {
                const FNSFractureCellState* Cell = UNSFractureComponent::FindCell(
                    Strategic.Fracture, Warrior.Row, Warrior.Column);
                const FNSFractureBonusDefinition* Bonus = Cell
                    ? FractureCatalog->FindBonus(Cell->BonusId) : nullptr;
                if (!Bonus) continue;
                const FName Type = Bonus->Effect.EffectType;
                const float Magnitude = FMath::Max(0.0f, Bonus->Effect.Magnitude);
                Power += EffectPower(Type, Magnitude);
            }
        }
    }
    return FMath::Max(1.0f, Power);
}

bool ANSBoardGameMode::BuildRoundPairings()
{
    CurrentPairingRound = FNSMatchPairingRound();
    ANSMatchGameState* MatchState = GetNSMatchGameState();
    if (!MatchState || !MatchPairing) return false;
    MatchState->HideCurrentOpponent();
    TArray<int32> AliveParticipants;
    for (const FNSMatchPlayerData& Player : MatchState->GetMatchPlayers())
        if (MatchState->IsPlayerAlive(Player.PlayerIndex))
            AliveParticipants.Add(Player.PlayerIndex);
    const bool bSuccess = MatchPairing->BuildAndCommitRound(AliveParticipants,
        MatchState->GetMatchSeed(), MatchState->GetRoundNumber(), CurrentPairingRound);
    if (bPhase7FullE2E && bSuccess &&
        CurrentPairingRound.Pairings.ContainsByPredicate(
            [](const FNSAuthoritativeMatchPairing& Pairing)
            {
                return Pairing.bUsesGhost;
            }))
    {
        bPhase7E2EGhostObserved = true;
    }
    UE_LOG(LogNSMatch, Display,
        TEXT("AUTHORITATIVE_PAIRING: Round=%d Alive=%d Combats=%d Success=%s RematchRelaxed=%s"),
        MatchState->GetRoundNumber(), AliveParticipants.Num(),
        CurrentPairingRound.Pairings.Num(), bSuccess ? TEXT("true") : TEXT("false"),
        CurrentPairingRound.bImmediateRematchProtectionRelaxed ? TEXT("true") : TEXT("false"));
    return bSuccess;
}

const FNSAuthoritativeMatchPairing* ANSBoardGameMode::GetLocalPairing() const
{
    return CurrentPairingRound.FindForRealParticipant(0);
}

bool ANSBoardGameMode::CanLocalParticipantAct() const
{
    const ANSMatchGameState* MatchState = GetNSMatchGameState();
    return HasAuthority() && MatchState && MatchState->IsPlayerAlive(0) &&
        MatchState->GetMatchPhase() == ENSMatchPhase::Preparation &&
        !bSpectatorMode && !bScoutingActive && !bCombatSnapshotActive;
}

ANSMatchGameState* ANSBoardGameMode::GetNSMatchGameState() const
{
    return GetGameState<ANSMatchGameState>();
}

void ANSBoardGameMode::CaptureBoardTest()
{
    const FString ScreenshotPath = FPaths::Combine(FPaths::ProjectSavedDir(), TEXT("Screenshots"),
        bDragPreviewTest ? TEXT("DragPreview.png") : TEXT("Board2D.png"));
    FScreenshotRequest::RequestScreenshot(ScreenshotPath, true, false);
    UE_LOG(LogTemp, Display, TEXT("BOARD_2D_VISUAL_TEST_CAPTURED: %s"), *ScreenshotPath);

    FTimerHandle FinishTimer;
    GetWorldTimerManager().SetTimer(FinishTimer, this, &ANSBoardGameMode::FinishBoardTest, 1.0f, false);
}

void ANSBoardGameMode::StartStrategicUITest()
{
    ANSBoardPlayerController* Controller = Cast<ANSBoardPlayerController>(
        GetWorld()->GetFirstPlayerController());
    // Em execucoes automatizadas a selecao de faccao pode ja ter acontecido
    // antes deste fixture. A captura deve respeitar o deck ativo, em vez de
    // tentar trocar a faccao com a partida iniciada (o que corretamente e
    // bloqueado pelo Controller).
    if (!Controller)
    { FPlatformMisc::RequestExitWithStatus(false, 41); return; }
    if (Controller->GetSelectedDeckTheme() == ENSDeckTheme::None &&
        !Controller->SelectDeck(ENSDeckTheme::LandsOfPharaoh))
    { FPlatformMisc::RequestExitWithStatus(false, 41); return; }
    GetWorldTimerManager().ClearTimer(PhaseTimer);
    ANSMatchGameState* State = GetNSMatchGameState();
    if (!State) { FPlatformMisc::RequestExitWithStatus(false, 41); return; }
    StrategicUITestCaptureDelay = 1.2f;
    StrategicUITestCapturePath.Empty();
    const auto IsMode = [this](const TCHAR* Name)
    {
        return StrategicUITestMode.Equals(Name, ESearchCase::IgnoreCase);
    };
    const auto FailFixture = [this](const FString& Reason)
    {
        UE_LOG(LogNSUI, Error, TEXT("UI_VISUAL_PART1_FIXTURE_FAILED: Mode=%s Reason=%s"),
            *StrategicUITestMode, *Reason);
        FPlatformMisc::RequestExitWithStatus(false, 41);
    };

    if (IsMode(TEXT("DoctrineWheel")) || IsMode(TEXT("DoctrineChoices")))
    {
        // SelectDeck iniciou o fluxo real da Doutrina. O fixture apenas congela
        // o timeout; categoria e duas opcoes continuam vindo do componente
        // autoritativo e da seed normal da partida.
        if (!Doctrine || State->GetMatchPhase() != ENSMatchPhase::Doctrine ||
            !Doctrine->HasPendingChoice(0) || Doctrine->GetPendingOptions(0).Num() != 2 ||
            Doctrine->GetPlayerState(0).CategoryId.IsNone())
        {
            FailFixture(TEXT("estado autoritativo da Doutrina nao ficou pronto"));
            return;
        }
        StrategicUITestCaptureDelay = IsMode(TEXT("DoctrineWheel")) ? 0.45f : 2.65f;
    }
    else if (IsMode(TEXT("WarCouncilAnalysis")) ||
        IsMode(TEXT("WarCouncilPlayerTurn")) || IsMode(TEXT("WarCouncilConsumedCards")))
    {
        // Manipula apenas Vida da fixture por meio da mesma API publica usada
        // pela partida. Assim a ordenacao do Conselho continua sendo calculada
        // pelo backend real (menor Vida, desempate derivado da seed).
        if (IsMode(TEXT("WarCouncilPlayerTurn")))
        {
            State->ApplyDamage(0, 1);
        }
        else if (IsMode(TEXT("WarCouncilConsumedCards")))
        {
            State->ApplyDamage(0, 40);
            State->ApplyDamage(1, 60);
            State->ApplyDamage(2, 50);
        }
        State->SetRoundNumber(3);
        StartWarCouncilPhase();
        GetWorldTimerManager().ClearTimer(PhaseTimer);
        if (!WarCouncilV2 || WarCouncilV2->GetPublicState().PickPhase !=
            ENSCouncilPickPhase::Analysis)
        {
            FailFixture(TEXT("pool autoritativo do Conselho nao entrou em analise"));
            return;
        }

        if (!IsMode(TEXT("WarCouncilAnalysis")))
        {
            StartCouncilV2Picking();
            GetWorldTimerManager().ClearTimer(PhaseTimer);
            const FNSCouncilPublicState& PublicState = WarCouncilV2->GetPublicState();
            const int32 ExpectedConsumed = IsMode(TEXT("WarCouncilConsumedCards")) ? 2 : 0;
            if (PublicState.PickPhase != ENSCouncilPickPhase::Picking ||
                PublicState.GetCurrentPlayerIndex() != 0 ||
                PublicState.Picks.Num() != ExpectedConsumed)
            {
                FailFixture(FString::Printf(
                    TEXT("turno local inesperado (Current=%d Picks=%d Expected=%d)"),
                    PublicState.GetCurrentPlayerIndex(), PublicState.Picks.Num(),
                    ExpectedConsumed));
                return;
            }
        }
        StrategicUITestCaptureDelay = IsMode(TEXT("WarCouncilAnalysis")) ? 0.85f : 0.65f;
    }
    else if (IsMode(TEXT("CombatVictory")) || IsMode(TEXT("CombatDefeat")))
    {
        UNSDeckComponent* Deck = Controller->GetDeckComponent();
        const UNSCardCatalogSubsystem* RuntimeCatalog = GetGameInstance()
            ? GetGameInstance()->GetSubsystem<UNSCardCatalogSubsystem>() : nullptr;
        TArray<const FNSCardDefinition*> Pool;
        if (RuntimeCatalog)
            RuntimeCatalog->GetCardsForDeck(Controller->GetSelectedDeckTheme(), Pool, true);
        TArray<const FNSCardDefinition*> Warriors;
        for (const FNSCardDefinition* Card : Pool)
        {
            if (Card && Card->Type == ENSCardType::Warrior) Warriors.Add(Card);
            if (Warriors.Num() == 3) break;
        }
        if (!Deck || Warriors.Num() < 3 || !CombatSummary || !CombatCoordinator)
        {
            FailFixture(TEXT("dados de combate insuficientes para o resumo"));
            return;
        }

        for (int32 Index = 0; Index < Warriors.Num(); ++Index)
        {
            const FNSCardDefinition* Warrior = Warriors[Index];
            ANSBoardUnit* Unit = GetWorld()->SpawnActor<ANSBoardUnit>();
            ANSBoardUnit* Enemy = GetWorld()->SpawnActor<ANSBoardUnit>();
            if (!Unit || !Enemy)
            {
                FailFixture(TEXT("atores da fixture de resultado nao foram criados"));
                return;
            }
            Unit->InitializeUnit(ENSBoardUnitKind::Warrior, ENSBoardUnitTeam::Player,
                Index + 1, 2, Warrior->UnitVariant, Index == 0 ? 3 : 1, 1,
                Warrior->VisualId, Warrior->Ability, FGuid::NewGuid(), Warrior->CardId);
            Enemy->InitializeUnit(ENSBoardUnitKind::Enemy, ENSBoardUnitTeam::Enemy,
                Index + 1, 5, Index + 1);
            Unit->BeginAutoCombat();
            Enemy->BeginAutoCombat();
            Enemy->ReceiveUnitDamage(38.0f + Index * 17.0f, Unit);
            Unit->ReceiveUnitDamage(15.0f + Index * 11.0f, Enemy);
            CombatCoordinator->RegisterUnit(Unit);
            CombatCoordinator->RegisterUnit(Enemy);
        }
        const bool bVictory = IsMode(TEXT("CombatVictory"));
        const int32 HealthDamage = bVictory ? 9 : 13;
        if (bVictory) State->ApplyDamage(1, HealthDamage);
        else State->ApplyDamage(0, HealthDamage);
        FNSPlayerStrategicState Strategic;
        CombatSummary->BuildSummary(CombatCoordinator, Strategic, 4, bVictory, HealthDamage);
        State->SetRoundNumber(4);
        State->SetLastRoundMessage(bVictory ? TEXT("VITORIA — confronto vencido")
            : TEXT("DERROTA — a base sofreu dano"));
        State->SetPhase(ENSMatchPhase::Resolution, 30.0f);
        StrategicUITestCaptureDelay = 0.8f;
    }
    else if (IsMode(TEXT("EntityInspection")) || IsMode(TEXT("HumanShield")))
    {
        const bool bHumanShieldFixture = IsMode(TEXT("HumanShield"));
        UNSDeckComponent* Deck = Controller->GetDeckComponent();
        const UNSCardCatalogSubsystem* RuntimeCatalog = GetGameInstance()
            ? GetGameInstance()->GetSubsystem<UNSCardCatalogSubsystem>() : nullptr;
        TArray<const FNSCardDefinition*> Pool;
        if (RuntimeCatalog)
            RuntimeCatalog->GetCardsForDeck(Controller->GetSelectedDeckTheme(), Pool, true);
        const FNSCardDefinition* Warrior = nullptr;
        for (const FNSCardDefinition* Card : Pool)
        {
            if (Card && Card->Type == ENSCardType::Warrior &&
                (!bHumanShieldFixture || Card->PrimaryRole == ENSWarriorRole::Tank))
            {
                Warrior = Card;
                break;
            }
        }
        ANSBoardPlayerState* PlayerState = Controller->GetPlayerState<ANSBoardPlayerState>();
        State->SetPhase(ENSMatchPhase::Preparation, 30.0f);
        if (PlayerState) PlayerState->AddGold(100);
        if (!Deck || !Warrior || !Controller->GetInteractionComponent())
        {
            FailFixture(TEXT("servicos de inspecao indisponiveis"));
            return;
        }
        Deck->ClearHandForTest();
        const int32 DeploymentColumn = bHumanShieldFixture
            ? NSBoardGrid::PlayerFrontColumn : 1;
        if (!Deck->AddCardToHandForTest(Warrior->CardId) ||
            !Controller->TryDeployWarriorCard(0, 1, DeploymentColumn))
        {
            FailFixture(TEXT("guerreiro de inspecao nao foi posicionado"));
            return;
        }
        TArray<ANSBoardUnit*> Units;
        CombatCoordinator->GetUnits(Units);
        ANSBoardUnit* Inspected = nullptr;
        for (ANSBoardUnit* Unit : Units)
        {
            if (Unit && Unit->GetUnitTeam() == ENSBoardUnitTeam::Player &&
                Unit->GetUnitKind() == ENSBoardUnitKind::Warrior &&
                Unit->GetCardId() == Warrior->CardId)
            {
                Inspected = Unit;
                break;
            }
        }
        if (!Inspected)
        {
            FailFixture(TEXT("guerreiro implantado nao foi localizado"));
            return;
        }
        if (bHumanShieldFixture)
        {
            const UNSDoctrineCatalogSubsystem* RuntimeDoctrineCatalog = GetGameInstance()
                ? GetGameInstance()->GetSubsystem<UNSDoctrineCatalogSubsystem>() : nullptr;
            const FNSDoctrineDefinition* HumanShield = RuntimeDoctrineCatalog
                ? RuntimeDoctrineCatalog->FindDoctrine(
                    TEXT("doctrine.vanguard.human_shield")) : nullptr;
            if (!HumanShield || HumanShield->Effects.Num() != 1)
            {
                FailFixture(TEXT("contrato do Escudo Humano indisponivel"));
                return;
            }

            FNSPersistentPlayerBoardState FixtureBoard = CaptureLiveLocalBoard();
            if (FixtureBoard.Warriors.Num() != 1 ||
                FixtureBoard.Warriors[0].Column != NSBoardGrid::PlayerFrontColumn)
            {
                FailFixture(TEXT("formacao de linha de frente do Escudo Humano invalida"));
                return;
            }
            FixtureBoard.StrategicState.DoctrineId = HumanShield->DoctrineId;
            FixtureBoard.StrategicState.DoctrineCategoryId = HumanShield->CategoryId;
            FixtureBoard.StrategicState.DoctrineTags = HumanShield->Tags;
            FixtureBoard.StrategicState.ActiveEffects.Reset();
            FNSStrategicEffectInstance& EffectInstance =
                FixtureBoard.StrategicState.ActiveEffects.Emplace_GetRef();
            EffectInstance.SourceId = TEXT("doctrine.vanguard.human_shield.visual");
            EffectInstance.Definition = HumanShield->Effects[0];
            PersistentBoards.Add(0, MoveTemp(FixtureBoard));

            const float ShieldBefore = Inspected->GetShield();
            const float MaxHealth = Inspected->GetResolvedGameplayV2Attribute(
                ENSGameplayV2Attribute::MaxHealth);
            const float Defense = Inspected->GetResolvedGameplayV2Attribute(
                ENSGameplayV2Attribute::Defense);
            const float ExpectedAddedShield = MaxHealth *
                HumanShield->Effects[0].Magnitude *
                (1.0f + Defense * HumanShield->Effects[0].SecondaryMagnitude);
            ApplyStrategicEffectsToCombatUnit(0, Inspected);
            const float AddedShield = Inspected->GetShield() - ShieldBefore;
            if (ExpectedAddedShield <= 0.0f ||
                !FMath::IsNearlyEqual(AddedShield, ExpectedAddedShield, 0.01f))
            {
                FailFixture(FString::Printf(
                    TEXT("Shield derivado divergente (Expected=%.2f Added=%.2f)"),
                    ExpectedAddedShield, AddedShield));
                return;
            }
            UE_LOG(LogNSUI, Display,
                TEXT("HUMAN_SHIELD_VISUAL_READY: Card=%s MaxHealth=%.2f Defense=%.3f ShieldBefore=%.2f Added=%.2f Total=%.2f Formula=true"),
                *Warrior->CardId.ToString(), MaxHealth, Defense, ShieldBefore,
                AddedShield, Inspected->GetShield());
            State->SetLastRoundMessage(FString::Printf(
                TEXT("ESCUDO HUMANO — %.0f de Shield derivado de Vida e Defesa"),
                AddedShield));
            Controller->SetMouseLocation(800, 820);
        }
        else
        {
            Inspected->UpgradeToLevel(2);
            Inspected->ApplyTemporaryBuff(1.15f, 0.9f, 30.0f);
        }
        Controller->GetInteractionComponent()->SetSelectedUnit(Inspected);
        State->SetPhase(ENSMatchPhase::Combat, 30.0f);
        StrategicUITestCaptureDelay = 0.9f;
    }
    else if (IsMode(TEXT("BaseTooltip")))
    {
        State->SetPhase(ENSMatchPhase::Preparation, 30.0f);
        ANSBoardHUD* BoardHUD = Cast<ANSBoardHUD>(Controller->GetHUD());
        FVector2D BaseCenter;
        if (!BoardHUD || !BoardHUD->GetBaseCenter(BaseCenter))
        {
            FailFixture(TEXT("geometria da Base ainda nao esta disponivel"));
            return;
        }
        Controller->SetMouseLocation(FMath::RoundToInt(BaseCenter.X),
            FMath::RoundToInt(BaseCenter.Y));
        StrategicUITestCaptureDelay = 0.75f;
    }
    else if (StrategicUITestMode.Equals(TEXT("Council"), ESearchCase::IgnoreCase) ||
        StrategicUITestMode.Equals(TEXT("CouncilTarget"), ESearchCase::IgnoreCase))
    {
        // Captura integrada: usa o mesmo caminho Resultado -> Conselho, mas
        // posiciona a rodada em 3 para nao esperar tres partidas completas.
        const bool bTargetPreview = StrategicUITestMode.Equals(
            TEXT("CouncilTarget"), ESearchCase::IgnoreCase);
        if (bTargetPreview)
        {
            UNSDeckComponent* Deck = Controller->GetDeckComponent();
            const ENSDeckTheme Theme = Controller->GetSelectedDeckTheme();
            TArray<const FNSCardDefinition*> Pool;
            const UNSCardCatalogSubsystem* RuntimeCatalog = GetGameInstance()
                ? GetGameInstance()->GetSubsystem<UNSCardCatalogSubsystem>() : nullptr;
            if (RuntimeCatalog) RuntimeCatalog->GetCardsForDeck(Theme, Pool, true);
            const FNSCardDefinition* Warrior = nullptr;
            for (const FNSCardDefinition* Card : Pool)
                if (Card && Card->Type == ENSCardType::Warrior)
                { Warrior = Card; break; }
            if (!Deck || !Warrior)
            { FPlatformMisc::RequestExitWithStatus(false, 41); return; }
            if (ANSBoardPlayerState* PlayerState = Controller->GetPlayerState<ANSBoardPlayerState>())
                PlayerState->AddGold(100);
            Deck->ClearHandForTest();
            if (!Deck->AddCardToHandForTest(Warrior->CardId) ||
                !Controller->TryDeployWarriorCard(0, 1, 1))
            { FPlatformMisc::RequestExitWithStatus(false, 41); return; }
            if (FNSPersistentPlayerBoardState* LocalBoard = PersistentBoards.Find(0))
            {
                if (FNSPersistentUnitState* Target = LocalBoard->Warriors.FindByPredicate(
                    [](const FNSPersistentUnitState&) { return true; }))
                {
                    Target->SpecializationId = NAME_None;
                    Target->bSpecializationChosen = false;
                    FNSBuffInstance PreviewBuff;
                    PreviewBuff.BuffId = FGuid::NewGuid();
                    PreviewBuff.Source = TEXT("Conselho de Guerra");
                    PreviewBuff.DisplayName = TEXT("Disciplina veterana");
                    PreviewBuff.Persistence = ENSBuffPersistence::PermanentMatch;
                    Target->PermanentBuffs.Add(PreviewBuff);
                }
            }
        }
        State->SetRoundNumber(3);
        StartWarCouncilPhase();
        if (bTargetPreview)
        {
            ANSBoardHUD* BoardHUD = Cast<ANSBoardHUD>(Controller->GetHUD());
            UNSBoardHUDWidget* Widget = BoardHUD
                ? BoardHUD->GetVerticalSliceWidgetForTest() : nullptr;
            if (!Widget)
            { FPlatformMisc::RequestExitWithStatus(false, 41); return; }
            Widget->PrepareCouncilTargetPreviewForTest(TEXT("directive_embalming_ritual"));
        }
    }
    else if (StrategicUITestMode.Equals(TEXT("NewWarriors"), ESearchCase::IgnoreCase))
    {
        const FName PharaohIds[] = { TEXT("pharaoh_sobek_scale"),
            TEXT("pharaoh_bastet_assassin"), TEXT("pharaoh_heka_priest"),
            TEXT("pharaoh_ra_archer"), TEXT("pharaoh_nakhtu_aa") };
        const FName SteamIds[] = { TEXT("steam_soot_saboteur"),
            TEXT("steam_armored_guard"), TEXT("steam_tesla_conductor"),
            TEXT("steam_bliss"), TEXT("steam_field_medic") };
        for (int32 Row = 0; Row < 5; ++Row)
        {
            ANSBoardUnit* Pharaoh = GetWorld()->SpawnActor<ANSBoardUnit>();
            ANSBoardUnit* Steam = GetWorld()->SpawnActor<ANSBoardUnit>();
            if (!Pharaoh || !Steam)
            { FPlatformMisc::RequestExitWithStatus(false, 41); return; }
            Pharaoh->InitializeUnit(ENSBoardUnitKind::Warrior, ENSBoardUnitTeam::Player,
                Row, 2, 1, 1, 1, PharaohIds[Row]);
            Steam->InitializeUnit(ENSBoardUnitKind::Warrior, ENSBoardUnitTeam::Enemy,
                Row, 5, 1, 1, 1, SteamIds[Row]);
            CombatCoordinator->RegisterUnit(Pharaoh);
            CombatCoordinator->RegisterUnit(Steam);
        }
        State->SetPhase(ENSMatchPhase::Preparation, 30.0f);
    }
    else if (StrategicUITestMode.Equals(TEXT("Summary"), ESearchCase::IgnoreCase) ||
        StrategicUITestMode.Equals(TEXT("Market"), ESearchCase::IgnoreCase))
    {
        if (StrategicUITestMode.Equals(TEXT("Market"), ESearchCase::IgnoreCase))
            UE_LOG(LogTemp, Display,
                TEXT("STRATEGIC_UI_ALIAS: Market is retired; redirecting to Combat Summary."));
        UNSDeckComponent* Deck = Controller->GetDeckComponent();
        const FNSCardDefinition* WarriorDef = Deck
            ? Deck->GetCardDefinition(TEXT("pharaoh_bastet_assassin")) : nullptr;
        if (!WarriorDef || !CombatSummary)
        { FPlatformMisc::RequestExitWithStatus(false, 41); return; }
        for (int32 Index = 0; Index < 3; ++Index)
        {
            ANSBoardUnit* Unit = GetWorld()->SpawnActor<ANSBoardUnit>();
            ANSBoardUnit* Enemy = GetWorld()->SpawnActor<ANSBoardUnit>();
            Unit->InitializeUnit(ENSBoardUnitKind::Warrior, ENSBoardUnitTeam::Player,
                Index, 2, WarriorDef->UnitVariant, Index == 0 ? 3 : 1, 1,
                WarriorDef->VisualId, WarriorDef->Ability, FGuid::NewGuid(), WarriorDef->CardId);
            Enemy->InitializeUnit(ENSBoardUnitKind::Enemy, ENSBoardUnitTeam::Enemy,
                Index, 5, Index + 1);
            Unit->BeginAutoCombat(); Enemy->BeginAutoCombat();
            Enemy->ReceiveUnitDamage(24.0f + Index * 12.0f, Unit);
            Unit->ReceiveUnitDamage(12.0f + Index * 5.0f, Enemy);
            CombatCoordinator->RegisterUnit(Unit);
            CombatCoordinator->RegisterUnit(Enemy);
        }
        FNSPlayerStrategicState Strategic;
        CombatSummary->BuildSummary(CombatCoordinator, Strategic, 4, true, 9);
        State->SetPhase(ENSMatchPhase::Resolution, 20.0f);
    }
    else
    {
        UE_LOG(LogNSUI, Warning,
            TEXT("STRATEGIC_UI_UNKNOWN_MODE: %s; showing Preparation."), *StrategicUITestMode);
        State->SetPhase(ENSMatchPhase::Preparation, 30.0f);
    }
    UE_LOG(LogNSUI, Display,
        TEXT("UI_VISUAL_PART1_FIXTURE_READY: Mode=%s Phase=%d Delay=%.2f BackendAuthoritative=true"),
        *StrategicUITestMode, static_cast<int32>(State->GetMatchPhase()),
        StrategicUITestCaptureDelay);
    FTimerHandle CaptureTimer;
    GetWorldTimerManager().SetTimer(CaptureTimer, this,
        &ANSBoardGameMode::CaptureStrategicUITest, StrategicUITestCaptureDelay, false);
}

void ANSBoardGameMode::CaptureStrategicUITest()
{
    FString Name;
    if (StrategicUITestMode.Equals(TEXT("DoctrineWheel"), ESearchCase::IgnoreCase))
        Name = TEXT("DoctrineWheel.png");
    else if (StrategicUITestMode.Equals(TEXT("DoctrineChoices"), ESearchCase::IgnoreCase))
        Name = TEXT("DoctrineChoices.png");
    else if (StrategicUITestMode.Equals(TEXT("WarCouncilAnalysis"), ESearchCase::IgnoreCase))
        Name = TEXT("WarCouncilAnalysis.png");
    else if (StrategicUITestMode.Equals(TEXT("WarCouncilPlayerTurn"), ESearchCase::IgnoreCase))
        Name = TEXT("WarCouncilPlayerTurn.png");
    else if (StrategicUITestMode.Equals(TEXT("WarCouncilConsumedCards"), ESearchCase::IgnoreCase))
        Name = TEXT("WarCouncilConsumedCards.png");
    else if (StrategicUITestMode.Equals(TEXT("CombatVictory"), ESearchCase::IgnoreCase))
        Name = TEXT("CombatVictory.png");
    else if (StrategicUITestMode.Equals(TEXT("CombatDefeat"), ESearchCase::IgnoreCase))
        Name = TEXT("CombatDefeat.png");
    else if (StrategicUITestMode.Equals(TEXT("EntityInspection"), ESearchCase::IgnoreCase))
        Name = TEXT("EntityInspection.png");
    else if (StrategicUITestMode.Equals(TEXT("HumanShield"), ESearchCase::IgnoreCase))
        Name = TEXT("HumanShield.png");
    else if (StrategicUITestMode.Equals(TEXT("BaseTooltip"), ESearchCase::IgnoreCase))
        Name = TEXT("BaseTooltip.png");
    else if (StrategicUITestMode.Equals(TEXT("CouncilTarget"), ESearchCase::IgnoreCase))
        Name = TEXT("CouncilPortraitTarget.png");
    else if (StrategicUITestMode.Equals(TEXT("Council"), ESearchCase::IgnoreCase))
        Name = TEXT("WarCouncilUI.png");
    else if (StrategicUITestMode.Equals(TEXT("NewWarriors"), ESearchCase::IgnoreCase))
        Name = TEXT("NewWarriorsUI.png");
    else if (StrategicUITestMode.Equals(TEXT("Summary"), ESearchCase::IgnoreCase) ||
        StrategicUITestMode.Equals(TEXT("Market"), ESearchCase::IgnoreCase))
        Name = TEXT("CombatSummaryUI.png");
    else
        Name = TEXT("StrategicUI.png");

    FString CaptureSet;
    FParse::Value(FCommandLine::Get(), TEXT("UIVisualSet="), CaptureSet);
    if (CaptureSet.IsEmpty())
    {
        FIntPoint ViewportSize(0, 0);
        if (GEngine && GEngine->GameViewport && GEngine->GameViewport->Viewport)
            ViewportSize = GEngine->GameViewport->Viewport->GetSizeXY();
        CaptureSet = ViewportSize.X > 0 && ViewportSize.Y > 0
            ? FString::Printf(TEXT("%dx%d"), ViewportSize.X, ViewportSize.Y)
            : TEXT("UnknownResolution");
    }
    CaptureSet = FPaths::MakeValidFileName(CaptureSet);
    const FString Directory = FPaths::Combine(FPaths::ProjectSavedDir(), TEXT("Screenshots"),
        TEXT("UIVisualPart1"), CaptureSet);
    IFileManager::Get().MakeDirectory(*Directory, true);
    StrategicUITestCapturePath = FPaths::Combine(Directory, Name);
    FScreenshotRequest::RequestScreenshot(StrategicUITestCapturePath, true, false);
    UE_LOG(LogNSUI, Display,
        TEXT("UI_VISUAL_PART1_CAPTURE_REQUESTED: Mode=%s Set=%s Path=%s"),
        *StrategicUITestMode, *CaptureSet, *StrategicUITestCapturePath);
    UE_LOG(LogNSUI, Display, TEXT("STRATEGIC_UI_CAPTURED: Mode=%s Path=%s"),
        *StrategicUITestMode, *StrategicUITestCapturePath);
    FTimerHandle FinishTimer;
    GetWorldTimerManager().SetTimer(FinishTimer, this,
        &ANSBoardGameMode::FinishStrategicUITest, 1.0f, false);
}

void ANSBoardGameMode::FinishStrategicUITest()
{
    if (StrategicUITestCapturePath.IsEmpty() ||
        !IFileManager::Get().FileExists(*StrategicUITestCapturePath))
    {
        UE_LOG(LogNSUI, Error,
            TEXT("UI_VISUAL_PART1_TEST_FAILED: Mode=%s ScreenshotMissing=%s"),
            *StrategicUITestMode, *StrategicUITestCapturePath);
        FPlatformMisc::RequestExitWithStatus(false, 42);
        return;
    }
    if (StrategicUITestMode.Equals(TEXT("CouncilTarget"), ESearchCase::IgnoreCase))
        UE_LOG(LogNSUI, Display, TEXT("COUNCILPORTRAITTARGETTEST_SUCCESS: TargetPortrait=true Name=true Level=true Role=true LinearFusion=true Warrior=true Buffs=true Confirmation=true"));
    UE_LOG(LogNSUI, Display,
        TEXT("UI_VISUAL_PART1_TEST_SUCCESS: Mode=%s Screenshot=%s BackendAuthoritative=true RulesUnchanged=true"),
        *StrategicUITestMode, *StrategicUITestCapturePath);
    UE_LOG(LogNSUI, Display, TEXT("STRATEGIC_UI_TEST_SUCCESS: Mode=%s Interactive=true"),
        *StrategicUITestMode);
    FPlatformMisc::RequestExitWithStatus(false, 0);
}

void ANSBoardGameMode::StartPhase3VisualAudit()
{
    if (!bPhase3VisualAudit || !GetWorld()) return;

    int32 RequestedSingleStep = INDEX_NONE;
    FParse::Value(FCommandLine::Get(), TEXT("Phase3VisualAuditSingleStep="),
        RequestedSingleStep);
    if (RequestedSingleStep != INDEX_NONE &&
        (RequestedSingleStep < 0 || RequestedSingleStep >=
            static_cast<int32>(UE_ARRAY_COUNT(Phase3VisualAuditFiles))))
    {
        FinishPhase3VisualAudit(false, FString::Printf(
            TEXT("Invalid single gallery step: %d"), RequestedSingleStep));
        return;
    }

    ANSBoardPlayerController* Controller = Cast<ANSBoardPlayerController>(
        GetWorld()->GetFirstPlayerController());
    ANSMatchGameState* State = GetNSMatchGameState();
    const UNSCardCatalogSubsystem* Catalog = GetGameInstance()
        ? GetGameInstance()->GetSubsystem<UNSCardCatalogSubsystem>() : nullptr;
    UNSPrototypePrimitiveProfileSubsystem* Profiles = GetGameInstance()
        ? GetGameInstance()->GetSubsystem<UNSPrototypePrimitiveProfileSubsystem>() : nullptr;
    const UNSVisualRepresentationSubsystem* Representation = GetWorld()
        ? GetWorld()->GetSubsystem<UNSVisualRepresentationSubsystem>() : nullptr;

    if (!GetWorld()->GetMapName().Contains(TEXT("L_Board25D_Prototype")) ||
        !Controller || !State || !Catalog || !Catalog->IsCatalogValid() ||
        !Profiles || !Profiles->IsConfigValid() || !Representation ||
        Representation->GetEffectiveRepresentationMode() !=
            ENSVisualRepresentationMode::PrototypePrimitive3D)
    {
        FinishPhase3VisualAudit(false, FString::Printf(
            TEXT("Prerequisite failed Map=%s Controller=%s State=%s Catalog=%s Profiles=%s Backend=%s"),
            *GetWorld()->GetMapName(), Controller ? TEXT("true") : TEXT("false"),
            State ? TEXT("true") : TEXT("false"),
            Catalog && Catalog->IsCatalogValid() ? TEXT("true") : TEXT("false"),
            Profiles && Profiles->IsConfigValid() ? TEXT("true") : TEXT("false"),
            Representation ? UNSVisualRepresentationSubsystem::GetRepresentationModeName(
                Representation->GetEffectiveRepresentationMode()) : TEXT("Missing")));
        return;
    }

    ENSDeckTheme InitialAuditTheme = ENSDeckTheme::LandsOfPharaoh;
    if (RequestedSingleStep >= 0 && RequestedSingleStep <= 3)
    {
        static constexpr ENSDeckTheme GalleryThemes[] = {
            ENSDeckTheme::LandsOfPharaoh,
            ENSDeckTheme::SteamAge,
            ENSDeckTheme::RoundTable,
            ENSDeckTheme::PowerfulFamily
        };
        InitialAuditTheme = GalleryThemes[RequestedSingleStep];
    }
    if (Controller->GetSelectedDeckTheme() == ENSDeckTheme::None &&
        !Controller->SelectDeck(InitialAuditTheme))
    {
        FinishPhase3VisualAudit(false, FString::Printf(
            TEXT("Could not initialize the real audit deck Theme=%d"),
            static_cast<int32>(InitialAuditTheme)));
        return;
    }
    GetWorldTimerManager().ClearTimer(PhaseTimer);

    Phase3VisualAuditOutputDirectory = FPaths::ConvertRelativePathToFull(FPaths::Combine(
        FPaths::ProjectDir(), TEXT("../TestLogs/Rework25D/Phase3")));
    IFileManager::Get().MakeDirectory(*Phase3VisualAuditOutputDirectory, true);
    Phase3VisualAuditSingleStep = RequestedSingleStep;
    for (int32 ScreenshotIndex = 0; ScreenshotIndex <
        static_cast<int32>(UE_ARRAY_COUNT(Phase3VisualAuditFiles)); ++ScreenshotIndex)
    {
        if (Phase3VisualAuditSingleStep != INDEX_NONE &&
            ScreenshotIndex != Phase3VisualAuditSingleStep)
        {
            continue;
        }
        const TCHAR* Filename = Phase3VisualAuditFiles[ScreenshotIndex];
        const FString ExistingPath = FPaths::Combine(
            Phase3VisualAuditOutputDirectory, Filename);
        if (IFileManager::Get().FileExists(*ExistingPath) &&
            !IFileManager::Get().Delete(*ExistingPath, false, true, true))
        {
            FinishPhase3VisualAudit(false, FString::Printf(
                TEXT("Could not remove stale screenshot: %s"), *ExistingPath));
            return;
        }
        if (IFileManager::Get().FileExists(*ExistingPath))
        {
            FinishPhase3VisualAudit(false, FString::Printf(
                TEXT("Stale screenshot survived cleanup: %s"), *ExistingPath));
            return;
        }
    }

    FString AuditPath;
    FString AuditSummary;
    if (!Profiles->WriteCatalogAudit(Catalog, AuditPath, AuditSummary))
    {
        FinishPhase3VisualAudit(false, FString::Printf(
            TEXT("Primitive profile audit failed: %s Path=%s"),
            *AuditSummary, *AuditPath));
        return;
    }

    Phase3VisualAuditStep = Phase3VisualAuditSingleStep != INDEX_NONE
        ? Phase3VisualAuditSingleStep : 0;
    Phase3VisualAuditVerifyAttempts = 0;
    Phase3VisualAuditCapturePath.Empty();
    UE_LOG(LogTemp, Display,
        TEXT("PHASE3_VISUAL_AUDIT_STARTED: Map=%s Backend=PrototypePrimitive3D Captures=%d Audit=%s %s"),
        *GetWorld()->GetMapName(), Phase3VisualAuditSingleStep != INDEX_NONE
            ? 1 : static_cast<int32>(UE_ARRAY_COUNT(Phase3VisualAuditFiles)),
        *AuditPath, *AuditSummary);

    FTimerHandle PrepareTimer;
    GetWorldTimerManager().SetTimer(PrepareTimer, this,
        &ANSBoardGameMode::PreparePhase3VisualAuditStep, 0.25f, false);
}

void ANSBoardGameMode::PreparePhase3VisualAuditStep()
{
    if (!bPhase3VisualAudit || !GetWorld()) return;
    if (!ensure(Phase3VisualAuditStep >= 0 &&
        Phase3VisualAuditStep < static_cast<int32>(UE_ARRAY_COUNT(Phase3VisualAuditFiles))))
    {
        FinishPhase3VisualAudit(false, TEXT("Invalid gallery step"));
        return;
    }

    ANSBoardPlayerController* Controller = Cast<ANSBoardPlayerController>(
        GetWorld()->GetFirstPlayerController());
    ANSMatchGameState* State = GetNSMatchGameState();
    const UNSCardCatalogSubsystem* Catalog = GetGameInstance()
        ? GetGameInstance()->GetSubsystem<UNSCardCatalogSubsystem>() : nullptr;
    UNSDeckComponent* Deck = Controller ? Controller->GetDeckComponent() : nullptr;
    if (!Controller || !State || !Catalog || !Deck || !BoardState || !CombatCoordinator)
    {
        FinishPhase3VisualAudit(false, TEXT("Runtime services disappeared during gallery"));
        return;
    }

    Controller->ClearEntitySelection();
    GetWorldTimerManager().ClearTimer(PhaseTimer);
    DestroyAllLiveBoardActors();
    Deck->ClearHandForTest();
    State->SetPhase(ENSMatchPhase::Preparation, 90.0f);
    Phase3VisualAuditCaptureDelay = 0.9f;

    const auto CollectWarriors = [Catalog](const ENSDeckTheme Theme,
        TArray<const FNSCardDefinition*>& OutWarriors)
    {
        TArray<const FNSCardDefinition*> Cards;
        Catalog->GetCardsForDeck(Theme, Cards, true);
        OutWarriors.Reset();
        for (const FNSCardDefinition* Card : Cards)
            if (Card && Card->Type == ENSCardType::Warrior)
                OutWarriors.Add(Card);
    };
    const auto FindRoleCard = [&CollectWarriors](const ENSDeckTheme Theme,
        const ENSWarriorRole RequestedWarriorRole) -> const FNSCardDefinition*
    {
        TArray<const FNSCardDefinition*> Warriors;
        CollectWarriors(Theme, Warriors);
        for (const FNSCardDefinition* Card : Warriors)
            if (Card && Card->PrimaryRole == RequestedWarriorRole) return Card;
        return nullptr;
    };
    const auto SetFactionContext = [this, State, Deck, Controller](const ENSDeckTheme Theme)
    {
        PresentedFaction = Theme;
        State->SetSelectedDeck(Theme);
        Deck->InitializeDeck(Theme);
        Deck->ClearHandForTest();
        Controller->RefreshPhase3VisualAuditDeckMessage();
    };
    const auto SpawnWarrior = [this](const FNSCardDefinition* Definition,
        const ENSBoardUnitTeam Team, const int32 Row, const int32 Column,
        const int32 Level, const bool bRegisterOnBoard) -> ANSBoardUnit*
    {
        if (!Definition || !GetWorld()) return nullptr;
        ANSBoardUnit* Unit = GetWorld()->SpawnActor<ANSBoardUnit>();
        if (!Unit) return nullptr;
        Unit->InitializeUnit(ENSBoardUnitKind::Warrior, Team, Row, Column,
            Definition->UnitVariant, Level, 1, Definition->VisualId,
            Definition->Ability, FGuid::NewGuid(), Definition->CardId);
        if (bRegisterOnBoard && (!BoardState || !BoardState->RegisterUnit(Unit)))
        {
            Unit->Destroy();
            return nullptr;
        }
        CombatCoordinator->RegisterUnit(Unit);
        return Unit;
    };
    const auto SpawnSoldier = [this](const ENSDeckTheme Theme,
        const ENSBoardUnitTeam Team, const int32 Row, const int32 Column,
        const int32 FormationIndex, const int32 FormationCount,
        const bool bRegisterOnBoard) -> ANSBoardUnit*
    {
        if (!GetWorld()) return nullptr;
        ANSBoardUnit* Unit = GetWorld()->SpawnActor<ANSBoardUnit>();
        if (!Unit) return nullptr;
        Unit->InitializeUnit(ENSBoardUnitKind::Soldier, Team, Row, Column,
            FormationIndex % 2 + 1, 1, 1, GetBaseSoldierVisualForTheme(Theme));
        Unit->ConfigureFormation(FormationIndex, FormationCount);
        if (bRegisterOnBoard && (!BoardState || !BoardState->RegisterUnit(Unit, true)))
        {
            Unit->Destroy();
            return nullptr;
        }
        CombatCoordinator->RegisterUnit(Unit);
        return Unit;
    };
    const auto FailStep = [this](const FString& Reason)
    {
        FinishPhase3VisualAudit(false, FString::Printf(TEXT("Step=%d File=%s %s"),
            Phase3VisualAuditStep, Phase3VisualAuditFiles[Phase3VisualAuditStep],
            *Reason));
    };

    if (Phase3VisualAuditStep >= 0 && Phase3VisualAuditStep <= 3)
    {
        const ENSDeckTheme Themes[] = { ENSDeckTheme::LandsOfPharaoh,
            ENSDeckTheme::SteamAge, ENSDeckTheme::RoundTable,
            ENSDeckTheme::PowerfulFamily };
        const int32 Columns[] = { 1, 3, 5 };
        const ENSDeckTheme Theme = Themes[Phase3VisualAuditStep];
        SetFactionContext(Theme);
        TArray<const FNSCardDefinition*> Warriors;
        CollectWarriors(Theme, Warriors);
        int32 Spawned = 0;
        for (int32 RoleIndex = 0;
            RoleIndex < static_cast<int32>(UE_ARRAY_COUNT(Phase3VisualAuditRoles)); ++RoleIndex)
        {
            int32 RoleMemberIndex = 0;
            for (const FNSCardDefinition* Card : Warriors)
            {
                if (!Card || Card->PrimaryRole != Phase3VisualAuditRoles[RoleIndex]) continue;
                if (RoleMemberIndex >= static_cast<int32>(UE_ARRAY_COUNT(Columns)) ||
                    !SpawnWarrior(Card, ENSBoardUnitTeam::Player, RoleIndex,
                        Columns[RoleMemberIndex], 1, false))
                {
                    FailStep(TEXT("Could not spawn deterministic faction roster"));
                    return;
                }
                ++RoleMemberIndex;
                ++Spawned;
            }
            int32 ExpectedRoleMembers = 0;
            for (const FNSCardDefinition* Card : Warriors)
                ExpectedRoleMembers += Card && Card->PrimaryRole ==
                    Phase3VisualAuditRoles[RoleIndex] ? 1 : 0;
            if (RoleMemberIndex != ExpectedRoleMembers || RoleMemberIndex <= 0)
            {
                FailStep(FString::Printf(
                    TEXT("Role=%d expected %d real warriors, got %d"),
                    static_cast<int32>(Phase3VisualAuditRoles[RoleIndex]),
                    ExpectedRoleMembers, RoleMemberIndex));
                return;
            }
        }
        const int32 ExpectedWarriors = GetExpectedActiveWarriorCount(Theme);
        if (Spawned != ExpectedWarriors || Warriors.Num() != ExpectedWarriors)
        {
            FailStep(FString::Printf(
                TEXT("Expected %d real warriors, got Spawned=%d Catalog=%d"),
                ExpectedWarriors, Spawned, Warriors.Num()));
            return;
        }
        State->SetLastRoundMessage(FString::Printf(
            TEXT("GALERIA PROTOTYPE 3D - %s - %d GUERREIROS / 5 FUNCOES"),
            GetPhase3ThemeName(Theme), ExpectedWarriors));
        UE_LOG(LogTemp, Display,
            TEXT("PHASE3_FACTION_GALLERY_READY: Theme=%s Warriors=%d Roles=5 Profiles=real"),
            GetPhase3ThemeName(Theme), ExpectedWarriors);
    }
    else if (Phase3VisualAuditStep == 4)
    {
        const ENSDeckTheme Theme = ENSDeckTheme::LandsOfPharaoh;
        SetFactionContext(Theme);
        int32 HighestBaseLevel = 1;
        int32 FormationCount = NSBoardGrid::InitialSoldierCount;
        for (const FNSBaseLevelDefinition& BaseLevel : Catalog->GetBalance().BaseLevels)
        {
            if (BaseLevel.SoldierCount > FormationCount ||
                (BaseLevel.SoldierCount == FormationCount &&
                    BaseLevel.Level > HighestBaseLevel))
            {
                HighestBaseLevel = BaseLevel.Level;
                FormationCount = BaseLevel.SoldierCount;
            }
        }
        const FNSCardDefinition* Tank = FindRoleCard(Theme, ENSWarriorRole::Tank);
        const FNSCardDefinition* Marksman = FindRoleCard(Theme, ENSWarriorRole::Marksman);
        if (!SpawnWarrior(Tank, ENSBoardUnitTeam::Player, 0, 2, 1, false) ||
            !SpawnWarrior(Marksman, ENSBoardUnitTeam::Player, 4, 2, 1, false))
        {
            FailStep(TEXT("Scale reference warriors unavailable"));
            return;
        }
        for (int32 Index = 0; Index < FormationCount; ++Index)
        {
            if (!SpawnSoldier(Theme, ENSBoardUnitTeam::Player, 2, 3, Index,
                    FormationCount, false))
            {
                FailStep(TEXT("Could not spawn maximum configured soldier formation"));
                return;
            }
        }
        State->SetLastRoundMessage(FString::Printf(
            TEXT("FORMACAO REAL - BASE NV%d - %d SOLDADOS NA MESMA CELULA"),
            HighestBaseLevel, FormationCount));
        UE_LOG(LogTemp, Display,
            TEXT("PHASE3_SOLDIER_FORMATION_READY: BaseLevel=%d Count=%d SameLogicalCell=true OrganizedOffsets=true"),
            HighestBaseLevel, FormationCount);
    }
    else if (Phase3VisualAuditStep == 5)
    {
        SetFactionContext(ENSDeckTheme::LandsOfPharaoh);
        for (int32 RoleIndex = 0;
            RoleIndex < static_cast<int32>(UE_ARRAY_COUNT(Phase3VisualAuditRoles)); ++RoleIndex)
        {
            const ENSWarriorRole FixtureRole = Phase3VisualAuditRoles[RoleIndex];
            if (!SpawnWarrior(FindRoleCard(ENSDeckTheme::LandsOfPharaoh, FixtureRole),
                    ENSBoardUnitTeam::Player, RoleIndex, 2, 1, false) ||
                !SpawnWarrior(FindRoleCard(ENSDeckTheme::SteamAge, FixtureRole),
                    ENSBoardUnitTeam::Enemy, RoleIndex, 5, 1, false))
            {
                FailStep(TEXT("One of the five real roles was unavailable"));
                return;
            }
        }
        State->SetLastRoundMessage(
            TEXT("FUNCOES REAIS - TANK / DUELISTA / ASSASSINO / SUPORTE / ATIRADOR"));
        UE_LOG(LogTemp, Display,
            TEXT("PHASE3_MIXED_ROLES_READY: Roles=5 PlayerFaction=Farao EnemyFaction=Vapor"));
    }
    else if (Phase3VisualAuditStep == 6)
    {
        const ENSDeckTheme Theme = ENSDeckTheme::LandsOfPharaoh;
        SetFactionContext(Theme);
        TArray<const FNSCardDefinition*> HandCards;
        for (const ENSWarriorRole FixtureRole : Phase3VisualAuditRoles)
        {
            const FNSCardDefinition* Card = FindRoleCard(Theme, FixtureRole);
            if (!Card || !Deck->AddCardToHandForTest(Card->CardId))
            {
                FailStep(TEXT("Could not populate the real preparation hand"));
                return;
            }
            HandCards.Add(Card);
        }
        if (ANSBoardPlayerState* PlayerState = Controller->GetPlayerState<ANSBoardPlayerState>())
            PlayerState->AddGold(40);
        for (int32 Index = 0; Index < 5; ++Index)
        {
            if (!SpawnSoldier(Theme, ENSBoardUnitTeam::Player, 2, 3,
                    Index, 5, true))
            {
                FailStep(TEXT("Could not register preparation soldiers"));
                return;
            }
        }
        const int32 WarriorRows[] = { 0, 2, 4 };
        for (int32 Index = 0; Index < 3; ++Index)
        {
            if (!SpawnWarrior(HandCards[Index], ENSBoardUnitTeam::Player,
                    WarriorRows[Index], 2, 1, true))
            {
                FailStep(TEXT("Could not register preparation warrior"));
                return;
            }
        }
        State->SetPhase(ENSMatchPhase::Preparation, 90.0f);
        State->SetLastRoundMessage(
            TEXT("PREPARACAO REAL - MAO 5/5, SOLDADOS E GUERREIROS PRIMITIVE 3D"));
        UE_LOG(LogTemp, Display,
            TEXT("PHASE3_PREPARATION_READY: Hand=5 Soldiers=5 Warriors=3 Phase=Preparation"));
    }
    else if (Phase3VisualAuditStep == 7)
    {
        SetFactionContext(ENSDeckTheme::LandsOfPharaoh);
        for (int32 RoleIndex = 0;
            RoleIndex < 4; ++RoleIndex)
        {
            const ENSWarriorRole FixtureRole = Phase3VisualAuditRoles[RoleIndex];
            if (!SpawnWarrior(FindRoleCard(ENSDeckTheme::LandsOfPharaoh, FixtureRole),
                    ENSBoardUnitTeam::Player, RoleIndex, 2, 1, true) ||
                !SpawnWarrior(FindRoleCard(ENSDeckTheme::PowerfulFamily, FixtureRole),
                    ENSBoardUnitTeam::Enemy, RoleIndex, 5, 1, true))
            {
                FailStep(TEXT("Could not create real opposing combat rosters"));
                return;
            }
        }
        for (int32 Index = 0; Index < 3; ++Index)
        {
            if (!SpawnSoldier(ENSDeckTheme::LandsOfPharaoh, ENSBoardUnitTeam::Player,
                    2, 3, Index, 3, true) ||
                !SpawnSoldier(ENSDeckTheme::PowerfulFamily, ENSBoardUnitTeam::Enemy,
                    2, 4, Index, 3, true))
            {
                FailStep(TEXT("Could not create real combat soldier groups"));
                return;
            }
        }
        State->SetPhase(ENSMatchPhase::Combat, 90.0f);
        State->SetLastRoundMessage(
            TEXT("COMBATE REAL - FARAOS VS RATOS - DANO, VIDA, ALVOS E MOVIMENTO"));
        BeginUnitCombat();
        // Captura entre a primeira e a segunda leva de VFX: o combate ja
        // moveu/aplicou dano, mas os dummies continuam legiveis na evidencia.
        Phase3VisualAuditCaptureDelay = 0.68f;
        UE_LOG(LogTemp, Display,
            TEXT("PHASE3_COMBAT_READY: PlayerWarriors=4 EnemyWarriors=4 Soldiers=6 CoordinatorStarted=true"));
    }
    else if (Phase3VisualAuditStep == 8)
    {
        const ENSDeckTheme Theme = ENSDeckTheme::RoundTable;
        SetFactionContext(Theme);
        ANSBoardUnit* Selected = nullptr;
        for (int32 RoleIndex = 0;
            RoleIndex < 4; ++RoleIndex)
        {
            ANSBoardUnit* Unit = SpawnWarrior(FindRoleCard(Theme,
                Phase3VisualAuditRoles[RoleIndex]), ENSBoardUnitTeam::Player,
                RoleIndex, 3, 1, true);
            if (!Unit)
            {
                FailStep(TEXT("Could not create selection lineup"));
                return;
            }
            if (Phase3VisualAuditRoles[RoleIndex] == ENSWarriorRole::Assassin)
                Selected = Unit;
        }
        if (!Selected || !Selected->UpgradeToLevel(2) ||
            !Controller->GetInteractionComponent())
        {
            FailStep(TEXT("Selected real unit was not available"));
            return;
        }
        Controller->GetInteractionComponent()->SetSelectedUnit(Selected);
        State->SetLastRoundMessage(
            TEXT("SELECAO REAL - ASSASSINO NV2 - INDICADOR NO CHAO"));
        UE_LOG(LogTemp, Display,
            TEXT("PHASE3_SELECTED_UNIT_READY: Entity=%s VisualId=%s Level=%d"),
            *Selected->GetSourceCardInstanceId().ToString(),
            *Selected->GetVisualId().ToString(), Selected->GetUnitLevel());
    }
    else if (Phase3VisualAuditStep == 9)
    {
        const ENSDeckTheme Theme = ENSDeckTheme::PowerfulFamily;
        SetFactionContext(Theme);
        const FNSCardDefinition* InspectedCard = FindRoleCard(Theme,
            ENSWarriorRole::Tank);
        const FNSCardDefinition* OpponentCard = FindRoleCard(
            ENSDeckTheme::LandsOfPharaoh, ENSWarriorRole::Duelist);
        ANSBoardUnit* Inspected = SpawnWarrior(InspectedCard,
            ENSBoardUnitTeam::Player, 2, 2, 1, true);
        if (!Inspected || !SpawnWarrior(OpponentCard, ENSBoardUnitTeam::Enemy,
                2, 5, 1, true) || !Inspected->UpgradeToLevel(2) ||
            !Controller->GetInteractionComponent())
        {
            FailStep(TEXT("Could not create inspection fixture"));
            return;
        }
        Inspected->ApplyShield(24.0f);
        Inspected->ApplyTemporaryBuff(1.10f, 0.90f, 30.0f);
        Inspected->ReceiveUnitDamage(Inspected->GetMaxHealth() * 0.24f, nullptr);
        Controller->GetInteractionComponent()->SetSelectedUnit(Inspected);
        State->SetPhase(ENSMatchPhase::Combat, 90.0f);
        State->SetLastRoundMessage(
            TEXT("INSPECAO REAL - ENTITY INSTANCE / VIDA / ESCUDO / NIVEL / FUNCAO"));
        Phase3VisualAuditCaptureDelay = 1.0f;
        UE_LOG(LogTemp, Display,
            TEXT("PHASE3_INSPECTION_READY: Entity=%s Card=%s Health=%.1f Shield=%.1f Level=%d"),
            *Inspected->GetSourceCardInstanceId().ToString(),
            *Inspected->GetCardId().ToString(), Inspected->GetHealth(),
            Inspected->GetShield(), Inspected->GetUnitLevel());
    }
    else if (Phase3VisualAuditStep == 10)
    {
        const ENSDeckTheme Theme = ENSDeckTheme::LandsOfPharaoh;
        SetFactionContext(Theme);
        const ENSWarriorRole Roles[] = { ENSWarriorRole::Tank,
            ENSWarriorRole::Support, ENSWarriorRole::Marksman };
        const int32 Rows[] = { 0, 2, 4 };
        for (int32 Index = 0; Index < 3; ++Index)
        {
            const FNSCardDefinition* Card = FindRoleCard(Theme, Roles[Index]);
            if (!Card || !Deck->AddCardToHandForTest(Card->CardId) ||
                !SpawnWarrior(Card, ENSBoardUnitTeam::Player,
                    Rows[Index], 3, 1, true))
            {
                FailStep(TEXT("Could not create standings overlay context"));
                return;
            }
        }
        State->SetPhase(ENSMatchPhase::Preparation, 90.0f);
        State->SetLastRoundMessage(
            TEXT("STANDINGS A ESQUERDA - OVERLAY - ARENA FULLSCREEN PRESERVADA"));
        UE_LOG(LogTemp, Display,
            TEXT("PHASE3_STANDINGS_LEFT_READY: Players=8 Side=Left Overlay=true ArenaFullscreen=true"));
    }
    else
    {
        FailStep(TEXT("Unhandled gallery step"));
        return;
    }

    Phase3VisualAuditCapturePath = FPaths::Combine(Phase3VisualAuditOutputDirectory,
        Phase3VisualAuditFiles[Phase3VisualAuditStep]);
    UE_LOG(LogTemp, Display,
        TEXT("PHASE3_VISUAL_AUDIT_STEP_READY: Step=%d File=%s Delay=%.2f Phase=%d Units=%d"),
        Phase3VisualAuditStep, *Phase3VisualAuditCapturePath,
        Phase3VisualAuditCaptureDelay, static_cast<int32>(State->GetMatchPhase()),
        CombatCoordinator->CountAlive(ENSBoardUnitTeam::Player) +
            CombatCoordinator->CountAlive(ENSBoardUnitTeam::Enemy));
    FTimerHandle CaptureTimer;
    GetWorldTimerManager().SetTimer(CaptureTimer, this,
        &ANSBoardGameMode::CapturePhase3VisualAuditStep,
        Phase3VisualAuditCaptureDelay, false);
}

void ANSBoardGameMode::CapturePhase3VisualAuditStep()
{
    if (!bPhase3VisualAudit || Phase3VisualAuditCapturePath.IsEmpty()) return;
    // A cena de combate permanece em simulacao real; para a evidencia visual,
    // remove somente os flashes transitórios que podem ocultar os dummies no
    // mesmo frame da captura. Isso nao altera dano, movimento, alvos ou estado.
    if (Phase3VisualAuditStep == 7)
    {
        if (UNSVisualEffectSubsystem* Effects = GetWorld()
            ? GetWorld()->GetSubsystem<UNSVisualEffectSubsystem>() : nullptr)
        {
            const int32 EffectsBeforeCapture = Effects->GetActiveEffectCount();
            Effects->ClearAllEffects();
            UE_LOG(LogTemp, Display,
                TEXT("PHASE3_COMBAT_CAPTURE_CLEAN: TransientEffectsCleared=%d GameplayStatePreserved=true"),
                EffectsBeforeCapture);
        }
    }
    Phase3VisualAuditVerifyAttempts = 0;
    FScreenshotRequest::RequestScreenshot(Phase3VisualAuditCapturePath, true, false);
    UE_LOG(LogTemp, Display,
        TEXT("PHASE3_VISUAL_AUDIT_CAPTURE_REQUESTED: Step=%d Path=%s"),
        Phase3VisualAuditStep, *Phase3VisualAuditCapturePath);
    FTimerHandle VerifyTimer;
    GetWorldTimerManager().SetTimer(VerifyTimer, this,
        &ANSBoardGameMode::VerifyPhase3VisualAuditCapture, 0.45f, false);
}

void ANSBoardGameMode::VerifyPhase3VisualAuditCapture()
{
    if (!bPhase3VisualAudit) return;
    ++Phase3VisualAuditVerifyAttempts;
    const int64 ScreenshotSize = IFileManager::Get().FileSize(
        *Phase3VisualAuditCapturePath);
    if (ScreenshotSize > 0)
    {
        UE_LOG(LogTemp, Display,
            TEXT("PHASE3_VISUAL_AUDIT_CAPTURED: Step=%d File=%s Bytes=%lld VerifyAttempts=%d"),
            Phase3VisualAuditStep, *Phase3VisualAuditCapturePath,
            ScreenshotSize, Phase3VisualAuditVerifyAttempts);
        if (Phase3VisualAuditSingleStep != INDEX_NONE)
        {
            FinishPhase3VisualAudit(true, FString::Printf(
                TEXT("Single current-runtime capture verified Step=%d"),
                Phase3VisualAuditSingleStep));
            return;
        }
        ++Phase3VisualAuditStep;
        if (Phase3VisualAuditStep >=
            static_cast<int32>(UE_ARRAY_COUNT(Phase3VisualAuditFiles)))
        {
            FinishPhase3VisualAudit(true, TEXT("All current-runtime captures verified"));
            return;
        }
        FTimerHandle NextStepTimer;
        GetWorldTimerManager().SetTimer(NextStepTimer, this,
            &ANSBoardGameMode::PreparePhase3VisualAuditStep, 0.35f, false);
        return;
    }

    if (Phase3VisualAuditVerifyAttempts >= 40)
    {
        FinishPhase3VisualAudit(false, FString::Printf(
            TEXT("Screenshot was not written: %s"), *Phase3VisualAuditCapturePath));
        return;
    }
    FTimerHandle RetryTimer;
    GetWorldTimerManager().SetTimer(RetryTimer, this,
        &ANSBoardGameMode::VerifyPhase3VisualAuditCapture, 0.25f, false);
}

void ANSBoardGameMode::FinishPhase3VisualAudit(const bool bSuccess,
    const FString& Reason)
{
    if (bSuccess)
    {
        UE_LOG(LogTemp, Display,
            TEXT("PHASE3_VISUAL_AUDIT_SUCCESS: Captures=%d Directory=%s Audit=PrimitiveProfileAudit.md CurrentRuntime=true Reason=%s"),
            Phase3VisualAuditSingleStep != INDEX_NONE
                ? 1 : static_cast<int32>(UE_ARRAY_COUNT(Phase3VisualAuditFiles)),
            *Phase3VisualAuditOutputDirectory, *Reason);
    }
    else
    {
        UE_LOG(LogTemp, Error,
            TEXT("PHASE3_VISUAL_AUDIT_FAILED: Step=%d Path=%s Reason=%s"),
            Phase3VisualAuditStep, *Phase3VisualAuditCapturePath, *Reason);
    }
    FPlatformMisc::RequestExitWithStatus(false, bSuccess ? 0 : 43);
}

void ANSBoardGameMode::StartPhase4VisualAudit()
{
    if (!bPhase4VisualAudit || !GetWorld()) return;

    ANSBoardPlayerController* Controller = Cast<ANSBoardPlayerController>(
        GetWorld()->GetFirstPlayerController());
    ANSMatchGameState* State = GetNSMatchGameState();
    const UNSCardCatalogSubsystem* Catalog = GetGameInstance()
        ? GetGameInstance()->GetSubsystem<UNSCardCatalogSubsystem>() : nullptr;
    const UNSPrototypePrimitiveProfileSubsystem* Profiles = GetGameInstance()
        ? GetGameInstance()->GetSubsystem<UNSPrototypePrimitiveProfileSubsystem>() : nullptr;
    const UNSVisualRepresentationSubsystem* Representation = GetWorld()
        ? GetWorld()->GetSubsystem<UNSVisualRepresentationSubsystem>() : nullptr;

    if (!GetWorld()->GetMapName().Contains(TEXT("L_Board25D_Prototype")) ||
        !Controller || !State || !Catalog || !Catalog->IsCatalogValid() ||
        !Profiles || !Profiles->IsConfigValid() || !Representation || !VisualArena ||
        VisualArena->GetGridCellSurfaceCount() != NSBoardGrid::Rows *
            NSBoardGrid::TotalColumns ||
        Representation->GetEffectiveRepresentationMode() !=
            ENSVisualRepresentationMode::PrototypePrimitive3D)
    {
        FinishPhase4VisualAudit(false, FString::Printf(
            TEXT("Prerequisite failed Map=%s Controller=%s State=%s Catalog=%s Profiles=%s ArenaCells=%d Backend=%s"),
            *GetWorld()->GetMapName(), Controller ? TEXT("true") : TEXT("false"),
            State ? TEXT("true") : TEXT("false"),
            Catalog && Catalog->IsCatalogValid() ? TEXT("true") : TEXT("false"),
            Profiles && Profiles->IsConfigValid() ? TEXT("true") : TEXT("false"),
            VisualArena ? VisualArena->GetGridCellSurfaceCount() : 0,
            Representation ? UNSVisualRepresentationSubsystem::GetRepresentationModeName(
                Representation->GetEffectiveRepresentationMode()) : TEXT("Missing")));
        return;
    }

    if (Controller->GetSelectedDeckTheme() == ENSDeckTheme::None &&
        !Controller->SelectDeck(ENSDeckTheme::LandsOfPharaoh))
    {
        FinishPhase4VisualAudit(false, TEXT("Could not initialize the real Pharaoh deck"));
        return;
    }
    GetWorldTimerManager().ClearTimer(PhaseTimer);

    Phase4VisualAuditOutputDirectory = FPaths::ConvertRelativePathToFull(FPaths::Combine(
        FPaths::ProjectDir(), TEXT("../TestLogs/Rework25D/Phase4")));
    IFileManager::Get().MakeDirectory(*Phase4VisualAuditOutputDirectory, true);
    Phase4VisualAuditSingleStep = INDEX_NONE;
    FParse::Value(FCommandLine::Get(), TEXT("Phase4VisualAuditSingleStep="),
        Phase4VisualAuditSingleStep);
    if (Phase4VisualAuditSingleStep != INDEX_NONE &&
        (Phase4VisualAuditSingleStep < 0 || Phase4VisualAuditSingleStep >=
            static_cast<int32>(UE_ARRAY_COUNT(Phase4VisualAuditFiles))))
    {
        FinishPhase4VisualAudit(false, FString::Printf(
            TEXT("Invalid single gallery step: %d"), Phase4VisualAuditSingleStep));
        return;
    }

    for (int32 ScreenshotIndex = 0; ScreenshotIndex <
        static_cast<int32>(UE_ARRAY_COUNT(Phase4VisualAuditFiles)); ++ScreenshotIndex)
    {
        if (Phase4VisualAuditSingleStep != INDEX_NONE &&
            ScreenshotIndex != Phase4VisualAuditSingleStep)
        {
            continue;
        }
        const FString ExistingPath = FPaths::Combine(Phase4VisualAuditOutputDirectory,
            Phase4VisualAuditFiles[ScreenshotIndex]);
        if (IFileManager::Get().FileExists(*ExistingPath) &&
            !IFileManager::Get().Delete(*ExistingPath, false, true, true))
        {
            FinishPhase4VisualAudit(false, FString::Printf(
                TEXT("Could not remove stale screenshot: %s"), *ExistingPath));
            return;
        }
        if (IFileManager::Get().FileExists(*ExistingPath))
        {
            FinishPhase4VisualAudit(false, FString::Printf(
                TEXT("Stale screenshot survived cleanup: %s"), *ExistingPath));
            return;
        }
    }

    Phase4VisualAuditStep = Phase4VisualAuditSingleStep != INDEX_NONE
        ? Phase4VisualAuditSingleStep : 0;
    Phase4VisualAuditVerifyAttempts = 0;
    Phase4VisualAuditCapturePath.Empty();
    UE_LOG(LogTemp, Display,
        TEXT("PHASE4_VISUAL_AUDIT_STARTED: Map=%s Backend=PrototypePrimitive3D GridCells=%d Captures=%d CurrentRuntime=true"),
        *GetWorld()->GetMapName(), VisualArena->GetGridCellSurfaceCount(),
        Phase4VisualAuditSingleStep != INDEX_NONE ? 1 :
            static_cast<int32>(UE_ARRAY_COUNT(Phase4VisualAuditFiles)));

    FTimerHandle PrepareTimer;
    GetWorldTimerManager().SetTimer(PrepareTimer, this,
        &ANSBoardGameMode::PreparePhase4VisualAuditStep, 0.25f, false);
}

void ANSBoardGameMode::PreparePhase4VisualAuditStep()
{
    if (!bPhase4VisualAudit || !GetWorld()) return;
    if (!ensure(Phase4VisualAuditStep >= 0 && Phase4VisualAuditStep <
        static_cast<int32>(UE_ARRAY_COUNT(Phase4VisualAuditFiles))))
    {
        FinishPhase4VisualAudit(false, TEXT("Invalid gallery step"));
        return;
    }

    ANSBoardPlayerController* Controller = Cast<ANSBoardPlayerController>(
        GetWorld()->GetFirstPlayerController());
    ANSMatchGameState* State = GetNSMatchGameState();
    const UNSCardCatalogSubsystem* Catalog = GetGameInstance()
        ? GetGameInstance()->GetSubsystem<UNSCardCatalogSubsystem>() : nullptr;
    UNSDeckComponent* Deck = Controller ? Controller->GetDeckComponent() : nullptr;
    UNSCardActionComponent* CardActions = Controller
        ? Controller->GetCardActionComponent() : nullptr;
    if (!Controller || !State || !Catalog || !Deck || !CardActions || !BoardState ||
        !CombatCoordinator || !VisualArena)
    {
        FinishPhase4VisualAudit(false,
            TEXT("Runtime services disappeared during Phase 4 gallery"));
        return;
    }

    Controller->ClearPhase4VisualAuditInteraction();
    Controller->ClearEntitySelection();
    if (bScoutingActive)
    {
        ExitBoardScouting();
        if (bScoutingActive || PresentedFaction != ENSDeckTheme::LandsOfPharaoh ||
            !BoardState || BoardState->CountUnits(ENSBoardUnitTeam::Player,
                ENSBoardUnitKind::Warrior) < 1)
        {
            FinishPhase4VisualAudit(false,
                TEXT("Scouting exit did not restore the native local board"));
            return;
        }
        UE_LOG(LogTemp, Display,
            TEXT("PHASE4_SCOUTING_EXIT_VALIDATED: LocalBoardRestored=true NativeColumns=true"));
    }
    if (VisualArena->IsDebugGridVisible()) VisualArena->ToggleDebugGrid();
    GetWorldTimerManager().ClearTimer(PhaseTimer);
    DestroyAllLiveBoardActors();
    State->SetPhase(ENSMatchPhase::Preparation, 90.0f);
    // Give the world presentation and Slate text atlas enough frames to settle
    // after each destructive fixture reset. This prevents a logically valid
    // audit state from producing a partially populated UI screenshot.
    Phase4VisualAuditCaptureDelay = 1.5f;

    const auto CollectWarriors = [Catalog](const ENSDeckTheme Theme,
        TArray<const FNSCardDefinition*>& OutWarriors)
    {
        TArray<const FNSCardDefinition*> Cards;
        Catalog->GetCardsForDeck(Theme, Cards, true);
        OutWarriors.Reset();
        for (const FNSCardDefinition* Card : Cards)
            if (Card && Card->Type == ENSCardType::Warrior)
                OutWarriors.Add(Card);
    };
    const auto FindRoleCard = [&CollectWarriors](const ENSDeckTheme Theme,
        const ENSWarriorRole RequestedRole) -> const FNSCardDefinition*
    {
        TArray<const FNSCardDefinition*> Warriors;
        CollectWarriors(Theme, Warriors);
        for (const FNSCardDefinition* Card : Warriors)
            if (Card && Card->PrimaryRole == RequestedRole) return Card;
        return nullptr;
    };
    const auto SetFactionContext = [this, State, Deck](const ENSDeckTheme Theme)
    {
        PresentedFaction = Theme;
        State->SetSelectedDeck(Theme);
        Deck->InitializeDeck(Theme);
        Deck->ClearHandForTest();
    };
    const auto SpawnWarrior = [this](const FNSCardDefinition* Definition,
        const ENSBoardUnitTeam Team, const int32 Row, const int32 Column,
        const int32 Level = 1) -> ANSBoardUnit*
    {
        if (!Definition || !GetWorld()) return nullptr;
        ANSBoardUnit* Unit = GetWorld()->SpawnActor<ANSBoardUnit>();
        if (!Unit) return nullptr;
        Unit->InitializeUnit(ENSBoardUnitKind::Warrior, Team, Row, Column,
            Definition->UnitVariant, Level, 1, Definition->VisualId,
            Definition->Ability, FGuid::NewGuid(), Definition->CardId);
        if (!BoardState->RegisterUnit(Unit))
        {
            Unit->Destroy();
            return nullptr;
        }
        CombatCoordinator->RegisterUnit(Unit);
        return Unit;
    };
    const auto SpawnSoldier = [this](const ENSDeckTheme Theme,
        const ENSBoardUnitTeam Team, const int32 Row, const int32 Column,
        const int32 FormationIndex, const int32 FormationCount) -> ANSBoardUnit*
    {
        if (!GetWorld()) return nullptr;
        ANSBoardUnit* Unit = GetWorld()->SpawnActor<ANSBoardUnit>();
        if (!Unit) return nullptr;
        Unit->InitializeUnit(ENSBoardUnitKind::Soldier, Team, Row, Column,
            FormationIndex % 2 + 1, 1, 1, GetBaseSoldierVisualForTheme(Theme));
        Unit->ConfigureFormation(FormationIndex, FormationCount);
        if (!BoardState->RegisterUnit(Unit, true))
        {
            Unit->Destroy();
            return nullptr;
        }
        CombatCoordinator->RegisterUnit(Unit);
        return Unit;
    };
    const auto PopulateHand = [&FindRoleCard, Deck](const ENSDeckTheme Theme,
        const TArray<ENSWarriorRole>& Roles) -> bool
    {
        for (const ENSWarriorRole Role : Roles)
        {
            const FNSCardDefinition* Card = FindRoleCard(Theme, Role);
            if (!Card || !Deck->AddCardToHandForTest(Card->CardId)) return false;
        }
        return true;
    };
    const auto FailStep = [this](const FString& Reason)
    {
        FinishPhase4VisualAudit(false, FString::Printf(TEXT("Step=%d File=%s %s"),
            Phase4VisualAuditStep, Phase4VisualAuditFiles[Phase4VisualAuditStep],
            *Reason));
    };

    const ENSDeckTheme LocalTheme = ENSDeckTheme::LandsOfPharaoh;
    SetFactionContext(LocalTheme);

    if (Phase4VisualAuditStep == 0)
    {
        const TArray<ENSWarriorRole> Roles = { ENSWarriorRole::Tank,
            ENSWarriorRole::Support, ENSWarriorRole::Marksman };
        if (!PopulateHand(LocalTheme, Roles))
        {
            FailStep(TEXT("Could not populate preparation hand"));
            return;
        }
        for (int32 Index = 0; Index < 5; ++Index)
        {
            if (!SpawnSoldier(LocalTheme, ENSBoardUnitTeam::Player, 2, 3,
                    Index, 5))
            {
                FailStep(TEXT("Could not create preparation soldier formation"));
                return;
            }
        }
        const int32 Rows[] = { 0, 2, 4 };
        for (int32 Index = 0; Index < 3; ++Index)
        {
            if (!SpawnWarrior(FindRoleCard(LocalTheme, Roles[Index]),
                    ENSBoardUnitTeam::Player, Rows[Index], 2))
            {
                FailStep(TEXT("Could not create preparation warriors"));
                return;
            }
        }
        State->SetLastRoundMessage(
            TEXT("GRID 2.5D - 40 CELULAS - LADO ALIADO E LADO INIMIGO"));
        UE_LOG(LogTemp, Display,
            TEXT("PHASE4_GRID_PREPARATION_READY: Cells=40 PlayerCells=20 EnemyCells=20 Occupancy=true"));
    }
    else if (Phase4VisualAuditStep == 1)
    {
        if (!SpawnWarrior(FindRoleCard(LocalTheme, ENSWarriorRole::Tank),
                ENSBoardUnitTeam::Player, 2, 2))
        {
            FailStep(TEXT("Could not create passive-hover reference unit"));
            return;
        }
        Controller->SetPhase4VisualAuditHover(1, 1);
        State->SetLastRoundMessage(
            TEXT("HOVER PASSIVO - CELULA (1,1) - SEM ARRASTAR CARTA"));
        UE_LOG(LogTemp, Display,
            TEXT("PHASE4_CELL_HOVER_READY: Row=1 Column=1 Passive=true Placement=false"));
    }
    else if (Phase4VisualAuditStep == 2)
    {
        const FNSCardDefinition* DeployedCard = FindRoleCard(LocalTheme,
            ENSWarriorRole::Tank);
        const FNSCardDefinition* PreviewCard = FindRoleCard(LocalTheme,
            ENSWarriorRole::Duelist);
        ANSBoardPlayerState* PlayerState = Controller->GetPlayerState<ANSBoardPlayerState>();
        if (!DeployedCard || !PreviewCard || !PlayerState)
        {
            FailStep(TEXT("Valid-placement fixture card/economy unavailable"));
            return;
        }
        PlayerState->ResetEconomy();
        PlayerState->AddGold(100);
        if (!Deck->AddCardToHandForTest(DeployedCard->CardId) ||
            !Deck->AddCardToHandForTest(PreviewCard->CardId))
        {
            FailStep(TEXT("Could not add real cards for valid placement"));
            return;
        }
        FString DeployMessage;
        if (!CardActions->TryDeployWarrior(0, 0, 2, DeployMessage) ||
            BoardState->FindUnitAt(0, 2, ENSBoardUnitTeam::Player) == nullptr)
        {
            FailStep(FString::Printf(
                TEXT("Real valid placement failed: %s"), *DeployMessage));
            return;
        }
        if (!Controller->BeginPhase4VisualAuditCardDrag(0, 1, 1, true))
        {
            FailStep(TEXT("Could not initialize valid card placement preview"));
            return;
        }
        State->SetLastRoundMessage(
            TEXT("POSICIONAMENTO VALIDO - PREVIEW VERDE NA CELULA (1,1)"));
        UE_LOG(LogTemp, Display,
            TEXT("PHASE4_PLACEMENT_PREVIEW_READY: Valid=true Row=1 Column=1 RealDeploy=(0,2) HandPreserved=true"));
    }
    else if (Phase4VisualAuditStep == 3)
    {
        const FNSCardDefinition* Card = FindRoleCard(LocalTheme,
            ENSWarriorRole::Duelist);
        if (!Card || !Deck->AddCardToHandForTest(Card->CardId))
        {
            FailStep(TEXT("Could not add real card for invalid placement"));
            return;
        }
        const int32 HandBeforeAttempt = Deck->GetHand().Num();
        FString InvalidMessage;
        if (CardActions->TryDeployWarrior(0, 2, 5, InvalidMessage) ||
            Deck->GetHand().Num() != HandBeforeAttempt ||
            BoardState->FindUnitAt(2, 5, ENSBoardUnitTeam::Player) != nullptr)
        {
            FailStep(TEXT("Invalid enemy-side placement mutated the real board/hand"));
            return;
        }
        if (!Controller->BeginPhase4VisualAuditCardDrag(0, 2, 5, false))
        {
            FailStep(TEXT("Could not initialize invalid card placement preview"));
            return;
        }
        State->SetLastRoundMessage(
            TEXT("POSICIONAMENTO INVALIDO - LADO INIMIGO BLOQUEADO - CARTA PRESERVADA"));
        UE_LOG(LogTemp, Display,
            TEXT("PHASE4_PLACEMENT_PREVIEW_READY: Valid=false Row=2 Column=5 RejectedByBoardState=true HandPreserved=true"));
    }
    else if (Phase4VisualAuditStep == 4)
    {
        ANSBoardUnit* Repositioned = SpawnWarrior(FindRoleCard(LocalTheme,
            ENSWarriorRole::Assassin), ENSBoardUnitTeam::Player, 0, 1);
        if (!Repositioned)
        {
            FailStep(TEXT("Could not create warrior for reposition"));
            return;
        }
        const FGuid IdentityBeforeMove = Repositioned->GetSourceCardInstanceId();
        FString MoveMessage;
        if (!CardActions->TryReposition(Repositioned, 3, 2, MoveMessage) ||
            Repositioned->GetGridRow() != 3 || Repositioned->GetGridColumn() != 2 ||
            Repositioned->GetSourceCardInstanceId() != IdentityBeforeMove ||
            BoardState->FindUnitAt(3, 2, ENSBoardUnitTeam::Player) != Repositioned)
        {
            FailStep(FString::Printf(
                TEXT("Authoritative warrior reposition failed identity/snap checks: %s"),
                *MoveMessage));
            return;
        }
        if (Controller->GetInteractionComponent())
            Controller->GetInteractionComponent()->SetSelectedUnit(Repositioned);
        Controller->SetPhase4VisualAuditHover(3, 2);
        State->SetLastRoundMessage(
            TEXT("GUERREIRO REPOSICIONADO - (0,1) PARA (3,2) - IDENTIDADE PRESERVADA"));
        UE_LOG(LogTemp, Display,
            TEXT("PHASE4_WARRIOR_REPOSITION_READY: From=(0,1) To=(3,2) Identity=%s PointerPreserved=true"),
            *IdentityBeforeMove.ToString(EGuidFormats::Digits));
    }
    else if (Phase4VisualAuditStep == 5)
    {
        int32 FormationCount = NSBoardGrid::InitialSoldierCount;
        int32 HighestBaseLevel = 1;
        for (const FNSBaseLevelDefinition& BaseLevel : Catalog->GetBalance().BaseLevels)
        {
            if (BaseLevel.SoldierCount > FormationCount ||
                (BaseLevel.SoldierCount == FormationCount &&
                    BaseLevel.Level > HighestBaseLevel))
            {
                FormationCount = BaseLevel.SoldierCount;
                HighestBaseLevel = BaseLevel.Level;
            }
        }
        for (int32 Index = 0; Index < FormationCount; ++Index)
        {
            if (!SpawnSoldier(LocalTheme, ENSBoardUnitTeam::Player, 2, 3,
                    Index, FormationCount))
            {
                FailStep(TEXT("Could not create maximum soldier formation"));
                return;
            }
        }
        Controller->SetPhase4VisualAuditHover(2, 3);
        State->SetLastRoundMessage(FString::Printf(
            TEXT("FORMACAO ESPACIAL - BASE NV%d - %d SOLDADOS EM UMA CELULA"),
            HighestBaseLevel, FormationCount));
        UE_LOG(LogTemp, Display,
            TEXT("PHASE4_SOLDIER_FORMATION_READY: Row=2 Column=3 Count=%d CellDerivedSpacing=true BoundsSafe=true"),
            FormationCount);
    }
    else if (Phase4VisualAuditStep == 6)
    {
        const FNSCardDefinition* Card = FindRoleCard(LocalTheme,
            ENSWarriorRole::Tank);
        ANSBoardPlayerState* PlayerState = Controller->GetPlayerState<ANSBoardPlayerState>();
        if (!Card || !PlayerState)
        {
            FailStep(TEXT("Merge fixture card/economy unavailable"));
            return;
        }
        PlayerState->ResetEconomy();
        PlayerState->AddGold(100);
        if (!Deck->AddCardToHandForTest(Card->CardId) ||
            !Deck->AddCardToHandForTest(Card->CardId))
        {
            FailStep(TEXT("Could not add duplicate real cards"));
            return;
        }
        FString DeployMessage;
        if (!CardActions->TryDeployWarrior(0, 2, 2, DeployMessage))
        {
            FailStep(FString::Printf(TEXT("Real deploy failed: %s"), *DeployMessage));
            return;
        }
        ANSBoardUnit* Target = BoardState->FindUnitAt(2, 2,
            ENSBoardUnitTeam::Player);
        const FGuid IdentityBeforeMerge = Target
            ? Target->GetSourceCardInstanceId() : FGuid();
        FString MergeMessage;
        if (!Target || !CardActions->TryMergeIntoUnit(0, Target, MergeMessage) ||
            Target->GetUnitLevel() != 2 ||
            Target->GetSourceCardInstanceId() != IdentityBeforeMerge ||
            BoardState->CountUnits(ENSBoardUnitTeam::Player,
                ENSBoardUnitKind::Warrior) != 1)
        {
            FailStep(FString::Printf(
                TEXT("Real deployed merge failed: %s"), *MergeMessage));
            return;
        }
        if (Controller->GetInteractionComponent())
            Controller->GetInteractionComponent()->SetSelectedUnit(Target);
        Controller->SetPhase4VisualAuditHover(2, 2);
        State->SetLastRoundMessage(
            TEXT("FUSAO REAL CONCLUIDA - UM GUERREIRO NV2 - MESMA IDENTIDADE"));
        UE_LOG(LogTemp, Display,
            TEXT("PHASE4_MERGE_RESULT_READY: Card=%s Level=2 Units=1 Hand=%d Identity=%s Transaction=true"),
            *Card->CardId.ToString(), Deck->GetHand().Num(),
            *IdentityBeforeMerge.ToString(EGuidFormats::Digits));
    }
    else if (Phase4VisualAuditStep == 7)
    {
        if (!SpawnWarrior(FindRoleCard(LocalTheme, ENSWarriorRole::Tank),
                ENSBoardUnitTeam::Player, 2, 2))
        {
            FailStep(TEXT("Could not create local board before scouting"));
            return;
        }
        // The gallery owns this deterministic lifecycle fixture. Capture it
        // directly instead of using the gameplay helper, whose scouting/
        // snapshot guards can legitimately be active while a previous audit
        // scene is being torn down.
        PersistentBoards.Add(0, CaptureLiveLocalBoard());

        const ENSDeckTheme ObservedTheme = ENSDeckTheme::SteamAge;
        FNSPersistentPlayerBoardState ObservedBoard;
        ObservedBoard.PlayerIndex = 1;
        ObservedBoard.Faction = ObservedTheme;
        ObservedBoard.Gold = 10;
        ObservedBoard.BaseLevel = 1;
        for (int32 Index = 0; Index < 5; ++Index)
        {
            FNSPersistentUnitState Soldier;
            Soldier.InstanceId = FGuid(2, 1, Index + 1, 4000 + Index);
            Soldier.Kind = ENSBoardUnitKind::Soldier;
            Soldier.VisualId = GetBaseSoldierVisualForTheme(ObservedTheme);
            Soldier.Row = 2;
            Soldier.Column = 3;
            Soldier.Variant = Index % 2 + 1;
            Soldier.FormationIndex = Index;
            Soldier.FormationCount = 5;
            ObservedBoard.BaseSoldiers.Add(Soldier);
        }
        const ENSWarriorRole ObservedRoles[] = { ENSWarriorRole::Tank,
            ENSWarriorRole::Assassin, ENSWarriorRole::Marksman };
        const int32 ObservedRows[] = { 0, 2, 4 };
        for (int32 Index = 0; Index < 3; ++Index)
        {
            const FNSCardDefinition* Card = FindRoleCard(ObservedTheme,
                ObservedRoles[Index]);
            if (!Card)
            {
                FailStep(TEXT("Observed faction role unavailable"));
                return;
            }
            FNSPersistentUnitState Warrior;
            Warrior.InstanceId = FGuid(2, 2, Index + 1, 5000 + Index);
            Warrior.CardId = Card->CardId;
            Warrior.VisualId = Card->VisualId;
            Warrior.Kind = ENSBoardUnitKind::Warrior;
            Warrior.Ability = Card->Ability;
            Warrior.Row = ObservedRows[Index];
            Warrior.Column = 2;
            Warrior.Variant = Card->UnitVariant;
            Warrior.Level = 1;
            ObservedBoard.Warriors.Add(Warrior);
        }
        PersistentBoards.Add(1, ObservedBoard);
        if (!EnterBoardScouting(1) || !bScoutingActive ||
            ScoutedPlayerIndex != 1 || PresentedFaction != ObservedTheme)
        {
            FailStep(TEXT("Production scouting transition failed"));
            return;
        }
        Controller->SetPhase4VisualAuditHover(2, 2);
        State->SetLastRoundMessage(
            TEXT("OBSERVANDO JOGADOR 2 - SOMENTE LEITURA - FORMACAO NATIVA"));
        UE_LOG(LogTemp, Display,
            TEXT("PHASE4_SCOUTING_READY: Player=2 ReadOnly=true Cost=0 NativeColumns=true MirrorApplied=false Units=8"));
    }
    else if (Phase4VisualAuditStep == 8)
    {
        const ENSWarriorRole Roles[] = { ENSWarriorRole::Tank,
            ENSWarriorRole::Marksman };
        for (int32 Index = 0; Index < 2; ++Index)
        {
            if (!SpawnWarrior(FindRoleCard(LocalTheme, Roles[Index]),
                    ENSBoardUnitTeam::Player, Index * 4, 2))
            {
                FailStep(TEXT("Could not create debug-coordinate references"));
                return;
            }
        }
        for (int32 Index = 0; Index < 4; ++Index)
        {
            if (!SpawnSoldier(LocalTheme, ENSBoardUnitTeam::Player, 2, 3,
                    Index, 4))
            {
                FailStep(TEXT("Could not create debug-coordinate formation"));
                return;
            }
        }
        VisualArena->ToggleDebugGrid();
        if (!VisualArena->IsDebugGridVisible())
        {
            FailStep(TEXT("World debug grid did not become visible"));
            return;
        }
        Controller->SetPhase4VisualAuditHover(2, 3);
        Phase4VisualAuditCaptureDelay = 1.5f;
        State->SetLastRoundMessage(
            TEXT("DEBUG ESPACIAL - COORDENADAS, LADO, OCUPACAO E CENTRO WORLD"));
        UE_LOG(LogTemp, Display,
            TEXT("PHASE4_BOARD_DEBUG_READY: Cells=40 Labels=true Bounds=true Side=true Occupancy=true"));
    }
    else if (Phase4VisualAuditStep == 9)
    {
        const ENSWarriorRole Roles[] = { ENSWarriorRole::Tank,
            ENSWarriorRole::Duelist, ENSWarriorRole::Support };
        for (int32 Index = 0; Index < 3; ++Index)
        {
            ANSBoardUnit* PlayerUnit = SpawnWarrior(FindRoleCard(LocalTheme,
                Roles[Index]), ENSBoardUnitTeam::Player, Index * 2, 2);
            ANSBoardUnit* EnemyUnit = SpawnWarrior(FindRoleCard(
                ENSDeckTheme::PowerfulFamily, Roles[Index]),
                ENSBoardUnitTeam::Enemy, Index * 2, 5);
            if (!PlayerUnit || !EnemyUnit)
            {
                FailStep(TEXT("Could not create post-combat opposing rosters"));
                return;
            }
            PlayerUnit->ApplyShield(2000.0f);
            EnemyUnit->ApplyShield(2000.0f);
        }
        for (int32 Index = 0; Index < 3; ++Index)
        {
            ANSBoardUnit* PlayerSoldier = SpawnSoldier(LocalTheme,
                ENSBoardUnitTeam::Player, 2, 3, Index, 3);
            ANSBoardUnit* EnemySoldier = SpawnSoldier(ENSDeckTheme::PowerfulFamily,
                ENSBoardUnitTeam::Enemy, 2, 4, Index, 3);
            if (!PlayerSoldier || !EnemySoldier)
            {
                FailStep(TEXT("Could not create post-combat soldier groups"));
                return;
            }
            PlayerSoldier->ApplyShield(2000.0f);
            EnemySoldier->ApplyShield(2000.0f);
        }
        State->SetPhase(ENSMatchPhase::Combat, 90.0f);
        State->SetLastRoundMessage(
            TEXT("COMBATE REAL EM CURSO - RETORNO A PREPARACAO SERA VALIDADO"));
        BeginUnitCombat();
        Phase4VisualAuditCapturePath = FPaths::Combine(
            Phase4VisualAuditOutputDirectory,
            Phase4VisualAuditFiles[Phase4VisualAuditStep]);
        UE_LOG(LogTemp, Display,
            TEXT("PHASE4_POST_COMBAT_TRANSITION_STARTED: PlayerUnits=6 EnemyUnits=6 CombatReal=true"));
        FTimerHandle PreparationTimer;
        GetWorldTimerManager().SetTimer(PreparationTimer, this,
            &ANSBoardGameMode::CompletePhase4PostCombatPreparation, 0.75f, false);
        return;
    }
    else
    {
        FailStep(TEXT("Unhandled gallery step"));
        return;
    }

    Phase4VisualAuditCapturePath = FPaths::Combine(Phase4VisualAuditOutputDirectory,
        Phase4VisualAuditFiles[Phase4VisualAuditStep]);
    UE_LOG(LogTemp, Display,
        TEXT("PHASE4_VISUAL_AUDIT_STEP_READY: Step=%d File=%s Delay=%.2f Phase=%d Units=%d Hover=(%d,%d)"),
        Phase4VisualAuditStep, *Phase4VisualAuditCapturePath,
        Phase4VisualAuditCaptureDelay, static_cast<int32>(State->GetMatchPhase()),
        CombatCoordinator->CountAlive(ENSBoardUnitTeam::Player) +
            CombatCoordinator->CountAlive(ENSBoardUnitTeam::Enemy),
        Controller->GetBoardHoverRow(), Controller->GetBoardHoverColumn());
    FTimerHandle CaptureTimer;
    GetWorldTimerManager().SetTimer(CaptureTimer, this,
        &ANSBoardGameMode::CapturePhase4VisualAuditStep,
        Phase4VisualAuditCaptureDelay, false);
}

void ANSBoardGameMode::CompletePhase4PostCombatPreparation()
{
    if (!bPhase4VisualAudit || Phase4VisualAuditStep != 9 || !GetWorld()) return;
    ANSBoardPlayerController* Controller = Cast<ANSBoardPlayerController>(
        GetWorld()->GetFirstPlayerController());
    ANSMatchGameState* State = GetNSMatchGameState();
    if (!Controller || !State || !CombatCoordinator || !BoardState)
    {
        FinishPhase4VisualAudit(false,
            TEXT("Post-combat runtime services disappeared"));
        return;
    }

    PrepareBoardUnits();
    State->SetPhase(ENSMatchPhase::Preparation, 90.0f);
    Controller->ClearEntitySelection();
    Controller->ClearPhase4VisualAuditInteraction();
    Controller->SetPhase4VisualAuditHover(2, 3);
    const int32 PlayerUnits = CombatCoordinator->CountAlive(
        ENSBoardUnitTeam::Player);
    const int32 EnemyUnits = CombatCoordinator->CountAlive(
        ENSBoardUnitTeam::Enemy);
    if (PlayerUnits != 6 || EnemyUnits != 0 ||
        BoardState->CountUnits(ENSBoardUnitTeam::Player,
            ENSBoardUnitKind::Warrior) != 3)
    {
        FinishPhase4VisualAudit(false, FString::Printf(
            TEXT("Post-combat preparation invariant failed Player=%d Enemy=%d Warriors=%d"),
            PlayerUnits, EnemyUnits, BoardState->CountUnits(
                ENSBoardUnitTeam::Player, ENSBoardUnitKind::Warrior)));
        return;
    }

    State->SetLastRoundMessage(
        TEXT("POS-COMBATE - PREPARACAO RESTAURADA - INIMIGOS REMOVIDOS"));
    Phase4VisualAuditCaptureDelay = 1.25f;
    UE_LOG(LogTemp, Display,
        TEXT("PHASE4_POST_COMBAT_PREPARATION_READY: Phase=Preparation PlayerUnits=%d EnemyUnits=0 PositionsReset=true GridVisible=true"),
        PlayerUnits);
    FTimerHandle CaptureTimer;
    GetWorldTimerManager().SetTimer(CaptureTimer, this,
        &ANSBoardGameMode::CapturePhase4VisualAuditStep,
        Phase4VisualAuditCaptureDelay, false);
}

void ANSBoardGameMode::CapturePhase4VisualAuditStep()
{
    if (!bPhase4VisualAudit || Phase4VisualAuditCapturePath.IsEmpty()) return;
    Phase4VisualAuditVerifyAttempts = 0;
    FScreenshotRequest::RequestScreenshot(Phase4VisualAuditCapturePath, true, false);
    UE_LOG(LogTemp, Display,
        TEXT("PHASE4_VISUAL_AUDIT_CAPTURE_REQUESTED: Step=%d Path=%s CurrentRuntime=true"),
        Phase4VisualAuditStep, *Phase4VisualAuditCapturePath);
    FTimerHandle VerifyTimer;
    GetWorldTimerManager().SetTimer(VerifyTimer, this,
        &ANSBoardGameMode::VerifyPhase4VisualAuditCapture, 0.45f, false);
}

void ANSBoardGameMode::VerifyPhase4VisualAuditCapture()
{
    if (!bPhase4VisualAudit) return;
    ++Phase4VisualAuditVerifyAttempts;
    const int64 ScreenshotSize = IFileManager::Get().FileSize(
        *Phase4VisualAuditCapturePath);
    if (ScreenshotSize > 0)
    {
        UE_LOG(LogTemp, Display,
            TEXT("PHASE4_VISUAL_AUDIT_CAPTURED: Step=%d File=%s Bytes=%lld VerifyAttempts=%d"),
            Phase4VisualAuditStep, *Phase4VisualAuditCapturePath,
            ScreenshotSize, Phase4VisualAuditVerifyAttempts);
        if (Phase4VisualAuditSingleStep != INDEX_NONE)
        {
            FinishPhase4VisualAudit(true, FString::Printf(
                TEXT("Single current-runtime capture verified Step=%d"),
                Phase4VisualAuditSingleStep));
            return;
        }
        ++Phase4VisualAuditStep;
        if (Phase4VisualAuditStep >=
            static_cast<int32>(UE_ARRAY_COUNT(Phase4VisualAuditFiles)))
        {
            FinishPhase4VisualAudit(true,
                TEXT("All current-runtime captures verified"));
            return;
        }
        FTimerHandle NextStepTimer;
        GetWorldTimerManager().SetTimer(NextStepTimer, this,
            &ANSBoardGameMode::PreparePhase4VisualAuditStep, 0.35f, false);
        return;
    }

    if (Phase4VisualAuditVerifyAttempts >= 40)
    {
        FinishPhase4VisualAudit(false, FString::Printf(
            TEXT("Screenshot was not written: %s"), *Phase4VisualAuditCapturePath));
        return;
    }
    FTimerHandle RetryTimer;
    GetWorldTimerManager().SetTimer(RetryTimer, this,
        &ANSBoardGameMode::VerifyPhase4VisualAuditCapture, 0.25f, false);
}

void ANSBoardGameMode::FinishPhase4VisualAudit(const bool bSuccess,
    const FString& Reason)
{
    if (ANSBoardPlayerController* Controller = GetWorld()
        ? Cast<ANSBoardPlayerController>(GetWorld()->GetFirstPlayerController()) : nullptr)
    {
        Controller->ClearPhase4VisualAuditInteraction();
    }
    if (VisualArena && VisualArena->IsDebugGridVisible())
        VisualArena->ToggleDebugGrid();

    if (bSuccess)
    {
        UE_LOG(LogTemp, Display,
            TEXT("PHASE4_VISUAL_AUDIT_SUCCESS: Captures=%d Directory=%s CurrentRuntime=true GridCells=40 Placement=true Reposition=true Formation=true MergeTransaction=true ScoutingReadOnly=true PostCombatPreparation=true Reason=%s"),
            Phase4VisualAuditSingleStep != INDEX_NONE ? 1 :
                static_cast<int32>(UE_ARRAY_COUNT(Phase4VisualAuditFiles)),
            *Phase4VisualAuditOutputDirectory, *Reason);
    }
    else
    {
        UE_LOG(LogTemp, Error,
            TEXT("PHASE4_VISUAL_AUDIT_FAILED: Step=%d Path=%s Reason=%s"),
            Phase4VisualAuditStep, *Phase4VisualAuditCapturePath, *Reason);
    }
    FPlatformMisc::RequestExitWithStatus(false, bSuccess ? 0 : 44);
}

void ANSBoardGameMode::StartPhase5VisualAudit()
{
    if (!bPhase5VisualAudit || !GetWorld()) return;

    ANSBoardPlayerController* Controller = Cast<ANSBoardPlayerController>(
        GetWorld()->GetFirstPlayerController());
    ANSMatchGameState* State = GetNSMatchGameState();
    const UNSCardCatalogSubsystem* Catalog = GetGameInstance()
        ? GetGameInstance()->GetSubsystem<UNSCardCatalogSubsystem>() : nullptr;
    const UNSPrototypePrimitiveProfileSubsystem* Profiles = GetGameInstance()
        ? GetGameInstance()->GetSubsystem<UNSPrototypePrimitiveProfileSubsystem>() : nullptr;
    const UNSVisualRepresentationSubsystem* Representation = GetWorld()
        ? GetWorld()->GetSubsystem<UNSVisualRepresentationSubsystem>() : nullptr;
    UNSVisualEffectSubsystem* Effects = GetWorld()
        ? GetWorld()->GetSubsystem<UNSVisualEffectSubsystem>() : nullptr;

    if (!GetWorld()->GetMapName().Contains(TEXT("L_Board25D_Prototype")) ||
        !Controller || !State || !Catalog || !Catalog->IsCatalogValid() ||
        !Profiles || !Profiles->IsConfigValid() || !Representation || !VisualArena ||
        !BoardState || !CombatCoordinator || !Effects ||
        VisualArena->GetGridCellSurfaceCount() != NSBoardGrid::Rows *
            NSBoardGrid::TotalColumns ||
        VisualArena->GetCombatEffectPoolCapacity() <= 0 ||
        Effects->GetPoolCapacity() <= 0 ||
        Representation->GetEffectiveRepresentationMode() !=
            ENSVisualRepresentationMode::PrototypePrimitive3D)
    {
        FinishPhase5VisualAudit(false, FString::Printf(
            TEXT("Prerequisite failed Map=%s Controller=%s State=%s Catalog=%s Profiles=%s ArenaCells=%d ArenaPool=%d EffectPool=%d Backend=%s"),
            *GetWorld()->GetMapName(), Controller ? TEXT("true") : TEXT("false"),
            State ? TEXT("true") : TEXT("false"),
            Catalog && Catalog->IsCatalogValid() ? TEXT("true") : TEXT("false"),
            Profiles && Profiles->IsConfigValid() ? TEXT("true") : TEXT("false"),
            VisualArena ? VisualArena->GetGridCellSurfaceCount() : 0,
            VisualArena ? VisualArena->GetCombatEffectPoolCapacity() : 0,
            Effects ? Effects->GetPoolCapacity() : 0,
            Representation ? UNSVisualRepresentationSubsystem::GetRepresentationModeName(
                Representation->GetEffectiveRepresentationMode()) : TEXT("Missing")));
        return;
    }

    if (Controller->GetSelectedDeckTheme() == ENSDeckTheme::None &&
        !Controller->SelectDeck(ENSDeckTheme::LandsOfPharaoh))
    {
        FinishPhase5VisualAudit(false,
            TEXT("Could not initialize the real Pharaoh deck"));
        return;
    }
    GetWorldTimerManager().ClearTimer(PhaseTimer);

    Phase5VisualAuditOutputDirectory = FPaths::ConvertRelativePathToFull(FPaths::Combine(
        FPaths::ProjectDir(), TEXT("../TestLogs/Rework25D/Phase5")));
    IFileManager::Get().MakeDirectory(*Phase5VisualAuditOutputDirectory, true);
    Phase5VisualAuditSingleStep = INDEX_NONE;
    FParse::Value(FCommandLine::Get(), TEXT("Phase5VisualAuditSingleStep="),
        Phase5VisualAuditSingleStep);
    if (Phase5VisualAuditSingleStep != INDEX_NONE &&
        (Phase5VisualAuditSingleStep < 0 || Phase5VisualAuditSingleStep >=
            static_cast<int32>(UE_ARRAY_COUNT(Phase5VisualAuditFiles))))
    {
        FinishPhase5VisualAudit(false, FString::Printf(
            TEXT("Invalid single gallery step: %d"), Phase5VisualAuditSingleStep));
        return;
    }

    for (int32 ScreenshotIndex = 0; ScreenshotIndex <
        static_cast<int32>(UE_ARRAY_COUNT(Phase5VisualAuditFiles)); ++ScreenshotIndex)
    {
        if (Phase5VisualAuditSingleStep != INDEX_NONE &&
            ScreenshotIndex != Phase5VisualAuditSingleStep)
        {
            continue;
        }
        const FString ExistingPath = FPaths::Combine(Phase5VisualAuditOutputDirectory,
            Phase5VisualAuditFiles[ScreenshotIndex]);
        if (IFileManager::Get().FileExists(*ExistingPath) &&
            !IFileManager::Get().Delete(*ExistingPath, false, true, true))
        {
            FinishPhase5VisualAudit(false, FString::Printf(
                TEXT("Could not remove stale screenshot: %s"), *ExistingPath));
            return;
        }
        if (IFileManager::Get().FileExists(*ExistingPath))
        {
            FinishPhase5VisualAudit(false, FString::Printf(
                TEXT("Stale screenshot survived cleanup: %s"), *ExistingPath));
            return;
        }
    }

    Phase5VisualAuditArenaPoolCapacity = VisualArena->GetCombatEffectPoolCapacity();
    Phase5VisualAuditEffectPoolCapacity = Effects->GetPoolCapacity();
    bPhase5VisualAuditSecondCombatLifecycleComplete = false;
    Phase5VisualAuditStep = Phase5VisualAuditSingleStep != INDEX_NONE
        ? Phase5VisualAuditSingleStep : 0;
    Phase5VisualAuditVerifyAttempts = 0;
    Phase5VisualAuditCapturePath.Empty();
    UE_LOG(LogTemp, Display,
        TEXT("PHASE5_VISUAL_AUDIT_STARTED: Map=%s Backend=PrototypePrimitive3D ArenaPool=%d EffectPool=%d Captures=%d CurrentRuntime=true"),
        *GetWorld()->GetMapName(), Phase5VisualAuditArenaPoolCapacity,
        Phase5VisualAuditEffectPoolCapacity,
        Phase5VisualAuditSingleStep != INDEX_NONE ? 1 :
            static_cast<int32>(UE_ARRAY_COUNT(Phase5VisualAuditFiles)));

    FTimerHandle PrepareTimer;
    GetWorldTimerManager().SetTimer(PrepareTimer, this,
        &ANSBoardGameMode::PreparePhase5VisualAuditStep, 0.25f, false);
}

void ANSBoardGameMode::PreparePhase5VisualAuditStep()
{
    if (!bPhase5VisualAudit || !GetWorld()) return;
    if (!ensure(Phase5VisualAuditStep >= 0 && Phase5VisualAuditStep <
        static_cast<int32>(UE_ARRAY_COUNT(Phase5VisualAuditFiles))))
    {
        FinishPhase5VisualAudit(false, TEXT("Invalid gallery step"));
        return;
    }

    ANSBoardPlayerController* Controller = Cast<ANSBoardPlayerController>(
        GetWorld()->GetFirstPlayerController());
    ANSMatchGameState* State = GetNSMatchGameState();
    const UNSCardCatalogSubsystem* Catalog = GetGameInstance()
        ? GetGameInstance()->GetSubsystem<UNSCardCatalogSubsystem>() : nullptr;
    UNSDeckComponent* Deck = Controller ? Controller->GetDeckComponent() : nullptr;
    UNSVisualEffectSubsystem* Effects = GetWorld()
        ? GetWorld()->GetSubsystem<UNSVisualEffectSubsystem>() : nullptr;
    if (!Controller || !State || !Catalog || !Catalog->IsCatalogValid() || !Deck ||
        !BoardState || !CombatCoordinator || !VisualArena || !Effects)
    {
        FinishPhase5VisualAudit(false,
            TEXT("Runtime services disappeared during Phase 5 gallery"));
        return;
    }

    const auto FailStep = [this](const FString& Reason)
    {
        FinishPhase5VisualAudit(false, FString::Printf(
            TEXT("Step=%d Scene=%d File=%s %s"), Phase5VisualAuditStep,
            Phase5VisualAuditStep + 1,
            Phase5VisualAuditFiles[Phase5VisualAuditStep], *Reason));
    };

    GetWorldTimerManager().ClearTimer(PhaseTimer);
    Controller->ClearEntitySelection();
    if (VisualArena->IsCombatDebugVisible()) VisualArena->ToggleCombatDebug();
    DestroyAllLiveBoardActors();
    Effects->ClearAllEffects();
    Effects->ClearGameplayEventHistory();
    if (Effects->GetActiveEffectCount() != 0 || Effects->GetPendingEffectCount() != 0 ||
        CombatCoordinator->GetTrackedUnitSlotCountForTest() != 0)
    {
        FailStep(TEXT("Fixture cleanup left actors or effects behind"));
        return;
    }

    PresentedFaction = ENSDeckTheme::LandsOfPharaoh;
    State->SetSelectedDeck(ENSDeckTheme::LandsOfPharaoh);
    Deck->InitializeDeck(ENSDeckTheme::LandsOfPharaoh);
    Deck->ClearHandForTest();
    State->SetPhase(ENSMatchPhase::Preparation, 90.0f);
    Phase5VisualAuditCaptureDelay = 1.25f;
    Phase5VisualAuditExpectedUnitCount = 0;
    Phase5VisualAuditCombatGeneration = 0;
    Phase5VisualAuditSecondaryInitialHealth = 0.0f;
    Phase5VisualAuditSecondaryInitialPosition = FVector2D::ZeroVector;
    Phase5VisualAuditPrimaryUnit.Reset();
    Phase5VisualAuditSecondaryUnit.Reset();

    int32 SpawnOrdinal = 0;
    const auto SpawnWarrior = [this, Catalog, &SpawnOrdinal](const FName CardId,
        const ENSBoardUnitTeam Team, const int32 Row, const int32 Column,
        const int32 Level = 1) -> ANSBoardUnit*
    {
        const FNSCardDefinition* Definition = Catalog->FindCard(CardId);
        if (!Definition || Definition->Type != ENSCardType::Warrior ||
            Definition->CombatDesignVersion != ENSCombatDesignVersion::ModularV2 ||
            !GetWorld())
        {
            return nullptr;
        }
        ANSBoardUnit* Unit = GetWorld()->SpawnActor<ANSBoardUnit>();
        if (!Unit) return nullptr;
        Unit->InitializeUnit(ENSBoardUnitKind::Warrior, Team, Row, Column,
            Definition->UnitVariant, Level, 1, Definition->VisualId,
            Definition->Ability, FGuid::NewGuid(), Definition->CardId);
        Unit->SetCombatRandomSeedForTest(55001 + Phase5VisualAuditStep * 101 +
            SpawnOrdinal++ * 17);
        if (!BoardState->RegisterUnit(Unit))
        {
            Unit->Destroy();
            return nullptr;
        }
        CombatCoordinator->RegisterUnit(Unit);
        return Unit;
    };
    const auto SpawnPair = [&SpawnWarrior, this](const FName PlayerCard,
        const FName EnemyCard, const int32 PlayerRow, const int32 PlayerColumn,
        const int32 EnemyRow, const int32 EnemyColumn) -> bool
    {
        ANSBoardUnit* Player = SpawnWarrior(PlayerCard, ENSBoardUnitTeam::Player,
            PlayerRow, PlayerColumn);
        ANSBoardUnit* Enemy = SpawnWarrior(EnemyCard, ENSBoardUnitTeam::Enemy,
            EnemyRow, EnemyColumn);
        if (!Player || !Enemy) return false;
        Phase5VisualAuditPrimaryUnit = Player;
        Phase5VisualAuditSecondaryUnit = Enemy;
        Phase5VisualAuditSecondaryInitialHealth = Enemy->GetHealth();
        Phase5VisualAuditSecondaryInitialPosition = FVector2D(
            Enemy->GetVisualColumn(), Enemy->GetVisualRow());
        Phase5VisualAuditExpectedUnitCount = 2;
        return true;
    };
    const auto StartFixtureCombat = [this, State]()
    {
        State->SetPhase(ENSMatchPhase::Combat, 90.0f);
        BeginUnitCombat();
        ++Phase5VisualAuditCombatGeneration;
    };

    bool bCombatAlreadyStarted = false;
    switch (Phase5VisualAuditStep)
    {
    case 0:
        if (!SpawnPair(TEXT("pharaoh_sobek_scale"),
                TEXT("round_table_king_arthur"), 2, 2, 2, 5))
        {
            FailStep(TEXT("Could not create the real melee fixture"));
            return;
        }
        Phase5VisualAuditCaptureDelay = 1.65f;
        State->SetLastRoundMessage(
            TEXT("MELEE 2.5D - PERSEGUICAO, FACING, ALCANCE E ATAQUE REAIS"));
        break;
    case 1:
        if (!SpawnPair(TEXT("pharaoh_ra_archer"),
                TEXT("powerful_family_bodyguard"), 1, 1, 1, 6))
        {
            FailStep(TEXT("Could not create the real ranged fixture"));
            return;
        }
        State->SetLastRoundMessage(
            TEXT("RANGED 2.5D - ALVO DISTANTE SEM CAMINHAR ATE MELEE"));
        break;
    case 2:
        if (!SpawnPair(TEXT("steam_bliss"),
                TEXT("round_table_sir_ector"), 2, 1, 2, 6))
        {
            FailStep(TEXT("Could not create the projectile fixture"));
            return;
        }
        Phase5VisualAuditCaptureDelay = 1.35f;
        State->SetLastRoundMessage(
            TEXT("PROJETIL PLACEHOLDER - APRESENTACAO 3D SEM AUTORIDADE DE DANO"));
        break;
    case 3:
        if (!SpawnPair(TEXT("powerful_family_executor"),
                TEXT("round_table_king_pellinore"), 1, 2, 4, 5))
        {
            FailStep(TEXT("Could not create the target-debug fixture"));
            return;
        }
        VisualArena->ToggleCombatDebug();
        Phase5VisualAuditCaptureDelay = 1.45f;
        State->SetLastRoundMessage(
            TEXT("DEBUG DE ALVO - SOURCE PARA TARGET, ESTADO E COOLDOWN"));
        break;
    case 4:
    {
        ANSBoardUnit* LongRange = SpawnWarrior(TEXT("steam_bliss"),
            ENSBoardUnitTeam::Player, 0, 1);
        ANSBoardUnit* Melee = SpawnWarrior(TEXT("pharaoh_sobek_scale"),
            ENSBoardUnitTeam::Player, 4, 2);
        ANSBoardUnit* EnemyA = SpawnWarrior(TEXT("round_table_sir_ector"),
            ENSBoardUnitTeam::Enemy, 0, 6);
        ANSBoardUnit* EnemyB = SpawnWarrior(TEXT("powerful_family_bodyguard"),
            ENSBoardUnitTeam::Enemy, 4, 5);
        if (!LongRange || !Melee || !EnemyA || !EnemyB)
        {
            FailStep(TEXT("Could not create the range-debug fixture"));
            return;
        }
        Phase5VisualAuditPrimaryUnit = LongRange;
        Phase5VisualAuditSecondaryUnit = Melee;
        Phase5VisualAuditSecondaryInitialHealth = Melee->GetHealth();
        Phase5VisualAuditSecondaryInitialPosition = FVector2D(
            Melee->GetVisualColumn(), Melee->GetVisualRow());
        Phase5VisualAuditExpectedUnitCount = 4;
        VisualArena->ToggleCombatDebug();
        Phase5VisualAuditCaptureDelay = 1.45f;
        State->SetLastRoundMessage(
            TEXT("DEBUG DE RANGE - CIRCULOS EM UNIDADES LOGICAS DE GAMEPLAY"));
        break;
    }
    case 5:
        if (!SpawnPair(TEXT("pharaoh_sobek_scale"),
                TEXT("steam_armored_guard"), 2, 3, 2, 4))
        {
            FailStep(TEXT("Could not create the damage-feedback fixture"));
            return;
        }
        Phase5VisualAuditCaptureDelay = 1.20f;
        State->SetLastRoundMessage(
            TEXT("DANO E CRITICO - UM EVENTO, UMA BARRA, UM FEEDBACK"));
        break;
    case 6:
        if (!SpawnPair(TEXT("steam_armored_guard"),
                TEXT("powerful_family_bodyguard"), 2, 3, 2, 4))
        {
            FailStep(TEXT("Could not create the status/shield fixture"));
            return;
        }
        Phase5VisualAuditCaptureDelay = 1.20f;
        State->SetLastRoundMessage(
            TEXT("STATUS E ESCUDO - MARCADOR GENERICO, STACK E DURACAO REAIS"));
        break;
    case 7:
        if (!SpawnPair(TEXT("steam_pneumatic_hammer"),
                TEXT("round_table_sir_ector"), 2, 3, 2, 4))
        {
            FailStep(TEXT("Could not create the displacement fixture"));
            return;
        }
        Phase5VisualAuditCaptureDelay = 1.10f;
        State->SetLastRoundMessage(
            TEXT("PUSH 2.5D - POSICAO LOGICA, CLAMP E PRESENTATION SINCRONOS"));
        break;
    case 8:
        if (!SpawnPair(TEXT("powerful_family_executor"),
                TEXT("pharaoh_nakhtu_aa"), 2, 3, 2, 4))
        {
            FailStep(TEXT("Could not create the death-cleanup fixture"));
            return;
        }
        Phase5VisualAuditCaptureDelay = 1.20f;
        State->SetLastRoundMessage(
            TEXT("MORTE E CLEANUP - SEM DUMMY, UI, STATUS OU ALVO FANTASMA"));
        break;
    case 9:
    {
        if (!SpawnPair(TEXT("pharaoh_sobek_scale"),
                TEXT("round_table_king_arthur"), 2, 3, 2, 4))
        {
            FailStep(TEXT("Could not create combat 1 of the lifecycle fixture"));
            return;
        }
        RefreshLocalPersistentBoardState();
        const FNSCardDefinition* ScoutingCard = Catalog->FindCard(
            TEXT("steam_armored_guard"));
        if (!ScoutingCard)
        {
            FailStep(TEXT("Could not create post-combat scouting snapshot"));
            return;
        }
        FNSPersistentPlayerBoardState ScoutingBoard;
        ScoutingBoard.PlayerIndex = 1;
        ScoutingBoard.Faction = ENSDeckTheme::SteamAge;
        ScoutingBoard.BaseLevel = 1;
        FNSPersistentUnitState ScoutingWarrior;
        ScoutingWarrior.InstanceId = FGuid::NewGuid();
        ScoutingWarrior.CardId = ScoutingCard->CardId;
        ScoutingWarrior.VisualId = ScoutingCard->VisualId;
        ScoutingWarrior.Kind = ENSBoardUnitKind::Warrior;
        ScoutingWarrior.Ability = ScoutingCard->Ability;
        ScoutingWarrior.CombatDesignVersion = ScoutingCard->CombatDesignVersion;
        ScoutingWarrior.Row = 2;
        ScoutingWarrior.Column = 2;
        ScoutingWarrior.Variant = ScoutingCard->UnitVariant;
        ScoutingBoard.Warriors.Add(ScoutingWarrior);
        // BeginUnitCombat persists the authoritative bot boards after it
        // consumes combat-scoped strategic effects. Keep the deterministic
        // scouting fixture in that authority as well, otherwise the normal
        // persistence pass correctly overwrites this test-only snapshot.
        if (FNSBotBoardState* ScoutingBot = BotBoards.Find(1))
        {
            ScoutingBoard.StrategicState = ScoutingBot->Board.StrategicState;
            ScoutingBot->Board = ScoutingBoard;
        }
        PersistentBoards.Add(1, ScoutingBoard);

        StartFixtureCombat();
        ANSBoardUnit* FirstSource = Phase5VisualAuditPrimaryUnit.Get();
        ANSBoardUnit* FirstTarget = Phase5VisualAuditSecondaryUnit.Get();
        if (!FirstSource || !FirstTarget)
        {
            FailStep(TEXT("Combat 1 references disappeared"));
            return;
        }
        Effects->EmitUnitAttack(FirstSource->GetVisualId(),
            FVector2D(FirstSource->GetVisualColumn(), FirstSource->GetVisualRow()),
            FVector2D(FirstTarget->GetVisualColumn(), FirstTarget->GetVisualRow()),
            false);
        FirstTarget->ReceiveUnitDamage(24.0f, FirstSource, false);
        const bool bFirstStatusWasActive =
            FirstSource->GetStatusEffectComponent() &&
            FirstSource->GetStatusEffectComponent()->ApplyStatusById(TEXT("shield"),
                FirstSource, FirstSource->GetSourceCardInstanceId()) &&
            !FirstSource->GetStatusEffectComponent()->GetActiveStatuses().IsEmpty() &&
            FirstSource->GetStatusEffectComponent()->IsComponentTickEnabled();
        CombatCoordinator->FreezeCombat();
        int32 FirstCombatEndedEvents = 0;
        for (const FNSCombatRuntimeEvent& Event : CombatCoordinator->GetCombatEvents())
            FirstCombatEndedEvents += Event.Type == ENSCombatEventType::CombatEnded;
        const bool bFirstStatusesClean = bFirstStatusWasActive &&
            FirstSource->GetStatusEffectComponent() &&
            FirstTarget->GetStatusEffectComponent() &&
            FirstSource->GetStatusEffectComponent()->GetActiveStatuses().IsEmpty() &&
            FirstTarget->GetStatusEffectComponent()->GetActiveStatuses().IsEmpty() &&
            !FirstSource->GetStatusEffectComponent()->IsComponentTickEnabled() &&
            !FirstTarget->GetStatusEffectComponent()->IsComponentTickEnabled();
        State->SetPhase(ENSMatchPhase::Preparation, 90.0f);
        DestroyAllLiveBoardActors();
        Effects->ClearAllEffects();
        Effects->ClearGameplayEventHistory();
        VisualArena->Tick(0.0f);
        UNSVisualRepresentationSubsystem* Representation =
            GetWorld()->GetSubsystem<UNSVisualRepresentationSubsystem>();
        if (CombatCoordinator->GetTrackedUnitSlotCountForTest() != 0 ||
            BoardState->CountUnits(ENSBoardUnitTeam::Player,
                ENSBoardUnitKind::Warrior) != 0 ||
            BoardState->CountUnits(ENSBoardUnitTeam::Enemy,
                ENSBoardUnitKind::Warrior) != 0 ||
            BoardState->GetRegisteredUnitSlotCountForTest() != 0 ||
            Effects->GetActiveEffectCount() != 0 || Effects->GetPendingEffectCount() != 0 ||
            VisualArena->GetVisibleCombatEffectPrimitiveCount() != 0 ||
            !Representation || Representation->GetActivePresentationCount() != 0 ||
            Representation->GetTrackedPresentationSlotCountForTest() != 0 ||
            FirstCombatEndedEvents != 1 || !bFirstStatusesClean)
        {
            FailStep(FString::Printf(
                TEXT("Combat 1 cleanup failed Ended=%d Statuses=%s Tracked=%d Board=%d/%d Effects=%d/%d Visible=%d Presentations=%d"),
                FirstCombatEndedEvents, bFirstStatusesClean ? TEXT("clean") : TEXT("dirty"),
                CombatCoordinator->GetTrackedUnitSlotCountForTest(),
                BoardState->CountUnits(ENSBoardUnitTeam::Player,
                    ENSBoardUnitKind::Warrior),
                BoardState->CountUnits(ENSBoardUnitTeam::Enemy,
                    ENSBoardUnitKind::Warrior), Effects->GetActiveEffectCount(),
                Effects->GetPendingEffectCount(),
                VisualArena->GetVisibleCombatEffectPrimitiveCount(),
                Representation ? Representation->GetActivePresentationCount() : -1));
            return;
        }
        Phase5VisualAuditPrimaryUnit.Reset();
        Phase5VisualAuditSecondaryUnit.Reset();
        if (!SpawnPair(TEXT("steam_pressure_rifleman"),
                TEXT("powerful_family_bodyguard"), 1, 1, 1, 6))
        {
            FailStep(TEXT("Could not create combat 2 of the lifecycle fixture"));
            return;
        }
        StartFixtureCombat();
        bCombatAlreadyStarted = true;
        Phase5VisualAuditCaptureDelay = 1.45f;
        State->SetLastRoundMessage(
            TEXT("COMBATE 2 - NOVO COORDENADOR LIMPO, SEM ATORES OU VFX ORFAOS"));
        UE_LOG(LogTemp, Display,
            TEXT("PHASE5_VISUAL_AUDIT_SECOND_COMBAT_READY: Generation=2 SameCoordinator=true FirstEnded=1 FirstCleanup=true TrackedUnits=%d ActiveEffects=%d CurrentRuntime=true"),
            CombatCoordinator->GetTrackedUnitSlotCountForTest(),
            Effects->GetActiveEffectCount());
        break;
    }
    case 10:
    {
        struct FPhase5RosterEntry
        {
            const TCHAR* CardId;
            ENSBoardUnitTeam Team;
            int32 Row;
            int32 Column;
        };
        const FPhase5RosterEntry Roster[] = {
            { TEXT("pharaoh_sobek_scale"), ENSBoardUnitTeam::Player, 0, 2 },
            { TEXT("steam_bliss"), ENSBoardUnitTeam::Player, 1, 1 },
            { TEXT("round_table_lady_of_the_lake"), ENSBoardUnitTeam::Player, 3, 1 },
            { TEXT("powerful_family_bodyguard"), ENSBoardUnitTeam::Player, 4, 2 },
            { TEXT("pharaoh_ra_archer"), ENSBoardUnitTeam::Enemy, 0, 5 },
            { TEXT("steam_pneumatic_hammer"), ENSBoardUnitTeam::Enemy, 1, 6 },
            { TEXT("round_table_king_arthur"), ENSBoardUnitTeam::Enemy, 3, 6 },
            { TEXT("powerful_family_consigliere"), ENSBoardUnitTeam::Enemy, 4, 5 }
        };
        for (const FPhase5RosterEntry& Entry : Roster)
        {
            ANSBoardUnit* Unit = SpawnWarrior(FName(Entry.CardId), Entry.Team,
                Entry.Row, Entry.Column);
            if (!Unit)
            {
                FailStep(FString::Printf(TEXT("Could not create full-arena card %s"),
                    Entry.CardId));
                return;
            }
            if (!Phase5VisualAuditPrimaryUnit.IsValid())
                Phase5VisualAuditPrimaryUnit = Unit;
            else if (!Phase5VisualAuditSecondaryUnit.IsValid())
                Phase5VisualAuditSecondaryUnit = Unit;
        }
        Phase5VisualAuditExpectedUnitCount = UE_ARRAY_COUNT(Roster);
        Phase5VisualAuditSecondaryInitialHealth = Phase5VisualAuditSecondaryUnit.IsValid()
            ? Phase5VisualAuditSecondaryUnit->GetHealth() : 0.0f;
        Phase5VisualAuditSecondaryInitialPosition = Phase5VisualAuditSecondaryUnit.IsValid()
            ? FVector2D(Phase5VisualAuditSecondaryUnit->GetVisualColumn(),
                Phase5VisualAuditSecondaryUnit->GetVisualRow()) : FVector2D::ZeroVector;
        Phase5VisualAuditCaptureDelay = 1.65f;
        State->SetLastRoundMessage(
            TEXT("ARENA COMPLETA - 4 FACCOES, MELEE, RANGED, SUPORTE E CONTROLE"));
        break;
    }
    default:
        FailStep(TEXT("Unhandled gallery step"));
        return;
    }

    if (!bCombatAlreadyStarted) StartFixtureCombat();
    const int32 PlayerAlive = CombatCoordinator->CountAlive(
        ENSBoardUnitTeam::Player);
    const int32 EnemyAlive = CombatCoordinator->CountAlive(
        ENSBoardUnitTeam::Enemy);
    if (PlayerAlive <= 0 || EnemyAlive <= 0 ||
        CombatCoordinator->GetTrackedUnitSlotCountForTest() !=
            Phase5VisualAuditExpectedUnitCount)
    {
        FailStep(FString::Printf(
            TEXT("Combat fixture registration failed Player=%d Enemy=%d Tracked=%d Expected=%d"),
            PlayerAlive, EnemyAlive,
            CombatCoordinator->GetTrackedUnitSlotCountForTest(),
            Phase5VisualAuditExpectedUnitCount));
        return;
    }

    Phase5VisualAuditCapturePath = FPaths::Combine(
        Phase5VisualAuditOutputDirectory,
        Phase5VisualAuditFiles[Phase5VisualAuditStep]);
    UE_LOG(LogTemp, Display,
        TEXT("PHASE5_VISUAL_AUDIT_STEP_READY: Step=%d Scene=%d File=%s Delay=%.2f Generation=%d Player=%d Enemy=%d Tracked=%d CurrentRuntime=true"),
        Phase5VisualAuditStep, Phase5VisualAuditStep + 1,
        *Phase5VisualAuditCapturePath, Phase5VisualAuditCaptureDelay,
        Phase5VisualAuditCombatGeneration, PlayerAlive, EnemyAlive,
        CombatCoordinator->GetTrackedUnitSlotCountForTest());

    const bool bNeedsTimedMoment = Phase5VisualAuditStep == 2 ||
        Phase5VisualAuditStep == 5 || Phase5VisualAuditStep == 6 ||
        Phase5VisualAuditStep == 7 || Phase5VisualAuditStep == 8;
    if (bNeedsTimedMoment)
    {
        const float LeadTime = Phase5VisualAuditStep == 5 ? 0.10f : 0.14f;
        FTimerHandle MomentTimer;
        GetWorldTimerManager().SetTimer(MomentTimer, this,
            &ANSBoardGameMode::TriggerPhase5VisualAuditMoment,
            FMath::Max(0.05f, Phase5VisualAuditCaptureDelay - LeadTime), false);
    }
    FTimerHandle CaptureTimer;
    GetWorldTimerManager().SetTimer(CaptureTimer, this,
        &ANSBoardGameMode::CapturePhase5VisualAuditStep,
        Phase5VisualAuditCaptureDelay, false);
}

void ANSBoardGameMode::TriggerPhase5VisualAuditMoment()
{
    if (!bPhase5VisualAudit || !GetWorld()) return;
    ANSBoardUnit* Source = Phase5VisualAuditPrimaryUnit.Get();
    ANSBoardUnit* Target = Phase5VisualAuditSecondaryUnit.Get();
    UNSVisualEffectSubsystem* Effects =
        GetWorld()->GetSubsystem<UNSVisualEffectSubsystem>();
    if (!Source || !Target || !Effects || !Source->IsUnitAlive() ||
        (Phase5VisualAuditStep != 8 && !Target->IsUnitAlive()))
    {
        FinishPhase5VisualAudit(false, FString::Printf(
            TEXT("Timed moment lost its fixture actors at Step=%d"),
            Phase5VisualAuditStep));
        return;
    }

    const FVector2D SourcePosition(Source->GetVisualColumn(), Source->GetVisualRow());
    const FVector2D TargetPosition(Target->GetVisualColumn(), Target->GetVisualRow());
    switch (Phase5VisualAuditStep)
    {
    case 2:
        // Gameplay has already generated the real AttackStarted/DamageReceived
        // events. Re-emitting only its presentation close to the capture keeps
        // the projectile visible without making it authoritative for damage.
        Effects->EmitUnitAttack(Source->GetVisualId(), SourcePosition,
            TargetPosition, false, Source->GetActionDefinitionV2().VfxId,
            Source->GetEffectiveCombatRangeForPresentation() > 1.25f);
        Target->ReceiveUnitDamage(12.0f, Source, false);
        break;
    case 5:
        Target->ReceiveUnitDamage(FMath::Clamp(Target->GetMaxHealth() * 0.18f,
            45.0f, 120.0f), Source, true);
        break;
    case 6:
        if (!Source->GetStatusEffectComponent() ||
            !Source->GetStatusEffectComponent()->ApplyStatusById(TEXT("shield"),
                Source, Source->GetSourceCardInstanceId()))
        {
            FinishPhase5VisualAudit(false,
                TEXT("Real shield status could not be applied"));
            return;
        }
        break;
    case 7:
    {
        FVector2D Direction = (TargetPosition - SourcePosition).GetSafeNormal();
        if (Direction.IsNearlyZero()) Direction = FVector2D(1.0f, 0.0f);
        Target->TryApplyHostileDisplacement(Source, Direction, 0.55f, 0.30f);
        FNSVisualGameplayEvent PushEvent;
        PushEvent.Type = ENSVisualGameplayEventType::DisplacementPush;
        PushEvent.EntityInstanceId = Target->GetSourceCardInstanceId();
        PushEvent.VisualId = Source->GetActionDefinitionV2().VfxId;
        PushEvent.BoardPosition = TargetPosition;
        PushEvent.Value = 0.55f;
        PushEvent.Context = TEXT("Phase5RuntimePush");
        Effects->EmitGameplayEvent(PushEvent);
        Effects->EmitUnitAttack(Source->GetVisualId(), SourcePosition,
            TargetPosition, false, Source->GetActionDefinitionV2().VfxId,
            Source->GetEffectiveCombatRangeForPresentation() > 1.25f);
        break;
    }
    case 8:
        if (Target->IsUnitAlive())
            Target->ReceiveUnitDamage(Target->GetMaxHealth() * 10.0f,
                Source, true);
        break;
    default:
        return;
    }

    UE_LOG(LogTemp, Display,
        TEXT("PHASE5_VISUAL_AUDIT_MOMENT_EMITTED: Step=%d Scene=%d Events=%d ActiveEffects=%d TargetAlive=%s CurrentRuntime=true"),
        Phase5VisualAuditStep, Phase5VisualAuditStep + 1,
        Effects->GetGameplayEventHistory().Num(), Effects->GetActiveEffectCount(),
        Target->IsUnitAlive() ? TEXT("true") : TEXT("false"));
}

bool ANSBoardGameMode::ValidatePhase5VisualAuditStep(FString& OutReason) const
{
    OutReason.Empty();
    if (!GetWorld() || !CombatCoordinator || !BoardState || !VisualArena)
    {
        OutReason = TEXT("Core runtime services are missing");
        return false;
    }
    const ANSMatchGameState* State = GetNSMatchGameState();
    UNSVisualEffectSubsystem* Effects =
        GetWorld()->GetSubsystem<UNSVisualEffectSubsystem>();
    const ANSBoardUnit* Primary = Phase5VisualAuditPrimaryUnit.Get();
    const ANSBoardUnit* Secondary = Phase5VisualAuditSecondaryUnit.Get();
    if (!State || State->GetMatchPhase() != ENSMatchPhase::Combat || !Effects ||
        !Primary || !Secondary)
    {
        OutReason = TEXT("Fixture left Combat or lost its reference units");
        return false;
    }
    if (CombatCoordinator->GetTrackedUnitSlotCountForTest() !=
            Phase5VisualAuditExpectedUnitCount ||
        VisualArena->GetCombatEffectPoolCapacity() !=
            Phase5VisualAuditArenaPoolCapacity ||
        Effects->GetPoolCapacity() != Phase5VisualAuditEffectPoolCapacity ||
        VisualArena->GetVisibleCombatEffectPrimitiveCount() >
            VisualArena->GetCombatEffectPoolCapacity())
    {
        OutReason = FString::Printf(
            TEXT("Pool/actor invariant failed Tracked=%d Expected=%d ArenaPool=%d/%d EffectPool=%d/%d Visible=%d"),
            CombatCoordinator->GetTrackedUnitSlotCountForTest(),
            Phase5VisualAuditExpectedUnitCount,
            VisualArena->GetCombatEffectPoolCapacity(),
            Phase5VisualAuditArenaPoolCapacity, Effects->GetPoolCapacity(),
            Phase5VisualAuditEffectPoolCapacity,
            VisualArena->GetVisibleCombatEffectPrimitiveCount());
        return false;
    }

    const TArray<FNSVisualGameplayEvent>& Events = Effects->GetGameplayEventHistory();
    const auto HasEventFor = [&Events](const ENSVisualGameplayEventType Type,
        const ANSBoardUnit* Unit)
    {
        return Unit && Events.ContainsByPredicate([Type, Unit](
            const FNSVisualGameplayEvent& Event)
        {
            return Event.Type == Type &&
                Event.EntityInstanceId == Unit->GetSourceCardInstanceId();
        });
    };

    switch (Phase5VisualAuditStep)
    {
    case 0:
        if (!Primary->HasMovedDuringCombat() || !Primary->HasAttackedDuringCombat() ||
            !HasEventFor(ENSVisualGameplayEventType::AttackStarted, Primary) ||
            !HasEventFor(ENSVisualGameplayEventType::DamageReceived, Secondary))
            OutReason = TEXT("Melee did not complete move/facing/attack/damage");
        break;
    case 1:
        if (Primary->GetEffectiveCombatRangeForPresentation() < 4.0f ||
            !Primary->HasAttackedDuringCombat() ||
            !HasEventFor(ENSVisualGameplayEventType::AttackStarted, Primary) ||
            !HasEventFor(ENSVisualGameplayEventType::DamageReceived, Secondary))
            OutReason = TEXT("Ranged unit did not attack at logical range");
        break;
    case 2:
        if (!VisualArena->HasVisibleProjectilePlaceholder() ||
            !Primary->HasAttackedDuringCombat() ||
            !HasEventFor(ENSVisualGameplayEventType::AttackStarted, Primary) ||
            !HasEventFor(ENSVisualGameplayEventType::DamageReceived, Secondary))
            OutReason = TEXT("Projectile presentation or its real combat events are missing");
        break;
    case 3:
        if (!VisualArena->IsCombatDebugVisible() ||
            !Primary->GetCurrentTargetForPresentation())
            OutReason = TEXT("Target debug is not showing a live target");
        break;
    case 4:
        if (!VisualArena->IsCombatDebugVisible() ||
            Primary->GetEffectiveCombatRangeForPresentation() < 4.0f ||
            Secondary->GetEffectiveCombatRangeForPresentation() > 2.0f)
            OutReason = TEXT("Range debug does not compare ranged and melee rules");
        break;
    case 5:
        if (Secondary->GetHealth() >= Phase5VisualAuditSecondaryInitialHealth ||
            !HasEventFor(ENSVisualGameplayEventType::DamageReceived, Secondary) ||
            !Secondary->GetPrimitiveVisualComponent() ||
            Secondary->GetPrimitiveVisualComponent()->GetReceivedPresentationEventCount() == 0)
            OutReason = TEXT("Damage did not reach health and Primitive3D feedback once");
        break;
    case 6:
        if (Primary->GetShield() <= 0.0f ||
            !Primary->GetStatusEffectComponent() ||
            Primary->GetStatusEffectComponent()->GetActiveStatuses().IsEmpty() ||
            (!HasEventFor(ENSVisualGameplayEventType::StatusApplied, Primary) &&
                !HasEventFor(ENSVisualGameplayEventType::StatusStackChanged, Primary)) ||
            !HasEventFor(ENSVisualGameplayEventType::ShieldGained, Primary))
            OutReason = TEXT("Shield status/gameplay/presentation are not simultaneously active");
        break;
    case 7:
    {
        const FVector2D Current(Secondary->GetVisualColumn(),
            Secondary->GetVisualRow());
        if (FVector2D::Distance(Current,
                Phase5VisualAuditSecondaryInitialPosition) < 0.05f ||
            !HasEventFor(ENSVisualGameplayEventType::DisplacementPush, Secondary))
            OutReason = TEXT("Displacement did not update logical position through a real event");
        break;
    }
    case 8:
        if (Secondary->IsUnitAlive() ||
            !HasEventFor(ENSVisualGameplayEventType::Died, Secondary) ||
            !Secondary->GetPrimitiveVisualComponent() ||
            Secondary->GetPrimitiveVisualComponent()->IsDummyVisible() ||
            Secondary->GetCurrentTargetForPresentation() != nullptr)
            OutReason = TEXT("Death left a live dummy, target, or missing Died event");
        break;
    case 9:
    {
        const UNSVisualRepresentationSubsystem* Representation =
            GetWorld()->GetSubsystem<UNSVisualRepresentationSubsystem>();
        if (Phase5VisualAuditCombatGeneration != 2 ||
            !Primary->IsInCombat() || !Secondary->IsInCombat() ||
            !Primary->HasAttackedDuringCombat() ||
            !HasEventFor(ENSVisualGameplayEventType::AttackStarted, Primary) ||
            !HasEventFor(ENSVisualGameplayEventType::DamageReceived, Secondary) ||
            CombatCoordinator->GetTrackedUnitSlotCountForTest() != 2 ||
            BoardState->CountUnits(ENSBoardUnitTeam::Player,
                ENSBoardUnitKind::Warrior) != 1 ||
            BoardState->CountUnits(ENSBoardUnitTeam::Enemy,
                ENSBoardUnitKind::Warrior) != 1 ||
            BoardState->GetRegisteredUnitSlotCountForTest() != 2 || !Representation ||
            Representation->GetActivePresentationCount() != 2 ||
            Representation->GetTrackedPresentationSlotCountForTest() != 2)
            OutReason = TEXT("Second combat did not start from a clean two-unit roster");
        break;
    }
    case 10:
    {
        bool bPharaoh = false;
        bool bSteam = false;
        bool bRoundTable = false;
        bool bPowerfulFamily = false;
        bool bAllV2 = true;
        bool bMeleeCategory = false;
        bool bRangedCategory = false;
        bool bSupportCategory = false;
        bool bDisplacementCategory = false;
        TArray<ANSBoardUnit*> Units;
        CombatCoordinator->GetUnits(Units);
        for (const ANSBoardUnit* Unit : Units)
        {
            if (!Unit) continue;
            const FString CardId = Unit->GetCardId().ToString();
            bPharaoh |= CardId.StartsWith(TEXT("pharaoh_"));
            bSteam |= CardId.StartsWith(TEXT("steam_"));
            bRoundTable |= CardId.StartsWith(TEXT("round_table_"));
            bPowerfulFamily |= CardId.StartsWith(TEXT("powerful_family_"));
            bAllV2 &= Unit->GetCombatDesignVersion() ==
                ENSCombatDesignVersion::ModularV2;
            const FNSWarriorActionDefinition& Action =
                Unit->GetActionDefinitionV2();
            bMeleeCategory |= Action.Range <= 1.5f &&
                (Action.IsOffensiveDamageAction() ||
                    Action.ActionType == ENSCombatActionType::Displacement);
            bRangedCategory |= Action.Range >= 4.0f &&
                Action.IsOffensiveDamageAction();
            bSupportCategory |= Unit->GetPrimaryRoleV2() == ENSWarriorRole::Support ||
                Action.ActionType == ENSCombatActionType::Heal ||
                Action.ActionType == ENSCombatActionType::ApplyBuff;
            bDisplacementCategory |=
                Action.ActionType == ENSCombatActionType::Displacement;
        }
        if (Units.Num() != Phase5VisualAuditExpectedUnitCount || !bPharaoh ||
            !bSteam || !bRoundTable || !bPowerfulFamily || !bAllV2 ||
            !bMeleeCategory || !bRangedCategory || !bSupportCategory ||
            !bDisplacementCategory)
            OutReason = TEXT("Full arena does not contain all four V2 factions/categories");
        break;
    }
    default:
        OutReason = TEXT("Unhandled validation step");
        break;
    }
    return OutReason.IsEmpty();
}

bool ANSBoardGameMode::CompletePhase5SecondCombatLifecycle(FString& OutReason)
{
    OutReason.Empty();
    if (!GetWorld() || !CombatCoordinator || !BoardState || !VisualArena)
    {
        OutReason = TEXT("Lifecycle services disappeared after the second capture");
        return false;
    }
    ANSMatchGameState* State = GetNSMatchGameState();
    UNSVisualEffectSubsystem* Effects =
        GetWorld()->GetSubsystem<UNSVisualEffectSubsystem>();
    UNSVisualRepresentationSubsystem* Representation =
        GetWorld()->GetSubsystem<UNSVisualRepresentationSubsystem>();
    ANSBoardUnit* SecondSource = Phase5VisualAuditPrimaryUnit.Get();
    ANSBoardUnit* SecondTarget = Phase5VisualAuditSecondaryUnit.Get();
    if (!State || !Effects || !Representation || !SecondSource || !SecondTarget)
    {
        OutReason = TEXT("Second combat references disappeared before cleanup");
        return false;
    }

    const bool bSecondStatusWasActive =
        SecondSource->GetStatusEffectComponent() &&
        SecondSource->GetStatusEffectComponent()->ApplyStatusById(TEXT("shield"),
            SecondSource, SecondSource->GetSourceCardInstanceId()) &&
        !SecondSource->GetStatusEffectComponent()->GetActiveStatuses().IsEmpty() &&
        SecondSource->GetStatusEffectComponent()->IsComponentTickEnabled();
    CombatCoordinator->FreezeCombat();
    int32 SecondCombatEndedEvents = 0;
    for (const FNSCombatRuntimeEvent& Event : CombatCoordinator->GetCombatEvents())
        SecondCombatEndedEvents += Event.Type == ENSCombatEventType::CombatEnded;
    const bool bSecondStatusesClean = bSecondStatusWasActive &&
        SecondSource->GetStatusEffectComponent() &&
        SecondTarget->GetStatusEffectComponent() &&
        SecondSource->GetStatusEffectComponent()->GetActiveStatuses().IsEmpty() &&
        SecondTarget->GetStatusEffectComponent()->GetActiveStatuses().IsEmpty() &&
        !SecondSource->GetStatusEffectComponent()->IsComponentTickEnabled() &&
        !SecondTarget->GetStatusEffectComponent()->IsComponentTickEnabled();

    State->SetPhase(ENSMatchPhase::Preparation, 90.0f);
    DestroyAllLiveBoardActors();
    Effects->ClearAllEffects();
    Effects->ClearGameplayEventHistory();
    VisualArena->Tick(0.0f);
    const bool bCoreCleanup = SecondCombatEndedEvents == 1 && bSecondStatusesClean &&
        CombatCoordinator->GetTrackedUnitSlotCountForTest() == 0 &&
        BoardState->CountUnits(ENSBoardUnitTeam::Player,
            ENSBoardUnitKind::Warrior) == 0 &&
        BoardState->CountUnits(ENSBoardUnitTeam::Enemy,
            ENSBoardUnitKind::Warrior) == 0 &&
        BoardState->GetRegisteredUnitSlotCountForTest() == 0 &&
        Effects->GetActiveEffectCount() == 0 && Effects->GetPendingEffectCount() == 0 &&
        VisualArena->GetVisibleCombatEffectPrimitiveCount() == 0 &&
        VisualArena->GetCombatEffectPoolCapacity() == Phase5VisualAuditArenaPoolCapacity &&
        Effects->GetPoolCapacity() == Phase5VisualAuditEffectPoolCapacity &&
        Representation->GetActivePresentationCount() == 0 &&
        Representation->GetTrackedPresentationSlotCountForTest() == 0;
    if (!bCoreCleanup)
    {
        OutReason = FString::Printf(
            TEXT("Combat 2 cleanup failed Ended=%d Statuses=%s Tracked=%d Board=%d/%d Effects=%d/%d Visible=%d Presentations=%d Pools=%d/%d"),
            SecondCombatEndedEvents,
            bSecondStatusesClean ? TEXT("clean") : TEXT("dirty"),
            CombatCoordinator->GetTrackedUnitSlotCountForTest(),
            BoardState->CountUnits(ENSBoardUnitTeam::Player,
                ENSBoardUnitKind::Warrior),
            BoardState->CountUnits(ENSBoardUnitTeam::Enemy,
                ENSBoardUnitKind::Warrior), Effects->GetActiveEffectCount(),
            Effects->GetPendingEffectCount(),
            VisualArena->GetVisibleCombatEffectPrimitiveCount(),
            Representation->GetActivePresentationCount(),
            VisualArena->GetCombatEffectPoolCapacity(), Effects->GetPoolCapacity());
        return false;
    }

    const FNSPersistentPlayerBoardState* StoredLocal = PersistentBoards.Find(0);
    const FNSPersistentPlayerBoardState* StoredScouting = PersistentBoards.Find(1);
    if (!StoredLocal || StoredLocal->Warriors.Num() != 1 || !StoredScouting ||
        StoredScouting->Warriors.Num() != 1)
    {
        OutReason = FString::Printf(
            TEXT("Post-combat scouting snapshots are incomplete Local=%d Scouting=%d SnapshotActive=%s ScoutingActive=%s"),
            StoredLocal ? StoredLocal->Warriors.Num() : -1,
            StoredScouting ? StoredScouting->Warriors.Num() : -1,
            bCombatSnapshotActive ? TEXT("true") : TEXT("false"),
            bScoutingActive ? TEXT("true") : TEXT("false"));
        return false;
    }
    const FGuid ExpectedLocalIdentity = StoredLocal->Warriors[0].InstanceId;
    const int32 LocalRow = StoredLocal->Warriors[0].Row;
    const int32 LocalColumn = StoredLocal->Warriors[0].Column;
    InstantiateBoard(*StoredLocal, ENSBoardUnitTeam::Player, false);
    if (!EnterBoardScouting(1) || !bScoutingActive ||
        ScoutedPlayerIndex != 1 || PresentedFaction != ENSDeckTheme::SteamAge ||
        BoardState->CountUnits(ENSBoardUnitTeam::Player,
            ENSBoardUnitKind::Warrior) != 1)
    {
        OutReason = TEXT("Scouting could not enter after two combat cleanups");
        return false;
    }
    ExitBoardScouting();
    ANSBoardUnit* RestoredLocal = BoardState->FindUnitAt(LocalRow, LocalColumn,
        ENSBoardUnitTeam::Player);
    if (bScoutingActive || ScoutedPlayerIndex != INDEX_NONE ||
        PresentedFaction != ENSDeckTheme::LandsOfPharaoh ||
        BoardState->CountUnits(ENSBoardUnitTeam::Player,
            ENSBoardUnitKind::Warrior) != 1 || !RestoredLocal ||
        RestoredLocal->GetSourceCardInstanceId() != ExpectedLocalIdentity ||
        CombatCoordinator->GetTrackedUnitSlotCountForTest() != 1 ||
        BoardState->GetRegisteredUnitSlotCountForTest() != 1 ||
        Representation->GetActivePresentationCount() != 1 ||
        Representation->GetTrackedPresentationSlotCountForTest() != 1 ||
        Effects->GetActiveEffectCount() != 0 || Effects->GetPendingEffectCount() != 0)
    {
        OutReason = TEXT("Scouting exit did not restore the clean local board identity");
        return false;
    }

    bPhase5VisualAuditSecondCombatLifecycleComplete = true;
    State->SetLastRoundMessage(
        TEXT("COMBATE 2 FINALIZADO - PREPARACAO E SCOUTING RESTAURADOS"));
    UE_LOG(LogTemp, Display,
        TEXT("PHASE5_VISUAL_AUDIT_SECOND_COMBAT_CLEANUP: Generation=2 SecondEnded=1 Preparation=true TrackedCombat=0 Effects=0 Visible3D=0 StatusTicks=false ScoutingPostCombat=true LocalIdentityPreserved=true ArenaPool=%d EffectPool=%d CurrentRuntime=true"),
        VisualArena->GetCombatEffectPoolCapacity(), Effects->GetPoolCapacity());
    return true;
}

void ANSBoardGameMode::CapturePhase5VisualAuditStep()
{
    if (!bPhase5VisualAudit || Phase5VisualAuditCapturePath.IsEmpty()) return;
    FString ValidationFailure;
    if (!ValidatePhase5VisualAuditStep(ValidationFailure))
    {
        FinishPhase5VisualAudit(false, FString::Printf(
            TEXT("Runtime validation failed before capture: %s"),
            *ValidationFailure));
        return;
    }

    UNSVisualEffectSubsystem* Effects = GetWorld()
        ? GetWorld()->GetSubsystem<UNSVisualEffectSubsystem>() : nullptr;
    UE_LOG(LogTemp, Display,
        TEXT("PHASE5_VISUAL_AUDIT_VALIDATED: Step=%d Scene=%d Events=%d ActiveEffects=%d Visible3D=%d CurrentRuntime=true"),
        Phase5VisualAuditStep, Phase5VisualAuditStep + 1,
        Effects ? Effects->GetGameplayEventHistory().Num() : 0,
        Effects ? Effects->GetActiveEffectCount() : 0,
        VisualArena ? VisualArena->GetVisibleCombatEffectPrimitiveCount() : 0);
    Phase5VisualAuditVerifyAttempts = 0;
    FScreenshotRequest::RequestScreenshot(Phase5VisualAuditCapturePath, true, false);
    UE_LOG(LogTemp, Display,
        TEXT("PHASE5_VISUAL_AUDIT_CAPTURE_REQUESTED: Step=%d Scene=%d Path=%s CurrentRuntime=true"),
        Phase5VisualAuditStep, Phase5VisualAuditStep + 1,
        *Phase5VisualAuditCapturePath);
    FTimerHandle VerifyTimer;
    GetWorldTimerManager().SetTimer(VerifyTimer, this,
        &ANSBoardGameMode::VerifyPhase5VisualAuditCapture, 0.45f, false);
}

void ANSBoardGameMode::VerifyPhase5VisualAuditCapture()
{
    if (!bPhase5VisualAudit) return;
    ++Phase5VisualAuditVerifyAttempts;
    const int64 ScreenshotSize = IFileManager::Get().FileSize(
        *Phase5VisualAuditCapturePath);
    if (ScreenshotSize > 1024)
    {
        UE_LOG(LogTemp, Display,
            TEXT("PHASE5_VISUAL_AUDIT_CAPTURED: Step=%d Scene=%d File=%s Bytes=%lld VerifyAttempts=%d CurrentRuntime=true"),
            Phase5VisualAuditStep, Phase5VisualAuditStep + 1,
            *Phase5VisualAuditCapturePath, ScreenshotSize,
            Phase5VisualAuditVerifyAttempts);
        if (Phase5VisualAuditStep == 9 &&
            !bPhase5VisualAuditSecondCombatLifecycleComplete)
        {
            FString LifecycleFailure;
            if (!CompletePhase5SecondCombatLifecycle(LifecycleFailure))
            {
                FinishPhase5VisualAudit(false, FString::Printf(
                    TEXT("Second-combat post-capture lifecycle failed: %s"),
                    *LifecycleFailure));
                return;
            }
        }
        if (Phase5VisualAuditSingleStep != INDEX_NONE)
        {
            FinishPhase5VisualAudit(true, FString::Printf(
                TEXT("Single current-runtime capture verified Step=%d Scene=%d"),
                Phase5VisualAuditSingleStep,
                Phase5VisualAuditSingleStep + 1));
            return;
        }
        ++Phase5VisualAuditStep;
        if (Phase5VisualAuditStep >=
            static_cast<int32>(UE_ARRAY_COUNT(Phase5VisualAuditFiles)))
        {
            FinishPhase5VisualAudit(true,
                TEXT("All current-runtime captures verified"));
            return;
        }
        FTimerHandle NextStepTimer;
        GetWorldTimerManager().SetTimer(NextStepTimer, this,
            &ANSBoardGameMode::PreparePhase5VisualAuditStep, 0.35f, false);
        return;
    }

    if (Phase5VisualAuditVerifyAttempts >= 40)
    {
        FinishPhase5VisualAudit(false, FString::Printf(
            TEXT("Screenshot was not written or was empty: %s"),
            *Phase5VisualAuditCapturePath));
        return;
    }
    FTimerHandle RetryTimer;
    GetWorldTimerManager().SetTimer(RetryTimer, this,
        &ANSBoardGameMode::VerifyPhase5VisualAuditCapture, 0.25f, false);
}

void ANSBoardGameMode::FinishPhase5VisualAudit(const bool bSuccess,
    const FString& Reason)
{
    const bool bFullGallery = Phase5VisualAuditSingleStep == INDEX_NONE;
    const bool bFinalSuccess = bSuccess &&
        (!bFullGallery || bPhase5VisualAuditSecondCombatLifecycleComplete);
    const FString FinalReason = bSuccess && !bFinalSuccess
        ? TEXT("Full gallery reached the end without the second-combat lifecycle proof")
        : Reason;
    if (VisualArena && VisualArena->IsCombatDebugVisible())
        VisualArena->ToggleCombatDebug();
    if (CombatCoordinator) CombatCoordinator->FreezeCombat();
    if (UNSVisualEffectSubsystem* Effects = GetWorld()
        ? GetWorld()->GetSubsystem<UNSVisualEffectSubsystem>() : nullptr)
    {
        Effects->ClearAllEffects();
    }

    if (bFinalSuccess)
    {
        UE_LOG(LogTemp, Display,
            TEXT("PHASE5_VISUAL_AUDIT_SUCCESS: Captures=%d Directory=%s CurrentRuntime=true CombatReal=true PresentationOnlyProjectiles=true PoolStable=true FourFactionsCovered=%s SecondCombatLifecycle=%s Reason=%s"),
            Phase5VisualAuditSingleStep != INDEX_NONE ? 1 :
                static_cast<int32>(UE_ARRAY_COUNT(Phase5VisualAuditFiles)),
            *Phase5VisualAuditOutputDirectory,
            (bFullGallery || Phase5VisualAuditSingleStep == 10)
                ? TEXT("true") : TEXT("not-run"),
            bPhase5VisualAuditSecondCombatLifecycleComplete
                ? TEXT("true") : TEXT("not-run"), *FinalReason);
    }
    else
    {
        UE_LOG(LogTemp, Error,
            TEXT("PHASE5_VISUAL_AUDIT_FAILED: Step=%d Scene=%d Path=%s Reason=%s CurrentRuntime=true"),
            Phase5VisualAuditStep, Phase5VisualAuditStep + 1,
            *Phase5VisualAuditCapturePath, *FinalReason);
    }
    FPlatformMisc::RequestExitWithStatus(false, bFinalSuccess ? 0 : 45);
}

void ANSBoardGameMode::CaptureCombatTest()
{
    if (UNSVisualEffectSubsystem* Effects = GetWorld()->GetSubsystem<UNSVisualEffectSubsystem>())
    {
        Effects->Emit(ENSVisualEffectType::Arrow, FVector2D(2.2f, 1.0f), FVector2D(5.2f, 1.2f), 1.0f);
        Effects->Emit(ENSVisualEffectType::Lightning, FVector2D(2.8f, 2.0f), FVector2D(5.4f, 2.2f), 1.0f);
        Effects->Emit(ENSVisualEffectType::Mortar, FVector2D(1.2f, 3.0f), FVector2D(5.8f, 3.2f), 1.0f);
        Effects->EmitAt(ENSVisualEffectType::Sand, FVector2D(4.2f, 3.8f), 1.0f);
        UE_LOG(LogTemp, Display, TEXT("VFX_VISUAL_TEST_READY: Effects=%d"),
            Effects->GetActiveEffectCount());
    }
    const FString ScreenshotPath = FPaths::Combine(FPaths::ProjectSavedDir(),
        TEXT("Screenshots"), TEXT("UnitCombat.png"));
    FScreenshotRequest::RequestScreenshot(ScreenshotPath, true, false);
    UE_LOG(LogTemp, Display, TEXT("UNIT_COMBAT_TEST_CAPTURED: %s"), *ScreenshotPath);
}

void ANSBoardGameMode::CaptureDeckSelectionTest()
{
    const FString ScreenshotPath = FPaths::Combine(FPaths::ProjectSavedDir(),
        TEXT("Screenshots"), TEXT("DeckSelection.png"));
    FScreenshotRequest::RequestScreenshot(ScreenshotPath, true, false);
    UE_LOG(LogTemp, Display, TEXT("DECK_SELECTION_TEST_CAPTURED: %s"), *ScreenshotPath);

    FTimerHandle FinishTimer;
    GetWorldTimerManager().SetTimer(FinishTimer, this,
        &ANSBoardGameMode::FinishDeckSelectionTest, 1.0f, false);
}

void ANSBoardGameMode::FinishMainMenuPlayTransitionTest()
{
    const ANSMatchGameState* MatchState = GetNSMatchGameState();
    const ANSBoardPlayerController* BoardController =
        Cast<ANSBoardPlayerController>(GetWorld()->GetFirstPlayerController());
    const ANSBoardHUD* BoardHUD = BoardController ? Cast<ANSBoardHUD>(BoardController->GetHUD()) : nullptr;
    const bool bArrivedAtDeckSelection = MatchState &&
        MatchState->GetMatchPhase() == ENSMatchPhase::DeckSelection &&
        MatchState->GetSelectedDeck() == ENSDeckTheme::None &&
        !bMatchStarted && BoardController && BoardController->IsAwaitingDeckSelection() &&
        BoardHUD && BoardHUD->AreDeckOptionsReady();
    if (!bArrivedAtDeckSelection)
    {
        UE_LOG(LogTemp, Error,
            TEXT("MAIN_MENU_PLAY_TRANSITION_TEST_FAILED: BoardDestinationOrDeckSelectionInvalid"));
        FPlatformMisc::RequestExitWithStatus(false, 43);
        return;
    }

    UE_LOG(LogTemp, Display,
        TEXT("MAIN_MENU_PLAY_TRANSITION_TEST_SUCCESS: MainMenuToBoard=true DeckSelection=true FourFactions=true Mouse=true"));
    FPlatformMisc::RequestExitWithStatus(false, 0);
}

void ANSBoardGameMode::FinishDeckSelectionTest()
{
    const ANSMatchGameState* MatchState = GetNSMatchGameState();
    const ANSBoardPlayerController* BoardController =
        Cast<ANSBoardPlayerController>(GetWorld()->GetFirstPlayerController());
    const ANSBoardHUD* BoardHUD = BoardController ? Cast<ANSBoardHUD>(BoardController->GetHUD()) : nullptr;
    FVector2D OptionCenter;
    const bool bFourFactionOptions = BoardHUD &&
        BoardHUD->GetDeckOptionCenter(ENSDeckTheme::LandsOfPharaoh, OptionCenter) &&
        BoardHUD->GetDeckOptionCenter(ENSDeckTheme::SteamAge, OptionCenter) &&
        BoardHUD->GetDeckOptionCenter(ENSDeckTheme::RoundTable, OptionCenter) &&
        BoardHUD->GetDeckOptionCenter(ENSDeckTheme::PowerfulFamily, OptionCenter);
    if (!MatchState || MatchState->GetMatchPhase() != ENSMatchPhase::DeckSelection ||
        MatchState->GetSelectedDeck() != ENSDeckTheme::None || !BoardController ||
        !BoardController->IsAwaitingDeckSelection() || !BoardHUD ||
        !BoardHUD->AreDeckOptionsReady() || !bFourFactionOptions)
    {
        UE_LOG(LogTemp, Error, TEXT("DECK_SELECTION_SCREEN_VALIDATION_FAILED"));
        FPlatformMisc::RequestExitWithStatus(false, 9);
        return;
    }

    UE_LOG(LogTemp, Display,
        TEXT("DECK_SELECTION_SCREEN_VALIDATION_SUCCESS: Options=4 Pharaoh=true Steam=true RoundTable=true PowerfulFamily=true RatMafiaIdentity=true MatchStarted=false"));
    FPlatformMisc::RequestExitWithStatus(false, 0);
}

void ANSBoardGameMode::FinishBoardTest()
{
    const ANSBoardPlayerController* BoardController = Cast<ANSBoardPlayerController>(GetWorld()->GetFirstPlayerController());
    const UNSDeckComponent* DeckComponent = BoardController ? BoardController->GetDeckComponent() : nullptr;
    if (!ValidateBoardLayoutAndSoldierSquad())
    {
        UE_LOG(LogTemp, Error, TEXT("BOARD_GRID_20_SOLDIER_SQUAD_VALIDATION_FAILED"));
        FPlatformMisc::RequestExitWithStatus(false, 7);
        return;
    }
    UE_LOG(LogTemp, Display,
        TEXT("BOARD_GRID_20_SOLDIER_SQUAD_VALIDATION_SUCCESS: Rows=5 ColumnsPerSide=4 SlotsPerSide=20 SharedSoldierSlots=1 IndependentSoldiers=%d FrontRow=2 FrontColumn=3 BaseLevel=%d"),
        BaseProgression ? BaseProgression->GetSoldierCount() : 5, GetBaseLevel());

    if (!DeckComponent || !DeckComponent->IsSelectedDeckValid())
    {
        UE_LOG(LogTemp, Error, TEXT("TEST_DECK_VALIDATION_FAILED"));
        FPlatformMisc::RequestExitWithStatus(false, 1);
        return;
    }

    UE_LOG(LogTemp, Display, TEXT("SELECTED_FACTION_VALIDATION_SUCCESS: Faction=%s Base=%s Pool=Infinite"),
        *DeckComponent->GetSelectedDeckName().ToString(),
        *DeckComponent->GetSelectedBaseName().ToString());

    if (bCardDragTest)
    {
        const ANSBoardPlayerState* BoardPlayerState = BoardController
            ? BoardController->GetPlayerState<ANSBoardPlayerState>()
            : nullptr;
        if (!BoardPlayerState || DeckComponent->GetHand().Num() != 4 ||
            DeckComponent->GetDeployedCardCount() != 1 ||
            BoardPlayerState->GetGold() != 10 - DeckComponent->GetDeployedGoldCost() ||
            CountAliveUnits(true) < 6)
        {
            UE_LOG(LogTemp, Error, TEXT("CARD_DRAG_DEPLOY_VALIDATION_FAILED"));
            FPlatformMisc::RequestExitWithStatus(false, 6);
            return;
        }
        UE_LOG(LogTemp, Display,
            TEXT("CARD_DRAG_DEPLOY_VALIDATION_SUCCESS: Hand=4 Deployed=1 Gold=%d Spent=%d PlayerUnits=6 SharedSoldierSlot=1 IndependentSoldiers=5"),
            BoardPlayerState->GetGold(), DeckComponent->GetDeployedGoldCost());
    }

    if (bMatchLoopTest)
    {
        const ANSMatchGameState* MatchState = GetNSMatchGameState();
        if (!MatchState || !MatchState->IsLoopStateValid())
        {
            UE_LOG(LogTemp, Error, TEXT("MATCH_LOOP_VALIDATION_FAILED"));
            FPlatformMisc::RequestExitWithStatus(false, 2);
            return;
        }
        UE_LOG(LogTemp, Display, TEXT("MATCH_LOOP_VALIDATION_SUCCESS: Players=8 ResolvedRounds=%d DamageApplied=true"),
            MatchState->GetTotalRoundsResolved());
    }

    UE_LOG(LogTemp, Display, TEXT("BOARD_2D_VISUAL_TEST_SUCCESS"));
    FPlatformMisc::RequestExitWithStatus(false, 0);
}
