---
tags:
  - dimensional-collision
  - rework25d
  - phase7
aliases:
  - Fase 7
  - Loop completo da partida
---

# Phase 7 - Overview

> [!important] ESTADO CANÔNICO
> A Fase 6D está **CONCLUÍDA**. **7A–7H e a Fase 7 estão IMPLEMENTADAS TECNICAMENTE**, com testes dirigidos, regressão consolidada, build e runtime E2E validados em 06/09/2026. O teste manual de Smuri Nex permanece pendente. A Fase 7.5 e a Fase 8 não foram iniciadas.

## Navegação

[[Rework 2.5D|Página central]] · [[Roadmap Rework 2.5D|Roadmap]] · [[Gameplay V2]] · [[Pendências de Balanceamento]]

[[Phase 7 - Overview|Overview]] · [[Phase 7A - Estrutura da Partida|7A]] · [[Phase 7B - Economia Cartas Base|7B]] · [[Phase 7C - Pareamento Scouting Ghost|7C]] · [[Phase 7D - Base Dano Ranking|7D]] · [[Phase 7E - Eventos Macro|7E]] · [[Phase 7F - Bots|7F]] · [[Phase 7G - Menu Eliminacao Resultados|7G]] · [[Phase 7H - E2E|7H]]

## Objetivo

Transformar os sistemas já construídos nas Fases 0–6D em uma partida completa, jogável do menu ao resultado final, sem console, cheat, comando de debug obrigatório, reinício do Editor ou manipulação manual de estado.

```text
abrir jogo
↓
menu
↓
escolher facção
↓
Roleta / Doutrina
↓
rodadas e combates
↓
Conselho de Guerra I
↓
Fratura Dimensional
↓
Conselho de Guerra II
↓
eliminações
↓
campeão
↓
resultado final
↓
jogar novamente / menu
```

## Subfases

| Subfase | Autoridade documental | Entrega | Estado técnico |
| --- | --- | --- | --- |
| 7A | [[Phase 7A - Estrutura da Partida]] | sequência macro, marcos de rodada e baseline de duração | ✅ IMPLEMENTADA TECNICAMENTE |
| 7B | [[Phase 7B - Economia Cartas Base]] | renda, Gold, raridades, pool, merge, implantação e progressão da Base | ✅ IMPLEMENTADA TECNICAMENTE |
| 7C | [[Phase 7C - Pareamento Scouting Ghost]] | adversários, revelação, observação e Cópia de Combate | ✅ IMPLEMENTADA TECNICAMENTE |
| 7D | [[Phase 7D - Base Dano Ranking]] | HP, resolução, dano, empate, eliminação e classificação | ✅ IMPLEMENTADA TECNICAMENTE |
| 7E | [[Phase 7E - Eventos Macro]] | conteúdo final de Doutrinas, Conselho de Guerra e Fratura Dimensional | ✅ IMPLEMENTADA TECNICAMENTE |
| 7F | [[Phase 7F - Bots]] | heurísticas funcionais e cobertura específica sem trapaça | ✅ IMPLEMENTADA TECNICAMENTE |
| 7G | [[Phase 7G - Menu Eliminacao Resultados]] | menu, configurações, espectador e telas finais | ✅ IMPLEMENTADA TECNICAMENTE |
| 7H | [[Phase 7H - E2E]] | aceitação integral dos fluxos de vitória e derrota | ✅ IMPLEMENTADA TECNICAMENTE |

As responsabilidades acima evitam fontes concorrentes. Quando uma regra especializada divergir de um resumo desta nota, prevalece a nota da subfase correspondente.

## Configuração inicial oficial da Fase 7

| Decisão | Configuração aprovada | Classificação |
| --- | --- | --- |
| Tópicos / Doutrinas | `7 / 14` | design fechado |
| Conselho de Guerra | rodadas `4` e `20` | configuração inicial para playtest |
| Aviso da Fratura | rodada `10` | configuração inicial para playtest |
| Ativação da Fratura | rodada `11` | configuração inicial para playtest |
| Casas de Fratura | `3` por participante, sorteio individual | design fechado |
| Raridades | Comum, Incomum e Rara | design fechado |
| Pool de Guerreiros | ilimitado, sem estoque global compartilhado | design fechado |
| Merge | até `NV4`, proporção `2 → 1` | design fechado |
| Base | progressão `NV1–NV5` preservada | aprovada como está |
| Vida inicial da Base | `100 HP` | tuning atual |
| Scouting | disponível a qualquer momento | design fechado |
| Revelação do adversário | últimos `5 s` da Preparação | design fechado |
| Número ímpar de vivos | Cópia de Combate / Ghost Army | design fechado; nome final pendente |
| Gold | sem juros e sem cap máximo | design fechado |
| Dano de derrota | `4 + (diferença de sobreviventes × 3)` | tuning atual, não final |
| Assimetria atacante/defensor | nenhuma; remover `×1,5` do defensor | design fechado |

## Baseline de playtest

O registro atual de referência é:

```text
25 rodadas
28 minutos e 6 segundos
```

Isso é uma **BASELINE DE PLAYTEST**, não uma meta definitiva. Partidas completas futuras decidirão duração ideal, média de rodadas, eventual ajuste dos marcos `4/11/20`, dano da Base e economia.

## O que está fechado e o que continua aberto

### Design fechado

- sequência conceitual da partida e ordem de resolução;
- separação oficial entre **Guerreiros** compráveis e **Soldados normais** automáticos da Base;
- dois Conselhos de mesma força, Fratura individual e três casas por jogador;
- ausência de juros, cap de Gold, pool global limitado e raridades Épica/Lendária;
- merge até NV4 e correção conceitual do custo de implantação;
- scouting somente leitura, pareamento automático e Ghost isolado;
- eliminação em `0 HP`, campeão como último jogador vivo e ranking por ordem de eliminação.

### Pendente de balanceamento ou playtest

- valores das Doutrinas e dos bônus da Fratura;
- fórmula exata dos efeitos por proximidade/separação;
- timer do Conselho e tempo total da Preparação;
- eventual ajuste futuro do tuning de renda `3/2/3`, já implementado para playtest;
- confirmação ou ajuste do dano de Base e dos marcos `4/11/20`;
- desempate de ranking quando eliminações ocorrerem simultaneamente.

Todo número ainda aberto deve permanecer em [[Pendências de Balanceamento]] e não pode ser promovido silenciosamente a balanceamento final.

### Futuro, fora da implementação imediata

- conteúdo completo de Campanha e Multiplayer;
- arte/personagens 3D finais da Fase 9;
- arena visual integrada ao cenário em tela inteira, com grid lógico discreto;
- `Gameplay Bounds`/limites invisíveis independentes da geometria visual;
- Fase 8 de estabilização e Fase 10 de polish.

## Contratos canônicos relacionados

- [[Gameplay V2]] — ataque básico, Mana, especiais e poderes já entregues;
- [[Facções V2]] e [[Fase 6D - Matriz dos 40 Guerreiros V2]] — roster oficial de 40 Guerreiros;
- [[Arquitetura 2.5D]] — separação entre gameplay e representação;
- [[Sistema de Mana]], [[Poderes de Facção]] e [[Efeitos do Gameplay V2]] — sistemas que o loop deve orquestrar sem redefinir;
- [[Pendências de Balanceamento]] — único destino para números ainda não aprovados;
- [[Roadmap Rework 2.5D]] — ordem oficial das fases.

## Regra de autoridade

Para decisões atuais da Fase 7, estas notas prevalecem sobre documentos do loop legado. Menções antigas a Conselho nas rodadas `3/6/9/12` ou `4/8`, scouting restrito à Preparação, adversário revelado desde o início, pool limitado, juros, Gold cap, raridade Épica/Lendária, merge até NV5, especializações NV3/NV5 ou dano `×1,5` ao defensor não definem o Rework atual.

## Checkpoint técnico — Prompt 1/4

O runtime atual já entrega o escopo de 7A + 7B:

- máquina de estados `MatchSetup → Doctrine → Preparation → PreCombat → Combat → Result → BaseRankingResolution → PostRound`;
- início com oito participantes, Doutrina obrigatória antes da Preparação 1 e incremento único de rodada;
- hooks centralizados e não duplicáveis nas rodadas `4 / 10 / 11 / 20`;
- renda `3 / 2 / 3`, proteção desde a terceira derrota, reset ao vencer e sincronização de toda mutação oficial de Gold com Fortuna;
- três raridades, custos exatos `3 / 5 / 7`, pool infinito, fusão NV1–NV4 e livro-caixa de implantação;
- Base NV1–NV5 preservada e paridade das regras econômicas dos sete bots.

Evidências atuais: `TestLogs/Rework25D/Phase7/final/` e
`TestLogs/Rework25D/Phase7/screenshots/README.md`. Este checkpoint não declara
7C–7H implementadas nem a Fase 7 completa.

## Checkpoint técnico — Prompt 2/4 (05/09/2026)

- Pareamento autoritativo determinístico de 8 a 2 vivos, histórico/anti-rematch e Ghost ímpar com fonte válida.
- Revelação única nos últimos 5 s; edição permitida até 0 s e privacidade preservada.
- Scouting público em Preparação e ao vivo em Combate, sem pausar a própria luta; confrontos reais com coordenadores e poderes isolados.
- Ghost por snapshot, identidade sintética e carteira/poderes próprios; seus resultados não mutam o dono por causa da cópia.
- Base `100`, dano `4 + diferença × 3`, HP como desempate e zero no empate total, sem assimetria defensiva.
- Eliminações registradas, ranking preservado e campeão prioritário sobre eventos/novas rodadas.

Evidências e limites: `TestLogs/Rework25D/Phase7/Prompt2/EXECUCAO.md`. Suíte específica: **1.151 verificações**; regressões 6C, quatro facções da 6D, 7A/7B, combate e interação renderizada aprovadas; capturas atuais A–F e campeão inspecionadas.

Política de diversidade do pareamento e desempate por índice dentro de um lote simultâneo são **técnicos provisórios**, não decisões finais de design. A escolha definitiva do nome do Ghost, tuning e playtest permanecem abertos. Este parágrafo registra o estado histórico entregue pelo Prompt 2/4; o Prompt 3/4 foi posteriormente autorizado e está consolidado abaixo.

## Checkpoint técnico — Prompt 3/4 (06/09/2026)

- Sete tópicos e 14 Doutrinas persistentes, com linha fixa de `Em Fila`, consumidores por condição e reset/snapshot.
- Conselhos nas rodadas 4/20, dez opções únicas por ocorrência, 20 recompensas com duração e usos FIFO, ordem e timeout determinísticos.
- Fratura avisada na 10 e ativa na 11, três casas próprias por participante, oito bônus transferíveis e separação explícita da Igualdade.
- Sete bots com economia completa, venda, merge, Base, formação, quatro poderes de facção e scoring para todas as Doutrinas, recompensas e casas.
- Fronteira autoritativa de informação nos cinco segundos finais e Ghost de produção sem coleções privadas nem estado mutável compartilhado.
- Regressão consolidada 6C–7F em 21 execuções atuais pós-correção, build canônica e screenshots A–H aprovadas.

Evidências e limitações históricas: `TestLogs/Rework25D/Phase7/Prompt3/EXECUCAO.md`. Os pesos e valores são data-driven, porém continuam provisórios para balanceamento e partidas completas. Naquele checkpoint, 7G/7H ainda estavam pendentes; o estado atual está consolidado abaixo.

## Checkpoint técnico — Prompt 4/4 (06/09/2026)

- Menu principal reorganizado em Campanha, Multiplayer, Configurações e Sair; a partida local chega à seleção de facção pelo fluxo normal.
- Configurações persistentes de áudio, gráficos nativos do Unreal e infraestrutura inicial Português/Inglês.
- Eliminação humana com escolha entre assistir e sair; spectator somente leitura com troca de arenas vivas.
- Resultado final derivado do estado autoritativo, com ranking 1º–8º, estatísticas suportadas, histórico e ações de menu/replay.
- `Jogar Novamente` retorna à seleção de facção e cria uma partida limpa, sem reutilizar automaticamente a facção anterior.
- Cenários E2E atuais de spectator, saída imediata, resultado para menu e replay passaram a partir do menu real; Conselhos 4/20, Fratura 10/11 e Ghost foram observados no loop completo.
- Regressão consolidada 7A–7H, loop completo legado e quatro facções V2 aprovada; build canônica e screenshots atuais aprovadas.

Evidências: `TestLogs/Rework25D/Phase7/`, especialmente `RegressionFinal/`, logs `E2E_7H_*.log` e `screenshots/`. **FASE 7 IMPLEMENTADA TECNICAMENTE; aguardando teste manual de Smuri Nex.** A variação de duração/rodadas do combate acelerado com a mesma seed deve ser auditada na Fase 7.5; tuning permanece reservado à Fase 8.
