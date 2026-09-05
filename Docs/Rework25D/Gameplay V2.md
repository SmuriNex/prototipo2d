---
tags:
  - dimensional-collision
  - rework25d
  - gameplay-v2
---

# Gameplay V2

> [!important] DESIGN CANÔNICO + INFRAESTRUTURA IMPLEMENTADA NA FASE 6C
> Mana, especiais genéricos, os quatro poderes, camadas de modificador, integração de rodada e UI/debug estão implementados. Build, 8 suítes da Fase 6C, 17 regressões, 4 fluxos E2E e validação visual no runtime do mapa 2.5D passaram. O checkpoint pós-6D encerra formalmente a Fase 6C e a Fase 6D; valores de tuning continuam provisórios.

> [!success] FASE 6D-1 — IMPLEMENTADA
> A Poderosa Família V2 é o primeiro roster individual conectado sobre a infraestrutura 6C. Seus 10 Guerreiros e 10 especiais passaram por build, suíte funcional, runtime e quatro milestones visuais. O gate histórico da subfase foi aceito no fechamento agregado da Fase 6D.

> [!success] FASE 6D-2 — IMPLEMENTADA
> A Távola Redonda V2 é o segundo roster individual conectado. Seus 10 Guerreiros e 10 especiais passaram por build, `218` checks, regressões 6C/Família e cinco milestones visuais. O gate histórico da subfase foi aceito no fechamento agregado da Fase 6D.

> [!success] FASE 6D-3 — IMPLEMENTADA
> A Era do Vapor V2 é o terceiro roster conectado. Seus 10 Guerreiros, Pressão declarativa, 10 especiais e `NonRosterSummon` passaram por build, `207` checks, regressões integradas e seis milestones visuais atuais.

> [!success] FASE 6D-4 — IMPLEMENTADA
> Terras do Faraó V2 fecha o roster técnico da Fase 6D. Seus 10 Guerreiros e 10 especiais passaram por build, `272` checks, regressão integrada `18/18`, galeria `44/44` e seis milestones visuais. O runtime possui `10/10/10/10 = 40` Guerreiros V2, e o checkpoint pós-6D marca a fase como concluída.

[[Rework 2.5D|← Página central]] · [[Sistema de Mana]] · [[Poderes de Facção]] · [[Facções V2]] · [[Efeitos do Gameplay V2]]

## Escopo entregue no fonte — Fase 6C

```text
Board / Combat / Gold
          ↓ eventos tipados e ciclo da rodada
Gameplay V2 autoritativo
  ├─ Mana + especial genérico por Guerreiro ModularV2
  ├─ estado e dispatcher dos quatro poderes por jogador
  └─ camadas nomeadas de modificadores
          ↓ snapshots/delegates de leitura
UI/debug e testes
```

A separação arquitetural do Rework 2.5D continua válida:

```text
Board / Gameplay → Eventos → Representação → backend visual
```

Nenhuma regra de Mana, especial ou poder depende de `StaticMesh`, primitive, sprite, material, coordenada visual hardcoded ou HUD específico. `Legacy2D`, `PrototypePrimitive3D` e o futuro `FinalCharacter3D` continuam backends de apresentação.

### Sistemas criados

| Sistema | Responsabilidade atual |
| --- | --- |
| `NSGameplayV2Types` | tipos canônicos de dano, especial, atributos, contexto e modificadores |
| `UNSManaComponent` | Mana autoritativa/replicada, regeneração, auto-cast e especiais genéricos |
| `INSGameplayV2SpecialAbilityStrategy` | contrato extensível de seleção/execução/resultado para especiais configurados, sem enum de 40 casos |
| `NSGameplayV2TargetSelector` | políticas determinísticas compartilhadas de alvo para os rosters V2 |
| `NSPowerfulFamilySpecialStrategies` | dez estratégias individuais da Poderosa Família implementadas na 6D-1 |
| `NSRoundTableSpecialStrategies` | dez estratégias individuais da Távola Redonda implementadas na 6D-2 |
| `NSSteamSpecialStrategies` | dez estratégias individuais da Era do Vapor implementadas na 6D-3 |
| `NSPharaohSpecialStrategies` | dez estratégias individuais de Terras do Faraó implementadas na 6D-4 |
| `NSGameplayV2Tuning` + dados dos cards V2 | fontes centrais de `PROTOTYPE_TUNING / NOT_FINAL_BALANCE` comum e individual |
| `UNSGameplayV2CoordinatorComponent` | ownership, ciclo de rodada, dispatcher e estado dos quatro poderes |
| `FNSGameplayV2TestSuite` | oito fixtures isoladas e determinísticas da Fase 6C |

### Sistemas reutilizados e integrações

| Sistema existente | Integração |
| --- | --- |
| `ANSBoardUnit` | possui Mana, ownership explícito e camadas nomeadas; classifica hits e resolve atributos efetivos |
| `UNSCombatCoordinatorComponent` | fornece eventos de dano, cura, status, movimento, morte e board; dispara reavaliação de especial sem polling dedicado |
| `ANSBoardGameMode` | registra jogadores/unidades e encaminha Preparação, combate, resolução e reset |
| `FNSPersistentBoardState` | snapshot de Mana e IDs escolhidos para Pressão/Igualdade |
| `ANSBoardPlayerState` | evento de alteração de Ouro usado por Fortuna |
| `ANSBoardGameMode` | consulta e transferência atômica do Gold real local/bot; nunca permite saldo negativo e notifica Fortuna nos dois lados |
| `UNSStatusEffectComponent` | status autoritativos reutilizados pelos rosters: Fortificado, Escudo, Acelerado, Ágil, Regeneração, Lentidão, Atordoamento, Provocação, `Marked`, Queimadura, Sangramento, Veneno, Cegueira, Lentidão de Ataque, Invisibilidade, Vulnerável e Imunidade |
| `UNSEntityInspectionPanel` | barra/texto de Mana e identificação explícita do especial de protótipo |
| `UNSSynergyPanelWidget` | snapshot temporário dos quatro poderes e orientação do atalho `F` |

## Contrato global de cada Guerreiro

```text
ATAQUE BÁSICO
      +
MANA (0 → 100)
      +
HABILIDADE ESPECIAL (custo 100)
```

Todo Guerreiro V2 possui esses três elementos. Documentos antigos que descrevem “exatamente uma ação”, Suportes sem ataque básico ou ausência de Mana pertencem ao contrato anterior e não definem o Gameplay V2.

## Ataque básico

- é a ação recorrente própria de cada Guerreiro;
- sua fantasia está fechada nos quatro rosters V2;
- números de dano, ritmo, alcance e escalas não aprovados permanecem em [[Pendências de Balanceamento]];
- o ataque pode gerar Mana conforme o atributo individual do Guerreiro.

## Mana e especial

- Mana mínima: `0`;
- limiar e custo universal do especial: `100`;
- Mana vem de golpes aplicados, golpes recebidos e geração/regeneração individual;
- ao alcançar 100, a unidade usa o especial automaticamente assim que existir alvo ou condição válida;
- sem alvo/condição válida, a Mana permanece em 100;
- após executar o especial, a Mana volta a 0.

A regra completa está em [[Sistema de Mana]].

### Infraestrutura de especial da Fase 6C

`FNSPrototypeSpecialDefinition` separa identidade, tipo, alvo, valor base, alcance, crítico, parâmetros, status e categoria declarativa de escala. `UNSManaComponent` executa o ciclo universal e delega a regra individual a `INSGameplayV2SpecialAbilityStrategy`; `FNSGameplayV2SpecialPowerContext` permite que um poder injete recurso/scalar sem conhecer mesh, HUD ou o efeito final. Os registries de 6D-1, 6D-2, 6D-3 e 6D-4 conectam dez estratégias por facção sem transformar o enum genérico em uma lista hardcoded de 40 casos.

O fluxo implementado é:

```text
Mana chega a 100
      ↓
validar estado + selecionar alvo determinístico
      ↓
construir contexto do poder de facção
      ↓
aplicar efeito genérico
      ↓ efeito aplicado > 0?
SIM: confirmar cast → gastar 100 → notificar poder
NÃO: preservar 100 e aguardar evento relevante
```

Na infraestrutura histórica da Fase 6C permanecem duas habilidades genéricas de desenvolvimento:

| ID | Uso | PROTOTYPE_TUNING / NOT_FINAL_BALANCE |
| --- | --- | --- |
| `debug_damage_special` | dano em inimigo válido | valor base `80`, alcance lógico `10` |
| `debug_heal_special` | cura no aliado ferido válido | valor base `100`, alcance lógico `10` |

Ambas são configuradas sem crítico e continuam apenas como fixtures históricas da 6C para provar `100 Mana → CanCast → contexto → efeito → Mana 0`. Um Guerreiro do roster oficial da Poderosa Família não recebe fallback silencioso para esses especiais de debug: sua definição individual precisa resolver uma estratégia registrada.

### Poderosa Família — especiais individuais da Fase 6D-1

Cada Guerreiro possui ataque básico próprio, Mana canônica `0–100`, custo universal `100` e um único cast automático quando seu alvo/condição é válido. Multi-hit pertence a um só cast e não consome Mana várias vezes.

| Guerreiro | `CardId` estável | `SpecialId` estável | Regra implementada |
| --- | --- | --- | --- |
| Capo dei Capi | `powerful_family_caporegime` | `family_presas_do_chefe` | remove o Escudo atual e causa dano ignorando somente uma fração configurada da Defesa |
| Don Rato | `powerful_family_don` | `family_ordem_do_chefe` | fortalece o aliado elegível mais próximo e aplica modificador nomeado temporário à geração de Mana |
| Esattore | `powerful_family_loan_shark` | `family_extorsao` | causa dano, aplica `Marked` e tenta transferir `1` Gold real do dono do alvo ao dono do Esattore |
| Contabile | `powerful_family_accountant` | `family_lavagem_estrategica` | aplica bônus temporário nomeado usado apenas no `EffectiveGoldForFortune` |
| Guarda Roedor | `powerful_family_bodyguard` | `family_protecao_particular` | aplica Escudo em si e Provocação/Taunt nos inimigos elegíveis na área |
| Executor da Família | `powerful_family_executor` | `family_marcado_para_morrer` | seleciona menor Vida, salta por movimento forçado válido e recebe bônus contra `Marked` |
| Ratteo | `powerful_family_gunslinger` | `family_tiro_ao_alvo` | executa três hits críticos independentes dentro de um único especial |
| Provenzano | `powerful_family_dock_gunner` | `family_eliminacao_total` | rajada em um alvo, com multiplicador configurado contra `Marked` |
| Rato do Beco | `powerful_family_alley_brawler` | `family_brutamonte_da_rua` | investe, atinge, empurra e aplica `Marked` aos inimigos elegíveis no impacto |
| Consigliere | `powerful_family_consigliere` | `family_jurado_de_morte` | aplica `Marked`; usa provisoriamente `HighestHealthEnemy`, isto é, o inimigo elegível de maior Vida |

O seletor do Consigliere é deliberadamente provisório, determinístico e marcado como `PROTOTYPE_TUNING / NOT_FINAL_BALANCE`. “A melhor escolha possível” ainda não possui regra de design final; até essa decisão, não deve ser inferida por HUD, distância visual ou aleatoriedade.

### Távola Redonda — especiais individuais da Fase 6D-2

Os dez `SpecialId` da Távola são registrados em `NSRoundTableSpecialStrategies`. Arthur, Lancelot, Tristão e Pellinore usam casts multi-hit sem consumo duplicado de Mana; Pellinore usa o RNG determinístico do projeto. Merlin acelera as fontes normais de Mana em vez de conceder Mana instantânea. Kay aplica Taunt sem dano, Gareth aplica Velocidade de Ataque/Crítico sem Cegueira e Mernw usa Invisibilidade com invalidação/reaquisição de alvo sem sair do board.

Detalhes por Guerreiro e evidências ficam em [[Távola Redonda V2]]. Igualdade permanece no coordenador global da 6C: os especiais individuais não implementam hooks paralelos do poder.

## Papéis

Papéis aprovados usados nos rosters:

- Tank;
- Duelista;
- Assassino;
- Suporte;
- Atirador.

Algumas unidades são híbridas de propósito. Papel comunica função, não obriga todas as composições de uma facção a seguirem a mesma fórmula.

## Facções

| Facção | Tendência | Poder canônico |
| --- | --- | --- |
| Era do Vapor | Tank / Resistência | Pressão |
| Terras do Faraó | Regeneração / Sobrevivência | Eternidade |
| Távola Redonda | Mana / Adaptação | Igualdade |
| Poderosa Família | Dano / Economia | Fortuna |

As especialidades são tendências. Por exemplo, Era do Vapor pode formar uma composição rápida e agressiva apesar de sua resistência natural.

Cada facção possui 10 Guerreiros no roster V2, totalizando 40. Consulte [[Facções V2]].

## Efeitos

O catálogo conceitual aprovado está centralizado em [[Efeitos do Gameplay V2]]. A Fase 6C acrescentou camadas genéricas, nomeadas e removíveis de modificadores para os poderes. A 6D-1 reutiliza Escudo, Provocação/Taunt e `Marked`; a 6D-2 reutiliza Sangramento, Veneno, Cegueira, lentidões e Invisibilidade; a 6D-3 acrescenta Vulnerável, Imunidade e a categoria genérica `NonRosterSummon` sem criar exceções de roster por habilidade. Base, progressão e carteira real continuam separadas desses efeitos temporários.

### `Marked`, Fortuna e Gold na 6D-1

- Esattore, Rato do Beco e Consigliere aplicam `Marked` por caminhos diferentes;
- Executor da Família e Provenzano consomem apenas a condição para calcular dano adicional; a marca não é removida implicitamente pelo hit;
- a Extorsão do Esattore usa `TryTransferGameplayGold`, transfere no máximo o Gold real disponível e nunca deixa a origem negativa;
- a alteração das duas carteiras reais emite as notificações oficiais e recalcula Fortuna dos dois jogadores registrados;
- Contabile não cria Gold comprável: `EffectiveGoldForFortune = RealGold + TemporaryFortuneGoldBonus`;
- bônus de Contabile é nomeado por jogador/origem, substituível, temporário e removido deterministicamente na expiração e no cleanup de rodada.

## Preparação, combate e reset

- Pressão e Igualdade aceitam uma unidade selecionada durante a Preparação pelo atalho temporário `F`;
- as escolhas válidas são congeladas como receptor/referência ativos no início do combate;
- o stream de combate alimenta Mana, Pressão, Eternidade e reavaliação de especiais;
- mudanças de Ouro alimentam Fortuna por delegate;
- fim de combate remove recursos, bônus temporários de Fortuna e camadas temporárias; a volta à Preparação zera Mana;
- as escolhas de Pressão/Igualdade podem permanecer para a rodada seguinte enquanto o `InstanceId` continuar elegível, mas podem ser alteradas em cada Preparação;
- registro, ordenação por GUID e passos explícitos evitam RNG não controlado nesta infraestrutura.

## Eventos e observabilidade atuais

- Mana: `OnManaChanged`, `OnManaFull`, `OnSpecialConfirmed`;
- facção: `PressureChanged`, `PressureReceiverChanged`, `EternitySoulGenerated`, `EternityRecipientChanged`, `EqualityReferenceChanged`, `EqualityModifierApplied`, `FortuneChanged` e `StateReset`;
- especial: `Requested`, `Started`, `Rejected` e `Finished`, com `SpecialId`, caster, alvo, valor aplicado e motivo/contexto;
- leitura: snapshot por jogador com rodada, fase, `Gold` compatível, `RealGold`, `TemporaryFortuneGoldBonus`, `EffectiveGoldForFortune`, Pressão, seleções ativas, Almas, atributo compartilhado, scalar de Fortuna e revisão;
- UI: Mana na inspeção e poder da facção no painel lateral.

O ciclo de especial agora é observável como taxonomia tipada no runtime. Persistência analítica externa continua fora deste contrato; rejeição preserva a Mana em `100` e registra o motivo sem confirmar o cast.

## PROTOTYPE_TUNING / NOT_FINAL_BALANCE

Todos os valores provisórios ficam centralizados em `NSGameplayV2Tuning` ou nas definições de dados dos cards V2 e estão inventariados em [[Sistema de Mana]], [[Poderes de Facção]] e [[Pendências de Balanceamento]]. Eles tornam o sistema exercitável e **NÃO SÃO BALANCEAMENTO FINAL**.

Isso inclui geração/regeneração de Mana, valores/alcances dos especiais genéricos, fórmula/cap/consumo de Pressão, política/cap/camada de Eternidade, atributos/referências/fração de Igualdade, curva/atributo de Fortuna e parâmetros numéricos das estratégias da Poderosa Família/Távola que não estejam explicitamente fechados. Permanecem canônicos Mana mínima `0`, máxima operacional `100`, custo universal `100` e os contratos funcionais explicitados nos rosters.

## Sistemas legados ou removidos

- roster de 15 Guerreiros por facção: **LEGADO BETA 2**;
- contrato de uma única ação por Guerreiro: **LEGADO**;
- especializações ramificadas de NV3/NV5: **REMOVIDAS / NÃO FAZEM PARTE DO GAMEPLAY V2**;
- direção final baseada em sprites/Paper2D: **LEGADO BETA 2**;
- poderes de facção anteriores a Pressão, Eternidade, Igualdade e Fortuna: **LEGADO**.

O histórico permanece nos documentos antigos com avisos explícitos.

## Limite desta especificação

Não estão definidos aqui valores arbitrários de dano, cooldown, Mana individual, duração, porcentagem, cura, Escudo, crítico, Roubo de Vida ou escala dos poderes. Tudo o que ainda depende de números está centralizado em [[Pendências de Balanceamento]].

## Fase 6D — concluída

A **Fase 6D-1** substituiu o roster runtime da Poderosa Família por seus 10 IDs oficiais, configurou ataques básicos, Mana e dez estratégias especiais sobre a infraestrutura 6C. A representação continua no backend `PrototypePrimitive3D`; isto valida gameplay e identidade funcional sem antecipar personagens 3D finais.

As **Fases 6D-2** e **6D-3** promoveram Távola Redonda e Era do Vapor; a **Fase 6D-4** promoveu Terras do Faraó, integrou os dez especiais finais e eliminou os cinco Guerreiros legados restantes do pool V2. O runtime autoritativo contém `10/10/10/10 = 40` Guerreiros ativos, considerando Faraó/Vapor/Távola/Família.

O estado desta entrega é **FASE 6D — CONCLUÍDA**. A [[Phase7/Phase 7 - Overview|Fase 7]] está consolidada documentalmente e é a próxima fase de implementação; nenhuma regra descrita nela deve ser apresentada como runtime já entregue.

## Validação específica da Fase 6D-4

| Gate | Resultado |
| --- | --- |
| build `MeuProjetoEditor Win64 Development` | **SUCCESS** — build não-unity e recompilações incrementais |
| suíte `PharaohV2Test` | **SUCCESS — 272 checks** |
| roster global | **SUCCESS** — 40 ativos, exatamente 10 por facção, sem identidade duplicada ou legado no pool V2 |
| regressão integrada | **18/18 SUCCESS** — infraestrutura, quatro facções, dados, status e promoção visual |
| quatro poderes com Guerreiros V2 reais | **SUCCESS** — Fortuna, Igualdade, Pressão e Eternidade |
| rodadas consecutivas e cleanup | **SUCCESS** — sem vazamento dos estados cobertos |
| galeria runtime ativa | **SUCCESS** — 44/44 identidades, 12 capturas, política `3/3/3/3`, zero achados |
| mapa runtime | **SUCCESS** — `/Game/Core/L_Board25D_Prototype` |
| milestones visuais A–F | **SUCCESS — 6 capturas finais atuais** |

A suíte cobre os dez especiais de Faraó, inclusive Bastet sem alvo/último alvo/sobrevivente e guard de visitados; limiar percentual de Anúbis; três DoTs independentes do Embalsamador; sustain distinto de Hórus/Sentinela; Eternidade sem duplicação; Mana, poderes reais e segunda rodada limpa. Evidências: `TestLogs/Rework25D/Phase6D4/`.

## Validação específica da Fase 6D-2

| Gate | Resultado |
| --- | --- |
| build `MeuProjetoEditor Win64 Development` | **SUCCESS** |
| suíte `RoundTableV2Test` | **SUCCESS — 218 checks** |
| regressão 6C | **8/8 SUCCESS — 245 checks** |
| regressão 6D-1 | **SUCCESS — 222 checks** |
| catálogo/roster/status | **SUCCESS** — 50 ativos e 15 status genéricos |
| galeria runtime ativa | **SUCCESS** — 54/54 identidades, política `4/4/3/3`, zero achados |
| mapa runtime | **SUCCESS** — `/Game/Core/L_Board25D_Prototype` |
| milestones visuais A–E | **SUCCESS — 5 capturas finais atuais** |

A suíte cobre roster `10`, dois de cada papel, atributos distintos, cada especial, RNG determinístico, auto-special dos dez, Igualdade sem stacking e regressões explícitas de Kay/Gareth/Merlin/Mernw. Evidências: `TestLogs/Rework25D/Phase6D2/`.

## Validação específica da Fase 6D-1

| Gate | Resultado |
| --- | --- |
| build `MeuProjetoEditor Win64 Development` | **SUCCESS** — `TestLogs/Rework25D/Phase6D1/20260824-audit-fixes/Build.log` |
| suíte `PowerfulFamilyV2Test` | **SUCCESS — 222 checks** |
| matriz de regressão do escopo | **20/20 SUCCESS** — 8 suítes 6C, suíte da Família e 11 regressões de gameplay |
| mapa runtime | **SUCCESS** — `/Game/Core/L_Board25D_Prototype` |
| roster e perfis `PrototypePrimitive3D` | **SUCCESS** — Milestone A |
| produtores/consumidores de `Marked` | **SUCCESS** — Milestone B |
| Esattore, Contabile e Fortuna | **SUCCESS** — Milestone C |
| combate completo, Mana e especiais | **SUCCESS** — Milestone D |

A suíte atual cobre os dez `SpecialId` registrados e rejeição de ID desconhecido, auto-special confirmado dos dez, Defesa parcialmente ignorada pelo Capo, aceleração de Mana do Don, transferência oficial de Gold e evento `FortuneChanged`, Gold temporário não gastável, Shield/Taunt, menor Vida absoluta do Executor, três hits de Ratteo, consumidores/produtores de `Marked`, expiração do status, cleanup e segunda rodada limpa.

Logs funcionais: `TestLogs/Rework25D/Phase6D1/20260824-audit-fixes/`. Matriz de regressão: `TestLogs/Rework25D/Phase6D1/20260824-regression-final/`. Logs dos milestones: `TestLogs/Rework25D/Phase6D1/20260824-visual-final/`. Capturas finais: `A_Roster10.png`, `B_MarkedChain.png`, `C_EconomyFortune.png` e `D_FullCombatManaSpecials.png` em `TestLogs/Rework25D/Phase6D1/`.

Essas evidências aprovam a implementação funcional 6D-1, não arte final nem balanceamento final. Os números continuam `PROTOTYPE_TUNING / NOT_FINAL_BALANCE`; o backend é `PrototypePrimitive3D`. O aceite agregado foi registrado no checkpoint pós-6D.

## Validação histórica da infraestrutura — Fase 6C

> [!warning] ESCOPO DAS EVIDÊNCIAS ABAIXO
> Os resultados desta seção pertencem exclusivamente à infraestrutura da **Fase 6C**. Eles permanecem como histórico válido. As subfases 6D-1/2/3/4 possuem evidências próprias e não dependem de reinterpretar os resultados históricos da 6C.

### Build

O alvo `MeuProjetoEditor Win64 Development` compilou com **sucesso** usando os flags obrigatórios e a contenção adicional de PCH compartilhado:

```text
-WaitMutex -NoUBA -MaxParallelActions=1 -NoSharedPCH
```

`BUILD OK` é somente um dos gates e não altera o status de balanceamento.

### Oito suítes da Fase 6C

Todas foram executadas no runtime do jogo e encerraram com marcador `SUCCESS`:

| Suíte | Checks |
| --- | ---: |
| `Phase6CManaTest` | `32` |
| `Phase6CSpecialAbilityTest` | `18` |
| `Phase6CPressureTest` | `28` |
| `Phase6CEternityTest` | `29` |
| `Phase6CEqualityTest` | `34` |
| `Phase6CFortuneTest` | `18` |
| `Phase6CRoundResetTest` | `39` |
| `Phase6CIntegrationTest` | `47` |
| **Total** | **245** |

Resultado: **8/8 suítes, 245/245 checks, 0 falhas**. Evidência final: `TestLogs/Rework25D/Phase6C/20260823-2240-final-verification/`.

### Regressões

Resultado: **17/17 SUCCESS**.

- `20260823-2244-regression-final/`: `CombatActionTargetingTest`, `FourFactionDataTest`, `Phase2FullscreenArchitectureTest`, `Phase3PrimitivePresentationTest`, `Phase4BoardSpatialInteractionTest`, `Phase4LifecycleTest`, `Phase5CombatCoreTest` e `Phase5ProjectilePresentationTest`;
- `20260823-2246-gameplay-regression-final/`: `AttackBoardTransitionTest`, `AttackFormationTest`, `BoardScoutingTest`, `CardDragTest`, `MatchLoopTest`, `MergeTransactionTest`, `SellCardTest`, `UnitCombatTest` e `UnitRepositionTest`.

Os diretórios completos ficam em `TestLogs/Rework25D/Phase6C/`.

### Quatro facções E2E

`FactionE2E` passou para Era do Vapor, Terras do Faraó, Távola Redonda e Poderosa Família: **4/4 SUCCESS**. Cada execução cobriu seleção, Doutrina, Preparação, mão, deploy, merge, reposicionamento, inspeção, tick de combate, dano e resolução.

Evidência final: `TestLogs/Rework25D/Phase6C/20260823-2242-e2e-final/`. As quatro execuções geraram screenshots em `MeuProjeto/Saved/TestLogs/FactionE2E/`.

### Runtime

As 29 execuções automatizadas — 8 suítes novas, 17 regressões e 4 E2E — e os cenários visuais finais carregaram o mapa correto:

```text
/Game/Core/L_Board25D_Prototype
```

Os logs registram `LoadMap` concluído e os respectivos marcadores de sucesso, sem marcador de falha nos lotes finais.

### Validação visual runtime

A matriz visual específica foi concluída no runtime real do mapa 2.5D. Os cenários combinam os estados exigidos de Mana e dos quatro poderes:

| Cenário | Evidência registrada | Captura atual |
| --- | --- | --- |
| Mana + Pressão | hit válido `9,2`; Mana `50`; Pressão `9,2`; receptor definido | `Steam_ManaGainPressure_639231311889860000.png` |
| Mana cheia sem alvo | Mana `100`; sem alvo; cast rejeitado; Mana retida | `Steam_ManaFullNoTarget_639231312361580000.png` |
| auto-special | aplicado `73,0`; Mana `100 → 0`; alvo `65 → 0` Vida | `Steam_AutoSpecial_639231312524460000.png` |
| Eternidade | morte confirmada; `1` Alma; receptor ativo; camada aplicada | `Pharaoh_EternitySoul_639231312687330000.png` |
| Igualdade | referência definida; modificador compartilhado `14,8`; camada aplicada | `RoundTable_EqualityReference_639231312852990000.png` |
| Fortuna com Ouro `10` | scalar `×1,05`; Ataque `110,7` | `PowerfulFamily_FortuneGold10_639231322658170000.png` |
| Fortuna após gasto real | deploy/merge consumiu Ouro; Ouro `4`; scalar `×1,02`; Ataque `107,5` | `PowerfulFamily_FortuneGold4_639231322980410000.png` |

Logs: `TestLogs/Rework25D/Phase6C/20260823-visual-final/`. Imagens: `MeuProjeto/Saved/TestLogs/Phase6CVisual/`. Todos os cenários finais registraram `PHASE6C_VISUAL_AUDIT_SUCCESS` no `/Game/Core/L_Board25D_Prototype`.

Estado documental **histórico naquele gate**: as validações técnica e visual da 6C estavam concluídas e aguardavam aprovação manual. Nenhum resultado converte `PROTOTYPE_TUNING / NOT_FINAL_BALANCE` em balanceamento final. Posteriormente, as quatro facções avançaram nas 6D-1/2/3/4, fecharam o roster técnico de 40 e o checkpoint pós-6D encerrou formalmente a Fase 6D.
