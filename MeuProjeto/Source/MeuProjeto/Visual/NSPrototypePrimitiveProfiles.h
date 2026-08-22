#pragma once

#include "CoreMinimal.h"
#include "Cards/NSCardTypes.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "NSPrototypePrimitiveProfiles.generated.h"

class UNSCardCatalogSubsystem;

UENUM(BlueprintType)
enum class ENSPrototypePrimitiveRole : uint8
{
    Soldier,
    Tank,
    Duelist,
    Assassin,
    Support,
    Marksman,
    Fallback
};

UENUM(BlueprintType)
enum class ENSPrototypeRoleAccessory : uint8
{
    None,
    SoldierSpear,
    Shield,
    ShortBlade,
    TwinBlades,
    StaffOrb,
    LongWeapon
};

UENUM(BlueprintType)
enum class ENSPrototypeIdentityAccessory : uint8
{
    TopDisc,
    TopSphere,
    TopCone,
    FrontCube,
    TwinPins
};

USTRUCT(BlueprintType)
struct MEUPROJETO_API FNSPrototypeFactionPalette
{
    GENERATED_BODY()

    UPROPERTY(BlueprintReadOnly) FName FactionId = NAME_None;
    UPROPERTY(BlueprintReadOnly) ENSDeckTheme Theme = ENSDeckTheme::None;
    UPROPERTY(BlueprintReadOnly) FLinearColor Primary = FLinearColor::Gray;
    UPROPERTY(BlueprintReadOnly) FLinearColor Secondary = FLinearColor::Black;
    UPROPERTY(BlueprintReadOnly) FLinearColor Accent =
        FLinearColor(1.0f, 0.0f, 1.0f, 1.0f);

    bool IsValid() const
    {
        return !FactionId.IsNone() && Theme != ENSDeckTheme::None;
    }
};

USTRUCT(BlueprintType)
struct MEUPROJETO_API FNSPrototypeRoleStyle
{
    GENERATED_BODY()

    UPROPERTY(BlueprintReadOnly) ENSPrototypePrimitiveRole Role =
        ENSPrototypePrimitiveRole::Fallback;
    UPROPERTY(BlueprintReadOnly) ENSPrototypeRoleAccessory Accessory =
        ENSPrototypeRoleAccessory::None;
    UPROPERTY(BlueprintReadOnly) float BodyRadiusScale = 1.0f;
    UPROPERTY(BlueprintReadOnly) float BodyHeightScale = 1.0f;
    UPROPERTY(BlueprintReadOnly) float AccessoryScale = 1.0f;

    bool IsValid() const
    {
        return Role != ENSPrototypePrimitiveRole::Fallback &&
            Accessory != ENSPrototypeRoleAccessory::None &&
            BodyRadiusScale > 0.0f && BodyHeightScale > 0.0f &&
            AccessoryScale > 0.0f;
    }
};

USTRUCT(BlueprintType)
struct MEUPROJETO_API FNSPrototypePrimitiveTuning
{
    GENERATED_BODY()

    UPROPERTY(BlueprintReadOnly) float WarriorHeight = 112.0f;
    UPROPERTY(BlueprintReadOnly) float SoldierHeight = 92.0f;
    UPROPERTY(BlueprintReadOnly) float BodyRadius = 31.0f;
    UPROPERTY(BlueprintReadOnly) float BaseRadius = 42.0f;
    UPROPERTY(BlueprintReadOnly) float AccessoryScale = 1.0f;
    UPROPERTY(BlueprintReadOnly) float WorldUIHeight = 142.0f;

    bool IsValid() const
    {
        return WarriorHeight > 0.0f && SoldierHeight > 0.0f &&
            SoldierHeight < WarriorHeight && BodyRadius > 0.0f &&
            BaseRadius > BodyRadius && AccessoryScale > 0.0f &&
            WorldUIHeight > WarriorHeight;
    }
};

USTRUCT(BlueprintType)
struct MEUPROJETO_API FNSPrototypePrimitiveVisualProfile
{
    GENERATED_BODY()

    UPROPERTY(BlueprintReadOnly) FName VisualId = NAME_None;
    UPROPERTY(BlueprintReadOnly) FName ProfileId = NAME_None;
    UPROPERTY(BlueprintReadOnly) FName FactionId = NAME_None;
    UPROPERTY(BlueprintReadOnly) ENSPrototypePrimitiveRole Role =
        ENSPrototypePrimitiveRole::Fallback;
    UPROPERTY(BlueprintReadOnly) ENSPrototypeRoleAccessory RoleAccessory =
        ENSPrototypeRoleAccessory::None;
    UPROPERTY(BlueprintReadOnly) ENSPrototypeIdentityAccessory IdentityAccessory =
        ENSPrototypeIdentityAccessory::TopDisc;
    UPROPERTY(BlueprintReadOnly) FLinearColor PrimaryColor = FLinearColor::Gray;
    UPROPERTY(BlueprintReadOnly) FLinearColor SecondaryColor = FLinearColor::Black;
    UPROPERTY(BlueprintReadOnly) FLinearColor AccentColor =
        FLinearColor(1.0f, 0.0f, 1.0f, 1.0f);
    UPROPERTY(BlueprintReadOnly) FVector BodyScale = FVector::OneVector;
    UPROPERTY(BlueprintReadOnly) float AccessoryScale = 1.0f;
    UPROPERTY(BlueprintReadOnly) int32 VariantIndex = 0;
    UPROPERTY(BlueprintReadOnly) bool bSoldier = false;
    UPROPERTY(BlueprintReadOnly) bool bFallback = true;

    bool IsValid() const
    {
        return !bFallback && !VisualId.IsNone() && !ProfileId.IsNone() &&
            !FactionId.IsNone() && Role != ENSPrototypePrimitiveRole::Fallback &&
            RoleAccessory != ENSPrototypeRoleAccessory::None;
    }
};

USTRUCT()
struct MEUPROJETO_API FNSPrimitiveProfileAuditRow
{
    GENERATED_BODY()

    FName UnitId = NAME_None;
    FName VisualId = NAME_None;
    FName FactionId = NAME_None;
    FString Role;
    FName ProfileId = NAME_None;
    FString Status;
};

/**
 * Central, data-driven resolver for the Phase 3 placeholder language.
 * Gameplay never depends on this subsystem: it consumes existing catalog data
 * and produces only presentation profiles.
 */
UCLASS()
class MEUPROJETO_API UNSPrototypePrimitiveProfileSubsystem final :
    public UGameInstanceSubsystem
{
    GENERATED_BODY()

public:
    virtual void Initialize(FSubsystemCollectionBase& Collection) override;

    bool ReloadProfiles();
    bool IsConfigValid() const { return bConfigValid; }
    const FNSPrototypePrimitiveTuning& GetTuning() const { return Tuning; }
    const FNSPrototypeFactionPalette* FindPalette(FName FactionId) const;
    const FNSPrototypeRoleStyle* FindRoleStyle(ENSPrototypePrimitiveRole Role) const;

    bool ResolveProfile(FName VisualId, FName FactionId,
        ENSPrototypePrimitiveRole Role, bool bSoldier,
        FNSPrototypePrimitiveVisualProfile& OutProfile) const;
    bool ResolveWarriorProfile(const FNSCardDefinition& Definition,
        FNSPrototypePrimitiveVisualProfile& OutProfile) const;
    bool ResolveSoldierProfile(FName VisualId, ENSDeckTheme Theme,
        FNSPrototypePrimitiveVisualProfile& OutProfile) const;

    bool RunCatalogAudit(const UNSCardCatalogSubsystem* Catalog,
        TArray<FNSPrimitiveProfileAuditRow>& OutRows, FString& OutSummary) const;
    bool WriteCatalogAudit(const UNSCardCatalogSubsystem* Catalog,
        FString& OutPath, FString& OutSummary) const;

    static ENSPrototypePrimitiveRole ResolveWarriorRole(
        ENSWarriorRole PrimaryRole, ENSCombatRole LegacyRole);
    static FName ResolveFactionId(ENSDeckTheme Theme);
    static ENSDeckTheme ResolveTheme(FName FactionId);
    static FName InferFactionIdFromVisualId(FName VisualId);
    static FName GetBaseSoldierVisualId(ENSDeckTheme Theme);
    static const TCHAR* GetRoleName(ENSPrototypePrimitiveRole Role);
    static const TCHAR* GetAccessoryName(ENSPrototypeRoleAccessory Accessory);

private:
    FNSPrototypePrimitiveVisualProfile MakeFallback(FName VisualId,
        FName FactionId, ENSPrototypePrimitiveRole Role, bool bSoldier) const;
    void WarnFallbackOnce(const FNSPrototypePrimitiveVisualProfile& Profile) const;

    FNSPrototypePrimitiveTuning Tuning;
    TMap<FName, FNSPrototypeFactionPalette> Palettes;
    TMap<ENSPrototypePrimitiveRole, FNSPrototypeRoleStyle> RoleStyles;
    mutable TSet<FName> WarnedFallbackVisualIds;
    bool bConfigValid = false;
};
