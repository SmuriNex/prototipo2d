#pragma once

#include "CoreMinimal.h"
#include "NSVisualTypes.generated.h"

class UTexture2D;
class UPaperFlipbook;
class UMaterialInterface;

UENUM(BlueprintType)
enum class ENSVisualAnimation : uint8
{
    Idle,
    Walk,
    Attack,
    Hit,
    Death
};

UENUM(BlueprintType)
enum class ENSVisualGameplayEventType : uint8
{
    FacingChanged,
    WalkStarted,
    AttackStarted,
    DamageReceived,
    Healed,
    Died,
    Evolved,
    PermanentBuffApplied,
    TemporaryBuffApplied,
    BuffRemoved,
    SynergyActivated,
    SynergyLevelUp,
    SynergyDeactivated,
    ChampionAssigned,
    ChampionReturned,
    FieldRepositioned,
    AreaUpdated,
    EntitySelected
};

USTRUCT(BlueprintType)
struct FNSVisualGameplayEvent
{
    GENERATED_BODY()

    UPROPERTY(BlueprintReadOnly) ENSVisualGameplayEventType Type = ENSVisualGameplayEventType::WalkStarted;
    UPROPERTY(BlueprintReadOnly) FGuid EntityInstanceId;
    UPROPERTY(BlueprintReadOnly) FName VisualId = NAME_None;
    UPROPERTY(BlueprintReadOnly) FVector2D BoardPosition = FVector2D::ZeroVector;
    UPROPERTY(BlueprintReadOnly) float Value = 0.0f;
    UPROPERTY(BlueprintReadOnly) FString Context;
};

USTRUCT(BlueprintType)
struct FNSVisualAssetSlots
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadOnly) TSoftObjectPtr<UTexture2D> Sprite;
    UPROPERTY(EditAnywhere, BlueprintReadOnly) TSoftObjectPtr<UPaperFlipbook> Idle;
    UPROPERTY(EditAnywhere, BlueprintReadOnly) TSoftObjectPtr<UPaperFlipbook> Walk;
    UPROPERTY(EditAnywhere, BlueprintReadOnly) TSoftObjectPtr<UPaperFlipbook> Attack;
    UPROPERTY(EditAnywhere, BlueprintReadOnly) TSoftObjectPtr<UPaperFlipbook> Hit;
    UPROPERTY(EditAnywhere, BlueprintReadOnly) TSoftObjectPtr<UPaperFlipbook> Death;
    UPROPERTY(EditAnywhere, BlueprintReadOnly) TSoftObjectPtr<UTexture2D> BuffIcon;
    UPROPERTY(EditAnywhere, BlueprintReadOnly) TSoftObjectPtr<UTexture2D> SynergyIcon;
    UPROPERTY(EditAnywhere, BlueprintReadOnly) TSoftObjectPtr<UMaterialInterface> AttackEffect;
    UPROPERTY(EditAnywhere, BlueprintReadOnly) TSoftObjectPtr<UMaterialInterface> ImpactEffect;
    UPROPERTY(EditAnywhere, BlueprintReadOnly) TSoftObjectPtr<UMaterialInterface> Aura;
    UPROPERTY(EditAnywhere, BlueprintReadOnly) TSoftObjectPtr<UTexture2D> ChampionMark;
};

USTRUCT(BlueprintType)
struct FNSVisualRegion
{
    GENERATED_BODY()

    UPROPERTY(BlueprintReadOnly)
    TObjectPtr<UTexture2D> Texture = nullptr;

    UPROPERTY(BlueprintReadOnly)
    FVector2D UVMin = FVector2D::ZeroVector;

    UPROPERTY(BlueprintReadOnly)
    FVector2D UVMax = FVector2D(1.0f, 1.0f);

    UPROPERTY(BlueprintReadOnly)
    FLinearColor Accent = FLinearColor::White;

    UPROPERTY(BlueprintReadOnly)
    bool bFallback = false;

    bool IsValid() const { return Texture != nullptr; }
    FBox2D GetUVBox() const { return FBox2D(UVMin, UVMax); }
};

USTRUCT(BlueprintType)
struct FNSUnitAnimationSet
{
    GENERATED_BODY()

    UPROPERTY(BlueprintReadOnly) TArray<FNSVisualRegion> IdleFrames;
    UPROPERTY(BlueprintReadOnly) TArray<FNSVisualRegion> WalkFrames;
    UPROPERTY(BlueprintReadOnly) float IdleFramesPerSecond = 2.4f;
    UPROPERTY(BlueprintReadOnly) float WalkFramesPerSecond = 6.5f;

    bool HasRealIdle() const { return IdleFrames.Num() >= 2; }
    bool HasRealWalk() const { return WalkFrames.Num() >= 2; }
};
