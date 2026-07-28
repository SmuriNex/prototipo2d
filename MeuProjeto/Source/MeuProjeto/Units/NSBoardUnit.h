#pragma once

#include "CoreMinimal.h"
#include "Cards/NSCardTypes.h"
#include "GameFramework/Actor.h"
#include "NSBoardUnit.generated.h"

UENUM(BlueprintType)
enum class ENSBoardUnitTeam : uint8
{
    Player,
    Enemy
};

UENUM(BlueprintType)
enum class ENSBoardUnitKind : uint8
{
    Soldier,
    Warrior,
    Enemy
};

UCLASS()
class MEUPROJETO_API ANSBoardUnit : public AActor
{
    GENERATED_BODY()

public:
    ANSBoardUnit();

    virtual void Tick(float DeltaSeconds) override;
    virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

    void InitializeUnit(ENSBoardUnitKind NewKind, ENSBoardUnitTeam NewTeam,
        int32 NewRow, int32 NewColumn, int32 NewVariant = 1, int32 NewLevel = 1,
        int32 NewStackCount = 1, FName NewVisualId = NAME_None,
        ENSCardAbility NewAbility = ENSCardAbility::None, FGuid NewSourceCardInstanceId = FGuid());
    UFUNCTION(BlueprintCallable, Category = "Board Unit")
    void SetStackCount(int32 NewStackCount, bool bRestoreHealth = true);
    void ConfigureFormation(int32 NewFormationIndex, int32 NewFormationCount);
    bool UpgradeToLevel(int32 NewLevel);
    void BeginAutoCombat();
    void ResetForPreparation();
    void ReceiveUnitDamage(float Damage, ANSBoardUnit* DamageSource);

    ENSBoardUnitTeam GetUnitTeam() const { return Team; }
    ENSBoardUnitKind GetUnitKind() const { return Kind; }
    int32 GetGridRow() const { return GridRow; }
    int32 GetGridColumn() const { return GridColumn; }
    int32 GetVariant() const { return Variant; }
    int32 GetUnitLevel() const { return UnitLevel; }
    int32 GetStackCount() const { return StackCount; }
    int32 GetActiveMemberCount() const;
    int32 GetCombatUnitCount() const;
    FName GetVisualId() const { return VisualId; }
    ENSCardAbility GetAbility() const { return Ability; }
    const FGuid& GetSourceCardInstanceId() const { return SourceCardInstanceId; }
    int32 GetFormationIndex() const { return FormationIndex; }
    int32 GetFormationCount() const { return FormationCount; }
    float GetVisualRow() const { return VisualRow; }
    float GetVisualColumn() const { return VisualColumn; }
    float GetHealth() const { return Health; }
    float GetMaxHealth() const { return MaxHealth; }
    bool IsUnitAlive() const { return bAlive; }
    bool HasMovedDuringCombat() const { return bMovedDuringCombat; }
    bool HasAttackedDuringCombat() const { return bAttackedDuringCombat; }

private:
    ANSBoardUnit* FindNearestEnemy() const;
    void ConfigureStats();

    UPROPERTY(Replicated)
    ENSBoardUnitTeam Team = ENSBoardUnitTeam::Player;

    UPROPERTY(Replicated)
    ENSBoardUnitKind Kind = ENSBoardUnitKind::Soldier;

    UPROPERTY(Replicated)
    int32 GridRow = 0;

    UPROPERTY(Replicated)
    int32 GridColumn = 0;

    UPROPERTY(Replicated)
    int32 Variant = 1;

    UPROPERTY(Replicated)
    int32 UnitLevel = 1;

    // Soldados comuns compartilham um slot como pelotão. Guerreiros e inimigos usam 1.
    UPROPERTY(Replicated)
    int32 StackCount = 1;

    UPROPERTY(Replicated)
    FName VisualId = NAME_None;

    UPROPERTY(Replicated)
    ENSCardAbility Ability = ENSCardAbility::None;

    UPROPERTY(Replicated)
    FGuid SourceCardInstanceId;

    UPROPERTY(Replicated)
    int32 FormationIndex = 0;

    UPROPERTY(Replicated)
    int32 FormationCount = 1;

    UPROPERTY(Replicated)
    float VisualRow = 0.0f;

    UPROPERTY(Replicated)
    float VisualColumn = 0.0f;

    UPROPERTY(Replicated)
    float Health = 60.0f;

    UPROPERTY(Replicated)
    float MaxHealth = 60.0f;

    UPROPERTY(Replicated)
    bool bAlive = true;

    float AttackDamage = 12.0f;
    float MemberMaxHealth = 60.0f;
    float MoveSpeed = 0.95f;
    float AttackInterval = 0.75f;
    float AttackRange = 0.58f;
    float AttackCooldown = 0.0f;
    bool bInCombat = false;
    bool bMovedDuringCombat = false;
    bool bAttackedDuringCombat = false;
    TWeakObjectPtr<ANSBoardUnit> CurrentTarget;

    void HealUnit(float Amount);
    FVector2D GetFormationOffset() const;
};
