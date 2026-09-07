#include "Strategy/NSFractureCatalogSubsystem.h"

#include "Dom/JsonObject.h"
#include "MeuProjeto.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"

namespace NSFractureCatalog
{
    ENSStrategicEffectDuration ParseDuration(const FString& Text)
    {
        if (Text.Equals(TEXT("NextCombat"), ESearchCase::IgnoreCase))
            return ENSStrategicEffectDuration::NextCombat;
        if (Text.Equals(TEXT("NextRound"), ESearchCase::IgnoreCase))
            return ENSStrategicEffectDuration::NextRound;
        if (Text.Equals(TEXT("NumCombats"), ESearchCase::IgnoreCase))
            return ENSStrategicEffectDuration::NumCombats;
        if (Text.Equals(TEXT("PermanentMatch"), ESearchCase::IgnoreCase))
            return ENSStrategicEffectDuration::PermanentMatch;
        if (Text.Equals(TEXT("Conditional"), ESearchCase::IgnoreCase))
            return ENSStrategicEffectDuration::Conditional;
        return ENSStrategicEffectDuration::Immediate;
    }

    bool ParseEffect(const TSharedPtr<FJsonObject>& Object,
        FNSStrategicEffectDefinition& OutEffect)
    {
        if (!Object.IsValid()) return false;
        FString Type;
        FString Duration;
        FString Condition;
        if (!Object->TryGetStringField(TEXT("effect_type"), Type) ||
            !Object->TryGetStringField(TEXT("duration"), Duration)) return false;
        Object->TryGetStringField(TEXT("condition"), Condition);
        OutEffect.EffectType = FName(Type);
        OutEffect.Duration = ParseDuration(Duration);
        OutEffect.ConditionId = FName(Condition);
        double Number = 0.0;
        if (Object->TryGetNumberField(TEXT("magnitude"), Number))
            OutEffect.Magnitude = Number;
        if (Object->TryGetNumberField(TEXT("secondary_magnitude"), Number))
            OutEffect.SecondaryMagnitude = Number;
        if (Object->TryGetNumberField(TEXT("uses"), Number))
            OutEffect.Uses = FMath::RoundToInt(Number);
        return !OutEffect.EffectType.IsNone();
    }
}

void UNSFractureCatalogSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
    Super::Initialize(Collection);
    Reload();
}

bool UNSFractureCatalogSubsystem::Reload()
{
    Bonuses.Reset();
    Errors.Reset();
    const FString Path = FPaths::Combine(FPaths::ProjectContentDir(),
        TEXT("Data/Strategy/fracture_bonuses.json"));
    FString Json;
    if (!FFileHelper::LoadFileToString(Json, *Path))
    {
        Errors.Add(FString::Printf(TEXT("Arquivo de bônus da Fratura ausente: %s"), *Path));
        bValid = false;
        return false;
    }
    TSharedPtr<FJsonObject> Root;
    const TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(Json);
    if (!FJsonSerializer::Deserialize(Reader, Root) || !Root.IsValid())
    {
        Errors.Add(TEXT("JSON de bônus da Fratura inválido"));
        bValid = false;
        return false;
    }
    const TArray<TSharedPtr<FJsonValue>>* Entries = nullptr;
    if (!Root->TryGetArrayField(TEXT("bonuses"), Entries) || !Entries)
    {
        Errors.Add(TEXT("Array bonuses ausente"));
        bValid = false;
        return false;
    }
    for (const TSharedPtr<FJsonValue>& Value : *Entries)
    {
        const TSharedPtr<FJsonObject> Object = Value->AsObject();
        FNSFractureBonusDefinition Definition;
        FString Id;
        bool bEntryValid = Object.IsValid() &&
            Object->TryGetStringField(TEXT("bonus_id"), Id) &&
            Object->TryGetStringField(TEXT("display_name"), Definition.DisplayName) &&
            Object->TryGetStringField(TEXT("short_label"), Definition.ShortLabel) &&
            Object->TryGetStringField(TEXT("description"), Definition.Description);
        Definition.BonusId = FName(Id);
        double Weight = 1.0;
        if (Object.IsValid()) Object->TryGetNumberField(TEXT("bot_weight"), Weight);
        Definition.BotWeight = Weight;
        const TSharedPtr<FJsonObject>* Effect = nullptr;
        bEntryValid &= Object.IsValid() &&
            Object->TryGetObjectField(TEXT("effect"), Effect) && Effect &&
            NSFractureCatalog::ParseEffect(*Effect, Definition.Effect);
        const TArray<TSharedPtr<FJsonValue>>* Color = nullptr;
        if (Object.IsValid() && Object->TryGetArrayField(TEXT("color"), Color) &&
            Color && Color->Num() >= 3)
        {
            Definition.Color = FLinearColor((*Color)[0]->AsNumber(),
                (*Color)[1]->AsNumber(), (*Color)[2]->AsNumber(), 1.0f);
        }
        else bEntryValid = false;
        bEntryValid &= !Definition.BonusId.IsNone() &&
            !Definition.DisplayName.IsEmpty() && !Definition.ShortLabel.IsEmpty() &&
            FMath::IsFinite(Definition.BotWeight) && Definition.BotWeight > 0.0f &&
            FMath::IsFinite(Definition.Color.R) && FMath::IsFinite(Definition.Color.G) &&
            FMath::IsFinite(Definition.Color.B) && Definition.Color.R >= 0.0f &&
            Definition.Color.R <= 1.0f && Definition.Color.G >= 0.0f &&
            Definition.Color.G <= 1.0f && Definition.Color.B >= 0.0f &&
            Definition.Color.B <= 1.0f && !Bonuses.Contains(Definition.BonusId);
        if (!bEntryValid)
        {
            Errors.Add(FString::Printf(TEXT("Bônus da Fratura inválido ou duplicado: %s"), *Id));
            continue;
        }
        Bonuses.Add(Definition.BonusId, MoveTemp(Definition));
    }
    static const TMap<FName, FName> RequiredEffects = {
        {TEXT("fracture.attack"), TEXT("stat_attack")},
        {TEXT("fracture.defense"), TEXT("stat_defense")},
        {TEXT("fracture.max_health"), TEXT("stat_max_health")},
        {TEXT("fracture.attack_speed"), TEXT("stat_attack_speed")},
        {TEXT("fracture.critical_chance"), TEXT("stat_critical_chance")},
        {TEXT("fracture.life_steal"), TEXT("stat_life_steal")},
        {TEXT("fracture.initial_mana"), TEXT("initial_mana")},
        {TEXT("fracture.mana_generation"), TEXT("mana_generation")} };
    if (Bonuses.Num() != RequiredEffects.Num())
        Errors.Add(TEXT("A Fratura exige exatamente os oito bônus canônicos"));
    for (const TPair<FName, FName>& Required : RequiredEffects)
    {
        const FNSFractureBonusDefinition* Bonus = Bonuses.Find(Required.Key);
        if (!Bonus)
        {
            Errors.Add(FString::Printf(TEXT("Bônus canônico ausente: %s"),
                *Required.Key.ToString()));
            continue;
        }
        if (Bonus->Effect.EffectType != Required.Value ||
            Bonus->Effect.Duration != ENSStrategicEffectDuration::Conditional ||
            !FMath::IsFinite(Bonus->Effect.Magnitude) ||
            Bonus->Effect.Magnitude <= 0.0f)
        {
            Errors.Add(FString::Printf(
                TEXT("Contrato inválido para %s: tipo=%s duração=%d magnitude=%.3f"),
                *Required.Key.ToString(), *Bonus->Effect.EffectType.ToString(),
                static_cast<int32>(Bonus->Effect.Duration), Bonus->Effect.Magnitude));
        }
    }
    bValid = Errors.IsEmpty();
    if (bValid)
    {
        UE_LOG(LogNSMatch, Display,
            TEXT("[Fracture] Catalog=valid Entries=%d Errors=0"), Bonuses.Num());
    }
    else
    {
        UE_LOG(LogNSMatch, Error,
            TEXT("[Fracture] Catalog=invalid Entries=%d Errors=%d"),
            Bonuses.Num(), Errors.Num());
    }
    return bValid;
}

const FNSFractureBonusDefinition* UNSFractureCatalogSubsystem::FindBonus(
    const FName BonusId) const
{
    return Bonuses.Find(BonusId);
}

void UNSFractureCatalogSubsystem::GetAllBonuses(
    TArray<FNSFractureBonusDefinition>& OutBonuses) const
{
    Bonuses.GenerateValueArray(OutBonuses);
    OutBonuses.Sort([](const FNSFractureBonusDefinition& A,
        const FNSFractureBonusDefinition& B)
    {
        return A.BonusId.LexicalLess(B.BonusId);
    });
}
