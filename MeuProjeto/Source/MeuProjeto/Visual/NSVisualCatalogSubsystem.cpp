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
    const FLinearColor RoundTableBlue(0.16f, 0.38f, 0.86f, 1.0f);
    const FLinearColor RoundTableSilver(0.72f, 0.78f, 0.88f, 1.0f);
    const FLinearColor RoundTableGold(0.92f, 0.70f, 0.24f, 1.0f);
    // Poderosa Família compartilha o mesmo traço 2D de todas as facções;
    // vinho, verde e dourado mudam a identidade sem mudar a linguagem visual.
    const FLinearColor FamilyWine(0.48f, 0.10f, 0.16f, 1.0f);
    const FLinearColor FamilyBeige(0.78f, 0.65f, 0.46f, 1.0f);
    const FLinearColor FamilyGreen(0.12f, 0.34f, 0.22f, 1.0f);
    const FLinearColor FamilyGold(0.86f, 0.62f, 0.22f, 1.0f);
}

void UNSVisualCatalogSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
    Super::Initialize(Collection);

    FallbackTexture = CreateFallbackTexture();
    FallbackVisual = MakeRegion(FallbackTexture, 0, 0, 1, 1,
        FLinearColor(0.85f, 0.20f, 0.65f, 1.0f), true);

    PharaohArena = LoadTexture(TEXT("Art/Board/Arena_Pharaoh_V4.png"), TEXT("Arena_Pharaoh_V4"));
    SteamArena = LoadTexture(TEXT("Art/Board/Arena_Steam_V4.png"), TEXT("Arena_Steam_V4"));
    // Arte StyleLocked: aprovada contra a linguagem 2D comum do projeto antes
    // de entrar no catálogo. Nunca substituímos a versão anterior em silêncio.
    RoundTableArena = LoadTexture(TEXT("Art/Board/Arena_RoundTable_StyleLocked_V2.png"),
        TEXT("Arena_RoundTable_StyleLocked_V2"));
    PowerfulFamilyArena = LoadTexture(
        TEXT("Art/Board/PowerfulFamily/Arena_PowerfulFamily_StyleLocked_V2.png"),
        TEXT("Arena_PowerfulFamily_StyleLocked_V2"));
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
        TEXT("/Game/Art/Units/Flipbooks/Steam/Textures/T_Steam_UnitAnimation_StyleLocked_V4.T_Steam_UnitAnimation_StyleLocked_V4"),
        bUseLegacyAtlases ? TEXT("Art/Units/Steam/Units_Steam_Animation_V1.png")
            : TEXT("Art/Units/Steam/Units_Steam_Animation_StyleLocked_V4.png"),
        bUseLegacyAtlases ? TEXT("Units_Steam_Animation_V1")
            : TEXT("Units_Steam_Animation_StyleLocked_V4"), 4, 6);
    PharaohNewWarriorAnimations = LoadAnimationAtlas(
        TEXT("/Game/Art/Units/Flipbooks/Pharaoh/Textures/T_Pharaoh_NewWarriorAnimation.T_Pharaoh_NewWarriorAnimation"),
        TEXT("Art/Units/Pharaoh/Units_Pharaoh_NewWarriors_Isolated_V2.png"),
        TEXT("Units_Pharaoh_NewWarriors_Isolated_V2"), 4, 5);
    SteamNewWarriorAnimations = LoadAnimationAtlas(
        TEXT("/Game/Art/Units/Flipbooks/Steam/Textures/T_Steam_NewWarriorAnimation.T_Steam_NewWarriorAnimation"),
        TEXT("Art/Units/Steam/Units_Steam_NewWarriors_Isolated_V2.png"),
        TEXT("Units_Steam_NewWarriors_Isolated_V2"), 4, 5);
    RoundTableUnitAnimations = LoadAnimationAtlas(nullptr,
        TEXT("Art/Units/RoundTable/Units_RoundTable_Animation_StyleLocked_V3.png"),
        TEXT("Units_RoundTable_Animation_StyleLocked_V3"), 4, 6);
    RoundTableNewWarriorAnimations = LoadAnimationAtlas(nullptr,
        TEXT("Art/Units/RoundTable/Units_RoundTable_NewWarriors_StyleLocked_V3.png"),
        TEXT("Units_RoundTable_NewWarriors_StyleLocked_V3"), 4, 5);
    PowerfulFamilyRatAnimations = LoadAnimationAtlas(nullptr,
        TEXT("Art/Units/PowerfulFamily/Units_PowerfulFamily_Rats_Animation_StyleLocked_V2.png"),
        TEXT("Units_PowerfulFamily_Rats_Animation_StyleLocked_V2"), 4, 16);
    ValidateAndNormalizeSpriteAsset(PharaohUnits, TEXT("PharaohUnits"));
    ValidateAndNormalizeSpriteAsset(SteamUnits, TEXT("SteamUnits"));

    bPrimaryArtReady = PharaohArena && SteamArena && PharaohUnits && SteamUnits &&
        PharaohUnitAnimations && SteamUnitAnimations && PharaohNewWarriorAnimations &&
        SteamNewWarriorAnimations && RoundTableArena && RoundTableUnitAnimations &&
        RoundTableNewWarriorAnimations;
    bPrimaryArtReady &= PowerfulFamilyArena && PowerfulFamilyRatAnimations;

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

    // Távola Redonda: a primeira folha contém o Escudeiro + cinco guerreiros;
    // a segunda contém os cinco restantes. A carta e a unidade usam o mesmo
    // primeiro frame idle, por isso nunca há troca de identidade no deploy.
    AddAnimatedUnit(TEXT("unit_round_table_base_soldier"), RoundTableUnitAnimations, 0,
        NSVisualCatalog::RoundTableBlue);
    UnitVisuals.Add(TEXT("unit_round_table_base_soldier"), MakeRegion(RoundTableUnitAnimations,
        0, 0, 4, 6, NSVisualCatalog::RoundTableBlue));
    AddFlipbookSlots(TEXT("unit_round_table_base_soldier"), TEXT("RoundTable"));
    AssetSlots.Add(TEXT("unit_base_soldier_round_table"),
        AssetSlots.FindChecked(TEXT("unit_round_table_base_soldier")));
    UnitVisuals.Add(TEXT("unit_base_soldier_round_table"),
        UnitVisuals.FindChecked(TEXT("unit_round_table_base_soldier")));
    UnitAnimations.Add(TEXT("unit_base_soldier_round_table"),
        UnitAnimations.FindChecked(TEXT("unit_round_table_base_soldier")));

    const FName RoundTableFrontIds[] = {
        TEXT("round_table_king_arthur"), TEXT("round_table_sir_lancelot"),
        TEXT("round_table_merlin"), TEXT("round_table_sir_gawain"),
        TEXT("round_table_sir_galahad") };
    const FLinearColor RoundTableFrontAccents[] = {
        NSVisualCatalog::RoundTableGold, NSVisualCatalog::RoundTableBlue,
        FLinearColor(0.45f, 0.78f, 1.0f), FLinearColor(0.86f, 0.32f, 0.22f),
        NSVisualCatalog::RoundTableSilver };
    for (int32 Index = 0; Index < UE_ARRAY_COUNT(RoundTableFrontIds); ++Index)
    {
        UnitVisuals.Add(RoundTableFrontIds[Index], MakeRegion(RoundTableUnitAnimations,
            0, Index + 1, 4, 6, RoundTableFrontAccents[Index]));
        AddAnimatedUnit(RoundTableFrontIds[Index], RoundTableUnitAnimations,
            Index + 1, RoundTableFrontAccents[Index], 6);
        AddFlipbookSlots(RoundTableFrontIds[Index], TEXT("RoundTable"));
    }

    const FName RoundTableRearIds[] = {
        TEXT("round_table_sir_percival"), TEXT("round_table_avalon_witch"),
        TEXT("round_table_black_knight"), TEXT("round_table_royal_archer"),
        TEXT("round_table_table_guardian") };
    const FLinearColor RoundTableRearAccents[] = {
        FLinearColor(0.24f, 0.52f, 0.94f), FLinearColor(0.48f, 0.84f, 1.0f),
        FLinearColor(0.32f, 0.12f, 0.18f), NSVisualCatalog::RoundTableBlue,
        NSVisualCatalog::RoundTableSilver };
    for (int32 Index = 0; Index < UE_ARRAY_COUNT(RoundTableRearIds); ++Index)
    {
        UnitVisuals.Add(RoundTableRearIds[Index], MakeRegion(RoundTableNewWarriorAnimations,
            0, Index, 4, 5, RoundTableRearAccents[Index]));
        AddAnimatedUnit(RoundTableRearIds[Index], RoundTableNewWarriorAnimations,
            Index, RoundTableRearAccents[Index], 5);
        AddFlipbookSlots(RoundTableRearIds[Index], TEXT("RoundTable"));
    }

    // Máfia dos Ratos: um atlas canônico, com uma linha exclusiva por identidade.
    // Colunas: idle A, idle B, caminhada A e caminhada B. A carta e a unidade
    // compartilham o primeiro frame idle, sem aliases visuais entre personagens.
    const FName FamilyRatIds[] = {
        TEXT("unit_powerful_family_base_soldier"),
        TEXT("powerful_family_don"),
        TEXT("powerful_family_bodyguard"),
        TEXT("powerful_family_giant"),
        TEXT("powerful_family_caporegime"),
        TEXT("powerful_family_executor"),
        TEXT("powerful_family_alley_brawler"),
        TEXT("powerful_family_infiltrator"),
        TEXT("powerful_family_shadow_rat"),
        TEXT("powerful_family_professional_killer"),
        TEXT("powerful_family_medic"),
        TEXT("powerful_family_loan_shark"),
        TEXT("powerful_family_consigliere"),
        TEXT("powerful_family_gunslinger"),
        TEXT("powerful_family_shotgunner"),
        TEXT("powerful_family_dock_gunner") };
    const FLinearColor FamilyRatAccents[] = {
        NSVisualCatalog::FamilyWine,
        NSVisualCatalog::FamilyGold,
        FLinearColor(0.34f, 0.31f, 0.28f),
        FLinearColor(0.30f, 0.27f, 0.24f),
        NSVisualCatalog::FamilyWine,
        FLinearColor(0.68f, 0.18f, 0.14f),
        FLinearColor(0.72f, 0.32f, 0.18f),
        NSVisualCatalog::FamilyGreen,
        FLinearColor(0.26f, 0.22f, 0.34f),
        FLinearColor(0.38f, 0.14f, 0.18f),
        FLinearColor(0.52f, 0.76f, 0.52f),
        NSVisualCatalog::FamilyGold,
        NSVisualCatalog::FamilyGreen,
        FLinearColor(0.84f, 0.70f, 0.46f),
        FLinearColor(0.72f, 0.32f, 0.18f),
        FLinearColor(0.32f, 0.46f, 0.58f) };
    static_assert(UE_ARRAY_COUNT(FamilyRatIds) == UE_ARRAY_COUNT(FamilyRatAccents),
        "Every rat identity must have an accent");
    for (int32 Index = 0; Index < UE_ARRAY_COUNT(FamilyRatIds); ++Index)
    {
        UnitVisuals.Add(FamilyRatIds[Index], MakeRegion(PowerfulFamilyRatAnimations,
            0, Index, 4, 16, FamilyRatAccents[Index]));
        AddAnimatedUnit(FamilyRatIds[Index], PowerfulFamilyRatAnimations,
            Index, FamilyRatAccents[Index], 16);
        AddFlipbookSlots(FamilyRatIds[Index], TEXT("PowerfulFamily"));
    }

    // Cobertura transitória do elenco V2. Os IDs abaixo são novos e ainda
    // aguardam sua folha final StyleLocked; até ela existir, cada um usa uma
    // pose aprovada da PRÓPRIA facção. Isto impede fallback magenta, sprite
    // invisível e mistura entre facções durante playtests. O validador de
    // arte mantém esta lista visível como dívida técnica de produção.
    auto AliasFactionVisual = [this](const FName NewId, const FName ApprovedId)
    {
        if (UnitVisuals.Contains(NewId)) return;
        if (const FNSVisualRegion* Region = UnitVisuals.Find(ApprovedId)) UnitVisuals.Add(NewId, *Region);
        if (const FNSUnitAnimationSet* Animation = UnitAnimations.Find(ApprovedId)) UnitAnimations.Add(NewId, *Animation);
        if (const FNSVisualAssetSlots* Slots = AssetSlots.Find(ApprovedId)) AssetSlots.Add(NewId, *Slots);
    };
    const FName PharaohV2[] = { TEXT("pharaoh_nakhtu_aa"), TEXT("pharaoh_sobek_scale"),
        TEXT("pharaoh_necropolis_sentinel"), TEXT("pharaoh_medjay_warrior"), TEXT("pharaoh_tahtib_master"),
        TEXT("pharaoh_desert_champion"), TEXT("pharaoh_bastet_assassin"), TEXT("pharaoh_anubis_hunter"),
        TEXT("pharaoh_anubis_blade"), TEXT("pharaoh_amon_follower"), TEXT("pharaoh_heka_priest"),
        TEXT("pharaoh_embalmer"), TEXT("pharaoh_ra_archer"), TEXT("pharaoh_horus_eye"), TEXT("pharaoh_sun_priestess") };
    const FName PharaohApproved[] = { TEXT("pharaoh_medjay_guard"), TEXT("pharaoh_sobek_champion"),
        TEXT("pharaoh_anubis_spear"), TEXT("pharaoh_medjay_guard"), TEXT("pharaoh_desert_chariot"),
        TEXT("pharaoh_sekhmet_warrior"), TEXT("pharaoh_bastet_assassin"), TEXT("pharaoh_anubis_spear"),
        TEXT("pharaoh_anubis_spear"), TEXT("pharaoh_ra_priest"), TEXT("pharaoh_thoth_scribe"),
        TEXT("pharaoh_thoth_scribe"), TEXT("pharaoh_nile_archer"), TEXT("pharaoh_nile_archer"), TEXT("pharaoh_ra_priest") };
    const FName SteamV2[] = { TEXT("steam_armored_guard"), TEXT("steam_bastion_automaton"),
        TEXT("steam_coal_colossus"), TEXT("steam_boiler_worker"), TEXT("steam_pneumatic_hammer"),
        TEXT("steam_gear_duelist"), TEXT("steam_soot_saboteur"), TEXT("steam_pneumatic_agent"),
        TEXT("steam_coil_hunter"), TEXT("steam_tesla_engineer"), TEXT("steam_field_medic"),
        TEXT("steam_field_mechanic"), TEXT("steam_pressure_rifleman"), TEXT("steam_rail_gunner"), TEXT("steam_tesla_conductor") };
    const FName SteamApproved[] = { TEXT("steam_key_guard"), TEXT("steam_brass_automaton"),
        TEXT("steam_coal_colossus"), TEXT("steam_boiler_worker"), TEXT("steam_armored_welder"),
        TEXT("steam_armored_welder"), TEXT("steam_soot_saboteur"), TEXT("steam_soot_saboteur"),
        TEXT("steam_rail_gunner"), TEXT("steam_tesla_engineer"), TEXT("steam_field_medic"),
        TEXT("steam_field_medic"), TEXT("steam_pressure_rifleman"), TEXT("steam_rail_gunner"), TEXT("steam_tesla_engineer") };
    const FName RoundTableV2[] = { TEXT("round_table_guardian"), TEXT("round_table_iron_knight"),
        TEXT("round_table_grail_knight"), TEXT("round_table_sir_gawain"), TEXT("round_table_sir_lancelot"),
        TEXT("round_table_sir_percival"), TEXT("round_table_black_knight"), TEXT("round_table_avalon_hunter"),
        TEXT("round_table_mist_blade"), TEXT("round_table_grail_bearer"), TEXT("round_table_avalon_priestess"),
        TEXT("round_table_merlin"), TEXT("round_table_camelot_archer"), TEXT("round_table_royal_archer"), TEXT("round_table_avalon_mage") };
    const FName RoundTableApproved[] = { TEXT("round_table_table_guardian"), TEXT("round_table_sir_galahad"),
        TEXT("round_table_sir_galahad"), TEXT("round_table_sir_gawain"), TEXT("round_table_sir_lancelot"),
        TEXT("round_table_sir_percival"), TEXT("round_table_black_knight"), TEXT("round_table_royal_archer"),
        TEXT("round_table_sir_lancelot"), TEXT("round_table_sir_galahad"), TEXT("round_table_merlin"),
        TEXT("round_table_merlin"), TEXT("round_table_royal_archer"), TEXT("round_table_royal_archer"), TEXT("round_table_avalon_witch") };
    for (int32 Index = 0; Index < UE_ARRAY_COUNT(PharaohV2); ++Index) AliasFactionVisual(PharaohV2[Index], PharaohApproved[Index]);
    for (int32 Index = 0; Index < UE_ARRAY_COUNT(SteamV2); ++Index) AliasFactionVisual(SteamV2[Index], SteamApproved[Index]);
    for (int32 Index = 0; Index < UE_ARRAY_COUNT(RoundTableV2); ++Index) AliasFactionVisual(RoundTableV2[Index], RoundTableApproved[Index]);


    PharaohBaseVisual = PharaohArena
        ? FNSVisualRegion{PharaohArena, FVector2D(0.0f, 0.04f), FVector2D(0.29f, 0.90f),
            NSVisualCatalog::PharaohGold, false}
        : FallbackVisual;
    SteamBaseVisual = SteamArena
        ? FNSVisualRegion{SteamArena, FVector2D(0.0f, 0.03f), FVector2D(0.28f, 0.92f),
            NSVisualCatalog::SteamCyan, false}
        : FallbackVisual;
    RoundTableBaseVisual = RoundTableArena
        ? FNSVisualRegion{RoundTableArena, FVector2D(0.0f, 0.07f), FVector2D(0.30f, 0.87f),
            NSVisualCatalog::RoundTableBlue, false}
        : FallbackVisual;
    PowerfulFamilyBaseVisual = PowerfulFamilyArena
        ? FNSVisualRegion{PowerfulFamilyArena, FVector2D(0.0f, 0.06f), FVector2D(0.30f, 0.88f),
            NSVisualCatalog::FamilyWine, false}
        : FallbackVisual;

    UE_LOG(LogTemp, Display, TEXT("VISUAL_CATALOG_READY: PrimaryArt=%s Units=%d"),
        bPrimaryArtReady ? TEXT("true") : TEXT("false"), UnitVisuals.Num());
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
    // FImageUtils cria texturas transitorias com nomes genericos (Texture2D_N).
    // Preservar o identificador da fonte permite que validadores e logs provem
    // qual PNG alimentou cada regiao, em vez de apenas confirmar que ha pixels.
    if (!Texture->Rename(DebugName, this,
        REN_DontCreateRedirectors | REN_NonTransactional))
    {
        UE_LOG(LogTemp, Warning,
            TEXT("VISUAL_SOURCE_NAME_WARNING: Source=%s Texture=%s"),
            DebugName, *Texture->GetName());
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
    const bool bHasAssetObjectPath = AssetObjectPath && *AssetObjectPath;
    UTexture2D* Texture = bHasAssetObjectPath
        ? LoadObject<UTexture2D>(nullptr, AssetObjectPath) : nullptr;
    if (!IsAnimationAtlasUsable(Texture, Columns, Rows))
    {
        const int32 Width = Texture ? Texture->GetSizeX() : 0;
        const int32 Height = Texture ? Texture->GetSizeY() : 0;
        if (bHasAssetObjectPath)
        {
            UE_LOG(LogTemp, Warning,
                TEXT("SPRITE_ATLAS_REJECTED: Asset=%s Texture=%s Size=%dx%d Grid=%dx%d Reason=InvalidFrameResolution; loading source PNG"),
                DebugName, Texture ? *Texture->GetPathName() : TEXT("None"), Width, Height,
                Columns, Rows);
        }
        else
        {
            UE_LOG(LogTemp, Display,
                TEXT("SPRITE_ATLAS_SOURCE_LOAD: Asset=%s Grid=%dx%d"),
                DebugName, Columns, Rows);
        }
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
            : (Theme == ENSDeckTheme::RoundTable
                ? FName(TEXT("unit_base_soldier_round_table"))
                : (Theme == ENSDeckTheme::PowerfulFamily
                    ? FName(TEXT("unit_powerful_family_base_soldier"))
                    : FName(TEXT("unit_base_soldier_pharaoh"))));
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

const FNSUnitAnimationSet& UNSVisualCatalogSubsystem::GetUnitAnimation(
    const FName VisualId, const ENSDeckTheme Theme, const int32 Variant) const
{
    if (const FNSUnitAnimationSet* Found = UnitAnimations.Find(VisualId)) return *Found;
    if (VisualId == TEXT("unit_base_soldier"))
    {
        const FName Key = Theme == ENSDeckTheme::SteamAge
            ? FName(TEXT("unit_base_soldier_steam"))
            : (Theme == ENSDeckTheme::RoundTable
                ? FName(TEXT("unit_base_soldier_round_table"))
                : (Theme == ENSDeckTheme::PowerfulFamily
                    ? FName(TEXT("unit_powerful_family_base_soldier"))
                    : FName(TEXT("unit_base_soldier_pharaoh"))));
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
    switch (Theme)
    {
    case ENSDeckTheme::SteamAge: return SteamBaseVisual;
    case ENSDeckTheme::RoundTable: return RoundTableBaseVisual;
    case ENSDeckTheme::PowerfulFamily: return PowerfulFamilyBaseVisual;
    case ENSDeckTheme::LandsOfPharaoh:
    default: return PharaohBaseVisual;
    }
}

UTexture2D* UNSVisualCatalogSubsystem::GetArenaTexture(const ENSDeckTheme Theme) const
{
    UTexture2D* Texture = Theme == ENSDeckTheme::SteamAge ? SteamArena
        : (Theme == ENSDeckTheme::RoundTable ? RoundTableArena
            : (Theme == ENSDeckTheme::PowerfulFamily ? PowerfulFamilyArena : PharaohArena));
    return Texture ? Texture : FallbackTexture.Get();
}
