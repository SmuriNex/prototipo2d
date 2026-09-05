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
> A Fase 6D está **CONCLUÍDA**. As subfases **7A + 7B estão IMPLEMENTADAS TECNICAMENTE** desde o Prompt 1/4, com build, testes e runtime aprovados. As subfases 7C–7H continuam pendentes; portanto, a Fase 7 inteira **NÃO está concluída** e ainda aguarda teste manual do usuário para este checkpoint.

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
| 7C | [[Phase 7C - Pareamento Scouting Ghost]] | adversários, revelação, observação e Cópia de Combate | ⬜ PENDENTE |
| 7D | [[Phase 7D - Base Dano Ranking]] | HP, resolução, dano, empate, eliminação e classificação | ⬜ PENDENTE |
| 7E | [[Phase 7E - Eventos Macro]] | conteúdo final de Doutrinas, Conselho de Guerra e Fratura Dimensional | ⬜ PENDENTE |
| 7F | [[Phase 7F - Bots]] | heurísticas finais e cobertura específica sem trapaça | ⬜ PENDENTE |
| 7G | [[Phase 7G - Menu Eliminacao Resultados]] | menu, configurações, espectador e telas finais | ⬜ PENDENTE |
| 7H | [[Phase 7H - E2E]] | aceitação integral dos fluxos de vitória e derrota | ⬜ PENDENTE |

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
