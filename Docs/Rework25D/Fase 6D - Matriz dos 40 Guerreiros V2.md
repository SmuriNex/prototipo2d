---
tags:
  - dimensional-collision
  - rework25d
  - gameplay-v2
  - fase-6d
---

# Fase 6D — Matriz dos 40 Guerreiros V2

> [!success] IMPLEMENTAÇÃO TÉCNICA CONCLUÍDA
> O runtime autoritativo possui exatamente `40` Guerreiros V2: `10/10/10/10`, com `40` ataques básicos e `40` especiais. A Fase 6D está **CONCLUÍDA**. Todos os números não explicitamente fechados são `PROTOTYPE_TUNING / NOT_FINAL_BALANCE`.

| Facção | Guerreiro / `CardId` | Papel | Ataque básico / `ActionId` | Especial / `SpecialId` | Implementado | Teste automatizado | Validação runtime |
| --- | --- | --- | --- | --- | --- | --- | --- |
| Poderosa Família | Capo dei Capi / `powerful_family_caporegime` | Duelista | Soco do Chefe / `capo_punch` | Presas do Chefe / `family_presas_do_chefe` | Sim | `PowerfulFamilyV2Test` | 6D-1 + galeria atual |
| Poderosa Família | Don Rato / `powerful_family_don` | Suporte | Tiro do Don / `don_pistol` | Ordem do Chefe / `family_ordem_do_chefe` | Sim | `PowerfulFamilyV2Test` | 6D-1 + galeria atual |
| Poderosa Família | Esattore / `powerful_family_loan_shark` | Duelista | Cobrança no Punho / `esattore_punch` | Extorsão / `family_extorsao` | Sim | `PowerfulFamilyV2Test` | Milestone 6D-1 C |
| Poderosa Família | Contabile / `powerful_family_accountant` | Suporte | Tiro Contábil / `accountant_pistol` | Lavagem Estratégica / `family_lavagem_estrategica` | Sim | `PowerfulFamilyV2Test` | Milestone 6D-1 C |
| Poderosa Família | Guarda Roedor / `powerful_family_bodyguard` | Tank | Tiro de Espingarda / `guard_shotgun` | Proteção Particular / `family_protecao_particular` | Sim | `PowerfulFamilyV2Test` | 6D-1 + galeria atual |
| Poderosa Família | Executor da Família / `powerful_family_executor` | Assassino | Golpe de Rabo / `executor_tail_strike` | Marcado pra Morrer / `family_marcado_para_morrer` | Sim | `PowerfulFamilyV2Test` | Milestone 6D-1 B |
| Poderosa Família | Ratteo / `powerful_family_gunslinger` | Atirador | Pistola Pesada / `ratteo_heavy_pistol` | Tiro ao Alvo / `family_tiro_ao_alvo` | Sim | `PowerfulFamilyV2Test` | 6D-1 D + galeria atual |
| Poderosa Família | Provenzano / `powerful_family_dock_gunner` | Atirador | Rajada de Thompson / `provenzano_thompson` | Eliminação Total / `family_eliminacao_total` | Sim | `PowerfulFamilyV2Test` | 6D-1 B/D + galeria atual |
| Poderosa Família | Rato do Beco / `powerful_family_alley_brawler` | Tank / Duelista | Empurrão do Beco / `alley_shove` | Brutamonte da Rua / `family_brutamonte_da_rua` | Sim | `PowerfulFamilyV2Test` | 6D-1 B + galeria atual |
| Poderosa Família | Consigliere / `powerful_family_consigliere` | Suporte | Tiro do Consigliere / `consigliere_pistol` | Jurado de Morte / `family_jurado_de_morte` | Sim | `PowerfulFamilyV2Test` | 6D-1 B + galeria atual |
| Távola Redonda | Rei Arthur / `round_table_king_arthur` | Duelista | Corte de Excalibur / `arthur_sword_cut` | Por Camelot / `round_table_por_camelot` | Sim | `RoundTableV2Test` | 6D-2 B/E + galeria atual |
| Távola Redonda | Sir Lancelot / `round_table_sir_lancelot` | Duelista | Corte de Lancelot / `lancelot_sword_cut` | Lâmina Veloz / `round_table_lamina_veloz` | Sim | `RoundTableV2Test` | 6D-2 B/E + galeria atual |
| Távola Redonda | Merlin / `round_table_merlin` | Suporte | Bola de Fogo / `merlin_fireball` | Confusão Mágica / `round_table_confusao_magica` | Sim | `RoundTableV2Test` | 6D-2 C/E + galeria atual |
| Távola Redonda | Dama do Lago / `round_table_lady_of_the_lake` | Suporte | Bolhas de Água / `lady_water_bubbles` | Proteção das Águas / `round_table_protecao_das_aguas` | Sim | `RoundTableV2Test` | 6D-2 B/E + galeria atual |
| Távola Redonda | Sir Ector / `round_table_sir_ector` | Tank | Ataque de Lança / `ector_spear_thrust` | Lança do Rei / `round_table_lanca_do_rei` | Sim | `RoundTableV2Test` | 6D-2 B/E + galeria atual |
| Távola Redonda | Sir Kay / `round_table_sir_kay` | Tank | Corte de Kay / `kay_sword_cut` | Escudo do Rei / `round_table_escudo_do_rei` | Sim | `RoundTableV2Test` | 6D-2 B/E + galeria atual |
| Távola Redonda | Sir Tristão / `round_table_sir_tristan` | Atirador | Flecha de Tristão / `tristan_bow_shot` | Caça ao Coelho / `round_table_caca_ao_coelho` | Sim | `RoundTableV2Test` | 6D-2 B/E + galeria atual |
| Távola Redonda | Rei Pellinore / `round_table_king_pellinore` | Atirador | Virote de Besta / `pellinore_crossbow_bolt` | Disparo Venenoso / `round_table_disparo_venenoso` | Sim | `RoundTableV2Test` | 6D-2 B/E + galeria atual |
| Távola Redonda | Sir Gareth / `round_table_sir_gareth` | Assassino | Golpe de Adagas / `gareth_dagger_strike` | Velocidade Letal / `round_table_velocidade_letal` | Sim | `RoundTableV2Test` | 6D-2 B/E + galeria atual |
| Távola Redonda | Mernw, o Mestre da Ilusão / `round_table_mernw` | Assassino | Corte Ilusório / `mernw_sword_cut` | Invisibilidade / `round_table_invisibilidade` | Sim | `RoundTableV2Test` | Milestone 6D-2 D |
| Era do Vapor | Condutor Tesla / `steam_tesla_conductor` | Assassino | Choque Tesla / `tesla_medium_shock` | Descarga Múltipla / `steam_descarga_multipla` | Sim | `SteamV2Test` | Milestone 6D-3 B |
| Era do Vapor | Colosso a Carvão / `steam_coal_colossus` | Tank | Soco a Carvão / `coal_colossus_punch` | Liberação de Vapor / `steam_liberacao_de_vapor` | Sim | `SteamV2Test` | 6D-3 F + galeria atual |
| Era do Vapor | Guarda Blindado / `steam_armored_guard` | Tank | Soco Blindado / `armored_guard_punch` | Trem Louco / `steam_trem_louco` | Sim | `SteamV2Test` | Milestone 6D-3 C |
| Era do Vapor | Sabotador de Fuligem / `steam_soot_saboteur` | Assassino | Golpe de Cano / `soot_pipe_strike` | Tampando a Visão / `steam_tampando_a_visao` | Sim | `SteamV2Test` | 6D-3 F + galeria atual |
| Era do Vapor | Médica de Campanha / `steam_field_medic` | Suporte | Engrenagem de Combate / `field_medic_gear` | Cura Industrial / `steam_cura_industrial` | Sim | `SteamV2Test` | 6D-3 F + galeria atual |
| Era do Vapor | Fuzileiro de Pressão / `steam_pressure_rifleman` | Atirador | Tiro de Rifle Antigo / `pressure_old_rifle` | Disparo de Pressão / `steam_disparo_de_pressao` | Sim | `SteamV2Test` | Milestone 6D-3 E |
| Era do Vapor | Mecânico de Campo / `steam_field_mechanic` | Suporte | Bomba Pequena / `field_mechanic_bomb` | Mini Robôs / `steam_mini_robos` | Sim | `SteamV2Test` | Milestone 6D-3 D |
| Era do Vapor | Bliss / `steam_bliss` | Atirador | Tiro de Pistola / `bliss_pistol_shot` | Torpedo a Vapor / `steam_torpedo_a_vapor` | Sim | `SteamV2Test` | 6D-3 F + galeria atual |
| Era do Vapor | Martelo Pneumático / `steam_pneumatic_hammer` | Tank / Duelista | Martelada Pneumática / `pneumatic_hammer_strike` | Esmagamento / `steam_esmagamento` | Sim | `SteamV2Test` | 6D-3 F + galeria atual |
| Era do Vapor | Operário da Caldeira / `steam_boiler_worker` | Duelista | Golpe de Chave / `boiler_wrench_strike` | Regulando Velocidade / `steam_regulando_velocidade` | Sim | `SteamV2Test` | 6D-3 F + galeria atual |
| Terras do Faraó | Escama de Sobek / `pharaoh_sobek_scale` | Duelista | Golpe de Lança / `sobek_spear_strike` | Escamas Serrote / `pharaoh_escamas_serrote` | Sim | `PharaohV2Test` | 6D-4 A/F + galeria atual |
| Terras do Faraó | Mestre de Tahtib / `pharaoh_tahtib_master` | Duelista | Golpe de Bastão / `tahtib_staff_strike` | Figura em Oito / `pharaoh_figura_em_oito` | Sim | `PharaohV2Test` | 6D-4 A/F + galeria atual |
| Terras do Faraó | Assassina de Bastet / `pharaoh_bastet_assassin` | Assassino | Golpe de Garras / `bastet_claw_strike` | Garras de Bastet / `pharaoh_garras_de_bastet` | Sim | `PharaohV2Test` | Milestone 6D-4 B |
| Terras do Faraó | Lâmina de Anúbis / `pharaoh_anubis_blade` | Assassino | Golpe de Espada / `anubis_sword_strike` | Executor / `pharaoh_executor` | Sim | `PharaohV2Test` | 6D-4 A/F + galeria atual |
| Terras do Faraó | Sacerdote de Heka / `pharaoh_heka_priest` | Suporte | Projétil de Heka / `heka_magic_projectile` | Maldição de Heka / `pharaoh_maldicao_de_heka` | Sim | `PharaohV2Test` | 6D-4 A/F + galeria atual |
| Terras do Faraó | Embalsamador / `pharaoh_embalmer` | Suporte | Projétil de Ossos / `embalmer_bone_projectile` | Rito do Embalsamamento / `pharaoh_rito_do_embalsamamento` | Sim | `PharaohV2Test` | Milestone 6D-4 C |
| Terras do Faraó | Arqueiro de Rá / `pharaoh_ra_archer` | Atirador | Flecha de Rá / `ra_bow_shot` | Flecha Solar / `pharaoh_flecha_solar` | Sim | `PharaohV2Test` | 6D-4 A/F + galeria atual |
| Terras do Faraó | Olho de Hórus / `pharaoh_horus_eye` | Atirador / Suporte | Lança de Hórus / `horus_ranged_spear` | Lança do Julgamento / `pharaoh_lanca_do_julgamento` | Sim | `PharaohV2Test` | Milestone 6D-4 D |
| Terras do Faraó | Sentinela da Necrópole / `pharaoh_necropolis_sentinel` | Tank | Golpe da Necrópole / `necropolis_hand_strike` | Absorção / `pharaoh_absorcao` | Sim | `PharaohV2Test` | Milestone 6D-4 D |
| Terras do Faraó | Nakhtu-Aa / `pharaoh_nakhtu_aa` | Tank | Golpe de Espada / `nakhtu_sword_strike` | Provocação do Guardião / `pharaoh_provocacao_do_guardiao` | Sim | `PharaohV2Test` | 6D-4 A/F + galeria atual |

## Auditoria de cardinalidade e identidade

- `40/40` cards `Active` e `combat_design_version = 2`;
- exatamente `10` cards e `10` entradas de deck por facção;
- `40/40` `card_id`, `visual_id`, `action_id` e `special_id` únicos;
- nenhum ID desconhecido ou duplicado nos quatro decks;
- `44/44` identidades na galeria ativa: 40 Guerreiros + 4 Soldados-base;
- o texto de ataque **Golpe de Espada** aparece em Anúbis e Nakhtu-Aa, mas os IDs e contratos são distintos; não existe colisão técnica;
- contratos visuais legados ficam isolados como histórico e não definem o roster runtime V2.

## Evidências

- código/dados/testes: `TestLogs/Rework25D/Phase6D4/`;
- matriz visual Faraó: `A_Roster10.png` até `F_FullCombat40.png`;
- galeria ativa final: `TestLogs/Rework25D/Phase6D4/gallery/`;
- mapa obrigatório: `/Game/Core/L_Board25D_Prototype`.

**FASE 6D — 40 GUERREIROS V2 IMPLEMENTADOS — CONCLUÍDA.** Próxima etapa: [[Phase 7 - Overview|Fase 7]].
