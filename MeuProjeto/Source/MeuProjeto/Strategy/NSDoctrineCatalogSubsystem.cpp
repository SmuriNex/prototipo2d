#include "Strategy/NSDoctrineCatalogSubsystem.h"

#include "Dom/JsonObject.h"
#include "MeuProjeto.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"

namespace NSDoctrineCatalog
{
    ENSStrategicEffectDuration ParseDuration(const FString& Text)
    {
        if (Text.Equals(TEXT("NextCombat"), ESearchCase::IgnoreCase)) return ENSStrategicEffectDuration::NextCombat;
        if (Text.Equals(TEXT("NextRound"), ESearchCase::IgnoreCase)) return ENSStrategicEffectDuration::NextRound;
        if (Text.Equals(TEXT("NumCombats"), ESearchCase::IgnoreCase)) return ENSStrategicEffectDuration::NumCombats;
        if (Text.Equals(TEXT("PermanentMatch"), ESearchCase::IgnoreCase)) return ENSStrategicEffectDuration::PermanentMatch;
        if (Text.Equals(TEXT("Conditional"), ESearchCase::IgnoreCase)) return ENSStrategicEffectDuration::Conditional;
        return ENSStrategicEffectDuration::Immediate;
    }

    bool ParseEffect(const TSharedPtr<FJsonObject>& Object, FNSStrategicEffectDefinition& Out)
    {
        if (!Object.IsValid()) return false;
        FString Type, Duration, Condition;
        if (!Object->TryGetStringField(TEXT("effect_type"), Type) ||
            !Object->TryGetStringField(TEXT("duration"), Duration)) return false;
        Object->TryGetStringField(TEXT("condition"), Condition);
        Out.EffectType = FName(Type);
        Out.Duration = ParseDuration(Duration);
        Out.ConditionId = FName(Condition);
        double Number = 0.0;
        if (Object->TryGetNumberField(TEXT("magnitude"), Number)) Out.Magnitude = Number;
        if (Object->TryGetNumberField(TEXT("secondary_magnitude"), Number)) Out.SecondaryMagnitude = Number;
        if (Object->TryGetNumberField(TEXT("uses"), Number)) Out.Uses = FMath::RoundToInt(Number);
        const TArray<TSharedPtr<FJsonValue>>* Tags = nullptr;
        if (Object->TryGetArrayField(TEXT("tags"), Tags) && Tags)
            for (const TSharedPtr<FJsonValue>& Tag : *Tags) Out.Tags.Add(FName(Tag->AsString()));
        return !Out.EffectType.IsNone();
    }
}

void UNSDoctrineCatalogSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
    Super::Initialize(Collection);
    Reload();
}

bool UNSDoctrineCatalogSubsystem::Reload()
{
    Doctrines.Reset();
    Errors.Reset();
    FString Json;
    const FString Path = FPaths::Combine(FPaths::ProjectContentDir(), TEXT("Data/Strategy/doctrines.json"));
    if (!FFileHelper::LoadFileToString(Json, *Path))
    {
        Errors.Add(FString::Printf(TEXT("Arquivo de Doutrinas ausente: %s"), *Path));
        bValid = false;
        return false;
    }
    TSharedPtr<FJsonObject> Root;
    const TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(Json);
    if (!FJsonSerializer::Deserialize(Reader, Root) || !Root.IsValid())
    {
        Errors.Add(TEXT("JSON de Doutrinas inválido"));
        bValid = false;
        return false;
    }
    const TArray<TSharedPtr<FJsonValue>>* Entries = nullptr;
    if (!Root->TryGetArrayField(TEXT("doctrines"), Entries) || !Entries)
    {
        Errors.Add(TEXT("Array doctrines ausente"));
        bValid = false;
        return false;
    }
    TMap<FName, int32> PerCategory;
    for (const TSharedPtr<FJsonValue>& Value : *Entries)
    {
        const TSharedPtr<FJsonObject> Object = Value->AsObject();
        if (!Object.IsValid()) { Errors.Add(TEXT("Entrada de Doutrina inválida")); continue; }
        FNSDoctrineDefinition Definition;
        FString Id, Category, Variant, Icon;
        bool bEntryValid = Object->TryGetStringField(TEXT("doctrine_id"), Id) &&
            Object->TryGetStringField(TEXT("category_id"), Category) &&
            Object->TryGetStringField(TEXT("variant_id"), Variant) &&
            Object->TryGetStringField(TEXT("display_name"), Definition.DisplayName) &&
            Object->TryGetStringField(TEXT("description"), Definition.Description);
        Object->TryGetStringField(TEXT("icon_id"), Icon);
        Definition.DoctrineId = FName(Id);
        Definition.CategoryId = FName(Category);
        Definition.VariantId = FName(Variant);
        Definition.IconId = FName(Icon);
        double Weight = 1.0;
        Object->TryGetNumberField(TEXT("bot_weight"), Weight);
        Definition.BotWeight = Weight;
        const TArray<TSharedPtr<FJsonValue>>* Tags = nullptr;
        if (Object->TryGetArrayField(TEXT("tags"), Tags) && Tags)
            for (const TSharedPtr<FJsonValue>& Tag : *Tags) Definition.Tags.Add(FName(Tag->AsString()));
        const TArray<TSharedPtr<FJsonValue>>* Effects = nullptr;
        if (!Object->TryGetArrayField(TEXT("effects"), Effects) || !Effects || Effects->IsEmpty()) bEntryValid = false;
        else
            for (const TSharedPtr<FJsonValue>& EffectValue : *Effects)
            {
                FNSStrategicEffectDefinition Effect;
                if (!NSDoctrineCatalog::ParseEffect(EffectValue->AsObject(), Effect)) bEntryValid = false;
                else Definition.Effects.Add(MoveTemp(Effect));
            }
        bEntryValid &= !Definition.DoctrineId.IsNone() && !Definition.CategoryId.IsNone() &&
            !Definition.VariantId.IsNone() && !Definition.DisplayName.IsEmpty() &&
            Definition.BotWeight > 0.0f && !Doctrines.Contains(Definition.DoctrineId);
        if (!bEntryValid)
        {
            Errors.Add(FString::Printf(TEXT("Doutrina inválida ou duplicada: %s"), *Id));
            continue;
        }
        ++PerCategory.FindOrAdd(Definition.CategoryId);
        Doctrines.Add(Definition.DoctrineId, MoveTemp(Definition));
    }
    bool bShapeValid = Doctrines.Num() == 14 && PerCategory.Num() == 7;
    for (const TPair<FName, int32>& Pair : PerCategory) bShapeValid &= Pair.Value == 2;
    if (!bShapeValid) Errors.Add(TEXT("O catálogo exige 7 categorias com exatamente 2 variantes cada"));
    bValid = Errors.IsEmpty();
    if (bValid)
    {
        UE_LOG(LogNSDoctrine, Display,
            TEXT("[Doctrine] Catalog=valid Entries=%d Categories=%d Errors=0"),
            Doctrines.Num(), PerCategory.Num());
    }
    else
    {
        UE_LOG(LogNSDoctrine, Error,
            TEXT("[Doctrine] Catalog=invalid Entries=%d Categories=%d Errors=%d"),
            Doctrines.Num(), PerCategory.Num(), Errors.Num());
    }
    return bValid;
}

const FNSDoctrineDefinition* UNSDoctrineCatalogSubsystem::FindDoctrine(const FName DoctrineId) const
{
    return Doctrines.Find(DoctrineId);
}

void UNSDoctrineCatalogSubsystem::GetCategories(TArray<FName>& OutCategories) const
{
    OutCategories.Reset();
    for (const TPair<FName, FNSDoctrineDefinition>& Pair : Doctrines)
        OutCategories.AddUnique(Pair.Value.CategoryId);
    OutCategories.Sort([](const FName A, const FName B)
    { return A.LexicalLess(B); });
}

void UNSDoctrineCatalogSubsystem::GetVariants(const FName CategoryId,
    TArray<FNSDoctrineDefinition>& OutVariants) const
{
    OutVariants.Reset();
    for (const TPair<FName, FNSDoctrineDefinition>& Pair : Doctrines)
        if (Pair.Value.CategoryId == CategoryId) OutVariants.Add(Pair.Value);
    OutVariants.Sort([](const FNSDoctrineDefinition& A, const FNSDoctrineDefinition& B)
    { return A.DoctrineId.LexicalLess(B.DoctrineId); });
}
