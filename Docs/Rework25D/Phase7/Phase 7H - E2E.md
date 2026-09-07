---
tags:
  - dimensional-collision
  - rework25d
  - phase7
  - e2e
---

# Phase 7H — E2E

> [!important] IMPLEMENTADA TECNICAMENTE — 06/09/2026
> Os fluxos finais foram executados no runtime real por caminhos normais da interface, com temporizadores acelerados apenas pela automação. O teste manual de Smuri Nex permanece pendente; Fase 7.5 e Fase 8 não estão concluídas.

## Navegação

[[Phase 7 - Overview|Overview]] · [[Phase 7A - Estrutura da Partida|7A Estrutura da Partida]] · [[Phase 7B - Economia Cartas Base|7B Economia, Cartas e Base]] · [[Phase 7C - Pareamento Scouting Ghost|7C Pareamento, Scouting e Ghost]] · [[Phase 7D - Base Dano Ranking|7D Base, Dano e Ranking]] · [[Phase 7E - Eventos Macro|7E Eventos Macro]] · [[Phase 7F - Bots|7F Bots]] · [[Phase 7G - Menu Eliminacao Resultados|7G Menu, Eliminação e Resultados]] · **[[Phase 7H - E2E|7H E2E]]**

Documentos canônicos relacionados: [[Rework 2.5D]], [[Roadmap Rework 2.5D]], [[Arquitetura 2.5D]], [[Gameplay V2]], [[Facções V2]], [[Poderes de Facção]], [[Sistema de Mana]] e [[Pendências de Balanceamento]].

## Regra absoluta de execução

Os cenários finais devem funcionar sem:

- console;
- cheat;
- comando de debug obrigatório;
- reiniciar o Editor para avançar o fluxo;
- manipular estado manualmente.

Ferramentas de automação podem dirigir a mesma interface usada pelo jogador e coletar evidências, mas não podem substituir etapas do jogo por injeção artificial de estado no critério final.

## E2E-01 — Partida completa até o campeão

Fluxo obrigatório:

```text
abrir jogo
→ menu
→ escolher facção
→ Roleta / escolher Doutrina
→ jogar rodadas
→ Conselho de Guerra I — rodada 4
→ aviso da Fratura — rodada 10
→ Fratura ativa — rodada 11
→ Conselho de Guerra II — rodada 20
→ eliminações
→ último jogador vivo / campeão
→ resultado final
→ Jogar Novamente ou Voltar ao Menu
```

Durante esse fluxo, validar:

- entrada na partida por interface normal;
- uma das duas Doutrinas do tópico sorteado escolhida e mantida até o fim;
- Conselho I e II ocorrendo depois de resultado, dano e atualização do ranking;
- participação apenas de jogadores vivos no Conselho;
- prioridade de escolha por menor Vida da Base, depois melhor ranking e, persistindo empate, RNG determinístico;
- 10 opções únicas e remoção da opção escolhida para os demais;
- mesma força nos dois Conselhos, sem escalonamento automático do segundo;
- possibilidade de uma recompensa reaparecer no outro Conselho, mas nunca se repetir dentro do mesmo;
- expiração do timer escolhendo aleatoriamente uma opção restante, sem possibilidade de recusar a recompensa;
- aviso da Fratura na rodada 10;
- três casas e três bônus individuais por participante na rodada 11;
- posições distintas, bônus repetíveis e exclusão das áreas de Soldados normais;
- buff da Fratura entrando e saindo com o ocupante da casa;
- pareamento, combates, dano de Base, eliminações e ranking progredindo sem intervenção de debug;
- encerramento ao restar um único jogador;
- ranking final `1º–8º`, estatísticas suportadas e histórico de eliminações coerentes;
- `VOLTAR AO MENU` retornando ao menu;
- `JOGAR NOVAMENTE` retornando à escolha de facção, sem repetir automaticamente a facção anterior.

As rodadas `4 / 11 / 20` são a configuração oficial inicial. O baseline de `25 rodadas / 28 minutos e 6 segundos` é referência de playtest, não duração-alvo definitiva, conforme [[Phase 7A - Estrutura da Partida]].

## E2E-02 — Derrota com Spectator

Fluxo obrigatório:

```text
jogador humano eliminado
→ ASSISTIR ATÉ O FIM
→ Spectator Mode
→ trocar entre arenas e observar jogadores vivos
→ acompanhar combates e ranking
→ partida termina
→ resultado final
```

Validar que o espectador não consegue comprar, vender, posicionar, participar do Conselho ou alterar estado. Sua posição final deve permanecer a definida no momento da eliminação.

## E2E-03 — Derrota com saída

Fluxo obrigatório:

```text
jogador humano eliminado
→ SAIR DA PARTIDA
→ posição final já definida é registrada
→ Menu Principal
```

O fluxo não pode exigir que o usuário continue observando bots.

## E2E-04 — Número ímpar e Ghost

Em pelo menos um ponto com quantidade ímpar de jogadores vivos, validar o pareamento com `Cópia de Combate / Ghost Army`:

- a cópia reproduz exército, formação e estado necessário;
- a instância de combate é isolada;
- se o Ghost vencer, o jogador real derrotado recebe dano normalmente;
- se o Ghost perder, nenhuma Base do lado Ghost recebe dano;
- o dono copiado não recebe Gold nem alteração real de Base, Pressão, Eternidade, Mana, Doutrina, Fratura, recompensas ou stats persistentes por causa da simulação paralela.

O contrato completo está em [[Phase 7C - Pareamento Scouting Ghost]].

## E2E-05 — Scouting e revelação do adversário

Durante uma partida real, validar:

- scouting disponível tanto na Preparação quanto no Combate;
- observação somente leitura de arenas de jogadores vivos;
- mão adversária e demais informações privadas escondidas;
- batalha do jogador continuando enquanto outra arena é observada;
- ação clara para voltar à própria arena;
- adversário oculto durante quase toda a Preparação;
- revelação apenas nos últimos cinco segundos;
- reposicionamento ainda permitido durante esses cinco segundos;
- board travado e combate iniciado em `0`.

O tempo total da Preparação continua **PENDENTE DE PLAYTEST** e não deve ser inventado por este documento.

## E2E-06 — Economia, cartas, merge e Base

Ao longo do fluxo completo, validar por interação normal:

- renda maior por vitória e menor por derrota;
- proteção econômica a partir da terceira derrota consecutiva;
- reset da lose streak após vitória;
- ausência de juros por Gold guardado;
- ausência de cap máximo de Gold;
- apenas raridades Comum, Incomum e Rara;
- custos atuais `3 / 5 / 7` enquanto o playtest não justificar revisão;
- pool ilimitado, sem redução global ao comprar;
- merges `NV1 → NV2 → NV3 → NV4` pela regra de duas cópias;
- custo de implantação equivalente às cópias NV1, descontando o que já foi pago;
- Base `NV1–NV5` e Soldados normais seguindo a progressão aprovada;
- venda, limites e mão preservando o comportamento já aprovado.

Valores absolutos de renda permanecem **PENDENTES DE PLAYTEST**; `3 / 2 / 3` é somente o primeiro candidato, não balanceamento final. Consulte [[Phase 7B - Economia Cartas Base]].

## E2E-07 — Bots sem trapaça

Durante os cenários completos, validar que bots:

- usam as mesmas regras econômicas, de compra, merge, venda e Base;
- escolhem formação, Doutrina, Conselho, Fratura e poder de facção por heurísticas;
- não leem mão privada, RNG futuro, Fratura antecipada ou adversário antes dos cinco segundos finais;
- operam scouting somente sobre informações públicas;
- reagem de forma competente, sem exigir comportamento perfeito;
- não usam Machine Learning.

O contrato detalhado está em [[Phase 7F - Bots]].

## E2E-08 — Menu e configurações

Validar por interface normal:

- menu com `CAMPANHA`, `MULTIPLAYER`, `CONFIGURAÇÕES` e `SAIR`;
- Campanha e Multiplayer apresentados apenas no nível de estrutura suportado pela Fase 7, sem exigir seus conteúdos completos;
- sub-abas Áudio, Gráficos e Idioma acessíveis;
- controles de Volume Geral, Música e Efeitos Sonoros funcionais;
- opções gráficas expostas aplicando somente recursos realmente suportados pelo projeto;
- infraestrutura inicial de idioma com Português e Inglês;
- retorno seguro das configurações ao menu.

A tradução integral do conteúdo não é requisito deste checkpoint documental. A infraestrutura e os caminhos suportados precisam funcionar conforme [[Phase 7G - Menu Eliminacao Resultados]].

## Invariantes transversais

Em todos os cenários:

- Guerreiros e Soldados normais mantêm nomenclatura e responsabilidades distintas;
- apenas jogadores vivos recebem pareamento normal, Conselho e novas decisões de gameplay;
- Base começa com `100 HP` sob o tuning atual;
- dano de derrota usa o candidato `4 + (diferença de sobreviventes × 3)` e depende somente da quantidade de sobreviventes;
- empate em sobreviventes compara Vida restante total; empate total não causa dano;
- nenhuma regra antiga de defensor receber `×1.5` dano está ativa;
- ranking dos eliminados segue ordem de eliminação;
- o resultado e a telemetria exibem somente dados realmente coletados;
- o gameplay continua autoritativo no board/grid, separado da representação 2.5D;
- todos os caminhos permanecem possíveis sem console, cheat ou manipulação manual.

## Evidência necessária para fechar a Fase 7

O fechamento futuro deve registrar, para a mesma revisão validada:

- build executável bem-sucedida;
- resultados dos testes automatizados relevantes;
- execução atual dos fluxos E2E obrigatórios;
- logs sem falha silenciosa;
- evidências visuais atuais dos marcos de interface e runtime;
- lista explícita de limitações ou pendências não bloqueantes;
- confirmação de que nenhum passo dependeu de console, cheat ou comando de debug.

Esta nota não define ferramenta, nome de suíte ou quantidade artificial de checks antes de a implementação existir.

## Pendências que não podem ser inventadas

- duração-alvo definitiva da partida;
- tempo total da Preparação;
- timer exato do Conselho;
- valores finais das Doutrinas e da Fratura;
- valores finais da renda e do dano da Base;
- pesos das heurísticas dos bots;
- campos cuja telemetria ainda não exista;
- conteúdo completo de Campanha e Multiplayer;
- rework futuro da arena integrada ao cenário.

## Checklist técnico de conclusão da Fase 7

- [x] jogo abre no menu sem caminho de debug obrigatório;
- [x] escolha de facção e Doutrina funcionam;
- [x] rodada 4 executa Conselho I;
- [x] rodada 10 avisa e rodada 11 ativa a Fratura individual;
- [x] rodada 20 executa Conselho II;
- [x] economia, cartas, merge e Base permanecem aprovados no loop e regressões;
- [x] pareamento, scouting, revelação em cinco segundos e Ghost funcionam;
- [x] dano, eliminações e ranking chegam a um único campeão;
- [x] bots concluem a partida sem trapaça;
- [x] jogador eliminado pode assistir até o fim;
- [x] jogador eliminado pode sair ao menu preservando a colocação;
- [x] tela final apresenta ranking, dados reais e histórico de eliminações;
- [x] Jogar Novamente retorna à escolha de facção com reset limpo;
- [x] configurações suportadas funcionam;
- [x] nenhum fluxo normal exige console, cheat, reinício do Editor ou manipulação manual de estado.

## Execução validada

- `E2E_7H_Spectator.log`: eliminação → spectator, troca de arenas, bloqueio de gameplay e resultado;
- `E2E_7H_ExitToMenu.log`: eliminação → saída, posição preservada e menu;
- `E2E_7H_ResultToMenu.log`: partida completa → resultado → menu;
- `E2E_7H_PlayAgain.log`: partida completa → resultado → seleção de facção → nova sessão limpa;
- `RegressionFinal/`: suítes 7A–7H, loop completo e quatro facções V2.

Todos ficam em `TestLogs/Rework25D/Phase7/`. A mesma seed apresentou variação de rodadas entre execuções aceleradas; investigar na Fase 7.5 como possível sensibilidade temporal do combate, sem alterar tuning nesta fase.

**7H = IMPLEMENTADA TECNICAMENTE. FASE 7 = IMPLEMENTADA TECNICAMENTE.**
