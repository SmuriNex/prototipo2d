# DIMENSIONAL COLLISION — FASE 7 — PROMPT 3/4

## Estado

`7E + 7F IMPLEMENTADAS TECNICAMENTE`

Checkpoint técnico de 06/09/2026. A Fase 7 inteira permanece em andamento: 7G/7H, teste manual e balanceamento final não são promovidos por este relatório.

Projeto: `D:\NexStudio\projetos\prototipo2d\MeuProjeto\MeuProjeto.uproject`

Mapa: `/Game/Core/L_Board25D_Prototype`

Coordenação: `NEXA — Assistente Central da NexPoint`

Modelo padrão documentado: `GPT-5.6 Sol`

## Implementação 7E

- Sete tópicos e 14 Doutrinas data-driven, sem Enxame.
- Escolha permanente entre duas opções do tópico sorteado; `Em Fila` preserva a mesma linha até o fim da partida.
- Consumidores de condição, modificadores nomeados, snapshot, Ghost e reset.
- `Escudo Humano` concede Shield derivado da Vida Máxima e da Defesa da própria unidade; deixa de aplicar quando há dois Guerreiros na primeira linha.
- `Atirador de Elite` aceita somente a última linha, `Dividir e Conquistar` cresce com a separação e `Linhas Rompidas` exige linhas e colunas exclusivas.
- Conselhos I/II nas rodadas 4/20, somente para vivos, com dez opções únicas, ordem autoritativa e timeout determinístico.
- Vinte recompensas V1 nas cinco famílias; efeitos imediatos, de próximo combate e persistentes.
- Aquisições repetidas de uso único preservadas em filas FIFO; origem de modificadores única por Conselho.
- Fratura avisada após a rodada 10 e ativa após a 11, com três casas próprias e distintas para cada participante.
- Oito bônus data-driven; área dos Soldados normais excluída; entrada aplica, saída remove e outro ocupante recebe.
- Igualdade não usa a camada temporária da Fratura como referência.

## Implementação 7F

- Sete bots operam Gold, compra, reserva, merge NV1–NV4, implantação paga, venda conservadora, lose streak e Base NV1–NV5.
- Formação considera papel, composição, Doutrina, Fratura e adversário somente após a revelação pública.
- Scoring contextual cobre todas as 14 Doutrinas, 20 recompensas e oito bônus da Fratura.
- Seleções dos quatro poderes de facção usam alvos válidos e estado autorizado.
- Um orçamento compartilhado permite no máximo um reposicionamento estratégico por bot/rodada.
- `RevealCurrentOpponent` recusa chamadas antecipadas e só libera identidade/reação nos cinco segundos finais.
- O Ghost de produção remove coleções privadas, remapeia identidades e referências e mantém carteira/mutação isoladas da fonte.
- Os 99 pesos consumidos correspondem exatamente aos 99 valores em `gameplay_balance.json`.
- Decisões relevantes registram telemetria; não foi adicionado Machine Learning.

## Build

- `Build_7F_expanded_suite.log`: seis ações, DLL, biblioteca e metadados; `Result: Succeeded`.
- `Build_7F_doctrine_wheel_spacing.log`: quatro ações após a correção visual final; `Result: Succeeded`.
- `Build_7F_doctrine_contract_fixes.log`: sete ações após corrigir os quatro contratos auditados; `Result: Succeeded`.
- `Build_7F_human_shield_visual_clean.log`: quatro ações após preparar a evidência visual final; `Result: Succeeded`.

Comando canônico:

`Build.bat MeuProjetoEditor Win64 Development D:\NexStudio\projetos\prototipo2d\MeuProjeto\MeuProjeto.uproject -WaitMutex -NoUBA -MaxParallelActions=1`

## Testes dirigidos 7F

- `BotStrategyTest_doctrine_contract_fixes.log`: `BOT_STRATEGY_TEST_SUCCESS`, 115 verificações, 14 Doutrinas, sete tópicos, 20 recompensas, oito bônus, privacidade, facções, fallback, Ghost de produção, geometria/distância das quatro Doutrinas corrigidas e 99 pesos; `Failures=none`.
- `BotParityTest_doctrine_contract_fixes.log`: `BOT_PARITY_TEST_SUCCESS`, sete bots, economia oficial, proteção por derrotas, compra, fusões, venda autônoma, Base NV5, preparação determinística e limite de quatro Guerreiros.
- `Phase7EFTest_doctrine_contract_fixes.log`: `PHASE7_EF_TEST_SUCCESS`, 131 verificações e contratos exatos do catálogo corrigido.

## Regressão consolidada 6C–7F

Foram aprovadas 21 execuções atuais pós-correção: 19 logs em `RegressionDoctrineFix/` mais os dois testes de bots acima. Não houve `Assertion failed`, `Fatal error`, exceção não tratada nem marcador de falha. A única linha `LogTemp: Error` é o caso negativo intencional da suíte 7A/7B que comprova a rejeição de uma transição inválida; a própria suíte terminou com sucesso.

### Fase 6C — oito contratos

- `Phase6CManaTest.log`
- `Phase6CSpecialAbilityTest.log`
- `Phase6CPressureTest.log`
- `Phase6CEternityTest.log`
- `Phase6CEqualityTest.log`
- `Phase6CFortuneTest.log`
- `Phase6CRoundResetTest.log`
- `Phase6CIntegrationTest.log`

### Fase 6D — quatro facções

- `PowerfulFamilyV2Test.log`: 222 verificações.
- `RoundTableV2Test.log`: 218 verificações.
- `SteamV2Test.log`: 207 verificações.
- `PharaohV2Test.log`: 272 verificações e matriz 10/10/10/10.

### Fase 7 e consumidores

- `Phase7ABTest.log`: 74 verificações.
- `Phase7CDTest.log`: 1.151 verificações, zero falha.
- `Phase7EFTest.log`: 131 verificações.
- `Phase5CombatCoreTest.log`: targeting, melee/ranged, vitals, status, push/pull e eventos.
- `CouncilConsumerTest.log`: 66 verificações, 20 recompensas, FIFO, combate, fallback, Ghost e reset.
- `FractureRuntimeTest.log`: 25 verificações, oito bônus, ciclo 10/11, três casas, Igualdade, Ghost, bot e reset.
- `WarCouncilFlowTest.log`: Conselhos naturais 4/20, oito participantes, persistência e timeout.

## Runtime e evidências A–H

Todas foram capturadas no runtime renderizado do mapa canônico e inspecionadas:

| Evidência | Marco | Arquivo |
| --- | --- | --- |
| A | seleção autoritativa de Doutrina, tópico + duas opções | `../screenshots/Phase7_DoctrineSelection_20260906_204302.png` |
| B | Conselho I na rodada 4, dez opções e ordem | `../screenshots/Phase7_Round4_20260906_144319.png` |
| C | aviso da Fratura na rodada 10, ainda inativa | `../screenshots/Phase7_Round10_20260906_192651.png` |
| D | Fratura ativa na rodada 11, três casas próprias | `../screenshots/Phase7_Round11_20260906_192950.png` |
| E | bônus entra, sai e transfere para outro Guerreiro | `../screenshots/Phase7_FractureBuff_20260906_193023.png` |
| F | bot ocupa uma casa da Fratura com um movimento | `../screenshots/Phase7_BotFracture_20260906_204327.png` |
| G | Conselho II na rodada 20, mesma força estrutural | `../screenshots/Phase7_Round20_20260906_145758.png` |
| H | `Escudo Humano` no runtime: 900 de Vida, 34% de Defesa e 96,48 de Shield derivado | `../screenshots/Phase7_HumanShield_Clean_20260906_212727.png` |

A primeira captura A revelou sobreposição entre os nomes `Legião` e `Retaguarda`. O raio, a largura das fatias e a fonte foram ajustados em `NSDoctrineRouletteWidget.cpp`, a build passou e a captura A acima foi refeita sem a sobreposição. A captura F também foi refeita após a build atual. A primeira tentativa da evidência H expôs mensagem residual da roleta e a segunda abriu um tooltip acidental da Base; o fixture foi corrigido e apenas `Phase7_HumanShield_Clean_20260906_212727.png` é a evidência final. Não foi utilizada screenshot antiga como evidência da correção.

## Riscos corrigidos

- `HANDOFF-025`: venda ausente no fluxo real, formação pouco sensível à Doutrina e tuning disperso.
- `HANDOFF-026`: fallback incompleto para condições, atributos e Soldados da Base.
- `HANDOFF-027`: chamada antecipada podia atravessar a fronteira de informação; cobertura não usava Ghost de produção.
- `HANDOFF-028`: `Escudo Humano` era Defesa fixa e `Linhas Rompidas` não rejeitava alinhamento nos dois eixos.
- `HANDOFF-029`: `Atirador de Elite` aceitava a penúltima linha e `Dividir e Conquistar` era binário.

Os cinco riscos possuem testes atuais. O mural `.codex/HANDOFFS.md` preserva descoberta, impacto, ação e evidência de resolução.

## Auditoria final

- Quatro catálogos JSON carregados por parser: Doutrinas, Conselho, Fratura e balanceamento.
- `git diff --check` aprovado; avisos de normalização LF/CRLF não representam erro de conteúdo.
- 32 documentos canônicos e 318 wikilinks verificados, com zero destino ausente.
- 23 logs finais inspecionados — matriz de 19 regressões, três testes dirigidos e runtime visual — sem assertion, erro fatal ou marcador bloqueante.
- Branch `rework-2_5d`, HEAD `de928f1`; worktree permanece intencionalmente suja com o trabalho acumulado da Fase 7. Nenhum commit, reset ou descarte foi executado.
- A revisão independente inicial identificou HANDOFF-028/029. Após as correções e o gate completo da NEXA, uma nova revisão independente somente leitura conferiu código, builds, testes, regressões e a captura H, não encontrou bloqueio concreto e liberou o fechamento técnico no HANDOFF-031. O revisor não reexecutou as suítes; essa execução pertence às evidências registradas pela NEXA.

## Limitações e pendências

- Pesos e valores numéricos continuam `PROTOTYPE_TUNING / NOT_FINAL_BALANCE`, apesar de centralizados e funcionais.
- Texto secundário de cards permanece compacto em 1600×900; pendência de legibilidade já registrada no `TODO.md`.
- Desempate definitivo de eliminações simultâneas e nome final de Cópia de Combate/Ghost permanecem decisões futuras.
- Partida natural longa e balanceamento dependem do teste manual de Smuri Nex.
- 7G/7H não são declaradas concluídas por este checkpoint.

## Teste manual recomendado

1. Abrir o projeto e o mapa canônicos sem flags de teste.
2. Escolher uma facção, conferir tópico e duas Doutrinas, selecionar uma e iniciar a Preparação.
3. Observar compra, merge, venda e evolução dos bots ao longo das rodadas.
4. Conferir Conselho I na rodada 4, aviso da Fratura na 10, três casas na 11 e Conselho II na 20.
5. Mover um Guerreiro para dentro e para fora de uma casa; o bônus deve acompanhar a ocupação.
6. Antes dos últimos cinco segundos, o adversário deve ficar oculto; dentro da janela, a revelação ocorre uma vez e ainda permite posicionamento.
7. Em número ímpar de vivos, conferir combate com a Cópia sem dano ou mutação extra na fonte.

Ao reportar problema, anexar screenshot, rodada, jogador/facção, ação imediatamente anterior e o log da sessão.
