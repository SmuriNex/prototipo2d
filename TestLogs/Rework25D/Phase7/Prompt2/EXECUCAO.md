# Fase 7 — Prompt 2/4 — Relatório técnico

Estado: **7C + 7D IMPLEMENTADAS TECNICAMENTE — AGUARDANDO TESTE MANUAL DO USUÁRIO**.

Data: 05/09/2026, horário de São Paulo (logs Unreal após 21h usam data UTC 06/09). Escopo restrito ao Prompt 2/4. **7E–7H permanecem pendentes; a Fase 7 inteira não está concluída.**

## Setores, responsabilidade e integração

Coordenação e integração: Setor de Direção e Produção.

| Setor ativo | Responsabilidade nesta entrega |
| --- | --- |
| Setor de Engenharia e Sistemas | pareamento/histórico, determinismo, snapshots, identidades, ciclo de vida e estados |
| Setor de Programação de Gameplay | Ghost, resultados, dano, economia de resolução, eliminações e ranking |
| Setor de Inteligência Artificial e Simulação | compatibilidade dos bots com pares reais/Ghost, sem implementar toda a 7F |
| Setor de Interface e Experiência do Usuário | revelação, scouting, permissões, ranking e feedback de fim lógico |
| Setor de Qualidade e Testes | suítes, regressões, runtime, capturas e revisão independente |
| Setor de Ferramentas, Build e Lançamento | compilação, automação e evidências |

Astra preservou as entregas parciais e assumiu integração/testes quando os primeiros agentes ficaram indisponíveis. Uma revisão independente **somente leitura** foi concluída posteriormente, sem achado bloqueante confirmado; o revisor não executou build, testes ou screenshots. A execução desses testes e a inspeção das imagens foram realizadas pelo Astra. Comunicação e limitações estão em `.codex/HANDOFFS.md`, registros 001–011; consulta de design 007 continua aberta.

## Checklist técnico

- [x] Pareamento autoritativo: 8/6/4/2 vivos sem Ghost; 7/5/3 com um Ghost; cada vivo participa uma vez como jogador real.
- [x] Histórico, redução de rematch quando possível, relaxamento inevitável e mesma seed/estado gerando o mesmo pareamento.
- [x] Fonte do Ghost viva, diferente do destinatário e diversificada por histórico.
- [x] Adversário oculto antes de 5 s; revelação única; ainda editável na janela; bloqueado em 0 s.
- [x] Scouting na Preparação e ao vivo no Combate; troca de alvo, retorno e saída ao travar.
- [x] Mão privada não apresentada; ações de compra/venda/movimento bloqueadas durante observação.
- [x] Própria batalha continua: atores preservados e movimento confirmado enquanto outra luta é observada.
- [x] Ghost por snapshot, GUIDs/seleções remapeados, carteira e poderes isolados, sem participante real extra.
- [x] Vitória do Ghost causa dano ao real; derrota não causa dano à Base da cópia/fonte.
- [x] Fonte preservada em testes de mutação de Mana, Pressão, Eternidade, Igualdade/Fortuna e resolução econômica.
- [x] Base inicial 100; dano centralizado `4 + diferença × 3`; NV4 conta como 1.
- [x] Nenhum multiplicador defensivo; raridade/nível/preço não participam do cálculo.
- [x] Quantidade primeiro, HP restante como desempate; diferença continua 0 no desempate por HP; empate total causa 0 dano.
- [x] Clamp/overkill, eliminação, exclusão de pareamento/scouting/decisões e histórico preservado.
- [x] Ranking por ordem explícita; vivos de mesma Vida compartilham posição.
- [x] Último vivo encerra; campeão na rodada 4 impede Conselho e nova Preparação.
- [x] Build, suíte específica, regressões, quatro fluxos renderizados e inspeção visual.
- [x] Documentação canônica e infraestrutura permanente de comunicação atualizadas.
- [ ] Aprovação manual do usuário.
- [ ] Desempate simultâneo definitivo pelo Setor de Design de Jogos (não bloqueia a política técnica provisória autorizada).

## Implementação e decisões importantes

`NSMatchPairingComponent` substitui pareamento ligado à apresentação. A busca considera todos os vivos e minimiza rematches; a política exata de diversidade continua técnica provisória. O histórico é gravado sem manter referências invalidáveis após crescimento do array.

O runtime normal mantém até quatro confrontos reais com coordenadores, unidades, Mana e eventos próprios. Scouting muda a apresentação/colisão, não o estado da rodada. A Preparação usa cópias públicas; Combate apresenta os atores do confronto selecionado. O resultado de cada luta é capturado **antes** de remover modificadores/atores; encerrar uma luta não encerra os poderes das outras.

Ghost usa identidade reservada a partir de 1000, cópia por valor, remapeamento de GUIDs e carteira isolada. A mão e coleções privadas são retiradas da cópia de apresentação. Eventos/summons pertencem ao contexto correto. A fonte ainda disputa seu próprio confronto real: efeitos legítimos dessa luta não são confundidos com vazamento da cópia. Telemetria distingue resultado real/Ghost e empate, sem criar um nono participante real.

`NSMatchResolutionComponent` centraliza resultado/dano. Tuning em `MeuProjeto/Content/Data/Balance/gameplay_balance.json`: Vida 100, fixo 4, fator 3, tolerância de HP 0,01. Empate em quantidade desfeito por HP causa 4; empate total causa 0.

Eliminações registram vítima, eliminador, rodada, lote e ordinal. Dentro do mesmo lote, o índice crescente é somente **PROVISIONAL / DESIGN PENDING**, com marca explícita; não é regra definitiva de desempate. Campeão precede marcos estratégicos e bloqueia nova rodada. Tela final completa, espectador e Jogar Novamente continuam na 7G.

Nome da cópia configurável em `DefaultGame.ini → DimensionalCollision.Presentation → GhostDisplayName`; atual: `CÓPIA DE COMBATE`.

## Build e testes

Projeto: `D:\NexStudio\projetos\prototipo2d\MeuProjeto\MeuProjeto.uproject`.

Mapa usado: `/Game/Core/L_Board25D_Prototype`. Não foi usado o mapa legado como validação principal.

Build: `Build.bat MeuProjetoEditor Win64 Development D:\NexStudio\projetos\prototipo2d\MeuProjeto\MeuProjeto.uproject -WaitMutex -NoUBA -MaxParallelActions=1`.

| Validação | Resultado | Evidência |
| --- | --- | --- |
| Gate anterior 7A/7B | 74 verificações aprovadas | [gate](gate/Phase7ABGate.log) |
| Build de integração | aprovada, 66 ações | [build](BuildIntegration_pass.log) |
| Build final após correções de interface | aprovada, 18,60 s | [build final](BuildCompletion_pass.log) |
| Suíte 7C/7D ampliada | **1.151 verificações, zero falhas** | [suíte](Phase7CDExpandedTest.log) |
| Regressão 7A/7B | 74 aprovadas | [log](Regression_Phase7ABTest.log) |
| Integração 6C | 47 aprovadas | [log](Regression_Phase6CIntegrationTest.log) |
| Poderosa Família V2 | 222 aprovadas | [log](Regression_PowerfulFamilyV2Test.log) |
| Távola Redonda V2 | 218 aprovadas | [log](Regression_RoundTableV2Test.log) |
| Era do Vapor V2 | 207 aprovadas | [log](Regression_SteamV2Test.log) |
| Terras do Faraó V2 / roster global | 272; 40 básicos e 40 especiais | [log](Regression_PharaohV2Test.log) |
| Combate da Fase 5 | aprovado | [log](Regression_Phase5CombatCoreTest.log) |
| Interação espacial renderizada | 40/40 células; projeção, seleção, ocupação e formação aprovadas | [log](Rendered_Phase4BoardSpatialInteractionTest.log) |
| Fluxo renderizado — Terras do Faraó | aprovado | [log](Rendered_FactionE2ETest.log) |
| Fluxo renderizado — Poderosa Família | aprovado | [log](Rendered_FactionE2E_PowerfulFamily.log) |
| Fluxo renderizado — Távola Redonda | aprovado | [log](Rendered_FactionE2E_RoundTable.log) |
| Fluxo renderizado — Era do Vapor | aprovado | [log](Rendered_FactionE2E_Steam.log) |

As quatro suítes de facção cobrem Mana/especiais, status, morte, summons quando existentes e cleanup. Os quatro fluxos renderizados cobrem seleção, Doutrina, Preparação, implantação, fusão, reposicionamento, inspeção, tick/dano e resolução. O cenário prepara uma dupla de cartas para assegurar cobertura e antecipa a resolução depois de confirmar combate; **não equivale a uma partida natural completa até o campeão**.

A suíte 7C/7D testa componentes, vinte seeds e de 2 a 8 vivos, histórico/commit, dano, ranking e poderes com atores reais NV4. Ela não instancia o GameMode; os cenários de runtime abaixo complementam essa limitação.

Comando-base das suítes: `UnrealEditor.exe <projeto> /Game/Core/L_Board25D_Prototype -game -unattended -nosplash -nop4 -Phase7CDTest -nullrhi -abslog=<log>`. Substituir a flag pelo teste correspondente. Para interação/fluxo visual, retirar `-nullrhi` e usar `-windowed -ResX=1600 -ResY=900`; fluxo de facção usa `-FactionE2ETest -TestDeck=Pharaoh|PowerfulFamily|RoundTable|Steam`.

## Evidências visuais finais da execução

Imagens capturadas nesta execução, inspecionadas e apresentadas durante o trabalho. As capturas anteriores com problemas foram preservadas como histórico, **não** usadas como aprovação final. Horários nos nomes são locais.

| Marco e captura aprovada | O que foi validado / observado | Problemas e tratamento | Log |
| --- | --- | --- | --- |
| [A — antes da revelação](screenshots/CD_BeforeReveal_20260905_224953.png) | adversário oculto, Preparação editável | aviso sobrepunha Standings na primeira captura; corrigido/recapturado | [A](CD_BeforeReveal_verified.log) |
| [B — últimos 5 s](screenshots/CD_Reveal_20260905_225008.png) | evento único, 4,85 s e edição permitida; retry sem duplicar | sem novo bloqueio observado | [B](CD_Reveal_verified.log) |
| [C — scouting na Preparação](screenshots/CD_ScoutPreparation_20260905_225022.png) | troca/retorno, mão escondida, somente leitura, atores próprios preservados | sem novo bloqueio observado | [C](CD_ScoutPreparation_verified.log) |
| [D — scouting no Combate](screenshots/CD_ScoutCombat_20260905_225355.png) | quatro lutas reais, própria movimentação continua, retorno funcional | mensagem antiga de Preparação corrigida para Combate e recapturada | [D](CD_ScoutCombat_final.log) |
| [E — sete vivos / Ghost](screenshots/CD_Ghost_20260905_225409.png) | sete clones, GUIDs distintos, oito registros reais, quatro confrontos | nome excedia cabeçalho; ajustado e recapturado | [E](CD_Ghost_final.log) |
| [F — após eliminação](screenshots/CD_Ranking_20260905_225104.png) | Base zero, primeiro eliminado em 8º, fora do pareamento/scouting | sem novo bloqueio observado | [F](CD_Ranking_verified.log) |
| [Campeão na rodada 4](screenshots/CD_Champion_20260905_225943.png) | um vivo, campeão, sem Conselho e nova rodada rejeitada | rodapé ainda pedia próxima Preparação; corrigido e recapturado | [campeão](CD_Champion_acceptance.log) |
| [Ghost vence](screenshots/CD_GhostWins_20260905_225914.png) | real perde 25 HP; fonte mantém 100 HP, Gold e estado econômico | resolução do Ghost isolada na fixture; fonte tem luta real separada | [vitória da cópia](CD_GhostWins_acceptance.log) |
| [Ghost perde](screenshots/CD_GhostLoses_20260905_225930.png) | vitória do real; Base da fonte intacta | mesmo limite da fixture anterior | [derrota da cópia](CD_GhostLoses_acceptance.log) |

Reprodução dos marcos: `-Phase7VisualAudit -Phase7VisualStage=CD_BeforeReveal|CD_Reveal|CD_ScoutPreparation|CD_ScoutCombat|CD_Ghost|CD_Ranking|CD_Champion|CD_GhostWins|CD_GhostLoses`, com renderização habilitada. Rodar um estágio por processo.

Fixtures ajustam tempo/seed/eliminações para alcançar estados específicos, usando caminhos de produção para pareamento, apresentação, combate e resolução. Nos testes de vitória/derrota da cópia, somente o resultado Ghost é aplicado ao ranking/economia para distinguir seus efeitos do confronto real da fonte. Esses controles não são requisitos do jogador normal.

## Falhas intermediárias preservadas

- [Primeira build reprovada](BuildIntegration_failed_unity.log): colisões de helpers locais devido ao agrupamento de arquivos e exportação inválida de armazenamento thread-local. Corrigidas com compilação por arquivo (`bUseUnity = false`) e escopo interno ao módulo; builds posteriores aprovadas.
- [Interação sem renderização](Regression_Phase4BoardSpatialInteractionTest.log) e [fluxo Faraó sem renderização](FactionE2E_Pharaoh.log): reprovaram por falta de viewport/painel de inspeção. Reexecutados com janela real e aprovados; não ocultados como se a primeira execução tivesse passado.
- Exit code 0 do executável não foi usado sozinho como sucesso: conferidos os marcadores finais `*_TEST_SUCCESS` e ausência de falha na execução correspondente.
- Sobreposição do aviso, corte do nome e mensagens incompatíveis com Combate/fim foram corrigidos, compilados e recapturados antes do aceite.
- Texto pequeno nas cartas em 1600×900 permanece como pendência de legibilidade no `TODO.md`. Primitives e arte de cartas existente foram preservados; não houve produção artística nova.

## Arquivos alterados e Git

Branch: `rework-2_5d`. HEAD: `de928f1`. Worktree com alterações não commitadas; **nenhum commit, reset ou descarte realizado**. Edições preexistentes do usuário em `AGENTS.md` e `TODO.md` foram preservadas. Nenhum arquivo material removido.

Novos arquivos de implementação:

- `Board/NSBoardGameModeMatchCombat.cpp`, `Board/NSBoardGameModePhase7Audit.cpp`;
- `Match/NSMatchPairingComponent.h/.cpp`, `Match/NSMatchResolutionComponent.h/.cpp`;
- `Tests/NSPhase7CDTestSuite.h/.cpp`.

Arquivos modificados sob `MeuProjeto/Source/MeuProjeto/`:

- `Board/NSBoardGameMode.h/.cpp`, `NSBoardHUD.cpp`, `NSBoardPlayerController.cpp`;
- `Cards/NSCardActionComponent.h/.cpp`, `NSCardCatalogSubsystem.cpp`, `NSCardTypes.h`;
- `Combat/NSCombatCoordinatorComponent.h/.cpp`;
- `Core/NSMatchGameState.h/.cpp`, `NSMatchTypes.h`;
- `GameplayV2/NSGameplayV2CoordinatorComponent.h/.cpp`, `NSManaComponent.cpp`, `PowerfulFamily/NSPowerfulFamilySpecialStrategies.cpp`;
- `Interaction/NSBoardInteractionComponent.cpp`, `Match/NSMatchFlowComponent.cpp`;
- `Telemetry/NSLocalTelemetrySubsystem.h/.cpp`, `Tests/NSPrototypeTestRunner.cpp`;
- `UI/Match/NSMatchTopBarWidget.h/.cpp`, `NSStandingsWidget.cpp`, `UI/NSBoardHUDWidget.cpp`, `UI/NSSynergyPanelWidget.cpp`;
- `Units/NSBoardUnit.cpp`, `Visual/NSBoardArenaActor.cpp`, `NSVisualEffectSubsystem.h/.cpp`;
- `MeuProjeto.Build.cs`.

Configuração: `MeuProjeto/Config/DefaultGame.ini` e `MeuProjeto/Content/Data/Balance/gameplay_balance.json`.

Documentação: notas 7C/7D, Overview, avisos atuais de 7A/7B, página central/roadmap, Pendências de Balanceamento, status de Terras do Faraó e auditoria incremental. Infraestrutura: `AGENTS.md`, `TODO.md`, `.codex/PROGRESS.md` e novo `.codex/HANDOFFS.md`. Evidências novas nesta pasta.

## Teste manual e próxima etapa

Necessário: **sim**. Abrir o projeto canônico no mapa indicado acima, em modo jogo normal, sem flags de teste.

Jogo deixado aberto em **05/09/2026 às 23:15**, processo **19072**, janela respondendo. Log confirmou o mapa canônico carregado às 23:15:34 e `NSBoardGameMode`, sem flags de auditoria/teste e sem assertion/fatal no trecho de inicialização conferido: [log da sessão manual](Manual_Prompt2.log). Isso confirma a abertura, não aprovação manual.

1. Escolher facção/Doutrina e iniciar a Preparação. O adversário deve ficar oculto até os últimos 5 s; ainda deve ser possível reposicionar nessa janela e não em Combate.
2. Clicar em participantes vivos nos Standings durante Preparação e Combate. Conferir somente leitura, ausência da mão privada, troca de alvo e **VOLTAR PARA MINHA ARENA**.
3. Observar uma luta diferente e voltar: a própria batalha deve ter continuado, sem reinício ou câmera presa.
4. Após eliminações, conferir HP/ranking e remoção dos alvos eliminados. Com número ímpar, esperar Cópia de Combate. A fonte pode sofrer efeitos de sua luta real, nunca um segundo resultado por causa da cópia.
5. Conferir último vivo e ausência de nova rodada/Conselho após campeão. Tela completa de resultado e espectador ainda não pertencem a este prompt.

Se houver problema, enviar screenshot e rodada, participantes observados, ação anterior e log de `TestLogs/Rework25D/Phase7/Prompt2/Manual_Prompt2.log`. O teste manual natural completo, duração e balanceamento não foram substituídos pelos cenários controlados.

Não iniciar automaticamente o Prompt 3/4. A implementação está liberada para teste manual do checkpoint, não como aprovação da Fase 7 completa.
