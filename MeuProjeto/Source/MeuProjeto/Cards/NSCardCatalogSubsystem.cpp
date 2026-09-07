#include "Cards/NSCardCatalogSubsystem.h"

#include "Dom/JsonObject.h"
#include "HAL/FileManager.h"
#include "GameplayV2/PowerfulFamily/NSPowerfulFamilySpecialStrategies.h"
#include "GameplayV2/Pharaoh/NSPharaohSpecialStrategies.h"
#include "GameplayV2/RoundTable/NSRoundTableSpecialStrategies.h"
#include "GameplayV2/Steam/NSSteamSpecialStrategies.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"

namespace NSCatalog
{
    const TArray<ENSDeckTheme>& GetSupportedThemes()
    {
        static const TArray<ENSDeckTheme> Themes = {
            ENSDeckTheme::LandsOfPharaoh,
            ENSDeckTheme::SteamAge,
            ENSDeckTheme::RoundTable,
            ENSDeckTheme::PowerfulFamily
        };
        return Themes;
    }

    template<typename TEnum>
    bool ParseEnum(const FString& Text, TEnum& OutValue)
    {
        const UEnum* Enum = StaticEnum<TEnum>();
        const int64 Value = Enum ? Enum->GetValueByNameString(Text) : INDEX_NONE;
        if (Value == INDEX_NONE)
        {
            return false;
        }
        OutValue = static_cast<TEnum>(Value);
        return true;
    }

    FString DataPath(const FString& RelativePath)
    {
        return FPaths::Combine(FPaths::ProjectContentDir(), TEXT("Data"), RelativePath);
    }
}

void UNSCardCatalogSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
    Super::Initialize(Collection);
    ReloadCatalog();
}

bool UNSCardCatalogSubsystem::ReloadCatalog()
{
    CardsById.Reset();
    DecksByTheme.Reset();
    ValidationErrors.Reset();
    Balance = FNSGameplayBalance();

    bool bLoaded = true;
    bLoaded &= LoadCardsFile(TEXT("Cards/pharaoh_cards.json"), ENSDeckTheme::LandsOfPharaoh);
    bLoaded &= LoadCardsFile(TEXT("Cards/steam_cards.json"), ENSDeckTheme::SteamAge);
    bLoaded &= LoadCardsFile(TEXT("Cards/round_table_cards.json"), ENSDeckTheme::RoundTable);
    bLoaded &= LoadCardsFile(TEXT("Cards/powerful_family_cards.json"), ENSDeckTheme::PowerfulFamily);
    bLoaded &= LoadDeckFile(TEXT("Decks/pharaoh_deck.json"), ENSDeckTheme::LandsOfPharaoh);
    bLoaded &= LoadDeckFile(TEXT("Decks/steam_deck.json"), ENSDeckTheme::SteamAge);
    bLoaded &= LoadDeckFile(TEXT("Decks/round_table_deck.json"), ENSDeckTheme::RoundTable);
    bLoaded &= LoadDeckFile(TEXT("Decks/powerful_family_deck.json"), ENSDeckTheme::PowerfulFamily);
    bLoaded &= LoadBalanceFile(TEXT("Balance/gameplay_balance.json"));
    bCatalogValid = bLoaded && ValidateCatalog();
    if (!bCatalogValid)
    {
        for (const FString& Error : ValidationErrors)
        {
            UE_LOG(LogTemp, Error, TEXT("CARD_DATA_ERROR: %s"), *Error);
        }
        BuildSafeFallback();
        UE_LOG(LogTemp, Error, TEXT("CARD_CATALOG_FALLBACK_ACTIVE: faction selection will fail safely until JSON is fixed"));
        return false;
    }

    UE_LOG(LogTemp, Display,
        TEXT("FACTION_POOL_LOAD_SUCCESS: Cards=%d Factions=%d Pool=Infinite"),
        CardsById.Num(), DecksByTheme.Num());
    return true;
}

const FNSCardDefinition* UNSCardCatalogSubsystem::FindCard(const FName CardId) const
{
    return CardsById.Find(CardId);
}

const FNSDeckDefinition* UNSCardCatalogSubsystem::FindDeck(const ENSDeckTheme Theme) const
{
    return DecksByTheme.Find(Theme);
}

void UNSCardCatalogSubsystem::GetAvailableDeckThemes(TArray<ENSDeckTheme>& OutThemes) const
{
    OutThemes.Reset();
    for (const ENSDeckTheme Theme : NSCatalog::GetSupportedThemes())
    {
        if (DecksByTheme.Contains(Theme))
        {
            OutThemes.Add(Theme);
        }
    }
}

void UNSCardCatalogSubsystem::GetCardsForDeck(const ENSDeckTheme Theme,
    TArray<const FNSCardDefinition*>& OutCards, const bool bActiveOnly) const
{
    OutCards.Reset();
    const FNSDeckDefinition* Deck = FindDeck(Theme);
    if (!Deck) return;

    // O manifesto do deck e a fonte de verdade do pool. Definicoes extras
    // podem existir no catalogo para conteudo futuro, mas nunca entram em mao,
    // compra de bot, mercado ou qualquer sorteio desta faccao sem antes serem
    // adicionadas explicitamente ao JSON do deck.
    for (const FNSDeckCardEntry& Entry : Deck->Cards)
    {
        const FNSCardDefinition* Card = CardsById.Find(Entry.CardId);
        if (Card && Card->Deck == Theme &&
            (!bActiveOnly || Card->Availability == ENSCardAvailability::Active))
        {
            OutCards.Add(Card);
        }
    }
}

bool UNSCardCatalogSubsystem::IsCardActive(const FName CardId) const
{
    const FNSCardDefinition* Definition = FindCard(CardId);
    if (!Definition || Definition->Availability != ENSCardAvailability::Active) return false;
    const FNSDeckDefinition* Deck = FindDeck(Definition->Deck);
    return Deck && Deck->Cards.ContainsByPredicate([CardId](const FNSDeckCardEntry& Entry)
    {
        return Entry.CardId == CardId;
    });
}

bool UNSCardCatalogSubsystem::LoadJsonObject(const FString& RelativePath,
    TSharedPtr<FJsonObject>& OutObject)
{
    const FString FullPath = NSCatalog::DataPath(RelativePath);
    FString JsonText;
    if (!FFileHelper::LoadFileToString(JsonText, *FullPath))
    {
        ValidationErrors.Add(FString::Printf(TEXT("Missing data file: %s"), *FullPath));
        return false;
    }
    const TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(JsonText);
    if (!FJsonSerializer::Deserialize(Reader, OutObject) || !OutObject.IsValid())
    {
        ValidationErrors.Add(FString::Printf(TEXT("Invalid JSON: %s"), *FullPath));
        return false;
    }
    return true;
}

bool UNSCardCatalogSubsystem::LoadCardsFile(const FString& RelativePath,
    const ENSDeckTheme ExpectedDeck)
{
    TSharedPtr<FJsonObject> Root;
    if (!LoadJsonObject(RelativePath, Root)) return false;
    const TArray<TSharedPtr<FJsonValue>>* Cards = nullptr;
    if (!Root->TryGetArrayField(TEXT("cards"), Cards) || !Cards)
    {
        ValidationErrors.Add(RelativePath + TEXT(": missing cards array"));
        return false;
    }

    bool bValid = true;
    for (const TSharedPtr<FJsonValue>& Value : *Cards)
    {
        const TSharedPtr<FJsonObject> Object = Value.IsValid() ? Value->AsObject() : nullptr;
        if (!Object.IsValid()) { bValid = false; continue; }
        FNSCardDefinition Definition;
        FString CardId, VisualId, Type, Deck, FactionId, Rarity, Ability, Role, TargetMode;
        FString Availability = TEXT("Active");
        double Number = 0.0;
        if (Object->TryGetNumberField(TEXT("combat_design_version"), Number))
        {
            Definition.CombatDesignVersion = FMath::RoundToInt(Number) == 2
                ? ENSCombatDesignVersion::ModularV2
                : ENSCombatDesignVersion::LegacyV1;
        }
        const bool bCombatV2 = Definition.CombatDesignVersion ==
            ENSCombatDesignVersion::ModularV2;
        bValid &= Object->TryGetStringField(TEXT("card_id"), CardId);
        bValid &= Object->TryGetStringField(TEXT("visual_id"), VisualId);
        bValid &= Object->TryGetStringField(TEXT("display_name"), Definition.DisplayName);
        bValid &= Object->TryGetStringField(TEXT("hud_label"), Definition.HudLabel);
        bValid &= Object->TryGetStringField(TEXT("description"), Definition.Description);
        bValid &= Object->TryGetStringField(TEXT("type"), Type);
        bValid &= Object->TryGetStringField(TEXT("deck"), Deck);
        bValid &= Object->TryGetStringField(TEXT("faction_id"), FactionId);
        bValid &= Object->TryGetStringField(TEXT("rarity"), Rarity);
        if (!Object->TryGetStringField(TEXT("ability"), Ability))
        {
            Ability = TEXT("None");
            bValid &= bCombatV2;
        }
        if (!Object->TryGetStringField(TEXT("combat_role"), Role))
        {
            Role = TEXT("None");
            bValid &= bCombatV2;
        }
        if (!Object->TryGetStringField(TEXT("target_mode"), TargetMode))
        {
            TargetMode = TEXT("None");
            bValid &= bCombatV2;
        }
        Object->TryGetStringField(TEXT("availability"), Availability);
        if (Object->TryGetNumberField(TEXT("copies"), Number)) Definition.CopyCount = FMath::RoundToInt(Number);
        if (Object->TryGetNumberField(TEXT("draw_weight"), Number)) Definition.DrawWeight = Number; else bValid = false;
        if (Object->TryGetNumberField(TEXT("gold_cost"), Number)) Definition.GoldCost = FMath::RoundToInt(Number); else bValid = false;
        if (Object->TryGetNumberField(TEXT("max_level"), Number)) Definition.MaxLevel = FMath::RoundToInt(Number); else bValid = false;
        if (Object->TryGetNumberField(TEXT("unit_variant"), Number)) Definition.UnitVariant = FMath::RoundToInt(Number); else bValid = false;
        if (Object->TryGetNumberField(TEXT("base_health"), Number)) Definition.BaseHealth = Number;
        if (Object->TryGetNumberField(TEXT("base_damage"), Number)) Definition.BaseDamage = Number;
        if (Object->TryGetNumberField(TEXT("move_speed"), Number)) Definition.MoveSpeed = Number;
        if (Object->TryGetNumberField(TEXT("attack_interval"), Number)) Definition.AttackInterval = Number;
        if (Object->TryGetNumberField(TEXT("attack_range"), Number)) Definition.AttackRange = Number;
        Definition.CardId = FName(CardId);
        Definition.VisualId = FName(VisualId);
        Definition.FactionId = FName(FactionId);
        bValid &= NSCatalog::ParseEnum(Type, Definition.Type);
        bValid &= NSCatalog::ParseEnum(Availability, Definition.Availability);
        bValid &= NSCatalog::ParseEnum(Deck, Definition.Deck);
        bValid &= NSCatalog::ParseEnum(Rarity, Definition.Rarity);
        bValid &= NSCatalog::ParseEnum(Ability, Definition.Ability);
        bValid &= NSCatalog::ParseEnum(Role, Definition.CombatRole);
        bValid &= NSCatalog::ParseEnum(TargetMode, Definition.TargetMode);
        if (Definition.Deck != ExpectedDeck) bValid = false;

        if (bCombatV2)
        {
            FString PrimaryRole, SecondaryRole = TEXT("None");
            bValid &= Object->TryGetStringField(TEXT("primary_role"), PrimaryRole);
            Object->TryGetStringField(TEXT("secondary_role"), SecondaryRole);
            bValid &= NSCatalog::ParseEnum(PrimaryRole, Definition.PrimaryRole);
            bValid &= NSCatalog::ParseEnum(SecondaryRole, Definition.SecondaryRole);

            const TSharedPtr<FJsonObject>* Stats = nullptr;
            if (Object->TryGetObjectField(TEXT("stats"), Stats) && Stats && Stats->IsValid())
            {
                auto RequiredStat = [&bValid, &Number, Stats](const TCHAR* Key, float& Out)
                {
                    if ((*Stats)->TryGetNumberField(Key, Number)) Out = Number;
                    else bValid = false;
                };
                RequiredStat(TEXT("health"), Definition.WarriorStatsV2.MaxHealth);
                RequiredStat(TEXT("attack"), Definition.WarriorStatsV2.Attack);
                RequiredStat(TEXT("defense"), Definition.WarriorStatsV2.Defense);
                RequiredStat(TEXT("attack_speed"), Definition.WarriorStatsV2.AttackSpeed);
                RequiredStat(TEXT("move_speed"), Definition.WarriorStatsV2.MoveSpeed);
                RequiredStat(TEXT("range"), Definition.WarriorStatsV2.AttackRange);
                RequiredStat(TEXT("crit_chance"), Definition.WarriorStatsV2.CriticalChance);
                RequiredStat(TEXT("crit_damage"), Definition.WarriorStatsV2.CriticalDamage);
                RequiredStat(TEXT("life_steal"), Definition.WarriorStatsV2.LifeSteal);
            }
            else bValid = false;

            const TSharedPtr<FJsonObject>* Action = nullptr;
            if (Object->TryGetObjectField(TEXT("action"), Action) && Action && Action->IsValid())
            {
                FString ActionId, ActionType, ActionTarget, TargetPriority;
                bValid &= (*Action)->TryGetStringField(TEXT("action_id"), ActionId);
                bValid &= (*Action)->TryGetStringField(TEXT("display_name"),
                    Definition.ActionV2.DisplayName);
                (*Action)->TryGetStringField(TEXT("description"), Definition.ActionV2.Description);
                bValid &= (*Action)->TryGetStringField(TEXT("type"), ActionType);
                bValid &= (*Action)->TryGetStringField(TEXT("target_type"), ActionTarget);
                bValid &= (*Action)->TryGetStringField(TEXT("target_priority"), TargetPriority);
                Definition.ActionV2.ActionId = FName(ActionId);
                bValid &= NSCatalog::ParseEnum(ActionType, Definition.ActionV2.ActionType);
                bValid &= NSCatalog::ParseEnum(ActionTarget, Definition.ActionV2.TargetType);
                bValid &= NSCatalog::ParseEnum(TargetPriority,
                    Definition.ActionV2.TargetPriority);
                if ((*Action)->TryGetNumberField(TEXT("base_value"), Number))
                    Definition.ActionV2.BaseValue = Number;
                if ((*Action)->TryGetNumberField(TEXT("range"), Number))
                    Definition.ActionV2.Range = Number;
                else Definition.ActionV2.Range = Definition.WarriorStatsV2.AttackRange;
                if ((*Action)->TryGetNumberField(TEXT("action_rate_scale"), Number))
                    Definition.ActionV2.ActionRateScale = Number;
                (*Action)->TryGetBoolField(TEXT("can_critical"), Definition.ActionV2.bCanCritical);
                (*Action)->TryGetBoolField(TEXT("can_life_steal"),
                    Definition.ActionV2.bCanLifeSteal);
                FString Id;
                if ((*Action)->TryGetStringField(TEXT("vfx_id"), Id))
                    Definition.ActionV2.VfxId = FName(Id);
                if ((*Action)->TryGetStringField(TEXT("sfx_id"), Id))
                    Definition.ActionV2.SfxId = FName(Id);
                const TArray<TSharedPtr<FJsonValue>>* StatusIds = nullptr;
                if ((*Action)->TryGetArrayField(TEXT("status_effects"), StatusIds) && StatusIds)
                    for (const TSharedPtr<FJsonValue>& StatusId : *StatusIds)
                        Definition.ActionV2.StatusEffectIds.Add(FName(StatusId->AsString()));
                const TArray<TSharedPtr<FJsonValue>>* SelfStatusIds = nullptr;
                if ((*Action)->TryGetArrayField(TEXT("self_status_effects"), SelfStatusIds) &&
                    SelfStatusIds)
                    for (const TSharedPtr<FJsonValue>& StatusId : *SelfStatusIds)
                        Definition.ActionV2.SelfStatusEffectIds.Add(FName(StatusId->AsString()));
                const TSharedPtr<FJsonObject>* Displacement = nullptr;
                if ((*Action)->TryGetObjectField(TEXT("displacement"), Displacement) &&
                    Displacement && Displacement->IsValid())
                {
                    FString DisplacementType = TEXT("None");
                    (*Displacement)->TryGetStringField(TEXT("type"), DisplacementType);
                    bValid &= NSCatalog::ParseEnum(DisplacementType,
                        Definition.ActionV2.Displacement.Type);
                    if ((*Displacement)->TryGetNumberField(TEXT("distance"), Number))
                        Definition.ActionV2.Displacement.Distance = Number;
                }
            }
            else bValid = false;

            const bool bRequiresIndividualSpecial =
                ExpectedDeck == ENSDeckTheme::LandsOfPharaoh ||
                ExpectedDeck == ENSDeckTheme::SteamAge ||
                ExpectedDeck == ENSDeckTheme::PowerfulFamily ||
                ExpectedDeck == ENSDeckTheme::RoundTable;
            const TSharedPtr<FJsonObject>* Mana = nullptr;
            if (Object->TryGetObjectField(TEXT("mana"), Mana) && Mana && Mana->IsValid())
            {
                double InitialMana = -1.0;
                bValid &= (*Mana)->TryGetNumberField(TEXT("initial_mana"), InitialMana) &&
                    FMath::IsNearlyZero(InitialMana);
                auto RequiredManaValue = [&bValid, &Number, Mana](const TCHAR* Key,
                    float& Out)
                {
                    if ((*Mana)->TryGetNumberField(Key, Number)) Out = Number;
                    else bValid = false;
                };
                RequiredManaValue(TEXT("max_mana"), Definition.ManaV2.MaxMana);
                RequiredManaValue(TEXT("mana_on_attack"), Definition.ManaV2.ManaOnAttack);
                RequiredManaValue(TEXT("mana_on_hit_taken"), Definition.ManaV2.ManaOnHitTaken);
                RequiredManaValue(TEXT("passive_mana_regen"), Definition.ManaV2.PassiveManaRegen);
                RequiredManaValue(TEXT("passive_regen_step_seconds"),
                    Definition.ManaV2.PassiveRegenStepSeconds);
                RequiredManaValue(TEXT("special_cost"), Definition.ManaV2.SpecialCost);
            }
            else if (bRequiresIndividualSpecial)
            {
                bValid = false;
            }

            const TSharedPtr<FJsonObject>* Special = nullptr;
            if (Object->TryGetObjectField(TEXT("special"), Special) && Special &&
                Special->IsValid())
            {
                FString SpecialId, SpecialType, TargetPolicy, PowerScaling;
                bValid &= (*Special)->TryGetStringField(TEXT("special_id"), SpecialId);
                bValid &= (*Special)->TryGetStringField(TEXT("name"),
                    Definition.SpecialV2.DisplayName);
                bValid &= (*Special)->TryGetStringField(TEXT("description"),
                    Definition.SpecialV2.Description);
                bValid &= (*Special)->TryGetStringField(TEXT("type"), SpecialType);
                bValid &= (*Special)->TryGetStringField(TEXT("target_policy"), TargetPolicy);
                Definition.SpecialV2.SpecialId = FName(SpecialId);
                bValid &= NSCatalog::ParseEnum(SpecialType, Definition.SpecialV2.Type);
                bValid &= NSCatalog::ParseEnum(TargetPolicy,
                    Definition.SpecialV2.TargetPolicy);
                if ((*Special)->TryGetStringField(TEXT("pressure_scaling"),
                    PowerScaling))
                {
                    bValid &= NSCatalog::ParseEnum(PowerScaling,
                        Definition.SpecialV2.PowerScalingCategory);
                }
                switch (Definition.SpecialV2.TargetPolicy)
                {
                case ENSGameplayV2SpecialTargetPolicy::NearestAlly:
                    Definition.SpecialV2.Target = ENSGameplayV2SpecialTarget::Ally;
                    break;
                case ENSGameplayV2SpecialTargetPolicy::Self:
                    Definition.SpecialV2.Target = ENSGameplayV2SpecialTarget::Self;
                    break;
                default:
                    Definition.SpecialV2.Target = ENSGameplayV2SpecialTarget::Enemy;
                    break;
                }
                if ((*Special)->TryGetNumberField(TEXT("base"), Number))
                    Definition.SpecialV2.BaseValue = Number;
                else bValid = false;
                if ((*Special)->TryGetNumberField(TEXT("range"), Number))
                    Definition.SpecialV2.Range = Number;
                else bValid = false;
                if (!(*Special)->TryGetBoolField(TEXT("can_critical"),
                    Definition.SpecialV2.bCanCritical))
                    bValid = false;

                const TSharedPtr<FJsonObject>* SpecialParameters = nullptr;
                if ((*Special)->TryGetObjectField(TEXT("parameters"), SpecialParameters) &&
                    SpecialParameters && SpecialParameters->IsValid())
                {
                    for (const TPair<FString, TSharedPtr<FJsonValue>>& Parameter :
                        (*SpecialParameters)->Values)
                    {
                        if (!Parameter.Value.IsValid() || Parameter.Key.IsEmpty())
                        {
                            bValid = false;
                            continue;
                        }
                        Definition.SpecialV2.Parameters.Add(FName(Parameter.Key),
                            Parameter.Value->AsNumber());
                    }
                }
                else bValid = false;

                const TArray<TSharedPtr<FJsonValue>>* SpecialStatuses = nullptr;
                if ((*Special)->TryGetArrayField(TEXT("statuses"), SpecialStatuses) &&
                    SpecialStatuses)
                {
                    for (const TSharedPtr<FJsonValue>& StatusValue : *SpecialStatuses)
                    {
                        const FString StatusId = StatusValue.IsValid()
                            ? StatusValue->AsString() : FString();
                        if (StatusId.IsEmpty()) bValid = false;
                        else Definition.SpecialV2.StatusEffectIds.Add(FName(StatusId));
                    }
                }
                else bValid = false;
                Definition.bHasGameplayV2Special = true;
            }
            else if (bRequiresIndividualSpecial)
            {
                bValid = false;
            }
        }
        const TSharedPtr<FJsonObject>* Parameters = nullptr;
        if (Object->TryGetObjectField(TEXT("ability_parameters"), Parameters) && Parameters && Parameters->IsValid())
        {
            for (const TPair<FString, TSharedPtr<FJsonValue>>& Parameter : (*Parameters)->Values)
            {
                Definition.AbilityParameters.Add(FName(Parameter.Key), Parameter.Value->AsNumber());
            }
        }
        const TArray<TSharedPtr<FJsonValue>>* Specializations = nullptr;
        if (Object->TryGetArrayField(TEXT("specializations"), Specializations) && Specializations)
        {
            auto ParseModifiers = [](const TSharedPtr<FJsonObject>& Source,
                FNSBuffModifiers& Out)
            {
                if (!Source.IsValid()) return;
                double Value = 0.0;
                if (Source->TryGetNumberField(TEXT("attack_multiplier"), Value)) Out.AttackMultiplier = Value;
                if (Source->TryGetNumberField(TEXT("defense_bonus"), Value)) Out.DefenseBonus = Value;
                if (Source->TryGetNumberField(TEXT("health_multiplier"), Value)) Out.MaxHealthMultiplier = Value;
                if (Source->TryGetNumberField(TEXT("move_multiplier"), Value)) Out.MoveSpeedMultiplier = Value;
                if (Source->TryGetNumberField(TEXT("attack_speed_multiplier"), Value)) Out.AttackSpeedMultiplier = Value;
                if (Source->TryGetNumberField(TEXT("range_bonus"), Value)) Out.RangeBonus = Value;
                if (Source->TryGetNumberField(TEXT("critical_chance_bonus"), Value)) Out.CriticalChanceBonus = Value;
                if (Source->TryGetNumberField(TEXT("critical_damage_multiplier"), Value)) Out.CriticalDamageMultiplier = Value;
                if (Source->TryGetNumberField(TEXT("shield_ratio"), Value)) Out.ShieldBonus = Value;
            };
            for (const TSharedPtr<FJsonValue>& SpecializationValue : *Specializations)
            {
                const TSharedPtr<FJsonObject> SpecializationObject = SpecializationValue->AsObject();
                if (!SpecializationObject.IsValid()) { bValid = false; continue; }
                FNSSpecializationDefinition Specialization;
                FString Id, Visual;
                bValid &= SpecializationObject->TryGetStringField(TEXT("specialization_id"), Id);
                bValid &= SpecializationObject->TryGetStringField(TEXT("display_name"), Specialization.DisplayName);
                bValid &= SpecializationObject->TryGetStringField(TEXT("short_name"), Specialization.ShortName);
                bValid &= SpecializationObject->TryGetStringField(TEXT("description"), Specialization.Description);
                bValid &= SpecializationObject->TryGetStringField(TEXT("capstone_description"), Specialization.CapstoneDescription);
                SpecializationObject->TryGetStringField(TEXT("visual_id"), Visual);
                Specialization.SpecializationId = FName(Id);
                Specialization.VisualId = FName(Visual);
                const TSharedPtr<FJsonObject>* ModifierObject = nullptr;
                if (SpecializationObject->TryGetObjectField(TEXT("modifiers"), ModifierObject) && ModifierObject)
                    ParseModifiers(*ModifierObject, Specialization.Modifiers);
                const TSharedPtr<FJsonObject>* CapstoneObject = nullptr;
                if (SpecializationObject->TryGetObjectField(TEXT("capstone_modifiers"), CapstoneObject) && CapstoneObject)
                    ParseModifiers(*CapstoneObject, Specialization.CapstoneModifiers);
                const TSharedPtr<FJsonObject>* SpecializationParameters = nullptr;
                if (SpecializationObject->TryGetObjectField(TEXT("ability_parameters"), SpecializationParameters) && SpecializationParameters)
                    for (const TPair<FString, TSharedPtr<FJsonValue>>& Parameter : (*SpecializationParameters)->Values)
                        Specialization.AbilityParameters.Add(FName(Parameter.Key), Parameter.Value->AsNumber());
                if (Specialization.SpecializationId.IsNone()) bValid = false;
                Definition.Specializations.Add(MoveTemp(Specialization));
            }
        }
        const TArray<TSharedPtr<FJsonValue>>* SynergyTags = nullptr;
        if (Object->TryGetArrayField(TEXT("synergy_tags"), SynergyTags) && SynergyTags)
            for (const TSharedPtr<FJsonValue>& Tag : *SynergyTags)
                Definition.SynergyTags.Add(FName(Tag->AsString()));
        if (Definition.CardId.IsNone() || CardsById.Contains(Definition.CardId))
        {
            ValidationErrors.Add(FString::Printf(TEXT("Duplicate or empty CardId: %s"), *CardId));
            bValid = false;
        }
        else
        {
            CardsById.Add(Definition.CardId, MoveTemp(Definition));
        }
    }
    if (!bValid) ValidationErrors.Add(RelativePath + TEXT(": invalid card fields"));
    return bValid;
}

bool UNSCardCatalogSubsystem::LoadDeckFile(const FString& RelativePath,
    const ENSDeckTheme ExpectedDeck)
{
    TSharedPtr<FJsonObject> Root;
    if (!LoadJsonObject(RelativePath, Root)) return false;
    FNSDeckDefinition Deck;
    FString Theme, BaseVisualId;
    bool bValid = Root->TryGetStringField(TEXT("theme"), Theme) &&
        Root->TryGetStringField(TEXT("display_name"), Deck.DisplayName) &&
        Root->TryGetStringField(TEXT("base_name"), Deck.BaseName) &&
        Root->TryGetStringField(TEXT("base_visual_id"), BaseVisualId) &&
        NSCatalog::ParseEnum(Theme, Deck.Theme) && Deck.Theme == ExpectedDeck;
    Deck.BaseVisualId = FName(BaseVisualId);
    const TArray<TSharedPtr<FJsonValue>>* Entries = nullptr;
    bValid &= Root->TryGetArrayField(TEXT("cards"), Entries) && Entries;
    if (Entries)
    {
        for (const TSharedPtr<FJsonValue>& Value : *Entries)
        {
            const TSharedPtr<FJsonObject> Object = Value->AsObject();
            FString CardId;
            double Copies = 0.0;
            if (!Object.IsValid() || !Object->TryGetStringField(TEXT("card_id"), CardId))
            {
                bValid = false;
                continue;
            }
            FNSDeckCardEntry& Entry = Deck.Cards.Emplace_GetRef();
            Entry.CardId = FName(CardId);
            Entry.Copies = Object->TryGetNumberField(TEXT("copies"), Copies)
                ? FMath::RoundToInt(Copies) : 0;
        }
    }
    if (DecksByTheme.Contains(ExpectedDeck)) bValid = false;
    if (bValid) DecksByTheme.Add(ExpectedDeck, MoveTemp(Deck));
    else ValidationErrors.Add(RelativePath + TEXT(": invalid deck definition"));
    return bValid;
}

bool UNSCardCatalogSubsystem::LoadBalanceFile(const FString& RelativePath)
{
    TSharedPtr<FJsonObject> Root;
    if (!LoadJsonObject(RelativePath, Root)) return false;
    double Number = 0.0;
    bool bValid = true;
    if (Root->TryGetNumberField(TEXT("initial_gold"), Number)) Balance.InitialGold = FMath::RoundToInt(Number); else bValid = false;
    if (Root->TryGetNumberField(TEXT("initial_base_health"), Number)) Balance.InitialBaseHealth = FMath::RoundToInt(Number); else bValid = false;
    if (Root->TryGetNumberField(TEXT("base_damage_flat"), Number)) Balance.BaseDamageFlat = FMath::RoundToInt(Number); else bValid = false;
    if (Root->TryGetNumberField(TEXT("base_damage_per_survivor"), Number)) Balance.BaseDamagePerSurvivor = FMath::RoundToInt(Number); else bValid = false;
    if (Root->TryGetNumberField(TEXT("combat_result_health_tolerance"), Number)) Balance.CombatResultHealthTolerance = Number; else bValid = false;
    if (Root->TryGetNumberField(TEXT("victory_income"), Number)) Balance.VictoryIncome = FMath::RoundToInt(Number); else bValid = false;
    if (Root->TryGetNumberField(TEXT("defeat_income"), Number)) Balance.DefeatIncome = FMath::RoundToInt(Number); else bValid = false;
    if (Root->TryGetNumberField(TEXT("loss_protection_threshold"), Number)) Balance.LossProtectionThreshold = FMath::RoundToInt(Number); else bValid = false;
    if (Root->TryGetNumberField(TEXT("preparation_duration"), Number)) Balance.PreparationDuration = Number; else bValid = false;
    if (Root->TryGetNumberField(TEXT("combat_duration"), Number)) Balance.CombatDuration = Number; else bValid = false;
    if (Root->TryGetNumberField(TEXT("resolution_duration"), Number)) Balance.ResolutionDuration = Number; else bValid = false;
    if (Root->TryGetNumberField(TEXT("match_ended_duration"), Number)) Balance.MatchEndedDuration = Number; else bValid = false;
    if (Root->TryGetNumberField(TEXT("soldier_base_health"), Number)) Balance.SoldierBaseHealth = Number; else bValid = false;
    if (Root->TryGetNumberField(TEXT("soldier_base_damage"), Number)) Balance.SoldierBaseDamage = Number; else bValid = false;
    if (Root->TryGetNumberField(TEXT("soldier_move_speed"), Number)) Balance.SoldierMoveSpeed = Number; else bValid = false;
    if (Root->TryGetNumberField(TEXT("soldier_attack_interval"), Number)) Balance.SoldierAttackInterval = Number; else bValid = false;
    if (Root->TryGetNumberField(TEXT("enemy_base_health"), Number)) Balance.EnemyBaseHealth = Number; else bValid = false;
    if (Root->TryGetNumberField(TEXT("enemy_base_damage"), Number)) Balance.EnemyBaseDamage = Number; else bValid = false;
    if (Root->TryGetNumberField(TEXT("enemy_move_speed"), Number)) Balance.EnemyMoveSpeed = Number; else bValid = false;
    if (Root->TryGetNumberField(TEXT("enemy_attack_interval"), Number)) Balance.EnemyAttackInterval = Number; else bValid = false;
    if (Root->TryGetNumberField(TEXT("max_active_warriors"), Number)) Balance.MaxActiveWarriors = FMath::RoundToInt(Number); else bValid = false;
    if (Root->TryGetNumberField(TEXT("sell_refund_ratio"), Number)) Balance.SellRefundRatio = Number; else bValid = false;
    if (Root->TryGetNumberField(TEXT("scouting_cost"), Number)) Balance.ScoutingCost = FMath::RoundToInt(Number); else bValid = false;
    if (Root->TryGetNumberField(TEXT("rarity_weight_common"), Number)) Balance.CommonRarityWeight = Number; else bValid = false;
    if (Root->TryGetNumberField(TEXT("rarity_weight_uncommon"), Number)) Balance.UncommonRarityWeight = Number; else bValid = false;
    if (Root->TryGetNumberField(TEXT("rarity_weight_rare"), Number)) Balance.RareRarityWeight = Number; else bValid = false;
    // Epic is a read-compatible legacy enum only; no active V2 weight is loaded.
    Balance.EpicRarityWeight = 0.0f;
    const TSharedPtr<FJsonObject>* CombatV2 = nullptr;
    if (Root->TryGetObjectField(TEXT("combat_v2"), CombatV2) && CombatV2 && CombatV2->IsValid())
    {
        auto RequiredInteger = [&bValid, &Number, CombatV2](const TCHAR* Key, int32& Out)
        {
            if ((*CombatV2)->TryGetNumberField(Key, Number)) Out = FMath::RoundToInt(Number);
            else bValid = false;
        };
        RequiredInteger(TEXT("common_min_cost"), Balance.CommonCostRangeV2.MinCost);
        RequiredInteger(TEXT("common_max_cost"), Balance.CommonCostRangeV2.MaxCost);
        RequiredInteger(TEXT("uncommon_min_cost"), Balance.UncommonCostRangeV2.MinCost);
        RequiredInteger(TEXT("uncommon_max_cost"), Balance.UncommonCostRangeV2.MaxCost);
        RequiredInteger(TEXT("rare_min_cost"), Balance.RareCostRangeV2.MinCost);
        RequiredInteger(TEXT("rare_max_cost"), Balance.RareCostRangeV2.MaxCost);
        if ((*CombatV2)->TryGetNumberField(TEXT("max_defense_reduction"), Number))
            Balance.MaxDefenseReduction = Number; else bValid = false;
        if ((*CombatV2)->TryGetNumberField(TEXT("secondary_role_composition_weight"), Number))
            Balance.SecondaryRoleCompositionWeight = Number; else bValid = false;
        if ((*CombatV2)->TryGetNumberField(TEXT("max_pure_supports_for_bots"), Number))
            Balance.MaxPureSupportsForBots = FMath::RoundToInt(Number); else bValid = false;
    }
    else bValid = false;
    if (Root->TryGetNumberField(TEXT("warrior_draw_weight"), Number)) Balance.WarriorDrawWeight = Number; else bValid = false;
    if (Root->TryGetNumberField(TEXT("synergy_proximity_range"), Number)) Balance.SynergyProximityRange = Number; else bValid = false;
    if (Root->TryGetNumberField(TEXT("pharaoh_archer_protection"), Number)) Balance.PharaohArcherProtection = Number; else bValid = false;
    if (Root->TryGetNumberField(TEXT("pharaoh_priest_heal_bonus"), Number)) Balance.PharaohPriestHealBonus = Number; else bValid = false;
    if (Root->TryGetNumberField(TEXT("pharaoh_bastet_crit_bonus"), Number)) Balance.PharaohBastetCritBonus = Number; else bValid = false;
    if (Root->TryGetNumberField(TEXT("pharaoh_chariot_impact_bonus"), Number)) Balance.PharaohChariotImpactBonus = Number; else bValid = false;
    if (Root->TryGetNumberField(TEXT("steam_rifle_attack_speed_bonus"), Number)) Balance.SteamRifleAttackSpeedBonus = Number; else bValid = false;
    if (Root->TryGetNumberField(TEXT("steam_welder_high_health_damage_bonus"), Number)) Balance.SteamWelderHighHealthDamageBonus = Number; else bValid = false;
    if (Root->TryGetNumberField(TEXT("steam_worker_colossus_bonus"), Number)) Balance.SteamWorkerColossusBonus = Number; else bValid = false;
    if (Root->TryGetNumberField(TEXT("recruitment_focus_weight_multiplier"), Number)) Balance.RecruitmentFocusWeightMultiplier = Number; else bValid = false;
    if (Root->TryGetNumberField(TEXT("recruitment_focus_free_changes_per_round"), Number)) Balance.RecruitmentFocusFreeChangesPerRound = FMath::RoundToInt(Number); else bValid = false;
    if (Root->TryGetNumberField(TEXT("recruitment_focus_extra_change_cost"), Number)) Balance.RecruitmentFocusExtraChangeCost = FMath::RoundToInt(Number); else bValid = false;
    if (Root->TryGetNumberField(TEXT("duplicate_protection_threshold"), Number)) Balance.DuplicateProtectionThreshold = FMath::RoundToInt(Number); else bValid = false;
    const TSharedPtr<FJsonObject>* BotHeuristicWeights = nullptr;
    if (Root->TryGetObjectField(TEXT("bot_heuristic_weights"),
        BotHeuristicWeights) && BotHeuristicWeights &&
        BotHeuristicWeights->IsValid())
    {
        for (const TPair<FString, TSharedPtr<FJsonValue>>& Entry :
            (*BotHeuristicWeights)->Values)
        {
            if (!Entry.Value.IsValid() || Entry.Value->Type != EJson::Number)
            {
                bValid = false;
                continue;
            }
            const float Value = static_cast<float>(Entry.Value->AsNumber());
            if (!FMath::IsFinite(Value))
            {
                bValid = false;
                continue;
            }
            Balance.BotHeuristicWeights.Add(FName(*Entry.Key), Value);
        }
    }
    else bValid = false;
    if (Root->TryGetNumberField(TEXT("war_council_duration"), Number)) Balance.WarCouncilDuration = Number; else bValid = false;
    if (Root->TryGetNumberField(TEXT("fracture_warning_round"), Number)) Balance.FractureWarningRound = FMath::RoundToInt(Number); else bValid = false;
    if (Root->TryGetNumberField(TEXT("fracture_activation_round"), Number)) Balance.FractureActivationRound = FMath::RoundToInt(Number); else bValid = false;
    const TArray<TSharedPtr<FJsonValue>>* Values = nullptr;
    if (Root->TryGetArrayField(TEXT("card_level_multipliers"), Values) && Values)
        for (const TSharedPtr<FJsonValue>& Value : *Values) Balance.CardLevelMultipliers.Add(Value->AsNumber());
    else bValid = false;
    if (Root->TryGetArrayField(TEXT("war_council_rounds"), Values) && Values)
        for (const TSharedPtr<FJsonValue>& Value : *Values)
            Balance.WarCouncilRounds.Add(FMath::RoundToInt(Value->AsNumber()));
    else bValid = false;
    const TArray<TSharedPtr<FJsonValue>>* RarityLevels = nullptr;
    if (Root->TryGetArrayField(TEXT("rarity_by_base_level"), RarityLevels) && RarityLevels)
    {
        for (const TSharedPtr<FJsonValue>& Value : *RarityLevels)
        {
            const TSharedPtr<FJsonObject> Object = Value->AsObject();
            if (!Object.IsValid()) { bValid = false; continue; }
            FNSRarityDistributionV2& Entry = Balance.RarityByBaseLevelV2.Emplace_GetRef();
            if (Object->TryGetNumberField(TEXT("level"), Number))
                Entry.Level = FMath::RoundToInt(Number); else bValid = false;
            if (Object->TryGetNumberField(TEXT("common"), Number)) Entry.Common = Number; else bValid = false;
            if (Object->TryGetNumberField(TEXT("uncommon"), Number)) Entry.Uncommon = Number; else bValid = false;
            if (Object->TryGetNumberField(TEXT("rare"), Number)) Entry.Rare = Number; else bValid = false;
        }
    }
    else bValid = false;
    const TArray<TSharedPtr<FJsonValue>>* Levels = nullptr;
    if (Root->TryGetArrayField(TEXT("base_levels"), Levels) && Levels)
    {
        for (const TSharedPtr<FJsonValue>& Value : *Levels)
        {
            const TSharedPtr<FJsonObject> Object = Value->AsObject();
            if (!Object.IsValid()) { bValid = false; continue; }
            FNSBaseLevelDefinition& Level = Balance.BaseLevels.Emplace_GetRef();
            if (Object->TryGetNumberField(TEXT("level"), Number)) Level.Level = FMath::RoundToInt(Number); else bValid = false;
            if (Object->TryGetNumberField(TEXT("upgrade_cost"), Number)) Level.UpgradeCost = FMath::RoundToInt(Number); else bValid = false;
            if (Object->TryGetNumberField(TEXT("soldier_count"), Number)) Level.SoldierCount = FMath::RoundToInt(Number); else bValid = false;
            if (Object->TryGetNumberField(TEXT("soldier_stat_multiplier"), Number)) Level.SoldierStatMultiplier = Number; else bValid = false;
            if (Object->TryGetNumberField(TEXT("common_rarity_weight"), Number)) Level.CommonRarityWeight = Number; else bValid = false;
            if (Object->TryGetNumberField(TEXT("uncommon_rarity_weight"), Number)) Level.UncommonRarityWeight = Number; else bValid = false;
            if (Object->TryGetNumberField(TEXT("rare_rarity_weight"), Number)) Level.RareRarityWeight = Number; else bValid = false;
            Level.EpicRarityWeight = 0.0f;
        }
    }
    else bValid = false;
    if (!bValid) ValidationErrors.Add(RelativePath + TEXT(": invalid balance fields"));
    return bValid;
}

bool UNSCardCatalogSubsystem::ValidateCatalog()
{
    bool bValid = DecksByTheme.Num() == NSCatalog::GetSupportedThemes().Num() &&
        Balance.CardLevelMultipliers.Num() == 4 && Balance.BaseLevels.Num() == 5 &&
        Balance.InitialGold >= 0 && Balance.InitialBaseHealth == 100 &&
        Balance.BaseDamageFlat > 0 && Balance.BaseDamagePerSurvivor > 0 &&
        Balance.CombatResultHealthTolerance >= 0.0f &&
        Balance.CombatResultHealthTolerance <= 0.1f &&
        Balance.VictoryIncome > Balance.DefeatIncome &&
        Balance.DefeatIncome >= 0 && Balance.LossProtectionThreshold == 3 &&
        Balance.WarCouncilRounds.Num() == 2 && Balance.WarCouncilRounds[0] == 4 &&
        Balance.WarCouncilRounds[1] == 20 &&
        Balance.FractureWarningRound == 10 && Balance.FractureActivationRound == 11;
    for (const ENSDeckTheme Theme : NSCatalog::GetSupportedThemes())
    {
        bValid &= DecksByTheme.Contains(Theme);
    }
    for (const TPair<ENSDeckTheme, FNSDeckDefinition>& DeckPair : DecksByTheme)
    {
        int32 Warriors = 0, Supports = 0;
        int32 ActiveWarriors = 0, ActiveSupports = 0;
        TSet<FName> SeenIds;
        for (const FNSDeckCardEntry& Entry : DeckPair.Value.Cards)
        {
            const FNSCardDefinition* Card = CardsById.Find(Entry.CardId);
            if (!Card || Card->Deck != DeckPair.Key || SeenIds.Contains(Entry.CardId))
            {
                bValid = false;
            }
            SeenIds.Add(Entry.CardId);
            if (Card)
            {
                if (Card->Type == ENSCardType::Warrior)
                {
                    ++Warriors;
                    if (Card->Availability == ENSCardAvailability::Active) ++ActiveWarriors;
                }
                else if (Card->Type == ENSCardType::Support)
                {
                    ++Supports;
                    if (Card->Availability == ENSCardAvailability::Active) ++ActiveSupports;
                }
            }
        }
        // O manifesto é a única fonte do pool V2. A Fase 6D-4 promoveu as
        // quatro facções para exatamente dez Guerreiros oficiais cada.
        constexpr int32 ExpectedWarriors = 10;
        bValid &= !DeckPair.Value.DisplayName.IsEmpty() && !DeckPair.Value.BaseName.IsEmpty() &&
            !DeckPair.Value.BaseVisualId.IsNone() && SeenIds.Num() == DeckPair.Value.Cards.Num() &&
            Warriors == ExpectedWarriors && Supports == 0 &&
            ActiveWarriors == ExpectedWarriors && ActiveSupports == 0;

        // Nenhuma carta marcada como ativa pode ficar fora do manifesto. Isso
        // evita que uma unidade em preparacao/futura escape para o pool por
        // acidente quando um sistema pedir as cartas da faccao.
        for (const TPair<FName, FNSCardDefinition>& Pair : CardsById)
        {
            const FNSCardDefinition& Card = Pair.Value;
            if (Card.Deck == DeckPair.Key && Card.Availability == ENSCardAvailability::Active)
                bValid &= SeenIds.Contains(Card.CardId);
        }
    }
    for (const TPair<FName, FNSCardDefinition>& Pair : CardsById)
    {
        const FNSCardDefinition& Card = Pair.Value;
        bValid &= !Card.VisualId.IsNone() && !Card.DisplayName.IsEmpty() &&
            !Card.HudLabel.IsEmpty() && !Card.Description.IsEmpty() && !Card.FactionId.IsNone() &&
            Card.DrawWeight > 0.0f &&
            Card.GoldCost >= 0 && Card.MaxLevel >= 1 &&
            (Card.CombatDesignVersion == ENSCombatDesignVersion::ModularV2 ||
                Card.Ability != ENSCardAbility::None);
        if (Card.Type == ENSCardType::Warrior)
        {
            if (Card.CombatDesignVersion == ENSCombatDesignVersion::ModularV2)
            {
                bValid &= NSIsOfficialV2Rarity(Card.Rarity) && Card.WarriorStatsV2.IsValid() &&
                    Card.PrimaryRole != ENSWarriorRole::None &&
                    Card.PrimaryRole != Card.SecondaryRole && Card.ActionV2.IsValid();
                if (Card.Deck == ENSDeckTheme::PowerfulFamily)
                {
                    const bool bSpecialRegistered =
                        NSPowerfulFamilySpecialStrategies::IsRegistered(
                            Card.SpecialV2.SpecialId);
                    bValid &= Card.ManaV2.IsValid() && Card.SpecialV2.IsValid() &&
                        Card.bHasGameplayV2Special && bSpecialRegistered;
                    if (!bSpecialRegistered)
                    {
                        UE_LOG(LogTemp, Error,
                            TEXT("CARD_CATALOG_UNREGISTERED_FAMILY_SPECIAL: Card=%s Special=%s"),
                            *Card.CardId.ToString(),
                            *Card.SpecialV2.SpecialId.ToString());
                    }
                }
                else if (Card.Deck == ENSDeckTheme::LandsOfPharaoh)
                {
                    const bool bSpecialRegistered =
                        NSPharaohSpecialStrategies::IsRegistered(
                            Card.SpecialV2.SpecialId);
                    bValid &= Card.ManaV2.IsValid() && Card.SpecialV2.IsValid() &&
                        Card.bHasGameplayV2Special && bSpecialRegistered;
                    if (!bSpecialRegistered)
                    {
                        UE_LOG(LogTemp, Error,
                            TEXT("CARD_CATALOG_UNREGISTERED_PHARAOH_SPECIAL: Card=%s Special=%s"),
                            *Card.CardId.ToString(),
                            *Card.SpecialV2.SpecialId.ToString());
                    }
                }
                else if (Card.Deck == ENSDeckTheme::SteamAge)
                {
                    const bool bSpecialRegistered =
                        NSSteamSpecialStrategies::IsRegistered(
                            Card.SpecialV2.SpecialId);
                    bValid &= Card.ManaV2.IsValid() && Card.SpecialV2.IsValid() &&
                        Card.bHasGameplayV2Special && bSpecialRegistered &&
                        Card.SpecialV2.PowerScalingCategory !=
                            ENSGameplayV2PowerScalingCategory::None;
                    if (!bSpecialRegistered)
                    {
                        UE_LOG(LogTemp, Error,
                            TEXT("CARD_CATALOG_UNREGISTERED_STEAM_SPECIAL: Card=%s Special=%s"),
                            *Card.CardId.ToString(),
                            *Card.SpecialV2.SpecialId.ToString());
                    }
                }
                else if (Card.Deck == ENSDeckTheme::RoundTable)
                {
                    const bool bSpecialRegistered =
                        NSRoundTableSpecialStrategies::IsRegistered(
                            Card.SpecialV2.SpecialId);
                    bValid &= Card.ManaV2.IsValid() && Card.SpecialV2.IsValid() &&
                        Card.bHasGameplayV2Special && bSpecialRegistered;
                    if (!bSpecialRegistered)
                    {
                        UE_LOG(LogTemp, Error,
                            TEXT("CARD_CATALOG_UNREGISTERED_ROUND_TABLE_SPECIAL: Card=%s Special=%s"),
                            *Card.CardId.ToString(),
                            *Card.SpecialV2.SpecialId.ToString());
                    }
                }
                const FNSRarityCostRangeV2* CostRange = Card.Rarity == ENSCardRarity::Common
                    ? &Balance.CommonCostRangeV2 : Card.Rarity == ENSCardRarity::Uncommon
                    ? &Balance.UncommonCostRangeV2 : &Balance.RareCostRangeV2;
                bValid &= CostRange->Contains(Card.GoldCost) && Card.MaxLevel == 4;
            }
            else
            {
                bValid &= Card.BaseHealth > 0.0f && Card.BaseDamage > 0.0f && Card.MoveSpeed > 0.0f &&
                    Card.AttackInterval > 0.0f && Card.AttackRange > 0.0f &&
                    Card.CombatRole != ENSCombatRole::None && Card.MaxLevel == 4;
                bValid &= Card.Specializations.Num() == 2 &&
                    Card.Specializations[0].SpecializationId !=
                        Card.Specializations[1].SpecializationId &&
                    !Card.Specializations[0].SpecializationId.IsNone() &&
                    !Card.Specializations[1].SpecializationId.IsNone();
            }
        }
        else if (Card.Type == ENSCardType::Support)
            bValid &= Card.MaxLevel == 1 &&
                Card.Availability == ENSCardAvailability::FutureContent;

        auto HasPositive = [&Card](const TCHAR* Key)
        {
            const float* Value = Card.AbilityParameters.Find(FName(Key));
            return Value && *Value > 0.0f;
        };
        switch (Card.Ability)
        {
        case ENSCardAbility::BastetCritical: bValid &= HasPositive(TEXT("critical_chance")) && HasPositive(TEXT("critical_multiplier")); break;
        case ENSCardAbility::MedjayBaseGuard: bValid &= HasPositive(TEXT("base_damage_reduction")) && HasPositive(TEXT("base_guard_columns")); break;
        case ENSCardAbility::RaAreaHeal: bValid &= HasPositive(TEXT("heal_amount")) && HasPositive(TEXT("heal_radius")); break;
        case ENSCardAbility::DesertChariotPush: bValid &= HasPositive(TEXT("push_distance")); break;
        case ENSCardAbility::NileFireArrow: bValid &= HasPositive(TEXT("fire_damage")) && HasPositive(TEXT("preferred_range")); break;
        case ENSCardAbility::DesertWind: bValid &= HasPositive(TEXT("move_multiplier")) && HasPositive(TEXT("attack_interval_multiplier")) && HasPositive(TEXT("duration")); break;
        case ENSCardAbility::EmbalmingShield: bValid &= HasPositive(TEXT("shield")); break;
        case ENSCardAbility::NileRiches: bValid &= HasPositive(TEXT("gold_gain")); break;
        case ENSCardAbility::PressureRifle: bValid &= HasPositive(TEXT("preferred_range")) && HasPositive(TEXT("armor_pierce")); break;
        case ENSCardAbility::ArmoredWelder: bValid &= HasPositive(TEXT("high_health_bonus")) && HasPositive(TEXT("high_health_threshold")); break;
        case ENSCardAbility::KeyGuard: bValid &= HasPositive(TEXT("damage_reduction")); break;
        case ENSCardAbility::PressureOverload: bValid &= HasPositive(TEXT("move_multiplier")) && HasPositive(TEXT("attack_interval_multiplier")) && HasPositive(TEXT("max_health_drain_per_second")) && HasPositive(TEXT("duration")); break;
        case ENSCardAbility::LubricatedGears: bValid &= HasPositive(TEXT("move_multiplier")) && HasPositive(TEXT("duration")); break;
        case ENSCardAbility::FactoryWhistle: bValid &= HasPositive(TEXT("next_unit_damage_multiplier")); break;
        // Távola Redonda: o catálogo valida exatamente o contrato consumido
        // pelas habilidades. Assim um asset/cartão novo não cai em defaults
        // silenciosos e preserva leitura e comportamento consistentes.
        case ENSCardAbility::RoundTableArthurCleave: bValid &= HasPositive(TEXT("cleave_ratio")) && HasPositive(TEXT("cleave_radius")) && HasPositive(TEXT("cleave_targets")) && HasPositive(TEXT("kill_damage_bonus")) && HasPositive(TEXT("kill_damage_cap")); break;
        case ENSCardAbility::RoundTableLancelotDuel: bValid &= HasPositive(TEXT("isolation_radius")) && HasPositive(TEXT("duel_damage_multiplier")) && HasPositive(TEXT("duel_crit_chance")) && HasPositive(TEXT("duel_crit_multiplier")); break;
        case ENSCardAbility::RoundTableMerlinWard: bValid &= HasPositive(TEXT("ward_radius")) && HasPositive(TEXT("ward_amount")) && HasPositive(TEXT("slow_multiplier")) && HasPositive(TEXT("attack_interval_multiplier")); break;
        case ENSCardAbility::RoundTableGawainSolar: bValid &= HasPositive(TEXT("solar_duration")) && HasPositive(TEXT("solar_damage_multiplier")) && HasPositive(TEXT("solar_move_multiplier")) && HasPositive(TEXT("solar_attack_speed_multiplier")); break;
        case ENSCardAbility::RoundTableGalahadGrail: bValid &= HasPositive(TEXT("grail_radius")) && HasPositive(TEXT("grail_heal_amount")) && HasPositive(TEXT("grail_shield_amount")); break;
        case ENSCardAbility::RoundTablePercivalPierce: bValid &= HasPositive(TEXT("max_health_damage_ratio")) && HasPositive(TEXT("pierce_damage_multiplier")); break;
        case ENSCardAbility::RoundTableAvalonWitch: bValid &= HasPositive(TEXT("splash_radius")) && HasPositive(TEXT("splash_damage_ratio")) && HasPositive(TEXT("slow_multiplier")) && HasPositive(TEXT("attack_interval_multiplier")); break;
        case ENSCardAbility::RoundTableBlackKnight: bValid &= HasPositive(TEXT("damage_reduction")); break;
        case ENSCardAbility::RoundTableRoyalArcher: bValid &= HasPositive(TEXT("precision_damage_multiplier")) && HasPositive(TEXT("critical_chance")) && HasPositive(TEXT("critical_multiplier")); break;
        case ENSCardAbility::RoundTableTableGuardian: bValid &= HasPositive(TEXT("guardian_radius")) && HasPositive(TEXT("guardian_shield_amount")); break;
        case ENSCardAbility::PowerfulFamilyDonCommand: bValid &= HasPositive(TEXT("aura_radius")) && HasPositive(TEXT("ally_damage_multiplier")) && HasPositive(TEXT("leader_shield")) && HasPositive(TEXT("mark_duration")) && HasPositive(TEXT("marked_target_damage_multiplier")); break;
        case ENSCardAbility::PowerfulFamilyCaporegimeCommand: bValid &= HasPositive(TEXT("aura_radius")) && HasPositive(TEXT("ally_damage_multiplier")) && HasPositive(TEXT("ally_defense_multiplier")) && HasPositive(TEXT("street_fight_damage_multiplier")); break;
        case ENSCardAbility::PowerfulFamilyConsigliereMark: bValid &= HasPositive(TEXT("scheme_radius")) && HasPositive(TEXT("mark_damage_multiplier")) && HasPositive(TEXT("enemy_attack_interval_multiplier")) && HasPositive(TEXT("mark_duration")); break;
        case ENSCardAbility::PowerfulFamilyGunslingerPrecision: bValid &= HasPositive(TEXT("precision_damage_multiplier")) && HasPositive(TEXT("critical_chance")) && HasPositive(TEXT("critical_multiplier")) && HasPositive(TEXT("execute_threshold")); break;
        case ENSCardAbility::PowerfulFamilyBodyguardIntercept: bValid &= HasPositive(TEXT("guard_radius")) && HasPositive(TEXT("intercept_ratio")) && HasPositive(TEXT("shield_amount")) && HasPositive(TEXT("damage_reduction")); break;
        case ENSCardAbility::PowerfulFamilyShotgunnerCone: bValid &= HasPositive(TEXT("cone_radius")) && HasPositive(TEXT("cone_damage_ratio")) && HasPositive(TEXT("close_range_multiplier")); break;
        case ENSCardAbility::PowerfulFamilyInfiltratorAmbush: bValid &= HasPositive(TEXT("opening_damage_multiplier")) && HasPositive(TEXT("backline_damage_multiplier")) && HasPositive(TEXT("execute_threshold")); break;
        case ENSCardAbility::PowerfulFamilyDemolitionistBlast: bValid &= HasPositive(TEXT("splash_radius")) && HasPositive(TEXT("splash_damage_ratio")); break;
        case ENSCardAbility::PowerfulFamilyUndergroundMedic: bValid &= HasPositive(TEXT("heal_amount")) && HasPositive(TEXT("heal_radius")) && HasPositive(TEXT("stim_attack_speed_multiplier")); break;
        case ENSCardAbility::PowerfulFamilySmugglerArsenal: bValid &= HasPositive(TEXT("range_multiplier")) && HasPositive(TEXT("adaptive_damage_multiplier")) && HasPositive(TEXT("close_damage_multiplier")); break;
        default: break;
        }
    }
    if (Balance.BaseLevels.Num() == 5)
    {
        float PreviousRareOrBetterWeight = -1.0f;
        float PreviousCommonWeight = TNumericLimits<float>::Max();
        for (int32 Index = 0; Index < Balance.BaseLevels.Num(); ++Index)
        {
            const FNSBaseLevelDefinition& Level = Balance.BaseLevels[Index];
            const float WeightSum = Level.CommonRarityWeight + Level.UncommonRarityWeight +
                Level.RareRarityWeight;
            const float RareOrBetterWeight = Level.RareRarityWeight;
            bValid &= Level.Level == Index + 1 && Level.UpgradeCost >= 0 &&
                Level.SoldierCount == 5 + Index && Level.SoldierStatMultiplier >= 1.0f &&
                Level.CommonRarityWeight > 0.0f && Level.UncommonRarityWeight > 0.0f &&
                Level.RareRarityWeight > 0.0f && FMath::IsNearlyZero(Level.EpicRarityWeight) &&
                FMath::IsNearlyEqual(WeightSum, 100.0f, 0.01f) &&
                RareOrBetterWeight > PreviousRareOrBetterWeight &&
                Level.CommonRarityWeight < PreviousCommonWeight;
            PreviousRareOrBetterWeight = RareOrBetterWeight;
            PreviousCommonWeight = Level.CommonRarityWeight;
        }
    }
    bValid &= Balance.CommonCostRangeV2.IsValid() && Balance.UncommonCostRangeV2.IsValid() &&
        Balance.RareCostRangeV2.IsValid() &&
        Balance.CommonCostRangeV2.MinCost == 3 && Balance.CommonCostRangeV2.MaxCost == 3 &&
        Balance.UncommonCostRangeV2.MinCost == 5 && Balance.UncommonCostRangeV2.MaxCost == 5 &&
        Balance.RareCostRangeV2.MinCost == 7 && Balance.RareCostRangeV2.MaxCost == 7 &&
        Balance.CommonCostRangeV2.MaxCost < Balance.UncommonCostRangeV2.MinCost &&
        Balance.UncommonCostRangeV2.MaxCost < Balance.RareCostRangeV2.MinCost &&
        Balance.RarityByBaseLevelV2.Num() == 5 &&
        Balance.MaxDefenseReduction > 0.0f && Balance.MaxDefenseReduction < 1.0f &&
        Balance.SecondaryRoleCompositionWeight >= 0.0f &&
        Balance.SecondaryRoleCompositionWeight <= 1.0f && Balance.MaxPureSupportsForBots >= 0;
    float PreviousV2Rare = -1.0f;
    for (int32 Index = 0; Index < Balance.RarityByBaseLevelV2.Num(); ++Index)
    {
        const FNSRarityDistributionV2& Entry = Balance.RarityByBaseLevelV2[Index];
        bValid &= Entry.Level == Index + 1 && Entry.Common >= 0.0f &&
            Entry.Uncommon >= 0.0f && Entry.Rare >= PreviousV2Rare &&
            FMath::IsNearlyEqual(Entry.Sum(), 100.0f, 0.01f);
        PreviousV2Rare = Entry.Rare;
    }
    bValid &= Balance.WarriorDrawWeight > 0.0f &&
        Balance.BotHeuristicWeights.Num() >= 20;
    if (!bValid) ValidationErrors.Add(TEXT("Cross-file catalog validation failed"));
    return bValid;
}

void UNSCardCatalogSubsystem::BuildSafeFallback()
{
    CardsById.Reset();
    DecksByTheme.Reset();
    FNSCardDefinition Placeholder;
    Placeholder.CardId = TEXT("invalid_data_placeholder");
    Placeholder.VisualId = TEXT("invalid_data_placeholder");
    Placeholder.DisplayName = TEXT("Dados invalidos");
    Placeholder.HudLabel = TEXT("ERRO DE DADOS");
    Placeholder.Description = TEXT("Corrija os JSONs em Content/Data.");
    CardsById.Add(Placeholder.CardId, Placeholder);
}
