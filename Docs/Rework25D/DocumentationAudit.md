---
aliases:
  - Auditoria da Documentação
tags:
  - dimensional-collision
  - rework25d
---

# Documentation Audit

[[Rework 2.5D|← Página central]]

> [!important] AUTORIDADE MAIS RECENTE
> A auditoria original e as seções incrementais abaixo são preservadas como histórico. O estado vigente está em **Auditoria incremental — Fase 7E + 7F**, no fim desta nota: 7A–7F implementadas tecnicamente, 7G/7H pendentes e Fase 7 ainda não concluída.

## Escopo e decisão

O `.obsidian` está na raiz do repositório; portanto, o repositório inteiro é o Vault auditado. A auditoria inspecionou os **86 documentos Markdown existentes antes desta tarefa**: 81 notas autorais e cinco evidências Markdown em `TestLogs`. Binários, logs de texto e conteúdo de `Saved` não são notas do Obsidian e ficaram fora da matriz.

Após a instrução explícita para eliminar do Obsidian o que não é mais compatível, notas exclusivamente baseadas em 2D/Paper2D, sprites finais, roster de 15, ação única, especializações NV3/NV5 ou roadmap visual antigo foram removidas do conjunto ativo. Como eram rastreadas, continuam recuperáveis pelo histórico do Git. Checkpoints e logs foram mantidos e receberam aviso de histórico.

O workspace do Obsidian também foi atualizado para abrir [[Rework 2.5D]], usar essa página nos painéis de links/sumário e retirar arquivos temporários, screenshots e notas eliminadas da lista de recentes. Essa configuração não entra nas contagens Markdown abaixo.

## Resultado quantitativo

### Estado encontrado nos 86 documentos originais

| Classificação | Quantidade |
| --- | ---: |
| ATUAL | 20 |
| DESATUALIZADA | 4 |
| LEGADO BETA 2 | 24 |
| CONFLITANTE | 28 |
| PRECISA DE ATUALIZAÇÃO | 10 |
| **Total inspecionado** | **86** |

### Ação executada

| Ação | Quantidade |
| --- | ---: |
| mantida sem alteração | 20 |
| atualizada/reclassificada no próprio arquivo | 30 |
| removida do Vault ativo | 36 |
| novas notas canônicas criadas | 14 |
| **documentos Markdown no Vault após a tarefa** | **64** |

## Matriz dos documentos originais

`Estado encontrado` descreve a situação antes desta auditoria. `Estado final` registra o resultado desta tarefa.

| # | Documento | Estado encontrado | Problema ou contexto | Ação | Estado final |
| ---: | --- | --- | --- | --- | --- |
| 1 | `_Arquivo/2026-07-prototipos-antigos/2026-07-21.md` | DESATUALIZADA | arquivo vazio | removido | REMOVIDO |
| 2 | `_Arquivo/2026-07-prototipos-antigos/deck de teste.md` | LEGADO BETA 2 | primeiro deck de teste | aviso e link V2 adicionados | LEGADO MARCADO |
| 3 | `_Arquivo/2026-07-prototipos-antigos/decks iniciais.md` | LEGADO BETA 2 | decks iniciais anteriores | aviso e link V2 adicionados | LEGADO MARCADO |
| 4 | `_Arquivo/2026-07-prototipos-antigos/Log_da_IA.md` | LEGADO BETA 2 | cronologia de protótipos antigos | aviso histórico adicionado | LEGADO MARCADO |
| 5 | `Como_testar_o_prototipo.md` | DESATUALIZADA | mapa, sprites e especializações antigos | removido; fases atuais documentam validação | REMOVIDO |
| 6 | `decks.md` | CONFLITANTE | 15 por facção e especializações | reescrito como índice dos 40 V2 | ATUALIZADO |
| 7 | `Docs/Asset_Provenance.md` | CONFLITANTE | gate exclusivo da produção 2D | removido | REMOVIDO |
| 8 | `Docs/Ataque_Defesa_Formacoes.md` | ATUAL | regras funcionais ainda aplicáveis | nenhuma | ATUAL |
| 9 | `Docs/Atributos_V2.md` | ATUAL | nove atributos continuam válidos | nenhuma | ATUAL |
| 10 | `Docs/Audio_Prototipo.md` | ATUAL | áudio explicitamente placeholder | nenhuma | ATUAL |
| 11 | `Docs/Auditoria_Semantica_Visual_2026-08-13.md` | LEGADO BETA 2 | auditoria datada de 60 sprites | removido do Vault ativo | REMOVIDO |
| 12 | `Docs/Auditoria_Visual_Elenco_2026-08-16.md` | LEGADO BETA 2 | auditoria do elenco 2D | removido do Vault ativo | REMOVIDO |
| 13 | `Docs/Balanceamento_Raridades.md` | CONFLITANTE | cards/nomes do roster anterior | removido; números V2 não foram inventados | REMOVIDO |
| 14 | `Docs/Base_Rarity_Progression_V2.md` | CONFLITANTE | resumo ambíguo/redundante da progressão antiga | removido | REMOVIDO |
| 15 | `Docs/Biblia_Visual_Dimensional_Collision.md` | CONFLITANTE | declarava Art Bible 2D final/obrigatória | removido; Art Bible final permanece futura | REMOVIDO |
| 16 | `Docs/Buffs_Permanentes.md` | ATUAL | autoridade técnica desacoplada | nenhuma | ATUAL |
| 17 | `Docs/Card_Data_Schema_V2.md` | CONFLITANTE | schema de ação única, sem Mana/especial | removido; novo schema aguarda Fase 6C | REMOVIDO |
| 18 | `Docs/Checkpoints/2026-08-09_Marco1_Baseline.md` | LEGADO BETA 2 | snapshot anterior | aviso histórico adicionado | LEGADO MARCADO |
| 19 | `Docs/Checkpoints/2026-08-09_Marco2_Mercado_Removido.md` | LEGADO BETA 2 | snapshot anterior | aviso histórico adicionado | LEGADO MARCADO |
| 20 | `Docs/Checkpoints/2026-08-09_Marco3_Conselho_de_Guerra.md` | LEGADO BETA 2 | snapshot anterior | aviso histórico adicionado | LEGADO MARCADO |
| 21 | `Docs/Checkpoints/2026-08-09_Marco4_Tavola_Redonda.md` | LEGADO BETA 2 | roster/arte 2D anteriores | aviso histórico adicionado | LEGADO MARCADO |
| 22 | `Docs/Checkpoints/2026-08-09_Marco5_Poderosa_Familia.md` | LEGADO BETA 2 | roster/especializações anteriores | aviso histórico adicionado | LEGADO MARCADO |
| 23 | `Docs/Checkpoints/2026-08-09_Productization_AB_Sprites.md` | LEGADO BETA 2 | integridade de sprites da Beta 2 | aviso histórico adicionado | LEGADO MARCADO |
| 24 | `Docs/Checkpoints/2026-08-09_Productization_C_Inspection_Council_Base.md` | LEGADO BETA 2 | snapshot de productização | aviso histórico adicionado | LEGADO MARCADO |
| 25 | `Docs/Checkpoints/2026-08-09_Productization_DE_Specializations.md` | LEGADO BETA 2 | NV3/NV5 removido do design | aviso de mecânica removida adicionado | LEGADO MARCADO |
| 26 | `Docs/Checkpoints/2026-08-13_Auditoria_Reconstrucao_Visual.md` | LEGADO BETA 2 | baseline visual anterior | aviso histórico adicionado | LEGADO MARCADO |
| 27 | `Docs/Checkpoints/2026-08-15_Auditoria_Gameplay_Doutrina_Conselho2.md` | LEGADO BETA 2 | snapshot anterior às Fases 6A/6B | aviso histórico adicionado | LEGADO MARCADO |
| 28 | `Docs/Checkpoints/Antes_Combat_Rework_V2.md` | LEGADO BETA 2 | baseline do contrato anterior | aviso histórico adicionado | LEGADO MARCADO |
| 29 | `Docs/Checkpoints/Antes_Productization.md` | LEGADO BETA 2 | baseline anterior | aviso histórico adicionado | LEGADO MARCADO |
| 30 | `Docs/Combat_Actions_V2.md` | CONFLITANTE | exatamente uma ação por Guerreiro | removido | REMOVIDO |
| 31 | `Docs/Combat_Rework_V2.md` | CONFLITANTE | declarava inexistência de Mana | removido | REMOVIDO |
| 32 | `Docs/Conselho_de_Guerra.md` | PRECISA DE ATUALIZAÇÃO | contrato inteiro `3/6/9/12`, três Diretivas e tiers foi substituído | conteúdo histórico preservado nos checkpoints/log; nota redundante removida no pós-6D e substituída por [[Phase7/Phase 7E - Eventos Macro|Fase 7E]] | REMOVIDO |
| 33 | `Docs/Diagnostico_Artefatos_Sprites.md` | LEGADO BETA 2 | diagnóstico exclusivo de sprites | removido do Vault ativo | REMOVIDO |
| 34 | `Docs/Direcao_de_Arte_2D.md` | CONFLITANTE | 2D obrigatório como direção final | removido; Art Bible final não foi inventada | REMOVIDO |
| 35 | `Docs/Efeitos_Combate.md` | ATUAL | efeitos funcionais/placeholder da Fase 5 | nenhuma | ATUAL |
| 36 | `Docs/Evolucoes_Ramificadas.md` | CONFLITANTE | NV3/NV5 removido do Gameplay V2 | removido | REMOVIDO |
| 37 | `Docs/Faccoes/Poderosa_Familia.md` | CONFLITANTE | roster antigo de 15 | removido; substituído por roster V2 | REMOVIDO |
| 38 | `Docs/Faccoes_Pool_Raridades.md` | CONFLITANTE | 15 por facção e regras antigas | removido | REMOVIDO |
| 39 | `Docs/Guerreiros_Era_do_Vapor.md` | CONFLITANTE | roster/especializações anteriores | removido; substituído por roster V2 | REMOVIDO |
| 40 | `Docs/Guerreiros_Terras_do_Farao.md` | CONFLITANTE | roster/especializações anteriores | removido; substituído por roster V2 | REMOVIDO |
| 41 | `Docs/Inspecao_Sinergias.md` | ATUAL | UI e autoridade ainda aplicáveis | nenhuma | ATUAL |
| 42 | `Docs/Main_Menu_and_Match_Flow.md` | DESATUALIZADA | Jogar apontava para `L_Board2D` e arte 2D | mapa/direção/roadmap atualizados | ATUALIZADO |
| 43 | `Docs/Mercado_de_Guerra.md` | ATUAL | já identifica corretamente o sistema como removido | nenhuma | ATUAL |
| 44 | `Docs/Migration_Combat_V1_to_V2.md` | CONFLITANTE | migração para ação única | removido; nova migração depende da Fase 6C | REMOVIDO |
| 45 | `Docs/Pipeline_Sprites.md` | CONFLITANTE | Paper2D tratado como pipeline futuro | removido | REMOVIDO |
| 46 | `Docs/Plano_Producao_Visual_Elenco_V2.md` | CONFLITANTE | plano para 60 sprites | removido | REMOVIDO |
| 47 | `Docs/Preparacao_Visual_Proxima_Fase.md` | CONFLITANTE | antiga etapa visual apresentada como próxima | removido | REMOVIDO |
| 48 | `Docs/Progressao_Base_Economia.md` | ATUAL | contrato do runtime até a Fase 5 | nenhuma | ATUAL |
| 49 | `Docs/Prova_Conceito_Farao.md` | LEGADO BETA 2 | prova visual 2D datada | removido do Vault ativo | REMOVIDO |
| 50 | `Docs/Raridades_V2.md` | ATUAL | contrato técnico não contradito | nenhuma | ATUAL |
| 51 | `Docs/Refatoracao_Gameplay.md` | PRECISA DE ATUALIZAÇÃO | árvore de dados tinha só duas facções e testes apontavam ao README antigo | quatro facções, escopo e links de fase atualizados | ATUALIZADO |
| 52 | `Docs/Relatorio_Balanco_Elenco_V2.md` | CONFLITANTE | 60 Guerreiros, 15/facção, ação única | removido | REMOVIDO |
| 53 | `Docs/Remocao_Temporaria_Suportes.md` | ATUAL | estado técnico do pool da Fase 5 | nenhuma | ATUAL |
| 54 | `Docs/Rework25D/Architecture_Before_Rework.md` | ATUAL | baseline explicitamente “antes do Rework” | nenhuma | ATUAL |
| 55 | `Docs/Rework25D/Beta2_Freeze.md` | ATUAL | freeze explicitamente histórico e verificável | nenhuma | ATUAL |
| 56 | `Docs/Rework25D/MigrationInventory.md` | ATUAL | inventário da migração atual | nenhuma | ATUAL |
| 57 | `Docs/Rework25D/Phase1_VisualRepresentationArchitecture.md` | ATUAL | arquitetura de backends | nenhuma | ATUAL |
| 58 | `Docs/Rework25D/Phase2_FullscreenArenaAndHUD.md` | ATUAL | arena/câmera/HUD atuais | nenhuma | ATUAL |
| 59 | `Docs/Rework25D/Phase3_PrototypePrimitive3D.md` | ATUAL | primitives atuais e Legacy2D explícito | nenhuma | ATUAL |
| 60 | `Docs/Rework25D/Phase4_BoardSpatialInteraction.md` | ATUAL | Board → World e interação atual | nenhuma | ATUAL |
| 61 | `Docs/Rework25D/Phase5_Combat25D.md` | ATUAL | combate 2.5D validado | nenhuma | ATUAL |
| 62 | `Docs/Sprites_Animacoes.md` | CONFLITANTE | sprites/Paper2D como direção vigente | removido | REMOVIDO |
| 63 | `Docs/Status_Effects_V2.md` | PRECISA DE ATUALIZAÇÃO | números da Fase 5 podiam parecer balanceamento V2 | escopo técnico adicionado e link canônico | ATUALIZADO |
| 64 | `Docs/Telemetria_e_Balanceamento.md` | PRECISA DE ATUALIZAÇÃO | especializações registradas como atuais | escopo de runtime/legado adicionado | ATUALIZADO |
| 65 | `Docs/Templates/Warrior_Design_Template.md` | CONFLITANTE | template de ação única e sem Mana | refeito para básico + Mana + especial | ATUALIZADO |
| 66 | `Docs/UI_Style_Guide.md` | PRECISA DE ATUALIZAÇÃO | dependia de Art Bible/Direção 2D removidas | escopo funcional e direção 2.5D adicionados | ATUALIZADO |
| 67 | `Docs/VerticalSlice_Visual.md` | CONFLITANTE | câmera/UMG/representação exclusivamente 2D | removido; arquitetura 2.5D o substitui | REMOVIDO |
| 68 | `Docs/Visual_Asset_Backlog.md` | CONFLITANTE | backlog de 60 sprites como próxima produção | removido | REMOVIDO |
| 69 | `Docs/Warrior_Roles_V2.md` | ATUAL | papéis compatíveis com os rosters V2 | nenhuma | ATUAL |
| 70 | `Docs/Workflow_VSCode_Unreal.md` | PRECISA DE ATUALIZAÇÃO | orientação de assets ainda tratava sprites como fluxo corrente | backend atual e Fase 9 esclarecidos | ATUALIZADO |
| 71 | `Era do Vapor.md` | CONFLITANTE | roster antigo de 15 | removido; substituído por [[Era do Vapor V2]] | REMOVIDO |
| 72 | `estilo do tabuleiro do jogo.md` | CONFLITANTE | arena 2D/painel antigo | removido; substituído por [[Arquitetura 2.5D]] | REMOVIDO |
| 73 | `estilo gráfico do jogo e animações.md` | CONFLITANTE | 2D/sprites como direção permanente | removido | REMOVIDO |
| 74 | `ideia do jogo.md` | CONFLITANTE | apresentava o produto atual como exclusivamente 2D | removido; substituído por [[Rework 2.5D]] | REMOVIDO |
| 75 | `Log_da_IA.md` | LEGADO BETA 2 | título “estado vigente” e cronologia antiga | renomeado internamente e marcado como histórico | LEGADO MARCADO |
| 76 | `loop da partida.md` | PRECISA DE ATUALIZAÇÃO | dizia haver só duas facções e não separava runtime/design | escopo e quatro facções corrigidos | ATUALIZADO |
| 77 | `mecânicas do jogo.md` | PRECISA DE ATUALIZAÇÃO | runtime Beta 2 parecia design futuro | título/escopo e remoção de NV3 esclarecidos | ATUALIZADO |
| 78 | `README.md` | DESATUALIZADA | título 2D, mapa antigo, sprites finais e roadmap antigo | reescrito para o Rework 2.5D | ATUALIZADO |
| 79 | `Terras do Faraó.md` | CONFLITANTE | roster antigo de 15 | removido; substituído por [[Terras do Faraó V2]] | REMOVIDO |
| 80 | `tipos de cartas.md` | PRECISA DE ATUALIZAÇÃO | futura troca por sprites e links para rosters antigos | escopo/representação/links atualizados | ATUALIZADO |
| 81 | `unidades e posicionamento.md` | PRECISA DE ATUALIZAÇÃO | não distinguia regra lógica da apresentação 2.5D | escopo e links arquiteturais adicionados | ATUALIZADO |
| 82 | `TestLogs/Rework25D/Phase3/PrimitiveProfileAudit.md` | ATUAL | evidência gerada e claramente limitada à Fase 3/runtime de 60 | nenhuma | ATUAL |
| 83 | `TestLogs/VisualAudit/CharacterVisualAudit.md` | LEGADO BETA 2 | auditoria “Before” de 64 identidades 2D | removido do Vault ativo | REMOVIDO |
| 84 | `TestLogs/VisualAudit/AnatomyEquipmentContractValidation.md` | LEGADO BETA 2 | contrato anatômico do roster 2D de 60 | removido do Vault ativo | REMOVIDO |
| 85 | `TestLogs/VisualAudit/Part2_Rework/CardBoardInspectionMatrix.md` | LEGADO BETA 2 | matriz de atlas/sprites do roster anterior | removido do Vault ativo | REMOVIDO |
| 86 | `TestLogs/VisualAudit/Part2_Rework/CharacterVisualAudit.md` | LEGADO BETA 2 | auditoria “After” de 64 identidades 2D | removido do Vault ativo | REMOVIDO |

## Novas notas canônicas

| # | Documento | Responsabilidade | Estado |
| ---: | --- | --- | --- |
| 1 | [[Rework 2.5D]] | página inicial e autoridade | ATUAL |
| 2 | [[Roadmap Rework 2.5D]] | Fases 0–10 | ATUAL |
| 3 | [[Arquitetura 2.5D]] | backends, arena, mapa, Board → World e dummies | ATUAL |
| 4 | [[Gameplay V2]] | contrato global, infraestrutura 6C e integração de 6D-1/2/3/4 | ATUAL — FASE 6D CONCLUÍDA |
| 5 | [[Sistema de Mana]] | Mana 0–100, especial automático e aplicação nos 40 V2 | ATUAL — FASE 6D CONCLUÍDA |
| 6 | [[Poderes de Facção]] | Pressão, Eternidade, Igualdade e Fortuna com rosters V2 reais | ATUAL — FASE 6D CONCLUÍDA |
| 7 | [[Efeitos do Gameplay V2]] | catálogo, camadas técnicas e efeitos usados pelas quatro facções | ATUAL — FASE 6D CONCLUÍDA |
| 8 | [[Facções V2]] | índice e contrato runtime dos 40 Guerreiros | ATUAL — 40 IMPLEMENTADOS |
| 9 | [[Poderosa Família V2]] | roster runtime de 10, ataques e especiais | ATUAL — 6D-1 CONCLUÍDA |
| 10 | [[Távola Redonda V2]] | roster runtime de 10, ataques e especiais | ATUAL — 6D-2 CONCLUÍDA |
| 11 | [[Era do Vapor V2]] | roster runtime de 10, ataques e especiais | ATUAL — 6D-3 CONCLUÍDA |
| 12 | [[Terras do Faraó V2]] | roster runtime de 10, ataques e especiais | ATUAL — 6D-4 CONCLUÍDA |
| 13 | [[Pendências de Balanceamento]] | lista única do que não tem números aprovados | ATUAL |
| 14 | [[DocumentationAudit]] | matriz de classificação e ações | ATUAL |
| 15 | [[Phase7/Phase 7 - Overview|Phase 7 - Overview]] | índice, autoridade e sequência 7A–7H | ATUAL — PRÓXIMA, NÃO IMPLEMENTADA |
| 16 | [[Phase7/Phase 7A - Estrutura da Partida|Fase 7A]] | estrutura, baseline e ordem das rodadas | ATUAL — DESIGN |
| 17 | [[Phase7/Phase 7B - Economia Cartas Base|Fase 7B]] | economia, raridade, pool, merge e Base | ATUAL — DESIGN |
| 18 | [[Phase7/Phase 7C - Pareamento Scouting Ghost|Fase 7C]] | pareamento, scouting e Ghost | ATUAL — DESIGN |
| 19 | [[Phase7/Phase 7D - Base Dano Ranking|Fase 7D]] | Base, dano, empate, eliminação e ranking | ATUAL — DESIGN |
| 20 | [[Phase7/Phase 7E - Eventos Macro|Fase 7E]] | Doutrinas, Conselho e Fratura | ATUAL — DESIGN |
| 21 | [[Phase7/Phase 7F - Bots|Fase 7F]] | heurísticas e informação permitida aos bots | ATUAL — DESIGN |
| 22 | [[Phase7/Phase 7G - Menu Eliminacao Resultados|Fase 7G]] | menu, configurações, espectador e resultados | ATUAL — DESIGN |
| 23 | [[Phase7/Phase 7H - E2E|Fase 7H]] | critérios E2E de vitória e derrota | ATUAL — DESIGN |

## Conflitos após a auditoria

### Auditoria incremental — Fase 6C (2026-08-23)

A infraestrutura de Gameplay V2 passou a existir no fonte depois da auditoria quantitativa original acima. Foram revistos os documentos canônicos de Mana, Gameplay V2, poderes, efeitos/camadas, balanceamento, facções, rosters, roadmap, página central e `Log_da_IA.md`. Callouts de estado no `README`, loop, mecânicas, tipos de carta, fluxo de menu e refatoração também foram alinhados sem reescrever as regras herdadas desses documentos.

- alegações de “implementação ainda não iniciada” foram substituídas pelo estado verificável **infraestrutura implementada / validações técnica e visual aprovadas / aprovação manual pendente**;
- todos os números usados para exercitar Mana e poderes foram inventariados como `PROTOTYPE_TUNING / NOT_FINAL_BALANCE` e **NÃO SÃO BALANCEAMENTO FINAL**;
- os quatro rosters e as 40 habilidades individuais foram mantidos como design canônico reservado à **Fase 6D**;
- nenhuma nota obsoleta, removida ou exclusivamente Legacy2D foi recuperada;
- build passou com `-WaitMutex -NoUBA -MaxParallelActions=1 -NoSharedPCH`;
- as oito suítes da Fase 6C passaram com `245` checks; `17/17` regressões e `4/4` fluxos `FactionE2E` também passaram;
- as execuções carregaram `/Game/Core/L_Board25D_Prototype`, e os quatro E2E normais passaram na rodada final;
- a matriz visual específica foi concluída com sete capturas atuais de Mana, Pressão, Eternidade, Igualdade e Fortuna;
- somente a aprovação manual do usuário permanece pendente.

Evidências sob `TestLogs/Rework25D/Phase6C/`: `20260823-2240-final-verification/`, `20260823-2244-regression-final/`, `20260823-2246-gameplay-regression-final/`, `20260823-2242-e2e-final/` e `20260823-visual-final/`. As capturas atuais ficam em `MeuProjeto/Saved/TestLogs/Phase6CVisual/`.

No fechamento da auditoria incremental da 6C, nenhuma contradição conhecida ficou apresentada como fonte atual. Naquele ponto, [[Facções V2]] e os quatro rosters ainda descreviam conteúdo individual futuro da Fase 6D; a seção seguinte registra a promoção posterior da primeira facção.

### Auditoria incremental — Fase 6D-1 (2026-08-24)

A documentação canônica foi sincronizada com a implementação exclusiva da Poderosa Família V2, preservando a Fase 6C como infraestrutura histórica validada e sem promover a Fase 6D inteira.

- os 15 cards runtime antigos da Poderosa Família deram lugar aos 10 IDs oficiais V2; as outras três facções permanecem temporariamente com 15 cada, totalizando `55` Guerreiros ativos;
- os dez ataques básicos, Mana `0–100` e dez especiais automáticos foram conectados ao registry extensível da 6C, sem fallback silencioso para especiais genéricos;
- `Marked` reutiliza o status autoritativo, com refresh, expiração, cleanup, três produtores e dois consumidores no roster;
- Esattore transfere Gold real pela operação oficial e dispara o recálculo de Fortuna; Contabile usa `EffectiveGoldForFortune = RealGold + TemporaryFortuneGoldBonus`, sem criar moeda gastável;
- build passou, `PowerfulFamilyV2Test` passou com `222` checks e a matriz de regressão do escopo encerrou `20/20 SUCCESS` — 8 suítes 6C, a suíte da Família e 11 regressões de gameplay;
- a galeria ativa foi migrada da expectativa histórica `15/15/15/15` para a política runtime `15/15/15/10`; `VisualGalleryTest` passou com `59/59` identidades e `15` capturas, mantendo a Família como `PrototypePrimitive3D` e sem declarar arte final;
- os milestones A–D passaram no mapa `/Game/Core/L_Board25D_Prototype`, comprovando roster, cadeia de `Marked`, economia/Fortuna e combate com Mana/especiais;
- a apresentação permanece `PrototypePrimitive3D`; arte/modelos finais não fazem parte da 6D-1;
- todos os stats, durações, percentuais, alcances, multiplicadores e demais números do protótipo permanecem `PROTOTYPE_TUNING / NOT_FINAL_BALANCE`;
- Távola Redonda, Era do Vapor e Terras do Faraó — 30 Guerreiros e 30 especiais — continuam pendentes nas etapas restantes da Fase 6D;
- somente o teste manual do usuário permanece pendente para a aceitação da 6D-1.

Evidências: `TestLogs/Rework25D/Phase6D1/20260824-audit-fixes/`, `TestLogs/Rework25D/Phase6D1/20260824-regression-final/`, `TestLogs/Rework25D/Phase6D1/20260824-visual-final/` e as quatro capturas finais em `TestLogs/Rework25D/Phase6D1/`.

### Auditoria incremental — Fase 6D-2 (2026-08-25)

A documentação canônica foi sincronizada com a implementação exclusiva da Távola Redonda V2, preservando 6C e 6D-1 como histórico validado e sem promover a Fase 6D inteira.

- os 15 cards runtime antigos da Távola deram lugar aos 10 IDs oficiais V2; o runtime total passou a `15/15/10/10 = 50` Guerreiros ativos na ordem Faraó/Vapor/Távola/Família;
- os dez ataques básicos, configurações de Mana e estratégias especiais foram registrados sem fallback silencioso para fixtures genéricas;
- Igualdade reutiliza exclusivamente o coordenador global da 6C, com atributos variados e troca de referência sem stacking;
- Sangramento, Veneno, Cegueira, Escudo, Provocação e lentidões reutilizam status genéricos; `AttackSpeedSlow` e `Invisibility` foram integrados ao mesmo componente autoritativo;
- Invisibilidade invalida alvos inimigos atuais, preserva unidade viva/no board e restaura a elegibilidade ao expirar;
- build passou; `RoundTableV2Test` passou com `218` checks, as oito suítes 6C com `245` e `PowerfulFamilyV2Test` com `222`;
- dados passaram para `15/15/10/10`, total `50` Guerreiros; a galeria ativa passou com política `4/4/3/3`, `54/54` identidades (50 Guerreiros + 4 bases), 14 capturas e zero achados;
- os milestones A–E passaram no mapa `/Game/Core/L_Board25D_Prototype`, comprovando roster, especiais, Igualdade/Mana, Invisibilidade e combate completo;
- a apresentação permanece `PrototypePrimitive3D`; toda arte final pertence à Fase 9 e deverá respeitar a linguagem artística global;
- todos os números individuais permanecem `PROTOTYPE_TUNING / NOT_FINAL_BALANCE`;
- Era do Vapor e Terras do Faraó — 20 Guerreiros/20 especiais — continuam pendentes;
- somente o teste manual do usuário permanece pendente para a aceitação da 6D-2.

Evidências organizadas em `TestLogs/Rework25D/Phase6D2/`.

### Auditoria incremental — Fase 6D-3 (2026-08-26)

A documentação canônica foi sincronizada, naquele fechamento, com a promoção exclusiva da Era do Vapor V2. As seções anteriores permanecem como fotografias históricas dos gates 6D-1 e 6D-2; esta seção foi depois superada pela auditoria 6D-4 abaixo.

- os 15 cards runtime antigos da Era do Vapor deram lugar aos 10 IDs oficiais V2; o runtime passou a `15/10/10/10 = 45` Guerreiros ativos na ordem Faraó/Vapor/Távola/Família;
- os dez ataques básicos, Mana e especiais individuais foram registrados sem fallback silencioso para fixtures genéricas;
- Pressão passou a usar contribuição declarativa dos Guerreiros V2; Vulnerável e Imunidade foram integrados ao componente autoritativo de status;
- Condutor Tesla limita saltos subsequentes a distância estritamente menor que `2` e não repete alvos; Guarda Blindado mantém Imunidade durante a investida e por `3 s` após o término;
- Mecânico de Campo cria exatamente dois Mini Robôs `NonRosterSummon`, fora de roster, loja, sinergias, doutrina, poder de facção e persistência; ambos atacam, ocupam posições transitórias distintas e são limpos no fim do combate;
- build passou, `SteamV2Test` passou com `207` checks e a regressão pós-correções encerrou `17/17 SUCCESS`, incluindo as oito suítes 6C, Família, Távola, dados das quatro facções, status e promoção visual;
- a galeria ativa passou com `49/49` identidades (45 Guerreiros + 4 bases), 13 capturas, política `4/3/3/3` e zero achados;
- seis marcos visuais atuais A–F comprovam roster, cadeia Tesla, investida/Imunidade, summons não-roster, especial real de Pressão e combate completo;
- a apresentação permanece `PrototypePrimitive3D`; arte final pertence à Fase 9 e deverá preservar a mesma linguagem artística global;
- todos os números individuais permanecem `PROTOTYPE_TUNING / NOT_FINAL_BALANCE`;
- somente Terras do Faraó — 10 Guerreiros/10 especiais — permanece pendente na 6D-4;
- o teste manual do usuário permanece pendente para a aceitação formal da 6D-3, sem impedir a execução técnica da 6D-4 autorizada pelo usuário.

Evidências organizadas em `TestLogs/Rework25D/Phase6D3/` e resumidas em `TestLogs/Rework25D/Phase6D3/VerificationSummary.md`.

### Auditoria incremental — Fase 6D-4 (2026-08-27, fotografia histórica)

Esta foi a autoridade incremental mais recente no fechamento técnico de 2026-08-27. Hoje, toda esta seção é uma fotografia histórica da Fase 6D-4; a auditoria pós-6D ao fim da nota define o estado vigente.

- os 15 cards runtime transitórios de Terras do Faraó deram lugar aos 10 IDs oficiais V2;
- o runtime passou a `10/10/10/10 = 40` Guerreiros ativos na ordem Faraó/Vapor/Távola/Família, sem Guerreiro legado ou identidade duplicada no pool V2;
- os dez ataques básicos, configurações de Mana e estratégias especiais de Faraó foram registrados sem fallback para fixtures genéricas;
- Bastet usa menor Vida absoluta, movimento de salto, continuidade somente após kill, guard de visitados e encerramento limpo sem alvo/último inimigo;
- Anúbis usa limiar percentual de `20%`; Embalsamador usa três DoTs independentes; Hórus e Sentinela mantêm modelos distintos de sustain; Eternidade integra os dez sem duplicar Alma;
- a sinergia ativa antiga que apontava para Medjay foi migrada para os IDs V2 reais `pharaoh_nakhtu_aa` + `pharaoh_ra_archer`;
- build passou; `PharaohV2Test` passou com `272` checks; a regressão integrada pós-auditoria encerrou `18/18 SUCCESS`;
- as quatro suítes individuais registram `222 + 218 + 207 + 272 = 919` checks e, somadas às oito suítes 6C (`245`), totalizam `1164` checks nomeados;
- a galeria ativa passou com `44/44` identidades (40 Guerreiros + 4 bases), 12 capturas, política `3/3/3/3` e zero achados;
- seis milestones atuais A–F comprovam roster Faraó, cadeia de Bastet, três DoTs, sustain distinto, Eternidade e combate com 40 básicos/40 especiais/4 poderes;
- a apresentação permanece `PrototypePrimitive3D`; arte final pertence à Fase 9, com linguagem artística global única e anatomia/equipamentos logicamente possíveis;
- todos os números individuais permanecem `PROTOTYPE_TUNING / NOT_FINAL_BALANCE`;
- naquele gate, a Fase 7 ainda não havia sido iniciada;
- naquele gate, a aprovação manual final ainda permanecia pendente; o checkpoint pós-6D abaixo substitui esse estado.

Evidências organizadas em `TestLogs/Rework25D/Phase6D4/`.

## Auditoria pós-Fase 6D — 2026-08-30

### Escopo analisado

O Vault continua sendo a raiz do repositório. Neste checkpoint foram reavaliados:

- os `72` Markdown autorais presentes no Vault;
- as `4` evidências Markdown presentes em `TestLogs` — `76` Markdown presentes no total;
- roadmap, página central, README, log, loop, gameplay, economia, Base, cartas, facções, UI e documentos históricos;
- todos os wikilinks e âncoras internas;
- as exclusões já existentes no worktree, sem restaurar documentação obsoleta;
- os caminhos proibidos de gameplay, verificados por hash antes/depois para comprovar que esta rodada permaneceu somente documental.

### Resultado atual

| Item | Resultado |
| --- | --- |
| Fases 0–6D | **CONCLUÍDAS** |
| Fase 7 | **PRÓXIMA — DESIGN CONSOLIDADO, NÃO IMPLEMENTADA** |
| Fase 8 | **FUTURA — NÃO INICIADA** |
| notas novas da Fase 7 | `9` — Overview + 7A–7H |
| novo documento removido neste checkpoint | `1` |
| links internos | **458/458 válidos; 0 quebrados; 0 ambíguos; 0 âncoras quebradas** |
| mudanças de gameplay/runtime | `0` — hash agregado dos 180 arquivos em `MeuProjeto/Source` + `MeuProjeto/Content/Data` permaneceu `551724EC48E4CD0FAD80C253D439C36644BD7AF10C917865B0F86D35ED204DC0` antes/depois |

### Checkpoint Git antes/depois

| Campo | Antes | Depois |
| --- | --- | --- |
| branch | `rework-2_5d` | `rework-2_5d` |
| HEAD | `8f49fbe108d3f6c9033fc596e5823e37c9afc625` | `8f49fbe108d3f6c9033fc596e5823e37c9afc625` |
| `git status --short` | `254` entradas; worktree já estava sujo por entregas anteriores | `258` entradas; alterações alheias preservadas |
| Markdown desta tarefa | — | `9` criados, `27` atualizados e `1` removido |

Nenhum commit, checkout destrutivo ou limpeza de alterações alheias foi executado.

### Documentos criados

- [[Phase7/Phase 7 - Overview|Phase 7 - Overview]];
- [[Phase7/Phase 7A - Estrutura da Partida|Phase 7A - Estrutura da Partida]];
- [[Phase7/Phase 7B - Economia Cartas Base|Phase 7B - Economia Cartas Base]];
- [[Phase7/Phase 7C - Pareamento Scouting Ghost|Phase 7C - Pareamento Scouting Ghost]];
- [[Phase7/Phase 7D - Base Dano Ranking|Phase 7D - Base Dano Ranking]];
- [[Phase7/Phase 7E - Eventos Macro|Phase 7E - Eventos Macro]];
- [[Phase7/Phase 7F - Bots|Phase 7F - Bots]];
- [[Phase7/Phase 7G - Menu Eliminacao Resultados|Phase 7G - Menu Eliminacao Resultados]];
- [[Phase7/Phase 7H - E2E|Phase 7H - E2E]].

### Documentos atualizados neste checkpoint

| Grupo | Documentos |
| --- | --- |
| autoridade e navegação | `README.md`, `Rework 2.5D.md`, `Roadmap Rework 2.5D.md`, `DocumentationAudit.md`, `Log_da_IA.md` |
| Gameplay V2 e Fase 6D | `Gameplay V2.md`, `Sistema de Mana.md`, `Poderes de Facção.md`, `Efeitos do Gameplay V2.md`, `Pendências de Balanceamento.md`, `Fase 6D - Matriz dos 40 Guerreiros V2.md` |
| facções | `decks.md`, `Facções V2.md`, `Poderosa Família V2.md`, `Távola Redonda V2.md`, `Era do Vapor V2.md`, `Terras do Faraó V2.md` |
| loop/economia/cartas | `loop da partida.md`, `mecânicas do jogo.md`, `tipos de cartas.md`, `unidades e posicionamento.md`, `Docs/Progressao_Base_Economia.md`, `Docs/Raridades_V2.md`, `Docs/Ataque_Defesa_Formacoes.md` |
| interface e fluxo | `Docs/Main_Menu_and_Match_Flow.md`, `Docs/UI_Style_Guide.md`, `Docs/Refatoracao_Gameplay.md` |

### Documento removido neste checkpoint

| Documento | Motivo | Informação preservada em |
| --- | --- | --- |
| `Docs/Conselho_de_Guerra.md` | o arquivo inteiro afirmava como atual o contrato superado de Conselhos `3/6/9/12`, três Diretivas, tiers I–III e catálogo de 28; manter duas especificações ativas criaria ambiguidade | [[Phase7/Phase 7E - Eventos Macro|Fase 7E]], `Docs/Checkpoints/2026-08-09_Marco3_Conselho_de_Guerra.md` e `Log_da_IA.md` |

As remoções anteriores da auditoria original foram mantidas. A matriz de 86 documentos no início desta nota lista individualmente cada documento já removido e seu motivo; nenhum deles foi restaurado.

### Documentos mantidos como histórico

| Documento ou grupo | Valor histórico preservado |
| --- | --- |
| `_Arquivo/2026-07-prototipos-antigos/deck de teste.md` | primeiro deck de teste |
| `_Arquivo/2026-07-prototipos-antigos/decks iniciais.md` | decks anteriores ao V2 |
| `_Arquivo/2026-07-prototipos-antigos/Log_da_IA.md` | cronologia dos protótipos de julho |
| `Docs/Checkpoints/2026-08-09_Marco1_Baseline.md` a `2026-08-09_Marco5_Poderosa_Familia.md` | evolução verificável dos marcos da Beta 2 |
| `Docs/Checkpoints/2026-08-09_Productization_*.md` | histórico de productização 2D e especializações removidas |
| `Docs/Checkpoints/2026-08-13_Auditoria_Reconstrucao_Visual.md` | baseline visual datado |
| `Docs/Checkpoints/2026-08-15_Auditoria_Gameplay_Doutrina_Conselho2.md` | snapshot anterior ao Gameplay V2 |
| `Docs/Checkpoints/Antes_Combat_Rework_V2.md` e `Antes_Productization.md` | baselines anteriores a mudanças estruturais |
| [[Architecture_Before_Rework]] e [[Beta2_Freeze]] | arquitetura/freeze explicitamente anteriores ao Rework |
| `Log_da_IA.md` | histórico cronológico; não é fonte de verdade |
| `TestLogs/**/*.md` | evidência gerada; não define design atual |

Todos permanecem marcados ou enquadrados como histórico/evidência. Menções a regras antigas dentro de uma seção explicitamente histórica não são contratos vigentes.

### Conflitos resolvidos

| Contrato antigo | Contrato canônico consolidado |
| --- | --- |
| `Enxame` como tópico independente | 7 tópicos e 14 Doutrinas; Enxame removido |
| Conselhos `3/6/9/12`, `4/8` ou escalonados | dois Conselhos, após as rodadas `4` e `20`, com a mesma força |
| três Diretivas/tiers/catálogos antigos | 10 opções únicas por Conselho, escolha obrigatória de uma, pool V1 de 20 recompensas |
| scouting apenas na Preparação | scouting somente leitura em Preparação e Combate |
| adversário conhecido desde o início | oculto até os últimos `5 s` da Preparação |
| raridade Épica/Lendária | somente Comum, Incomum e Rara; custos `3 / 5 / 7` |
| pool global limitado | pool ilimitado e sem estoque compartilhado |
| juros e cap de Gold | sem juros e sem cap; Fortuna pode ter retorno decrescente |
| Guerreiro NV5/especializações NV3/NV5 | Guerreiro até NV4, sem mudar identidade do ataque/especial; Base continua NV1–NV5 |
| merge na mão economicamente mais barato | dívida de implantação por cópias equivalentes, descontando valor já pago |
| defensor recebe `×1,5` | nenhuma assimetria automática ataque/defesa |
| roster atual de 15 por facção | `10/10/10/10 = 40` Guerreiros V2 |
| Gameplay 2D/Parte Visual 3 como direção próxima | Rework 2.5D atual; Fase 7 próxima; arte/personagens 3D finais somente na Fase 9 |

### Decisões ainda abertas, sem regra inventada

Não restou conflito documental ativo conhecido. Permanecem decisões explicitamente abertas, centralizadas em [[Pendências de Balanceamento]]:

- valores e fórmulas das Doutrinas, recompensas do Conselho e bônus da Fratura;
- timer do Conselho, tempo de Preparação e ajuste futuro das rodadas `4 / 11 / 20` por playtest;
- valores finais de renda, Base/dano e demais tuning;
- nome final do Ghost, janela de oponentes recentes e desempate de eliminações simultâneas;
- pesos das heurísticas de bot, defaults/persistência de configurações e cobertura real da telemetria;
- verificação de runtime para `Igualdade × Fratura` e os futuros limites invisíveis da arena.

Essas pendências não autorizam reintroduzir contratos removidos e não impedem a Fase 7 de estar pronta para implementação.

## Auditoria incremental — Fase 7A + 7B (2026-08-30)

### Estado canônico

| Item | Estado atual |
| --- | --- |
| Fases 0–6D | **CONCLUÍDAS** |
| Fase 7A | **IMPLEMENTADA TECNICAMENTE — AGUARDANDO TESTE MANUAL** |
| Fase 7B | **IMPLEMENTADA TECNICAMENTE — AGUARDANDO TESTE MANUAL** |
| Fases 7C–7H | **PENDENTES / NÃO DECLARADAS IMPLEMENTADAS** |
| Fase 7 inteira | **EM ANDAMENTO — NÃO CONCLUÍDA** |

### Contratos efetivamente promovidos ao runtime

- fluxo canônico com oito participantes, Doutrina antes da Preparação 1,
  estados explícitos e incremento único de rodada;
- agenda central `4 / 10 / 11 / 20`, sem duplicação e sem conteúdo da Fratura
  pertencente à 7C/7E;
- ordem de resolução Resultado → Base/eliminação/ranking → evento → próxima
  Preparação, preservando que a fórmula profunda de 7D ainda é futura;
- economia sem juros/cap/win streak, renda `3/2/3`, proteção a partir da terceira
  derrota e reset ao vencer;
- Gold oficial sincronizado com Fortuna;
- apenas Comum/Incomum/Rara, custos `3/5/7`, pool infinito, fusão NV1–NV4 e
  crédito persistente do valor de implantação já pago;
- Base NV1–NV5 preservada com custos, Soldados normais, força e raridades
  aprovados.

### Evidências

- build C++ `MeuProjetoEditor Win64 Development`: `Result: Succeeded`;
- suíte 7A/7B: `74` checks;
- fluxo integral: oito jogadores, `33` rodadas resolvidas, término e reinício;
- Conselho: R4/R20, persistência local + sete bots e ausência de Mercado;
- regressões de combate, Gameplay V2 e quatro facções preservadas;
- seis capturas atuais inspecionadas e indexadas em
  `TestLogs/Rework25D/Phase7/screenshots/README.md`.

Esta atualização substitui somente a afirmação antiga de que nenhuma parte da
Fase 7 estava implementada. Ela não promove, antecipa ou redefine 7C–7H.

## Auditoria incremental — Fase 7C + 7D (2026-09-05)

O Prompt 2/4 promoveu tecnicamente somente 7C + 7D, preservando 7A/7B e os rosters das quatro facções. 7E–7H permanecem pendentes e a Fase 7 inteira não está concluída. O teste manual do usuário continua pendente.

Notas de 7C/7D atualizadas com implementação, evidências, isolamento por confronto e limites das fixtures. Overview, página central, roadmap, avisos atuais de 7A/7B/Faraó e Pendências de Balanceamento foram sincronizados. Seções históricas datadas foram preservadas; nenhum documento removido foi restaurado.

Resultados: build final aprovada; 1.151 verificações específicas; regressões de 6C, quatro facções da 6D, 7A/7B, combate e interação; quatro fluxos renderizados; capturas atuais A–F, resultado Ghost e campeão. Falhas intermediárias e recapturas estão explicitadas em `TestLogs/Rework25D/Phase7/Prompt2/EXECUCAO.md`.

Permanecem abertas: política final do histórico, nome do Ghost, desempate simultâneo de design e tuning/playtest. A classificação provisória por lote/índice foi registrada como tal, sem inventar regra definitiva. Revisão independente somente leitura complementou a execução local dos testes, sem se atribuir ao revisor testes que ele não executou.

## Auditoria incremental — Fase 7E + 7F (2026-09-06)

O Prompt 3/4 promoveu tecnicamente somente 7E + 7F, preservando 7A–7D e as quatro facções. Doutrinas, Conselhos, Fratura e bots foram integrados às fontes autoritativas; 7G/7H continuam pendentes e a Fase 7 inteira não está concluída.

As notas de 7E/7F, Overview, página central, roadmap e Pendências de Balanceamento foram sincronizadas com o runtime. Valores provisórios continuam identificados como tuning data-driven, sem serem promovidos a balanceamento final. Nenhum documento histórico removido foi restaurado.

Resultados finais após a auditoria corretiva: 115 verificações dirigidas de estratégia dos bots, paridade dos sete bots, 131 verificações estruturais 7E/7F, 66 dos consumidores do Conselho, 25 da Fratura, fluxo natural dos Conselhos 4/20 e regressão consolidada 6C–7F em 21 execuções atuais dentro de `RegressionDoctrineFix/` e dos dois testes de bots. Builds canônicas e screenshots A–H passaram por inspeção. A evidência H confirma `Escudo Humano` com Shield derivado; `Atirador de Elite`, `Dividir e Conquistar` e `Linhas Rompidas` possuem casos positivos e negativos atuais. Evidências e limitações estão em `TestLogs/Rework25D/Phase7/Prompt3/EXECUCAO.md`.

Permanecem abertas: teste manual de Smuri Nex, tuning/playtest, desempate simultâneo definitivo, nome final do Ghost e as entregas 7G/7H. A Fase 8 não foi iniciada.
