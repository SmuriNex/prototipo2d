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
    const FNSVisualRegion& GetPortraitVisual(FName VisualId, ENSDeckTheme Theme,
        int32 Variant = 1) const;
    const FNSVisualRegion& GetCardVisual(FName VisualId, ENSCardType Type,
        ENSDeckTheme Theme, int32 Variant = 1) const;
    const FNSVisualRegion& GetBaseVisual(ENSDeckTheme Theme) const;
    UTexture2D* GetArenaTexture(ENSDeckTheme Theme) const;
    const FNSVisualRegion& GetFallbackVisual() const { return FallbackVisual; }
    const FNSVisualAssetSlots& GetAssetSlots(FName VisualId,
        ENSDeckTheme Theme = ENSDeckTheme::LandsOfPharaoh, int32 Variant = 1) const;
    const FNSVisualPresentationProfile& GetPresentationProfile(FName VisualId,
        ENSDeckTheme Theme = ENSDeckTheme::LandsOfPharaoh, int32 Variant = 1) const;
    FName GetCanonicalVisualId(FName VisualId, ENSDeckTheme Theme,
        int32 Variant = 1) const;
    const TMap<FName, FName>& GetRegisteredVisualAliases() const { return VisualAliases; }
    const TMap<FName, FNSVisualPresentationProfile>& GetPresentationProfiles() const
    {
        return PresentationProfiles;
    }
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
    void EnsureCanonicalPresentation(FName Id);
    void RegisterVisualAlias(FName AliasId, FName CanonicalId,
        ENSVisualIdentityMode Mode, bool bSharedAppearanceAllowed);
    FName ResolveVisualId(FName VisualId, ENSDeckTheme Theme, int32 Variant,
        const TCHAR* Consumer) const;
    void RebuildPortraitCatalog();
    FNSVisualRegion MakePortraitRegion(const FNSVisualRegion& Source,
        const FNSVisualPresentationProfile& Profile) const;
    void LogFallbackOnce(const TCHAR* Consumer, FName VisualId,
        ENSDeckTheme Theme, int32 Variant) const;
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

    // Linhas individuais StyleLocked do elenco Faraó Parte 2. Cada textura é
    // mantida pelo catálogo durante toda a partida para que carta, fantasma,
    // tabuleiro e inspeção recortem os mesmos quatro quadros RGBA.
    UPROPERTY(Transient)
    TMap<FName, TObjectPtr<UTexture2D>> PharaohPart2Animations;

    UPROPERTY(Transient)
    TObjectPtr<UTexture2D> SteamNewWarriorAnimations;

    UPROPERTY(Transient)
    TObjectPtr<UTexture2D> RoundTableUnitAnimations;

    UPROPERTY(Transient)
    TObjectPtr<UTexture2D> RoundTableNewWarriorAnimations;

    UPROPERTY(Transient)
    TObjectPtr<UTexture2D> PowerfulFamilyRatAnimations;

    UPROPERTY(Transient)
    TObjectPtr<UTexture2D> FallbackTexture;

    UPROPERTY(Transient)
    TMap<FName, FNSVisualRegion> UnitVisuals;

    UPROPERTY(Transient)
    TMap<FName, FNSUnitAnimationSet> UnitAnimations;

    UPROPERTY(Transient)
    TMap<FName, FNSVisualRegion> PortraitVisuals;

    UPROPERTY(Transient)
    TMap<FName, FNSVisualAssetSlots> AssetSlots;

    UPROPERTY(Transient)
    TMap<FName, FName> VisualAliases;

    UPROPERTY(Transient)
    TMap<FName, FNSVisualPresentationProfile> PresentationProfiles;

    FNSVisualRegion FallbackVisual;
    FNSVisualRegion PharaohBaseVisual;
    FNSVisualRegion SteamBaseVisual;
    FNSVisualRegion RoundTableBaseVisual;
    FNSVisualRegion PowerfulFamilyBaseVisual;
    FNSUnitAnimationSet EmptyAnimation;
    FNSVisualPresentationProfile FallbackPresentation;
    mutable TSet<FName> LoggedAliasResolutions;
    mutable TSet<FString> LoggedFallbacks;
    bool bPrimaryArtReady = false;
};
