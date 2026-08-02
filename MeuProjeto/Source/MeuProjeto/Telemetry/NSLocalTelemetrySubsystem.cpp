#include "Telemetry/NSLocalTelemetrySubsystem.h"

#include "Dom/JsonObject.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/JsonSerializer.h"
#include "Serialization/JsonWriter.h"

void UNSLocalTelemetrySubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
    Super::Initialize(Collection);
    SessionId = FGuid::NewGuid().ToString(EGuidFormats::Digits);
}

void UNSLocalTelemetrySubsystem::StartSession(const FName FactionId)
{
    if (!bEnabled) return;
    Events.Reset();
    SessionId = FGuid::NewGuid().ToString(EGuidFormats::Digits);
    Faction = FactionId.ToString();
    StartedUtc = FDateTime::UtcNow().ToIso8601();
    StartedSeconds = FPlatformTime::Seconds();
    RecordEvent(TEXT("match_started"), {{TEXT("faction"), Faction}});
}

void UNSLocalTelemetrySubsystem::RecordEvent(const FString& Type,
    const TMap<FString, FString>& Fields)
{
    if (!bEnabled) return;
    TSharedRef<FJsonObject> Event = MakeShared<FJsonObject>();
    Event->SetStringField(TEXT("type"), Type);
    Event->SetNumberField(TEXT("elapsed_seconds"),
        FMath::Max(0.0, FPlatformTime::Seconds() - StartedSeconds));
    for (const TPair<FString, FString>& Field : Fields)
        Event->SetStringField(Field.Key, Field.Value);
    Events.Add(MakeShared<FJsonValueObject>(Event));
}

void UNSLocalTelemetrySubsystem::RecordCombatSummary(const FNSCombatSummary& Summary)
{
    if (!bEnabled) return;
    TMap<FString, FString> Fields;
    Fields.Add(TEXT("round"), FString::FromInt(Summary.Round));
    Fields.Add(TEXT("result"), Summary.bPlayerWon ? TEXT("victory") : TEXT("defeat"));
    Fields.Add(TEXT("health_damage"), FString::FromInt(Summary.HealthDamage));
    Fields.Add(TEXT("field_damage"), FString::SanitizeFloat(Summary.FieldDamage));
    Fields.Add(TEXT("surviving_warriors"), FString::FromInt(Summary.Units.Num()));
    Fields.Add(TEXT("top_damage_card"), Summary.TopDamageCardId.ToString());
    Fields.Add(TEXT("champion"), Summary.ChampionCardId.ToString());
    Fields.Add(TEXT("directive"), Summary.TopDirectiveId.ToString());
    Fields.Add(TEXT("synergies"), FString::JoinBy(Summary.RelevantSynergies, TEXT(","),
        [](const FName Id) { return Id.ToString(); }));
    Fields.Add(TEXT("specializations"), FString::JoinBy(Summary.Units, TEXT(","),
        [](const FNSCombatantPerformance& Unit) { return Unit.SpecializationId.ToString(); }));
    Fields.Add(TEXT("warrior_damage"), FString::JoinBy(Summary.Units, TEXT(","),
        [](const FNSCombatantPerformance& Unit)
        { return FString::Printf(TEXT("%s:%.1f"), *Unit.CardId.ToString(), Unit.DamageDealt); }));
    float TotalDamage = Summary.FieldDamage;
    for (const FNSCombatantPerformance& Unit : Summary.Units) TotalDamage += Unit.DamageDealt;
    Fields.Add(TEXT("total_damage"), FString::SanitizeFloat(TotalDamage));
    RecordEvent(TEXT("combat_summary"), Fields);
    Flush();
}

bool UNSLocalTelemetrySubsystem::Flush()
{
    if (!bEnabled || SessionId.IsEmpty()) return false;
    TSharedRef<FJsonObject> Root = MakeShared<FJsonObject>();
    Root->SetNumberField(TEXT("schema_version"), 1);
    Root->SetStringField(TEXT("session_id"), SessionId);
    Root->SetStringField(TEXT("started_utc"), StartedUtc);
    Root->SetStringField(TEXT("faction"), Faction);
    Root->SetNumberField(TEXT("duration_seconds"),
        FMath::Max(0.0, FPlatformTime::Seconds() - StartedSeconds));
    Root->SetArrayField(TEXT("events"), Events);
    FString Json;
    const TSharedRef<TJsonWriter<>> Writer = TJsonWriterFactory<>::Create(&Json);
    if (!FJsonSerializer::Serialize(Root, Writer)) return false;
    const FString Directory = FPaths::Combine(FPaths::ProjectSavedDir(), TEXT("Telemetry"));
    IFileManager::Get().MakeDirectory(*Directory, true);
    LastFilePath = FPaths::Combine(Directory,
        FString::Printf(TEXT("match_%s.json"), *SessionId));
    return FFileHelper::SaveStringToFile(Json, *LastFilePath, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
}
