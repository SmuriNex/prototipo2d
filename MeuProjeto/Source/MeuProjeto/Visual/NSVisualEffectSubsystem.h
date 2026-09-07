#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "Visual/NSVisualTypes.h"
#include "NSVisualEffectSubsystem.generated.h"

class USoundBase;

/** Game-thread presentation scope; hidden combats still execute all gameplay. */
class FNSVisualEffectScope
{
public:
    explicit FNSVisualEffectScope(const AActor* Source);
    ~FNSVisualEffectScope();
    static bool IsSuppressed();
private:
    bool bPrevious = false;
    static thread_local bool bSuppressed;
};

UENUM(BlueprintType)
enum class ENSVisualEffectType : uint8
{
    Impact,
    MeleeSlash,
    Arrow,
    FireArrow,
    Lightning,
    Mortar,
    Area,
    Sand,
    PillarWave,
    RailBeam,
    Shield,
    Steam,
    Buff,
    Heal,
    Critical,
    Death
};

USTRUCT(BlueprintType)
struct FNSVisualEffectDefinition
{
    GENERATED_BODY()

    UPROPERTY(BlueprintReadOnly) FName EffectId = NAME_None;
    UPROPERTY(BlueprintReadOnly) ENSVisualEffectType Type = ENSVisualEffectType::Impact;
    UPROPERTY(BlueprintReadOnly) float DefaultDuration = 0.5f;
    UPROPERTY(BlueprintReadOnly) int32 PrimitiveBudget = 1;
    UPROPERTY(BlueprintReadOnly) FLinearColor Tint = FLinearColor::White;
    UPROPERTY(BlueprintReadOnly) float LineWidth = 4.0f;
    // Slot opcional: vazio no prototipo para nao acoplar nem baixar audio aleatorio.
    UPROPERTY(EditAnywhere, BlueprintReadOnly) TSoftObjectPtr<USoundBase> Audio;
};

USTRUCT(BlueprintType)
struct FNSAttackVisualDefinition
{
    GENERATED_BODY()

    UPROPERTY(BlueprintReadOnly) FName VisualId = NAME_None;
    UPROPERTY(BlueprintReadOnly) FName AttackEffectId = NAME_None;
    UPROPERTY(BlueprintReadOnly) ENSVisualEffectType AttackType = ENSVisualEffectType::MeleeSlash;
    UPROPERTY(BlueprintReadOnly) FName ImpactEffectId = NAME_None;
    UPROPERTY(BlueprintReadOnly) ENSVisualEffectType ImpactType = ENSVisualEffectType::Impact;
    UPROPERTY(BlueprintReadOnly) float VisualSpeed = 8.0f;
    UPROPERTY(BlueprintReadOnly) bool bRotateToDirection = true;
    UPROPERTY(BlueprintReadOnly) bool bUseArc = false;
    UPROPERTY(BlueprintReadOnly) float ArcHeight = 0.0f;
    UPROPERTY(BlueprintReadOnly) FName SecondaryEffectId = NAME_None;
    UPROPERTY(BlueprintReadOnly) ENSVisualEffectType SecondaryType = ENSVisualEffectType::Impact;
};

USTRUCT()
struct FNSVisualEffectEvent
{
    GENERATED_BODY()

    ENSVisualEffectType Type = ENSVisualEffectType::Impact;
    FVector2D Start = FVector2D::ZeroVector;
    FVector2D End = FVector2D::ZeroVector;
    float StartTime = 0.0f;
    float Duration = 0.5f;
    FName EffectId = NAME_None;
    int32 Seed = 0;
    float ArcHeight = 0.0f;
    float Intensity = 1.0f;
    FLinearColor Tint = FLinearColor::White;
    float LineWidth = 4.0f;
    bool bRotateToDirection = true;
    bool bCritical = false;
    bool bAudioPlayed = false;
    bool bActive = false;
    uint32 Serial = 0;
};

UCLASS()
class MEUPROJETO_API UNSVisualEffectSubsystem : public UWorldSubsystem
{
    GENERATED_BODY()

public:
    virtual void Initialize(FSubsystemCollectionBase& Collection) override;
    virtual void Deinitialize() override;
    void Emit(ENSVisualEffectType Type, const FVector2D& Start, const FVector2D& End,
        float Duration = 0.5f);
    void EmitNamed(FName EffectId, ENSVisualEffectType Type, const FVector2D& Start,
        const FVector2D& End, float Duration = 0.5f, float ArcHeight = 0.0f,
        float Intensity = 1.0f, bool bCritical = false, float StartDelay = 0.0f);
    void EmitUnitAttack(FName VisualId, const FVector2D& Start, const FVector2D& End,
        bool bCritical = false, FName ActionVfxId = NAME_None,
        bool bPreferProjectile = false);
    void EmitAt(ENSVisualEffectType Type, const FVector2D& Position, float Duration = 0.65f);
    void GetActiveEffects(TArray<FNSVisualEffectEvent>& OutEffects);
    int32 GetActiveEffectCount();
    int32 GetPendingEffectCount() const;
    int32 GetPoolCapacity() const { return Effects.Num(); }
    int32 GetPeakActiveEffectCount() const { return PeakActiveEffects; }
    uint32 GetEmittedEffectCount() const { return EmittedEffects; }
    uint32 GetRecycledEffectCount() const { return RecycledEffects; }
    const FNSVisualEffectDefinition* FindEffectDefinition(FName EffectId) const;
    const FNSAttackVisualDefinition* FindAttackVisualDefinition(FName VisualId) const;
    int32 GetEffectDefinitionCount() const { return EffectDefinitions.Num(); }
    void EmitGameplayEvent(const FNSVisualGameplayEvent& Event);
    const TArray<FNSVisualGameplayEvent>& GetGameplayEventHistory() const { return GameplayEvents; }
    void ClearGameplayEventHistory() { GameplayEvents.Reset(); }
    void ClearAllEffects();

    DECLARE_MULTICAST_DELEGATE_OneParam(FNSOnGameplayVisualEvent, const FNSVisualGameplayEvent&);
    FNSOnGameplayVisualEvent& OnGameplayVisualEvent() { return GameplayEventDelegate; }

private:
    TArray<FNSVisualEffectEvent> Effects;
    TArray<FNSVisualGameplayEvent> GameplayEvents;
    FNSOnGameplayVisualEvent GameplayEventDelegate;
    int32 NextPoolIndex = 0;
    int32 PeakActiveEffects = 0;
    uint32 EmittedEffects = 0;
    uint32 RecycledEffects = 0;
    uint32 NextSerial = 1;
    UPROPERTY(Transient) TMap<FName, FNSVisualEffectDefinition> EffectDefinitions;
    UPROPERTY(Transient) TMap<FName, FNSAttackVisualDefinition> AttackDefinitions;
};
