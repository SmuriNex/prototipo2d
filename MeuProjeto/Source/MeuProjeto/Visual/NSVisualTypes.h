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
enum class ENSVisualIdentityMode : uint8
{
    Canonical,
    ApprovedShared,
    TemporaryPlaceholder,
    RuntimeFallback
};

// Tecnologia usada para apresentar uma identidade visual. VisualId permanece
// independente deste modo: trocar o backend nunca troca a identidade logica.
UENUM(BlueprintType)
enum class ENSVisualRepresentationMode : uint8
{
    Legacy2D,
    PrototypePrimitive3D,
    FinalCharacter3D
};

// Snapshot minimo, somente de leitura, do estado que uma representacao precisa
// observar. Nao contem stats de combate nem referencias a Widget/Paper2D/meshes.
USTRUCT(BlueprintType)
struct FNSUnitPresentationContext
{
    GENERATED_BODY()

    UPROPERTY(BlueprintReadOnly)
    FGuid EntityInstanceId;

    UPROPERTY(BlueprintReadOnly)
    FName VisualId = NAME_None;

    UPROPERTY(BlueprintReadOnly)
    FName CardId = NAME_None;

    // Posicao logica continua 2D. O backend decide como converte-la para mundo.
    UPROPERTY(BlueprintReadOnly)
    FVector2D BoardPosition = FVector2D::ZeroVector;

    UPROPERTY(BlueprintReadOnly)
    FVector2D GridPosition = FVector2D::ZeroVector;

    UPROPERTY(BlueprintReadOnly)
    FName TeamOrSide = NAME_None;

    UPROPERTY(BlueprintReadOnly)
    FName FactionId = NAME_None;

    UPROPERTY(BlueprintReadOnly)
    FName UnitType = NAME_None;

    UPROPERTY(BlueprintReadOnly)
    FName PrimaryRole = NAME_None;

    UPROPERTY(BlueprintReadOnly)
    FName SecondaryRole = NAME_None;

    UPROPERTY(BlueprintReadOnly)
    int32 Level = 1;

    UPROPERTY(BlueprintReadOnly)
    int32 FormationIndex = 0;

    UPROPERTY(BlueprintReadOnly)
    int32 FormationCount = 1;

    UPROPERTY(BlueprintReadOnly)
    float HealthRatio = 1.0f;

    UPROPERTY(BlueprintReadOnly)
    float ShieldRatio = 0.0f;

    UPROPERTY(BlueprintReadOnly)
    bool bSelected = false;

    UPROPERTY(BlueprintReadOnly)
    bool bAlive = true;

    UPROPERTY(BlueprintReadOnly)
    bool bHovered = false;

    UPROPERTY(BlueprintReadOnly)
    bool bFacingRight = true;

    bool HasStableIdentity() const
    {
        return EntityInstanceId.IsValid() && !VisualId.IsNone();
    }

    bool HasSameIdentity(const FNSUnitPresentationContext& Other) const
    {
        return EntityInstanceId == Other.EntityInstanceId && VisualId == Other.VisualId;
    }

    bool HasSameObservedState(const FNSUnitPresentationContext& Other) const
    {
        return HasSameIdentity(Other) && CardId == Other.CardId &&
            BoardPosition.Equals(Other.BoardPosition) &&
            GridPosition.Equals(Other.GridPosition) &&
            TeamOrSide == Other.TeamOrSide && FactionId == Other.FactionId &&
            UnitType == Other.UnitType && PrimaryRole == Other.PrimaryRole &&
            SecondaryRole == Other.SecondaryRole && Level == Other.Level &&
            FormationIndex == Other.FormationIndex &&
            FormationCount == Other.FormationCount &&
            FMath::IsNearlyEqual(HealthRatio, Other.HealthRatio, 0.001f) &&
            FMath::IsNearlyEqual(ShieldRatio, Other.ShieldRatio, 0.001f) &&
            bSelected == Other.bSelected && bAlive == Other.bAlive &&
            bHovered == Other.bHovered && bFacingRight == Other.bFacingRight;
    }
};

// Contrato de apresentacao de uma identidade logica. O VisualId continua sendo
// a identidade de gameplay; CanonicalVisualId informa, sem ambiguidade, qual
// arte esta sendo apresentada enquanto o elenco definitivo e produzido.
USTRUCT(BlueprintType)
struct FNSVisualPresentationProfile
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadOnly)
    FName VisualId = NAME_None;

    UPROPERTY(EditAnywhere, BlueprintReadOnly)
    FName CanonicalVisualId = NAME_None;

    UPROPERTY(EditAnywhere, BlueprintReadOnly)
    ENSVisualIdentityMode IdentityMode = ENSVisualIdentityMode::Canonical;

    UPROPERTY(EditAnywhere, BlueprintReadOnly)
    bool bSharedAppearanceAllowed = false;

    // Ajustes independentes por personagem, sem alterar as celulas do atlas.
    UPROPERTY(EditAnywhere, BlueprintReadOnly)
    FVector2D BoardScale = FVector2D(1.0f, 1.0f);

    UPROPERTY(EditAnywhere, BlueprintReadOnly)
    FVector2D BoardPivot = FVector2D(0.5f, 0.72f);

    // Recorte local dentro da regiao canonica: (0,0)-(1,1) preserva a arte.
    UPROPERTY(EditAnywhere, BlueprintReadOnly)
    FVector2D PortraitCropMin = FVector2D::ZeroVector;

    UPROPERTY(EditAnywhere, BlueprintReadOnly)
    FVector2D PortraitCropMax = FVector2D(1.0f, 1.0f);

    UPROPERTY(EditAnywhere, BlueprintReadOnly)
    FVector2D PortraitScale = FVector2D(1.0f, 1.0f);

    UPROPERTY(EditAnywhere, BlueprintReadOnly)
    FVector2D PortraitPivot = FVector2D(0.5f, 0.5f);

    bool IsAlias() const
    {
        return !VisualId.IsNone() && !CanonicalVisualId.IsNone() &&
            VisualId != CanonicalVisualId;
    }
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
    AreaUpdated,
    EntitySelected,
    StatusApplied,
    StatusRemoved,
    StatusStackChanged,
    DisplacementPush,
    DisplacementPull,
    ActionMissed,
    ShieldGained,
    BaseUpgraded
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
