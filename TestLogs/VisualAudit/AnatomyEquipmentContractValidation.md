# Anatomy and equipment contract validation

- Result: **PASS_WITH_PENDING_MANUAL_REVIEW**
- Structural pass: **true**
- Runtime promotion authorized: **false** (human review remains mandatory)
- Coverage: 60 active Warriors + 4 base soldiers = 64 rules
- Manual status counts: APPROVED=0, REJECTED=0, REVIEW_REQUIRED=64

## Warnings

- No identity is manually approved yet; structural PASS does not authorize runtime promotion.

## Identities

| Visual ID | Faction | Species | Left hand allowed | Right hand allowed | Max weapons | Max shields | Manual status |
|---|---|---|---|---|---:|---:|---|
| pharaoh_amon_follower | pharaoh | human | tool:incense_censer | focus:amon_staff | 0 | 0 | REVIEW_REQUIRED |
| pharaoh_anubis_blade | pharaoh | human | empty | weapon:funerary_khopesh | 1 | 0 | REVIEW_REQUIRED |
| pharaoh_anubis_hunter | pharaoh | human | weapon:hunting_spear | weapon:hunting_spear | 1 | 0 | REVIEW_REQUIRED |
| pharaoh_bastet_assassin | pharaoh | human | weapon:curved_dagger | weapon:curved_dagger | 2 | 0 | REVIEW_REQUIRED |
| pharaoh_desert_champion | pharaoh | human | weapon:solar_blade | empty | 1 | 0 | REVIEW_REQUIRED |
| pharaoh_embalmer | pharaoh | human | tool:canopic_jar | tool:embalming_hook | 0 | 0 | REVIEW_REQUIRED |
| pharaoh_heka_priest | pharaoh | human | tool:papyrus | focus:heka_staff | 0 | 0 | REVIEW_REQUIRED |
| pharaoh_horus_eye | pharaoh | human | weapon:composite_bow | weapon:composite_bow | 1 | 0 | REVIEW_REQUIRED |
| pharaoh_medjay_warrior | pharaoh | human | shield:small_round_shield | weapon:khopesh | 1 | 1 | REVIEW_REQUIRED |
| pharaoh_nakhtu_aa | pharaoh | human | shield:round_shield | weapon:spear | 1 | 1 | REVIEW_REQUIRED |
| pharaoh_necropolis_sentinel | pharaoh | human | shield:funerary_tower_shield | weapon:short_spear | 1 | 1 | REVIEW_REQUIRED |
| pharaoh_ra_archer | pharaoh | human | weapon:solar_longbow | weapon:solar_longbow | 1 | 0 | REVIEW_REQUIRED |
| pharaoh_sobek_scale | pharaoh | human | shield:round_shield | weapon:khopesh | 1 | 1 | REVIEW_REQUIRED |
| pharaoh_sun_priestess | pharaoh | human | weapon:solar_staff | weapon:solar_staff | 1 | 0 | REVIEW_REQUIRED |
| pharaoh_tahtib_master | pharaoh | human | weapon:tahtib_staff | weapon:tahtib_staff | 1 | 0 | REVIEW_REQUIRED |
| powerful_family_alley_brawler | powerful_family | anthropomorphic_rat | empty | empty | 0 | 0 | REVIEW_REQUIRED |
| powerful_family_bodyguard | powerful_family | anthropomorphic_rat | shield:concealable_riot_shield | weapon:pistol | 1 | 1 | REVIEW_REQUIRED |
| powerful_family_caporegime | powerful_family | anthropomorphic_rat | empty | weapon:pistol | 1 | 0 | REVIEW_REQUIRED |
| powerful_family_consigliere | powerful_family | anthropomorphic_rat | tool:casebook | tool:fountain_pen | 0 | 0 | REVIEW_REQUIRED |
| powerful_family_dock_gunner | powerful_family | anthropomorphic_rat | weapon:submachine_gun | weapon:submachine_gun | 1 | 0 | REVIEW_REQUIRED |
| powerful_family_don | powerful_family | anthropomorphic_rat | empty | tool:command_cane | 0 | 0 | REVIEW_REQUIRED |
| powerful_family_executor | powerful_family | anthropomorphic_rat | empty | weapon:cleaver | 1 | 0 | REVIEW_REQUIRED |
| powerful_family_giant | powerful_family | anthropomorphic_rat | weapon:sledgehammer | weapon:sledgehammer | 1 | 0 | REVIEW_REQUIRED |
| powerful_family_gunslinger | powerful_family | anthropomorphic_rat | empty | weapon:pistol | 1 | 0 | REVIEW_REQUIRED |
| powerful_family_infiltrator | powerful_family | anthropomorphic_rat | empty | weapon:dagger | 1 | 0 | REVIEW_REQUIRED |
| powerful_family_loan_shark | powerful_family | anthropomorphic_rat | tool:debt_ledger | tool:collection_cane | 0 | 0 | REVIEW_REQUIRED |
| powerful_family_medic | powerful_family | anthropomorphic_rat | tool:medical_case | tool:injector | 0 | 0 | REVIEW_REQUIRED |
| powerful_family_professional_killer | powerful_family | anthropomorphic_rat | weapon:scoped_rifle | weapon:scoped_rifle | 1 | 0 | REVIEW_REQUIRED |
| powerful_family_shadow_rat | powerful_family | anthropomorphic_rat | weapon:shadow_dagger | weapon:shadow_dagger | 2 | 0 | REVIEW_REQUIRED |
| powerful_family_shotgunner | powerful_family | anthropomorphic_rat | weapon:shotgun | weapon:shotgun | 1 | 0 | REVIEW_REQUIRED |
| round_table_avalon_hunter | round_table | human | weapon:avalon_shortbow | weapon:avalon_shortbow | 1 | 0 | REVIEW_REQUIRED |
| round_table_avalon_mage | round_table | human | focus:avalon_focus_orb | focus:avalon_wand | 0 | 0 | REVIEW_REQUIRED |
| round_table_avalon_priestess | round_table | human | focus:avalon_orb | focus:avalon_staff | 0 | 0 | REVIEW_REQUIRED |
| round_table_black_knight | round_table | human | empty | weapon:black_longsword | 1 | 0 | REVIEW_REQUIRED |
| round_table_camelot_archer | round_table | human | weapon:camelot_longbow | weapon:camelot_longbow | 1 | 0 | REVIEW_REQUIRED |
| round_table_grail_bearer | round_table | human | focus:holy_grail | focus:pilgrim_staff | 0 | 0 | REVIEW_REQUIRED |
| round_table_grail_knight | round_table | human | shield:grail_shield | weapon:grail_sword | 1 | 1 | REVIEW_REQUIRED |
| round_table_guardian | round_table | human | shield:table_tower_shield | weapon:guardian_spear | 1 | 1 | REVIEW_REQUIRED |
| round_table_iron_knight | round_table | human | shield:iron_shield | weapon:iron_mace | 1 | 1 | REVIEW_REQUIRED |
| round_table_merlin | round_table | human | tool:spellbook | focus:merlin_staff | 0 | 0 | REVIEW_REQUIRED |
| round_table_mist_blade | round_table | human | weapon:mist_dagger | weapon:mist_dagger | 2 | 0 | REVIEW_REQUIRED |
| round_table_royal_archer | round_table | human | weapon:royal_crossbow | weapon:royal_crossbow | 1 | 0 | REVIEW_REQUIRED |
| round_table_sir_gawain | round_table | human | weapon:gawain_greatsword | weapon:gawain_greatsword | 1 | 0 | REVIEW_REQUIRED |
| round_table_sir_lancelot | round_table | human | empty | weapon:lancelot_longsword | 1 | 0 | REVIEW_REQUIRED |
| round_table_sir_percival | round_table | human | weapon:percival_spear | weapon:percival_spear | 1 | 0 | REVIEW_REQUIRED |
| steam_armored_guard | steam | human | shield:armored_tower_shield | weapon:steam_mace | 1 | 1 | REVIEW_REQUIRED |
| steam_bastion_automaton | steam | humanoid_automaton | shield:integrated_bastion_plate | shield:integrated_bastion_plate | 0 | 2 | REVIEW_REQUIRED |
| steam_boiler_worker | steam | human | tool:pipe_wrench | tool:pipe_wrench | 0 | 0 | REVIEW_REQUIRED |
| steam_coal_colossus | steam | humanoid_automaton | empty | empty | 0 | 0 | REVIEW_REQUIRED |
| steam_coil_hunter | steam | human | weapon:coil_crossbow | weapon:coil_crossbow | 1 | 0 | REVIEW_REQUIRED |
| steam_field_mechanic | steam | human | tool:spare_gear | tool:mechanic_wrench | 0 | 0 | REVIEW_REQUIRED |
| steam_field_medic | steam | human | tool:medical_case | tool:injector | 0 | 0 | REVIEW_REQUIRED |
| steam_gear_duelist | steam | human | weapon:gear_blade | weapon:gear_blade | 2 | 0 | REVIEW_REQUIRED |
| steam_pneumatic_agent | steam | human | empty | weapon:pneumatic_rapier | 1 | 0 | REVIEW_REQUIRED |
| steam_pneumatic_hammer | steam | human | weapon:pneumatic_hammer | weapon:pneumatic_hammer | 1 | 0 | REVIEW_REQUIRED |
| steam_pressure_rifleman | steam | human | weapon:pressure_rifle | weapon:pressure_rifle | 1 | 0 | REVIEW_REQUIRED |
| steam_rail_gunner | steam | human | weapon:rail_cannon | weapon:rail_cannon | 1 | 0 | REVIEW_REQUIRED |
| steam_soot_saboteur | steam | human | tool:soot_bomb | weapon:pneumatic_dagger | 1 | 0 | REVIEW_REQUIRED |
| steam_tesla_conductor | steam | human | focus:tesla_conductor_staff | focus:tesla_conductor_staff | 0 | 0 | REVIEW_REQUIRED |
| steam_tesla_engineer | steam | human | tool:coil_controller | tool:tesla_wrench | 0 | 0 | REVIEW_REQUIRED |
| unit_pharaoh_base_soldier | pharaoh | human | shield:round_shield | weapon:spear | 1 | 1 | REVIEW_REQUIRED |
| unit_powerful_family_base_soldier | powerful_family | anthropomorphic_rat | empty | weapon:wooden_baton | 1 | 0 | REVIEW_REQUIRED |
| unit_round_table_base_soldier | round_table | human | shield:heater_shield | weapon:arming_sword | 1 | 1 | REVIEW_REQUIRED |
| unit_steam_base_soldier | steam | human | shield:industrial_buckler | weapon:industrial_baton | 1 | 1 | REVIEW_REQUIRED |

## Candidate asset gates

- `Docs/ArtReferences/Part2/Pharaoh/Pharaoh_Animation_Batch_A*` — **REJECTED**, runtime_allowed=false, matched=6.
  Reason: Lote reprovado por anatomia/equipamento impossivel: quadros incluem personagem com duas espadas e escudo e personagem com espada e escudo fundidos/ocupando a mesma mao. Nenhum arquivo deste lote pode ser promovido ao runtime.
  - `Docs/ArtReferences/Part2/Pharaoh/Pharaoh_Animation_Batch_A_StyleLocked_Candidate_V1.png`
  - `Docs/ArtReferences/Part2/Pharaoh/Pharaoh_Animation_Batch_A_StyleLocked_Chroma_Candidate_V1.png`
  - `Docs/ArtReferences/Part2/Pharaoh/Pharaoh_Animation_Batch_A_StyleLocked_RGBA_Candidate_V1.png`
  - `Docs/ArtReferences/Part2/Pharaoh/Pharaoh_Animation_Batch_A_StyleLocked_RGBA_Candidate_V2.png`
  - `Docs/ArtReferences/Part2/Pharaoh/Pharaoh_Animation_Batch_A_StyleLocked_RGBA_Candidate_V3.png`
  - `Docs/ArtReferences/Part2/Pharaoh/Pharaoh_Animation_Batch_A_StyleLocked_RGBA_Candidate_V4.png`
- `Docs/ArtReferences/Part2/Pharaoh/pharaoh_sobek_scale_AnimationRow_StyleLocked_RGBA_Candidate_V4.png` — **REVIEW_REQUIRED**, runtime_allowed=false, matched=1.
  Reason: Correcao candidata; exige inspeção humana quadro a quadro antes de qualquer aprovacao ou uso no runtime.
  - `Docs/ArtReferences/Part2/Pharaoh/pharaoh_sobek_scale_AnimationRow_StyleLocked_RGBA_Candidate_V4.png`
- `MeuProjeto/Saved/Diagnostics/VisualPart2/Generated/Pharaoh/pharaoh_sun_priestess_AnimationRow_StyleLocked_RGBA_Candidate_V1.png` — **REVIEW_REQUIRED**, runtime_allowed=false, matched=1.
  Reason: Candidata de diagnostico: um unico cajado solar de duas maos, sem escudo ou arma secundaria. A escala e o estilo ainda exigem revisao humana antes de qualquer aprovacao ou uso no runtime.
  - `MeuProjeto/Saved/Diagnostics/VisualPart2/Generated/Pharaoh/pharaoh_sun_priestess_AnimationRow_StyleLocked_RGBA_Candidate_V1.png`
