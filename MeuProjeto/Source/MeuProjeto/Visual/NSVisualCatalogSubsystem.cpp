#include "Visual/NSVisualCatalogSubsystem.h"

#include "Engine/Texture2D.h"
#include "TextureResource.h"
#include "ImageUtils.h"
#include "Misc/Paths.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "PaperFlipbook.h"

namespace NSVisualCatalog
{
    const FLinearColor PharaohGold(0.96f, 0.67f, 0.16f, 1.0f);
    const FLinearColor PharaohBlue(0.12f, 0.72f, 0.78f, 1.0f);
    const FLinearColor SteamCopper(0.72f, 0.36f, 0.14f, 1.0f);
    const FLinearColor SteamCyan(0.18f, 0.78f, 0.90f, 1.0f);
}

void UNSVisualCatalogSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
    Super::Initialize(Collection);

    FallbackTexture = CreateFallbackTexture();
    FallbackVisual = MakeRegion(FallbackTexture, 0, 0, 1, 1,
        FLinearColor(0.85f, 0.20f, 0.65f, 1.0f), true);

    PharaohArena = LoadTexture(TEXT("Art/Board/Arena_Pharaoh_V4.png"), TEXT("Arena_Pharaoh_V4"));
    SteamArena = LoadTexture(TEXT("Art/Board/Arena_Steam_V4.png"), TEXT("Arena_Steam_V4"));
    PharaohUnits = LoadTexture(TEXT("Art/Units/Units_Pharaoh.png"), TEXT("Units_Pharaoh"));
    SteamUnits = LoadTexture(TEXT("Art/Units/Units_Steam.png"), TEXT("Units_Steam"));
    const bool bUseLegacyAtlases = FParse::Param(FCommandLine::Get(),
        TEXT("SpriteArtifactUseLegacyAtlases"));
    // Alguns .uasset de atlas podem apontar para uma textura-placeholder 32x32.
    // Uma grade 4x5/4x6 sobre esse placeholder recorta apenas pedaços de pixel e
    // parece um sprite corrompido. A fonte PNG e usada automaticamente se o asset
    // importado nao possuir celulas de animacao reais.
    PharaohUnitAnimations = LoadAnimationAtlas(bUseLegacyAtlases ? nullptr :
        TEXT("/Game/Art/Units/Flipbooks/Pharaoh/Textures/T_Pharaoh_UnitAnimation.T_Pharaoh_UnitAnimation"),
        bUseLegacyAtlases ? TEXT("Art/Units/Pharaoh/Units_Pharaoh_Animation_V1.png")
            : TEXT("Art/Units/Pharaoh/Units_Pharaoh_Animation_Isolated_V2.png"),
        bUseLegacyAtlases ? TEXT("Units_Pharaoh_Animation_V1")
            : TEXT("Units_Pharaoh_Animation_Isolated_V2"), 4, 6);
    SteamUnitAnimations = LoadAnimationAtlas(bUseLegacyAtlases ? nullptr :
        TEXT("/Game/Art/Units/Flipbooks/Steam/Textures/T_Steam_UnitAnimation.T_Steam_UnitAnimation"),
        bUseLegacyAtlases ? TEXT("Art/Units/Steam/Units_Steam_Animation_V1.png")
            : TEXT("Art/Units/Steam/Units_Steam_Animation_Isolated_V2.png"),
        bUseLegacyAtlases ? TEXT("Units_Steam_Animation_V1")
            : TEXT("Units_Steam_Animation_Isolated_V2"), 4, 6);
    PharaohNewWarriorAnimations = LoadAnimationAtlas(
        TEXT("/Game/Art/Units/Flipbooks/Pharaoh/Textures/T_Pharaoh_NewWarriorAnimation.T_Pharaoh_NewWarriorAnimation"),
        TEXT("Art/Units/Pharaoh/Units_Pharaoh_NewWarriors_Isolated_V2.png"),
        TEXT("Units_Pharaoh_NewWarriors_Isolated_V2"), 4, 5);
    SteamNewWarriorAnimations = LoadAnimationAtlas(
        TEXT("/Game/Art/Units/Flipbooks/Steam/Textures/T_Steam_NewWarriorAnimation.T_Steam_NewWarriorAnimation"),
        TEXT("Art/Units/Steam/Units_Steam_NewWarriors_Isolated_V2.png"),
        TEXT("Units_Steam_NewWarriors_Isolated_V2"), 4, 5);
    FieldAtlas = LoadTexture(bUseLegacyAtlases ? TEXT("Art/Fields/Fields_All.png")
        : TEXT("Art/Fields/Fields_All_Isolated_V2.png"),
        bUseLegacyAtlases ? TEXT("Fields_All") : TEXT("Fields_All_Isolated_V2"));
    ValidateAndNormalizeSpriteAsset(PharaohUnits, TEXT("PharaohUnits"));
    ValidateAndNormalizeSpriteAsset(SteamUnits, TEXT("SteamUnits"));
    ValidateAndNormalizeSpriteAsset(FieldAtlas, TEXT("FieldAtlas"));

    bPrimaryArtReady = PharaohArena && SteamArena && PharaohUnits && SteamUnits && FieldAtlas &&
        PharaohUnitAnimations && SteamUnitAnimations && PharaohNewWarriorAnimations &&
        SteamNewWarriorAnimations;

    AddUnit(TEXT("unit_base_soldier_pharaoh"), PharaohUnits, 0, 0, NSVisualCatalog::PharaohBlue);
    AddUnit(TEXT("unit_pharaoh_base_soldier"), PharaohUnits, 0, 0, NSVisualCatalog::PharaohBlue);
    AddUnit(TEXT("pharaoh_bastet_assassin"), PharaohUnits, 1, 0, FLinearColor(0.30f, 0.22f, 0.36f));
    AddUnit(TEXT("pharaoh_medjay_guard"), PharaohUnits, 2, 0, NSVisualCatalog::PharaohGold);
    AddUnit(TEXT("pharaoh_nile_archer"), PharaohUnits, 0, 1, FLinearColor(0.28f, 0.68f, 0.42f));
    AddUnit(TEXT("pharaoh_ra_priest"), PharaohUnits, 1, 1, FLinearColor(1.0f, 0.74f, 0.18f));
    AddUnit(TEXT("pharaoh_desert_chariot"), PharaohUnits, 2, 1, FLinearColor(0.17f, 0.48f, 0.72f));
    AddAnimatedUnit(TEXT("unit_base_soldier_pharaoh"), PharaohUnitAnimations, 0, NSVisualCatalog::PharaohBlue);
    AddAnimatedUnit(TEXT("unit_pharaoh_base_soldier"), PharaohUnitAnimations, 0, NSVisualCatalog::PharaohBlue);
    AddAnimatedUnit(TEXT("pharaoh_bastet_assassin"), PharaohUnitAnimations, 1, FLinearColor(0.30f, 0.22f, 0.36f));
    AddAnimatedUnit(TEXT("pharaoh_medjay_guard"), PharaohUnitAnimations, 2, NSVisualCatalog::PharaohGold);
    AddAnimatedUnit(TEXT("pharaoh_nile_archer"), PharaohUnitAnimations, 3, FLinearColor(0.28f, 0.68f, 0.42f));
    AddAnimatedUnit(TEXT("pharaoh_ra_priest"), PharaohUnitAnimations, 4, FLinearColor(1.0f, 0.74f, 0.18f));
    AddAnimatedUnit(TEXT("pharaoh_desert_chariot"), PharaohUnitAnimations, 5, FLinearColor(0.17f, 0.48f, 0.72f));
    AddFlipbookSlots(TEXT("unit_base_soldier_pharaoh"), TEXT("Pharaoh"));
    AssetSlots.Add(TEXT("unit_pharaoh_base_soldier"), AssetSlots.FindChecked(TEXT("unit_base_soldier_pharaoh")));
    AddFlipbookSlots(TEXT("pharaoh_bastet_assassin"), TEXT("Pharaoh"));
    AddFlipbookSlots(TEXT("pharaoh_medjay_guard"), TEXT("Pharaoh"));
    AddFlipbookSlots(TEXT("pharaoh_nile_archer"), TEXT("Pharaoh"));
    AddFlipbookSlots(TEXT("pharaoh_ra_priest"), TEXT("Pharaoh"));
    AddFlipbookSlots(TEXT("pharaoh_desert_chariot"), TEXT("Pharaoh"));
    const FName PharaohNewIds[] = { TEXT("pharaoh_sekhmet_warrior"),
        TEXT("pharaoh_anubis_spear"), TEXT("pharaoh_thoth_scribe"),
        TEXT("pharaoh_khepri_scarab"), TEXT("pharaoh_sobek_champion") };
    const FLinearColor PharaohNewAccents[] = {
        FLinearColor(0.92f, 0.49f, 0.12f), FLinearColor(0.28f, 0.32f, 0.38f),
        FLinearColor(0.96f, 0.88f, 0.62f), FLinearColor(0.10f, 0.58f, 0.68f),
        FLinearColor(0.28f, 0.56f, 0.24f) };
    for (int32 Index = 0; Index < 5; ++Index)
    {
        UnitVisuals.Add(PharaohNewIds[Index], MakeRegion(PharaohNewWarriorAnimations,
            0, Index, 4, 5, PharaohNewAccents[Index]));
        AddAnimatedUnit(PharaohNewIds[Index], PharaohNewWarriorAnimations,
            Index, PharaohNewAccents[Index], 5);
        AddFlipbookSlots(PharaohNewIds[Index], TEXT("Pharaoh"));
    }

    AddUnit(TEXT("unit_base_soldier_steam"), SteamUnits, 0, 0, NSVisualCatalog::SteamCyan);
    AddUnit(TEXT("unit_steam_base_soldier"), SteamUnits, 0, 0, NSVisualCatalog::SteamCyan);
    AddUnit(TEXT("steam_boiler_worker"), SteamUnits, 0, 0, NSVisualCatalog::SteamCopper);
    AddUnit(TEXT("steam_key_guard"), SteamUnits, 2, 0, FLinearColor(0.55f, 0.58f, 0.62f));
    AddUnit(TEXT("steam_pressure_rifleman"), SteamUnits, 0, 1, NSVisualCatalog::SteamCyan);
    AddUnit(TEXT("steam_armored_welder"), SteamUnits, 2, 1, FLinearColor(0.95f, 0.46f, 0.16f));
    AddUnit(TEXT("steam_coal_colossus"), SteamUnits, 2, 0, FLinearColor(0.72f, 0.22f, 0.12f));
    AddAnimatedUnit(TEXT("unit_base_soldier_steam"), SteamUnitAnimations, 0, NSVisualCatalog::SteamCyan);
    AddAnimatedUnit(TEXT("unit_steam_base_soldier"), SteamUnitAnimations, 0, NSVisualCatalog::SteamCyan);
    AddAnimatedUnit(TEXT("steam_boiler_worker"), SteamUnitAnimations, 1, NSVisualCatalog::SteamCopper);
    AddAnimatedUnit(TEXT("steam_key_guard"), SteamUnitAnimations, 2, FLinearColor(0.55f, 0.58f, 0.62f));
    AddAnimatedUnit(TEXT("steam_pressure_rifleman"), SteamUnitAnimations, 3, NSVisualCatalog::SteamCyan);
    AddAnimatedUnit(TEXT("steam_armored_welder"), SteamUnitAnimations, 5, FLinearColor(0.95f, 0.46f, 0.16f));
    AddAnimatedUnit(TEXT("steam_coal_colossus"), SteamUnitAnimations, 4, FLinearColor(0.72f, 0.22f, 0.12f));
    AddFlipbookSlots(TEXT("unit_base_soldier_steam"), TEXT("Steam"));
    AssetSlots.Add(TEXT("unit_steam_base_soldier"), AssetSlots.FindChecked(TEXT("unit_base_soldier_steam")));
    AddFlipbookSlots(TEXT("steam_boiler_worker"), TEXT("Steam"));
    AddFlipbookSlots(TEXT("steam_key_guard"), TEXT("Steam"));
    AddFlipbookSlots(TEXT("steam_pressure_rifleman"), TEXT("Steam"));
    AddFlipbookSlots(TEXT("steam_coal_colossus"), TEXT("Steam"));
    AddFlipbookSlots(TEXT("steam_armored_welder"), TEXT("Steam"));
    const FName SteamNewIds[] = { TEXT("steam_soot_saboteur"),
        TEXT("steam_brass_automaton"), TEXT("steam_tesla_engineer"),
        TEXT("steam_rail_gunner"), TEXT("steam_field_medic") };
    const FLinearColor SteamNewAccents[] = {
        FLinearColor(0.40f, 0.22f, 0.16f), FLinearColor(0.76f, 0.42f, 0.14f),
        FLinearColor(0.14f, 0.82f, 0.92f), FLinearColor(0.44f, 0.48f, 0.52f),
        FLinearColor(0.20f, 0.76f, 0.78f) };
    for (int32 Index = 0; Index < 5; ++Index)
    {
        UnitVisuals.Add(SteamNewIds[Index], MakeRegion(SteamNewWarriorAnimations,
            0, Index, 4, 5, SteamNewAccents[Index]));
        AddAnimatedUnit(SteamNewIds[Index], SteamNewWarriorAnimations,
            Index, SteamNewAccents[Index], 5);
        AddFlipbookSlots(SteamNewIds[Index], TEXT("Steam"));
    }

    AddField(TEXT("pharaoh_locust_plague"), 0, 0, NSVisualCatalog::PharaohGold);
    AddField(TEXT("pharaoh_quicksand"), 1, 0, NSVisualCatalog::PharaohBlue);
    AddField(TEXT("pharaoh_hieroglyph_pillar"), 2, 0, NSVisualCatalog::PharaohGold);
    AddField(TEXT("pharaoh_guardian_statue"), 3, 0, NSVisualCatalog::PharaohBlue);
    AddField(TEXT("steam_tesla_tower"), 0, 1, NSVisualCatalog::SteamCyan);
    AddField(TEXT("steam_mortar"), 1, 1, NSVisualCatalog::SteamCopper);
    AddField(TEXT("steam_giant_electromagnet"), 2, 1, NSVisualCatalog::SteamCyan);
    AddField(TEXT("steam_rail_cannon"), 3, 1, FLinearColor(0.92f, 0.40f, 0.14f));

    PharaohBaseVisual = PharaohArena
        ? FNSVisualRegion{PharaohArena, FVector2D(0.0f, 0.04f), FVector2D(0.29f, 0.90f),
            NSVisualCatalog::PharaohGold, false}
        : FallbackVisual;
    SteamBaseVisual = SteamArena
        ? FNSVisualRegion{SteamArena, FVector2D(0.0f, 0.03f), FVector2D(0.28f, 0.92f),
            NSVisualCatalog::SteamCyan, false}
        : FallbackVisual;

    UE_LOG(LogTemp, Display, TEXT("VISUAL_CATALOG_READY: PrimaryArt=%s Units=%d Fields=%d"),
        bPrimaryArtReady ? TEXT("true") : TEXT("false"), UnitVisuals.Num(), FieldVisuals.Num());
}

bool UNSVisualCatalogSubsystem::ValidateAndNormalizeSpriteAsset(UTexture2D* Texture,
    const TCHAR* DebugName)
{
    if (!Texture || Texture->GetSizeX() <= 0 || Texture->GetSizeY() <= 0)
    {
        UE_LOG(LogTemp, Error, TEXT("SPRITE_NORMALIZE_FAILED: Asset=%s TextureOrSizeInvalid"), DebugName);
        return false;
    }
    Texture->AddressX = TA_Clamp;
    Texture->AddressY = TA_Clamp;
    Texture->Filter = TF_Nearest;
    Texture->NeverStream = true;
#if WITH_EDITORONLY_DATA
    Texture->MipGenSettings = TMGS_NoMipmaps;
    Texture->LODGroup = TEXTUREGROUP_Pixels2D;
#endif
    Texture->UpdateResource();
    UE_LOG(LogTemp, Display,
        TEXT("SPRITE_NORMALIZE_SUCCESS: Asset=%s Texture=%s Size=%dx%d Filter=Nearest Address=Clamp Mips=Disabled Streaming=false"),
        DebugName, *Texture->GetName(), Texture->GetSizeX(), Texture->GetSizeY());
    return true;
}

bool UNSVisualCatalogSubsystem::IsAnimationAtlasUsable(const UTexture2D* Texture,
    const int32 Columns, const int32 Rows)
{
    constexpr int32 MinFramePixels = 64;
    if (!Texture || Columns <= 0 || Rows <= 0) return false;
    const int32 Width = Texture->GetSizeX();
    const int32 Height = Texture->GetSizeY();
    return Width > 0 && Height > 0 && Width % Columns == 0 && Height % Rows == 0 &&
        Width / Columns >= MinFramePixels && Height / Rows >= MinFramePixels;
}

UTexture2D* UNSVisualCatalogSubsystem::LoadTexture(const FString& RelativePath, const TCHAR* DebugName)
{
    const FString FullPath = FPaths::Combine(FPaths::ProjectContentDir(), RelativePath);
    UTexture2D* Texture = FImageUtils::ImportFileAsTexture2D(FullPath);
    if (!Texture)
    {
        UE_LOG(LogTemp, Warning, TEXT("VISUAL_ASSET_MISSING: %s Path=%s; using fallback"),
            DebugName, *FullPath);
        return nullptr;
    }
    Texture->Filter = TF_Bilinear;
    Texture->SRGB = true;
    Texture->NeverStream = true;
    Texture->UpdateResource();
    return Texture;
}

UTexture2D* UNSVisualCatalogSubsystem::LoadAnimationAtlas(const TCHAR* AssetObjectPath,
    const FString& SourcePath, const TCHAR* DebugName, const int32 Columns, const int32 Rows)
{
    UTexture2D* Texture = AssetObjectPath && *AssetObjectPath
        ? LoadObject<UTexture2D>(nullptr, AssetObjectPath) : nullptr;
    if (!IsAnimationAtlasUsable(Texture, Columns, Rows))
    {
        const int32 Width = Texture ? Texture->GetSizeX() : 0;
        const int32 Height = Texture ? Texture->GetSizeY() : 0;
        UE_LOG(LogTemp, Warning,
            TEXT("SPRITE_ATLAS_REJECTED: Asset=%s Texture=%s Size=%dx%d Grid=%dx%d Reason=InvalidFrameResolution; loading source PNG"),
            DebugName, Texture ? *Texture->GetPathName() : TEXT("None"), Width, Height,
            Columns, Rows);
        Texture = LoadTexture(SourcePath, DebugName);
    }
    if (!IsAnimationAtlasUsable(Texture, Columns, Rows))
    {
        const int32 Width = Texture ? Texture->GetSizeX() : 0;
        const int32 Height = Texture ? Texture->GetSizeY() : 0;
        UE_LOG(LogTemp, Error,
            TEXT("SPRITE_ATLAS_INVALID: Asset=%s Texture=%s Size=%dx%d Grid=%dx%d MinFrame=64"),
            DebugName, Texture ? *Texture->GetPathName() : TEXT("None"), Width, Height,
            Columns, Rows);
        return nullptr;
    }
    ValidateAndNormalizeSpriteAsset(Texture, DebugName);
    UE_LOG(LogTemp, Display,
        TEXT("SPRITE_ATLAS_READY: Asset=%s Texture=%s Size=%dx%d Grid=%dx%d Cell=%dx%d"),
        DebugName, *Texture->GetPathName(), Texture->GetSizeX(), Texture->GetSizeY(),
        Columns, Rows, Texture->GetSizeX() / Columns, Texture->GetSizeY() / Rows);
    return Texture;
}

UTexture2D* UNSVisualCatalogSubsystem::CreateFallbackTexture()
{
    constexpr int32 Size = 64;
    UTexture2D* Texture = UTexture2D::CreateTransient(Size, Size, PF_B8G8R8A8,
        TEXT("NS_VisualFallback"));
    if (!Texture || !Texture->GetPlatformData() || Texture->GetPlatformData()->Mips.IsEmpty())
    {
        return Texture;
    }
    FTexture2DMipMap& Mip = Texture->GetPlatformData()->Mips[0];
    FColor* Pixels = static_cast<FColor*>(Mip.BulkData.Lock(LOCK_READ_WRITE));
    for (int32 Y = 0; Y < Size; ++Y)
    {
        for (int32 X = 0; X < Size; ++X)
        {
            const bool bAlternate = ((X / 8) + (Y / 8)) % 2 == 0;
            Pixels[Y * Size + X] = bAlternate
                ? FColor(220, 35, 160, 255)
                : FColor(35, 20, 45, 255);
        }
    }
    Mip.BulkData.Unlock();
    Texture->Filter = TF_Nearest;
    Texture->NeverStream = true;
    Texture->UpdateResource();
    return Texture;
}

void UNSVisualCatalogSubsystem::AddUnit(const FName Id, UTexture2D* Texture,
    const int32 Column, const int32 Row, const FLinearColor& Accent)
{
    UnitVisuals.Add(Id, Texture
        ? MakeRegion(Texture, Column, Row, 3, 2, Accent)
        : FallbackVisual);
}

void UNSVisualCatalogSubsystem::AddField(const FName Id, const int32 Column,
    const int32 Row, const FLinearColor& Accent)
{
    FieldVisuals.Add(Id, FieldAtlas
        ? MakeRegion(FieldAtlas, Column, Row, 4, 2, Accent)
        : FallbackVisual);
}

void UNSVisualCatalogSubsystem::AddAnimatedUnit(const FName Id, UTexture2D* Texture,
    const int32 Row, const FLinearColor& Accent, const int32 TotalRows)
{
    if (!Texture) return;
    FNSUnitAnimationSet Set;
    Set.IdleFrames.Add(MakeRegion(Texture, 0, Row, 4, TotalRows, Accent));
    Set.IdleFrames.Add(MakeRegion(Texture, 1, Row, 4, TotalRows, Accent));
    Set.WalkFrames.Add(MakeRegion(Texture, 2, Row, 4, TotalRows, Accent));
    Set.WalkFrames.Add(MakeRegion(Texture, 3, Row, 4, TotalRows, Accent));
    UnitAnimations.Add(Id, MoveTemp(Set));
}

void UNSVisualCatalogSubsystem::AddFlipbookSlots(const FName Id, const TCHAR* FactionFolder)
{
    const FString IdString = Id.ToString();
    const FString Root = FString::Printf(TEXT("/Game/Art/Units/Flipbooks/%s/%s"),
        FactionFolder, *IdString);
    FNSVisualAssetSlots Slots;
    Slots.Idle = TSoftObjectPtr<UPaperFlipbook>(FSoftObjectPath(FString::Printf(
        TEXT("%s/FB_%s_Idle.FB_%s_Idle"), *Root, *IdString, *IdString)));
    Slots.Walk = TSoftObjectPtr<UPaperFlipbook>(FSoftObjectPath(FString::Printf(
        TEXT("%s/FB_%s_Walk.FB_%s_Walk"), *Root, *IdString, *IdString)));
    AssetSlots.Add(Id, MoveTemp(Slots));
}

FNSVisualRegion UNSVisualCatalogSubsystem::MakeRegion(UTexture2D* Texture,
    const int32 Column, const int32 Row, const int32 Columns, const int32 Rows,
    const FLinearColor& Accent, const bool bFallback)
{
    FNSVisualRegion Result;
    Result.Texture = Texture;
    Result.UVMin = FVector2D(static_cast<float>(Column) / Columns,
        static_cast<float>(Row) / Rows);
    Result.UVMax = FVector2D(static_cast<float>(Column + 1) / Columns,
        static_cast<float>(Row + 1) / Rows);
    Result.Accent = Accent;
    Result.bFallback = bFallback;
    return Result;
}

const FNSVisualRegion& UNSVisualCatalogSubsystem::GetUnitVisual(const FName VisualId,
    const ENSDeckTheme Theme, const int32 Variant) const
{
    if (const FNSVisualRegion* Found = UnitVisuals.Find(VisualId)) return *Found;
    if (VisualId == TEXT("unit_base_soldier"))
    {
        const FName Key = Theme == ENSDeckTheme::SteamAge
            ? FName(TEXT("unit_base_soldier_steam"))
            : FName(TEXT("unit_base_soldier_pharaoh"));
        if (const FNSVisualRegion* Found = UnitVisuals.Find(Key)) return *Found;
    }
    if (VisualId.ToString().StartsWith(TEXT("unit_enemy_")))
    {
        static const FName EnemyKeys[] = {
            TEXT("steam_boiler_worker"), TEXT("steam_armored_welder"), TEXT("steam_key_guard"),
            TEXT("steam_coal_colossus"), TEXT("steam_pressure_rifleman")};
        if (const FNSVisualRegion* Found = UnitVisuals.Find(
            EnemyKeys[FMath::Clamp(Variant - 1, 0, 4)])) return *Found;
    }
    UE_LOG(LogTemp, Warning, TEXT("VISUAL_ID_FALLBACK: Unit=%s Theme=%d Variant=%d"),
        *VisualId.ToString(), static_cast<int32>(Theme), Variant);
    return FallbackVisual;
}

const FNSVisualRegion& UNSVisualCatalogSubsystem::GetFieldVisual(const FName VisualId) const
{
    if (const FNSVisualRegion* Found = FieldVisuals.Find(VisualId)) return *Found;
    UE_LOG(LogTemp, Warning, TEXT("VISUAL_ID_FALLBACK: Field=%s"), *VisualId.ToString());
    return FallbackVisual;
}

const FNSUnitAnimationSet& UNSVisualCatalogSubsystem::GetUnitAnimation(
    const FName VisualId, const ENSDeckTheme Theme, const int32 Variant) const
{
    if (const FNSUnitAnimationSet* Found = UnitAnimations.Find(VisualId)) return *Found;
    if (VisualId == TEXT("unit_base_soldier"))
    {
        const FName Key = Theme == ENSDeckTheme::SteamAge
            ? FName(TEXT("unit_base_soldier_steam"))
            : FName(TEXT("unit_base_soldier_pharaoh"));
        if (const FNSUnitAnimationSet* Found = UnitAnimations.Find(Key)) return *Found;
    }
    if (VisualId.ToString().StartsWith(TEXT("unit_enemy_")))
    {
        static const FName EnemyKeys[] = {
            TEXT("steam_boiler_worker"), TEXT("steam_armored_welder"), TEXT("steam_key_guard"),
            TEXT("steam_coal_colossus"), TEXT("steam_pressure_rifleman")};
        if (const FNSUnitAnimationSet* Found = UnitAnimations.Find(
            EnemyKeys[FMath::Clamp(Variant - 1, 0, 4)])) return *Found;
    }
    return EmptyAnimation;
}

const FNSVisualAssetSlots& UNSVisualCatalogSubsystem::GetAssetSlots(const FName VisualId) const
{
    if (const FNSVisualAssetSlots* Found = AssetSlots.Find(VisualId)) return *Found;
    static const FNSVisualAssetSlots EmptySlots;
    return EmptySlots;
}

const FNSVisualRegion& UNSVisualCatalogSubsystem::GetCardVisual(const FName VisualId,
    const ENSCardType Type, const ENSDeckTheme Theme, const int32 Variant) const
{
    if (Type == ENSCardType::Field) return GetFieldVisual(VisualId);
    // A carta precisa mostrar exatamente o mesmo personagem que sera instanciado no
    // tabuleiro. Para guerreiros, a primeira pose idle e a fonte canonica: ela e
    // tambem a primeira imagem vista pela unidade antes de entrar em combate.
    if (Type == ENSCardType::Warrior)
    {
        const FNSUnitAnimationSet& Animation = GetUnitAnimation(VisualId, Theme, Variant);
        if (Animation.IdleFrames.IsValidIndex(0) && Animation.IdleFrames[0].IsValid())
            return Animation.IdleFrames[0];
        return GetUnitVisual(VisualId, Theme, Variant);
    }
    return FallbackVisual;
}

const FNSVisualRegion& UNSVisualCatalogSubsystem::GetBaseVisual(const ENSDeckTheme Theme) const
{
    return Theme == ENSDeckTheme::SteamAge ? SteamBaseVisual : PharaohBaseVisual;
}

UTexture2D* UNSVisualCatalogSubsystem::GetArenaTexture(const ENSDeckTheme Theme) const
{
    UTexture2D* Texture = Theme == ENSDeckTheme::SteamAge ? SteamArena : PharaohArena;
    return Texture ? Texture : FallbackTexture.Get();
}
