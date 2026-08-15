#include "Combat/NSCombatDataSubsystem.h"

#include "Dom/JsonObject.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"

namespace NSCombatData
{
    template<typename TEnum>
    bool ParseEnum(const FString& Text, TEnum& OutValue)
    {
        const UEnum* Enum = StaticEnum<TEnum>();
        const int64 Value = Enum ? Enum->GetValueByNameString(Text) : INDEX_NONE;
        if (Value == INDEX_NONE) return false;
        OutValue = static_cast<TEnum>(Value);
        return true;
    }
}

void UNSCombatDataSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
    Super::Initialize(Collection);
    ReloadCombatData();
}

bool UNSCombatDataSubsystem::ReloadCombatData()
{
    StatusEffects.Reset();
    ValidationErrors.Reset();
    const FString Path = FPaths::Combine(FPaths::ProjectContentDir(), TEXT("Data"),
        TEXT("Combat"), TEXT("status_effects.json"));
    FString Json;
    if (!FFileHelper::LoadFileToString(Json, *Path))
    {
        ValidationErrors.Add(TEXT("Arquivo status_effects.json ausente"));
        bDataValid = false;
        return false;
    }
    TSharedPtr<FJsonObject> Root;
    const TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(Json);
    if (!FJsonSerializer::Deserialize(Reader, Root) || !Root.IsValid())
    {
        ValidationErrors.Add(TEXT("JSON de status inválido"));
        bDataValid = false;
        return false;
    }
    const TArray<TSharedPtr<FJsonValue>>* Values = nullptr;
    if (!Root->TryGetArrayField(TEXT("status_effects"), Values) || !Values)
    {
        ValidationErrors.Add(TEXT("Array status_effects ausente"));
        bDataValid = false;
        return false;
    }

    bool bValid = true;
    TSet<ENSStatusEffectType> SeenTypes;
    for (const TSharedPtr<FJsonValue>& Value : *Values)
    {
        const TSharedPtr<FJsonObject> Object = Value->AsObject();
        if (!Object.IsValid()) { bValid = false; continue; }
        FNSStatusEffectDefinition Definition;
        FString EffectId, EffectType, StackPolicy, MagnitudeMode, VisualId;
        bValid &= Object->TryGetStringField(TEXT("effect_id"), EffectId);
        bValid &= Object->TryGetStringField(TEXT("display_name"), Definition.DisplayName);
        bValid &= Object->TryGetStringField(TEXT("effect_type"), EffectType);
        bValid &= Object->TryGetStringField(TEXT("stack_policy"), StackPolicy);
        bValid &= Object->TryGetStringField(TEXT("magnitude_mode"), MagnitudeMode);
        Object->TryGetStringField(TEXT("visual_id"), VisualId);
        bValid &= Object->TryGetBoolField(TEXT("positive"), Definition.bPositive);
        double Number = 0.0;
        if (Object->TryGetNumberField(TEXT("duration"), Number)) Definition.Duration = Number; else bValid = false;
        if (Object->TryGetNumberField(TEXT("max_stacks"), Number)) Definition.MaxStacks = FMath::RoundToInt(Number); else bValid = false;
        if (Object->TryGetNumberField(TEXT("magnitude"), Number)) Definition.Magnitude = Number; else bValid = false;
        if (Object->TryGetNumberField(TEXT("secondary_magnitude"), Number)) Definition.SecondaryMagnitude = Number; else bValid = false;
        if (Object->TryGetNumberField(TEXT("tick_interval"), Number)) Definition.TickInterval = Number; else bValid = false;
        Definition.EffectId = FName(EffectId);
        Definition.VisualId = FName(VisualId);
        bValid &= NSCombatData::ParseEnum(EffectType, Definition.EffectType);
        bValid &= NSCombatData::ParseEnum(StackPolicy, Definition.StackPolicy);
        bValid &= NSCombatData::ParseEnum(MagnitudeMode, Definition.MagnitudeMode);
        if (!Definition.IsValid() || StatusEffects.Contains(Definition.EffectId) ||
            SeenTypes.Contains(Definition.EffectType))
        {
            bValid = false;
        }
        else
        {
            SeenTypes.Add(Definition.EffectType);
            StatusEffects.Add(Definition.EffectId, Definition);
        }
    }
    bValid &= StatusEffects.Num() == 13 && SeenTypes.Num() == 13;
    if (!bValid) ValidationErrors.Add(TEXT("Catálogo deve conter exatamente os 13 status oficiais"));
    bDataValid = bValid;
    if (bValid)
    {
        UE_LOG(LogTemp, Display,
            TEXT("COMBAT_V2_STATUS_CATALOG_SUCCESS: Effects=%d Errors=%d"),
            StatusEffects.Num(), ValidationErrors.Num());
    }
    else
    {
        UE_LOG(LogTemp, Error,
            TEXT("COMBAT_V2_STATUS_CATALOG_FAILED: Effects=%d Errors=%d"),
            StatusEffects.Num(), ValidationErrors.Num());
    }
    return bValid;
}

const FNSStatusEffectDefinition* UNSCombatDataSubsystem::FindStatusEffect(
    const FName EffectId) const
{
    return StatusEffects.Find(EffectId);
}

void UNSCombatDataSubsystem::GetStatusEffects(
    TArray<FNSStatusEffectDefinition>& OutDefinitions) const
{
    StatusEffects.GenerateValueArray(OutDefinitions);
}
