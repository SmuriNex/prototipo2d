#include "Strategy/NSStrategicCatalogSubsystem.h"

#include "Dom/JsonObject.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"

namespace
{
    constexpr int32 ExpectedGenericDirectiveCount = 12;
    constexpr int32 ExpectedFactionDirectiveCount = 4;
    constexpr int32 ExpectedMigratedSupportCount = 6;
    constexpr int32 ExpectedDirectiveCount = ExpectedGenericDirectiveCount +
        ExpectedFactionDirectiveCount * 4;

    const FName PharaohFactionId(TEXT("pharaoh"));
    const FName SteamFactionId(TEXT("steam"));
    const FName RoundTableFactionId(TEXT("round_table"));
    const FName PowerfulFamilyFactionId(TEXT("powerful_family"));
    const FName SoldierTag(TEXT("soldier"));
    const FName FieldTag(TEXT("field"));
    const FName WarriorTag(TEXT("warrior"));
    const FName RangedTag(TEXT("ranged"));
    const FName TankTag(TEXT("tank"));
    const FName ChampionTag(TEXT("champion"));
    const FName EconomyTag(TEXT("economy"));
    const FName InvasionTag(TEXT("invasion"));
    const FName ScoutingTag(TEXT("scouting"));

    bool IsSupportedFactionId(const FName FactionId)
    {
        return FactionId.IsNone() || FactionId == PharaohFactionId || FactionId == SteamFactionId ||
            FactionId == RoundTableFactionId || FactionId == PowerfulFamilyFactionId;
    }

    bool IsSupportedCompositionTag(const FName Tag)
    {
        return Tag == SoldierTag || Tag == FieldTag || Tag == WarriorTag || Tag == RangedTag ||
            Tag == TankTag || Tag == ChampionTag || Tag == EconomyTag || Tag == InvasionTag ||
            Tag == ScoutingTag;
    }

    ENSCardRarity ParseRarity(const FString& Value)
    {
        if (Value.Equals(TEXT("Uncommon"))) return ENSCardRarity::Uncommon;
        if (Value.Equals(TEXT("Rare"))) return ENSCardRarity::Rare;
        if (Value.Equals(TEXT("Epic"))) return ENSCardRarity::Epic;
        return ENSCardRarity::Common;
    }

    ENSDirectiveDuration ParseDuration(const FString& Value)
    {
        if (Value.Equals(TEXT("Immediate"))) return ENSDirectiveDuration::Immediate;
        if (Value.Equals(TEXT("NextCombat"))) return ENSDirectiveDuration::NextCombat;
        if (Value.Equals(TEXT("OncePerRound"))) return ENSDirectiveDuration::OncePerRound;
        return ENSDirectiveDuration::PermanentMatch;
    }

    double Number(const TSharedPtr<FJsonObject>& Object, const TCHAR* Name,
        const double Fallback)
    {
        double Result = Fallback;
        Object->TryGetNumberField(Name, Result);
        return Result;
    }
}

void UNSStrategicCatalogSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
    Super::Initialize(Collection);
    Reload();
}

bool UNSStrategicCatalogSubsystem::Reload()
{
    Directives.Reset();
    Errors.Reset();
    FString Json;
    const FString Path = FPaths::Combine(FPaths::ProjectContentDir(),
        TEXT("Data/Strategy/war_systems.json"));
    if (!FFileHelper::LoadFileToString(Json, *Path))
    {
        Errors.Add(FString::Printf(TEXT("Nao foi possivel ler %s"), *Path));
        bValid = false;
        return false;
    }
    TSharedPtr<FJsonObject> Root;
    const TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(Json);
    if (!FJsonSerializer::Deserialize(Reader, Root) || !Root.IsValid())
    {
        Errors.Add(TEXT("JSON estrategico invalido"));
        bValid = false;
        return false;
    }
    const TArray<TSharedPtr<FJsonValue>>* Values = nullptr;
    if (!Root->TryGetArrayField(TEXT("directives"), Values))
    {
        Errors.Add(TEXT("Campo directives ausente"));
        bValid = false;
        return false;
    }
    for (const TSharedPtr<FJsonValue>& Value : *Values)
    {
        const TSharedPtr<FJsonObject> Object = Value->AsObject();
        if (!Object.IsValid()) continue;
        FNSWarCouncilDirective Definition;
        Definition.DirectiveId = FName(Object->GetStringField(TEXT("directive_id")));
        Definition.LegacySupportCardId = FName(Object->GetStringField(TEXT("legacy_support_card_id")));
        Definition.DisplayName = Object->GetStringField(TEXT("display_name"));
        Definition.Description = Object->GetStringField(TEXT("description"));
        Definition.FactionId = FName(Object->GetStringField(TEXT("faction_id")));
        Definition.Duration = ParseDuration(Object->GetStringField(TEXT("duration")));
        Definition.Rarity = ParseRarity(Object->GetStringField(TEXT("rarity")));
        Definition.VisualId = FName(Object->GetStringField(TEXT("visual_id")));
        Definition.DrawWeight = Number(Object, TEXT("draw_weight"), 1.0);
        Definition.MaximumTier = static_cast<int32>(Number(Object, TEXT("maximum_tier"), 3));
        Definition.bRequiresWarriorTarget = Object->GetBoolField(TEXT("requires_target"));
        const TArray<TSharedPtr<FJsonValue>>* Tags = nullptr;
        if (Object->TryGetArrayField(TEXT("composition_tags"), Tags))
            for (const TSharedPtr<FJsonValue>& Tag : *Tags)
                Definition.CompositionTags.Add(FName(Tag->AsString()));
        const TArray<TSharedPtr<FJsonValue>>* Tiers = nullptr;
        if (Object->TryGetArrayField(TEXT("tiers"), Tiers))
            for (const TSharedPtr<FJsonValue>& TierValue : *Tiers)
            {
                const TSharedPtr<FJsonObject> Tier = TierValue->AsObject();
                FNSBuffModifiers Modifiers;
                Modifiers.AttackMultiplier = Number(Tier, TEXT("attack_multiplier"), 1.0);
                Modifiers.DefenseBonus = Number(Tier, TEXT("defense_bonus"), 0.0);
                Modifiers.MaxHealthMultiplier = Number(Tier, TEXT("health_multiplier"), 1.0);
                Modifiers.MoveSpeedMultiplier = Number(Tier, TEXT("move_multiplier"), 1.0);
                Modifiers.AttackSpeedMultiplier = Number(Tier, TEXT("attack_speed_multiplier"), 1.0);
                Modifiers.ShieldBonus = Number(Tier, TEXT("shield_ratio"), 0.0);
                Modifiers.FieldDamageMultiplier = Number(Tier, TEXT("field_damage_multiplier"), 1.0);
                Modifiers.IntervalMultiplier = Number(Tier, TEXT("interval_multiplier"), 1.0);
                Definition.TierModifiers.Add(Modifiers);
                Definition.TierPrimaryValues.Add(Number(Tier, TEXT("primary"), 0.0));
                Definition.TierSecondaryValues.Add(Number(Tier, TEXT("secondary"), 0.0));
            }
        bool bDefinitionValid = !Definition.DirectiveId.IsNone() &&
            !Directives.Contains(Definition.DirectiveId) &&
            Definition.MaximumTier == 3 && Definition.TierModifiers.Num() == Definition.MaximumTier &&
            !Definition.DisplayName.IsEmpty() && !Definition.Description.IsEmpty() &&
            !Definition.VisualId.IsNone() && Definition.DrawWeight > 0.0f &&
            IsSupportedFactionId(Definition.FactionId) && !Definition.CompositionTags.IsEmpty();
        for (const FName Tag : Definition.CompositionTags)
            bDefinitionValid &= IsSupportedCompositionTag(Tag);
        if (!bDefinitionValid)
        {
            Errors.Add(FString::Printf(TEXT("Diretiva invalida ou duplicada: %s"),
                *Definition.DirectiveId.ToString()));
            continue;
        }
        Directives.Add(Definition.DirectiveId, Definition);
    }
    int32 Migrated = 0, Generic = 0, Pharaoh = 0, Steam = 0, RoundTable = 0, PowerfulFamily = 0;
    for (const TPair<FName, FNSWarCouncilDirective>& Pair : Directives)
    {
        Migrated += !Pair.Value.LegacySupportCardId.IsNone();
        Generic += Pair.Value.FactionId.IsNone();
        Pharaoh += Pair.Value.FactionId == PharaohFactionId;
        Steam += Pair.Value.FactionId == SteamFactionId;
        RoundTable += Pair.Value.FactionId == RoundTableFactionId;
        PowerfulFamily += Pair.Value.FactionId == PowerfulFamilyFactionId;
    }
    const bool bExactCatalogShape = Directives.Num() == ExpectedDirectiveCount &&
        Migrated == ExpectedMigratedSupportCount && Generic == ExpectedGenericDirectiveCount &&
        Pharaoh == ExpectedFactionDirectiveCount && Steam == ExpectedFactionDirectiveCount &&
        RoundTable == ExpectedFactionDirectiveCount && PowerfulFamily == ExpectedFactionDirectiveCount;
    if (!bExactCatalogShape)
    {
        Errors.Add(FString::Printf(
            TEXT("Catalogo exige 28 diretivas: Genericas=%d Farao=%d Vapor=%d Tavola=%d Familia=%d Migradas=%d"),
            Generic, Pharaoh, Steam, RoundTable, PowerfulFamily, Migrated));
    }
    bValid = Errors.IsEmpty();
    if (bValid)
    {
        UE_LOG(LogTemp, Display,
            TEXT("STRATEGIC_CATALOG_SUCCESS: Directives=%d MigratedSupports=%d Generic=%d Errors=0"),
            Directives.Num(), Migrated, Generic);
    }
    else
    {
        UE_LOG(LogTemp, Error,
            TEXT("STRATEGIC_CATALOG_FAILED: Directives=%d MigratedSupports=%d Generic=%d Errors=%d"),
            Directives.Num(), Migrated, Generic, Errors.Num());
    }
    return bValid;
}

const FNSWarCouncilDirective* UNSStrategicCatalogSubsystem::FindDirective(
    const FName DirectiveId) const
{
    return Directives.Find(DirectiveId);
}

void UNSStrategicCatalogSubsystem::GetDirectivesForFaction(const FName FactionId,
    TArray<const FNSWarCouncilDirective*>& OutDirectives) const
{
    OutDirectives.Reset();
    for (const TPair<FName, FNSWarCouncilDirective>& Pair : Directives)
        if (Pair.Value.FactionId.IsNone() || Pair.Value.FactionId == FactionId)
            OutDirectives.Add(&Pair.Value);
    OutDirectives.Sort([](const FNSWarCouncilDirective& A, const FNSWarCouncilDirective& B)
        { return A.DirectiveId.LexicalLess(B.DirectiveId); });
}

void UNSStrategicCatalogSubsystem::BuildCouncilOptions(const FName FactionId,
    const FNSPlayerStrategicState& State, const int32 Round, const int32 PlayerIndex,
    const bool bHasValidWarriorTarget, TArray<FNSWarCouncilDirective>& OutOptions) const
{
    OutOptions.Reset();
    TArray<const FNSWarCouncilDirective*> Compatible;
    GetDirectivesForFaction(FactionId, Compatible);
    const uint32 SelectionSeed = static_cast<uint32>(7103 + Round * 97 + PlayerIndex * 131);
    auto OwnedTier = [&State](const FName Id)
    {
        const FNSOwnedDirective* Owned = State.Directives.FindByPredicate(
            [Id](const FNSOwnedDirective& Entry) { return Entry.DirectiveId == Id; });
        return Owned ? Owned->Tier : 0;
    };
    Compatible.RemoveAll([&OwnedTier, bHasValidWarriorTarget](const FNSWarCouncilDirective* Definition)
        {
            return !Definition ||
                (!bHasValidWarriorTarget && Definition->bRequiresWarriorTarget) ||
                OwnedTier(Definition->DirectiveId) >= Definition->MaximumTier;
        });
    Compatible.Sort([SelectionSeed, &OwnedTier](const FNSWarCouncilDirective& A,
        const FNSWarCouncilDirective& B)
    {
        const float ScoreA = A.DrawWeight + (OwnedTier(A.DirectiveId) > 0 ? 0.8f : 0.0f) +
            static_cast<float>(HashCombine(GetTypeHash(A.DirectiveId), SelectionSeed) % 251) / 1000.0f;
        const float ScoreB = B.DrawWeight + (OwnedTier(B.DirectiveId) > 0 ? 0.8f : 0.0f) +
            static_cast<float>(HashCombine(GetTypeHash(B.DirectiveId), SelectionSeed) % 251) / 1000.0f;
        return FMath::IsNearlyEqual(ScoreA, ScoreB)
            ? A.DirectiveId.LexicalLess(B.DirectiveId) : ScoreA > ScoreB;
    });
    const FNSWarCouncilDirective* const* FactionResult = Compatible.FindByPredicate(
        [FactionId](const FNSWarCouncilDirective* D) { return D && D->FactionId == FactionId; });
    const FNSWarCouncilDirective* const* GenericResult = Compatible.FindByPredicate(
        [](const FNSWarCouncilDirective* D) { return D && D->FactionId.IsNone(); });
    const FNSWarCouncilDirective* FactionOption = FactionResult ? *FactionResult : nullptr;
    const FNSWarCouncilDirective* GenericOption = GenericResult ? *GenericResult : nullptr;
    const FNSWarCouncilDirective* OwnedUpgradeOption = nullptr;
    for (const FNSOwnedDirective& Owned : State.Directives)
    {
        const FNSWarCouncilDirective* Definition = FindDirective(Owned.DirectiveId);
        if (Definition && Owned.Tier < Definition->MaximumTier &&
            (Definition->FactionId.IsNone() || Definition->FactionId == FactionId) &&
            (bHasValidWarriorTarget || !Definition->bRequiresWarriorTarget))
        {
            OwnedUpgradeOption = Definition;
            break;
        }
    }
    if (FactionOption) OutOptions.Add(*FactionOption);
    if (GenericOption && (!FactionOption || GenericOption->DirectiveId != FactionOption->DirectiveId))
        OutOptions.Add(*GenericOption);
    if (OwnedUpgradeOption && OutOptions.Num() < 3 &&
        !OutOptions.ContainsByPredicate([OwnedUpgradeOption](const FNSWarCouncilDirective& Existing)
            { return Existing.DirectiveId == OwnedUpgradeOption->DirectiveId; }))
        OutOptions.Add(*OwnedUpgradeOption);
    for (const FNSWarCouncilDirective* Candidate : Compatible)
        if (Candidate && OutOptions.Num() < 3 &&
            !OutOptions.ContainsByPredicate([Candidate](const FNSWarCouncilDirective& Existing)
                { return Existing.DirectiveId == Candidate->DirectiveId; }))
            OutOptions.Add(*Candidate);
}

void UNSStrategicCatalogSubsystem::BuildCouncilOptions(const FName FactionId,
    const FNSPlayerStrategicState& State, const int32 Round, const int32 PlayerIndex,
    TArray<FNSWarCouncilDirective>& OutOptions) const
{
    BuildCouncilOptions(FactionId, State, Round, PlayerIndex, true, OutOptions);
}
