---
aliases:
  - Terras do Farao V2
tags:
  - dimensional-collision
  - rework25d
  - faccoes-v2
---

# Terras do Faraó V2

> [!success] FASE 6D-4 — CONCLUÍDA
> Os 10 Guerreiros oficiais, seus ataques básicos, Mana `0–100`, 10 estratégias especiais e Eternidade estão conectados ao runtime autoritativo. `PharaohV2Test` passou com `272` checks; a regressão integrada passou `18/18`; os seis milestones visuais A–F foram validados no mapa 2.5D atual.

[[Facções V2|← Índice de Facções]] · [[Poderes de Facção#Terras do Faraó — Eternidade|Eternidade]] · [[Sistema de Mana]] · [[Efeitos do Gameplay V2]]

## Contrato runtime da 6D-4

- existem exatamente `10` cards `Active` de Terras do Faraó e `10` entradas no deck;
- os cinco IDs transitórios anteriores não pertencem ao pool V2 ativo;
- todos possuem um ataque básico V2, Mana de `0` a `100` e especial automático de custo `100`;
- os dez `SpecialId` resolvem estratégias registradas, sem fallback para especiais de debug;
- todos os dez são elegíveis para Eternidade; a política do receptor continua provisória;
- apresentação funcional em `PrototypePrimitive3D`; as primitives não são arte final;
- a futura arte 3D deverá manter a linguagem artística global do jogo e anatomia/equipamentos fisicamente coerentes.

## Roster implementado

| # | Guerreiro / `CardId` | Papel | Ataque básico | Especial / `SpecialId` | Contrato funcional |
| ---: | --- | --- | --- | --- | --- |
| 1 | **Escama de Sobek** / `pharaoh_sobek_scale` | Duelista | Golpe de Lança / `sobek_spear_strike` | **Escamas Serrote** / `pharaoh_escamas_serrote` | alvo a até duas casas, dano alto e Sangramento |
| 2 | **Mestre de Tahtib** / `pharaoh_tahtib_master` | Duelista | Golpe de Bastão / `tahtib_staff_strike` | **Figura em Oito** / `pharaoh_figura_em_oito` | modificador temporário de Velocidade de Ataque e Movimento, com expiração |
| 3 | **Assassina de Bastet** / `pharaoh_bastet_assassin` | Assassino | Golpe de Garras / `bastet_claw_strike` | **Garras de Bastet** / `pharaoh_garras_de_bastet` | salta ao inimigo elegível com menor Vida absoluta; continua somente se esse golpe matar; para com sobrevivente, sem alvo ou fim do combate; usa conjunto visitado e limite dos candidatos iniciais |
| 4 | **Lâmina de Anúbis** / `pharaoh_anubis_blade` | Assassino | Golpe de Espada / `anubis_sword_strike` | **Executor** / `pharaoh_executor` | usa porcentagem de Vida; em `<=20%` executa e concede Escudo somente se a execução matar |
| 5 | **Sacerdote de Heka** / `pharaoh_heka_priest` | Suporte | Projétil de Heka / `heka_magic_projectile` | **Maldição de Heka** / `pharaoh_maldicao_de_heka` | seleciona deterministicamente o inimigo elegível com maior Velocidade de Ataque e aplica Cegueira |
| 6 | **Embalsamador** / `pharaoh_embalmer` | Suporte | Projétil de Ossos / `embalmer_bone_projectile` | **Rito do Embalsamamento** / `pharaoh_rito_do_embalsamamento` | aplica Sangramento, Veneno e Queimadura como três camadas independentes, sem burst instantâneo indevido |
| 7 | **Arqueiro de Rá** / `pharaoh_ra_archer` | Atirador | Flecha de Rá / `ra_bow_shot` | **Flecha Solar** / `pharaoh_flecha_solar` | dano alto e Queimadura |
| 8 | **Olho de Hórus** / `pharaoh_horus_eye` | Atirador / Suporte | Lança de Hórus / `horus_ranged_spear` | **Lança do Julgamento** / `pharaoh_lanca_do_julgamento` | Roubo de Vida baseado na recuperação efetiva e conversão parcial em Regeneração ao aliado elegível de menor Vida |
| 9 | **Sentinela da Necrópole** / `pharaoh_necropolis_sentinel` | Tank | Golpe da Necrópole / `necropolis_hand_strike` | **Absorção** / `pharaoh_absorcao` | sustain próprio; converte parte da própria recuperação efetiva em Escudo próprio |
| 10 | **Nakhtu-Aa** / `pharaoh_nakhtu_aa` | Tank | Golpe de Espada / `nakhtu_sword_strike` | **Provocação do Guardião** / `pharaoh_provocacao_do_guardiao` | recebe Escudo e aplica Provocação aos inimigos elegíveis próximos |

Os campos legados `ability`, `combat_role` e `target_mode` permanecem `None` nos cards V2 por compatibilidade de schema. A autoridade de papel está em `primary_role`/`secondary_role`; a autoridade de combate está em `action` e `special`.

## Eternidade

Uma morte elegível de Guerreiro Faraó gera exatamente uma Alma e reavalia o receptor estável de protótipo. O modificador é aplicado por camada nomeada, sem exigir hook particular nas dez habilidades. Eventos repetidos da mesma morte não duplicam Alma. Summons fora do roster não contam como Guerreiros de Eternidade.

A política `StableFirstEligible`, o cap de Almas e a magnitude atual continuam `PROTOTYPE_TUNING / NOT_FINAL_BALANCE`; não são regra definitiva de design.

## Bastet e término de combate

A cadeia mantém um conjunto de alvos já visitados e um limite de segurança derivado dos candidatos iniciais. Cada novo salto exige que o golpe imediatamente anterior tenha matado. Se o último inimigo morrer, o cast confirma uma única vez, consome uma única carga de Mana e termina limpo; death events, Eternidade, targeting e cleanup continuam no coordenador central.

## PROTOTYPE_TUNING / NOT_FINAL_BALANCE

> [!danger] NÃO É BALANCEAMENTO FINAL
> Salvo os contratos estruturais explicitamente fechados acima, todos os stats, valores, áreas, durações, percentuais, escalas, configurações de Mana, DoTs, cura e Escudo vêm de `pharaoh_cards.json` como valores provisórios.

Continuam pendentes de decisão de balanceamento: dano/alcance além dos limites fechados, duração e magnitude dos buffs/status, limite de produção desejável da cadeia de Bastet, Escudo de Anúbis/Nakhtu, proporções de Hórus/Sentinela e política/magnitude/cap final de Eternidade.

## Validação da Fase 6D-4

| Gate | Resultado |
| --- | --- |
| build `MeuProjetoEditor Win64 Development` | **SUCCESS** |
| `PharaohV2Test` | **SUCCESS — 272 checks** |
| roster/deck Faraó | **SUCCESS — 10/10, IDs únicos, sem legado no pool V2** |
| roster global | **SUCCESS — 40 Guerreiros, 10 por facção** |
| quatro poderes com Guerreiros V2 reais | **SUCCESS** |
| Mana e auto-special dos dez | **SUCCESS** |
| rodadas consecutivas / cleanup | **SUCCESS** |
| regressão integrada | **18/18 SUCCESS** |
| galeria ativa | **SUCCESS — 44/44 identidades, 12 capturas, política `3/3/3/3`, zero achados** |
| runtime obrigatório | **SUCCESS — `/Game/Core/L_Board25D_Prototype`** |
| milestones A–F | **SUCCESS — seis capturas atuais** |
| checkpoint documental pós-6D | **CONCLUÍDO** |

Evidências: `TestLogs/Rework25D/Phase6D4/`. As imagens A–F comprovam roster, cadeia de Bastet, três DoTs, sustain distinto, Eternidade e o fechamento global de 40. Elas mostram primitives de protótipo, não personagens finais.

Status documental: **FASE 6D — CONCLUÍDA; FASE 7 EM ANDAMENTO COM 7A–7F IMPLEMENTADAS TECNICAMENTE**. O Prompt 3/4 aguarda teste manual de Smuri Nex; 7G/7H permanecem pendentes.
