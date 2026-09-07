#include "Strategy/NSCouncilCatalogSubsystem.h"

#include "Dom/JsonObject.h"
#include "MeuProjeto.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"

namespace NSCouncilCatalog
{
    const TArray<FName> RequiredCategories = {
        TEXT("economy"),
        TEXT("army"),
        TEXT("formation"),
        TEXT("recovery"),
        TEXT("card_manipulation")
    };

    // Este allowlist acompanha consumidores autoritativos do GameMode e das
    // camadas de combate. Assim um erro de digitacao no JSON nao produz uma
    // recompensa selecionavel que silenciosamente nao faz nada.
    const TSet<FName> SupportedEffectTypes = {
        TEXT("gold"), TEXT("next_card_discount_warrior"),
        TEXT("next_card_discount"), TEXT("stat_attack"),
        TEXT("stat_defense"), TEXT("initial_mana"),
        TEXT("stat_max_health"), TEXT("combat_shield"),
        TEXT("heal_player"), TEXT("next_defeat_reduction"),
        TEXT("bonus_base_soldier"), TEXT("conditional_heal_player"),
        TEXT("grant_warrior_card"), TEXT("arsenal_choices"),
        TEXT("free_offer_refresh"), TEXT("next_offer_rarity_bonus")
    };

    ENSStrategicEffectDuration ParseDuration(const FString& Text)
    {
        if (Text.Equals(TEXT("NextCombat"), ESearchCase::IgnoreCase)) return ENSStrategicEffectDuration::NextCombat;
        if (Text.Equals(TEXT("NextRound"), ESearchCase::IgnoreCase)) return ENSStrategicEffectDuration::NextRound;
        if (Text.Equals(TEXT("NumCombats"), ESearchCase::IgnoreCase)) return ENSStrategicEffectDuration::NumCombats;
        if (Text.Equals(TEXT("PermanentMatch"), ESearchCase::IgnoreCase)) return ENSStrategicEffectDuration::PermanentMatch;
        if (Text.Equals(TEXT("Conditional"), ESearchCase::IgnoreCase)) return ENSStrategicEffectDuration::Conditional;
        return ENSStrategicEffectDuration::Immediate;
    }

    bool ParseEffect(const TSharedPtr<FJsonObject>& Object,
        FNSStrategicEffectDefinition& OutEffect)
    {
        if (!Object.IsValid()) return false;

        FString EffectType;
        FString Duration;
        FString Condition;
        if (!Object->TryGetStringField(TEXT("effect_type"), EffectType) ||
            !Object->TryGetStringField(TEXT("duration"), Duration))
        {
            return false;
        }

        Object->TryGetStringField(TEXT("condition"), Condition);
        OutEffect.EffectType = FName(EffectType);
        OutEffect.Duration = ParseDuration(Duration);
        OutEffect.ConditionId = FName(Condition);

        double Number = 0.0;
        if (Object->TryGetNumberField(TEXT("magnitude"), Number))
            OutEffect.Magnitude = Number;
        if (Object->TryGetNumberField(TEXT("secondary_magnitude"), Number))
            OutEffect.SecondaryMagnitude = Number;
        if (Object->TryGetNumberField(TEXT("uses"), Number))
            OutEffect.Uses = FMath::RoundToInt(Number);

        const TArray<TSharedPtr<FJsonValue>>* Tags = nullptr;
        if (Object->TryGetArrayField(TEXT("tags"), Tags) && Tags)
            for (const TSharedPtr<FJsonValue>& Tag : *Tags)
                OutEffect.Tags.Add(FName(Tag->AsString()));

        return !OutEffect.EffectType.IsNone();
    }

    void ReadNames(const TSharedPtr<FJsonObject>& Object, const TCHAR* Field,
        TArray<FName>& OutNames)
    {
        const TArray<TSharedPtr<FJsonValue>>* Values = nullptr;
        if (!Object.IsValid() || !Object->TryGetArrayField(Field, Values) || !Values) return;
        for (const TSharedPtr<FJsonValue>& Value : *Values)
            OutNames.Add(FName(Value->AsString()));
    }
}

void UNSCouncilCatalogSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
    Super::Initialize(Collection);
    Reload();
}

bool UNSCouncilCatalogSubsystem::Reload()
{
    Rewards.Reset();
    Errors.Reset();

    FString Json;
    const FString Path = FPaths::Combine(FPaths::ProjectContentDir(),
        TEXT("Data/Strategy/council_rewards.json"));
    if (!FFileHelper::LoadFileToString(Json, *Path))
    {
        Errors.Add(FString::Printf(TEXT("Arquivo de recompensas do Conselho ausente: %s"), *Path));
        bValid = false;
        return false;
    }

    TSharedPtr<FJsonObject> Root;
    const TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(Json);
    if (!FJsonSerializer::Deserialize(Reader, Root) || !Root.IsValid())
    {
        Errors.Add(TEXT("JSON de recompensas do Conselho invalido"));
        bValid = false;
        return false;
    }

    const TArray<TSharedPtr<FJsonValue>>* Entries = nullptr;
    if (!Root->TryGetArrayField(TEXT("rewards"), Entries) || !Entries)
    {
        Errors.Add(TEXT("Array rewards ausente"));
        bValid = false;
        return false;
    }

    TMap<FName, int32> PerCategory;
    for (const TSharedPtr<FJsonValue>& Value : *Entries)
    {
        const TSharedPtr<FJsonObject> Object = Value->AsObject();
        if (!Object.IsValid())
        {
            Errors.Add(TEXT("Entrada de recompensa invalida"));
            continue;
        }

        // Tier e raridade pertencem ao sistema removido; impedir que um
        // arquivo novo os reintroduza sem uma revisao de design explicita.
        if (Object->HasField(TEXT("tier")) || Object->HasField(TEXT("rarity")) ||
            Object->HasField(TEXT("maximum_tier")))
        {
            Errors.Add(TEXT("Recompensa do Conselho nao pode conter tier ou rarity"));
            continue;
        }

        FNSCouncilRewardDefinition Definition;
        FString RewardId;
        FString CategoryId;
        bool bEntryValid = Object->TryGetStringField(TEXT("reward_id"), RewardId) &&
            Object->TryGetStringField(TEXT("category_id"), CategoryId) &&
            Object->TryGetStringField(TEXT("display_name"), Definition.DisplayName) &&
            Object->TryGetStringField(TEXT("description"), Definition.Description);

        Definition.RewardId = FName(RewardId);
        Definition.CategoryId = FName(CategoryId);
        NSCouncilCatalog::ReadNames(Object, TEXT("tags"), Definition.Tags);
        NSCouncilCatalog::ReadNames(Object, TEXT("doctrine_synergy_tags"),
            Definition.DoctrineSynergyTags);

        double Weight = 1.0;
        Object->TryGetNumberField(TEXT("bot_weight"), Weight);
        Definition.BotWeight = Weight;

        const TSharedPtr<FJsonObject>* EffectObject = nullptr;
        if (!Object->TryGetObjectField(TEXT("effect"), EffectObject) || !EffectObject ||
            !NSCouncilCatalog::ParseEffect(*EffectObject, Definition.Effect))
        {
            bEntryValid = false;
        }

        bEntryValid &= !Definition.RewardId.IsNone() && !Definition.CategoryId.IsNone() &&
            !Definition.DisplayName.IsEmpty() && !Definition.Description.IsEmpty() &&
            Definition.BotWeight > 0.0f &&
            NSCouncilCatalog::RequiredCategories.Contains(Definition.CategoryId) &&
            NSCouncilCatalog::SupportedEffectTypes.Contains(
                Definition.Effect.EffectType) &&
            !Rewards.Contains(Definition.RewardId);

        if (!bEntryValid)
        {
            Errors.Add(FString::Printf(TEXT("Recompensa invalida ou duplicada: %s"), *RewardId));
            continue;
        }

        ++PerCategory.FindOrAdd(Definition.CategoryId);
        Rewards.Add(Definition.RewardId, MoveTemp(Definition));
    }

    bool bShapeValid = Rewards.Num() == 20 &&
        PerCategory.Num() == NSCouncilCatalog::RequiredCategories.Num();
    for (const FName Category : NSCouncilCatalog::RequiredCategories)
    {
        if (PerCategory.FindRef(Category) != 4)
        {
            bShapeValid = false;
            Errors.Add(FString::Printf(TEXT("A familia %s exige exatamente 4 recompensas"),
                *Category.ToString()));
        }
    }
    if (!bShapeValid && Errors.IsEmpty())
        Errors.Add(TEXT("O catalogo exige 20 recompensas nas 5 familias do Conselho 2.0"));

    bValid = Errors.IsEmpty();
    if (bValid)
    {
        UE_LOG(LogNSCouncil, Display,
            TEXT("[Council] Catalog=valid Entries=%d Categories=%d Errors=0"),
            Rewards.Num(), PerCategory.Num());
    }
    else
    {
        UE_LOG(LogNSCouncil, Error,
            TEXT("[Council] Catalog=invalid Entries=%d Categories=%d Errors=%d"),
            Rewards.Num(), PerCategory.Num(), Errors.Num());
    }
    return bValid;
}

const FNSCouncilRewardDefinition* UNSCouncilCatalogSubsystem::FindReward(
    const FName RewardId) const
{
    return Rewards.Find(RewardId);
}

void UNSCouncilCatalogSubsystem::GetCategories(TArray<FName>& OutCategories) const
{
    OutCategories.Reset();
    for (const TPair<FName, FNSCouncilRewardDefinition>& Pair : Rewards)
        OutCategories.AddUnique(Pair.Value.CategoryId);
    OutCategories.Sort([](const FName A, const FName B)
    {
        return A.LexicalLess(B);
    });
}

void UNSCouncilCatalogSubsystem::GetRewardsForCategory(const FName CategoryId,
    TArray<FNSCouncilRewardDefinition>& OutRewards) const
{
    OutRewards.Reset();
    for (const TPair<FName, FNSCouncilRewardDefinition>& Pair : Rewards)
        if (Pair.Value.CategoryId == CategoryId) OutRewards.Add(Pair.Value);
    OutRewards.Sort([](const FNSCouncilRewardDefinition& A,
        const FNSCouncilRewardDefinition& B)
    {
        return A.RewardId.LexicalLess(B.RewardId);
    });
}

void UNSCouncilCatalogSubsystem::GetAllRewards(
    TArray<FNSCouncilRewardDefinition>& OutRewards) const
{
    OutRewards.Reset();
    Rewards.GenerateValueArray(OutRewards);
    OutRewards.Sort([](const FNSCouncilRewardDefinition& A,
        const FNSCouncilRewardDefinition& B)
    {
        return A.RewardId.LexicalLess(B.RewardId);
    });
}
