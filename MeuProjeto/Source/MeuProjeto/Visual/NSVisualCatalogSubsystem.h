#pragma once

#include "CoreMinimal.h"
#include "Cards/NSCardTypes.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "Visual/NSVisualTypes.h"
#include "NSVisualCatalogSubsystem.generated.h"

UCLASS()
class MEUPROJETO_API UNSVisualCatalogSubsystem : public UGameInstanceSubsystem
{
    GENERATED_BODY()

public:
    virtual void Initialize(FSubsystemCollectionBase& Collection) override;

    const FNSVisualRegion& GetUnitVisual(FName VisualId, ENSDeckTheme Theme,
        int32 Variant = 1) const;
    const FNSUnitAnimationSet& GetUnitAnimation(FName VisualId, ENSDeckTheme Theme,
        int32 Variant = 1) const;
    const FNSVisualRegion& GetFieldVisual(FName VisualId) const;
    const FNSVisualRegion& GetCardVisual(FName VisualId, ENSCardType Type,
        ENSDeckTheme Theme, int32 Variant = 1) const;
    const FNSVisualRegion& GetBaseVisual(ENSDeckTheme Theme) const;
    UTexture2D* GetArenaTexture(ENSDeckTheme Theme) const;
    const FNSVisualRegion& GetFallbackVisual() const { return FallbackVisual; }
    const FNSVisualAssetSlots& GetAssetSlots(FName VisualId) const;
    bool HasPrimaryArt() const { return bPrimaryArtReady; }

private:
    static bool ValidateAndNormalizeSpriteAsset(UTexture2D* Texture, const TCHAR* DebugName);
    static bool IsAnimationAtlasUsable(const UTexture2D* Texture, int32 Columns, int32 Rows);
    UTexture2D* LoadTexture(const FString& RelativePath, const TCHAR* DebugName);
    UTexture2D* LoadAnimationAtlas(const TCHAR* AssetObjectPath,
        const FString& SourcePath, const TCHAR* DebugName, int32 Columns, int32 Rows);
    UTexture2D* CreateFallbackTexture();
    void AddUnit(FName Id, UTexture2D* Texture, int32 Column, int32 Row,
        const FLinearColor& Accent);
    void AddAnimatedUnit(FName Id, UTexture2D* Texture, int32 Row,
        const FLinearColor& Accent, int32 TotalRows = 6);
    void AddFlipbookSlots(FName Id, const TCHAR* FactionFolder);
    void AddField(FName Id, int32 Column, int32 Row, const FLinearColor& Accent);
    void AddField(FName Id, UTexture2D* Texture, int32 Column, int32 Row,
        int32 Columns, int32 Rows, const FLinearColor& Accent);
    static FNSVisualRegion MakeRegion(UTexture2D* Texture, int32 Column, int32 Row,
        int32 Columns, int32 Rows, const FLinearColor& Accent, bool bFallback = false);

    UPROPERTY(Transient)
    TObjectPtr<UTexture2D> PharaohArena;

    UPROPERTY(Transient)
    TObjectPtr<UTexture2D> SteamArena;

    UPROPERTY(Transient)
    TObjectPtr<UTexture2D> RoundTableArena;

    UPROPERTY(Transient)
    TObjectPtr<UTexture2D> PowerfulFamilyArena;

    UPROPERTY(Transient)
    TObjectPtr<UTexture2D> PharaohUnits;

    UPROPERTY(Transient)
    TObjectPtr<UTexture2D> SteamUnits;

    UPROPERTY(Transient)
    TObjectPtr<UTexture2D> PharaohUnitAnimations;

    UPROPERTY(Transient)
    TObjectPtr<UTexture2D> SteamUnitAnimations;

    UPROPERTY(Transient)
    TObjectPtr<UTexture2D> PharaohNewWarriorAnimations;

    UPROPERTY(Transient)
    TObjectPtr<UTexture2D> SteamNewWarriorAnimations;

    UPROPERTY(Transient)
    TObjectPtr<UTexture2D> RoundTableUnitAnimations;

    UPROPERTY(Transient)
    TObjectPtr<UTexture2D> RoundTableNewWarriorAnimations;

    UPROPERTY(Transient)
    TObjectPtr<UTexture2D> PowerfulFamilyUnitAnimations;

    UPROPERTY(Transient)
    TObjectPtr<UTexture2D> PowerfulFamilyNewWarriorAnimations;

    UPROPERTY(Transient)
    TObjectPtr<UTexture2D> FieldAtlas;

    UPROPERTY(Transient)
    TObjectPtr<UTexture2D> RoundTableFieldAtlas;

    UPROPERTY(Transient)
    TObjectPtr<UTexture2D> PowerfulFamilyFieldAtlas;

    UPROPERTY(Transient)
    TObjectPtr<UTexture2D> FallbackTexture;

    UPROPERTY(Transient)
    TMap<FName, FNSVisualRegion> UnitVisuals;

    UPROPERTY(Transient)
    TMap<FName, FNSUnitAnimationSet> UnitAnimations;

    UPROPERTY(Transient)
    TMap<FName, FNSVisualRegion> FieldVisuals;

    UPROPERTY(Transient)
    TMap<FName, FNSVisualAssetSlots> AssetSlots;

    FNSVisualRegion FallbackVisual;
    FNSVisualRegion PharaohBaseVisual;
    FNSVisualRegion SteamBaseVisual;
    FNSVisualRegion RoundTableBaseVisual;
    FNSVisualRegion PowerfulFamilyBaseVisual;
    FNSUnitAnimationSet EmptyAnimation;
    bool bPrimaryArtReady = false;
};
