# Character Visual Audit

Fase: **Before**

## Resumo

- Identidades logicas: **64** (60 Guerreiros + 4 soldados de base)
- Identidades fisicas em atlas: **49**
- Aparencias runtime unicas: **39**
- Aliases runtime: **17**
- Divida de identidade (64 - aparencias unicas): **25**
- Carta = tabuleiro: **50/64**
- Carta = primeiro frame de spawn: **50/64**
- Carta = inspecao: **50/64**
- Assets ausentes: **14**
- Lote Pharaoh Animation Batch A no runtime: **nao**

## Limite da automacao

`anatomy_review`, `equipment_review`, semantica, papel, silhueta e coerencia de faccao ficam em `REVIEW_REQUIRED` quando nao existe uma falha objetiva de alias/duplicacao. Esta auditoria nao afirma que maos, membros, armas ou escudos sao fisicamente coerentes; isso exige revisao humana frame a frame.

## Criterios

- `ALIASED`: VisualId logica resolve para outra VisualId fisica.
- `WRONG_IDENTITY`: a identidade logica usa explicitamente a arte de outro ID.
- `DUPLICATED`: duas ou mais identidades logicas compartilham a mesma linha de atlas.
- `WEAK_IDENTITY`: uma duplicacao objetiva impede distinguir a silhueta dos personagens envolvidos.
- `BAD_CROP`: alpha chega a 2 px ou menos da borda da celula.
- `BAD_PIVOT`: heuristica extrema de centro horizontal/apoio inferior contra o pivo fixo.
- `BAD_SCALE`: silhueta ocupa menos de 25% ou mais de 96% da altura, ou menos de 12%/mais de 96% da largura.
- `MISSING_ASSET`: fonte, dimensao, frames ou alpha obrigatorios ausentes.
- `OK`: nenhuma falha tecnica acima; nao substitui aprovacao artistica humana.

## Contagem por classificacao

- ALIASED: **17**
- BAD_CROP: **0**
- BAD_PIVOT: **0**
- BAD_SCALE: **0**
- DUPLICATED: **20**
- MISSING_ASSET: **14**
- OK: **26**
- WEAK_IDENTITY: **20**
- WRONG_IDENTITY: **17**

## Matriz completa por faccao

Cada roster abaixo contem todas as identidades jogaveis e o soldado da Base. `REVIEW_REQUIRED` nao e aprovacao: e uma revisao humana obrigatoria de conceito, papel, silhueta, faccao, anatomia e equipamento.

### Terras do Farao

| UnitId | Nome | Papel | Visual/Card | Resolve para | Identidade | Silhueta | Crop | Pivot | Escala | Carta | Tabuleiro | Spawn | Inspecao | Faccao | Anatomia/equipamento |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| `pharaoh_nakhtu_aa` | Nakhtu-Aa | Tank | `pharaoh_nakhtu_aa` / `pharaoh_nakhtu_aa` | `pharaoh_nakhtu_aa` | REVIEW_REQUIRED | REVIEW_REQUIRED | OK | OK | OK | ERROR | ERROR | ERROR | ERROR | REVIEW_REQUIRED | REVIEW_REQUIRED |
| `pharaoh_sobek_scale` | Escama de Sobek | Tank / Duelist | `pharaoh_sobek_scale` / `pharaoh_sobek_scale` | `pharaoh_sobek_scale` | REVIEW_REQUIRED | REVIEW_REQUIRED | OK | OK | OK | ERROR | ERROR | ERROR | ERROR | REVIEW_REQUIRED | REVIEW_REQUIRED |
| `pharaoh_necropolis_sentinel` | Sentinela da Necrópole | Tank | `pharaoh_necropolis_sentinel` / `pharaoh_necropolis_sentinel` | `pharaoh_necropolis_sentinel` | REVIEW_REQUIRED | REVIEW_REQUIRED | OK | OK | OK | ERROR | ERROR | ERROR | ERROR | REVIEW_REQUIRED | REVIEW_REQUIRED |
| `pharaoh_medjay_warrior` | Guerreiro Medjay | Duelist | `pharaoh_medjay_warrior` / `pharaoh_medjay_warrior` | `pharaoh_medjay_warrior` | REVIEW_REQUIRED | REVIEW_REQUIRED | OK | OK | OK | ERROR | ERROR | ERROR | ERROR | REVIEW_REQUIRED | REVIEW_REQUIRED |
| `pharaoh_tahtib_master` | Mestre de Tahtib | Duelist | `pharaoh_tahtib_master` / `pharaoh_tahtib_master` | `pharaoh_tahtib_master` | REVIEW_REQUIRED | REVIEW_REQUIRED | OK | OK | OK | ERROR | ERROR | ERROR | ERROR | REVIEW_REQUIRED | REVIEW_REQUIRED |
| `pharaoh_desert_champion` | Campeão do Deserto | Duelist | `pharaoh_desert_champion` / `pharaoh_desert_champion` | `pharaoh_desert_champion` | REVIEW_REQUIRED | REVIEW_REQUIRED | OK | OK | OK | ERROR | ERROR | ERROR | ERROR | REVIEW_REQUIRED | REVIEW_REQUIRED |
| `pharaoh_bastet_assassin` | Assassina de Bastet | Assassin | `pharaoh_bastet_assassin` / `pharaoh_bastet_assassin` | `pharaoh_bastet_assassin` | REVIEW_REQUIRED | REVIEW_REQUIRED | OK | OK | OK | OK | OK | OK | OK | REVIEW_REQUIRED | REVIEW_REQUIRED |
| `pharaoh_anubis_hunter` | Caçador de Anúbis | Assassin | `pharaoh_anubis_hunter` / `pharaoh_anubis_hunter` | `pharaoh_anubis_hunter` | REVIEW_REQUIRED | REVIEW_REQUIRED | OK | OK | OK | ERROR | ERROR | ERROR | ERROR | REVIEW_REQUIRED | REVIEW_REQUIRED |
| `pharaoh_anubis_blade` | Lâmina de Anúbis | Assassin | `pharaoh_anubis_blade` / `pharaoh_anubis_blade` | `pharaoh_anubis_blade` | REVIEW_REQUIRED | REVIEW_REQUIRED | OK | OK | OK | ERROR | ERROR | ERROR | ERROR | REVIEW_REQUIRED | REVIEW_REQUIRED |
| `pharaoh_amon_follower` | Seguidor de Amon | Support | `pharaoh_amon_follower` / `pharaoh_amon_follower` | `pharaoh_amon_follower` | REVIEW_REQUIRED | REVIEW_REQUIRED | OK | OK | OK | ERROR | ERROR | ERROR | ERROR | REVIEW_REQUIRED | REVIEW_REQUIRED |
| `pharaoh_heka_priest` | Sacerdote de Heka | Support | `pharaoh_heka_priest` / `pharaoh_heka_priest` | `pharaoh_heka_priest` | REVIEW_REQUIRED | REVIEW_REQUIRED | OK | OK | OK | ERROR | ERROR | ERROR | ERROR | REVIEW_REQUIRED | REVIEW_REQUIRED |
| `pharaoh_embalmer` | Embalsamador | Support | `pharaoh_embalmer` / `pharaoh_embalmer` | `pharaoh_embalmer` | REVIEW_REQUIRED | REVIEW_REQUIRED | OK | OK | OK | ERROR | ERROR | ERROR | ERROR | REVIEW_REQUIRED | REVIEW_REQUIRED |
| `pharaoh_ra_archer` | Arqueiro de Rá | Marksman | `pharaoh_ra_archer` / `pharaoh_ra_archer` | `pharaoh_ra_archer` | REVIEW_REQUIRED | REVIEW_REQUIRED | OK | OK | OK | ERROR | ERROR | ERROR | ERROR | REVIEW_REQUIRED | REVIEW_REQUIRED |
| `pharaoh_horus_eye` | Olho de Hórus | Marksman | `pharaoh_horus_eye` / `pharaoh_horus_eye` | `pharaoh_horus_eye` | REVIEW_REQUIRED | REVIEW_REQUIRED | OK | OK | OK | ERROR | ERROR | ERROR | ERROR | REVIEW_REQUIRED | REVIEW_REQUIRED |
| `pharaoh_sun_priestess` | Sacerdotisa do Sol | Marksman | `pharaoh_sun_priestess` / `pharaoh_sun_priestess` | `pharaoh_sun_priestess` | REVIEW_REQUIRED | REVIEW_REQUIRED | OK | OK | OK | ERROR | ERROR | ERROR | ERROR | REVIEW_REQUIRED | REVIEW_REQUIRED |
| `unit_base_soldier_pharaoh` | Soldado da Base - Terras do Farao | BaseSoldier | `unit_base_soldier_pharaoh` / `unit_base_soldier_pharaoh` | `unit_base_soldier_pharaoh` | REVIEW_REQUIRED | REVIEW_REQUIRED | OK | OK | OK | OK | OK | OK | OK | REVIEW_REQUIRED | REVIEW_REQUIRED |

### Era do Vapor

| UnitId | Nome | Papel | Visual/Card | Resolve para | Identidade | Silhueta | Crop | Pivot | Escala | Carta | Tabuleiro | Spawn | Inspecao | Faccao | Anatomia/equipamento |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| `steam_armored_guard` | Guarda Blindado | Tank | `steam_armored_guard` / `steam_armored_guard` | `steam_key_guard` | ERROR | REVIEW_REQUIRED | OK | OK | OK | OK | OK | OK | OK | REVIEW_REQUIRED | REVIEW_REQUIRED |
| `steam_bastion_automaton` | Autômato Bastião | Tank | `steam_bastion_automaton` / `steam_bastion_automaton` | `steam_brass_automaton` | ERROR | REVIEW_REQUIRED | OK | OK | OK | OK | OK | OK | OK | REVIEW_REQUIRED | REVIEW_REQUIRED |
| `steam_coal_colossus` | Colosso a Carvão | Tank / Duelist | `steam_coal_colossus` / `steam_coal_colossus` | `steam_coal_colossus` | REVIEW_REQUIRED | REVIEW_REQUIRED | OK | OK | OK | OK | OK | OK | OK | REVIEW_REQUIRED | REVIEW_REQUIRED |
| `steam_boiler_worker` | Operário da Caldeira | Duelist | `steam_boiler_worker` / `steam_boiler_worker` | `steam_boiler_worker` | REVIEW_REQUIRED | REVIEW_REQUIRED | OK | OK | OK | OK | OK | OK | OK | REVIEW_REQUIRED | REVIEW_REQUIRED |
| `steam_pneumatic_hammer` | Martelo Pneumático | Duelist / Tank | `steam_pneumatic_hammer` / `steam_pneumatic_hammer` | `steam_armored_welder` | ERROR | ERROR | OK | OK | OK | OK | OK | OK | OK | REVIEW_REQUIRED | REVIEW_REQUIRED |
| `steam_gear_duelist` | Duelista de Engrenagens | Duelist | `steam_gear_duelist` / `steam_gear_duelist` | `steam_armored_welder` | ERROR | ERROR | OK | OK | OK | OK | OK | OK | OK | REVIEW_REQUIRED | REVIEW_REQUIRED |
| `steam_soot_saboteur` | Sabotador de Fuligem | Assassin | `steam_soot_saboteur` / `steam_soot_saboteur` | `steam_soot_saboteur` | REVIEW_REQUIRED | ERROR | OK | OK | OK | OK | OK | OK | OK | REVIEW_REQUIRED | REVIEW_REQUIRED |
| `steam_pneumatic_agent` | Agente Pneumático | Assassin | `steam_pneumatic_agent` / `steam_pneumatic_agent` | `steam_soot_saboteur` | ERROR | ERROR | OK | OK | OK | OK | OK | OK | OK | REVIEW_REQUIRED | REVIEW_REQUIRED |
| `steam_coil_hunter` | Caçador de Bobinas | Assassin | `steam_coil_hunter` / `steam_coil_hunter` | `steam_rail_gunner` | ERROR | ERROR | OK | OK | OK | OK | OK | OK | OK | REVIEW_REQUIRED | REVIEW_REQUIRED |
| `steam_tesla_engineer` | Engenheira Tesla | Support | `steam_tesla_engineer` / `steam_tesla_engineer` | `steam_tesla_engineer` | REVIEW_REQUIRED | ERROR | OK | OK | OK | OK | OK | OK | OK | REVIEW_REQUIRED | REVIEW_REQUIRED |
| `steam_field_medic` | Médica de Campanha | Support | `steam_field_medic` / `steam_field_medic` | `steam_field_medic` | REVIEW_REQUIRED | ERROR | OK | OK | OK | OK | OK | OK | OK | REVIEW_REQUIRED | REVIEW_REQUIRED |
| `steam_field_mechanic` | Mecânico de Campo | Support | `steam_field_mechanic` / `steam_field_mechanic` | `steam_field_medic` | ERROR | ERROR | OK | OK | OK | OK | OK | OK | OK | REVIEW_REQUIRED | REVIEW_REQUIRED |
| `steam_pressure_rifleman` | Fuzileiro de Pressão | Marksman | `steam_pressure_rifleman` / `steam_pressure_rifleman` | `steam_pressure_rifleman` | REVIEW_REQUIRED | REVIEW_REQUIRED | OK | OK | OK | OK | OK | OK | OK | REVIEW_REQUIRED | REVIEW_REQUIRED |
| `steam_rail_gunner` | Artilheiro de Trilhos | Marksman | `steam_rail_gunner` / `steam_rail_gunner` | `steam_rail_gunner` | REVIEW_REQUIRED | ERROR | OK | OK | OK | OK | OK | OK | OK | REVIEW_REQUIRED | REVIEW_REQUIRED |
| `steam_tesla_conductor` | Condutor Tesla | Marksman / Support | `steam_tesla_conductor` / `steam_tesla_conductor` | `steam_tesla_engineer` | ERROR | ERROR | OK | OK | OK | OK | OK | OK | OK | REVIEW_REQUIRED | REVIEW_REQUIRED |
| `unit_base_soldier_steam` | Soldado da Base - Era do Vapor | BaseSoldier | `unit_base_soldier_steam` / `unit_base_soldier_steam` | `unit_base_soldier_steam` | REVIEW_REQUIRED | REVIEW_REQUIRED | OK | OK | OK | OK | OK | OK | OK | REVIEW_REQUIRED | REVIEW_REQUIRED |

### Tavola Redonda

| UnitId | Nome | Papel | Visual/Card | Resolve para | Identidade | Silhueta | Crop | Pivot | Escala | Carta | Tabuleiro | Spawn | Inspecao | Faccao | Anatomia/equipamento |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| `round_table_guardian` | Guardião da Távola | Tank | `round_table_guardian` / `round_table_guardian` | `round_table_table_guardian` | ERROR | REVIEW_REQUIRED | OK | OK | OK | OK | OK | OK | OK | REVIEW_REQUIRED | REVIEW_REQUIRED |
| `round_table_iron_knight` | Cavaleiro de Ferro | Tank | `round_table_iron_knight` / `round_table_iron_knight` | `round_table_sir_galahad` | ERROR | ERROR | OK | OK | OK | OK | OK | OK | OK | REVIEW_REQUIRED | REVIEW_REQUIRED |
| `round_table_grail_knight` | Cavaleiro do Graal | Tank / Support | `round_table_grail_knight` / `round_table_grail_knight` | `round_table_sir_galahad` | ERROR | ERROR | OK | OK | OK | OK | OK | OK | OK | REVIEW_REQUIRED | REVIEW_REQUIRED |
| `round_table_sir_gawain` | Sir Gawain | Duelist | `round_table_sir_gawain` / `round_table_sir_gawain` | `round_table_sir_gawain` | REVIEW_REQUIRED | REVIEW_REQUIRED | OK | OK | OK | OK | OK | OK | OK | REVIEW_REQUIRED | REVIEW_REQUIRED |
| `round_table_sir_lancelot` | Sir Lancelot | Duelist / Assassin | `round_table_sir_lancelot` / `round_table_sir_lancelot` | `round_table_sir_lancelot` | REVIEW_REQUIRED | ERROR | OK | OK | OK | OK | OK | OK | OK | REVIEW_REQUIRED | REVIEW_REQUIRED |
| `round_table_sir_percival` | Sir Percival | Duelist | `round_table_sir_percival` / `round_table_sir_percival` | `round_table_sir_percival` | REVIEW_REQUIRED | REVIEW_REQUIRED | OK | OK | OK | OK | OK | OK | OK | REVIEW_REQUIRED | REVIEW_REQUIRED |
| `round_table_black_knight` | Cavaleiro Negro | Assassin | `round_table_black_knight` / `round_table_black_knight` | `round_table_black_knight` | REVIEW_REQUIRED | REVIEW_REQUIRED | OK | OK | OK | OK | OK | OK | OK | REVIEW_REQUIRED | REVIEW_REQUIRED |
| `round_table_avalon_hunter` | Caçador de Avalon | Assassin | `round_table_avalon_hunter` / `round_table_avalon_hunter` | `round_table_royal_archer` | ERROR | ERROR | OK | OK | OK | OK | OK | OK | OK | REVIEW_REQUIRED | REVIEW_REQUIRED |
| `round_table_mist_blade` | Lâmina da Névoa | Assassin | `round_table_mist_blade` / `round_table_mist_blade` | `round_table_sir_lancelot` | ERROR | ERROR | OK | OK | OK | OK | OK | OK | OK | REVIEW_REQUIRED | REVIEW_REQUIRED |
| `round_table_grail_bearer` | Portador do Graal | Support | `round_table_grail_bearer` / `round_table_grail_bearer` | `round_table_sir_galahad` | ERROR | ERROR | OK | OK | OK | OK | OK | OK | OK | REVIEW_REQUIRED | REVIEW_REQUIRED |
| `round_table_avalon_priestess` | Sacerdotisa de Avalon | Support | `round_table_avalon_priestess` / `round_table_avalon_priestess` | `round_table_merlin` | ERROR | ERROR | OK | OK | OK | OK | OK | OK | OK | REVIEW_REQUIRED | REVIEW_REQUIRED |
| `round_table_merlin` | Merlin | Support | `round_table_merlin` / `round_table_merlin` | `round_table_merlin` | REVIEW_REQUIRED | ERROR | OK | OK | OK | OK | OK | OK | OK | REVIEW_REQUIRED | REVIEW_REQUIRED |
| `round_table_camelot_archer` | Arqueiro de Camelot | Marksman | `round_table_camelot_archer` / `round_table_camelot_archer` | `round_table_royal_archer` | ERROR | ERROR | OK | OK | OK | OK | OK | OK | OK | REVIEW_REQUIRED | REVIEW_REQUIRED |
| `round_table_royal_archer` | Arqueiro Real | Marksman | `round_table_royal_archer` / `round_table_royal_archer` | `round_table_royal_archer` | REVIEW_REQUIRED | ERROR | OK | OK | OK | OK | OK | OK | OK | REVIEW_REQUIRED | REVIEW_REQUIRED |
| `round_table_avalon_mage` | Feiticeiro de Avalon | Marksman / Support | `round_table_avalon_mage` / `round_table_avalon_mage` | `round_table_avalon_witch` | ERROR | REVIEW_REQUIRED | OK | OK | OK | OK | OK | OK | OK | REVIEW_REQUIRED | REVIEW_REQUIRED |
| `unit_round_table_base_soldier` | Soldado da Base - Tavola Redonda | BaseSoldier | `unit_round_table_base_soldier` / `unit_round_table_base_soldier` | `unit_round_table_base_soldier` | REVIEW_REQUIRED | REVIEW_REQUIRED | OK | OK | OK | OK | OK | OK | OK | REVIEW_REQUIRED | REVIEW_REQUIRED |

### Poderosa Familia

| UnitId | Nome | Papel | Visual/Card | Resolve para | Identidade | Silhueta | Crop | Pivot | Escala | Carta | Tabuleiro | Spawn | Inspecao | Faccao | Anatomia/equipamento |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| `powerful_family_don` | Don da Familia | Tank / Support | `powerful_family_don` / `powerful_family_don` | `powerful_family_don` | REVIEW_REQUIRED | REVIEW_REQUIRED | OK | OK | OK | OK | OK | OK | OK | REVIEW_REQUIRED | REVIEW_REQUIRED |
| `powerful_family_bodyguard` | Guarda-Costas | Tank | `powerful_family_bodyguard` / `powerful_family_bodyguard` | `powerful_family_bodyguard` | REVIEW_REQUIRED | REVIEW_REQUIRED | OK | OK | OK | OK | OK | OK | OK | REVIEW_REQUIRED | REVIEW_REQUIRED |
| `powerful_family_giant` | Gigante da Familia | Tank / Duelist | `powerful_family_giant` / `powerful_family_giant` | `powerful_family_giant` | REVIEW_REQUIRED | REVIEW_REQUIRED | OK | OK | OK | OK | OK | OK | OK | REVIEW_REQUIRED | REVIEW_REQUIRED |
| `powerful_family_caporegime` | Caporegime | Duelist | `powerful_family_caporegime` / `powerful_family_caporegime` | `powerful_family_caporegime` | REVIEW_REQUIRED | REVIEW_REQUIRED | OK | OK | OK | OK | OK | OK | OK | REVIEW_REQUIRED | REVIEW_REQUIRED |
| `powerful_family_executor` | Executor da Familia | Duelist / Assassin | `powerful_family_executor` / `powerful_family_executor` | `powerful_family_executor` | REVIEW_REQUIRED | REVIEW_REQUIRED | OK | OK | OK | OK | OK | OK | OK | REVIEW_REQUIRED | REVIEW_REQUIRED |
| `powerful_family_alley_brawler` | Brigao do Beco | Duelist | `powerful_family_alley_brawler` / `powerful_family_alley_brawler` | `powerful_family_alley_brawler` | REVIEW_REQUIRED | REVIEW_REQUIRED | OK | OK | OK | OK | OK | OK | OK | REVIEW_REQUIRED | REVIEW_REQUIRED |
| `powerful_family_infiltrator` | Infiltrador | Assassin | `powerful_family_infiltrator` / `powerful_family_infiltrator` | `powerful_family_infiltrator` | REVIEW_REQUIRED | REVIEW_REQUIRED | OK | OK | OK | OK | OK | OK | OK | REVIEW_REQUIRED | REVIEW_REQUIRED |
| `powerful_family_shadow_rat` | Rato da Sombra | Assassin | `powerful_family_shadow_rat` / `powerful_family_shadow_rat` | `powerful_family_shadow_rat` | REVIEW_REQUIRED | REVIEW_REQUIRED | OK | OK | OK | OK | OK | OK | OK | REVIEW_REQUIRED | REVIEW_REQUIRED |
| `powerful_family_professional_killer` | Matador Profissional | Assassin | `powerful_family_professional_killer` / `powerful_family_professional_killer` | `powerful_family_professional_killer` | REVIEW_REQUIRED | REVIEW_REQUIRED | OK | OK | OK | OK | OK | OK | OK | REVIEW_REQUIRED | REVIEW_REQUIRED |
| `powerful_family_medic` | Medico da Familia | Support | `powerful_family_medic` / `powerful_family_medic` | `powerful_family_medic` | REVIEW_REQUIRED | REVIEW_REQUIRED | OK | OK | OK | OK | OK | OK | OK | REVIEW_REQUIRED | REVIEW_REQUIRED |
| `powerful_family_loan_shark` | Agiota | Support | `powerful_family_loan_shark` / `powerful_family_loan_shark` | `powerful_family_loan_shark` | REVIEW_REQUIRED | REVIEW_REQUIRED | OK | OK | OK | OK | OK | OK | OK | REVIEW_REQUIRED | REVIEW_REQUIRED |
| `powerful_family_consigliere` | Consigliere | Support | `powerful_family_consigliere` / `powerful_family_consigliere` | `powerful_family_consigliere` | REVIEW_REQUIRED | REVIEW_REQUIRED | OK | OK | OK | OK | OK | OK | OK | REVIEW_REQUIRED | REVIEW_REQUIRED |
| `powerful_family_gunslinger` | Pistoleiro | Marksman | `powerful_family_gunslinger` / `powerful_family_gunslinger` | `powerful_family_gunslinger` | REVIEW_REQUIRED | REVIEW_REQUIRED | OK | OK | OK | OK | OK | OK | OK | REVIEW_REQUIRED | REVIEW_REQUIRED |
| `powerful_family_shotgunner` | Escopeteiro | Marksman | `powerful_family_shotgunner` / `powerful_family_shotgunner` | `powerful_family_shotgunner` | REVIEW_REQUIRED | REVIEW_REQUIRED | OK | OK | OK | OK | OK | OK | OK | REVIEW_REQUIRED | REVIEW_REQUIRED |
| `powerful_family_dock_gunner` | Metralhador do Cais | Marksman | `powerful_family_dock_gunner` / `powerful_family_dock_gunner` | `powerful_family_dock_gunner` | REVIEW_REQUIRED | REVIEW_REQUIRED | OK | OK | OK | OK | OK | OK | OK | REVIEW_REQUIRED | REVIEW_REQUIRED |
| `unit_powerful_family_base_soldier` | Soldado da Base - Poderosa Familia | BaseSoldier | `unit_powerful_family_base_soldier` / `unit_powerful_family_base_soldier` | `unit_powerful_family_base_soldier` | REVIEW_REQUIRED | REVIEW_REQUIRED | OK | OK | OK | OK | OK | OK | OK | REVIEW_REQUIRED | REVIEW_REQUIRED |

## Aliases runtime

| VisualId logica | Arte fisica usada |
|---|---|
| `round_table_avalon_hunter` | `round_table_royal_archer` |
| `round_table_avalon_mage` | `round_table_avalon_witch` |
| `round_table_avalon_priestess` | `round_table_merlin` |
| `round_table_camelot_archer` | `round_table_royal_archer` |
| `round_table_grail_bearer` | `round_table_sir_galahad` |
| `round_table_grail_knight` | `round_table_sir_galahad` |
| `round_table_guardian` | `round_table_table_guardian` |
| `round_table_iron_knight` | `round_table_sir_galahad` |
| `round_table_mist_blade` | `round_table_sir_lancelot` |
| `steam_armored_guard` | `steam_key_guard` |
| `steam_bastion_automaton` | `steam_brass_automaton` |
| `steam_coil_hunter` | `steam_rail_gunner` |
| `steam_field_mechanic` | `steam_field_medic` |
| `steam_gear_duelist` | `steam_armored_welder` |
| `steam_pneumatic_agent` | `steam_soot_saboteur` |
| `steam_pneumatic_hammer` | `steam_armored_welder` |
| `steam_tesla_conductor` | `steam_tesla_engineer` |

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

- PharaohV2/PharaohApproved: esperado 15/15, encontrado 0/0
