#pragma once

#include "CoreMinimal.h"
#include "Cards/NSCardTypes.h"
#include "Units/NSBoardUnit.h"
#include "GameFramework/Actor.h"
#include "NSBoardField.generated.h"

enum class ENSVisualGameplayEventType : uint8;

UCLASS()
class MEUPROJETO_API ANSBoardField : public AActor
{
    GENERATED_BODY()
public:
    ANSBoardField();
    virtual void Tick(float DeltaSeconds) override;
    void InitializeField(int32 NewRow, int32 NewColumn, const FNSCardInstance& Card,
        const FNSCardDefinition& Definition,
        ENSBoardUnitTeam NewOwningTeam = ENSBoardUnitTeam::Player);
    bool UpgradeToLevel(int32 NewLevel);
    void RestoreLevelForTransaction(int32 PreviousLevel);
    void SetCombatCoordinator(class UNSCombatCoordinatorComponent* Coordinator);
    void BeginCombat();
    void EndCombat();
    void SetGridCell(int32 NewRow, int32 NewColumn);
    bool ApplyPermanentBuff(const FNSBuffInstance& Buff);
    void RestorePermanentBuffs(const TArray<FNSBuffInstance>& Buffs);
    void ClearPermanentBuffs();
    FNSResolvedFieldStats GetResolvedStats() const;
    void ReceiveUnitDamage(float Damage, const class ANSBoardUnit* DamageSource);
    float GetGuardianReductionFor(const class ANSBoardUnit* Unit) const;
    int32 GetGridRow() const { return GridRow; }
    int32 GetGridColumn() const { return GridColumn; }
    int32 GetFieldLevel() const { return Level; }
    FName GetCardId() const { return CardId; }
    FName GetVisualId() const { return VisualId; }
    ENSCardAbility GetAbility() const { return Ability; }
    float GetHealth() const { return Health; }
    float GetMaxHealth() const { return MaxHealth; }
    bool IsAlive() const { return bAlive; }
    bool IsOffensiveMagic() const { return NSIsOffensiveFieldMagic(Ability); }
    // Toda carta de Campo viva participa do resultado do combate. Estruturas e
    // magias persistentes podem ser dissipadas/atacadas para que o round só termine
    // quando o lado inteiro for eliminado.
    bool IsTargetable() const { return bAlive; }
    ENSBoardUnitTeam GetOwningTeam() const { return OwningTeam; }
    int32 GetActivationCount() const { return ActivationCount; }
    float GetCombatDamageDealt() const { return CombatDamageDealt; }
    // Impactos de artilharia ja disparados, mas ainda em voo. Exposto para
    // diagnostico/testes; a fila pertence a simulacao, nunca ao VFX.
    int32 GetPendingImpactCount() const { return PendingImpacts.Num(); }
    void RecordCombatDamage(float Amount) { CombatDamageDealt += FMath::Max(0.0f, Amount); }
    float GetEffectRadius() const;
    // Leitura imutável dos parâmetros declarativos do Campo para que o
    // coordenador possa aplicar sinergias sem duplicar números em C++.
    float GetAbilityParameter(FName Name, float Fallback) const;
    int32 GetAffectedTargetCount() const;
    const FGuid& GetSourceCardInstanceId() const { return SourceCardInstanceId; }
    const TArray<FNSBuffInstance>& GetPermanentBuffs() const { return PermanentBuffs; }
    class UNSBoardFieldVisualComponent* GetVisualComponent() const { return VisualComponent; }
private:
    UPROPERTY(VisibleAnywhere, Category = "Visual")
    TObjectPtr<class USceneComponent> SceneRoot;
    UPROPERTY(VisibleAnywhere, Category = "Visual")
    TObjectPtr<class UNSBoardFieldVisualComponent> VisualComponent;
    UPROPERTY() int32 GridRow = 0;
    UPROPERTY() int32 GridColumn = 0;
    UPROPERTY() int32 Level = 1;
    UPROPERTY() FName CardId = NAME_None;
    UPROPERTY() FName VisualId = NAME_None;
    UPROPERTY() ENSCardAbility Ability = ENSCardAbility::None;
    UPROPERTY() ENSBoardUnitTeam OwningTeam = ENSBoardUnitTeam::Player;
    UPROPERTY() FGuid SourceCardInstanceId;
    UPROPERTY() float Health = 100.0f;
    UPROPERTY() float MaxHealth = 100.0f;
    UPROPERTY() bool bAlive = true;
    float BaseDamage = 0.0f;
    float BaseMaxHealth = 100.0f;
    float AttackInterval = 0.0f;
    float LevelMultiplier = 1.0f;
    float Cooldown = 0.0f;
    bool bCombatActive = false;
    int32 ActivationCount = 0;
    float CombatDamageDealt = 0.0f;
    TMap<FName, float> Parameters;
    TArray<TWeakObjectPtr<class ANSBoardUnit>> RootedEnemies;
    TWeakObjectPtr<class UNSCombatCoordinatorComponent> CombatCoordinator;
    TArray<FNSBuffInstance> PermanentBuffs;
    float PermanentDefenseBonus = 0.0f;
    float PermanentHealthMultiplier = 1.0f;
    float PermanentDamageMultiplier = 1.0f;
    float PermanentEffectMultiplier = 1.0f;
    float PermanentAreaMultiplier = 1.0f;
    float PermanentIntervalMultiplier = 1.0f;

    struct FPendingFieldImpact
    {
        TWeakObjectPtr<class ANSBoardUnit> Target;
        FVector2D ImpactPosition = FVector2D::ZeroVector;
        float Damage = 0.0f;
        float Radius = 0.0f;
        float RemainingSeconds = 0.0f;
        float PulledDamageBonus = 0.0f;
        bool bAreaImpact = false;
    };
    TArray<FPendingFieldImpact> PendingImpacts;

    float Parameter(FName Name, float Fallback) const;
    float ScaledParameter(FName Name, float Fallback) const;
    FVector2D GetBoardPosition() const;
    void GetEnemiesInRadius(float Radius, TArray<class ANSBoardUnit*>& OutEnemies) const;
    void GetAlliesInRadius(float Radius, TArray<class ANSBoardUnit*>& OutAllies) const;
    void QueueDirectImpact(class ANSBoardUnit* Target, float Damage, float DelaySeconds);
    void QueueAreaImpact(const FVector2D& ImpactPosition, float Damage, float Radius,
        float DelaySeconds, float PulledDamageBonus);
    void ResolvePendingImpacts(float DeltaSeconds);
    void EmitImpactVisual(const FVector2D& Position, bool bAreaImpact) const;
    void ActivatePulse();
    void RebuildPermanentModifiers();
    void RecalculateHealth(bool bRestoreHealth);
    void EmitVisualGameplayEvent(ENSVisualGameplayEventType Type, float Value = 0.0f,
        const FString& Context = FString()) const;
};
