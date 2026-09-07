#include "Strategy/NSBotStrategyDirector.h"

#include "Board/NSBoardGrid.h"
#include "Board/NSPersistentBoardState.h"
#include "Cards/NSCardCatalogSubsystem.h"

namespace
{
float BotWeight(const UNSCardCatalogSubsystem* Catalog, const TCHAR* Key,
    const float Fallback)
{
    return Catalog && Catalog->IsCatalogValid()
        ? Catalog->GetBalance().GetBotHeuristicWeight(FName(Key), Fallback)
        : Fallback;
}

const UNSCardCatalogSubsystem* ResolveCardCatalog(const UActorComponent* Component)
{
    const UWorld* World = Component ? Component->GetWorld() : nullptr;
    const UGameInstance* GameInstance = World ? World->GetGameInstance() : nullptr;
    return GameInstance ? GameInstance->GetSubsystem<UNSCardCatalogSubsystem>() : nullptr;
}
}

UNSBotStrategyDirector::UNSBotStrategyDirector()
{
    PrimaryComponentTick.bCanEverTick = false;
}

FName UNSBotStrategyDirector::ChooseDirective(const TArray<FNSWarCouncilDirective>& Options,
    const FNSPersistentPlayerBoardState& Board, const int32 Gold) const
{
    float BestScore = -FLT_MAX;
    FName Best = NAME_None;
    for (const FNSWarCouncilDirective& Option : Options)
    {
        float Score = Option.DrawWeight;
        if (Option.FactionId.IsNone()) Score += 1.0f;
        if (Option.CompositionTags.Contains(TEXT("soldier"))) Score += Board.BaseSoldiers.Num() * 0.35f;
        if (Option.CompositionTags.Contains(TEXT("economy"))) Score += Gold < 6 ? 2.5f : 0.4f;
        if (Option.bRequiresWarriorTarget && Board.Warriors.IsEmpty()) Score -= 100.0f;
        if (Score > BestScore || (FMath::IsNearlyEqual(Score, BestScore) &&
            Option.DirectiveId.LexicalLess(Best)))
        { BestScore = Score; Best = Option.DirectiveId; }
    }
    return Best;
}

FGuid UNSBotStrategyDirector::ChooseDirectiveTarget(const FNSWarCouncilDirective& Directive,
    const FNSPersistentPlayerBoardState& Board) const
{
    if (!Directive.bRequiresWarriorTarget)
    {
        return FGuid();
    }

    const FNSPersistentUnitState* Best = nullptr;
    for (const FNSPersistentUnitState& Warrior : Board.Warriors)
    {
        if (Warrior.Kind != ENSBoardUnitKind::Warrior || !Warrior.InstanceId.IsValid())
        {
            continue;
        }

        if (!Best || Warrior.Level > Best->Level ||
            (Warrior.Level == Best->Level && Warrior.InstanceId.ToString(EGuidFormats::Digits)
                < Best->InstanceId.ToString(EGuidFormats::Digits)))
        {
            Best = &Warrior;
        }
    }
    return Best ? Best->InstanceId : FGuid();
}

FName UNSBotStrategyDirector::ChooseSpecialization(const FNSCardDefinition& Warrior,
    const FNSPersistentPlayerBoardState& Board) const
{
    if (Warrior.Specializations.Num() != 2) return NAME_None;
    float BestScore = -FLT_MAX;
    FName BestId = NAME_None;
    for (const FNSSpecializationDefinition& Spec : Warrior.Specializations)
    {
        const FNSBuffModifiers& M = Spec.Modifiers;
        float Score = (M.AttackMultiplier - 1.0f) * 10.0f +
            (M.MaxHealthMultiplier - 1.0f) * 8.0f +
            (M.AttackSpeedMultiplier - 1.0f) * 7.0f +
            M.DefenseBonus * 0.15f + M.ShieldBonus * 0.10f +
            M.CriticalChanceBonus * 6.0f + M.RangeBonus * 1.5f;
        if (Warrior.CombatRole == ENSCombatRole::Tank ||
            Warrior.CombatRole == ENSCombatRole::Bruiser)
            Score += (M.MaxHealthMultiplier - 1.0f) * 5.0f + M.ShieldBonus * 0.08f;
        if (Warrior.CombatRole == ENSCombatRole::Ranged ||
            Warrior.CombatRole == ENSCombatRole::Assassin)
            Score += (M.AttackMultiplier - 1.0f) * 5.0f + M.CriticalChanceBonus * 4.0f;
        // Pequena adaptacao ao tabuleiro: formacao curta favorece sobrevivencia;
        // formacao completa consegue converter melhor dano/ritmo.
        if (Board.Warriors.Num() < 3)
            Score += (M.MaxHealthMultiplier - 1.0f) * 3.0f + M.DefenseBonus * 0.05f;
        else
            Score += (M.AttackMultiplier - 1.0f) * 3.0f +
                (M.AttackSpeedMultiplier - 1.0f) * 2.0f;
        if (Score > BestScore)
        {
            BestScore = Score;
            BestId = Spec.SpecializationId;
        }
    }
    return BestId;
}

int32 UNSBotStrategyDirector::ChooseMarketOffer(const TArray<FNSWarMarketOffer>& Offers,
    const FNSPersistentPlayerBoardState& Board, const int32 Gold) const
{
    float BestScore = -FLT_MAX;
    int32 BestIndex = INDEX_NONE;
    for (int32 Index = 0; Index < Offers.Num(); ++Index)
    {
        const FNSWarMarketOffer& Offer = Offers[Index];
        if (Offer.bConsumed) continue;
        float Score = 0.0f;
        switch (Offer.Type)
        {
        case ENSWarMarketOfferType::Warrior:
            Score = Board.Warriors.ContainsByPredicate([&Offer](const FNSPersistentUnitState& Unit)
                { return Unit.CardId == Offer.CardId; }) ? 8.0f : 4.0f;
            break;
        case ENSWarMarketOfferType::Gold: Score = Gold < 6 ? 7.0f : 2.0f; break;
        case ENSWarMarketOfferType::BaseVoucher: Score = Board.BaseLevel < 5 ? 5.0f : 0.0f; break;
        case ENSWarMarketOfferType::CouncilSeal: Score = 0.0f; break;
        }
        if (Score > BestScore) { BestScore = Score; BestIndex = Index; }
    }
    return BestIndex;
}

FName UNSBotStrategyDirector::ChooseRecruitmentFocus(
    const FNSPersistentPlayerBoardState& Board) const
{
    const FNSPersistentUnitState* Best = nullptr;
    for (const FNSPersistentUnitState& Unit : Board.Warriors)
        if (!Best || Unit.Level > Best->Level) Best = &Unit;
    return Best ? Best->CardId : NAME_None;
}

float UNSBotStrategyDirector::ScoreDoctrine(const FNSDoctrineDefinition& Doctrine,
    const FNSPersistentPlayerBoardState& Board, const int32 Gold,
    const UNSCardCatalogSubsystem* Catalog) const
{
    int32 Frontline = 0;
    int32 SecondLine = 0;
    int32 Rear = 0;
    int32 MarksmenInRear = 0;
    int32 CommonWarriors = 0;
    int32 AdjacentLinks = 0;
    int32 SeparationSteps = 0;
    int32 Rows[NSBoardGrid::Rows] = {};
    int32 Columns[NSBoardGrid::PlayerColumns] = {};
    for (const FNSPersistentUnitState& Unit : Board.Warriors)
    {
        Frontline += Unit.Column == NSBoardGrid::PlayerFrontColumn ? 1 : 0;
        SecondLine += Unit.Column == NSBoardGrid::PlayerFrontColumn - 1 ? 1 : 0;
        Rear += Unit.Column <= NSBoardGrid::PlayerBackColumn + 1 ? 1 : 0;
        if (Unit.Row >= 0 && Unit.Row < NSBoardGrid::Rows) ++Rows[Unit.Row];
        if (Unit.Column >= NSBoardGrid::PlayerBackColumn &&
            Unit.Column <= NSBoardGrid::PlayerFrontColumn) ++Columns[Unit.Column];
        const FNSCardDefinition* Card = Catalog ? Catalog->FindCard(Unit.CardId) : nullptr;
        CommonWarriors += Card && Card->Rarity == ENSCardRarity::Common ? 1 : 0;
        MarksmenInRear += Card && Card->PrimaryRole == ENSWarriorRole::Marksman &&
            Unit.Column == NSBoardGrid::PlayerBackColumn ? 1 : 0;
        int32 NearestDistance = MAX_int32;
        for (const FNSPersistentUnitState& Other : Board.Warriors)
        {
            if (Other.InstanceId == Unit.InstanceId) continue;
            const int32 Distance = FMath::Abs(Other.Row - Unit.Row) +
                FMath::Abs(Other.Column - Unit.Column);
            NearestDistance = FMath::Min(NearestDistance, Distance);
            if (Distance == 1)
            {
                if (Unit.InstanceId.ToString(EGuidFormats::Digits) <
                    Other.InstanceId.ToString(EGuidFormats::Digits)) ++AdjacentLinks;
            }
        }
        if (NearestDistance != MAX_int32)
            SeparationSteps += FMath::Max(0, NearestDistance - 1);
    }
    int32 StrongestRow = 0;
    int32 UsedRows = 0;
    for (const int32 Count : Rows)
    {
        StrongestRow = FMath::Max(StrongestRow, Count);
        UsedRows += Count > 0 ? 1 : 0;
    }
    int32 StrongestColumn = 0;
    int32 UsedColumns = 0;
    for (const int32 Count : Columns)
    {
        StrongestColumn = FMath::Max(StrongestColumn, Count);
        UsedColumns += Count > 0 ? 1 : 0;
    }

    float Score = Doctrine.BotWeight;
    const FName Id = Doctrine.DoctrineId;
    if (Id == TEXT("doctrine.vanguard.human_shield"))
        Score += Frontline == 1
            ? BotWeight(Catalog, TEXT("doctrine_single_exact"), 3.0f)
            : Frontline == 0
                ? BotWeight(Catalog, TEXT("doctrine_single_empty"), 1.0f)
                : BotWeight(Catalog, TEXT("doctrine_single_excess"), -0.5f);
    else if (Id == TEXT("doctrine.vanguard.speedster"))
        Score += SecondLine == 1
            ? BotWeight(Catalog, TEXT("doctrine_single_exact"), 3.0f)
            : SecondLine == 0
                ? BotWeight(Catalog, TEXT("doctrine_single_empty"), 1.0f)
                : BotWeight(Catalog, TEXT("doctrine_single_excess"), -0.5f);
    else if (Id == TEXT("doctrine.rearguard.elite_shooter"))
        Score += BotWeight(Catalog, TEXT("doctrine_elite_shooter_per"), 0.9f) *
            MarksmenInRear;
    else if (Id == TEXT("doctrine.rearguard.concentration"))
        Score += BotWeight(Catalog, TEXT("doctrine_concentration_per"), 0.45f) * Rear;
    else if (Id == TEXT("doctrine.legion.united"))
        Score += BotWeight(Catalog, TEXT("doctrine_united_link"), 0.75f) * AdjacentLinks;
    else if (Id == TEXT("doctrine.legion.in_line"))
        Score += BotWeight(Catalog, TEXT("doctrine_in_line_per"), 0.55f) * StrongestRow;
    else if (Id == TEXT("doctrine.dispersion.divide_conquer"))
        Score += BotWeight(Catalog, TEXT("doctrine_divide_isolated"), 0.65f) *
            SeparationSteps;
    else if (Id == TEXT("doctrine.dispersion.broken_lines"))
        Score += BotWeight(Catalog, TEXT("doctrine_broken_used_row"), 0.55f) *
                (UsedRows + UsedColumns) -
            (StrongestRow > 1 || StrongestColumn > 1
                ? BotWeight(Catalog, TEXT("doctrine_broken_stack_penalty"), 1.0f)
                : 0.0f);
    else if (Id == TEXT("doctrine.elite.convocation"))
        Score += BotWeight(Catalog, TEXT("doctrine_convocation_missing_base"), 0.45f) *
                FMath::Max(0, 5 - Board.BaseLevel) +
            BotWeight(Catalog, TEXT("doctrine_convocation_missing_hand"), 0.20f) *
                FMath::Max(0, 5 - Board.Hand.Num());
    else if (Id == TEXT("doctrine.elite.common_power"))
        Score += BotWeight(Catalog, TEXT("doctrine_common_per"), 0.80f) * CommonWarriors;
    else if (Id == TEXT("doctrine.economy.greedy"))
        Score += Gold < BotWeight(Catalog, TEXT("doctrine_low_gold_threshold"), 7.0f)
            ? BotWeight(Catalog, TEXT("doctrine_greedy_low"), 3.0f)
            : BotWeight(Catalog, TEXT("doctrine_greedy_high"), 1.0f);
    else if (Id == TEXT("doctrine.economy.coupon"))
        Score += BotWeight(Catalog, TEXT("doctrine_coupon_hand"), 0.35f) *
            Board.Hand.Num() +
            (Gold < BotWeight(Catalog, TEXT("doctrine_low_gold_threshold"), 7.0f)
                ? BotWeight(Catalog, TEXT("doctrine_coupon_low"), 1.5f)
                : BotWeight(Catalog, TEXT("doctrine_coupon_high"), 0.4f));
    else if (Id == TEXT("doctrine.base.more_soldiers"))
        Score += BotWeight(Catalog, TEXT("doctrine_more_soldiers_level"), 0.55f) *
                Board.BaseLevel +
            BotWeight(Catalog, TEXT("doctrine_more_soldiers_count"), 0.12f) *
                Board.BaseSoldiers.Num();
    else if (Id == TEXT("doctrine.base.more_power"))
        Score += BotWeight(Catalog, TEXT("doctrine_more_power_level"), 0.75f) *
                FMath::Max(0, Board.BaseLevel - 1) +
            BotWeight(Catalog, TEXT("doctrine_more_power_count"), 0.08f) *
                Board.BaseSoldiers.Num();
    return Score;
}

FName UNSBotStrategyDirector::ChooseDoctrine(
    const TArray<FNSDoctrineDefinition>& Options,
    const FNSPersistentPlayerBoardState& Board, const int32 Gold,
    const UNSCardCatalogSubsystem* Catalog) const
{
    float BestScore = -FLT_MAX;
    FName BestId = NAME_None;
    for (const FNSDoctrineDefinition& Doctrine : Options)
    {
        const float Score = ScoreDoctrine(Doctrine, Board, Gold, Catalog);
        if (Score > BestScore || (FMath::IsNearlyEqual(Score, BestScore) &&
            (BestId.IsNone() || Doctrine.DoctrineId.LexicalLess(BestId))))
        {
            BestScore = Score;
            BestId = Doctrine.DoctrineId;
        }
    }
    return BestId;
}

float UNSBotStrategyDirector::ScoreCouncilReward(
    const FNSCouncilRewardDefinition& Reward,
    const FNSPersistentPlayerBoardState& Board, const int32 BaseHealth,
    const int32 Gold) const
{
    const UNSCardCatalogSubsystem* Catalog = ResolveCardCatalog(this);
    float Score = Reward.BotWeight;
    for (const FName Tag : Reward.DoctrineSynergyTags)
        if (Board.StrategicState.DoctrineTags.Contains(Tag))
            Score += BotWeight(Catalog, TEXT("council_synergy_tag"), 1.25f);

    const int32 MissingHand = FMath::Max(0, 5 - Board.Hand.Num());
    int32 MergePairs = 0;
    for (int32 Left = 0; Left < Board.Hand.Num(); ++Left)
    {
        const bool bHasPair = Board.Hand.ContainsByPredicate(
            [&Board, Left](const FNSCardInstance& Other)
            {
                const FNSCardInstance& Card = Board.Hand[Left];
                return Other.InstanceId != Card.InstanceId &&
                    Other.CardId == Card.CardId && Other.Level == Card.Level;
            });
        MergePairs += bHasPair ? 1 : 0;
    }
    MergePairs /= 2;
    int32 FrontlineWarriors = 0;
    int32 RearWarriors = 0;
    int32 AdjacentLinks = 0;
    for (int32 Left = 0; Left < Board.Warriors.Num(); ++Left)
    {
        const FNSPersistentUnitState& Unit = Board.Warriors[Left];
        FrontlineWarriors += Unit.Column == NSBoardGrid::PlayerFrontColumn ? 1 : 0;
        RearWarriors += Unit.Column <= NSBoardGrid::PlayerBackColumn + 1 ? 1 : 0;
        for (int32 Right = Left + 1; Right < Board.Warriors.Num(); ++Right)
        {
            const FNSPersistentUnitState& Other = Board.Warriors[Right];
            AdjacentLinks += FMath::Abs(Unit.Row - Other.Row) +
                FMath::Abs(Unit.Column - Other.Column) == 1 ? 1 : 0;
        }
    }
    const float LowGoldThreshold = BotWeight(Catalog,
        TEXT("council_low_gold_threshold"), 6.0f);
    const FName Id = Reward.RewardId;
    if (Id == TEXT("council.economy.open_vaults"))
        Score += Gold < LowGoldThreshold
            ? BotWeight(Catalog, TEXT("council_open_vaults_low"), 4.0f)
            : BotWeight(Catalog, TEXT("council_open_vaults_high"), 1.0f);
    else if (Id == TEXT("council.economy.advance_payment"))
        Score += Gold < LowGoldThreshold + BotWeight(Catalog,
                TEXT("council_advance_threshold_offset"), 2.0f)
            ? BotWeight(Catalog, TEXT("council_advance_low"), 3.2f)
            : BotWeight(Catalog, TEXT("council_advance_high"), 1.2f);
    else if (Id == TEXT("council.economy.military_sale"))
        Score += BotWeight(Catalog, TEXT("council_hand_card"), 0.7f) *
            Board.Hand.Num() + (Gold < LowGoldThreshold + BotWeight(Catalog,
                TEXT("council_military_sale_threshold_offset"), -1.0f)
                ? BotWeight(Catalog, TEXT("council_low_gold_bonus"), 1.5f) : 0.0f);
    else if (Id == TEXT("council.economy.favorable_deal"))
        Score += (BotWeight(Catalog, TEXT("council_hand_card"), 0.7f) +
            BotWeight(Catalog, TEXT("council_favorable_hand_extra"), 0.1f)) *
            Board.Hand.Num() + (Gold < LowGoldThreshold + BotWeight(Catalog,
                TEXT("council_favorable_threshold_offset"), 1.0f)
                ? BotWeight(Catalog, TEXT("council_low_gold_bonus"), 1.5f) : 0.0f);
    else if (Id == TEXT("council.army.war_fury"))
        Score += BotWeight(Catalog, TEXT("council_warrior_value"), 0.7f) *
            Board.Warriors.Num();
    else if (Id == TEXT("council.army.steel_reinforcement"))
        Score += BotWeight(Catalog, TEXT("council_steel_warrior"), 0.65f) *
            Board.Warriors.Num() +
            (BaseHealth < BotWeight(Catalog, TEXT("council_steel_health_threshold"), 50.0f)
                ? BotWeight(Catalog, TEXT("council_steel_low_health_bonus"), 1.0f) : 0.0f);
    else if (Id == TEXT("council.army.ready_to_fight"))
        Score += BotWeight(Catalog, TEXT("council_ready_warrior"), 0.55f) *
            Board.Warriors.Num();
    else if (Id == TEXT("council.army.veterans"))
        Score += BotWeight(Catalog, TEXT("council_veterans_warrior"), 0.8f) *
            Board.Warriors.Num();
    else if (Id == TEXT("council.formation.fortified_line"))
        Score += BotWeight(Catalog, TEXT("council_fortified_warrior"), 0.45f) *
            FrontlineWarriors;
    else if (Id == TEXT("council.formation.rear_cover"))
        Score += BotWeight(Catalog, TEXT("council_rear_warrior"), 0.4f) *
            RearWarriors;
    else if (Id == TEXT("council.formation.coordinated_attack"))
        Score += AdjacentLinks >= FMath::RoundToInt(BotWeight(Catalog,
                TEXT("council_coordinated_min_links"), 1.0f))
            ? BotWeight(Catalog, TEXT("council_coordinated_ready"), 2.0f) : 0.0f;
    else if (Id == TEXT("council.formation.prepared_positions"))
        Score += Board.Warriors.Num() >= FMath::RoundToInt(BotWeight(Catalog,
                TEXT("council_prepared_min_warriors"), 3.0f))
            ? BotWeight(Catalog, TEXT("council_prepared_ready"), 2.2f)
            : BotWeight(Catalog, TEXT("council_prepared_unready"), 0.5f);
    else if (Id == TEXT("council.recovery.emergency_repairs"))
        Score += static_cast<float>(100 - FMath::Clamp(BaseHealth, 0, 100)) *
            BotWeight(Catalog, TEXT("council_recovery_missing_health"), 0.08f);
    else if (Id == TEXT("council.recovery.reserve_barrier"))
        Score += BaseHealth < BotWeight(Catalog,
                TEXT("council_reserve_health_threshold"), 45.0f)
            ? BotWeight(Catalog, TEXT("council_reserve_low"), 4.0f)
            : BotWeight(Catalog, TEXT("council_reserve_high"), 1.0f);
    else if (Id == TEXT("council.recovery.base_reinforcements"))
        Score += BotWeight(Catalog, TEXT("council_base_level"), 0.5f) *
            Board.BaseLevel;
    else if (Id == TEXT("council.recovery.last_resort"))
        Score += BaseHealth <= 35
            ? BotWeight(Catalog, TEXT("council_last_resort_ready"), 8.0f)
            : BotWeight(Catalog, TEXT("council_last_resort_unready"), -4.0f);
    else if (Id == TEXT("council.cards.military_requisition"))
        Score += BotWeight(Catalog, TEXT("council_missing_hand"), 1.3f) * MissingHand;
    else if (Id == TEXT("council.cards.arsenal_choice"))
        Score += (BotWeight(Catalog, TEXT("council_missing_hand"), 1.3f) +
                BotWeight(Catalog, TEXT("council_arsenal_missing_extra"), 0.1f)) *
                MissingHand +
            BotWeight(Catalog, TEXT("council_merge_pair"), 0.4f) * MergePairs;
    else if (Id == TEXT("council.cards.stock_refresh"))
        Score += Board.Hand.Num() >= FMath::RoundToInt(BotWeight(Catalog,
                TEXT("council_stock_hand_threshold"), 4.0f))
            ? BotWeight(Catalog, TEXT("council_stock_ready"), 2.0f)
            : BotWeight(Catalog, TEXT("council_stock_unready"), 0.5f);
    else if (Id == TEXT("council.cards.priority_order"))
        Score += BotWeight(Catalog, TEXT("council_priority_missing_hand"), 0.35f) *
                MissingHand +
            BotWeight(Catalog, TEXT("council_priority_missing_base"), 0.45f) *
                FMath::Max(0, 5 - Board.BaseLevel);
    return Score;
}

FName UNSBotStrategyDirector::ChooseCouncilReward(
    const TArray<FNSCouncilRewardDefinition>& Options,
    const FNSPersistentPlayerBoardState& Board, const int32 BaseHealth,
    const int32 Gold) const
{
    float BestScore = -FLT_MAX;
    FName BestId = NAME_None;
    for (const FNSCouncilRewardDefinition& Reward : Options)
    {
        const float Score = ScoreCouncilReward(Reward, Board, BaseHealth, Gold);
        if (Score > BestScore || (FMath::IsNearlyEqual(Score, BestScore) &&
            (BestId.IsNone() || Reward.RewardId.LexicalLess(BestId))))
        {
            BestScore = Score;
            BestId = Reward.RewardId;
        }
    }
    return BestId;
}

float UNSBotStrategyDirector::ScoreFractureCell(
    const FNSFractureBonusDefinition& Bonus,
    const FNSPersistentUnitState& Warrior,
    const FNSPersistentPlayerBoardState& Board,
    const FNSCardDefinition* WarriorDefinition) const
{
    const UNSCardCatalogSubsystem* Catalog = ResolveCardCatalog(this);
    const ENSWarriorRole Role = WarriorDefinition
        ? WarriorDefinition->PrimaryRole : ENSWarriorRole::None;
    const FName Type = Bonus.Effect.EffectType;
    float Score = Bonus.BotWeight;
    const bool bDurable = Role == ENSWarriorRole::Tank || Role == ENSWarriorRole::Duelist;
    const bool bDamage = Role == ENSWarriorRole::Duelist ||
        Role == ENSWarriorRole::Assassin || Role == ENSWarriorRole::Marksman;
    // Todo Guerreiro V2 possui um Special, portanto usar apenas essa flag
    // tornaria a afinidade de Mana identica para a formacao inteira. Papel e
    // geracao configurada preservam uma preferencia realmente contextual.
    const bool bManaUser = Role == ENSWarriorRole::Support ||
        Role == ENSWarriorRole::Marksman;
    const float ManaGeneration = WarriorDefinition
        ? WarriorDefinition->ManaV2.ManaOnAttack +
            WarriorDefinition->ManaV2.ManaOnHitTaken +
            WarriorDefinition->ManaV2.PassiveManaRegen
        : 0.0f;
    int32 DurableCount = 0;
    int32 DamageCount = 0;
    if (Catalog)
    {
        for (const FNSPersistentUnitState& Unit : Board.Warriors)
        {
            const FNSCardDefinition* Definition = Catalog->FindCard(Unit.CardId);
            if (!Definition) continue;
            DurableCount += Definition->PrimaryRole == ENSWarriorRole::Tank ||
                Definition->PrimaryRole == ENSWarriorRole::Duelist ? 1 : 0;
            DamageCount += Definition->PrimaryRole == ENSWarriorRole::Duelist ||
                Definition->PrimaryRole == ENSWarriorRole::Assassin ||
                Definition->PrimaryRole == ENSWarriorRole::Marksman ? 1 : 0;
        }
    }
    if (Type == TEXT("stat_attack")) Score += bDamage
        ? BotWeight(Catalog, TEXT("fracture_role_major"), 3.0f)
        : BotWeight(Catalog, TEXT("fracture_role_minor"), 0.8f);
    else if (Type == TEXT("stat_defense") || Type == TEXT("stat_max_health"))
        Score += bDurable
            ? BotWeight(Catalog, TEXT("fracture_role_major"), 3.0f)
            : BotWeight(Catalog, TEXT("fracture_role_neutral"), 1.0f);
    else if (Type == TEXT("stat_attack_speed") ||
        Type == TEXT("stat_critical_chance") || Type == TEXT("stat_life_steal"))
        Score += bDamage
            ? BotWeight(Catalog, TEXT("fracture_role_medium"), 2.6f)
            : BotWeight(Catalog, TEXT("fracture_role_minor"), 0.7f);
    else if (Type == TEXT("initial_mana") || Type == TEXT("mana_generation"))
    {
        Score += bManaUser
            ? BotWeight(Catalog, TEXT("fracture_role_major"), 3.0f)
            : BotWeight(Catalog, TEXT("fracture_role_neutral"), 1.0f);
        Score += ManaGeneration * BotWeight(Catalog,
            TEXT("fracture_mana_generation_value"), 0.01f);
    }
    if ((Type == TEXT("stat_defense") || Type == TEXT("stat_max_health")) &&
        DurableCount <= 1) Score += BotWeight(Catalog,
            TEXT("fracture_roster_need"), 0.55f);
    if ((Type == TEXT("stat_attack") || Type == TEXT("stat_attack_speed")) &&
        DamageCount <= 1) Score += BotWeight(Catalog,
            TEXT("fracture_roster_need"), 0.45f);
    if (Type == TEXT("stat_critical_chance") && WarriorDefinition &&
        !WarriorDefinition->ActionV2.bCanCritical) Score -= BotWeight(Catalog,
            TEXT("fracture_ineligible_penalty"), 3.5f);
    if (Type == TEXT("stat_life_steal") && WarriorDefinition &&
        !WarriorDefinition->ActionV2.bCanLifeSteal) Score -= BotWeight(Catalog,
            TEXT("fracture_ineligible_penalty"), 3.5f);
    if (Board.StrategicState.DoctrineTags.Contains(TEXT("Doctrine.Vanguard")) &&
        bDurable) Score += BotWeight(Catalog, TEXT("fracture_doctrine_synergy"), 0.6f);
    if (Board.StrategicState.DoctrineTags.Contains(TEXT("Doctrine.Rearguard")) &&
        (Role == ENSWarriorRole::Marksman || bManaUser))
        Score += BotWeight(Catalog, TEXT("fracture_doctrine_synergy"), 0.6f);
    return Score;
}

FGuid UNSBotStrategyDirector::ChooseFactionPowerTarget(
    const FNSPersistentPlayerBoardState& Board,
    const UNSCardCatalogSubsystem* Catalog) const
{
    if (!Catalog || (Board.Faction != ENSDeckTheme::SteamAge &&
        Board.Faction != ENSDeckTheme::RoundTable))
    {
        return FGuid();
    }

    const FNSPersistentUnitState* Best = nullptr;
    float BestScore = -FLT_MAX;
    FString BestGuid;
    for (const FNSPersistentUnitState& Warrior : Board.Warriors)
    {
        const FNSCardDefinition* Definition = Catalog->FindCard(Warrior.CardId);
        if (!Definition || Warrior.Kind != ENSBoardUnitKind::Warrior ||
            !Warrior.InstanceId.IsValid()) continue;
        const FNSWarriorStatsV2& Stats = Definition->WarriorStatsV2;
        float Score = Stats.MaxHealth * BotWeight(Catalog,
                TEXT("faction_target_health"), 0.01f) +
            Stats.Attack * BotWeight(Catalog, TEXT("faction_target_attack"), 0.0714286f) +
            (Definition->ManaV2.ManaOnAttack + Definition->ManaV2.ManaOnHitTaken +
                Definition->ManaV2.PassiveManaRegen) * BotWeight(Catalog,
                TEXT("faction_target_mana"), 0.04f);
        if (Definition->bHasGameplayV2Special)
            Score += BotWeight(Catalog, TEXT("faction_target_special"), 4.0f) +
                Definition->SpecialV2.BaseValue * 0.01f;
        if (Board.Faction == ENSDeckTheme::RoundTable)
            Score += Stats.Defense * 4.0f + Stats.CriticalChance * 2.0f;
        const FString Guid = Warrior.InstanceId.ToString(EGuidFormats::Digits);
        if (!Best || Score > BestScore ||
            (FMath::IsNearlyEqual(Score, BestScore) && Guid < BestGuid))
        {
            Best = &Warrior;
            BestScore = Score;
            BestGuid = Guid;
        }
    }
    return Best ? Best->InstanceId : FGuid();
}

int32 UNSBotStrategyDirector::ChooseColumnAfterOpponentReveal(
    const FNSCardDefinition& Warrior,
    const FNSBotRevealedOpponentObservation& Observation,
    const int32 CurrentColumn) const
{
    if (!Observation.bRevealed) return CurrentColumn;
    if (Observation.RangedCount * 2 >= FMath::Max(1, Observation.WarriorCount) &&
        (Warrior.PrimaryRole == ENSWarriorRole::Tank ||
         Warrior.PrimaryRole == ENSWarriorRole::Duelist))
    {
        return NSBoardGrid::PlayerFrontColumn;
    }
    if (Observation.FrontlineCount >= 2 &&
        (Warrior.PrimaryRole == ENSWarriorRole::Marksman ||
         Warrior.PrimaryRole == ENSWarriorRole::Support))
    {
        return NSBoardGrid::PlayerBackColumn;
    }
    return CurrentColumn;
}

float UNSBotStrategyDirector::GetCombatV2CompositionWeight(
    const FNSCardDefinition& Candidate, const FNSPersistentPlayerBoardState& Board,
    const UNSCardCatalogSubsystem* Catalog) const
{
    if (!Catalog || Candidate.CombatDesignVersion != ENSCombatDesignVersion::ModularV2)
        return 1.0f;
    const float SecondaryWeight = Catalog->GetBalance().SecondaryRoleCompositionWeight;
    TMap<ENSWarriorRole, float> Roles;
    int32 PureSupports = 0;
    for (const FNSPersistentUnitState& Unit : Board.Warriors)
    {
        const FNSCardDefinition* Owned = Catalog->FindCard(Unit.CardId);
        if (!Owned || Owned->CombatDesignVersion != ENSCombatDesignVersion::ModularV2) continue;
        Roles.FindOrAdd(Owned->PrimaryRole) += 1.0f;
        if (Owned->SecondaryRole != ENSWarriorRole::None)
            Roles.FindOrAdd(Owned->SecondaryRole) += SecondaryWeight;
        if (Owned->PrimaryRole == ENSWarriorRole::Support &&
            Owned->SecondaryRole == ENSWarriorRole::None) ++PureSupports;
    }
    if (Candidate.PrimaryRole == ENSWarriorRole::Support &&
        Candidate.SecondaryRole == ENSWarriorRole::None &&
        PureSupports >= Catalog->GetBalance().MaxPureSupportsForBots)
        return BotWeight(Catalog, TEXT("composition_excess_support"), 0.05f);

    const auto Count = [&Roles](const ENSWarriorRole Role)
        { return Roles.FindRef(Role); };
    float Weight = 1.0f;
    if (Candidate.PrimaryRole == ENSWarriorRole::Tank && Count(ENSWarriorRole::Tank) < 1.0f)
        Weight += BotWeight(Catalog, TEXT("composition_missing_tank"), 1.8f);
    const bool bDamageRole = Candidate.PrimaryRole == ENSWarriorRole::Duelist ||
        Candidate.PrimaryRole == ENSWarriorRole::Assassin ||
        Candidate.PrimaryRole == ENSWarriorRole::Marksman;
    const float DamageCount = Count(ENSWarriorRole::Duelist) + Count(ENSWarriorRole::Assassin) +
        Count(ENSWarriorRole::Marksman);
    if (bDamageRole && DamageCount < 2.0f)
        Weight += BotWeight(Catalog, TEXT("composition_missing_damage"), 1.25f);
    if (Candidate.PrimaryRole == ENSWarriorRole::Support && Count(ENSWarriorRole::Support) < 1.0f)
        Weight += BotWeight(Catalog, TEXT("composition_missing_support"), 0.65f);
    return Weight;
}

bool UNSBotStrategyDirector::ShouldUpgradeBase(
    const FNSPersistentPlayerBoardState& Board, const int32 Gold,
    const int32 UpgradeCost, const int32 Round) const
{
    if (Board.BaseLevel >= 5 || UpgradeCost <= 0 || Gold < UpgradeCost)
        return false;

    // A IA prioriza a Base quando ja teve ao menos uma Preparacao completa em
    // seu nivel atual. Isso preserva uma decisao economica real (em vez de
    // receber nivel/atributos gratuitamente) e ainda deixa Ouro disponivel
    // para cartas nos demais turnos.
    return Round >= Board.BaseLevel + 1;
}

void UNSBotStrategyDirector::GetPlacementPreference(const FNSCardDefinition& Card,
    TArray<FIntPoint>& OutCells) const
{
    OutCells.Reset();
    const int32 Center = NSBoardGrid::CenterRow;
    const int32 Rows[] = { Center, Center - 1, Center + 1, 0, NSBoardGrid::Rows - 1 };
    TArray<int32> Columns;
    if (Card.CombatDesignVersion == ENSCombatDesignVersion::ModularV2)
    {
        switch (Card.PrimaryRole)
        {
        case ENSWarriorRole::Tank:
        case ENSWarriorRole::Duelist:
            Columns = { NSBoardGrid::PlayerFrontColumn, NSBoardGrid::PlayerFrontColumn - 1,
                NSBoardGrid::PlayerBackColumn + 1, NSBoardGrid::PlayerBackColumn };
            break;
        default:
            Columns = { NSBoardGrid::PlayerBackColumn, NSBoardGrid::PlayerBackColumn + 1,
                NSBoardGrid::PlayerFrontColumn - 1, NSBoardGrid::PlayerFrontColumn };
            break;
        }
    }
    else switch (Card.CombatRole)
    {
    case ENSCombatRole::Tank:
    case ENSCombatRole::Bruiser:
    case ENSCombatRole::Disruptor:
        Columns = { NSBoardGrid::PlayerFrontColumn, NSBoardGrid::PlayerFrontColumn - 1,
            NSBoardGrid::PlayerBackColumn + 1, NSBoardGrid::PlayerBackColumn };
        break;
    default:
        Columns = { NSBoardGrid::PlayerBackColumn, NSBoardGrid::PlayerBackColumn + 1,
            NSBoardGrid::PlayerFrontColumn - 1, NSBoardGrid::PlayerFrontColumn };
        break;
    }
    for (const int32 Column : Columns)
        for (const int32 Row : Rows) OutCells.Emplace(Row, Column);
}

float UNSBotStrategyDirector::ScorePlacementCell(const FNSCardDefinition& Card,
    const FNSPersistentPlayerBoardState& Board, const int32 Row,
    const int32 Column, const UNSCardCatalogSubsystem* Catalog) const
{
    const float Major = BotWeight(Catalog, TEXT("placement_doctrine_major"), 60.0f);
    const float Minor = BotWeight(Catalog, TEXT("placement_doctrine_minor"), 18.0f);
    const float Penalty = BotWeight(Catalog, TEXT("placement_doctrine_penalty"), 60.0f);
    const FName DoctrineId = Board.StrategicState.DoctrineId;
    int32 Frontline = 0;
    int32 SecondLine = 0;
    int32 RowCount = 0;
    int32 ColumnCount = 0;
    int32 Adjacent = 0;
    int32 NearestDistance = MAX_int32;
    for (const FNSPersistentUnitState& Unit : Board.Warriors)
    {
        Frontline += Unit.Column == NSBoardGrid::PlayerFrontColumn ? 1 : 0;
        SecondLine += Unit.Column == NSBoardGrid::PlayerFrontColumn - 1 ? 1 : 0;
        RowCount += Unit.Row == Row ? 1 : 0;
        ColumnCount += Unit.Column == Column ? 1 : 0;
        const int32 Distance = FMath::Abs(Unit.Row - Row) +
            FMath::Abs(Unit.Column - Column);
        NearestDistance = FMath::Min(NearestDistance, Distance);
        Adjacent += Distance == 1 ? 1 : 0;
    }

    float Score = 0.0f;
    if (DoctrineId == TEXT("doctrine.vanguard.human_shield"))
        Score += Column == NSBoardGrid::PlayerFrontColumn
            ? (Frontline == 0 ? Major : -Penalty) : (Frontline > 0 ? Minor : 0.0f);
    else if (DoctrineId == TEXT("doctrine.vanguard.speedster"))
        Score += Column == NSBoardGrid::PlayerFrontColumn - 1
            ? (SecondLine == 0 ? Major : -Penalty) : (SecondLine > 0 ? Minor : 0.0f);
    else if (DoctrineId == TEXT("doctrine.rearguard.elite_shooter") &&
        Card.PrimaryRole == ENSWarriorRole::Marksman)
        Score += Column == NSBoardGrid::PlayerBackColumn ? Major : -Penalty;
    else if (DoctrineId == TEXT("doctrine.rearguard.concentration"))
        Score += Column <= NSBoardGrid::PlayerBackColumn + 1 ? Minor : 0.0f;
    else if (DoctrineId == TEXT("doctrine.legion.united"))
        Score += Adjacent > 0 ? Minor * Adjacent : (Board.Warriors.IsEmpty() ? 0.0f : -Minor);
    else if (DoctrineId == TEXT("doctrine.legion.in_line") &&
        Board.StrategicState.DoctrineSelectedRow != INDEX_NONE)
        Score += Row == Board.StrategicState.DoctrineSelectedRow ? Major : -Penalty;
    else if (DoctrineId == TEXT("doctrine.dispersion.divide_conquer"))
        Score += NearestDistance == MAX_int32 ? 0.0f
            : Minor * static_cast<float>(FMath::Max(0, NearestDistance - 1)) -
                Minor * static_cast<float>(Adjacent);
    else if (DoctrineId == TEXT("doctrine.dispersion.broken_lines"))
        Score += RowCount == 0 && ColumnCount == 0
            ? Minor * 2.0f : -Minor * static_cast<float>(RowCount + ColumnCount);
    return Score;
}
