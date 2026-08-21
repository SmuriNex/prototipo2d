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
    FallbackPresentation.VisualId = TEXT("invalid_visual_fallback");
    FallbackPresentation.CanonicalVisualId = FallbackPresentation.VisualId;
    FallbackPresentation.IdentityMode = ENSVisualIdentityMode::RuntimeFallback;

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
    AddUnit(TEXT("pharaoh_bastet_assassin"), PharaohUnits, 1, 0, FLinearColor(0.30f, 0.22f, 0.36f));
    AddUnit(TEXT("pharaoh_medjay_guard"), PharaohUnits, 2, 0, NSVisualCatalog::PharaohGold);
    AddUnit(TEXT("pharaoh_nile_archer"), PharaohUnits, 0, 1, FLinearColor(0.28f, 0.68f, 0.42f));
    AddUnit(TEXT("pharaoh_ra_priest"), PharaohUnits, 1, 1, FLinearColor(1.0f, 0.74f, 0.18f));
    AddUnit(TEXT("pharaoh_desert_chariot"), PharaohUnits, 2, 1, FLinearColor(0.17f, 0.48f, 0.72f));
    AddAnimatedUnit(TEXT("unit_base_soldier_pharaoh"), PharaohUnitAnimations, 0, NSVisualCatalog::PharaohBlue);
    AddAnimatedUnit(TEXT("pharaoh_bastet_assassin"), PharaohUnitAnimations, 1, FLinearColor(0.30f, 0.22f, 0.36f));
    AddAnimatedUnit(TEXT("pharaoh_medjay_guard"), PharaohUnitAnimations, 2, NSVisualCatalog::PharaohGold);
    AddAnimatedUnit(TEXT("pharaoh_nile_archer"), PharaohUnitAnimations, 3, FLinearColor(0.28f, 0.68f, 0.42f));
    AddAnimatedUnit(TEXT("pharaoh_ra_priest"), PharaohUnitAnimations, 4, FLinearColor(1.0f, 0.74f, 0.18f));
    AddAnimatedUnit(TEXT("pharaoh_desert_chariot"), PharaohUnitAnimations, 5, FLinearColor(0.17f, 0.48f, 0.72f));
    AddFlipbookSlots(TEXT("unit_base_soldier_pharaoh"), TEXT("Pharaoh"));
    RegisterVisualAlias(TEXT("unit_pharaoh_base_soldier"),
        TEXT("unit_base_soldier_pharaoh"), ENSVisualIdentityMode::ApprovedShared, true);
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

    // Parte 2 Faraó: estas são linhas individuais 4x1 aprovadas pela
    // auditoria. Elas são carregadas diretamente do conteúdo versionado, nunca
    // do lote consolidado rejeitado por anatomia/equipamento.
    // Registrar antes das coberturas temporárias abaixo faz cada VisualId
    // resolver para si próprio em Carta -> Fantasma -> Tabuleiro -> Inspeção.
    struct FPharaohPart2Candidate
    {
        FName VisualId;
        const TCHAR* ContentPath;
        const TCHAR* TextureName;
        FLinearColor Accent;
    };
    const FPharaohPart2Candidate PharaohPart2Candidates[] = {
        { TEXT("pharaoh_sobek_scale"),
            TEXT("Art/Units/Pharaoh/Part2_Rework/pharaoh_sobek_scale_AnimationRow_StyleLocked_V1.png"),
            TEXT("pharaoh_sobek_scale_AnimationRow_StyleLocked_V1"),
            FLinearColor(0.31f, 0.60f, 0.30f) },
        { TEXT("pharaoh_necropolis_sentinel"),
            TEXT("Art/Units/Pharaoh/Part2_Rework/pharaoh_necropolis_sentinel_AnimationRow_StyleLocked_V1.png"),
            TEXT("pharaoh_necropolis_sentinel_AnimationRow_StyleLocked_V1"),
            FLinearColor(0.62f, 0.51f, 0.38f) },
        { TEXT("pharaoh_tahtib_master"),
            TEXT("Art/Units/Pharaoh/Part2_Rework/pharaoh_tahtib_master_AnimationRow_StyleLocked_V1.png"),
            TEXT("pharaoh_tahtib_master_AnimationRow_StyleLocked_V1"),
            FLinearColor(0.30f, 0.57f, 0.74f) },
        { TEXT("pharaoh_desert_champion"),
            TEXT("Art/Units/Pharaoh/Part2_Rework/pharaoh_desert_champion_AnimationRow_StyleLocked_V1.png"),
            TEXT("pharaoh_desert_champion_AnimationRow_StyleLocked_V1"),
            FLinearColor(0.94f, 0.48f, 0.14f) },
        { TEXT("pharaoh_bastet_assassin"),
            TEXT("Art/Units/Pharaoh/Part2_Rework/pharaoh_bastet_assassin_AnimationRow_StyleLocked_V1.png"),
            TEXT("pharaoh_bastet_assassin_AnimationRow_StyleLocked_V1"),
            FLinearColor(0.48f, 0.26f, 0.60f) },
        { TEXT("pharaoh_anubis_hunter"),
            TEXT("Art/Units/Pharaoh/Part2_Rework/pharaoh_anubis_hunter_AnimationRow_StyleLocked_V1.png"),
            TEXT("pharaoh_anubis_hunter_AnimationRow_StyleLocked_V1"),
            FLinearColor(0.19f, 0.59f, 0.68f) },
        { TEXT("pharaoh_anubis_blade"),
            TEXT("Art/Units/Pharaoh/Part2_Rework/pharaoh_anubis_blade_AnimationRow_StyleLocked_V1.png"),
            TEXT("pharaoh_anubis_blade_AnimationRow_StyleLocked_V1"),
            FLinearColor(0.42f, 0.38f, 0.52f) },
        { TEXT("pharaoh_amon_follower"),
            TEXT("Art/Units/Pharaoh/Part2_Rework/pharaoh_amon_follower_AnimationRow_StyleLocked_V1.png"),
            TEXT("pharaoh_amon_follower_AnimationRow_StyleLocked_V1"),
            FLinearColor(0.89f, 0.63f, 0.25f) },
        { TEXT("pharaoh_heka_priest"),
            TEXT("Art/Units/Pharaoh/Part2_Rework/pharaoh_heka_priest_AnimationRow_StyleLocked_V1.png"),
            TEXT("pharaoh_heka_priest_AnimationRow_StyleLocked_V1"),
            FLinearColor(0.57f, 0.36f, 0.72f) },
        { TEXT("pharaoh_embalmer"),
            TEXT("Art/Units/Pharaoh/Part2_Rework/pharaoh_embalmer_AnimationRow_StyleLocked_V1.png"),
            TEXT("pharaoh_embalmer_AnimationRow_StyleLocked_V1"),
            FLinearColor(0.56f, 0.67f, 0.62f) },
        { TEXT("pharaoh_sun_priestess"),
            TEXT("Art/Units/Pharaoh/Part2_Rework/pharaoh_sun_priestess_AnimationRow_StyleLocked_V1.png"),
            TEXT("pharaoh_sun_priestess_AnimationRow_StyleLocked_V1"),
            FLinearColor(1.0f, 0.79f, 0.22f) },
        { TEXT("pharaoh_nakhtu_aa"),
            TEXT("Art/Units/Pharaoh/Part2_Rework/pharaoh_nakhtu_aa_AnimationRow_StyleLocked_V2.png"),
            TEXT("pharaoh_nakhtu_aa_AnimationRow_StyleLocked_V2"),
            FLinearColor(0.37f, 0.63f, 0.66f) },
        { TEXT("pharaoh_medjay_warrior"),
            TEXT("Art/Units/Pharaoh/Part2_Rework/pharaoh_medjay_warrior_AnimationRow_StyleLocked_V2.png"),
            TEXT("pharaoh_medjay_warrior_AnimationRow_StyleLocked_V2"),
            FLinearColor(0.86f, 0.50f, 0.20f) },
        { TEXT("pharaoh_ra_archer"),
            TEXT("Art/Units/Pharaoh/Part2_Rework/pharaoh_ra_archer_AnimationRow_StyleLocked_V2.png"),
            TEXT("pharaoh_ra_archer_AnimationRow_StyleLocked_V2"),
            FLinearColor(0.96f, 0.73f, 0.21f) },
        { TEXT("pharaoh_horus_eye"),
            TEXT("Art/Units/Pharaoh/Part2_Rework/pharaoh_horus_eye_AnimationRow_StyleLocked_V2.png"),
            TEXT("pharaoh_horus_eye_AnimationRow_StyleLocked_V2"),
            FLinearColor(0.30f, 0.52f, 0.86f) },
    };
    int32 PharaohPart2Promoted = 0;
    for (const FPharaohPart2Candidate& Candidate : PharaohPart2Candidates)
    {
        UTexture2D* Texture = LoadAnimationAtlas(nullptr, Candidate.ContentPath,
            Candidate.TextureName, 4, 1);
        if (!Texture)
        {
            UE_LOG(LogTemp, Error,
                TEXT("PHARAOH_PART2_PROMOTION_FAILED: VisualId=%s Source=%s Grid=4x1"),
                *Candidate.VisualId.ToString(), Candidate.ContentPath);
            continue;
        }

        PharaohPart2Animations.Add(Candidate.VisualId, Texture);
        EnsureCanonicalPresentation(Candidate.VisualId);
        UnitVisuals.Add(Candidate.VisualId, MakeRegion(Texture, 0, 0, 4, 1,
            Candidate.Accent));
        AddAnimatedUnit(Candidate.VisualId, Texture, 0, Candidate.Accent, 1);
        ++PharaohPart2Promoted;
        UE_LOG(LogTemp, Display,
            TEXT("PHARAOH_PART2_PROMOTED: VisualId=%s Texture=%s Source=%s Grid=4x1 Mode=Canonical"),
            *Candidate.VisualId.ToString(), *Texture->GetName(), Candidate.ContentPath);
    }
    UE_LOG(LogTemp, Display,
        TEXT("PHARAOH_PART2_PROMOTION_SUMMARY: Promoted=%d Expected=%d Source=IndividualRows RejectedBatch=Excluded"),
        PharaohPart2Promoted, UE_ARRAY_COUNT(PharaohPart2Candidates));

    AddUnit(TEXT("unit_base_soldier_steam"), SteamUnits, 0, 0, NSVisualCatalog::SteamCyan);
    AddUnit(TEXT("steam_boiler_worker"), SteamUnits, 0, 0, NSVisualCatalog::SteamCopper);
    AddUnit(TEXT("steam_key_guard"), SteamUnits, 2, 0, FLinearColor(0.55f, 0.58f, 0.62f));
    AddUnit(TEXT("steam_pressure_rifleman"), SteamUnits, 0, 1, NSVisualCatalog::SteamCyan);
    AddUnit(TEXT("steam_armored_welder"), SteamUnits, 2, 1, FLinearColor(0.95f, 0.46f, 0.16f));
    AddUnit(TEXT("steam_coal_colossus"), SteamUnits, 2, 0, FLinearColor(0.72f, 0.22f, 0.12f));
    AddAnimatedUnit(TEXT("unit_base_soldier_steam"), SteamUnitAnimations, 0, NSVisualCatalog::SteamCyan);
    AddAnimatedUnit(TEXT("steam_boiler_worker"), SteamUnitAnimations, 1, NSVisualCatalog::SteamCopper);
    AddAnimatedUnit(TEXT("steam_key_guard"), SteamUnitAnimations, 2, FLinearColor(0.55f, 0.58f, 0.62f));
    AddAnimatedUnit(TEXT("steam_pressure_rifleman"), SteamUnitAnimations, 3, NSVisualCatalog::SteamCyan);
    AddAnimatedUnit(TEXT("steam_armored_welder"), SteamUnitAnimations, 5, FLinearColor(0.95f, 0.46f, 0.16f));
    AddAnimatedUnit(TEXT("steam_coal_colossus"), SteamUnitAnimations, 4, FLinearColor(0.72f, 0.22f, 0.12f));
    AddFlipbookSlots(TEXT("unit_base_soldier_steam"), TEXT("Steam"));
    RegisterVisualAlias(TEXT("unit_steam_base_soldier"),
        TEXT("unit_base_soldier_steam"), ENSVisualIdentityMode::ApprovedShared, true);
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

    struct FSteamPart2Candidate
    {
        FName VisualId;
        const TCHAR* ContentPath;
        const TCHAR* TextureName;
        FLinearColor Accent;
    };
    const FSteamPart2Candidate SteamPart2Candidates[] = {
        { TEXT("steam_armored_guard"),
            TEXT("Art/Units/Steam/Part2_Rework/steam_armored_guard_AnimationRow_StyleLocked_V2.png"),
            TEXT("steam_armored_guard_AnimationRow_StyleLocked_V2"),
            FLinearColor(0.47f, 0.56f, 0.62f) },
        { TEXT("steam_bastion_automaton"),
            TEXT("Art/Units/Steam/Part2_Rework/steam_bastion_automaton_AnimationRow_StyleLocked_V2.png"),
            TEXT("steam_bastion_automaton_AnimationRow_StyleLocked_V2"),
            FLinearColor(0.78f, 0.44f, 0.16f) },
        { TEXT("steam_pneumatic_hammer"),
            TEXT("Art/Units/Steam/Part2_Rework/steam_pneumatic_hammer_AnimationRow_StyleLocked_V2.png"),
            TEXT("steam_pneumatic_hammer_AnimationRow_StyleLocked_V2"),
            FLinearColor(0.87f, 0.35f, 0.12f) },
        { TEXT("steam_gear_duelist"),
            TEXT("Art/Units/Steam/Part2_Rework/steam_gear_duelist_AnimationRow_StyleLocked_V2.png"),
            TEXT("steam_gear_duelist_AnimationRow_StyleLocked_V2"),
            FLinearColor(0.83f, 0.58f, 0.20f) },
        { TEXT("steam_pneumatic_agent"),
            TEXT("Art/Units/Steam/Part2_Rework/steam_pneumatic_agent_AnimationRow_StyleLocked_V2.png"),
            TEXT("steam_pneumatic_agent_AnimationRow_StyleLocked_V2"),
            FLinearColor(0.42f, 0.25f, 0.18f) },
        { TEXT("steam_coil_hunter"),
            TEXT("Art/Units/Steam/Part2_Rework/steam_coil_hunter_AnimationRow_StyleLocked_V2.png"),
            TEXT("steam_coil_hunter_AnimationRow_StyleLocked_V2"),
            FLinearColor(0.22f, 0.72f, 0.80f) },
        { TEXT("steam_field_mechanic"),
            TEXT("Art/Units/Steam/Part2_Rework/steam_field_mechanic_AnimationRow_StyleLocked_V2.png"),
            TEXT("steam_field_mechanic_AnimationRow_StyleLocked_V2"),
            FLinearColor(0.38f, 0.76f, 0.56f) },
        { TEXT("steam_tesla_conductor"),
            TEXT("Art/Units/Steam/Part2_Rework/steam_tesla_conductor_AnimationRow_StyleLocked_V2.png"),
            TEXT("steam_tesla_conductor_AnimationRow_StyleLocked_V2"),
            FLinearColor(0.28f, 0.80f, 0.96f) },
    };
    int32 SteamPart2Promoted = 0;
    for (const FSteamPart2Candidate& Candidate : SteamPart2Candidates)
    {
        UTexture2D* Texture = LoadAnimationAtlas(nullptr, Candidate.ContentPath,
            Candidate.TextureName, 4, 1);
        if (!Texture)
        {
            UE_LOG(LogTemp, Error,
                TEXT("STEAM_PART2_PROMOTION_FAILED: VisualId=%s Source=%s Grid=4x1"),
                *Candidate.VisualId.ToString(), Candidate.ContentPath);
            continue;
        }

        EnsureCanonicalPresentation(Candidate.VisualId);
        UnitVisuals.Add(Candidate.VisualId, MakeRegion(Texture, 0, 0, 4, 1,
            Candidate.Accent));
        AddAnimatedUnit(Candidate.VisualId, Texture, 0, Candidate.Accent, 1);
        AddFlipbookSlots(Candidate.VisualId, TEXT("Steam"));
        ++SteamPart2Promoted;
        UE_LOG(LogTemp, Display,
            TEXT("STEAM_PART2_PROMOTED: VisualId=%s Texture=%s Source=%s Grid=4x1 Mode=Canonical"),
            *Candidate.VisualId.ToString(), *Texture->GetName(), Candidate.ContentPath);
    }
    UE_LOG(LogTemp, Display,
        TEXT("STEAM_PART2_PROMOTION_SUMMARY: Promoted=%d Expected=%d Source=IndividualRows"),
        SteamPart2Promoted, UE_ARRAY_COUNT(SteamPart2Candidates));

    // Távola Redonda: a primeira folha contém o Escudeiro + cinco guerreiros;
    // a segunda contém os cinco restantes. A carta e a unidade usam o mesmo
    // primeiro frame idle, por isso nunca há troca de identidade no deploy.
    AddAnimatedUnit(TEXT("unit_round_table_base_soldier"), RoundTableUnitAnimations, 0,
        NSVisualCatalog::RoundTableBlue);
    UnitVisuals.Add(TEXT("unit_round_table_base_soldier"), MakeRegion(RoundTableUnitAnimations,
        0, 0, 4, 6, NSVisualCatalog::RoundTableBlue));
    AddFlipbookSlots(TEXT("unit_round_table_base_soldier"), TEXT("RoundTable"));
    RegisterVisualAlias(TEXT("unit_base_soldier_round_table"),
        TEXT("unit_round_table_base_soldier"), ENSVisualIdentityMode::ApprovedShared, true);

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

    struct FRoundTablePart2Candidate
    {
        FName VisualId;
        const TCHAR* ContentPath;
        const TCHAR* TextureName;
        FLinearColor Accent;
    };
    const FRoundTablePart2Candidate RoundTablePart2Candidates[] = {
        { TEXT("round_table_guardian"),
            TEXT("Art/Units/RoundTable/Part2_Rework/round_table_guardian_AnimationRow_StyleLocked_V2.png"),
            TEXT("round_table_guardian_AnimationRow_StyleLocked_V2"),
            NSVisualCatalog::RoundTableSilver },
        { TEXT("round_table_iron_knight"),
            TEXT("Art/Units/RoundTable/Part2_Rework/round_table_iron_knight_AnimationRow_StyleLocked_V2.png"),
            TEXT("round_table_iron_knight_AnimationRow_StyleLocked_V2"),
            FLinearColor(0.42f, 0.46f, 0.54f) },
        { TEXT("round_table_grail_knight"),
            TEXT("Art/Units/RoundTable/Part2_Rework/round_table_grail_knight_AnimationRow_StyleLocked_V2.png"),
            TEXT("round_table_grail_knight_AnimationRow_StyleLocked_V2"),
            NSVisualCatalog::RoundTableGold },
        { TEXT("round_table_avalon_hunter"),
            TEXT("Art/Units/RoundTable/Part2_Rework/round_table_avalon_hunter_AnimationRow_StyleLocked_V2.png"),
            TEXT("round_table_avalon_hunter_AnimationRow_StyleLocked_V2"),
            FLinearColor(0.32f, 0.72f, 0.46f) },
        { TEXT("round_table_mist_blade"),
            TEXT("Art/Units/RoundTable/Part2_Rework/round_table_mist_blade_AnimationRow_StyleLocked_V2.png"),
            TEXT("round_table_mist_blade_AnimationRow_StyleLocked_V2"),
            FLinearColor(0.38f, 0.48f, 0.76f) },
        { TEXT("round_table_grail_bearer"),
            TEXT("Art/Units/RoundTable/Part2_Rework/round_table_grail_bearer_AnimationRow_StyleLocked_V2.png"),
            TEXT("round_table_grail_bearer_AnimationRow_StyleLocked_V2"),
            FLinearColor(0.90f, 0.70f, 0.28f) },
        { TEXT("round_table_avalon_priestess"),
            TEXT("Art/Units/RoundTable/Part2_Rework/round_table_avalon_priestess_AnimationRow_StyleLocked_V2.png"),
            TEXT("round_table_avalon_priestess_AnimationRow_StyleLocked_V2"),
            FLinearColor(0.66f, 0.40f, 0.82f) },
        { TEXT("round_table_camelot_archer"),
            TEXT("Art/Units/RoundTable/Part2_Rework/round_table_camelot_archer_AnimationRow_StyleLocked_V2.png"),
            TEXT("round_table_camelot_archer_AnimationRow_StyleLocked_V2"),
            FLinearColor(0.24f, 0.62f, 0.80f) },
        { TEXT("round_table_avalon_mage"),
            TEXT("Art/Units/RoundTable/Part2_Rework/round_table_avalon_mage_AnimationRow_StyleLocked_V2.png"),
            TEXT("round_table_avalon_mage_AnimationRow_StyleLocked_V2"),
            FLinearColor(0.34f, 0.58f, 0.96f) },
    };
    int32 RoundTablePart2Promoted = 0;
    for (const FRoundTablePart2Candidate& Candidate : RoundTablePart2Candidates)
    {
        UTexture2D* Texture = LoadAnimationAtlas(nullptr, Candidate.ContentPath,
            Candidate.TextureName, 4, 1);
        if (!Texture)
        {
            UE_LOG(LogTemp, Error,
                TEXT("ROUNDTABLE_PART2_PROMOTION_FAILED: VisualId=%s Source=%s Grid=4x1"),
                *Candidate.VisualId.ToString(), Candidate.ContentPath);
            continue;
        }

        EnsureCanonicalPresentation(Candidate.VisualId);
        UnitVisuals.Add(Candidate.VisualId, MakeRegion(Texture, 0, 0, 4, 1,
            Candidate.Accent));
        AddAnimatedUnit(Candidate.VisualId, Texture, 0, Candidate.Accent, 1);
        AddFlipbookSlots(Candidate.VisualId, TEXT("RoundTable"));
        ++RoundTablePart2Promoted;
        UE_LOG(LogTemp, Display,
            TEXT("ROUNDTABLE_PART2_PROMOTED: VisualId=%s Texture=%s Source=%s Grid=4x1 Mode=Canonical"),
            *Candidate.VisualId.ToString(), *Texture->GetName(), Candidate.ContentPath);
    }
    UE_LOG(LogTemp, Display,
        TEXT("ROUNDTABLE_PART2_PROMOTION_SUMMARY: Promoted=%d Expected=%d Source=IndividualRows"),
        RoundTablePart2Promoted, UE_ARRAY_COUNT(RoundTablePart2Candidates));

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

    // Calibracao de apresentacao baseada nos bounds alpha Idle_0 da auditoria
    // Parte 2. A arte, os IDs e as regras de combate permanecem inalterados:
    // somente a escala percebida em tabuleiro/carta e normalizada. Valores
    // extremos preservam leitura sutil de tanque, gigante ou infiltrador.
    struct FVisualScaleCalibration
    {
        FName VisualId;
        FVector2D BoardScale;
        FVector2D BoardPivot;
        FVector2D PortraitScale;
    };
    const FVisualScaleCalibration VisualScaleCalibrations[] = {
        { TEXT("unit_base_soldier_pharaoh"), FVector2D(1.05f, 1.05f), FVector2D(0.50f, 0.72f), FVector2D(1.05f, 1.05f) },
        { TEXT("pharaoh_anubis_hunter"), FVector2D(0.95f, 0.95f), FVector2D(0.50f, 0.72f), FVector2D(0.95f, 0.95f) },
        { TEXT("pharaoh_necropolis_sentinel"), FVector2D(0.98f, 0.98f), FVector2D(0.50f, 0.72f), FVector2D(0.98f, 0.98f) },
        { TEXT("pharaoh_medjay_warrior"), FVector2D(0.95f, 0.95f), FVector2D(0.50f, 0.72f), FVector2D(0.95f, 0.95f) },
        { TEXT("pharaoh_nakhtu_aa"), FVector2D(0.98f, 0.98f), FVector2D(0.50f, 0.72f), FVector2D(0.98f, 0.98f) },
        { TEXT("pharaoh_ra_archer"), FVector2D(0.92f, 0.92f), FVector2D(0.50f, 0.72f), FVector2D(0.92f, 0.92f) },
        { TEXT("pharaoh_horus_eye"), FVector2D(0.92f, 0.92f), FVector2D(0.50f, 0.72f), FVector2D(0.92f, 0.92f) },
        { TEXT("pharaoh_sobek_scale"), FVector2D(0.97f, 0.97f), FVector2D(0.50f, 0.72f), FVector2D(0.97f, 0.97f) },
        { TEXT("pharaoh_tahtib_master"), FVector2D(0.95f, 0.95f), FVector2D(0.50f, 0.72f), FVector2D(0.95f, 0.95f) },
        { TEXT("pharaoh_desert_champion"), FVector2D(0.98f, 0.98f), FVector2D(0.50f, 0.72f), FVector2D(0.98f, 0.98f) },
        { TEXT("pharaoh_bastet_assassin"), FVector2D(0.93f, 0.93f), FVector2D(0.50f, 0.72f), FVector2D(0.93f, 0.93f) },
        { TEXT("pharaoh_anubis_blade"), FVector2D(0.95f, 0.95f), FVector2D(0.50f, 0.72f), FVector2D(0.95f, 0.95f) },
        { TEXT("pharaoh_amon_follower"), FVector2D(0.92f, 0.92f), FVector2D(0.50f, 0.72f), FVector2D(0.92f, 0.92f) },
        { TEXT("pharaoh_heka_priest"), FVector2D(0.92f, 0.92f), FVector2D(0.50f, 0.72f), FVector2D(0.92f, 0.92f) },
        { TEXT("pharaoh_embalmer"), FVector2D(0.92f, 0.92f), FVector2D(0.50f, 0.72f), FVector2D(0.92f, 0.92f) },
        { TEXT("pharaoh_sun_priestess"), FVector2D(0.91f, 0.91f), FVector2D(0.50f, 0.72f), FVector2D(0.91f, 0.91f) },

        { TEXT("unit_base_soldier_steam"), FVector2D(1.04f, 1.04f), FVector2D(0.50f, 0.72f), FVector2D(1.04f, 1.04f) },
        { TEXT("steam_boiler_worker"), FVector2D(1.32f, 1.32f), FVector2D(0.50f, 0.72f), FVector2D(1.32f, 1.32f) },
        { TEXT("steam_coal_colossus"), FVector2D(1.30f, 1.30f), FVector2D(0.50f, 0.72f), FVector2D(1.30f, 1.30f) },
        { TEXT("steam_pressure_rifleman"), FVector2D(1.17f, 1.17f), FVector2D(0.50f, 0.72f), FVector2D(1.17f, 1.17f) },
        { TEXT("steam_tesla_engineer"), FVector2D(1.08f, 1.08f), FVector2D(0.50f, 0.72f), FVector2D(1.08f, 1.08f) },
        { TEXT("steam_field_medic"), FVector2D(1.00f, 1.00f), FVector2D(0.50f, 0.72f), FVector2D(1.00f, 1.00f) },
        { TEXT("steam_soot_saboteur"), FVector2D(0.95f, 0.95f), FVector2D(0.50f, 0.72f), FVector2D(0.95f, 0.95f) },
        { TEXT("steam_rail_gunner"), FVector2D(0.95f, 0.95f), FVector2D(0.50f, 0.72f), FVector2D(0.95f, 0.95f) },
        { TEXT("steam_pneumatic_hammer"), FVector2D(1.00f, 1.00f), FVector2D(0.50f, 0.72f), FVector2D(1.00f, 1.00f) },
        { TEXT("steam_gear_duelist"), FVector2D(0.94f, 0.94f), FVector2D(0.50f, 0.72f), FVector2D(0.94f, 0.94f) },
        { TEXT("steam_field_mechanic"), FVector2D(0.92f, 0.92f), FVector2D(0.50f, 0.72f), FVector2D(0.92f, 0.92f) },
        { TEXT("steam_armored_guard"), FVector2D(0.98f, 0.98f), FVector2D(0.50f, 0.72f), FVector2D(0.98f, 0.98f) },
        { TEXT("steam_coil_hunter"), FVector2D(0.92f, 0.92f), FVector2D(0.50f, 0.72f), FVector2D(0.92f, 0.92f) },
        { TEXT("steam_bastion_automaton"), FVector2D(1.00f, 1.00f), FVector2D(0.50f, 0.72f), FVector2D(1.00f, 1.00f) },
        { TEXT("steam_pneumatic_agent"), FVector2D(0.89f, 0.89f), FVector2D(0.50f, 0.72f), FVector2D(0.89f, 0.89f) },
        { TEXT("steam_tesla_conductor"), FVector2D(0.92f, 0.92f), FVector2D(0.50f, 0.72f), FVector2D(0.92f, 0.92f) },

        { TEXT("unit_round_table_base_soldier"), FVector2D(0.93f, 0.93f), FVector2D(0.50f, 0.72f), FVector2D(0.93f, 0.93f) },
        { TEXT("round_table_merlin"), FVector2D(1.07f, 1.07f), FVector2D(0.50f, 0.72f), FVector2D(1.07f, 1.07f) },
        { TEXT("round_table_sir_gawain"), FVector2D(1.12f, 1.12f), FVector2D(0.50f, 0.72f), FVector2D(1.12f, 1.12f) },
        // Lancelot carries his duelling sword low; the small presentation lift keeps the weapon legible
        // in the card, board, and inspection views without putting him outside the faction scale band.
        { TEXT("round_table_sir_lancelot"), FVector2D(1.14f, 1.14f), FVector2D(0.50f, 0.72f), FVector2D(1.14f, 1.14f) },
        { TEXT("round_table_black_knight"), FVector2D(1.07f, 1.07f), FVector2D(0.50f, 0.72f), FVector2D(1.07f, 1.07f) },
        { TEXT("round_table_sir_percival"), FVector2D(0.96f, 0.96f), FVector2D(0.50f, 0.72f), FVector2D(0.96f, 0.96f) },
        { TEXT("round_table_mist_blade"), FVector2D(0.91f, 0.91f), FVector2D(0.50f, 0.72f), FVector2D(0.91f, 0.91f) },
        { TEXT("round_table_royal_archer"), FVector2D(0.92f, 0.92f), FVector2D(0.50f, 0.72f), FVector2D(0.92f, 0.92f) },
        { TEXT("round_table_guardian"), FVector2D(0.98f, 0.98f), FVector2D(0.50f, 0.72f), FVector2D(0.98f, 0.98f) },
        { TEXT("round_table_iron_knight"), FVector2D(0.97f, 0.97f), FVector2D(0.50f, 0.72f), FVector2D(0.97f, 0.97f) },
        { TEXT("round_table_grail_knight"), FVector2D(0.97f, 0.97f), FVector2D(0.50f, 0.72f), FVector2D(0.97f, 0.97f) },
        { TEXT("round_table_grail_bearer"), FVector2D(0.92f, 0.92f), FVector2D(0.50f, 0.72f), FVector2D(0.92f, 0.92f) },
        { TEXT("round_table_avalon_priestess"), FVector2D(0.92f, 0.92f), FVector2D(0.50f, 0.72f), FVector2D(0.92f, 0.92f) },
        { TEXT("round_table_avalon_hunter"), FVector2D(0.91f, 0.91f), FVector2D(0.50f, 0.72f), FVector2D(0.91f, 0.91f) },
        { TEXT("round_table_camelot_archer"), FVector2D(0.91f, 0.91f), FVector2D(0.50f, 0.72f), FVector2D(0.91f, 0.91f) },
        { TEXT("round_table_avalon_mage"), FVector2D(0.92f, 0.92f), FVector2D(0.50f, 0.72f), FVector2D(0.92f, 0.92f) },

        { TEXT("unit_powerful_family_base_soldier"), FVector2D(1.16f, 1.16f), FVector2D(0.50f, 0.72f), FVector2D(1.16f, 1.16f) },
        { TEXT("powerful_family_don"), FVector2D(1.11f, 1.11f), FVector2D(0.50f, 0.72f), FVector2D(1.11f, 1.11f) },
        { TEXT("powerful_family_bodyguard"), FVector2D(1.14f, 1.14f), FVector2D(0.50f, 0.72f), FVector2D(1.14f, 1.14f) },
        // The barrel reaches both horizontal edges of its source cell.  Keep the
        // giant at its native presentation scale so cards, board and inspection
        // never crop that silhouette at the panel boundary.
        { TEXT("powerful_family_giant"), FVector2D(1.00f, 1.00f), FVector2D(0.50f, 0.72f), FVector2D(1.00f, 1.00f) },
        { TEXT("powerful_family_caporegime"), FVector2D(1.18f, 1.18f), FVector2D(0.50f, 0.72f), FVector2D(1.18f, 1.18f) },
        { TEXT("powerful_family_executor"), FVector2D(1.12f, 1.12f), FVector2D(0.50f, 0.72f), FVector2D(1.12f, 1.12f) },
        { TEXT("powerful_family_alley_brawler"), FVector2D(1.15f, 1.15f), FVector2D(0.50f, 0.72f), FVector2D(1.15f, 1.15f) },
        { TEXT("powerful_family_infiltrator"), FVector2D(1.22f, 1.22f), FVector2D(0.50f, 0.72f), FVector2D(1.22f, 1.22f) },
        { TEXT("powerful_family_shadow_rat"), FVector2D(1.10f, 1.10f), FVector2D(0.50f, 0.72f), FVector2D(1.10f, 1.10f) },
        { TEXT("powerful_family_professional_killer"), FVector2D(1.14f, 1.14f), FVector2D(0.50f, 0.72f), FVector2D(1.14f, 1.14f) },
        { TEXT("powerful_family_medic"), FVector2D(0.98f, 0.98f), FVector2D(0.50f, 0.72f), FVector2D(0.98f, 0.98f) },
        { TEXT("powerful_family_loan_shark"), FVector2D(1.14f, 1.14f), FVector2D(0.50f, 0.72f), FVector2D(1.14f, 1.14f) },
        { TEXT("powerful_family_consigliere"), FVector2D(1.09f, 1.09f), FVector2D(0.50f, 0.72f), FVector2D(1.09f, 1.09f) },
        { TEXT("powerful_family_gunslinger"), FVector2D(1.07f, 1.07f), FVector2D(0.50f, 0.72f), FVector2D(1.07f, 1.07f) },
        { TEXT("powerful_family_shotgunner"), FVector2D(0.99f, 0.99f), FVector2D(0.50f, 0.72f), FVector2D(0.99f, 0.99f) },
        { TEXT("powerful_family_dock_gunner"), FVector2D(1.07f, 1.07f), FVector2D(0.50f, 0.72f), FVector2D(1.07f, 1.07f) },
    };
    int32 CalibratedProfiles = 0;
    for (const FVisualScaleCalibration& Calibration : VisualScaleCalibrations)
    {
        if (FNSVisualPresentationProfile* Profile = PresentationProfiles.Find(Calibration.VisualId))
        {
            Profile->BoardScale = Calibration.BoardScale;
            Profile->BoardPivot = Calibration.BoardPivot;
            Profile->PortraitScale = Calibration.PortraitScale;
            ++CalibratedProfiles;
        }

        // Base soldiers may be spawned through their approved shared alias.
        // Keep that route visually identical without changing alias ownership.
        for (const TPair<FName, FName>& Alias : VisualAliases)
        {
            if (Alias.Value != Calibration.VisualId) continue;
            if (FNSVisualPresentationProfile* AliasProfile = PresentationProfiles.Find(Alias.Key))
            {
                AliasProfile->BoardScale = Calibration.BoardScale;
                AliasProfile->BoardPivot = Calibration.BoardPivot;
                AliasProfile->PortraitScale = Calibration.PortraitScale;
            }
        }
    }
    UE_LOG(LogTemp, Display,
        TEXT("VISUAL_PRESENTATION_SCALE_CALIBRATED: Profiles=%d Expected=%d BoardPivot=(0.50,0.72)"),
        CalibratedProfiles, UE_ARRAY_COUNT(VisualScaleCalibrations));

    // As quatro facções possuem linhas individuais canônicas para cada
    // guerreiro jogável. Aliases são reservados somente para soldados-base
    // tecnicamente compartilhados, nunca para substituir uma carta distinta.
    RebuildPortraitCatalog();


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

    int32 TemporaryAliases = 0;
    for (const TPair<FName, FNSVisualPresentationProfile>& Pair : PresentationProfiles)
        TemporaryAliases += Pair.Value.IdentityMode == ENSVisualIdentityMode::TemporaryPlaceholder;
    UE_LOG(LogTemp, Display,
        TEXT("VISUAL_CATALOG_READY: PrimaryArt=%s CanonicalUnits=%d LogicalProfiles=%d Aliases=%d TemporaryPlaceholders=%d Portraits=%d"),
        bPrimaryArtReady ? TEXT("true") : TEXT("false"), UnitVisuals.Num(),
        PresentationProfiles.Num(), VisualAliases.Num(), TemporaryAliases,
        PortraitVisuals.Num());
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
    EnsureCanonicalPresentation(Id);
    UnitVisuals.Add(Id, Texture
        ? MakeRegion(Texture, Column, Row, 3, 2, Accent)
        : FallbackVisual);
}

void UNSVisualCatalogSubsystem::AddAnimatedUnit(const FName Id, UTexture2D* Texture,
    const int32 Row, const FLinearColor& Accent, const int32 TotalRows)
{
    EnsureCanonicalPresentation(Id);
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
    EnsureCanonicalPresentation(Id);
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

void UNSVisualCatalogSubsystem::EnsureCanonicalPresentation(const FName Id)
{
    if (Id.IsNone() || PresentationProfiles.Contains(Id)) return;
    FNSVisualPresentationProfile Profile;
    Profile.VisualId = Id;
    Profile.CanonicalVisualId = Id;
    Profile.IdentityMode = ENSVisualIdentityMode::Canonical;
    PresentationProfiles.Add(Id, MoveTemp(Profile));
}

void UNSVisualCatalogSubsystem::RegisterVisualAlias(const FName AliasId,
    const FName CanonicalId, const ENSVisualIdentityMode Mode,
    const bool bSharedAppearanceAllowed)
{
    if (AliasId.IsNone() || CanonicalId.IsNone())
    {
        UE_LOG(LogTemp, Error,
            TEXT("VISUAL_ALIAS_REJECTED: Alias=%s Canonical=%s Reason=EmptyId"),
            *AliasId.ToString(), *CanonicalId.ToString());
        return;
    }
    if (AliasId == CanonicalId)
    {
        EnsureCanonicalPresentation(AliasId);
        return;
    }
    // Ao integrar uma arte dedicada, o cadastro canonico vence automaticamente
    // a divida transitoria abaixo. Assim um atlas novo nunca e rebaixado a alias.
    if (UnitVisuals.Contains(AliasId) || UnitAnimations.Contains(AliasId))
    {
        EnsureCanonicalPresentation(AliasId);
        UE_LOG(LogTemp, Display,
            TEXT("VISUAL_ALIAS_SKIPPED: Alias=%s RequestedCanonical=%s Reason=DedicatedAsset"),
            *AliasId.ToString(), *CanonicalId.ToString());
        return;
    }

    const FName ResolvedCanonical = ResolveVisualId(CanonicalId,
        ENSDeckTheme::LandsOfPharaoh, 1, nullptr);
    if (ResolvedCanonical == AliasId)
    {
        UE_LOG(LogTemp, Error,
            TEXT("VISUAL_ALIAS_REJECTED: Alias=%s Canonical=%s Reason=Cycle"),
            *AliasId.ToString(), *CanonicalId.ToString());
        return;
    }
    if (!UnitVisuals.Contains(ResolvedCanonical) &&
        !UnitAnimations.Contains(ResolvedCanonical))
    {
        UE_LOG(LogTemp, Error,
            TEXT("VISUAL_ALIAS_TARGET_MISSING: Alias=%s Canonical=%s"),
            *AliasId.ToString(), *ResolvedCanonical.ToString());
    }
    VisualAliases.Add(AliasId, ResolvedCanonical);
    FNSVisualPresentationProfile Profile;
    Profile.VisualId = AliasId;
    Profile.CanonicalVisualId = ResolvedCanonical;
    Profile.IdentityMode = Mode;
    Profile.bSharedAppearanceAllowed = bSharedAppearanceAllowed;
    PresentationProfiles.Add(AliasId, MoveTemp(Profile));

    const TCHAR* ModeLabel = Mode == ENSVisualIdentityMode::ApprovedShared
        ? TEXT("ApprovedShared") : (Mode == ENSVisualIdentityMode::TemporaryPlaceholder
            ? TEXT("TemporaryPlaceholder") : TEXT("Canonical"));
    UE_LOG(LogTemp, Display,
        TEXT("VISUAL_ALIAS_REGISTERED: Alias=%s Canonical=%s Mode=%s SharedAllowed=%s"),
        *AliasId.ToString(), *ResolvedCanonical.ToString(), ModeLabel,
        bSharedAppearanceAllowed ? TEXT("true") : TEXT("false"));
}

FName UNSVisualCatalogSubsystem::ResolveVisualId(const FName VisualId,
    const ENSDeckTheme Theme, const int32 Variant, const TCHAR* Consumer) const
{
    FName Resolved = VisualId;
    if (VisualId == TEXT("unit_base_soldier"))
    {
        Resolved = Theme == ENSDeckTheme::SteamAge
            ? FName(TEXT("unit_base_soldier_steam"))
            : (Theme == ENSDeckTheme::RoundTable
                ? FName(TEXT("unit_base_soldier_round_table"))
                : (Theme == ENSDeckTheme::PowerfulFamily
                    ? FName(TEXT("unit_powerful_family_base_soldier"))
                    : FName(TEXT("unit_base_soldier_pharaoh"))));
    }
    else if (VisualId.ToString().StartsWith(TEXT("unit_enemy_")))
    {
        static const FName EnemyKeys[] = {
            TEXT("steam_boiler_worker"), TEXT("steam_armored_welder"),
            TEXT("steam_key_guard"), TEXT("steam_coal_colossus"),
            TEXT("steam_pressure_rifleman") };
        Resolved = EnemyKeys[FMath::Clamp(Variant - 1, 0,
            static_cast<int32>(UE_ARRAY_COUNT(EnemyKeys)) - 1)];
    }

    TSet<FName> Visited;
    while (const FName* Canonical = VisualAliases.Find(Resolved))
    {
        if (Visited.Contains(Resolved))
        {
            UE_LOG(LogTemp, Error,
                TEXT("VISUAL_ALIAS_CYCLE: Requested=%s At=%s Consumer=%s"),
                *VisualId.ToString(), *Resolved.ToString(),
                Consumer ? Consumer : TEXT("CatalogInit"));
            return VisualId;
        }
        Visited.Add(Resolved);
        Resolved = *Canonical;
    }

    if (Consumer && Resolved != VisualId && !LoggedAliasResolutions.Contains(VisualId))
    {
        LoggedAliasResolutions.Add(VisualId);
        const FNSVisualPresentationProfile* Profile = PresentationProfiles.Find(VisualId);
        UE_LOG(LogTemp, Display,
            TEXT("VISUAL_ALIAS_RESOLVED: Requested=%s Canonical=%s Consumer=%s Mode=%d SharedAllowed=%s"),
            *VisualId.ToString(), *Resolved.ToString(), Consumer,
            Profile ? static_cast<int32>(Profile->IdentityMode) :
                static_cast<int32>(ENSVisualIdentityMode::ApprovedShared),
            Profile && Profile->bSharedAppearanceAllowed ? TEXT("true") : TEXT("false"));
    }
    return Resolved;
}

FName UNSVisualCatalogSubsystem::GetCanonicalVisualId(const FName VisualId,
    const ENSDeckTheme Theme, const int32 Variant) const
{
    return ResolveVisualId(VisualId, Theme, Variant, TEXT("CanonicalQuery"));
}

void UNSVisualCatalogSubsystem::LogFallbackOnce(const TCHAR* Consumer,
    const FName VisualId, const ENSDeckTheme Theme, const int32 Variant) const
{
    const FString Key = FString::Printf(TEXT("%s|%s|%d|%d"), Consumer,
        *VisualId.ToString(), static_cast<int32>(Theme), Variant);
    if (LoggedFallbacks.Contains(Key)) return;
    LoggedFallbacks.Add(Key);
    UE_LOG(LogTemp, Warning,
        TEXT("VISUAL_LOOKUP_FALLBACK: Consumer=%s VisualId=%s Theme=%d Variant=%d"),
        Consumer, *VisualId.ToString(), static_cast<int32>(Theme), Variant);
}

FNSVisualRegion UNSVisualCatalogSubsystem::MakePortraitRegion(
    const FNSVisualRegion& Source, const FNSVisualPresentationProfile& Profile) const
{
    FNSVisualRegion Portrait = Source;
    const FVector2D LocalMin(
        FMath::Clamp(Profile.PortraitCropMin.X, 0.0f, 0.99f),
        FMath::Clamp(Profile.PortraitCropMin.Y, 0.0f, 0.99f));
    const FVector2D LocalMax(
        FMath::Clamp(Profile.PortraitCropMax.X, LocalMin.X + 0.01f, 1.0f),
        FMath::Clamp(Profile.PortraitCropMax.Y, LocalMin.Y + 0.01f, 1.0f));
    const FVector2D SourceSize = Source.UVMax - Source.UVMin;
    Portrait.UVMin = Source.UVMin + SourceSize * LocalMin;
    Portrait.UVMax = Source.UVMin + SourceSize * LocalMax;
    return Portrait;
}

void UNSVisualCatalogSubsystem::RebuildPortraitCatalog()
{
    PortraitVisuals.Reset();
    for (const TPair<FName, FNSVisualPresentationProfile>& Pair : PresentationProfiles)
    {
        const FName Canonical = ResolveVisualId(Pair.Key,
            ENSDeckTheme::LandsOfPharaoh, 1, nullptr);
        const FNSVisualRegion* Source = nullptr;
        if (const FNSUnitAnimationSet* Animation = UnitAnimations.Find(Canonical);
            Animation && Animation->IdleFrames.IsValidIndex(0) &&
            Animation->IdleFrames[0].IsValid())
        {
            Source = &Animation->IdleFrames[0];
        }
        else
        {
            Source = UnitVisuals.Find(Canonical);
        }
        if (Source && Source->IsValid())
            PortraitVisuals.Add(Pair.Key, MakePortraitRegion(*Source, Pair.Value));
    }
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
    const FName Canonical = ResolveVisualId(VisualId, Theme, Variant, TEXT("Unit"));
    if (const FNSVisualRegion* Found = UnitVisuals.Find(Canonical)) return *Found;
    LogFallbackOnce(TEXT("Unit"), VisualId, Theme, Variant);
    return FallbackVisual;
}

const FNSUnitAnimationSet& UNSVisualCatalogSubsystem::GetUnitAnimation(
    const FName VisualId, const ENSDeckTheme Theme, const int32 Variant) const
{
    const FName Canonical = ResolveVisualId(VisualId, Theme, Variant,
        TEXT("Animation"));
    if (const FNSUnitAnimationSet* Found = UnitAnimations.Find(Canonical)) return *Found;
    LogFallbackOnce(TEXT("Animation"), VisualId, Theme, Variant);
    return EmptyAnimation;
}

const FNSVisualRegion& UNSVisualCatalogSubsystem::GetPortraitVisual(
    const FName VisualId, const ENSDeckTheme Theme, const int32 Variant) const
{
    if (const FNSVisualRegion* Portrait = PortraitVisuals.Find(VisualId)) return *Portrait;
    const FName Canonical = ResolveVisualId(VisualId, Theme, Variant,
        TEXT("Portrait"));
    if (const FNSVisualRegion* Portrait = PortraitVisuals.Find(Canonical)) return *Portrait;
    LogFallbackOnce(TEXT("Portrait"), VisualId, Theme, Variant);
    return FallbackVisual;
}

const FNSVisualPresentationProfile& UNSVisualCatalogSubsystem::GetPresentationProfile(
    const FName VisualId, const ENSDeckTheme Theme, const int32 Variant) const
{
    if (const FNSVisualPresentationProfile* Profile = PresentationProfiles.Find(VisualId))
        return *Profile;
    const FName Canonical = ResolveVisualId(VisualId, Theme, Variant,
        TEXT("Presentation"));
    if (const FNSVisualPresentationProfile* Profile = PresentationProfiles.Find(Canonical))
        return *Profile;
    LogFallbackOnce(TEXT("Presentation"), VisualId, Theme, Variant);
    return FallbackPresentation;
}

const FNSVisualAssetSlots& UNSVisualCatalogSubsystem::GetAssetSlots(
    const FName VisualId, const ENSDeckTheme Theme, const int32 Variant) const
{
    const FName Canonical = ResolveVisualId(VisualId, Theme, Variant,
        TEXT("AssetSlots"));
    if (const FNSVisualAssetSlots* Found = AssetSlots.Find(Canonical)) return *Found;
    LogFallbackOnce(TEXT("AssetSlots"), VisualId, Theme, Variant);
    static const FNSVisualAssetSlots EmptySlots;
    return EmptySlots;
}

const FNSVisualRegion& UNSVisualCatalogSubsystem::GetCardVisual(const FName VisualId,
    const ENSCardType Type, const ENSDeckTheme Theme, const int32 Variant) const
{
    // Carta, fantasma de arrasto e ficha de inspecao consultam este mesmo retrato.
    // O catalogo materializa o recorte uma unica vez a partir da pose idle canonica.
    if (Type == ENSCardType::Warrior)
        return GetPortraitVisual(VisualId, Theme, Variant);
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
