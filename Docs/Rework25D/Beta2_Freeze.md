# Dimensional Collision — Freeze da Beta 2

## Identificação do checkpoint

- Data/hora da validação: 20 de agosto de 2026, 22:51 (America/Sao_Paulo).
- Responsável pelo produto: NexPoint.
- Fase: 0 — freeze e preparação da migração; nenhuma implementação 2.5D foi iniciada.
- Projeto: `D:\NexStudio\projetos\prototipo2d\MeuProjeto\MeuProjeto.uproject`.
- Mapa validado: `/Game/Core/L_Board2D`.
- Branch de trabalho durante a auditoria: `main`.
- SHA base auditado antes de qualquer alteração: `d2434a7b74828d0e8217f62cc6c2abc9cb453e26`.
- `origin/main` verificado por `git ls-remote`: `d2434a7b74828d0e8217f62cc6c2abc9cb453e26`.
- Estado inicial: limpo, sem staged, modified ou untracked; `main` estava 0 ahead/0 behind de `origin/main`.
- Tag do freeze: `beta2-2d-final`.
- Branch preparada: `rework-2_5d`.

O SHA final do checkpoint é o objeto apontado pela tag local. Ele deve ser consultado com:

```powershell
git rev-parse 'beta2-2d-final^{}'
```

O SHA não é gravado literalmente dentro deste mesmo commit porque o conteúdo do documento participa do cálculo do próprio SHA. O relatório final da Fase 0 registra o valor resolvido depois da criação da tag.

## Decisão de freeze

A Beta 2 passa a ser tratada como:

> BETA 2 FUNCIONAL / REFERÊNCIA HISTÓRICA

Ela é a base protegida para o futuro Rework 2.5D. Não é declaração de arte final aprovada. Nesta fase não foram criados primitives 3D, mundo 3D, câmera 2.5D, personagens 3D, novo HUD ou nova mecânica de facção.

Foram aceitas somente correções necessárias para provar o estado existente:

1. nomes de constantes anônimas de três widgets receberam prefixos locais para impedir colisão em Unity Build; valores, layout e aparência não mudaram;
2. fixtures automatizadas passaram a usar o CardId ativo `pharaoh_medjay_warrior`;
3. o teste de sinergia passou a esperar a regra atual de redução de 8%;
4. o teste de resumo passou a usar a sinergia ativa `MEDJAY + ARQUEIRO`;
5. os harnesses de venda e scouting passaram pela Doutrina usando a API pública antes de exigir a fase de Preparação.

Nenhuma regra de produto foi modificada para fazer o teste passar.

## Build

### Comando obrigatório

```powershell
& 'C:\Program Files\Epic Games\UE_5.7\Engine\Build\BatchFiles\Build.bat' `
  MeuProjetoEditor Win64 Development `
  'D:\NexStudio\projetos\prototipo2d\MeuProjeto\MeuProjeto.uproject' `
  -WaitMutex -NoUBA -MaxParallelActions=1
```

Resultado final:

- exit code: `0`;
- resultado UBT: `Succeeded`;
- duração: `51.38 s`;
- log: `MeuProjeto/Saved/Logs/Beta2Freeze_Build_FinalExact.log`;
- DLL: `MeuProjeto/Binaries/Win64/UnrealEditor-MeuProjeto.dll`;
- tamanho: `2,811,904 bytes`;
- horário da DLL: `2026-08-20 22:51:49.372 -03:00`;
- SHA-256: `43C917F8E758230484243AACD8F168DD7200DC0A75AC4385599B31A0DBF31184`.

### Prova Unity estrita

O primeiro build completo expôs colisões C++ em constantes de namespaces anônimos quando os arquivos foram reunidos em uma mesma unidade Unity. Depois da correção, além do comando obrigatório, foi executado:

```powershell
& 'C:\Program Files\Epic Games\UE_5.7\Engine\Build\BatchFiles\Build.bat' `
  MeuProjetoEditor Win64 Development `
  'D:\NexStudio\projetos\prototipo2d\MeuProjeto\MeuProjeto.uproject' `
  -WaitMutex -NoUBA -MaxParallelActions=1 `
  -ForceUnity -DisableAdaptiveUnity -Rebuild
```

Esse passe recompilou 12 ações sem excluir os arquivos modificados do Unity, terminou com `Result: Succeeded` e exit code `0` em `99.09 s`. O log está em `MeuProjeto/Saved/Logs/Beta2Freeze_Build_RebuildUnityStrict.log`.

## Regressão crítica

Os testes foram executados em processos separados do Unreal, usando a DLL recém-compilada, o projeto correto e `/Game/Core/L_Board2D`. Todos os resultados finais abaixo tiveram exit code observado `0` e o marcador de sucesso indicado.

| Área | Teste/flag | Resultado | Exit code | Marcador final |
|---|---|---:|---:|---|
| Catálogo | `-DataLoadTest` | PASS | 0 | `DATA_LOAD_TEST_SUCCESS` |
| Match/core | `-MatchLoopTest -TestDeck=Pharaoh` | PASS | 0 | `MATCH_FULL_LOOP_VALIDATION_SUCCESS` |
| E2E Faraó | `-FactionE2ETest -TestDeck=Pharaoh` | PASS | 0 | `FACTION_E2E_TEST_SUCCESS` |
| E2E Vapor | `-FactionE2ETest -TestDeck=Steam` | PASS | 0 | `FACTION_E2E_TEST_SUCCESS` |
| E2E Távola | `-FactionE2ETest -TestDeck=RoundTable` | PASS | 0 | `FACTION_E2E_TEST_SUCCESS` |
| E2E Ratos | `-FactionE2ETest -TestDeck=PowerfulFamily` | PASS | 0 | `FACTION_E2E_TEST_SUCCESS` |
| Cartas/pool | `-FactionPoolTest` | PASS | 0 | `FACTIONPOOLTEST_SUCCESS` |
| Base/economia/merge | `-BaseEconomyRulesTest` | PASS | 0 | `BASEECONOMYRULESTEST_SUCCESS` |
| Venda | `-SellCardTest` | PASS | 0 | `SELLCARDTEST_SUCCESS` |
| Scouting | `-BoardScoutingTest` | PASS | 0 | `BOARDSCOUTINGTEST_SUCCESS` |
| Sinergias | `-SynergyTest` | PASS | 0 | `SYNERGYTEST_SUCCESS` |
| Bots | `-BotParityTest` | PASS | 0 | `BOT_PARITY_TEST_SUCCESS` |
| Doutrina | `-DoctrineDataTest` | PASS | 0 | `DOCTRINE_DATA_TEST_SUCCESS` |
| Conselho V2 | `-CouncilV2DataTest` | PASS | 0 | `COUNCIL_V2_DATA_TEST_SUCCESS` |
| Resumo de combate | `-CombatSummaryTest` | PASS | 0 | `COMBATSUMMARYTEST_SUCCESS` |
| HUD | `-MatchHudCleanupTest` | PASS | 0 | `MATCHHUDCLEANUPTEST_SUCCESS` |
| Identidade visual | `-NewWarriorVisualIntegrityTest` | PASS | 0 | `NEWWARRIORVISUALINTEGRITYTEST_SUCCESS` |
| Parte Visual 2 | `-Part2ReworkPromotionTest` | PASS | 0 | `PART2_REWORK_PROMOTION_TEST_SUCCESS` |
| UI Base | `-StrategicUITest=BaseTooltip` | PASS | 0 | `STRATEGIC_UI_TEST_SUCCESS` |
| UI Doutrina | `-StrategicUITest=DoctrineChoices` | PASS | 0 | `STRATEGIC_UI_TEST_SUCCESS` |
| UI inspeção | `-StrategicUITest=EntityInspection` | PASS | 0 | `STRATEGIC_UI_TEST_SUCCESS` |
| UI Conselho | `-StrategicUITest=WarCouncilPlayerTurn` | PASS | 0 | `STRATEGIC_UI_TEST_SUCCESS` |
| UI resultado de combate | `-StrategicUITest=CombatVictory` | PASS | 0 | `STRATEGIC_UI_TEST_SUCCESS` |
| Runtime visível/capturas | `-MatchLoopTest -TestDeck=PowerfulFamily` | PASS | 0 | `MATCH_FULL_LOOP_VALIDATION_SUCCESS` |

Resultados objetivos principais:

- catálogo: 60 cartas, quatro facções, 60 guerreiros ativos e pool somente de Guerreiros;
- partida: oito participantes, 13 rodadas resolvidas, eliminação, fim e reinício;
- E2E nas quatro facções: seleção, Doutrina, mão inicial com cinco cartas, deploy pago, fusão mão → unidade NV2, reposicionamento gratuito, inspeção, dano real de combate, redução de Vida inimiga e Resolution;
- pool: 40.000 compras/sorteios, 60 cartas ativas observadas e distribuição orientada por dados;
- Base: NV1 → NV5, soldados 5/6/7/8/9, custos e raridade, venda, merge pago e rollback sem ouro;
- bots: sete participantes controlados, mão, ouro, compra, guerreiros, Base, fusão linear NV1 → NV5, venda e limites;
- Conselho: 15 recompensas em cinco categorias, pool compartilhado, consumo exclusivo, ordenação por Vida e limite de dois Conselhos;
- Parte Visual 2: 64/64 identidades, 60/60 guerreiros canônicos, 64/64 Card ↔ Board ↔ Spawn ↔ Inspection e zero alias temporário.

Os logs finais permanecem em `MeuProjeto/Saved/Logs/Beta2Freeze/`. Como `Saved` é artefato local ignorado pelo Git, a evidência versionada do freeze é formada por este documento e pelas capturas curadas.

## Runtime real

Foi executado `UnrealEditor.exe` em modo `-game`, com o `.uproject` explícito e o mapa `/Game/Core/L_Board2D`, em janela real de `1600x900`. Não foi usada DLL antiga nem uma cópia da Beta 1.

O fluxo visível registrou:

- Round 1: Preparation, Combat e Resolution;
- War Council V2 real na rodada 4, com oito participantes e pool público;
- progressão normal pelas rodadas seguintes;
- segundo War Council V2 real na rodada 8;
- Round 12 como late game;
- duas eliminações na rodada 13;
- `MatchEnded` e reinício validado;
- `MATCH_FULL_LOOP_VALIDATION_SUCCESS` com oito participantes, uma partida concluída e 13 rodadas resolvidas.

Em conjunto com os quatro E2E de facção e os fixtures de UI, foram verificados seleção/início, Doutrina, preparação, cartas, posicionamento, combate, Resolution, Conselho, scouting, inspeção, Base, standings, resultado de combate, progressão e fim da partida.

Limite conhecido: `MatchLoopTest` acelera tempos e usa sua resolução determinística para completar 13 rodadas rapidamente. O dano de combate real foi provado separadamente por `FactionE2ETest` nas quatro facções.

## Screenshots atuais

Todas as imagens abaixo foram geradas nesta validação, depois da build atual. Nenhuma captura antiga foi reutilizada.

| Evidência | Estado | Bytes | SHA-256 |
|---|---|---:|---|
| [01_Preparation.png](../../TestLogs/Beta2Freeze/01_Preparation.png) | Round 1 / preparação real | 1,410,360 | `36F8A6A7DB234FDDC99EC17FFC947603675375D98ACEE317DC2BBC0AB55F8C3F` |
| [02_Doctrine.png](../../TestLogs/Beta2Freeze/02_Doctrine.png) | opções reais de Doutrina | 278,753 | `768403925FC1A8DDBC3950208A90441A0490C3E06DC0250BBAF7BE6138F3C6DA` |
| [03_Combat.png](../../TestLogs/Beta2Freeze/03_Combat.png) | combate vivo da rodada 1 | 1,390,024 | `1125D532CCFBDC4924F5E3DCA08FD52F041ECB64A4C86C96BDB6FEF627613719` |
| [04_Inspection.png](../../TestLogs/Beta2Freeze/04_Inspection.png) | inspeção rica de unidade | 1,117,015 | `0A0E674EC68B2C737FD9E02B8882220ED3A54022E51389647E6EC5138C6A28C2` |
| [05_WarCouncil.png](../../TestLogs/Beta2Freeze/05_WarCouncil.png) | painel do Conselho V2 | 215,127 | `2EF108434D814D153B12AD2B5610E697A656898111C7B1B741BA2A1F81336106` |
| [06_LateMatch.png](../../TestLogs/Beta2Freeze/06_LateMatch.png) | preparação da rodada 12 | 1,417,653 | `1A71B06848EE6DCAC3470423D21ED92B9D1290E36DC7EA07E84EBA11ECE63310` |
| [07_FinalResult.png](../../TestLogs/Beta2Freeze/07_FinalResult.png) | fim real da partida | 1,449,919 | `2511DABABE46A2FFBB4C8DDE77C1DFDA9486A77A193FD23CE5A39177B0BB18E0` |
| [08_BaseTooltip.png](../../TestLogs/Beta2Freeze/08_BaseTooltip.png) | tooltip contextual da Base | 1,433,028 | `A857744C1289FF6C998527FBFAAFA72FEEBE982AB68F187C081A74EDBA93B61F` |
| [09_CombatResult.png](../../TestLogs/Beta2Freeze/09_CombatResult.png) | painel de vitória da rodada | 1,405,553 | `FCE5460ED78DB5CE04F9E5A89C80C8D3904D288DE83EA331EDFCB15B2CBA4C8E` |

As imagens 01, 03, 06 e 07 vieram da mesma execução visível do loop. As demais são fixtures autoritativas criadas pelos componentes reais e capturadas por um conjunto único da execução atual.

Limite conhecido da captura 05: o fixture visual do Conselho escreve “rodada 3”, um resíduo do harness. O runtime e o teste de dados provaram a agenda de produção correta nas rodadas 4 e 8, com máximo de dois Conselhos.

## Parte Visual 2

Fonte técnica canônica atual: `TestLogs/VisualAudit/Part2_Rework/CharacterVisualAudit.{md,json}`, fase `After`.

### Estado técnico

- 64 identidades lógicas: 60 guerreiros e quatro soldados-base;
- 80 identidades físicas e 320 frames;
- 64 aparências runtime únicas;
- dívida de identidade: zero;
- aliases de guerreiro em runtime: zero;
- duplicações, `WRONG_IDENTITY`, `WEAK_IDENTITY`, missing, crop, pivot e scale P0/P1: zero;
- Card ↔ Board ↔ Spawn ↔ Inspection: 64/64;
- perfis explícitos de escala: 64/64;
- três aliases `ApprovedShared` existem apenas para nomes alternativos dos soldados-base e não contam como dívida de identidade;
- os seis PNGs do `Pharaoh_Animation_Batch_A` permanecem rejeitados e não são referenciados pelo runtime.

### Dívida artística humana

Auditoria técnica não equivale a arte final. O sistema automático mantém `REVIEW_REQUIRED` para anatomia, equipamento, papel, silhueta e coerência artística das 64 identidades.

- 11 personagens Faraó possuem aprovação humana histórica rastreável por hash no ledger de proveniência;
- 53/64 identidades ainda não possuem aprovação humana explícita individual;
- 48/64 são marcadas para revisão comparativa por misturarem famílias de origem;
- a linguagem `dimensional_collision_2d_cartoon_v1` é preservada como referência histórica, não como direção final do 2.5D;
- relatórios “Before” e documentos anteriores com contagens de aliases são snapshots históricos, superados tecnicamente pelo relatório `Part2_Rework/After`.

Nenhum sprite foi regenerado ou polido nesta Fase 0.

## Arquitetura congelada

O mapa completo está em [Architecture_Before_Rework.md](Architecture_Before_Rework.md). Síntese:

- Core/Match, catálogos, regras, RNG, persistência e telemetria têm boa base reutilizável;
- `FNSPersistentPlayerBoardState` e `FNSPersistentUnitState` são a fonte persistente; os Actors de combate são transitórios;
- `GridRow/GridColumn` são posição discreta; `VisualRow/VisualColumn`, apesar do nome, são posição contínua real da simulação;
- existem duas projeções independentes: `ANSBoardArenaActor::BoardToWorld` e `FNSBoardScreenLayout`/UMG;
- a fórmula atual de mundo é `X = -535 + Column * 152.8`, `Y = Depth`, `Z = 198 - Row * 95`;
- o espelhamento atual usa `CombatColumn = 7 - clamp(HomeColumn, 0, 3)`;
- a unidade visível é um `UNSUnitVisualWidget` retirado de `UWidgetComponent` e reparentado ao HUD em screen space;
- `FNSVisualGameplayEvent` e `FNSCombatRuntimeEvent` existem, mas não têm consumidor de apresentação em produção; o caminho visível ainda é majoritariamente direto e por polling;
- `FNSVisualAssetSlots` guarda referências Paper2D, mas o corpo runtime atual usa atlas/UMG;
- `ANSBoardHUD → UNSBoardHUDWidget → widgets especializados` é a cadeia ativa; painéis informativos podem sobreviver, corpos/VFX não;
- combate dos bots compartilha unidades/coordenador, mas preparação/economia ainda duplicam regras em métodos `TryBot*`.

## Inventário da migração

O inventário completo está em [MigrationInventory.md](MigrationInventory.md).

### Preservar

- IDs, dados e regras de gameplay;
- fluxo de partida, economia, cartas e fusão;
- Doutrina e Conselho V2;
- RNG determinístico;
- estado persistente do board;
- targeting, sinergias, status e resumo de combate;
- telemetria;
- testes de invariantes e identidade.

### Adaptar

- Board e unidade transitória;
- `VisualRow/VisualColumn`, renomeando como posição de simulação;
- eventos de gameplay/apresentação;
- catálogo e perfil de apresentação;
- `ANSBoardArenaActor` e uma única conversão BoardPlane → World;
- input/seleção/scouting;
- HUD raiz, mantendo os widgets informativos;
- bots, para executar os mesmos comandos do jogador.

### Substituir depois de paridade

- corpo de unidade em UMG;
- sprites/atlas/PaperFlipbook no tabuleiro;
- arena 2D como `UImage`;
- VFX UMG;
- `TakePresentationWidget`;
- renderer Canvas legado;
- rotinas de regra duplicadas `TryBot*`.

### Investigar na Fase 1

- plano XZ atual versus XY/Z-up;
- escala em Unreal Units;
- câmera ortográfica ou perspectiva leve;
- seleção de várias unidades agrupadas;
- overlays de vida/status;
- timing/ordenação/replicação do evento neutro;
- política de time sem destruir paleta;
- comportamento de Mortar e RailBeam;
- momento seguro para remover LegacyHUD e Paper2D.

## Riscos priorizados

1. Gameplay ainda chama apresentação diretamente.
2. O corpo visível da unidade pertence ao HUD, não ao mundo.
3. `VisualRow/VisualColumn` parece visual, mas governa a simulação.
4. Duas projeções Board → apresentação podem divergir.
5. Dano e impacto visual não têm contrato ativo único de sincronização.
6. Bots duplicam regras de preparação/economia.
7. GameMode, controller, HUD e unidade são monolíticos.
8. Scouting pode resolver tema apresentado pela fonte errada.
9. UI ainda acessa `AuthGameMode`, limitando cliente remoto.
10. Canvas/Conselho e outros caminhos legados ainda coexistem com V2.

## Bugs e dívidas conhecidos

- `WarCouncilFlowTest` antigo espera a agenda legada 3/6/9/12 e não é prova válida do Conselho V2; foi substituído no freeze por `CouncilV2DataTest` e pelo loop real 4/8.
- `UnitCombatTest` standalone encerra antes do horário histórico de captura; o combate vivo foi provado por captura do MatchLoop e dano real pelos quatro E2E.
- alguns harnesses históricos ainda misturam fixtures antigas; os que pertenciam ao checklist do freeze foram corrigidos e executados.
- o runner pode devolver exit code do processo `0` mesmo após `RequestExitWithStatus(31)` em alguns caminhos; por isso o freeze exige simultaneamente marcador explícito de sucesso e ausência do marcador de falha.
- o fim acelerado atual ocorre após 13 rodadas; a captura final tem seis sobreviventes. Isso reflete o contrato atual do harness, não uma promessa de “último sobrevivente”.
- o HUD faz polling e invalida widgets com frequência; é dívida de desempenho, não bloqueio funcional do freeze.
- a roleta de Doutrina ainda apresenta densidade/overlap de texto em alguns ângulos; não foi polida por estar fora do escopo.
- a captura do Conselho usa rodada visual de fixture divergente da agenda real, conforme registrado acima.

## Higiene do repositório

O commit base `d2434a7` alterou 203 caminhos e acrescentou aproximadamente 108.74 MiB ao checkout. PNGs e JSONs/Markdown de auditoria representam cerca de 98.5% do tamanho alterado.

Achados:

- 15 `.pyc`/`__pycache__` rastreados, cerca de 0.22 MiB;
- muitas capturas e source sheets repetidas entre diretórios;
- arte candidata/rejeitada e logs históricos ocupam dezenas de MiB;
- nenhum `Binaries`, `Intermediate`, `Saved`, DLL, EXE, PDB, OBJ, LIB ou PAK do Unreal está rastreado;
- `.git` local tem muitos objetos loose e nenhum pack;
- não há política Git LFS definida.

Nenhum histórico foi reescrito e nenhum arquivo histórico foi apagado. Recomendações para um commit futuro normal:

1. ignorar/desversionar `__pycache__` e `*.py[cod]`;
2. ignorar logs/capturas transitórias e versionar somente evidência curada;
3. manter um screenshot canônico mais manifesto/hash, não várias cópias idênticas;
4. decidir arquivo externo ou LFS para novos PNG/PSD/FBX/UAsset grandes;
5. executar `git gc` apenas como manutenção local depois de backup/tag; isso não corrige histórico remoto.

## Estado Git e proteção

Antes da intervenção:

- `main` limpo em `d2434a7b74828d0e8217f62cc6c2abc9cb453e26`;
- `origin/main` no mesmo SHA;
- tag e branch do rework ausentes;
- nenhuma mudança desconhecida do usuário.

O checkpoint desta fase contém somente:

- cinco correções de build/harness descritas neste documento;
- os três documentos de `Docs/Rework25D/`;
- as nove capturas curadas de `TestLogs/Beta2Freeze/`.

Não foi executado `reset --hard`, `checkout .`, `clean -fd`, `restore`, rebase, rewrite de histórico ou push.

## Próxima fase recomendada

Fase 1 — Fundação Arquitetural 2.5D, ainda não implementada:

1. congelar os contratos lógicos cobertos por estes testes;
2. nomear e encapsular o plano contínuo de simulação;
3. definir um evento neutro e ordenado de gameplay/apresentação;
4. introduzir uma interface de representação por `VisualId`, mantendo `Legacy2D` como fallback;
5. centralizar BoardPlane → World sem criar ainda personagens finais;
6. provar equivalência antes de remover qualquer caminho 2D.

## Checklist de sucesso da Fase 0

- [x] estado Git conhecido;
- [x] Beta 2 preservada;
- [x] build completa passou;
- [x] testes críticos passaram;
- [x] runtime real validado;
- [x] screenshots atuais gerados;
- [x] arquitetura atual documentada;
- [x] inventário de migração criado;
- [x] dependências Paper2D/UMG mapeadas;
- [x] pipeline BoardPosition → visual mapeado;
- [x] HUD atual mapeado;
- [x] tag Beta 2 criada pela operação Git final deste freeze;
- [x] branch rework preparada pela operação Git final deste freeze;
- [x] nenhuma conversão 2.5D iniciada acidentalmente.
