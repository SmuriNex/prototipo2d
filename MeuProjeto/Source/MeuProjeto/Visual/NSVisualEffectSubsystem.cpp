#include "Visual/NSVisualEffectSubsystem.h"
#include "GameFramework/Actor.h"

thread_local bool FNSVisualEffectScope::bSuppressed = false;
FNSVisualEffectScope::FNSVisualEffectScope(const AActor* Source)
    : bPrevious(bSuppressed)
{
    bSuppressed = bPrevious || (Source && Source->IsHidden());
}
FNSVisualEffectScope::~FNSVisualEffectScope() { bSuppressed = bPrevious; }
bool FNSVisualEffectScope::IsSuppressed() { return bSuppressed; }

#include "Audio/NSPrototypeAudioSubsystem.h"
#include "Engine/World.h"

namespace NSVisualEffectPrivate
{
    bool IsTravellingProjectile(const ENSVisualEffectType Type)
    {
        return Type == ENSVisualEffectType::Arrow ||
            Type == ENSVisualEffectType::FireArrow ||
            Type == ENSVisualEffectType::Mortar ||
            Type == ENSVisualEffectType::Lightning ||
            Type == ENSVisualEffectType::RailBeam;
    }

    ENSVisualEffectType ResolvePrototypeProjectileType(const FName ActionVfxId)
    {
        const FString Id = ActionVfxId.ToString().ToLower();
        if (Id.Contains(TEXT("rail"))) return ENSVisualEffectType::RailBeam;
        if (Id.Contains(TEXT("mortar")) || Id.Contains(TEXT("bomb")) ||
            Id.Contains(TEXT("grenade")) || Id.Contains(TEXT("artillery")))
        {
            return ENSVisualEffectType::Mortar;
        }
        if (Id.Contains(TEXT("tesla")) || Id.Contains(TEXT("lightning")) ||
            Id.Contains(TEXT("storm")) || Id.Contains(TEXT("arc")))
        {
            return ENSVisualEffectType::Lightning;
        }
        if (Id.Contains(TEXT("fire")) || Id.Contains(TEXT("solar")) ||
            Id.Contains(TEXT("sun")) || Id.Contains(TEXT("burn")))
        {
            return ENSVisualEffectType::FireArrow;
        }
        return ENSVisualEffectType::Arrow;
    }
}

void UNSVisualEffectSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
    Super::Initialize(Collection);
    Effects.SetNum(64);
    auto Add = [this](const TCHAR* Id, const ENSVisualEffectType Type,
        const float Duration, const int32 PrimitiveBudget,
        const FLinearColor Tint = FLinearColor::White, const float LineWidth = 4.0f)
    {
        FNSVisualEffectDefinition Definition;
        Definition.EffectId = FName(Id);
        Definition.Type = Type;
        Definition.DefaultDuration = Duration;
        Definition.PrimitiveBudget = PrimitiveBudget;
        Definition.Tint = Tint;
        Definition.LineWidth = LineWidth;
        EffectDefinitions.Add(Definition.EffectId, Definition);
    };
    Add(TEXT("melee_slash"), ENSVisualEffectType::MeleeSlash, 0.30f, 2);
    Add(TEXT("arrow"), ENSVisualEffectType::Arrow, 0.46f, 3);
    Add(TEXT("fire_arrow"), ENSVisualEffectType::FireArrow, 0.48f, 4);
    Add(TEXT("heal"), ENSVisualEffectType::Heal, 0.58f, 2);
    Add(TEXT("shield"), ENSVisualEffectType::Shield, 0.62f, 1);
    Add(TEXT("critical"), ENSVisualEffectType::Critical, 0.48f, 2);
    Add(TEXT("death"), ENSVisualEffectType::Death, 0.78f, 1);
    Add(TEXT("critical_impact"), ENSVisualEffectType::Critical, 0.48f, 2,
        FLinearColor(1.0f, 0.30f, 0.04f), 6.0f);
    Add(TEXT("hit_feedback"), ENSVisualEffectType::Impact, 0.24f, 2,
        FLinearColor(1.0f, 0.22f, 0.14f), 5.0f);
    Add(TEXT("unit_death"), ENSVisualEffectType::Death, 0.78f, 2,
        FLinearColor(0.22f, 0.08f, 0.10f), 5.0f);
    Add(TEXT("ra_heal"), ENSVisualEffectType::Heal, 0.58f, 3,
        FLinearColor(0.28f, 1.0f, 0.44f), 4.0f);
    Add(TEXT("heal_feedback"), ENSVisualEffectType::Heal, 0.58f, 3,
        FLinearColor(0.28f, 1.0f, 0.44f), 4.0f);
    Add(TEXT("shield_gain"), ENSVisualEffectType::Shield, 0.62f, 2,
        FLinearColor(0.18f, 0.76f, 1.0f), 5.0f);
    Add(TEXT("medjay_defense_flash"), ENSVisualEffectType::Shield, 0.36f, 2,
        FLinearColor(0.20f, 0.92f, 1.0f), 6.0f);
    // Távola Redonda: leitura clara em azul, prata, dourado e magia violeta.
    // Estes perfis apenas desenham acontecimentos já resolvidos no combate.
    Add(TEXT("camelot_excalibur_cleave"), ENSVisualEffectType::MeleeSlash, 0.34f, 3,
        FLinearColor(1.0f, 0.78f, 0.22f), 8.0f);
    Add(TEXT("camelot_royal_momentum"), ENSVisualEffectType::Buff, 0.56f, 2,
        FLinearColor(1.0f, 0.74f, 0.18f), 7.0f);
    Add(TEXT("camelot_merlin_ward"), ENSVisualEffectType::Shield, 0.58f, 3,
        FLinearColor(0.38f, 0.58f, 1.0f), 6.0f);
    Add(TEXT("camelot_grail_blessing"), ENSVisualEffectType::Heal, 0.58f, 3,
        FLinearColor(0.84f, 0.96f, 1.0f), 6.0f);
    Add(TEXT("camelot_avalon_burst"), ENSVisualEffectType::Area, 0.48f, 4,
        FLinearColor(0.74f, 0.44f, 1.0f), 7.0f);
    Add(TEXT("camelot_black_ward"), ENSVisualEffectType::Shield, 0.36f, 2,
        FLinearColor(0.20f, 0.25f, 0.38f), 7.0f);
    Add(TEXT("camelot_solar_oath"), ENSVisualEffectType::Buff, 0.64f, 3,
        FLinearColor(1.0f, 0.70f, 0.16f), 7.0f);
    Add(TEXT("camelot_table_guard"), ENSVisualEffectType::Shield, 0.68f, 3,
        FLinearColor(0.30f, 0.70f, 1.0f), 7.0f);
    // Poderosa Familia: vinho, dourado envelhecido e verde escuro. A paleta
    // segue os mesmos contornos e a mesma intensidade visual das demais faccoes.
    Add(TEXT("family_target_mark"), ENSVisualEffectType::Critical, 0.52f, 3,
        FLinearColor(0.86f, 0.18f, 0.22f), 6.0f);
    Add(TEXT("family_don_command"), ENSVisualEffectType::Shield, 0.64f, 3,
        FLinearColor(0.72f, 0.12f, 0.18f), 7.0f);
    Add(TEXT("family_bodyguard_cover"), ENSVisualEffectType::Shield, 0.58f, 3,
        FLinearColor(0.20f, 0.34f, 0.24f), 8.0f);

    // Perfis visuais são dados de apresentação. Não participam do cálculo de dano.
    auto AddAttack = [this, &Add](const TCHAR* VisualId, const TCHAR* AttackId,
        const ENSVisualEffectType AttackType, const TCHAR* ImpactId,
        const FLinearColor Tint, const float Speed, const float Width,
        const TCHAR* SecondaryId = nullptr,
        const ENSVisualEffectType SecondaryType = ENSVisualEffectType::Impact)
    {
        Add(AttackId, AttackType, AttackType == ENSVisualEffectType::MeleeSlash ? 0.28f : 0.48f,
            3, Tint, Width);
        Add(ImpactId, ENSVisualEffectType::Impact, 0.30f, 2, Tint, Width);
        if (SecondaryId) Add(SecondaryId, SecondaryType, 0.46f, 3, Tint, Width);
        FNSAttackVisualDefinition Profile;
        Profile.VisualId = FName(VisualId);
        Profile.AttackEffectId = FName(AttackId);
        Profile.AttackType = AttackType;
        Profile.ImpactEffectId = FName(ImpactId);
        Profile.ImpactType = ENSVisualEffectType::Impact;
        Profile.VisualSpeed = Speed;
        Profile.bRotateToDirection = true;
        Profile.SecondaryEffectId = SecondaryId ? FName(SecondaryId) : NAME_None;
        Profile.SecondaryType = SecondaryType;
        AttackDefinitions.Add(Profile.VisualId, Profile);
    };
    AddAttack(TEXT("pharaoh_bastet_assassin"), TEXT("bastet_multi_slash"),
        ENSVisualEffectType::MeleeSlash, TEXT("bastet_impact"),
        FLinearColor(1.0f, 0.30f, 0.52f), 12.0f, 5.0f);
    AddAttack(TEXT("pharaoh_medjay_guard"), TEXT("medjay_spear_strike"),
        ENSVisualEffectType::MeleeSlash, TEXT("medjay_shield_impact"),
        FLinearColor(0.20f, 0.92f, 1.0f), 9.0f, 6.0f);
    AddAttack(TEXT("pharaoh_ra_priest"), TEXT("ra_solar_orb"),
        ENSVisualEffectType::Arrow, TEXT("ra_solar_impact"),
        FLinearColor(1.0f, 0.82f, 0.16f), 7.5f, 6.0f);
    AddAttack(TEXT("pharaoh_desert_chariot"), TEXT("chariot_sand_charge"),
        ENSVisualEffectType::MeleeSlash, TEXT("chariot_impact"),
        FLinearColor(0.95f, 0.62f, 0.18f), 10.0f, 8.0f,
        TEXT("chariot_push_wave"), ENSVisualEffectType::PillarWave);
    AddAttack(TEXT("pharaoh_nile_archer"), TEXT("nile_fire_arrow"),
        ENSVisualEffectType::FireArrow, TEXT("nile_fire_impact"),
        FLinearColor(1.0f, 0.36f, 0.04f), 8.5f, 5.0f);
    AddAttack(TEXT("steam_boiler_worker"), TEXT("boiler_tool_strike"),
        ENSVisualEffectType::MeleeSlash, TEXT("boiler_steam_impact"),
        FLinearColor(1.0f, 0.54f, 0.16f), 8.0f, 7.0f,
        TEXT("boiler_steam_puff"), ENSVisualEffectType::Steam);
    AddAttack(TEXT("steam_pressure_rifleman"), TEXT("pressure_tracer"),
        ENSVisualEffectType::Arrow, TEXT("pressure_metal_impact"),
        FLinearColor(0.20f, 0.94f, 1.0f), 11.0f, 4.0f);
    AddAttack(TEXT("steam_armored_welder"), TEXT("welder_flame"),
        ENSVisualEffectType::FireArrow, TEXT("welder_heat_impact"),
        FLinearColor(1.0f, 0.24f, 0.03f), 13.0f, 9.0f,
        TEXT("welder_sparks"), ENSVisualEffectType::Steam);
    AddAttack(TEXT("steam_key_guard"), TEXT("key_guard_shield_slam"),
        ENSVisualEffectType::MeleeSlash, TEXT("key_guard_impact"),
        FLinearColor(0.34f, 0.78f, 1.0f), 7.0f, 9.0f,
        TEXT("key_guard_defense_flash"), ENSVisualEffectType::Shield);
    AddAttack(TEXT("steam_coal_colossus"), TEXT("coal_ground_slam"),
        ENSVisualEffectType::MeleeSlash, TEXT("coal_heavy_impact"),
        FLinearColor(0.95f, 0.38f, 0.12f), 6.0f, 11.0f,
        TEXT("coal_steam_wave"), ENSVisualEffectType::Steam);
    AddAttack(TEXT("pharaoh_sekhmet_warrior"), TEXT("sekhmet_fury_slash"),
        ENSVisualEffectType::MeleeSlash, TEXT("sekhmet_fury_impact"),
        FLinearColor(1.0f, 0.38f, 0.10f), 12.0f, 7.0f);
    AddAttack(TEXT("pharaoh_anubis_spear"), TEXT("anubis_judgment_thrust"),
        ENSVisualEffectType::MeleeSlash, TEXT("anubis_judgment_impact"),
        FLinearColor(0.62f, 0.46f, 1.0f), 11.0f, 6.0f);
    AddAttack(TEXT("pharaoh_thoth_scribe"), TEXT("thoth_glyph_bolt"),
        ENSVisualEffectType::Arrow, TEXT("thoth_glyph_impact"),
        FLinearColor(0.30f, 0.86f, 1.0f), 8.0f, 5.0f);
    AddAttack(TEXT("pharaoh_khepri_scarab"), TEXT("khepri_scarab_strike"),
        ENSVisualEffectType::MeleeSlash, TEXT("khepri_shell_impact"),
        FLinearColor(0.12f, 0.76f, 0.82f), 8.0f, 8.0f,
        TEXT("khepri_shell_flash"), ENSVisualEffectType::Shield);
    AddAttack(TEXT("pharaoh_sobek_champion"), TEXT("sobek_heavy_cleave"),
        ENSVisualEffectType::MeleeSlash, TEXT("sobek_bite_impact"),
        FLinearColor(0.28f, 0.78f, 0.34f), 9.0f, 10.0f);
    AddAttack(TEXT("steam_soot_saboteur"), TEXT("soot_bomb_arc"),
        ENSVisualEffectType::Mortar, TEXT("soot_blast_impact"),
        FLinearColor(1.0f, 0.36f, 0.08f), 7.0f, 8.0f,
        TEXT("soot_smoke_puff"), ENSVisualEffectType::Steam);
    AddAttack(TEXT("steam_brass_automaton"), TEXT("automaton_piston_punch"),
        ENSVisualEffectType::MeleeSlash, TEXT("automaton_brass_impact"),
        FLinearColor(0.90f, 0.55f, 0.18f), 8.0f, 10.0f,
        TEXT("automaton_steam_puff"), ENSVisualEffectType::Steam);
    AddAttack(TEXT("steam_tesla_engineer"), TEXT("engineer_tesla_arc"),
        ENSVisualEffectType::Lightning, TEXT("engineer_tesla_impact"),
        FLinearColor(0.10f, 0.90f, 1.0f), 10.0f, 6.0f);
    AddAttack(TEXT("steam_rail_gunner"), TEXT("railgunner_tracer"),
        ENSVisualEffectType::RailBeam, TEXT("railgunner_metal_impact"),
        FLinearColor(0.18f, 0.88f, 1.0f), 14.0f, 6.0f);
    AddAttack(TEXT("steam_field_medic"), TEXT("medic_pressure_dart"),
        ENSVisualEffectType::Arrow, TEXT("medic_dart_impact"),
        FLinearColor(0.20f, 1.0f, 0.64f), 9.0f, 5.0f,
        TEXT("medic_support_pulse"), ENSVisualEffectType::Heal);
    AddAttack(TEXT("round_table_king_arthur"), TEXT("camelot_excalibur_swing"),
        ENSVisualEffectType::MeleeSlash, TEXT("camelot_excalibur_impact"),
        FLinearColor(1.0f, 0.78f, 0.22f), 10.0f, 8.0f,
        TEXT("camelot_excalibur_trail"), ENSVisualEffectType::PillarWave);
    AddAttack(TEXT("round_table_lancelot"), TEXT("camelot_duel_lunge"),
        ENSVisualEffectType::MeleeSlash, TEXT("camelot_duel_impact"),
        FLinearColor(0.76f, 0.88f, 1.0f), 13.0f, 6.0f,
        TEXT("camelot_duel_mark"), ENSVisualEffectType::Critical);
    AddAttack(TEXT("round_table_merlin"), TEXT("camelot_arcane_bolt"),
        ENSVisualEffectType::Lightning, TEXT("camelot_arcane_impact"),
        FLinearColor(0.48f, 0.36f, 1.0f), 10.0f, 6.0f,
        TEXT("camelot_arcane_spark"), ENSVisualEffectType::Shield);
    AddAttack(TEXT("round_table_gawain"), TEXT("camelot_solar_slash"),
        ENSVisualEffectType::MeleeSlash, TEXT("camelot_solar_impact"),
        FLinearColor(1.0f, 0.66f, 0.16f), 10.5f, 8.0f,
        TEXT("camelot_solar_glint"), ENSVisualEffectType::Buff);
    AddAttack(TEXT("round_table_galahad"), TEXT("camelot_grail_strike"),
        ENSVisualEffectType::MeleeSlash, TEXT("camelot_grail_impact"),
        FLinearColor(0.78f, 0.94f, 1.0f), 8.0f, 8.0f,
        TEXT("camelot_grail_flash"), ENSVisualEffectType::Heal);
    AddAttack(TEXT("round_table_percival"), TEXT("camelot_lance_pierce"),
        ENSVisualEffectType::Arrow, TEXT("camelot_lance_impact"),
        FLinearColor(0.84f, 0.70f, 0.34f), 12.0f, 6.0f);
    AddAttack(TEXT("round_table_avalon_witch"), TEXT("camelot_faerie_bolt"),
        ENSVisualEffectType::FireArrow, TEXT("camelot_faerie_impact"),
        FLinearColor(0.74f, 0.42f, 1.0f), 10.5f, 6.0f,
        TEXT("camelot_faerie_burst"), ENSVisualEffectType::Area);
    AddAttack(TEXT("round_table_black_knight"), TEXT("camelot_black_blade"),
        ENSVisualEffectType::MeleeSlash, TEXT("camelot_black_impact"),
        FLinearColor(0.22f, 0.28f, 0.42f), 8.0f, 10.0f,
        TEXT("camelot_black_sparks"), ENSVisualEffectType::Shield);
    AddAttack(TEXT("round_table_royal_archer"), TEXT("camelot_royal_arrow"),
        ENSVisualEffectType::Arrow, TEXT("camelot_royal_arrow_impact"),
        FLinearColor(0.36f, 0.74f, 1.0f), 14.0f, 4.0f,
        TEXT("camelot_royal_arrow_glint"), ENSVisualEffectType::Critical);
    AddAttack(TEXT("round_table_table_guardian"), TEXT("camelot_guardian_slam"),
        ENSVisualEffectType::MeleeSlash, TEXT("camelot_guardian_impact"),
        FLinearColor(0.28f, 0.64f, 1.0f), 7.5f, 10.0f,
        TEXT("camelot_guardian_aegis"), ENSVisualEffectType::Shield);
    // Compatibilidade com ids de carta que preservam o título "Sir". O
    // renderer resolve ambos para o mesmo perfil, sem duplicar VFX ou regras.
    auto AddAttackAlias = [this](const TCHAR* Alias, const TCHAR* Canonical)
    {
        if (const FNSAttackVisualDefinition* CanonicalProfile = AttackDefinitions.Find(FName(Canonical)))
        {
            FNSAttackVisualDefinition AliasProfile = *CanonicalProfile;
            AliasProfile.VisualId = FName(Alias);
            AttackDefinitions.Add(AliasProfile.VisualId, MoveTemp(AliasProfile));
        }
    };
    AddAttackAlias(TEXT("round_table_sir_lancelot"), TEXT("round_table_lancelot"));
    AddAttackAlias(TEXT("round_table_sir_gawain"), TEXT("round_table_gawain"));
    AddAttackAlias(TEXT("round_table_sir_galahad"), TEXT("round_table_galahad"));
    AddAttackAlias(TEXT("round_table_sir_percival"), TEXT("round_table_percival"));
    AddAttack(TEXT("powerful_family_don"), TEXT("family_don_order"),
        ENSVisualEffectType::MeleeSlash, TEXT("family_don_impact"),
        FLinearColor(0.76f, 0.14f, 0.20f), 8.0f, 7.0f,
        TEXT("family_don_command"), ENSVisualEffectType::Shield);
    AddAttack(TEXT("powerful_family_bodyguard"), TEXT("family_private_protection"),
        ENSVisualEffectType::MeleeSlash, TEXT("family_guard_impact"),
        FLinearColor(0.24f, 0.38f, 0.28f), 7.0f, 10.0f,
        TEXT("family_bodyguard_cover"), ENSVisualEffectType::Shield);
    AddAttack(TEXT("powerful_family_giant"), TEXT("family_brutality"),
        ENSVisualEffectType::MeleeSlash, TEXT("family_giant_impact"),
        FLinearColor(0.46f, 0.32f, 0.22f), 6.5f, 12.0f,
        TEXT("family_giant_guard"), ENSVisualEffectType::Shield);
    AddAttack(TEXT("powerful_family_caporegime"), TEXT("family_alley_command"),
        ENSVisualEffectType::MeleeSlash, TEXT("family_capo_impact"),
        FLinearColor(0.40f, 0.50f, 0.24f), 9.0f, 8.0f);
    AddAttack(TEXT("powerful_family_executor"), TEXT("family_execution"),
        ENSVisualEffectType::MeleeSlash, TEXT("family_execution_impact"),
        FLinearColor(0.62f, 0.12f, 0.18f), 12.0f, 6.0f,
        TEXT("family_execution_critical"), ENSVisualEffectType::Critical);
    AddAttack(TEXT("powerful_family_alley_brawler"), TEXT("family_street_fight"),
        ENSVisualEffectType::MeleeSlash, TEXT("family_street_impact"),
        FLinearColor(0.66f, 0.40f, 0.20f), 8.0f, 9.0f);
    AddAttack(TEXT("powerful_family_infiltrator"), TEXT("family_backstab"),
        ENSVisualEffectType::MeleeSlash, TEXT("family_knife_impact"),
        FLinearColor(0.18f, 0.46f, 0.30f), 14.0f, 5.0f);
    AddAttack(TEXT("powerful_family_shadow_rat"), TEXT("family_alley_escape"),
        ENSVisualEffectType::MeleeSlash, TEXT("family_shadow_impact"),
        FLinearColor(0.22f, 0.30f, 0.34f), 15.0f, 4.5f,
        TEXT("family_shadow_guard"), ENSVisualEffectType::Shield);
    AddAttack(TEXT("powerful_family_professional_killer"), TEXT("family_contract"),
        ENSVisualEffectType::Arrow, TEXT("family_contract_impact"),
        FLinearColor(0.72f, 0.12f, 0.18f), 15.0f, 4.0f,
        TEXT("family_contract_critical"), ENSVisualEffectType::Critical);
    AddAttack(TEXT("powerful_family_medic"), TEXT("family_private_treatment"),
        ENSVisualEffectType::Arrow, TEXT("family_medic_impact"),
        FLinearColor(0.30f, 0.86f, 0.48f), 9.0f, 5.0f,
        TEXT("family_medic_pulse"), ENSVisualEffectType::Heal);
    AddAttack(TEXT("powerful_family_loan_shark"), TEXT("family_collection"),
        ENSVisualEffectType::Arrow, TEXT("family_collection_impact"),
        FLinearColor(0.86f, 0.66f, 0.22f), 11.0f, 5.0f,
        TEXT("family_collection_mark"), ENSVisualEffectType::Critical);
    AddAttack(TEXT("powerful_family_consigliere"), TEXT("family_debt_mark"),
        ENSVisualEffectType::Arrow, TEXT("family_scheme_impact"),
        FLinearColor(0.84f, 0.66f, 0.28f), 9.0f, 5.0f,
        TEXT("family_target_mark"), ENSVisualEffectType::Critical);
    AddAttack(TEXT("powerful_family_gunslinger"), TEXT("family_precise_fire"),
        ENSVisualEffectType::Arrow, TEXT("family_pistol_impact"),
        FLinearColor(1.0f, 0.70f, 0.24f), 14.0f, 4.0f);
    AddAttack(TEXT("powerful_family_shotgunner"), TEXT("family_shotgun_blast"),
        ENSVisualEffectType::FireArrow, TEXT("family_shotgun_impact"),
        FLinearColor(1.0f, 0.46f, 0.12f), 12.0f, 10.0f);
    AddAttack(TEXT("powerful_family_dock_gunner"), TEXT("family_dock_barrage"),
        ENSVisualEffectType::FireArrow, TEXT("family_dock_impact"),
        FLinearColor(0.94f, 0.50f, 0.16f), 16.0f, 5.5f,
        TEXT("family_dock_sparks"), ENSVisualEffectType::Critical);
    AddAttack(TEXT("unit_base_soldier"), TEXT("soldier_short_thrust"),
        ENSVisualEffectType::MeleeSlash, TEXT("soldier_impact"),
        FLinearColor(0.94f, 0.88f, 0.56f), 10.0f, 4.0f);
    UE_LOG(LogTemp, Display, TEXT("VISUAL_EFFECT_POOL_READY: Capacity=%d DynamicAllocations=0"),
        Effects.Num());
}

void UNSVisualEffectSubsystem::Deinitialize()
{
    ClearAllEffects();
    GameplayEvents.Reset();
    EffectDefinitions.Reset();
    AttackDefinitions.Reset();
    Super::Deinitialize();
}

const FNSVisualEffectDefinition* UNSVisualEffectSubsystem::FindEffectDefinition(
    const FName EffectId) const
{
    return EffectDefinitions.Find(EffectId);
}

const FNSAttackVisualDefinition* UNSVisualEffectSubsystem::FindAttackVisualDefinition(
    const FName VisualId) const
{
    if (const FNSAttackVisualDefinition* Definition = AttackDefinitions.Find(VisualId))
        return Definition;
    if (VisualId.ToString().StartsWith(TEXT("unit_enemy_")))
        return AttackDefinitions.Find(TEXT("unit_base_soldier"));
    return AttackDefinitions.Find(TEXT("unit_base_soldier"));
}

void UNSVisualEffectSubsystem::Emit(const ENSVisualEffectType Type, const FVector2D& Start,
    const FVector2D& End, const float Duration)
{
    EmitNamed(NAME_None, Type, Start, End, Duration);
}

void UNSVisualEffectSubsystem::EmitNamed(const FName EffectId,
    const ENSVisualEffectType Type, const FVector2D& Start, const FVector2D& End,
    const float Duration, const float ArcHeight, const float Intensity, const bool bCritical,
    const float StartDelay)
{
    if (FNSVisualEffectScope::IsSuppressed()) return;
    UWorld* World = GetWorld();
    if (!World) return;
    const float Now = World->GetTimeSeconds();

    // Somente ambiencias continuas podem compartilhar uma entrada. Ataques
    // simultaneos no mesmo alvo continuam sendo eventos visuais distintos.
    const bool bContinuous = Type == ENSVisualEffectType::Sand ||
        Type == ENSVisualEffectType::Steam;
    if (bContinuous)
    {
        for (const FNSVisualEffectEvent& Existing : Effects)
        {
            if (Existing.bActive && Existing.Type == Type && Existing.EffectId == EffectId &&
                FVector2D::DistSquared(Existing.End, End) < 0.04f &&
                Now - Existing.StartTime < 0.20f)
            {
                return;
            }
        }
    }

    int32 Slot = INDEX_NONE;
    for (int32 Offset = 0; Offset < Effects.Num(); ++Offset)
    {
        const int32 Candidate = (NextPoolIndex + Offset) % Effects.Num();
        if (!Effects[Candidate].bActive ||
            Now >= Effects[Candidate].StartTime + Effects[Candidate].Duration)
        {
            Slot = Candidate;
            break;
        }
    }
    if (Slot == INDEX_NONE)
    {
        Slot = NextPoolIndex;
        ++RecycledEffects;
    }
    NextPoolIndex = (Slot + 1) % Effects.Num();
    FNSVisualEffectEvent& Effect = Effects[Slot];
    Effect.Type = Type;
    Effect.Start = Start;
    Effect.End = End;
    Effect.StartTime = Now + FMath::Max(0.0f, StartDelay);
    Effect.Duration = FMath::Max(0.12f, Duration);
    Effect.EffectId = EffectId;
    Effect.Seed = static_cast<int32>(NextSerial * 2654435761u);
    Effect.ArcHeight = ArcHeight;
    Effect.Intensity = FMath::Max(0.1f, Intensity);
    if (const FNSVisualEffectDefinition* Definition = FindEffectDefinition(EffectId))
    {
        Effect.Tint = Definition->Tint;
        Effect.LineWidth = Definition->LineWidth;
    }
    else
    {
        Effect.Tint = FLinearColor::White;
        Effect.LineWidth = 4.0f;
    }
    Effect.bCritical = bCritical;
    Effect.bAudioPlayed = false;
    Effect.bActive = true;
    Effect.Serial = NextSerial++;
    ++EmittedEffects;
    PeakActiveEffects = FMath::Max(PeakActiveEffects, GetActiveEffectCount());
}

void UNSVisualEffectSubsystem::EmitUnitAttack(const FName VisualId,
    const FVector2D& Start, const FVector2D& End, const bool bCritical,
    const FName ActionVfxId, const bool bPreferProjectile)
{
    const FNSAttackVisualDefinition* ExplicitProfile = AttackDefinitions.Find(VisualId);
    const FNSAttackVisualDefinition* Profile = ExplicitProfile
        ? ExplicitProfile : FindAttackVisualDefinition(VisualId);
    if (!Profile) return;

    // Action data, not a sprite/profile lookup, decides whether a V2 attack is
    // ranged. Missing art profiles cannot silently turn a real ranged warrior
    // into the legacy soldier melee fallback.
    const bool bProfileTravels =
        NSVisualEffectPrivate::IsTravellingProjectile(Profile->AttackType);
    const bool bUsePrototypeProjectile = bPreferProjectile && !bProfileTravels;
    const ENSVisualEffectType AttackType = bUsePrototypeProjectile
        ? NSVisualEffectPrivate::ResolvePrototypeProjectileType(ActionVfxId)
        : Profile->AttackType;
    const FName AttackEffectId = bUsePrototypeProjectile
        ? (ActionVfxId.IsNone() ? FName(TEXT("prototype_ranged_projectile"))
            : ActionVfxId)
        : Profile->AttackEffectId;
    const FName ImpactEffectId = bUsePrototypeProjectile
        ? FName(*(AttackEffectId.ToString() + TEXT("_impact")))
        : Profile->ImpactEffectId;
    const float Distance = FVector2D::Distance(Start, End);
    const bool bProjectile = NSVisualEffectPrivate::IsTravellingProjectile(AttackType);
    const float TravelDuration = bProjectile
        ? FMath::Clamp(Distance / FMath::Max(1.0f, Profile->VisualSpeed), 0.24f, 0.72f)
        : 0.28f;
    const float ArcHeight = AttackType == ENSVisualEffectType::Mortar
        ? FMath::Max(1.1f, Profile->ArcHeight)
        : Profile->bUseArc ? Profile->ArcHeight : 0.0f;
    EmitNamed(AttackEffectId, AttackType, Start, End,
        TravelDuration, ArcHeight, 1.0f, bCritical);
    const float ImpactDelay = bProjectile ? TravelDuration * 0.78f : 0.06f;
    EmitNamed(ImpactEffectId, Profile->ImpactType, End, End,
        0.30f, 0.0f, bCritical ? 1.35f : 1.0f, bCritical, ImpactDelay);
    if (!Profile->SecondaryEffectId.IsNone())
        EmitNamed(Profile->SecondaryEffectId, Profile->SecondaryType, End, End,
            0.46f, 0.0f, 1.0f, false, ImpactDelay);
}

void UNSVisualEffectSubsystem::EmitAt(const ENSVisualEffectType Type, const FVector2D& Position,
    const float Duration)
{
    Emit(Type, Position, Position, Duration);
}

void UNSVisualEffectSubsystem::GetActiveEffects(TArray<FNSVisualEffectEvent>& OutEffects)
{
    OutEffects.Reset();
    UWorld* World = GetWorld();
    if (!World) return;
    const float Now = World->GetTimeSeconds();
    UNSPrototypeAudioSubsystem* Audio = World->GetSubsystem<UNSPrototypeAudioSubsystem>();
    for (FNSVisualEffectEvent& Effect : Effects)
    {
        if (Effect.bActive && Now >= Effect.StartTime + Effect.Duration)
            Effect.bActive = false;
        if (Effect.bActive && Now >= Effect.StartTime)
        {
            if (!Effect.bAudioPlayed && Audio)
            {
                Audio->PlayEffect(Effect.Type, Effect.Intensity, Effect.bCritical);
                Effect.bAudioPlayed = true;
            }
            OutEffects.Add(Effect);
        }
    }
    OutEffects.Sort([](const FNSVisualEffectEvent& A, const FNSVisualEffectEvent& B)
    {
        return A.Serial < B.Serial;
    });
}

void UNSVisualEffectSubsystem::ClearAllEffects()
{
    for (FNSVisualEffectEvent& Effect : Effects) Effect.bActive = false;
    NextPoolIndex = 0;
}

int32 UNSVisualEffectSubsystem::GetActiveEffectCount()
{
    TArray<FNSVisualEffectEvent> Active;
    GetActiveEffects(Active);
    return Active.Num();
}

int32 UNSVisualEffectSubsystem::GetPendingEffectCount() const
{
    const UWorld* World = GetWorld();
    if (!World) return 0;
    const float Now = World->GetTimeSeconds();
    int32 Pending = 0;
    for (const FNSVisualEffectEvent& Effect : Effects)
        Pending += Effect.bActive && Effect.StartTime > Now;
    return Pending;
}

void UNSVisualEffectSubsystem::EmitGameplayEvent(const FNSVisualGameplayEvent& Event)
{
    if (FNSVisualEffectScope::IsSuppressed()) return;
    GameplayEvents.Add(Event);
    if (GameplayEvents.Num() > 128)
        GameplayEvents.RemoveAt(0, GameplayEvents.Num() - 128, EAllowShrinking::No);
    if (UNSPrototypeAudioSubsystem* Audio = GetWorld()
        ? GetWorld()->GetSubsystem<UNSPrototypeAudioSubsystem>() : nullptr)
    {
        Audio->PlayGameplayEvent(Event.Type, FMath::Clamp(Event.Value, 0.5f, 1.3f));
    }
    GameplayEventDelegate.Broadcast(Event);
}
