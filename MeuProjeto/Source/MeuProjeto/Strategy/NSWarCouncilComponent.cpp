#include "Strategy/NSWarCouncilComponent.h"

#include "Board/NSBoardField.h"
#include "Units/NSBoardUnit.h"

#include "Strategy/NSStrategicCatalogSubsystem.h"
#include "Engine/GameInstance.h"

const TArray<FNSWarCouncilDirective> UNSWarCouncilComponent::EmptyOptions;
const FNSPlayerStrategicState UNSWarCouncilComponent::EmptyState;

UNSWarCouncilComponent::UNSWarCouncilComponent()
{
    PrimaryComponentTick.bCanEverTick = false;
}

bool UNSWarCouncilComponent::BeginCouncil(const int32 PlayerIndex, const FName FactionId,
    const int32 Round)
{
    const UGameInstance* GameInstance = GetWorld() ? GetWorld()->GetGameInstance() : nullptr;
    const UNSStrategicCatalogSubsystem* Catalog = GameInstance
        ? GameInstance->GetSubsystem<UNSStrategicCatalogSubsystem>() : nullptr;
    if (!Catalog || !Catalog->IsValid() || PlayerIndex < 0) return false;
    FNSPlayerStrategicState& State = PlayerStates.FindOrAdd(PlayerIndex);
    TArray<FNSWarCouncilDirective>& Options = PendingOptions.FindOrAdd(PlayerIndex);
    Catalog->BuildCouncilOptions(FactionId, State, Round, PlayerIndex, Options);
    if (Options.Num() != 3) return false;
    PendingFactions.Add(PlayerIndex, FactionId);
    PendingRounds.Add(PlayerIndex, Round);
    UE_LOG(LogTemp, Display,
        TEXT("WAR_COUNCIL_OPTIONS: Player=%d Round=%d Options=%s,%s,%s Unique=true"),
        PlayerIndex + 1, Round, *Options[0].DirectiveId.ToString(),
        *Options[1].DirectiveId.ToString(), *Options[2].DirectiveId.ToString());
    return true;
}

bool UNSWarCouncilComponent::ChooseDirective(const int32 PlayerIndex, const FName DirectiveId,
    const int32 Round, const FGuid& TargetInstanceId,
    const TArray<FGuid>& ValidWarriorTargets, FString& OutMessage)
{
    TArray<FNSWarCouncilDirective>* Options = PendingOptions.Find(PlayerIndex);
    FNSWarCouncilDirective* Selected = Options ? Options->FindByPredicate(
        [DirectiveId](const FNSWarCouncilDirective& Entry)
        { return Entry.DirectiveId == DirectiveId; }) : nullptr;
    if (!Selected) { OutMessage = TEXT("Diretiva nao pertence a esta escolha"); return false; }
    if (Selected->bRequiresWarriorTarget &&
        (!TargetInstanceId.IsValid() || !ValidWarriorTargets.Contains(TargetInstanceId)))
    {
        OutMessage = TEXT("Escolha um Guerreiro implantado valido");
        return false;
    }
    FNSPlayerStrategicState& State = PlayerStates.FindOrAdd(PlayerIndex);
    FNSOwnedDirective* Owned = State.Directives.FindByPredicate(
        [DirectiveId](const FNSOwnedDirective& Entry) { return Entry.DirectiveId == DirectiveId; });
    if (!Owned)
    {
        Owned = &State.Directives.Emplace_GetRef();
        Owned->DirectiveId = DirectiveId;
        Owned->Tier = 1;
        Owned->AcquiredRound = Round;
    }
    else Owned->Tier = FMath::Min(Owned->Tier + 1, Selected->MaximumTier);
    if (Selected->bRequiresWarriorTarget) Owned->TargetInstanceId = TargetInstanceId;
    if (Selected->Duration == ENSDirectiveDuration::OncePerRound) Owned->Charges = 1;
    PendingOptions.Remove(PlayerIndex);
    PendingFactions.Remove(PlayerIndex);
    PendingRounds.Remove(PlayerIndex);
    OutMessage = FString::Printf(TEXT("%s adquirido - Tier %d"),
        *Selected->DisplayName, Owned->Tier);
    UE_LOG(LogTemp, Display,
        TEXT("WAR_COUNCIL_CHOICE_SUCCESS: Player=%d Directive=%s Tier=%d Target=%s OtherOptionsDiscarded=true"),
        PlayerIndex + 1, *DirectiveId.ToString(), Owned->Tier,
        *Owned->TargetInstanceId.ToString());
    return true;
}

const TArray<FNSWarCouncilDirective>& UNSWarCouncilComponent::GetPendingOptions(
    const int32 PlayerIndex) const
{
    const TArray<FNSWarCouncilDirective>* Result = PendingOptions.Find(PlayerIndex);
    return Result ? *Result : EmptyOptions;
}

const FNSPlayerStrategicState& UNSWarCouncilComponent::GetPlayerState(
    const int32 PlayerIndex) const
{
    const FNSPlayerStrategicState* Result = PlayerStates.Find(PlayerIndex);
    return Result ? *Result : EmptyState;
}

void UNSWarCouncilComponent::RestorePlayerState(const int32 PlayerIndex,
    const FNSPlayerStrategicState& State)
{
    PlayerStates.Add(PlayerIndex, State);
}

void UNSWarCouncilComponent::ClearBrokenTarget(const int32 PlayerIndex,
    const FGuid& RemovedInstanceId)
{
    FNSPlayerStrategicState* State = PlayerStates.Find(PlayerIndex);
    if (!State) return;
    for (FNSOwnedDirective& Directive : State->Directives)
        if (Directive.TargetInstanceId == RemovedInstanceId)
            Directive.TargetInstanceId.Invalidate();
}

int32 UNSWarCouncilComponent::CollectPeriodicIncome(const int32 PlayerIndex, const int32 Round)
{
    FNSPlayerStrategicState* State = PlayerStates.Find(PlayerIndex);
    const UGameInstance* GameInstance = GetWorld() ? GetWorld()->GetGameInstance() : nullptr;
    const UNSStrategicCatalogSubsystem* Catalog = GameInstance
        ? GameInstance->GetSubsystem<UNSStrategicCatalogSubsystem>() : nullptr;
    if (!State || !Catalog) return 0;
    FNSOwnedDirective* Riches = State->Directives.FindByPredicate([](const FNSOwnedDirective& D)
        { return D.DirectiveId == TEXT("directive_nile_riches"); });
    const FNSWarCouncilDirective* Definition = Riches
        ? Catalog->FindDirective(Riches->DirectiveId) : nullptr;
    if (!Riches || !Definition) return 0;
    const int32 Index = FMath::Clamp(Riches->Tier - 1, 0,
        Definition->TierSecondaryValues.Num() - 1);
    const int32 Interval = FMath::Max(1,
        FMath::RoundToInt(Definition->TierSecondaryValues[Index]));
    if (Round <= Riches->AcquiredRound || Round % Interval != 0) return 0;
    return Riches->Tier >= 3 ? 2 : 1;
}

bool UNSWarCouncilComponent::ConsumeFactoryWhistle(const int32 PlayerIndex,
    const int32 Round, FNSBuffModifiers& OutModifiers)
{
    FNSPlayerStrategicState* State = PlayerStates.Find(PlayerIndex);
    const UGameInstance* GameInstance = GetWorld() ? GetWorld()->GetGameInstance() : nullptr;
    const UNSStrategicCatalogSubsystem* Catalog = GameInstance
        ? GameInstance->GetSubsystem<UNSStrategicCatalogSubsystem>() : nullptr;
    if (!State || !Catalog) return false;
    FNSOwnedDirective* Whistle = State->Directives.FindByPredicate([](const FNSOwnedDirective& D)
        { return D.DirectiveId == TEXT("directive_factory_whistle"); });
    if (!Whistle || Whistle->LastTriggeredRound == Round) return false;
    const FNSWarCouncilDirective* Definition = Catalog->FindDirective(Whistle->DirectiveId);
    if (!Definition || !Definition->TierModifiers.IsValidIndex(Whistle->Tier - 1)) return false;
    OutModifiers = Definition->TierModifiers[Whistle->Tier - 1];
    Whistle->LastTriggeredRound = Round;
    return true;
}

float UNSWarCouncilComponent::GetSellRefundRatio(const int32 PlayerIndex,
    const float DefaultRatio) const
{
    const FNSPlayerStrategicState* State = PlayerStates.Find(PlayerIndex);
    const UGameInstance* GameInstance = GetWorld() ? GetWorld()->GetGameInstance() : nullptr;
    const UNSStrategicCatalogSubsystem* Catalog = GameInstance
        ? GameInstance->GetSubsystem<UNSStrategicCatalogSubsystem>() : nullptr;
    const FNSOwnedDirective* Vaults = State ? State->Directives.FindByPredicate(
        [](const FNSOwnedDirective& D)
        { return D.DirectiveId == TEXT("directive_campaign_vaults"); }) : nullptr;
    const FNSWarCouncilDirective* Definition = Vaults && Catalog
        ? Catalog->FindDirective(Vaults->DirectiveId) : nullptr;
    return Definition && Definition->TierPrimaryValues.IsValidIndex(Vaults->Tier - 1)
        ? Definition->TierPrimaryValues[Vaults->Tier - 1] : DefaultRatio;
}

bool UNSWarCouncilComponent::UpgradeOwnedDirectiveWithSeal(const int32 PlayerIndex)
{
    FNSPlayerStrategicState* State = PlayerStates.Find(PlayerIndex);
    const UGameInstance* GameInstance = GetWorld() ? GetWorld()->GetGameInstance() : nullptr;
    const UNSStrategicCatalogSubsystem* Catalog = GameInstance
        ? GameInstance->GetSubsystem<UNSStrategicCatalogSubsystem>() : nullptr;
    if (!State || !Catalog || State->Directives.IsEmpty())
    {
        if (State) ++State->PendingCouncilRerolls;
        return false;
    }
    for (FNSOwnedDirective& Owned : State->Directives)
        if (const FNSWarCouncilDirective* Definition = Catalog->FindDirective(Owned.DirectiveId);
            Definition && Owned.Tier < Definition->MaximumTier)
        { ++Owned.Tier; return true; }
    ++State->PendingCouncilRerolls;
    return false;
}

int32 UNSWarCouncilComponent::GetImmediateGoldValue(const int32 PlayerIndex,
    const FName DirectiveId) const
{
    const FNSPlayerStrategicState* State = PlayerStates.Find(PlayerIndex);
    const UGameInstance* GI = GetWorld() ? GetWorld()->GetGameInstance() : nullptr;
    const UNSStrategicCatalogSubsystem* Catalog = GI
        ? GI->GetSubsystem<UNSStrategicCatalogSubsystem>() : nullptr;
    const FNSOwnedDirective* Owned = State ? State->Directives.FindByPredicate(
        [DirectiveId](const FNSOwnedDirective& D)
        { return D.DirectiveId == DirectiveId; }) : nullptr;
    const FNSWarCouncilDirective* Definition = Owned && Catalog
        ? Catalog->FindDirective(DirectiveId) : nullptr;
    return Definition && Definition->TierPrimaryValues.IsValidIndex(Owned->Tier - 1)
        ? FMath::RoundToInt(Definition->TierPrimaryValues[Owned->Tier - 1]) : 0;
}

void UNSWarCouncilComponent::ApplyUnitEffects(const int32 PlayerIndex,
    ANSBoardUnit* Unit, const bool bInvading) const
{
    const FNSPlayerStrategicState* State = PlayerStates.Find(PlayerIndex);
    const UGameInstance* GI = GetWorld() ? GetWorld()->GetGameInstance() : nullptr;
    const UNSStrategicCatalogSubsystem* Catalog = GI
        ? GI->GetSubsystem<UNSStrategicCatalogSubsystem>() : nullptr;
    if (!State || !Catalog || !Unit) return;
    float ChampionMultiplier = 1.0f;
    for (const FNSOwnedDirective& Owned : State->Directives)
    {
        const FNSWarCouncilDirective* Definition = Catalog->FindDirective(Owned.DirectiveId);
        const int32 TierIndex = Owned.Tier - 1;
        if (!Definition || !Definition->TierModifiers.IsValidIndex(TierIndex)) continue;
        const FNSBuffModifiers& SourceModifiers = Definition->TierModifiers[TierIndex];
        FNSBuffModifiers Modifiers;
        bool bApply = false;
        if (Owned.DirectiveId == TEXT("directive_desert_wind"))
        {
            Modifiers.MoveSpeedMultiplier = SourceModifiers.MoveSpeedMultiplier;
            Modifiers.AttackSpeedMultiplier = bInvading
                ? SourceModifiers.AttackSpeedMultiplier : 1.0f;
            bApply = true;
        }
        else if (Owned.DirectiveId == TEXT("directive_embalming_ritual") &&
            Unit->GetSourceCardInstanceId() == Owned.TargetInstanceId)
        {
            Modifiers.ShieldBonus = Unit->GetMaxHealth() * SourceModifiers.ShieldBonus;
            bApply = true;
        }
        else if (Owned.DirectiveId == TEXT("directive_pressure_overload") &&
            Unit->GetSourceCardInstanceId() == Owned.TargetInstanceId)
        {
            Modifiers.AttackSpeedMultiplier = SourceModifiers.AttackSpeedMultiplier;
            if (Definition->TierSecondaryValues.IsValidIndex(TierIndex))
                Unit->SetNonLethalCombatDrain(Definition->TierSecondaryValues[TierIndex]);
            bApply = true;
        }
        else if (Owned.DirectiveId == TEXT("directive_lubricated_gears"))
        {
            Modifiers.MoveSpeedMultiplier = SourceModifiers.MoveSpeedMultiplier;
            bApply = true;
        }
        else if (Owned.DirectiveId == TEXT("directive_veteran_platoon") &&
            Unit->GetUnitKind() == ENSBoardUnitKind::Soldier)
        {
            Modifiers = SourceModifiers;
            bApply = true;
        }
        else if (Owned.DirectiveId == TEXT("directive_siege_doctrine"))
        {
            Modifiers.FieldDamageMultiplier = SourceModifiers.FieldDamageMultiplier;
            bApply = true;
        }
        else if (Owned.DirectiveId == TEXT("directive_champion_hunters") &&
            Definition->TierPrimaryValues.IsValidIndex(TierIndex))
            ChampionMultiplier = 1.0f + Definition->TierPrimaryValues[TierIndex];
        if (!bApply) continue;
        FNSBuffInstance Buff;
        Buff.Source = Owned.DirectiveId;
        Buff.DisplayName = Definition->DisplayName;
        Buff.Description = Definition->Description;
        Buff.Persistence = ENSBuffPersistence::PermanentMatch;
        Buff.StackRule = ENSBuffStackRule::UniqueBySource;
        Buff.Modifiers = Modifiers;
        Buff.Tooltip = FString::Printf(TEXT("Conselho de Guerra | Tier %d"), Owned.Tier);
        Unit->ApplyPermanentBuff(Buff);
    }
    Unit->SetStrategicDamageMultipliers(0.0f, ChampionMultiplier);
}

void UNSWarCouncilComponent::ApplyFieldEffects(const int32 PlayerIndex,
    ANSBoardField* Field) const
{
    const FNSPlayerStrategicState* State = PlayerStates.Find(PlayerIndex);
    const UGameInstance* GI = GetWorld() ? GetWorld()->GetGameInstance() : nullptr;
    const UNSStrategicCatalogSubsystem* Catalog = GI
        ? GI->GetSubsystem<UNSStrategicCatalogSubsystem>() : nullptr;
    if (!State || !Catalog || !Field) return;
    for (const FNSOwnedDirective& Owned : State->Directives)
    {
        const FNSWarCouncilDirective* Definition = Catalog->FindDirective(Owned.DirectiveId);
        const int32 TierIndex = Owned.Tier - 1;
        if (!Definition || !Definition->TierModifiers.IsValidIndex(TierIndex)) continue;
        FNSBuffModifiers Modifiers;
        bool bApply = false;
        if (Owned.DirectiveId == TEXT("directive_lubricated_gears"))
        { Modifiers.IntervalMultiplier = Definition->TierModifiers[TierIndex].IntervalMultiplier; bApply = true; }
        else if (Owned.DirectiveId == TEXT("directive_reinforced_fortifications") &&
            !Field->IsOffensiveMagic())
        { Modifiers = Definition->TierModifiers[TierIndex]; bApply = true; }
        if (!bApply) continue;
        FNSBuffInstance Buff;
        Buff.Source = Owned.DirectiveId;
        Buff.DisplayName = Definition->DisplayName;
        Buff.Description = Definition->Description;
        Buff.Persistence = ENSBuffPersistence::PermanentMatch;
        Buff.StackRule = ENSBuffStackRule::UniqueBySource;
        Buff.Modifiers = Modifiers;
        Buff.Tooltip = FString::Printf(TEXT("Conselho de Guerra | Tier %d"), Owned.Tier);
        Field->ApplyPermanentBuff(Buff);
    }
}
