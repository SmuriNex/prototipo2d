# Phase 7.5 — Auditoria de bugs

Status histórico: AUDITORIA CONCLUÍDA em 07/09/2026, com sete bugs encaminhados para a Fase 8 e nenhuma correção durante a Fase 7.5.

Status atual: CORRIGIDOS NA FASE 8 — 7/7 PASS em 07/09/2026. Regressão, build e runtime aprovados tecnicamente; aguardando teste manual de Smuri Nex.

Direção: Smuri Nex. Coordenação: NEXA — Assistente Central da NexPoint.
Projeto: `MeuProjeto/MeuProjeto.uproject`; mapa principal: `/Game/Core/L_Board25D_Prototype`.
Baseline: branch `rework-2_5d`, HEAD `de928f1`, com alterações acumuladas da Fase 7 preservadas.

## Resolução na Fase 8 — 07/09/2026

Os registros de descoberta, frequências, evidências e estados abaixo desta seção são o histórico da Fase 7.5. O estado atual dos sete IDs é: DETECTADO NA FASE 7.5 → CORRIGIDO NA FASE 8 → REGRESSÃO PASS. As correções seguiram a ordem autorizada 004, 002, 001, 007, 005, 006, 003.

### Causas, correções e regressões

Os caminhos de código nesta tabela são relativos a `MeuProjeto/Source/MeuProjeto/`.

| Bug / resultado | Causa confirmada e correção | Arquivos principais | Teste original e regressão |
|---|---|---|---|
| DC-BUG-001 — PASS | O relógio processava todo o delta antes da expiração. O tempo periódico agora é limitado ao intervalo ainda válido do efeito; depois ocorre a expiração. | `Combat/NSStatusEffectComponent.cpp` | `Periodic01–03.log`: 3/3, dano 20 em vez de 40. Inclui limite exato, delta maior que duração, efeitos simultâneos, regeneração e morte. StatusPositive, StatusNegative, PoisonStack, BleedActionTrigger e combate aprovados. |
| DC-BUG-002 — PASS | O evento inicial de movimento não avisava quando o alcance passava a ser válido. A mudança de posição em combate agora solicita a reavaliação pelo coordenador existente. | `Units/NSBoardUnit.h/.cpp`, `Combat/NSCombatCoordinatorComponent.h/.cpp` | `MovementMana01–03.log`: 3/3; a 1,845 célula, Special automático confirmado e Mana em 0 antes de qualquer solicitação manual. Mana, SpecialAbility e PharaohV2 aprovados. |
| DC-BUG-003 — PASS | O preset aplicava valores no engine sem atualizar os seletores; qualidade personalizada também era exibida como Baixa. A UI sincroniza todos os controles a partir das configurações aplicadas, com proteção contra callbacks recursivos e opção informativa PERSONALIZADA/CUSTOM. | `UI/NSSettingsWidget.h/.cpp` | Pré-correção: Sombras exibidas 0, reais 2. Pós-correção: dois processos 42/42, quatro presets, mudança individual, fechar/reabrir e persistência. Phase7GH aprovado; preferências originais restauradas. |
| DC-BUG-004 — PASS | A Fratura consultava a implantação inicial, sem acompanhar a célula ocupada após movimento. Evento central de mudança de célula atualiza a camada de bônus, removendo o efeito da casa anterior e aplicando o atual. | `Units/NSBoardUnit.h/.cpp`, `Combat/NSCombatCoordinatorComponent.h/.cpp`, `Board/NSBoardGameMode.h/.cpp` | Todos os seis casos de entrada/saída por push, charge e jump passaram em Extended01–06. FractureRuntime 25/25 cobre ocupação, troca, morte, exclusões, Ghost e reset. |
| DC-BUG-005 — PASS | `Summary.Units` preserva desempenho dos mortos, mas seu tamanho era usado como sobreviventes. Não era atraso na consolidação da morte. O resumo agora possui `SurvivingWarriors`, preenchido pelo estado autoritativo dos Guerreiros vivos do roster, e a telemetria usa esse campo. | `Strategy/NSWarSystemsTypes.h`, `Combat/NSCombatSummaryComponent.cpp`, `Telemetry/NSLocalTelemetrySubsystem.cpp` | JSON real: um vivo + um morto registra 1, preservando os dois no histórico. `TelemetryExtended01–03`: 50/50 em cada processo, incluindo múltiplos mortos, último sobrevivente, empate, remoção, summon e Ghost. CombatSummary e LocalTelemetry aprovados. |
| DC-BUG-006 — PASS | Estado e badge disputavam a mesma faixa estreita. Agora ocupam faixas verticais separadas com toda a largura disponível; o retorno usa duas linhas. | `UI/Match/NSStandingsWidget.cpp` | Scouting e Ghost inspecionados; Português, rótulos longos e resolução principal aprovados. Captura final renderizada em 1280×720 exatos confirma ausência do overflow. Phase7CD 1151 checks e Phase7GH aprovados. |
| DC-BUG-007 — PASS | `GetTypeHash(FName)` usava identidade interna dependente do processo. A seed das ofertas agora deriva de domínio textual estável, seed da partida, jogador e rodada. | `Board/NSBoardGameMode.cpp` | Processos A/B independentes com seed 90421 e rodadas 4/20 produziram as mesmas ofertas ordenadas. Seed 90422 produziu variedade. CouncilConsumer 66 checks e Phase7EF 131 checks aprovados. |

Instrumentação ajustada: `Tests/NSPhase75AuditTestSuite.cpp`, `Tests/NSPhase75UIAudit.cpp`, `Tests/NSPrototypeTestRunner.cpp` e `Board/NSBoardGameModePhase7Audit.cpp`. O último ajuste dá 0,75 s ao renderizador antes da captura da fixture; não altera timers de gameplay. Nenhuma alteração de balanceamento foi necessária.

Verificação de escopo: os 21 arquivos de configuração e dados presentes em `Phase75/BaselineHashes.csv` mantêm os mesmos hashes SHA256. As preferências gráficas originais foram restauradas pela suíte, com marcador explícito no log consolidado.

### Evidências reproduzíveis

Raiz: `TestLogs/Rework25D/Phase8/`. Cada pasta `DC-BUG-00N/` contém suas execuções. As falhas de bugs ainda não corrigidos, nos logs intermediários da ordem de implementação, foram preservadas. Não confundir esses registros com o resultado consolidado final. O sufixo legado `AuditOnly=true GameplayFixes=0` identifica a fixture antiga; não descreve o estado do código da Fase 8.

- Bateria posterior às sete correções: `Consolidated/Phase75Basic.log` 324/324; `Phase75Extended_A.log` e `Phase75Extended_B.log` 50/50 cada; `Phase75UI.log` 42/42. Ofertas A/B iguais e captura de scouting atual inspecionada. Resultado: 7/7 bugs PASS.
- Regressão focada: `Consolidated/Focused/`, 16/16 processos com marcador específico de sucesso e exit 0. Abrange status positivos/negativos, veneno, sangramento, Mana, Special, combate, Fratura, Conselho, telemetria, pareamento/interface e as quatro facções V2.
- Build canônica: `Final/Build.log`, `Result: Succeeded`, alvo atualizado. Mesmo projeto e mapa canônicos usados nos runtimes.
- Partida acelerada: `Final/IntegratedMatch.log` e `IntegratedMatch.telemetry.json`; seed 90421, 33 rodadas, campeão jogador 8, ranking 1–8, sete eliminações, espectador somente leitura e resultado visível. Conselho 4/20, aviso/ativação da Fratura 10/11, Doutrina e Ghost confirmados. JSON contém 249 decisões de bots, dois Conselhos, 97 resultados de confrontos e uma conclusão de partida.
- Integração complementar de combate: `Final/GameplayIntegration.log`, 47/47, coordenador real, Mana, confirmação de Special, poderes das quatro facções, isolamento, eventos e cleanup.
- Nenhuma nova regressão detectada na bateria final; sem fatal/assert/ensure/exceção não tratada nos logs finais. Permanecem avisos preexistentes de assets legados com fallback PNG e ícones opcionais do engine.

A partida acelerada usa a automação existente de fases e resolução. Não mede duração normal nem comprova, sozinha, todos os casts em combates naturais; por isso a evidência de Mana/Special inclui as suítes reais direcionadas e a integração complementar. Não foi produzido novo instalador/Shipping.

### Evidências visuais da Fase 8

| Marco | Captura inspecionada |
|---|---|
| Preset Alta sincronizado com Sombras/Efeitos/AA | [Configurações: preset](../../../TestLogs/Rework25D/Phase8/DC-BUG-003/PostFix_Settings_Preset_1280x720.png) |
| Alteração individual preservada como Personalizada | [Configurações: personalizada](../../../TestLogs/Rework25D/Phase8/DC-BUG-003/PostFix_Settings_Custom_1280x720.png) |
| Scouting em 1280×720 exatos | [Scouting final](../../../TestLogs/Rework25D/Phase8/Final/Scouting_Exact1280x720.png) |
| Scouting na resolução principal | [Scouting principal](../../../TestLogs/Rework25D/Phase8/DC-BUG-006/PostFix_Scouting_Main_1600x900_Retry.png) |
| Ghost e badges longos | [Ghost](../../../TestLogs/Rework25D/Phase8/DC-BUG-006/PostFix_Ghost_1280x720_Stable.png) |
| Resultado da partida integrada atual | [Resultado final](../../../TestLogs/Rework25D/Phase8/Final/IntegratedMatch_Result.png) |

Capturas intermediárias em janela solicitaram 1280×720 e algumas foram gravadas em 1600×900 pelo DPI do Windows. A captura final de scouting acima foi renderizada e registrada em 1280×720 exatos. Tentativas com quadro parcial não foram usadas como aprovação; permanecem arquivadas. Não se reutilizaram imagens da Fase 7.5 como prova das correções.

O histórico de eliminações permanece pequeno em 1280×720, limitação de legibilidade já anotada na auditoria. O painel de participantes ainda usa textos fixos em Português; não existem variantes inglesas de scouting/Doutrina nesse widget para certificar. A infraestrutura bilíngue de configurações foi preservada. Nenhuma localização ou reformulação visual ampla foi adicionada nesta fase.

### Fechamento e teste manual

NEXA coordenou os papéis de Setor de Programação de Gameplay, Setor de Engenharia e Sistemas, Setor de Interface e Experiência do Usuário, Setor de Dados e Balanceamento, Setor de Ferramentas, Build e Lançamento e Setor de Qualidade e Testes. `TODO.md` registra a conclusão técnica. Branch `rework-2_5d`, HEAD `de928f1`; nenhum commit, push ou reset. Worktree anterior preservado, inclusive a remoção preexistente de `.codex/PROGRESS.md`; nenhum arquivo material removido nesta Fase 8. Evidências novas em `TestLogs/Rework25D/Phase8/`; código e catálogo existentes atualizados. Nenhum arquivo do sistema ERP alterado.

Estado global ao fechar: 78 arquivos rastreados modificados, uma remoção preexistente e 460 arquivos não rastreados (102 evidências da Fase 8). O diff global acumula fases anteriores: 79 arquivos, +7170/−1150; não atribuir todo esse volume à Fase 8. `git diff --check` aprovado.

TESTE MANUAL NECESSÁRIO: SIM. Abrir `D:\NexStudio\projetos\prototipo2d\MeuProjeto\MeuProjeto.uproject`, mapa `/Game/Core/L_Board25D_Prototype`, sem flags de automação:

1. Iniciar partida e observar compra/implantação, Mana chegando a 100 e Special consumindo para 0 ao surgir alvo válido.
2. Conferir Conselho nas rodadas 4/20 e Fratura anunciada na 10, ativa na 11; observar entrada/saída das casas durante combate.
3. Em 1280×720, entrar e sair do scouting; conferir comando de retorno e badges das Doutrinas dentro do painel.
4. Alternar Baixa/Média/Alta/Épica; Sombras, Efeitos e AA devem acompanhar o preset. Alterar Sombras individualmente: qualidade geral deve indicar Personalizada e persistir ao reabrir.
5. Prosseguir pelo fluxo de combate/eliminação/resultado e verificar eventuais regressões perceptíveis. Para relatar: screenshot, rodada, facção, seed se disponível e log de `MeuProjeto/Saved/Logs/`.

FASE 8 — CORREÇÃO E ESTABILIZAÇÃO APROVADA TECNICAMENTE. Aguardando teste manual de Smuri Nex; nenhuma etapa seguinte iniciada.

## Método e escopo

Inspeção estática, testes automatizados atuais, runtime normal/adversarial, repetição, combinações, determinismo e stress limitado. Evidência histórica serve de referência; conclusões desta auditoria citam execuções atuais ou reprodução estática demonstrável. Suspeitas e lacunas de cobertura não são contadas como bugs confirmados.

O playtest inicial informado por Smuri Nex confirmou funcionamento aparente de menu, economia, Conselho, Doutrinas e Fratura. Isso não dispensa a auditoria de edge cases.

## Resumo

- Cobertura executada: 20 áreas, 35 modalidades de teste/runtime; 402 verificações nas três suítes novas (320 + 46 + 36), além das regressões existentes. Verificações não equivalem a cenários independentes.
- Bugs confirmados: 7 (Blocker 0; Critical 0; Médio 5; Baixo 2).
- Nenhuma correção de gameplay, balanceamento ou polish autorizada nesta fase.
- Acompanhamento visual: `TODO.md` na raiz.

## Catálogo de bugs

### DC-BUG-001 — Dano periódico ultrapassa a duração do efeito em um frame longo

- SEVERIDADE: 🟡 MÉDIO.
- SETOR PROVÁVEL: Setor de Programação de Gameplay.
- SISTEMA: status periódicos / relógio de combate.
- AÇÃO / CENÁRIO: efeito de Queimadura com duração 0,5 s, intervalo 0,25 s e magnitude 10; avançar 1 s num único passo.
- RESULTADO ESPERADO: dois ticks válidos, total 20 de dano; o período posterior à expiração não deve gerar dano.
- RESULTADO ENCONTRADO: quatro ticks, total 40 de dano. Com passos de 0,1 s, o mesmo efeito causa os 20 esperados.
- PASSOS PARA REPRODUÇÃO: executar `-Phase75AuditTest` no mapa canônico; procurar `STATUS.periodic_duration.step_1.0`. A fixture aplica o status ao ator real e chama `TickComponent(1.0f, LEVELTICK_All, nullptr)`; nenhum algoritmo de dano é reimplementado pelo teste.
- FREQUÊNCIA: 3/3 execuções da fixture; controle com passo pequeno aprovado, incluindo `AdversarialFinal.log`.
- SEED: não depende de RNG. RODADA: fixture isolada.
- ARQUIVOS/SISTEMAS PROVÁVEIS: `Combat/NSStatusEffectComponent.cpp`, `TickComponent`: desconta todo DeltaTime de TimeUntilTick e processa o while antes de reduzir RemainingDuration. A duração permanece positiva durante todos os ticks atrasados.
- LOGS: `TestLogs/Rework25D/Phase75/Adversarial01/Phase75AuditTest.log` e `TestLogs/Rework25D/Phase75/Adversarial02.log`.
- SCREENSHOT/EVIDÊNCIA: valores ExpectedDamage=20, ActualDamage=40 registrados nos logs; reprodução numérica dispensa screenshot.
- IMPACTO: travamentos temporários/frame longo podem ampliar dano periódico ou cura periódica. A reprodução confirma Queimadura; outros tipos compartilham o relógio, mas não foram individualmente reproduzidos ainda.
- STATUS: DETECTADO — NÃO CORRIGIDO.

### DC-BUG-002 — Mana cheia não reavalia o Special ao entrar no alcance durante movimento

- SEVERIDADE: 🟡 MÉDIO.
- SETOR PROVÁVEL: Setor de Programação de Gameplay; apoio do Setor de Engenharia e Sistemas.
- SISTEMA: Mana / targeting / movimento / eventos.
- AÇÃO / CENÁRIO: Sobek com 100 Mana e adversário a três células; Special tem alcance de duas células. Sobek caminha até distância 1,845 sem outro evento de combate.
- RESULTADO ESPERADO: guardar Mana enquanto não há alvo válido e executar automaticamente assim que o movimento cria um alvo válido.
- RESULTADO ENCONTRADO: continua em 100 Mana a 1,845 célula. Solicitar explicitamente `RequestSpecialReevaluation()` imediatamente confirma o Special e consome Mana para 0.
- PASSOS PARA REPRODUÇÃO: executar `-Phase75AuditTest`; cenário `MANA.movement_enters_special_range`. Caster em (linha 2, coluna 1), inimigo em (2,4), passos de Tick de 0,1 s até distância menor que 1,9. O inimigo permanece parado na fixture para isolar o gatilho de movimento.
- FREQUÊNCIA: 3/3 execuções, incluindo `AdversarialFinal.log`.
- SEED: atores com seeds 7501 e 7502; resultado não depende do sorteio do Special. RODADA: fixture isolada.
- ARQUIVOS/SISTEMAS PROVÁVEIS: `Units/NSBoardUnit.cpp`, `TickCombatV2`, notifica movimento somente na primeira mudança (`bMovedDuringCombat`); `Combat/NSCombatCoordinatorComponent.cpp`, `RecordEvent`/`RequestGameplayV2SpecialReevaluation`; `GameplayV2/NSManaComponent.cpp`, `AdvanceCombatStep` retorna ao encontrar Mana cheia.
- LOGS: `TestLogs/Rework25D/Phase75/Adversarial01/Phase75AuditTest.log` e `TestLogs/Rework25D/Phase75/Adversarial02.log`.
- SCREENSHOT/EVIDÊNCIA: Distance=1.845, ManaBeforeManualReevaluation=100, ExplicitReevaluationCasts=true, ManaAfter=0.
- IMPACTO: cast atrasado até ocorrer outro evento, por exemplo dano, mudança de status ou ataque. A fixture confirma Sobek; outros Specials de alcance requerem a mesma análise.
- STATUS: DETECTADO — NÃO CORRIGIDO.

### DC-BUG-003 — Qualidade geral não atualiza os seletores gráficos dependentes

- SEVERIDADE: 🟢 BAIXO.
- SETOR PROVÁVEL: Setor de Interface e Experiência do Usuário.
- SISTEMA: configurações gráficas.
- AÇÃO / CENÁRIO: abrir Gráficos com qualidade geral Baixa; escolher Alta no seletor geral.
- RESULTADO ESPERADO: os seletores dependentes devem mostrar os níveis realmente aplicados pelo preset.
- RESULTADO ENCONTRADO: o engine aplica Sombras=2 (Alta), mas o seletor mantém índice 0 (Baixa). A captura também mostra Efeitos e Anti-aliasing ainda em Baixa.
- PASSOS PARA REPRODUÇÃO: Configurações → Gráficos → qualidade geral Baixa → fechar/reabrir Gráficos → qualidade geral Alta. Não fechar a tela antes de comparar os campos. Teste automatizado: `-Phase75UIAuditTest`.
- FREQUÊNCIA: 2/2 execuções confirmadas (`UIAudit01.log` e `UIAudit02.log`).
- SEED/RODADA: não aplicável.
- ARQUIVOS/SISTEMAS PROVÁVEIS: `UI/NSSettingsWidget.cpp::HandleOverallQuality` aplica o preset sem atualizar os controles preenchidos por `PopulateGraphicsOptions`.
- LOGS: `TestLogs/Rework25D/Phase75/UIAudit01.log`, cenário `graphics_widgets_follow_overall` (DisplayedShadow=0 ActualShadow=2).
- SCREENSHOT/EVIDÊNCIA: `TestLogs/Rework25D/Phase75/screenshots/Phase75_Settings_Audit01.png`, captura atual inspecionada e mostrada no chat.
- IMPACTO: informação visual incorreta; a alteração gráfica é aplicada. FPS/VSync do screenshot também foram manipulados pelo teste via serviço, portanto essa parte não é contada como bug de interação do usuário.
- STATUS: DETECTADO — NÃO CORRIGIDO.

### DC-BUG-004 — Fratura não acompanha entrada e saída por deslocamento no combate

- SEVERIDADE: 🟡 MÉDIO.
- SETOR PROVÁVEL: Setor de Programação de Gameplay; apoio do Setor de Engenharia e Sistemas.
- SISTEMA: Fratura Dimensional / posição no combate / modificadores.
- AÇÃO / CENÁRIO: empurrão, investida ou salto entre uma casa de Ataque da Fratura e uma casa comum.
- RESULTADO ESPERADO: o bônus pertence à casa; sair remove o bônus e entrar aplica. Contrato em `Phase 7E - Eventos Macro.md`, seção O bônus pertence à casa.
- RESULTADO ENCONTRADO: ao sair, Ataque permanece 11,2 em vez de 10. Ao entrar, permanece 10 em vez de 11,2. O deslocamento visual de uma célula foi confirmado nos seis casos.
- PASSOS PARA REPRODUÇÃO: executar `-Phase75AuditTest -Phase75ExtendedAudit` no mapa canônico. Casa de Ataque em (linha 4, coluna 0), casa comum em (4,1). Aplicar bônus inicial pelo consumidor de produção; iniciar coordenador real; mover uma célula por `ApplyForcedMovement`, `ApplySelfPropelledMovement` ou `ApplyCombatLeapTo`; inspecionar Ataque.
- FREQUÊNCIA: seis casos em todas as seis execuções Extended01–06 (entrada e saída × três deslocamentos).
- SEED: não depende de RNG; casa fixada pela fixture. RODADA: contexto de combate com Fratura ativa, sem sorteio nesta fixture.
- ARQUIVOS/SISTEMAS PROVÁVEIS: `Board/NSBoardGameMode.cpp::ApplyFractureEffectToUnit` consulta GridRow/GridColumn e é chamado na preparação/spawn inicial. `Units/NSBoardUnit.cpp` movimenta VisualRow/VisualColumn em combate; não existe atualização da camada da Fratura para essa mudança.
- LOGS: `TestLogs/Rework25D/Phase75/Extended01.log`, `Extended02.log`, casos `FRACTURE.combat_push`, `combat_charge`, `combat_jump`.
- SCREENSHOT/EVIDÊNCIA: logs registram posição visual, posição de implantação e Ataque antes/depois. Ainda sem screenshot específico da falha.
- IMPACTO: bônus fica associado à implantação inicial durante o combate, contrariando entrada/saída por deslocamento. Preparação tem consumidor separado e passou no ensaio anterior.
- STATUS: DETECTADO — NÃO CORRIGIDO.

### DC-BUG-005 — Telemetria conta Guerreiro morto como sobrevivente

- SEVERIDADE: 🟡 MÉDIO.
- SETOR PROVÁVEL: Setor de Dados e Balanceamento; apoio do Setor de Engenharia e Sistemas.
- SISTEMA: resumo de combate / telemetria local.
- AÇÃO / CENÁRIO: dois Guerreiros registrados; um vivo e outro morto ao construir o resumo.
- RESULTADO ESPERADO: `surviving_warriors=1`.
- RESULTADO ENCONTRADO: `surviving_warriors=2` no JSON efetivamente gravado.
- PASSOS PARA REPRODUÇÃO: `-Phase75AuditTest -Phase75ExtendedAudit`; cenário `TELEMETRY.surviving_warriors_excludes_dead`. A fixture usa `BuildSummary` e `RecordCombatSummary` de produção.
- FREQUÊNCIA: 4/4 reproduções dirigidas, Extended03–06; confirmação adicional pela cadeia de código.
- SEED: não depende de RNG. RODADA: 75 da fixture.
- ARQUIVOS/SISTEMAS PROVÁVEIS: `Combat/NSCombatSummaryComponent.cpp` inclui Guerreiros mortos para preservar sua contribuição; `Telemetry/NSLocalTelemetrySubsystem.cpp::RecordCombatSummary` usa `Summary.Units.Num()` como quantidade de sobreviventes, sem filtrar vida.
- LOGS: `TestLogs/Rework25D/Phase75/Extended03.log`.
- SCREENSHOT/EVIDÊNCIA: `TestLogs/Rework25D/Phase75/TelemetryDeadWarrior01.json`, saída real com dois participantes e `surviving_warriors="2"`.
- IMPACTO: dado incorreto para análise posterior de partidas. Não demonstra erro no ranking/dano da Base, que usam outra contagem.
- STATUS: DETECTADO — NÃO CORRIGIDO.

### DC-BUG-006 — Textos do painel de participantes ultrapassam os espaços em 1280×720

- SEVERIDADE: 🟢 BAIXO.
- SETOR PROVÁVEL: Setor de Interface e Experiência do Usuário.
- SISTEMA: painel esquerdo de participantes / Doutrinas / scouting.
- AÇÃO / CENÁRIO: exibir categorias como RETAGUARDA/VANGUARDA ou o comando VOLTAR PARA MINHA ARENA em 1280×720.
- RESULTADO ESPERADO: texto legível dentro da linha/badge, sem ultrapassar sua área.
- RESULTADO ENCONTRADO: categorias extrapolam o badge e o comando de retorno fica comprimido/cortado na borda direita do painel.
- PASSOS PARA REPRODUÇÃO: executar `-Phase7VisualAudit -Phase7VisualStage=CD_ScoutCombat -ResX=1280 -ResY=720 -windowed -ForceRes`; observar a linha local e badges. `CD_Ghost` também mostra categorias extrapolando.
- FREQUÊNCIA: observado em duas capturas atuais de cenários diferentes; não avaliado em todas as resoluções.
- SEED: Ghost da fixture 90436; scouting não requer seed específica. RODADA: 1.
- ARQUIVOS/SISTEMAS PROVÁVEIS: `UI/Match/NSStandingsWidget.cpp::Refresh`: largura pequena dos badges/estado, tamanho fixo de fonte e ausência de quebra/ajuste.
- LOGS: `Runtime_CD_ScoutCombat.log`, `Runtime_CD_Ghost_Fixture02.log` na pasta Phase75.
- SCREENSHOT/EVIDÊNCIA: `screenshots/CD_ScoutCombat_20260907_102447.png` e `screenshots/CD_Ghost_20260907_103110.png`, sob `TestLogs/Rework25D/Phase75/`; ambas inspecionadas e mostradas no chat.
- IMPACTO: legibilidade/feedback; interações testadas continuam funcionando.
- STATUS: DETECTADO — NÃO CORRIGIDO.

### DC-BUG-007 — Sorteio de cartas do Conselho não é reproduzível entre processos

- SEVERIDADE: 🟡 MÉDIO.
- SETOR PROVÁVEL: Setor de Engenharia e Sistemas; apoio do Setor de Programação de Gameplay.
- SISTEMA: RNG / Escolha de Arsenal e Requisição Militar.
- AÇÃO / CENÁRIO: aplicar a mesma recompensa ao mesmo participante, facção, rodada e seed, em dois processos independentes.
- RESULTADO ESPERADO: o mesmo conjunto ordenado de cartas para os mesmos dados de entrada.
- RESULTADO ENCONTRADO: o conjunto muda. `ApplyStrategicEffect::BuildWarriorChoices` deriva o sorteio de `GetTypeHash(SourceId)`, sendo `SourceId` um FName. Esse hash usa índice interno da tabela de nomes, não uma identidade textual estável entre processos.
- PASSOS PARA REPRODUÇÃO: executar duas vezes `-Phase75AuditTest -Phase75ExtendedAudit`; comparar `RNG.actual_arsenal_offer` dos logs. A fixture chama o consumidor real, sem combate ou relógio entre a criação e a coleta da oferta.
- FREQUÊNCIA: divergência no par de processos Extended04/05; também observada no par de partidas completas Determinism_90421_A/B. Não depende de mudança deliberada nas regras.
- SEED: 90421. Fixture: jogador 0, Terras do Faraó, rodada 1. Partida completa: Escolha de Arsenal do jogador 2 na rodada 4.
- EVIDÊNCIA: Extended04: hash `2460195706`, cartas `pharaoh_bastet_assassin,pharaoh_embalmer,pharaoh_heka_priest`; Extended05: hash `2460851077`, cartas `pharaoh_bastet_assassin,pharaoh_heka_priest,pharaoh_horus_eye`. CRC textual igual `989145087` nos dois processos.
- ARQUIVO/SISTEMA PROVÁVEL: `Board/NSBoardGameMode.cpp:2281`; implementação de GetTypeHash(FName) verificada no `NameTypes.h` da instalação local UE 5.7.
- LOGS: `Extended04.log`, `Extended05.log`, `Determinism_90421_A.log`, `Determinism_90421_B.log` e respectivos JSONs, sob `TestLogs/Rework25D/Phase75/`.
- SCREENSHOT: não aplicável ao hash; evidência principal são as ofertas reais e os logs/JSONs.
- IMPACTO: quebra reprodução de ofertas/recompensas e pode mudar decisões e duração da partida. As partidas completas repetidas terminaram em 35/32 rodadas; não foi demonstrado que este seja o único fator de variação temporal.
- STATUS: DETECTADO — NÃO CORRIGIDO.

## Cobertura e evidências

Primeira bateria atual: 12/12 processos terminaram com exit 0 e marcador específico de sucesso, sem timeout ou fatal/assert/ensure. Logs em `TestLogs/Rework25D/Phase75/Baseline/`, resumo em `results.json`.

| Suíte | Verificações informadas | Resultado |
|---|---:|---|
| Phase7ABTest | 74 | PASS |
| Phase7CDTest | 1151 | PASS |
| Phase7EFTest | 131 | PASS |
| Phase7GHTest | 17 do fluxo + configurações | PASS |
| PowerfulFamilyV2Test | 222 | PASS |
| RoundTableV2Test | 218 | PASS |
| SteamV2Test | 207 | PASS |
| PharaohV2Test | 272 | PASS |
| Phase6CManaTest | 32 | PASS |
| Phase6CIntegrationTest | 47 | PASS |
| Phase4BoardSpatialInteractionTest | mapa, 40 células, bounds, seleção e formação | PASS |
| Phase5CombatCoreTest | targeting, dano, status, bounds e eventos | PASS |
| CouncilConsumerTest | 66; vinte recompensas, consumo, fallback e reset | PASS |
| FractureRuntimeTest | 25; oito bônus, casas, preparação, Igualdade, Ghost e reset | PASS |
| BotStrategyTest | 115; estratégias, privacidade e seleções canônicas | PASS |
| BotParityTest | sete bots, mão, Gold, Base, merge, venda e limites | PASS |

As contagens de verificações internas não equivalem a cenários independentes. As suítes de base são complementadas pelos ensaios de runtime, repetição e combinações registrados abaixo.

`Adversarial02.log`: 320 verificações, 318 PASS e 2 FAIL (os dois bugs acima). Cada um dos 40 Guerreiros executou spawn real, targeting, ataque básico, ganho de Mana, confirmação do Special, morte e reset. Inclui 20 repetições de morte por DoT com limpeza do array, 12 casos de bounds (push/charge/jump nos quatro sentidos), Invisibilidade × Taunt × lock e limite de cura.

O primeiro ensaio do Contabile falhou por ausência do serviço de Fortuna na fixture. A preparação foi ajustada apenas no código de teste e o caso passou. Esse falso positivo não entrou no catálogo. Builds `Build_AuditTests.log`, `Build_AuditFixture.log` e `Build_ReplayUIAudit.log`: Succeeded.

### Reinícios consecutivos e interface — execução atual

`ReplayCycles01.log`: três partidas completas, cada uma com 34 rodadas, seguidas de três reinícios via botão real de Jogar Novamente, no mesmo processo. Cada partida passou por Conselho 4/20, aviso/ativação de Fratura 10/11, Ghost, eliminação, espectador e resultado. As verificações confirmaram ranking 1–8, sete eliminações, campeão único e nova seleção sem facção automática, Gold inicial 10 e nova sessão de telemetria.

| Reinício | Atores no novo mundo | Widgets principais | Memória física do processo (MB) |
|---|---:|---:|---:|
| 1 | 21 | 1 | 2185,29 |
| 2 | 21 | 1 | 2186,05 |
| 3 | 21 | 1 | 2184,25 |

Sem acumulação observada nesta amostra; não é prova de ausência de vazamento de longa duração. Tempos acelerados exclusivamente pelo modo de teste. Seed solicitada 90421. Seis screenshots atuais em `TestLogs/Rework25D/Phase75/screenshots/Phase75_Replay_*`; seleção do primeiro reinício inspecionada e apresentada no chat.

`UIAudit01.log`: 36 verificações, 35 PASS e 1 FAIL (DC-BUG-003). Trinta aberturas/fechamentos alternando Áudio/Gráficos/Idioma mantiveram 42 elementos na árvore interna. Botões de idioma e persistência de três volumes, FPS e VSync passaram. Preferências originais restauradas, confirmado pelo marcador `PHASE75_UI_PREFERENCES_RESTORED`. A automação aciona callbacks/controles reais; isso não substitui teste físico de mouse/teclado.

## Ensaios complementares e limitações

### Ghost, scouting e combinações adicionais

- `Runtime_CD_Reveal.log`: oculto antes dos cinco segundos; uma única revelação a 4,85 s e edição ainda permitida.
- `Runtime_CD_ScoutPreparation.log` e `Runtime_CD_ScoutCombat.log`: troca/retorno em preparação e combate, atores locais preservados, combate próprio movimentando durante observação e somente leitura.
- `Runtime_ScoutRepeat30.log`: trinta trocas/retornos adicionais, registro de atores de preview limpo após cada retorno; screenshot atual arquivado.
- `Runtime_CD_Ghost_Fixture02.log`: oito clones com IDs próprios, oito participantes reais e quatro confrontos; Ghost corretamente apresentado.
- `Runtime_CD_GhostWins.log` e `Runtime_CD_GhostRealWins.log`: caminhos reais de resolução aplicados ao confronto Ghost isolado. Na derrota do humano, Vida 100→72; na vitória, permanece 100. Origem mantém Vida 100, Gold 1, streak e resultado próprios. A fixture força um lado derrotado; não é uma partida normal completa.
- `Runtime_CD_Champion.log`: último sobrevivente encerra a partida na rodada 4 antes do Conselho; tentativa de nova rodada rejeitada.
- `Extended03.log`: 27 checks, 20 PASS e 7 FAIL (seis casos do DC-BUG-004 e um do DC-BUG-005). Cinco checks adicionais de Ghost+summons passaram: robôs com owner 1097, Mana original preservada em 35, Gold original 37, Pressão e revisão originais intactas após dano/mortes no Ghost; eventos do Ghost devidamente identificados.
- Falha inicial de `Runtime_CD_Ghost.log` era da fixture: solicitava lock com 120 s restantes, enquanto a fronteira autoritativa de revelação só aceita ≤5 s. A fixture foi ajustada para chegar a 0 s, e o caso passou. Nenhuma regra de produção foi alterada.

`Extended02.log`: 21 verificações, 15 PASS e 6 FAIL correspondentes ao único DC-BUG-004. Passaram Stun com 100 Mana e cast após expiração; Blind + Special sem estado inválido (sem inventar regra de precisão ainda provisória); execução contra 5000 de Shield; alvo invisível que morre antes do salto; morte do caster com Mana cheia; robôs continuando a atacar após a morte do Mecânico; exclusão dos summons da contagem de roster e cleanup. Builds `Build_ExtendedAudit.log` e `Build_ExtendedFixture.log`: Succeeded.

No primeiro ensaio dos summons, o alvo genérico podia contra-atacar com seu Special de teste, matando um robô legitimamente. A segunda execução desabilitou apenas a Mana desse alvo da fixture para isolar a morte do invocador. Os dois checks passaram; não foram catalogados como bug.

- Variação da mesma seed reproduzida: 35/32 rodadas; DC-BUG-007 confirmado no sorteio real de cartas. Pareamento, Doutrinas e Fratura mantêm repetição sob o mesmo estado de entrada nas suítes isoladas. Não é garantia de determinismo de uma simulação inteira com delta variável.

### Retorno ao menu, variedade de seeds e lifecycle

- `Exit_90421.log`: saída após eliminação retorna ao menu real, com posição 8 preservada.
- `Menu_1729.log`: 32 rodadas, campeão jogador 7; resultado → menu aprovado.
- `Determinism_90421_A/B.log`: 35/32 rodadas, campeão jogador 8 nos dois casos. Telemetria normalizada (somente tempo retirado) diverge primeiro no evento 73, ações do bot na rodada 5. O log registra carta de Arsenal diferente já no Conselho I.
- `Variety_104729.log`: 27 rodadas, campeão jogador 4; resultado/espectador aprovados. Processo: 34,14 s e pico amostrado de 2412,7 MB. Tempos não são duração normal de partida: a automação acelera as fases.
- `RemainingCoverage01/Phase4LifecycleTest.log`: implantar → mover → mover → fundir → vender → implantar → combate com Tick → preparação. Contagens inicial/final: cinco atores, 90 componentes, cinco entradas de tabuleiro/coordenador/apresentação, zero órfãos; pico sete atores/126 componentes. Observadores removidos após o teste.
- `RemainingCoverage01/WarCouncilFlowTest.log`: Conselhos 4/20, dois timeouts locais reais bem-sucedidos, prêmios persistidos para os oito vivos, volta à preparação 21; sem Mercado legado. O modo de teste limita o dano da Base para manter os participantes até o segundo evento.
- `RemainingCoverage01/FusionMergeRulesTest.log` e `ArchitectureSeparationTest.log`: aprovados. `BaseEconomyRules01.log`: NV1–NV5, venda da mão sem renda indevida, venda inválida sem mutação e merge sem Gold revertido.
- `AdversarialFinal.log`: 318/320 PASS, somente os dois bugs conhecidos DC-BUG-001/002. Build `Build_StrategyCoverage.log` aprovado.
- Execução `RemainingCoverage01/BaseEconomyTest.log` descartada da cobertura: flag inexistente fornecida ao launcher; processo de auditoria encerrado e repetido com `BaseEconomyRulesTest`. Não foi bug ou crash do produto.

### Última revisão instrumentada

`Build_FinalCoverage.log`: Succeeded. `Extended06.log`: 46 verificações, 39 PASS e sete FAIL, exclusivamente seis reproduções de DC-BUG-004 e uma de DC-BUG-005. As falhas foram mantidas como evidência, não neutralizadas para obter build/testes verdes.

Os 14 consumidores de Doutrinas passaram por escolha real, persistência e rejeição de duplicação. Nove Doutrinas tiveram o consumidor de atributos/Shield/Mana exercitado em unidade real; cinco tiveram seus parâmetros estratégicos validados (renda, desconto, raridade e dois modificadores de Base), complementados por AB, BotStrategy e CouncilConsumer. Condições positivas/negativas de formação são cobertas pelos testes anteriores de estratégia; não se alega esgotar todas as formações possíveis.

O ensaio inicial de Dividir e Conquistar colocava aliados adjacentes, onde não existe casa vazia e o bônus é zero. A fixture foi ajustada para uma casa vazia; o consumidor passou sem alteração no produto. Não foi catalogado como bug.

Três checks adicionais do Conselho passaram: participante eliminado/opção inválida não consomem prêmio; Conselho II cria dez opções livres, incluindo seis reaparecidas; reset elimina pool, histórico de escolhas e jogador atual. A oferta de Arsenal voltou a variar com hash de FName diferente, reforçando DC-BUG-007.

## Matriz final de cobertura

Todos os caminhos abaixo foram auditados, inclusive os que terminaram com bugs detectados. Isso não certifica ausência de defeitos fora da amostra.

| Área | Evidência atual principal | Resultado da auditoria |
|---|---|---|
| Estrutura / lifecycle | inspeção de arrays, delegates, timers; Phase4LifecycleTest; ArchitectureSeparationTest | sem novo defeito estrutural além dos bugs registrados |
| Inicialização / estados | AB, GH, ReplayCycles01 | menu, seleção, seed, oito participantes e transições verificados |
| Economia / cards / merge / Base | AB, BaseEconomyRules01, FusionMergeRulesTest, BotParity | renda/streak, NV4, pagamento, rollback e NV1–NV5 aprovados |
| Mana / poderes | Phase6CIntegration, suítes das quatro facções, AdversarialFinal | DC-BUG-002; demais checks dirigidos aprovados |
| 40 Guerreiros | AdversarialFinal + quatro suítes V2 | sete checks por Guerreiro; combinações abaixo |
| 14 Doutrinas | EF, BotStrategy, Extended06 | catálogo, seleção, consumidores, formação e reset verificados |
| Conselho | EF, CouncilConsumer, WarCouncilFlow, Extended06 | timeout, 20 recompensas, reaparecimento e cleanup; DC-BUG-007 |
| Fratura | EF, FractureRuntime, Extended06 | oito bônus, três casas, exclusões, poderes, Ghost e reset; DC-BUG-004 |
| Pareamento / revelação / scouting | CD, sete estágios visuais, ScoutRepeat30 | ocultação/revelação e somente leitura aprovados; DC-BUG-006 visual |
| Ghost | CD, BotStrategy, GhostWins/RealWins, Extended06 | IDs, poderes, Mana, Gold, summons e fonte isolados na amostra |
| Combate / Base / ranking | CD, Phase5CombatCore, Champion, sete partidas completas | sobreviventes, dano, desempates e ranking; DC-BUG-001/002/004 no combate |
| Bots | BotParity, BotStrategy, partidas completas | limites de informação e ações dirigidas aprovados; DC-BUG-007 afeta ofertas |
| Menu / configurações | UIAudit01/02, Exit_90421, Menu_1729 | navegação, persistência e repetição; DC-BUG-003 |
| Eliminação / espectador / resultado | GH, Replay, Exit/Menu/Spectator | botões/caminhos reais, ações bloqueadas e ranking; DC-BUG-005 na telemetria |
| Jogar Novamente / reset | ReplayCycles01 | três partidas/reinícios no mesmo processo, estado e contagens restaurados |
| Combinações | AdversarialFinal, Extended06, FractureRuntime, BotStrategy | status/alvo, execução/Shield, morte/Mana, deslocamento, summons e Ghost |
| Determinismo | CD/EF/BotParity, partidas A/B, Extended04/05 | RNG isolado repetível; oferta estratégica entre processos diverge (DC-BUG-007) |
| Stress básico | três seeds, três replays, 30 scoutings, 60 ciclos de configurações, lifecycle | sem crash/hang ou crescimento persistente nas amostras medidas |
| Catálogo / priorização | DC-BUG-001–007 | sete registros reproduzidos, classificados e não corrigidos |
| Build / runtime / escopo | Build_FinalCoverage, Extended06, baseline SHA256, diff | revisão compilada e executada; alterações de auditoria identificadas |

### Contagem e esforço

- 35 modalidades: 21 suítes preexistentes de regressão, três suítes novas, sete estágios visuais CD e quatro caminhos E2E (Replay, Exit, Menu, Spectator). Repetições não aumentam essa contagem.
- Sete partidas completas: três no processo Replay, uma Menu com seed 1729, duas Spectator com 90421 e uma Spectator com 104729. O caminho Exit encerra após eliminação; WarCouncilFlow encerra na preparação 21, portanto não contam como partidas completas.
- 48 logs de processos/runtime, incluindo tentativas inválidas expressamente descartadas acima; 17 screenshots atuais arquivados. Não são 48 execuções aprovadas.
- Janela dos registros: 06/09/2026 23:49 a 07/09/2026 10:53, horário local. Inclui retomadas/intervalos; tempo humano/ativo contínuo não foi medido.
- Sem fatal, assert, ensure ou exceção não tratada encontrados nos logs atuais. As falhas de expectativas listadas no catálogo permanecem presentes.

### Evidências visuais finais organizadas

Arquivos em `TestLogs/Rework25D/Phase75/screenshots/`, todos produzidos durante esta auditoria:

| Marco | Captura | Inspeção |
|---|---|---|
| Nova seleção após reinício | [Seleção](../../../TestLogs/Rework25D/Phase75/screenshots/Phase75_Replay_Selection_01.png) | quatro facções, nova escolha; apresentada no chat |
| Configurações | [Configurações](../../../TestLogs/Rework25D/Phase75/screenshots/Phase75_Settings_Audit01.png) | qualidade geral/sombras divergentes, DC-BUG-003; apresentada no chat |
| Scouting em combate | [Scouting](../../../TestLogs/Rework25D/Phase75/screenshots/CD_ScoutCombat_20260907_102447.png) | somente leitura e texto excedendo painel, DC-BUG-006; apresentada no chat |
| Ghost | [Ghost](../../../TestLogs/Rework25D/Phase75/screenshots/CD_Ghost_20260907_103110.png) | identificação Cópia de combate correta; apresentada no chat |
| Resultado completo | [Resultado 104729](../../../TestLogs/Rework25D/Phase75/screenshots/Result_104729.png) | 27 rodadas, campeão jogador 4 e ranking completo; apresentada no chat |
| Resultado → menu | [Resultado 1729](../../../TestLogs/Rework25D/Phase75/screenshots/Result_1729.png) | captura arquivada; transição comprovada por Menu_1729.log |

O histórico de eliminações aparece pequeno em 1280×720; merece revisão de legibilidade posterior. Não foi confundido com um erro de resultado ou contado como novo bug confirmado.

## Limitações e encaminhamento

- Runtime Windows Development/UnrealEditor no mapa canônico; nenhum novo instalador/Shipping foi empacotado ou certificado nesta auditoria.
- Partidas completas usam automação com fases aceleradas. Não validam duração/balanceamento de uma partida em ritmo normal, nem excluem toda dependência de delta variável.
- Interação automatizada usa os controles/callbacks reais e caminhos de jogo; não cobre sistematicamente mouse físico, teclado, gamepad, todas as resoluções ou acessibilidade. Screenshots principais: 1280×720.
- Persistência de valores de áudio foi validada; os ensaios `-NoSound` não certificam qualidade sonora/mixagem. As preferências originais foram restauradas após os dois ensaios de configurações.
- Stress limitado às repetições documentadas; não equivale a teste prolongado, diagnóstico de vazamento com profiler ou teste de máquinas diferentes.
- Cobertura de combinações é dirigida, não o produto cartesiano de todas as unidades/níveis/status/efeitos. Blind não recebeu uma regra de acerto inventada para preencher a auditoria.
- Sem bug adicional encontrado nos casos de economia/merge/Base, isolamento do Ghost, Doutrinas, reinício e ranking; isso não garante ausência em entradas não testadas.
- Maiores riscos: dano periódico em delta longo, auto-cast ao alcançar alvo, bônus de casa durante deslocamento, RNG de recompensas e telemetria de sobreviventes.

Prioridade recomendada para a Fase 8: DC-BUG-001/002/004 (correção do combate), DC-BUG-007 (reprodução por seed), DC-BUG-005 (dados), DC-BUG-003/006 (interface). A ordem é recomendação de triagem, sem implementação autorizada nesta fase.

## Arquivos e estado do repositório

- Branch `rework-2_5d`; HEAD `de928f1`; nenhum commit/push/reset realizado.
- Criados nesta auditoria: `Tests/NSPhase75AuditTestSuite.h/.cpp`, `Tests/NSPhase75UIAudit.cpp`, `Scripts/run_phase75_audit.ps1`, este catálogo, TODO da Fase 7.5 e evidências em `TestLogs/Rework25D/Phase75/`.
- Ajustes de instrumentação nos arquivos preexistentes: `NSPrototypeTestRunner.cpp` (despacho), `NSBoardGameMode.h` (friend da fixture), `NSBoardGameMode.cpp` (repetição sob flag de auditoria), `NSBoardGameModePhase7Audit.cpp` (scouting repetido/estado de preparação da fixture) e `NSBoardGameModePhase7GHAudit.cpp` (três replays/contagens). Não são correções dos bugs do catálogo.
- `AGENTS.md` mantém o fluxo operacional com TODO como painel único. A remoção já existente de `.codex/PROGRESS.md` foi preservada; não se recriou infraestrutura antiga nem se removeu arquivo material nesta retomada.
- Comparação SHA256 de 212 arquivos de Source/Config/Data com o baseline desta fase: somente os cinco arquivos preexistentes de instrumentação acima mudaram; arquivos novos são contabilizados separadamente. Dados de balanceamento/configuração permaneceram iguais ao baseline auditado.
- Worktree global já acumulava alterações da Fase 7: 76 arquivos rastreados modificados, uma remoção preexistente e 337 arquivos não rastreados. `git diff --stat` global: 77 arquivos, +7041/−1125; não atribuir esse diff inteiro à auditoria.
- Nenhum arquivo do projeto sistema ERP foi alterado.

## Próxima etapa

Catálogo pronto para a Fase 8 — Correção e Estabilização, mediante autorização de Smuri Nex. O término da auditoria não declara a build livre de bugs. Não é necessário refazer o playtest manual para receber este catálogo; validações manuais das correções devem acompanhar a fase seguinte.
