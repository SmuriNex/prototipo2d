---
aliases:
  - Rework25D
tags:
  - dimensional-collision
  - rework25d
---

# Rework 2.5D

> [!important] FONTE DE VERDADE ATUAL
> Esta é a página inicial canônica do **Dimensional Collision — Rework 2.5D**. Notas identificadas como Beta 2, Legacy2D, checkpoint ou registro histórico não substituem esta documentação.

## Estado em uma frase

O jogo mantém o **gameplay lógico no board/grid** e apresenta a partida em um **mundo 3D com leitura 2.5D**, sem se transformar em um jogo de ação 3D livre.

> Funcionalidade primeiro. Arte e polish depois.

As **Fases 0–6D estão concluídas**. A infraestrutura 6C de Mana e poderes e as subfases 6D-1/2/3/4 passaram por build, testes, runtime e validações visuais. O runtime possui `10 + 10 + 10 + 10 = 40` Guerreiros V2, 40 ataques básicos, 40 especiais e quatro poderes integrados.

A **Fase 7 — Loop completo da partida** está **IMPLEMENTADA TECNICAMENTE**: [[Phase 7A - Estrutura da Partida|7A]] até [[Phase 7H - E2E|7H]] passaram por testes, build e runtime E2E. Evidências em `TestLogs/Rework25D/Phase7/`. O teste manual de Smuri Nex permanece pendente; Fase 7.5 e Fase 8 não foram iniciadas.

## Navegação canônica

- [[Roadmap Rework 2.5D]]
- [[Arquitetura 2.5D]]
- [[Gameplay V2]]
- [[Sistema de Mana]]
- [[Poderes de Facção]]
- [[Efeitos do Gameplay V2]]
- [[Facções V2]]
  - [[Poderosa Família V2]]
  - [[Távola Redonda V2]]
  - [[Era do Vapor V2]]
  - [[Terras do Faraó V2]]
- [[Pendências de Balanceamento]]
- [[Phase 7 - Overview]]
  - [[Phase 7A - Estrutura da Partida]]
  - [[Phase 7B - Economia Cartas Base]]
  - [[Phase 7C - Pareamento Scouting Ghost]]
  - [[Phase 7D - Base Dano Ranking]]
  - [[Phase 7E - Eventos Macro]]
  - [[Phase 7F - Bots]]
  - [[Phase 7G - Menu Eliminacao Resultados]]
  - [[Phase 7H - E2E]]
- [[DocumentationAudit]]

## Situação técnica atual

- mapa legado da Beta 2: `/Game/Core/L_Board2D`;
- mapa atual do Rework: `/Game/Core/L_Board25D_Prototype`;
- arena fullscreen, câmera fixa/inclinada de leitura 2.5D e HUD sobreposto ao mundo;
- Standings na lateral esquerda, cartas e controles nas bordas e centro preservado para o combate;
- `Legacy2D` preservado, `PrototypePrimitive3D` atual e `FinalCharacter3D` futuro;
- Guerreiros e Soldados usam primitives 3D como placeholders funcionais;
- posição autoritativa continua lógica e bidimensional: `BoardPosition → Mapper → World Space`;
- combate 2.5D validado com targeting, melee, ranged, movimento, facing, projéteis placeholder, dano, cura, Escudo, status, push/pull, morte, cleanup e retorno à Preparação.
- `UNSManaComponent` por Guerreiro `ModularV2`, com estado `0–100`, geração em hit válido, regeneração em passos fixos, auto-cast e gasto somente após confirmação;
- `UNSGameplayV2CoordinatorComponent` autoritativo e orientado a eventos para os quatro poderes, com ownership por jogador/facção/`InstanceId`;
- camadas nomeadas de Eternidade, Igualdade e Fortuna, além do contexto genérico de Pressão para especiais, sem corromper stats base;
- escolha temporária de Receptor da Pressão/Referência da Igualdade na Preparação por unidade selecionada + `F`;
- inspeção mostra Mana; painel lateral mostra estado do poder da facção;
- oito suítes isoladas da Fase 6C passaram com `245` checks; `17` regressões e `4` fluxos `FactionE2E` também passaram;
- a matriz visual específica passou com sete capturas atuais de Mana, Pressão, Eternidade, Igualdade e Fortuna;
- roster runtime da Poderosa Família reduzido aos 10 IDs V2, sem cards antigos no pool oficial;
- dez estratégias individuais registradas, com auto-special em `100` Mana e consumo somente após efeito confirmado;
- cadeia compartilhada de `Marked`, transferência autoritativa de Gold e `EffectiveGoldForFortune = RealGold + TemporaryFortuneGoldBonus` integrados na 6D-1;
- os quatro milestones visuais da 6D-1 passaram no mapa atual: roster, `Marked`, economia/Fortuna e combate com Mana/especiais;
- roster runtime da Távola reduzido aos 10 IDs V2, com exatamente dois Guerreiros de cada papel;
- dez estratégias da Távola registradas, Igualdade reutilizada sem hooks paralelos e status genéricos compartilhados, incluindo Lentidão de Ataque e Invisibilidade;
- `RoundTableV2Test` passou com `218` checks, a regressão 6C com `245` e a Família com `222`;
- os cinco milestones visuais A–E da 6D-2 passaram no mapa atual;
- o roster runtime da Era do Vapor usa 10 IDs V2, 10 especiais, Pressão declarativa e `NonRosterSummon`; `SteamV2Test` passou com `207` checks;
- o roster runtime de Terras do Faraó usa 10 IDs V2 e 10 especiais; `PharaohV2Test` passou com `272` checks;
- o fechamento global passou com 40 Guerreiros, regressão integrada `18/18`, galeria `44/44` e seis milestones 6D-4 atuais;
- todos os números necessários ao protótipo estão centralizados e marcados `PROTOTYPE_TUNING / NOT_FINAL_BALANCE` — **NÃO SÃO BALANCEAMENTO FINAL**.

## Gate histórico da Fase 6C

| Gate | Estado desta rodada |
| --- | --- |
| infraestrutura no fonte | **IMPLEMENTADA** |
| build com `-WaitMutex -NoUBA -MaxParallelActions=1 -NoSharedPCH` | **SUCCESS** |
| suítes novas | **8/8 SUCCESS — 245 checks** |
| regressões | **17/17 SUCCESS** |
| `FactionE2E` | **4/4 SUCCESS** |
| runtime automatizado em `/Game/Core/L_Board25D_Prototype` | **SUCCESS** |
| matriz visual dedicada | **SUCCESS — 7 capturas atuais** |
| aprovação manual do usuário | **PENDENTE** |

Evidências sob `TestLogs/Rework25D/Phase6C/`: `20260823-2240-final-verification/`, `20260823-2244-regression-final/`, `20260823-2246-gameplay-regression-final/`, `20260823-2242-e2e-final/` e `20260823-visual-final/`. Capturas atuais: `MeuProjeto/Saved/TestLogs/Phase6CVisual/`.

`BUILD OK + TESTS OK + RUNTIME OK + VISUAL INSPECTION OK` ficaram verdes naquele gate. O checkpoint pós-6D consolidou depois a Fase 6C como **CONCLUÍDA**; a tabela preserva somente a fotografia de aceite daquele momento.

## Gate histórico da Fase 6D-1

| Gate | Estado desta rodada |
| --- | --- |
| roster oficial da Poderosa Família | **IMPLEMENTADO — 10/10** |
| build `MeuProjetoEditor Win64 Development` | **SUCCESS** |
| suíte `PowerfulFamilyV2Test` | **SUCCESS — 222 checks** |
| matriz de regressão do escopo | **20/20 SUCCESS** — 8 suítes 6C, suíte da Família e 11 regressões de gameplay |
| runtime em `/Game/Core/L_Board25D_Prototype` | **SUCCESS** |
| milestones visuais A–D | **SUCCESS — 4 capturas finais atuais** |
| teste manual do usuário | **PENDENTE** |

Evidências sob `TestLogs/Rework25D/Phase6D1/`: `20260824-audit-fixes/`, `20260824-regression-final/`, `20260824-visual-final/` e as capturas finais `A_Roster10.png`, `B_MarkedChain.png`, `C_EconomyFortune.png` e `D_FullCombatManaSpecials.png`.

Este gate preserva a evidência específica da **6D-1 — Poderosa Família implementada**. Távola e Vapor foram promovidas depois pelas 6D-2/6D-3; o roster ainda pendente é registrado nos gates seguintes. `PrototypePrimitive3D` continua sendo a apresentação funcional sem arte final e todos os números individuais permanecem `PROTOTYPE_TUNING / NOT_FINAL_BALANCE`.

## Gate histórico da Fase 6D-2

| Gate | Estado desta rodada |
| --- | --- |
| roster oficial da Távola Redonda | **IMPLEMENTADO — 10/10** |
| build `MeuProjetoEditor Win64 Development` | **SUCCESS** |
| suíte `RoundTableV2Test` | **SUCCESS — 218 checks** |
| regressão da infraestrutura 6C | **8/8 SUCCESS — 245 checks** |
| regressão da Poderosa Família | **SUCCESS — 222 checks** |
| galeria runtime ativa | **SUCCESS — 54/54 identidades, política 4/4/3/3, zero achados** |
| runtime em `/Game/Core/L_Board25D_Prototype` | **SUCCESS** |
| milestones visuais A–E | **SUCCESS — 5 capturas finais atuais** |
| teste manual do usuário | **PENDENTE** |

Evidências em `TestLogs/Rework25D/Phase6D2/`. Este gate histórico marca somente **6D-2 — Távola Redonda implementada**; Vapor foi promovida posteriormente pela 6D-3. `PrototypePrimitive3D` e todo tuning individual continuam provisórios.

## Gate histórico da Fase 6D-3

| Gate | Estado desta rodada |
| --- | --- |
| roster oficial da Era do Vapor | **IMPLEMENTADO — 10/10** |
| build `MeuProjetoEditor Win64 Development` | **SUCCESS** |
| suíte `SteamV2Test` | **SUCCESS — 207 checks** |
| regressões 6C / Família / Távola | **SUCCESS** |
| dados/status/galeria runtime | **SUCCESS — 45 ativos, 17 status, 49 identidades** |
| runtime em `/Game/Core/L_Board25D_Prototype` | **SUCCESS** |
| milestones visuais A–F | **SUCCESS — 6 capturas finais atuais** |
| teste manual do usuário | **PENDENTE; avanço para 6D-4 autorizado** |

Evidências em `TestLogs/Rework25D/Phase6D3/`. Este gate marca somente **6D-3 — Era do Vapor implementada** e preserva a fotografia anterior à promoção posterior de Faraó.

## Gate final da Fase 6D-4 e fechamento da 6D

| Gate | Estado desta rodada |
| --- | --- |
| roster oficial de Terras do Faraó | **IMPLEMENTADO — 10/10** |
| roster global | **IMPLEMENTADO — 40/40, `10/10/10/10`, sem legado/duplicidade** |
| build `MeuProjetoEditor Win64 Development` | **SUCCESS** |
| suíte `PharaohV2Test` | **SUCCESS — 272 checks** |
| regressão integrada | **18/18 SUCCESS** |
| quatro poderes com unidades V2 reais | **SUCCESS** |
| galeria runtime ativa | **SUCCESS — 44/44 identidades, 12 capturas, política `3/3/3/3`** |
| runtime em `/Game/Core/L_Board25D_Prototype` | **SUCCESS** |
| milestones visuais A–F | **SUCCESS — 6 capturas finais atuais** |
| checkpoint documental pós-6D | **CONCLUÍDO** |

Evidências históricas em `TestLogs/Rework25D/Phase6D4/`. Estado canônico atual: **FASE 6D — CONCLUÍDA; FASE 7 — IMPLEMENTADA TECNICAMENTE, AGUARDANDO TESTE MANUAL**.

## Direção de arte

A produção 2D existente pertence à **Beta 2 / Legacy2D** e permanece como histórico. A direção futura é de personagens 3D estilizados apresentados em 2.5D, mas ainda **não há Art Bible final fechada** para estilo, polycount, shader, base mesh ou skeleton.

Qualquer produção artística futura deverá manter uma linguagem visual coerente em todos os personagens e elementos, para que tudo pareça pertencer ao mesmo jogo. As regras concretas desse estilo serão fechadas na Fase 9; esta nota não as inventa antecipadamente.

## Regra de autoridade

Quando houver divergência:

1. estas notas canônicas definem o design atual do Rework;
2. as notas das Fases 0–5 registram o que já foi implementado e validado;
3. notas com aviso de legado preservam a história da Beta 2, mas não orientam o design atual.

Valores temporários das Fases 6C e 6D-1/2/3 nunca prevalecem como regra de design: qualquer item marcado `PROTOTYPE_TUNING / NOT_FINAL_BALANCE` continua aberto em [[Pendências de Balanceamento]].
