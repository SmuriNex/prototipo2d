# Auditoria Visual de Personagens — Parte 2 Rework

Fase: **After**

## Resumo

- Identidades logicas: **64** (60 Guerreiros + 4 soldados de base)
- Identidades fisicas em atlas: **80**
- Aparencias runtime unicas: **64**
- Aliases runtime: **0**
- Aliases efetivos no catálogo: **3**
- Divida de identidade (64 - aparencias unicas): **0**
- Carta = tabuleiro: **64/64**
- Carta = primeiro frame de spawn: **64/64**
- Carta = inspecao: **64/64**
- Assets ausentes: **0**
- Perfis de escala runtime explicitos: **64/64**
- Mismatches efetivos Board/Card genuinamente excessivos: **0**
- Revisões humanas obrigatórias: **64**
- Linhas com revisão de família de estilo: **48**
- Lote Pharaoh Animation Batch A no runtime: **nao**

## Limite da automacao

`anatomy_review`, `equipment_review`, semântica, papel, silhueta e coerência de facção ficam em `REVIEW_REQUIRED` quando não existe uma falha objetiva de alias/duplicação. Esta auditoria não afirma que mãos, membros, armas ou escudos são fisicamente coerentes; isso exige revisão humana frame a frame no Unreal.

## Criterios

- `ALIASED`: VisualId logica resolve para outra VisualId fisica.
- `WRONG_IDENTITY`: a identidade logica usa explicitamente a arte de outro ID.
- `DUPLICATED`: duas ou mais identidades logicas compartilham a mesma linha de atlas.
- `WEAK_IDENTITY`: uma duplicacao objetiva impede distinguir a silhueta dos personagens envolvidos.
- `WEAK_STYLE`: somente é aplicado quando uma revisão humana comprova desvio de direção de arte; a automação apenas marca fontes mistas para revisão.
- `BAD_CROP`: alpha chega a 2 px ou menos da borda da celula.
- `BAD_PIVOT`: heuristica extrema de centro horizontal/apoio inferior contra o pivo fixo.
- `BAD_SCALE`: altura efetiva = bounds alpha Idle_0 x BoardScale/PortraitScale fora da faixa dura da faccao; nao depende do nome ou familia do arquivo.
- `MISSING_ASSET`: fonte, dimensao, frames ou alpha obrigatorios ausentes.
- `OK`: nenhuma falha tecnica acima; nao substitui aprovacao artistica humana.

## Contagem por classificacao

- ALIASED: **0**
- BAD_CROP: **0**
- BAD_PIVOT: **0**
- BAD_SCALE: **0**
- DUPLICATED: **0**
- MISSING_ASSET: **0**
- OK: **64**
- WEAK_IDENTITY: **0**
- WEAK_STYLE: **0**
- WRONG_IDENTITY: **0**

## Altura efetiva por faccao

Raw e a altura alpha do Idle_0. Board e Carta/Inspecao aplicam os perfis reais do catalogo. A faixa dura apenas marca um desvio visual realmente excessivo; anatomia, equipamento e estilo continuam em revisao humana.

| Faccao | Raw | Board efetivo | Carta efetiva | Faixa alvo | Faixa dura | Mismatches |
|---|---:|---:|---:|---:|---:|---:|
| Terras do Farao | [0.721875, 0.85] | [0.757969, 0.833] | [0.757969, 0.833] | [0.74, 0.85] | [0.64, 0.92] | 0 |
| Era do Vapor | [0.6, 0.85] | [0.7565, 0.85] | [0.7565, 0.85] | [0.74, 0.86] | [0.64, 0.92] | 0 |
| Tavola Redonda | [0.73125, 0.85] | [0.764344, 0.847875] | [0.764344, 0.847875] | [0.74, 0.85] | [0.64, 0.92] | 0 |
| Poderosa Familia | [0.54375, 0.796875] | [0.663375, 0.8235] | [0.663375, 0.8235] | [0.64, 0.85] | [0.58, 0.92] | 0 |

## Matriz Card ↔ Board ↔ Inspection

| UnitId | Facção | Card | Board | Spawn | Inspection | Alias target | Status |
|---|---|---|---|---|---|---|---|
| `pharaoh_nakhtu_aa` | Pharaoh | OK | OK | OK | OK | `—` | OK |
| `pharaoh_sobek_scale` | Pharaoh | OK | OK | OK | OK | `—` | OK |
| `pharaoh_necropolis_sentinel` | Pharaoh | OK | OK | OK | OK | `—` | OK |
| `pharaoh_medjay_warrior` | Pharaoh | OK | OK | OK | OK | `—` | OK |
| `pharaoh_tahtib_master` | Pharaoh | OK | OK | OK | OK | `—` | OK |
| `pharaoh_desert_champion` | Pharaoh | OK | OK | OK | OK | `—` | OK |
| `pharaoh_bastet_assassin` | Pharaoh | OK | OK | OK | OK | `—` | OK |
| `pharaoh_anubis_hunter` | Pharaoh | OK | OK | OK | OK | `—` | OK |
| `pharaoh_anubis_blade` | Pharaoh | OK | OK | OK | OK | `—` | OK |
| `pharaoh_amon_follower` | Pharaoh | OK | OK | OK | OK | `—` | OK |
| `pharaoh_heka_priest` | Pharaoh | OK | OK | OK | OK | `—` | OK |
| `pharaoh_embalmer` | Pharaoh | OK | OK | OK | OK | `—` | OK |
| `pharaoh_ra_archer` | Pharaoh | OK | OK | OK | OK | `—` | OK |
| `pharaoh_horus_eye` | Pharaoh | OK | OK | OK | OK | `—` | OK |
| `pharaoh_sun_priestess` | Pharaoh | OK | OK | OK | OK | `—` | OK |
| `powerful_family_don` | PowerfulFamily | OK | OK | OK | OK | `—` | OK |
| `powerful_family_bodyguard` | PowerfulFamily | OK | OK | OK | OK | `—` | OK |
| `powerful_family_giant` | PowerfulFamily | OK | OK | OK | OK | `—` | OK |
| `powerful_family_caporegime` | PowerfulFamily | OK | OK | OK | OK | `—` | OK |
| `powerful_family_executor` | PowerfulFamily | OK | OK | OK | OK | `—` | OK |
| `powerful_family_alley_brawler` | PowerfulFamily | OK | OK | OK | OK | `—` | OK |
| `powerful_family_infiltrator` | PowerfulFamily | OK | OK | OK | OK | `—` | OK |
| `powerful_family_shadow_rat` | PowerfulFamily | OK | OK | OK | OK | `—` | OK |
| `powerful_family_professional_killer` | PowerfulFamily | OK | OK | OK | OK | `—` | OK |
| `powerful_family_medic` | PowerfulFamily | OK | OK | OK | OK | `—` | OK |
| `powerful_family_loan_shark` | PowerfulFamily | OK | OK | OK | OK | `—` | OK |
| `powerful_family_consigliere` | PowerfulFamily | OK | OK | OK | OK | `—` | OK |
| `powerful_family_gunslinger` | PowerfulFamily | OK | OK | OK | OK | `—` | OK |
| `powerful_family_shotgunner` | PowerfulFamily | OK | OK | OK | OK | `—` | OK |
| `powerful_family_dock_gunner` | PowerfulFamily | OK | OK | OK | OK | `—` | OK |
| `round_table_guardian` | RoundTable | OK | OK | OK | OK | `—` | OK |
| `round_table_iron_knight` | RoundTable | OK | OK | OK | OK | `—` | OK |
| `round_table_grail_knight` | RoundTable | OK | OK | OK | OK | `—` | OK |
| `round_table_sir_gawain` | RoundTable | OK | OK | OK | OK | `—` | OK |
| `round_table_sir_lancelot` | RoundTable | OK | OK | OK | OK | `—` | OK |
| `round_table_sir_percival` | RoundTable | OK | OK | OK | OK | `—` | OK |
| `round_table_black_knight` | RoundTable | OK | OK | OK | OK | `—` | OK |
| `round_table_avalon_hunter` | RoundTable | OK | OK | OK | OK | `—` | OK |
| `round_table_mist_blade` | RoundTable | OK | OK | OK | OK | `—` | OK |
| `round_table_grail_bearer` | RoundTable | OK | OK | OK | OK | `—` | OK |
| `round_table_avalon_priestess` | RoundTable | OK | OK | OK | OK | `—` | OK |
| `round_table_merlin` | RoundTable | OK | OK | OK | OK | `—` | OK |
| `round_table_camelot_archer` | RoundTable | OK | OK | OK | OK | `—` | OK |
| `round_table_royal_archer` | RoundTable | OK | OK | OK | OK | `—` | OK |
| `round_table_avalon_mage` | RoundTable | OK | OK | OK | OK | `—` | OK |
| `steam_armored_guard` | Steam | OK | OK | OK | OK | `—` | OK |
| `steam_bastion_automaton` | Steam | OK | OK | OK | OK | `—` | OK |
| `steam_coal_colossus` | Steam | OK | OK | OK | OK | `—` | OK |
| `steam_boiler_worker` | Steam | OK | OK | OK | OK | `—` | OK |
| `steam_pneumatic_hammer` | Steam | OK | OK | OK | OK | `—` | OK |
| `steam_gear_duelist` | Steam | OK | OK | OK | OK | `—` | OK |
| `steam_soot_saboteur` | Steam | OK | OK | OK | OK | `—` | OK |
| `steam_pneumatic_agent` | Steam | OK | OK | OK | OK | `—` | OK |
| `steam_coil_hunter` | Steam | OK | OK | OK | OK | `—` | OK |
| `steam_tesla_engineer` | Steam | OK | OK | OK | OK | `—` | OK |
| `steam_field_medic` | Steam | OK | OK | OK | OK | `—` | OK |
| `steam_field_mechanic` | Steam | OK | OK | OK | OK | `—` | OK |
| `steam_pressure_rifleman` | Steam | OK | OK | OK | OK | `—` | OK |
| `steam_rail_gunner` | Steam | OK | OK | OK | OK | `—` | OK |
| `steam_tesla_conductor` | Steam | OK | OK | OK | OK | `—` | OK |
| `unit_base_soldier_pharaoh` | Pharaoh | OK | OK | OK | OK | `—` | OK |
| `unit_base_soldier_steam` | Steam | OK | OK | OK | OK | `—` | OK |
| `unit_round_table_base_soldier` | RoundTable | OK | OK | OK | OK | `—` | OK |
| `unit_powerful_family_base_soldier` | PowerfulFamily | OK | OK | OK | OK | `—` | OK |

## Matriz técnica completa por facção

Cada roster contém todas as identidades jogáveis e o soldado da Base. `REVIEW_REQUIRED` não é aprovação: é uma revisão humana obrigatória de conceito, papel, silhueta, facção, estilo, anatomia e equipamento.

### Terras do Farao

| UnitId | Nome | Papel | VisualId | CardVisualId | Alias target | Texture / atlas / sprite | Crop | Pivot | Escala | Estilo | Status |
|---|---|---|---|---|---|---|---|---|---|---|---|
| `pharaoh_nakhtu_aa` | Nakhtu-Aa | Tank | `pharaoh_nakhtu_aa` | `pharaoh_nakhtu_aa` | `—` | `Content/Art/Units/Pharaoh/Part2_Rework/pharaoh_nakhtu_aa_AnimationRow_StyleLocked_V2.png` / `PharaohPart2IndividualRows` / runtime texture row | OK | OK | raw 0.847 -> B 0.830 / C 0.830 (OK) | REVIEW_REQUIRED_MIXED_SOURCE_FAMILIES | OK |
| `pharaoh_sobek_scale` | Escama de Sobek | Tank / Duelist | `pharaoh_sobek_scale` | `pharaoh_sobek_scale` | `—` | `Content/Art/Units/Pharaoh/Part2_Rework/pharaoh_sobek_scale_AnimationRow_StyleLocked_V1.png` / `PharaohPart2IndividualRows` / runtime texture row | OK | OK | raw 0.850 -> B 0.825 / C 0.825 (OK) | REVIEW_REQUIRED_MIXED_SOURCE_FAMILIES | OK |
| `pharaoh_necropolis_sentinel` | Sentinela da Necrópole | Tank | `pharaoh_necropolis_sentinel` | `pharaoh_necropolis_sentinel` | `—` | `Content/Art/Units/Pharaoh/Part2_Rework/pharaoh_necropolis_sentinel_AnimationRow_StyleLocked_V1.png` / `PharaohPart2IndividualRows` / runtime texture row | OK | OK | raw 0.844 -> B 0.827 / C 0.827 (OK) | REVIEW_REQUIRED_MIXED_SOURCE_FAMILIES | OK |
| `pharaoh_medjay_warrior` | Guerreiro Medjay | Duelist | `pharaoh_medjay_warrior` | `pharaoh_medjay_warrior` | `—` | `Content/Art/Units/Pharaoh/Part2_Rework/pharaoh_medjay_warrior_AnimationRow_StyleLocked_V2.png` / `PharaohPart2IndividualRows` / runtime texture row | OK | OK | raw 0.844 -> B 0.802 / C 0.802 (OK) | REVIEW_REQUIRED_MIXED_SOURCE_FAMILIES | OK |
| `pharaoh_tahtib_master` | Mestre de Tahtib | Duelist | `pharaoh_tahtib_master` | `pharaoh_tahtib_master` | `—` | `Content/Art/Units/Pharaoh/Part2_Rework/pharaoh_tahtib_master_AnimationRow_StyleLocked_V1.png` / `PharaohPart2IndividualRows` / runtime texture row | OK | OK | raw 0.850 -> B 0.807 / C 0.807 (OK) | REVIEW_REQUIRED_MIXED_SOURCE_FAMILIES | OK |
| `pharaoh_desert_champion` | Campeão do Deserto | Duelist | `pharaoh_desert_champion` | `pharaoh_desert_champion` | `—` | `Content/Art/Units/Pharaoh/Part2_Rework/pharaoh_desert_champion_AnimationRow_StyleLocked_V1.png` / `PharaohPart2IndividualRows` / runtime texture row | OK | OK | raw 0.850 -> B 0.833 / C 0.833 (OK) | REVIEW_REQUIRED_MIXED_SOURCE_FAMILIES | OK |
| `pharaoh_bastet_assassin` | Assassina de Bastet | Assassin | `pharaoh_bastet_assassin` | `pharaoh_bastet_assassin` | `—` | `Content/Art/Units/Pharaoh/Part2_Rework/pharaoh_bastet_assassin_AnimationRow_StyleLocked_V1.png` / `PharaohPart2IndividualRows` / runtime texture row | OK | OK | raw 0.850 -> B 0.790 / C 0.790 (OK) | REVIEW_REQUIRED_MIXED_SOURCE_FAMILIES | OK |
| `pharaoh_anubis_hunter` | Caçador de Anúbis | Assassin | `pharaoh_anubis_hunter` | `pharaoh_anubis_hunter` | `—` | `Content/Art/Units/Pharaoh/Part2_Rework/pharaoh_anubis_hunter_AnimationRow_StyleLocked_V1.png` / `PharaohPart2IndividualRows` / runtime texture row | OK | OK | raw 0.828 -> B 0.787 / C 0.787 (OK) | REVIEW_REQUIRED_MIXED_SOURCE_FAMILIES | OK |
| `pharaoh_anubis_blade` | Lâmina de Anúbis | Assassin | `pharaoh_anubis_blade` | `pharaoh_anubis_blade` | `—` | `Content/Art/Units/Pharaoh/Part2_Rework/pharaoh_anubis_blade_AnimationRow_StyleLocked_V1.png` / `PharaohPart2IndividualRows` / runtime texture row | OK | OK | raw 0.850 -> B 0.807 / C 0.807 (OK) | REVIEW_REQUIRED_MIXED_SOURCE_FAMILIES | OK |
| `pharaoh_amon_follower` | Seguidor de Amon | Support | `pharaoh_amon_follower` | `pharaoh_amon_follower` | `—` | `Content/Art/Units/Pharaoh/Part2_Rework/pharaoh_amon_follower_AnimationRow_StyleLocked_V1.png` / `PharaohPart2IndividualRows` / runtime texture row | OK | OK | raw 0.850 -> B 0.782 / C 0.782 (OK) | REVIEW_REQUIRED_MIXED_SOURCE_FAMILIES | OK |
| `pharaoh_heka_priest` | Sacerdote de Heka | Support | `pharaoh_heka_priest` | `pharaoh_heka_priest` | `—` | `Content/Art/Units/Pharaoh/Part2_Rework/pharaoh_heka_priest_AnimationRow_StyleLocked_V1.png` / `PharaohPart2IndividualRows` / runtime texture row | OK | OK | raw 0.850 -> B 0.782 / C 0.782 (OK) | REVIEW_REQUIRED_MIXED_SOURCE_FAMILIES | OK |
| `pharaoh_embalmer` | Embalsamador | Support | `pharaoh_embalmer` | `pharaoh_embalmer` | `—` | `Content/Art/Units/Pharaoh/Part2_Rework/pharaoh_embalmer_AnimationRow_StyleLocked_V1.png` / `PharaohPart2IndividualRows` / runtime texture row | OK | OK | raw 0.850 -> B 0.782 / C 0.782 (OK) | REVIEW_REQUIRED_MIXED_SOURCE_FAMILIES | OK |
| `pharaoh_ra_archer` | Arqueiro de Rá | Marksman | `pharaoh_ra_archer` | `pharaoh_ra_archer` | `—` | `Content/Art/Units/Pharaoh/Part2_Rework/pharaoh_ra_archer_AnimationRow_StyleLocked_V2.png` / `PharaohPart2IndividualRows` / runtime texture row | OK | OK | raw 0.847 -> B 0.779 / C 0.779 (OK) | REVIEW_REQUIRED_MIXED_SOURCE_FAMILIES | OK |
| `pharaoh_horus_eye` | Olho de Hórus | Marksman | `pharaoh_horus_eye` | `pharaoh_horus_eye` | `—` | `Content/Art/Units/Pharaoh/Part2_Rework/pharaoh_horus_eye_AnimationRow_StyleLocked_V2.png` / `PharaohPart2IndividualRows` / runtime texture row | OK | OK | raw 0.847 -> B 0.779 / C 0.779 (OK) | REVIEW_REQUIRED_MIXED_SOURCE_FAMILIES | OK |
| `pharaoh_sun_priestess` | Sacerdotisa do Sol | Marksman | `pharaoh_sun_priestess` | `pharaoh_sun_priestess` | `—` | `Content/Art/Units/Pharaoh/Part2_Rework/pharaoh_sun_priestess_AnimationRow_StyleLocked_V1.png` / `PharaohPart2IndividualRows` / runtime texture row | OK | OK | raw 0.850 -> B 0.773 / C 0.773 (OK) | REVIEW_REQUIRED_MIXED_SOURCE_FAMILIES | OK |
| `unit_base_soldier_pharaoh` | Soldado da Base - Terras do Farao | BaseSoldier | `unit_base_soldier_pharaoh` | `unit_base_soldier_pharaoh` | `—` | `Content/Art/Units/Pharaoh/Units_Pharaoh_Animation_Isolated_V2.png` / `Pharaoh` / S_unit_base_soldier_pharaoh_Idle_0, S_unit_base_soldier_pharaoh_Idle_1, S_unit_base_soldier_pharaoh_Walk_0, S_unit_base_soldier_pharaoh_Walk_1 | OK | OK | raw 0.722 -> B 0.758 / C 0.758 (OK) | REVIEW_REQUIRED_MIXED_SOURCE_FAMILIES | OK |

### Era do Vapor

| UnitId | Nome | Papel | VisualId | CardVisualId | Alias target | Texture / atlas / sprite | Crop | Pivot | Escala | Estilo | Status |
|---|---|---|---|---|---|---|---|---|---|---|---|
| `steam_armored_guard` | Guarda Blindado | Tank | `steam_armored_guard` | `steam_armored_guard` | `—` | `Content/Art/Units/Steam/Part2_Rework/steam_armored_guard_AnimationRow_StyleLocked_V2.png` / `SteamPart2IndividualRows` / runtime texture row | OK | OK | raw 0.847 -> B 0.830 / C 0.830 (OK) | REVIEW_REQUIRED_MIXED_SOURCE_FAMILIES | OK |
| `steam_bastion_automaton` | Autômato Bastião | Tank | `steam_bastion_automaton` | `steam_bastion_automaton` | `—` | `Content/Art/Units/Steam/Part2_Rework/steam_bastion_automaton_AnimationRow_StyleLocked_V2.png` / `SteamPart2IndividualRows` / runtime texture row | OK | OK | raw 0.850 -> B 0.850 / C 0.850 (OK) | REVIEW_REQUIRED_MIXED_SOURCE_FAMILIES | OK |
| `steam_coal_colossus` | Colosso a Carvão | Tank / Duelist | `steam_coal_colossus` | `steam_coal_colossus` | `—` | `Content/Art/Units/Steam/Units_Steam_Animation_StyleLocked_V4.png` / `Steam` / S_steam_coal_colossus_Idle_0, S_steam_coal_colossus_Idle_1, S_steam_coal_colossus_Walk_0, S_steam_coal_colossus_Walk_1 | OK | OK | raw 0.647 -> B 0.841 / C 0.841 (OK) | REVIEW_REQUIRED_MIXED_SOURCE_FAMILIES | OK |
| `steam_boiler_worker` | Operário da Caldeira | Duelist | `steam_boiler_worker` | `steam_boiler_worker` | `—` | `Content/Art/Units/Steam/Units_Steam_Animation_StyleLocked_V4.png` / `Steam` / S_steam_boiler_worker_Idle_0, S_steam_boiler_worker_Idle_1, S_steam_boiler_worker_Walk_0, S_steam_boiler_worker_Walk_1 | OK | OK | raw 0.600 -> B 0.792 / C 0.792 (OK) | REVIEW_REQUIRED_MIXED_SOURCE_FAMILIES | OK |
| `steam_pneumatic_hammer` | Martelo Pneumático | Duelist / Tank | `steam_pneumatic_hammer` | `steam_pneumatic_hammer` | `—` | `Content/Art/Units/Steam/Part2_Rework/steam_pneumatic_hammer_AnimationRow_StyleLocked_V2.png` / `SteamPart2IndividualRows` / runtime texture row | OK | OK | raw 0.844 -> B 0.844 / C 0.844 (OK) | REVIEW_REQUIRED_MIXED_SOURCE_FAMILIES | OK |
| `steam_gear_duelist` | Duelista de Engrenagens | Duelist | `steam_gear_duelist` | `steam_gear_duelist` | `—` | `Content/Art/Units/Steam/Part2_Rework/steam_gear_duelist_AnimationRow_StyleLocked_V2.png` / `SteamPart2IndividualRows` / runtime texture row | OK | OK | raw 0.844 -> B 0.793 / C 0.793 (OK) | REVIEW_REQUIRED_MIXED_SOURCE_FAMILIES | OK |
| `steam_soot_saboteur` | Sabotador de Fuligem | Assassin | `steam_soot_saboteur` | `steam_soot_saboteur` | `—` | `Content/Art/Units/Steam/Units_Steam_NewWarriors_Isolated_V2.png` / `SteamNew` / S_steam_soot_saboteur_Idle_0, S_steam_soot_saboteur_Idle_1, S_steam_soot_saboteur_Walk_0, S_steam_soot_saboteur_Walk_1 | OK | OK | raw 0.797 -> B 0.757 / C 0.757 (OK) | REVIEW_REQUIRED_MIXED_SOURCE_FAMILIES | OK |
| `steam_pneumatic_agent` | Agente Pneumático | Assassin | `steam_pneumatic_agent` | `steam_pneumatic_agent` | `—` | `Content/Art/Units/Steam/Part2_Rework/steam_pneumatic_agent_AnimationRow_StyleLocked_V2.png` / `SteamPart2IndividualRows` / runtime texture row | OK | OK | raw 0.850 -> B 0.756 / C 0.756 (OK) | REVIEW_REQUIRED_MIXED_SOURCE_FAMILIES | OK |
| `steam_coil_hunter` | Caçador de Bobinas | Assassin | `steam_coil_hunter` | `steam_coil_hunter` | `—` | `Content/Art/Units/Steam/Part2_Rework/steam_coil_hunter_AnimationRow_StyleLocked_V2.png` / `SteamPart2IndividualRows` / runtime texture row | OK | OK | raw 0.847 -> B 0.779 / C 0.779 (OK) | REVIEW_REQUIRED_MIXED_SOURCE_FAMILIES | OK |
| `steam_tesla_engineer` | Engenheira Tesla | Support | `steam_tesla_engineer` | `steam_tesla_engineer` | `—` | `Content/Art/Units/Steam/Units_Steam_NewWarriors_Isolated_V2.png` / `SteamNew` / S_steam_tesla_engineer_Idle_0, S_steam_tesla_engineer_Idle_1, S_steam_tesla_engineer_Walk_0, S_steam_tesla_engineer_Walk_1 | OK | OK | raw 0.731 -> B 0.790 / C 0.790 (OK) | REVIEW_REQUIRED_MIXED_SOURCE_FAMILIES | OK |
| `steam_field_medic` | Médica de Campanha | Support | `steam_field_medic` | `steam_field_medic` | `—` | `Content/Art/Units/Steam/Units_Steam_NewWarriors_Isolated_V2.png` / `SteamNew` / S_steam_field_medic_Idle_0, S_steam_field_medic_Idle_1, S_steam_field_medic_Walk_0, S_steam_field_medic_Walk_1 | OK | OK | raw 0.781 -> B 0.781 / C 0.781 (OK) | REVIEW_REQUIRED_MIXED_SOURCE_FAMILIES | OK |
| `steam_field_mechanic` | Mecânico de Campo | Support | `steam_field_mechanic` | `steam_field_mechanic` | `—` | `Content/Art/Units/Steam/Part2_Rework/steam_field_mechanic_AnimationRow_StyleLocked_V2.png` / `SteamPart2IndividualRows` / runtime texture row | OK | OK | raw 0.844 -> B 0.776 / C 0.776 (OK) | REVIEW_REQUIRED_MIXED_SOURCE_FAMILIES | OK |
| `steam_pressure_rifleman` | Fuzileiro de Pressão | Marksman | `steam_pressure_rifleman` | `steam_pressure_rifleman` | `—` | `Content/Art/Units/Steam/Units_Steam_Animation_StyleLocked_V4.png` / `Steam` / S_steam_pressure_rifleman_Idle_0, S_steam_pressure_rifleman_Idle_1, S_steam_pressure_rifleman_Walk_0, S_steam_pressure_rifleman_Walk_1 | OK | OK | raw 0.669 -> B 0.782 / C 0.782 (OK) | REVIEW_REQUIRED_MIXED_SOURCE_FAMILIES | OK |
| `steam_rail_gunner` | Artilheiro de Trilhos | Marksman | `steam_rail_gunner` | `steam_rail_gunner` | `—` | `Content/Art/Units/Steam/Units_Steam_NewWarriors_Isolated_V2.png` / `SteamNew` / S_steam_rail_gunner_Idle_0, S_steam_rail_gunner_Idle_1, S_steam_rail_gunner_Walk_0, S_steam_rail_gunner_Walk_1 | OK | OK | raw 0.841 -> B 0.799 / C 0.799 (OK) | REVIEW_REQUIRED_MIXED_SOURCE_FAMILIES | OK |
| `steam_tesla_conductor` | Condutor Tesla | Marksman / Support | `steam_tesla_conductor` | `steam_tesla_conductor` | `—` | `Content/Art/Units/Steam/Part2_Rework/steam_tesla_conductor_AnimationRow_StyleLocked_V2.png` / `SteamPart2IndividualRows` / runtime texture row | OK | OK | raw 0.850 -> B 0.782 / C 0.782 (OK) | REVIEW_REQUIRED_MIXED_SOURCE_FAMILIES | OK |
| `unit_base_soldier_steam` | Soldado da Base - Era do Vapor | BaseSoldier | `unit_base_soldier_steam` | `unit_base_soldier_steam` | `—` | `Content/Art/Units/Steam/Units_Steam_Animation_StyleLocked_V4.png` / `Steam` / S_unit_base_soldier_steam_Idle_0, S_unit_base_soldier_steam_Idle_1, S_unit_base_soldier_steam_Walk_0, S_unit_base_soldier_steam_Walk_1 | OK | OK | raw 0.734 -> B 0.764 / C 0.764 (OK) | REVIEW_REQUIRED_MIXED_SOURCE_FAMILIES | OK |

### Tavola Redonda

| UnitId | Nome | Papel | VisualId | CardVisualId | Alias target | Texture / atlas / sprite | Crop | Pivot | Escala | Estilo | Status |
|---|---|---|---|---|---|---|---|---|---|---|---|
| `round_table_guardian` | Guardião da Távola | Tank | `round_table_guardian` | `round_table_guardian` | `—` | `Content/Art/Units/RoundTable/Part2_Rework/round_table_guardian_AnimationRow_StyleLocked_V2.png` / `RoundTablePart2IndividualRows` / runtime texture row | OK | OK | raw 0.847 -> B 0.830 / C 0.830 (OK) | REVIEW_REQUIRED_MIXED_SOURCE_FAMILIES | OK |
| `round_table_iron_knight` | Cavaleiro de Ferro | Tank | `round_table_iron_knight` | `round_table_iron_knight` | `—` | `Content/Art/Units/RoundTable/Part2_Rework/round_table_iron_knight_AnimationRow_StyleLocked_V2.png` / `RoundTablePart2IndividualRows` / runtime texture row | OK | OK | raw 0.847 -> B 0.821 / C 0.821 (OK) | REVIEW_REQUIRED_MIXED_SOURCE_FAMILIES | OK |
| `round_table_grail_knight` | Cavaleiro do Graal | Tank / Support | `round_table_grail_knight` | `round_table_grail_knight` | `—` | `Content/Art/Units/RoundTable/Part2_Rework/round_table_grail_knight_AnimationRow_StyleLocked_V2.png` / `RoundTablePart2IndividualRows` / runtime texture row | OK | OK | raw 0.847 -> B 0.821 / C 0.821 (OK) | REVIEW_REQUIRED_MIXED_SOURCE_FAMILIES | OK |
| `round_table_sir_gawain` | Sir Gawain | Duelist | `round_table_sir_gawain` | `round_table_sir_gawain` | `—` | `Content/Art/Units/RoundTable/Units_RoundTable_Animation_StyleLocked_V3.png` / `RoundTable` / S_round_table_sir_gawain_Idle_0, S_round_table_sir_gawain_Idle_1, S_round_table_sir_gawain_Walk_0, S_round_table_sir_gawain_Walk_1 | OK | OK | raw 0.734 -> B 0.823 / C 0.823 (OK) | REVIEW_REQUIRED_MIXED_SOURCE_FAMILIES | OK |
| `round_table_sir_lancelot` | Sir Lancelot | Duelist / Assassin | `round_table_sir_lancelot` | `round_table_sir_lancelot` | `—` | `Content/Art/Units/RoundTable/Units_RoundTable_Animation_StyleLocked_V3.png` / `RoundTable` / S_round_table_sir_lancelot_Idle_0, S_round_table_sir_lancelot_Idle_1, S_round_table_sir_lancelot_Walk_0, S_round_table_sir_lancelot_Walk_1 | OK | OK | raw 0.744 -> B 0.848 / C 0.848 (OK) | REVIEW_REQUIRED_MIXED_SOURCE_FAMILIES | OK |
| `round_table_sir_percival` | Sir Percival | Duelist | `round_table_sir_percival` | `round_table_sir_percival` | `—` | `Content/Art/Units/RoundTable/Units_RoundTable_NewWarriors_StyleLocked_V3.png` / `RoundTableNew` / S_round_table_sir_percival_Idle_0, S_round_table_sir_percival_Idle_1, S_round_table_sir_percival_Walk_0, S_round_table_sir_percival_Walk_1 | OK | OK | raw 0.844 -> B 0.810 / C 0.810 (OK) | REVIEW_REQUIRED_MIXED_SOURCE_FAMILIES | OK |
| `round_table_black_knight` | Cavaleiro Negro | Assassin | `round_table_black_knight` | `round_table_black_knight` | `—` | `Content/Art/Units/RoundTable/Units_RoundTable_NewWarriors_StyleLocked_V3.png` / `RoundTableNew` / S_round_table_black_knight_Idle_0, S_round_table_black_knight_Idle_1, S_round_table_black_knight_Walk_0, S_round_table_black_knight_Walk_1 | OK | OK | raw 0.775 -> B 0.829 / C 0.829 (OK) | REVIEW_REQUIRED_MIXED_SOURCE_FAMILIES | OK |
| `round_table_avalon_hunter` | Caçador de Avalon | Assassin | `round_table_avalon_hunter` | `round_table_avalon_hunter` | `—` | `Content/Art/Units/RoundTable/Part2_Rework/round_table_avalon_hunter_AnimationRow_StyleLocked_V2.png` / `RoundTablePart2IndividualRows` / runtime texture row | OK | OK | raw 0.850 -> B 0.773 / C 0.773 (OK) | REVIEW_REQUIRED_MIXED_SOURCE_FAMILIES | OK |
| `round_table_mist_blade` | Lâmina da Névoa | Assassin | `round_table_mist_blade` | `round_table_mist_blade` | `—` | `Content/Art/Units/RoundTable/Part2_Rework/round_table_mist_blade_AnimationRow_StyleLocked_V2.png` / `RoundTablePart2IndividualRows` / runtime texture row | OK | OK | raw 0.844 -> B 0.768 / C 0.768 (OK) | REVIEW_REQUIRED_MIXED_SOURCE_FAMILIES | OK |
| `round_table_grail_bearer` | Portador do Graal | Support | `round_table_grail_bearer` | `round_table_grail_bearer` | `—` | `Content/Art/Units/RoundTable/Part2_Rework/round_table_grail_bearer_AnimationRow_StyleLocked_V2.png` / `RoundTablePart2IndividualRows` / runtime texture row | OK | OK | raw 0.847 -> B 0.779 / C 0.779 (OK) | REVIEW_REQUIRED_MIXED_SOURCE_FAMILIES | OK |
| `round_table_avalon_priestess` | Sacerdotisa de Avalon | Support | `round_table_avalon_priestess` | `round_table_avalon_priestess` | `—` | `Content/Art/Units/RoundTable/Part2_Rework/round_table_avalon_priestess_AnimationRow_StyleLocked_V2.png` / `RoundTablePart2IndividualRows` / runtime texture row | OK | OK | raw 0.847 -> B 0.779 / C 0.779 (OK) | REVIEW_REQUIRED_MIXED_SOURCE_FAMILIES | OK |
| `round_table_merlin` | Merlin | Support | `round_table_merlin` | `round_table_merlin` | `—` | `Content/Art/Units/RoundTable/Units_RoundTable_Animation_StyleLocked_V3.png` / `RoundTable` / S_round_table_merlin_Idle_0, S_round_table_merlin_Idle_1, S_round_table_merlin_Walk_0, S_round_table_merlin_Walk_1 | OK | OK | raw 0.731 -> B 0.782 / C 0.782 (OK) | REVIEW_REQUIRED_MIXED_SOURCE_FAMILIES | OK |
| `round_table_camelot_archer` | Arqueiro de Camelot | Marksman | `round_table_camelot_archer` | `round_table_camelot_archer` | `—` | `Content/Art/Units/RoundTable/Part2_Rework/round_table_camelot_archer_AnimationRow_StyleLocked_V2.png` / `RoundTablePart2IndividualRows` / runtime texture row | OK | OK | raw 0.850 -> B 0.773 / C 0.773 (OK) | REVIEW_REQUIRED_MIXED_SOURCE_FAMILIES | OK |
| `round_table_royal_archer` | Arqueiro Real | Marksman | `round_table_royal_archer` | `round_table_royal_archer` | `—` | `Content/Art/Units/RoundTable/Units_RoundTable_NewWarriors_StyleLocked_V3.png` / `RoundTableNew` / S_round_table_royal_archer_Idle_0, S_round_table_royal_archer_Idle_1, S_round_table_royal_archer_Walk_0, S_round_table_royal_archer_Walk_1 | OK | OK | raw 0.844 -> B 0.776 / C 0.776 (OK) | REVIEW_REQUIRED_MIXED_SOURCE_FAMILIES | OK |
| `round_table_avalon_mage` | Feiticeiro de Avalon | Marksman / Support | `round_table_avalon_mage` | `round_table_avalon_mage` | `—` | `Content/Art/Units/RoundTable/Part2_Rework/round_table_avalon_mage_AnimationRow_StyleLocked_V2.png` / `RoundTablePart2IndividualRows` / runtime texture row | OK | OK | raw 0.850 -> B 0.782 / C 0.782 (OK) | REVIEW_REQUIRED_MIXED_SOURCE_FAMILIES | OK |
| `unit_round_table_base_soldier` | Soldado da Base - Tavola Redonda | BaseSoldier | `unit_round_table_base_soldier` | `unit_round_table_base_soldier` | `—` | `Content/Art/Units/RoundTable/Units_RoundTable_Animation_StyleLocked_V3.png` / `RoundTable` / S_unit_round_table_base_soldier_Idle_0, S_unit_round_table_base_soldier_Idle_1, S_unit_round_table_base_soldier_Walk_0, S_unit_round_table_base_soldier_Walk_1 | OK | OK | raw 0.822 -> B 0.764 / C 0.764 (OK) | REVIEW_REQUIRED_MIXED_SOURCE_FAMILIES | OK |

### Poderosa Familia

| UnitId | Nome | Papel | VisualId | CardVisualId | Alias target | Texture / atlas / sprite | Crop | Pivot | Escala | Estilo | Status |
|---|---|---|---|---|---|---|---|---|---|---|---|
| `powerful_family_don` | Don da Familia | Tank / Support | `powerful_family_don` | `powerful_family_don` | `—` | `Content/Art/Units/PowerfulFamily/Units_PowerfulFamily_Rats_Animation_StyleLocked_V2.png` / `PowerfulFamily` / S_powerful_family_don_Idle_0, S_powerful_family_don_Idle_1, S_powerful_family_don_Walk_0, S_powerful_family_don_Walk_1 | OK | OK | raw 0.694 -> B 0.770 / C 0.770 (OK) | REVIEW_REQUIRED | OK |
| `powerful_family_bodyguard` | Guarda-Costas | Tank | `powerful_family_bodyguard` | `powerful_family_bodyguard` | `—` | `Content/Art/Units/PowerfulFamily/Units_PowerfulFamily_Rats_Animation_StyleLocked_V2.png` / `PowerfulFamily` / S_powerful_family_bodyguard_Idle_0, S_powerful_family_bodyguard_Idle_1, S_powerful_family_bodyguard_Walk_0, S_powerful_family_bodyguard_Walk_1 | OK | OK | raw 0.694 -> B 0.791 / C 0.791 (OK) | REVIEW_REQUIRED | OK |
| `powerful_family_giant` | Gigante da Familia | Tank / Duelist | `powerful_family_giant` | `powerful_family_giant` | `—` | `Content/Art/Units/PowerfulFamily/Units_PowerfulFamily_Rats_Animation_StyleLocked_V2.png` / `PowerfulFamily` / S_powerful_family_giant_Idle_0, S_powerful_family_giant_Idle_1, S_powerful_family_giant_Walk_0, S_powerful_family_giant_Walk_1 | OK | OK | raw 0.675 -> B 0.824 / C 0.824 (OK) | REVIEW_REQUIRED | OK |
| `powerful_family_caporegime` | Caporegime | Duelist | `powerful_family_caporegime` | `powerful_family_caporegime` | `—` | `Content/Art/Units/PowerfulFamily/Units_PowerfulFamily_Rats_Animation_StyleLocked_V2.png` / `PowerfulFamily` / S_powerful_family_caporegime_Idle_0, S_powerful_family_caporegime_Idle_1, S_powerful_family_caporegime_Walk_0, S_powerful_family_caporegime_Walk_1 | OK | OK | raw 0.644 -> B 0.760 / C 0.760 (OK) | REVIEW_REQUIRED | OK |
| `powerful_family_executor` | Executor da Familia | Duelist / Assassin | `powerful_family_executor` | `powerful_family_executor` | `—` | `Content/Art/Units/PowerfulFamily/Units_PowerfulFamily_Rats_Animation_StyleLocked_V2.png` / `PowerfulFamily` / S_powerful_family_executor_Idle_0, S_powerful_family_executor_Idle_1, S_powerful_family_executor_Walk_0, S_powerful_family_executor_Walk_1 | OK | OK | raw 0.697 -> B 0.780 / C 0.780 (OK) | REVIEW_REQUIRED | OK |
| `powerful_family_alley_brawler` | Brigao do Beco | Duelist | `powerful_family_alley_brawler` | `powerful_family_alley_brawler` | `—` | `Content/Art/Units/PowerfulFamily/Units_PowerfulFamily_Rats_Animation_StyleLocked_V2.png` / `PowerfulFamily` / S_powerful_family_alley_brawler_Idle_0, S_powerful_family_alley_brawler_Idle_1, S_powerful_family_alley_brawler_Walk_0, S_powerful_family_alley_brawler_Walk_1 | OK | OK | raw 0.662 -> B 0.762 / C 0.762 (OK) | REVIEW_REQUIRED | OK |
| `powerful_family_infiltrator` | Infiltrador | Assassin | `powerful_family_infiltrator` | `powerful_family_infiltrator` | `—` | `Content/Art/Units/PowerfulFamily/Units_PowerfulFamily_Rats_Animation_StyleLocked_V2.png` / `PowerfulFamily` / S_powerful_family_infiltrator_Idle_0, S_powerful_family_infiltrator_Idle_1, S_powerful_family_infiltrator_Walk_0, S_powerful_family_infiltrator_Walk_1 | OK | OK | raw 0.544 -> B 0.663 / C 0.663 (OK) | REVIEW_REQUIRED | OK |
| `powerful_family_shadow_rat` | Rato da Sombra | Assassin | `powerful_family_shadow_rat` | `powerful_family_shadow_rat` | `—` | `Content/Art/Units/PowerfulFamily/Units_PowerfulFamily_Rats_Animation_StyleLocked_V2.png` / `PowerfulFamily` / S_powerful_family_shadow_rat_Idle_0, S_powerful_family_shadow_rat_Idle_1, S_powerful_family_shadow_rat_Walk_0, S_powerful_family_shadow_rat_Walk_1 | OK | OK | raw 0.678 -> B 0.746 / C 0.746 (OK) | REVIEW_REQUIRED | OK |
| `powerful_family_professional_killer` | Matador Profissional | Assassin | `powerful_family_professional_killer` | `powerful_family_professional_killer` | `—` | `Content/Art/Units/PowerfulFamily/Units_PowerfulFamily_Rats_Animation_StyleLocked_V2.png` / `PowerfulFamily` / S_powerful_family_professional_killer_Idle_0, S_powerful_family_professional_killer_Idle_1, S_powerful_family_professional_killer_Walk_0, S_powerful_family_professional_killer_Walk_1 | OK | OK | raw 0.675 -> B 0.769 / C 0.769 (OK) | REVIEW_REQUIRED | OK |
| `powerful_family_medic` | Medico da Familia | Support | `powerful_family_medic` | `powerful_family_medic` | `—` | `Content/Art/Units/PowerfulFamily/Units_PowerfulFamily_Rats_Animation_StyleLocked_V2.png` / `PowerfulFamily` / S_powerful_family_medic_Idle_0, S_powerful_family_medic_Idle_1, S_powerful_family_medic_Walk_0, S_powerful_family_medic_Walk_1 | OK | OK | raw 0.787 -> B 0.772 / C 0.772 (OK) | REVIEW_REQUIRED | OK |
| `powerful_family_loan_shark` | Agiota | Support | `powerful_family_loan_shark` | `powerful_family_loan_shark` | `—` | `Content/Art/Units/PowerfulFamily/Units_PowerfulFamily_Rats_Animation_StyleLocked_V2.png` / `PowerfulFamily` / S_powerful_family_loan_shark_Idle_0, S_powerful_family_loan_shark_Idle_1, S_powerful_family_loan_shark_Walk_0, S_powerful_family_loan_shark_Walk_1 | OK | OK | raw 0.669 -> B 0.762 / C 0.762 (OK) | REVIEW_REQUIRED | OK |
| `powerful_family_consigliere` | Consigliere | Support | `powerful_family_consigliere` | `powerful_family_consigliere` | `—` | `Content/Art/Units/PowerfulFamily/Units_PowerfulFamily_Rats_Animation_StyleLocked_V2.png` / `PowerfulFamily` / S_powerful_family_consigliere_Idle_0, S_powerful_family_consigliere_Idle_1, S_powerful_family_consigliere_Walk_0, S_powerful_family_consigliere_Walk_1 | OK | OK | raw 0.700 -> B 0.763 / C 0.763 (OK) | REVIEW_REQUIRED | OK |
| `powerful_family_gunslinger` | Pistoleiro | Marksman | `powerful_family_gunslinger` | `powerful_family_gunslinger` | `—` | `Content/Art/Units/PowerfulFamily/Units_PowerfulFamily_Rats_Animation_StyleLocked_V2.png` / `PowerfulFamily` / S_powerful_family_gunslinger_Idle_0, S_powerful_family_gunslinger_Idle_1, S_powerful_family_gunslinger_Walk_0, S_powerful_family_gunslinger_Walk_1 | OK | OK | raw 0.716 -> B 0.766 / C 0.766 (OK) | REVIEW_REQUIRED | OK |
| `powerful_family_shotgunner` | Escopeteiro | Marksman | `powerful_family_shotgunner` | `powerful_family_shotgunner` | `—` | `Content/Art/Units/PowerfulFamily/Units_PowerfulFamily_Rats_Animation_StyleLocked_V2.png` / `PowerfulFamily` / S_powerful_family_shotgunner_Idle_0, S_powerful_family_shotgunner_Idle_1, S_powerful_family_shotgunner_Walk_0, S_powerful_family_shotgunner_Walk_1 | OK | OK | raw 0.797 -> B 0.789 / C 0.789 (OK) | REVIEW_REQUIRED | OK |
| `powerful_family_dock_gunner` | Metralhador do Cais | Marksman | `powerful_family_dock_gunner` | `powerful_family_dock_gunner` | `—` | `Content/Art/Units/PowerfulFamily/Units_PowerfulFamily_Rats_Animation_StyleLocked_V2.png` / `PowerfulFamily` / S_powerful_family_dock_gunner_Idle_0, S_powerful_family_dock_gunner_Idle_1, S_powerful_family_dock_gunner_Walk_0, S_powerful_family_dock_gunner_Walk_1 | OK | OK | raw 0.722 -> B 0.772 / C 0.772 (OK) | REVIEW_REQUIRED | OK |
| `unit_powerful_family_base_soldier` | Soldado da Base - Poderosa Familia | BaseSoldier | `unit_powerful_family_base_soldier` | `unit_powerful_family_base_soldier` | `—` | `Content/Art/Units/PowerfulFamily/Units_PowerfulFamily_Rats_Animation_StyleLocked_V2.png` / `PowerfulFamily` / S_unit_powerful_family_base_soldier_Idle_0, S_unit_powerful_family_base_soldier_Idle_1, S_unit_powerful_family_base_soldier_Walk_0, S_unit_powerful_family_base_soldier_Walk_1 | OK | OK | raw 0.653 -> B 0.758 / C 0.758 (OK) | REVIEW_REQUIRED | OK |

## Aliases do catálogo

| VisualId lógica | Target solicitado | Modo | Efetivo | Motivo de skip |
|---|---|---|---:|---|
| `unit_base_soldier_round_table` | `unit_round_table_base_soldier` | ApprovedShared | SIM | — |
| `unit_pharaoh_base_soldier` | `unit_base_soldier_pharaoh` | ApprovedShared | SIM | — |
| `unit_steam_base_soldier` | `unit_base_soldier_steam` | ApprovedShared | SIM | — |

## Bloqueadores da auditoria inicial

- **P0 · temporary_or_wrong_aliases**: 0 (sem ocorrência) — Identidades lógicas que ainda resolvem para a arte de outro personagem.
- **P0 · duplicate_final_appearances**: 0 (sem ocorrência) — Personagens lógicos que renderizam o mesmo conjunto de quatro frames.
- **P0 · missing_assets**: 0 (sem ocorrência) — Fonte, grade, frame ou alpha obrigatório ausente.
- **P0 · card_board_inspection_mismatch**: 0 (sem ocorrência) — Carta, board, spawn ou inspection não resolve para a mesma fonte Idle_0.
- **P1 · technical_crop_pivot_scale**: 0 (sem ocorrência) — Crop, pivot ou altura efetiva Board/Card fora da faixa dura; família de arquivo não participa deste cálculo.
- **P0 · missing_runtime_scale_calibration**: 0 (sem ocorrência) — Identidades ativas sem BoardScale/BoardPivot/PortraitScale declarados no catálogo runtime.
- **P1 · mixed_source_style_review**: 48 (ATIVO) — Fações com mais de uma família de fonte; não é prova de estilo ruim, mas exige revisão humana comparativa.
- **P1 · human_semantic_and_anatomy_review**: 64 (ATIVO) — A automação não aprova anatomia, equipamento, semântica, silhueta ou coerência artística.
- **P0 · runtime_catalog_parser_errors**: 0 (sem ocorrência) — O parser não conseguiu explicar completamente o catálogo C++ atual.
- **P0 · rejected_batch_referenced_by_runtime**: 0 (sem ocorrência) — O lote Faraó rejeitado por anatomia/equipamento nunca pode voltar ao runtime.

## Lote rejeitado

| Arquivo | Estado | Referenciado pelo runtime | Motivo |
|---|---|---:|---|
| `Docs/ArtReferences/Part2/Pharaoh/Pharaoh_Animation_Batch_A_StyleLocked_Candidate_V1.png` | **REJECTED** | nao | Lote rejeitado: anatomia/equipamento impossiveis; nunca promover ao runtime. |
| `Docs/ArtReferences/Part2/Pharaoh/Pharaoh_Animation_Batch_A_StyleLocked_Chroma_Candidate_V1.png` | **REJECTED** | nao | Lote rejeitado: anatomia/equipamento impossiveis; nunca promover ao runtime. |
| `Docs/ArtReferences/Part2/Pharaoh/Pharaoh_Animation_Batch_A_StyleLocked_RGBA_Candidate_V1.png` | **REJECTED** | nao | Lote rejeitado: anatomia/equipamento impossiveis; nunca promover ao runtime. |
| `Docs/ArtReferences/Part2/Pharaoh/Pharaoh_Animation_Batch_A_StyleLocked_RGBA_Candidate_V2.png` | **REJECTED** | nao | Lote rejeitado: anatomia/equipamento impossiveis; nunca promover ao runtime. |
| `Docs/ArtReferences/Part2/Pharaoh/Pharaoh_Animation_Batch_A_StyleLocked_RGBA_Candidate_V3.png` | **REJECTED** | nao | Lote rejeitado: anatomia/equipamento impossiveis; nunca promover ao runtime. |
| `Docs/ArtReferences/Part2/Pharaoh/Pharaoh_Animation_Batch_A_StyleLocked_RGBA_Candidate_V4.png` | **REJECTED** | nao | Lote rejeitado: anatomia/equipamento impossiveis; nunca promover ao runtime. |

## Erros de parser/runtime

Nenhum.
