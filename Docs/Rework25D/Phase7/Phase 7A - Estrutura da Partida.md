---
tags:
  - dimensional-collision
  - rework25d
  - phase7
  - phase7a
---

# Phase 7A - Estrutura da Partida

> [!success] IMPLEMENTADA TECNICAMENTE — PROMPT 1/4
> A estrutura autoritativa da 7A passou por build, testes e runtime real. Este estado não conclui a Fase 7 inteira: 7C–7H continuam pendentes e este checkpoint aguarda teste manual do usuário.

## Navegação

[[Rework 2.5D|Página central]] · [[Roadmap Rework 2.5D|Roadmap]] · [[Gameplay V2]] · [[Pendências de Balanceamento]]

[[Phase 7 - Overview|Overview]] · [[Phase 7A - Estrutura da Partida|7A]] · [[Phase 7B - Economia Cartas Base|7B]] · [[Phase 7C - Pareamento Scouting Ghost|7C]] · [[Phase 7D - Base Dano Ranking|7D]] · [[Phase 7E - Eventos Macro|7E]] · [[Phase 7F - Bots|7F]] · [[Phase 7G - Menu Eliminacao Resultados|7G]] · [[Phase 7H - E2E|7H]]

## Objetivo

Fechar a sequência autoritativa de uma partida e os pontos em que Doutrina, Conselhos, Fratura, resolução, eliminação e resultado entram no loop.

## Fluxo macro aprovado

```text
INÍCIO DA PARTIDA
↓
Roleta / Doutrina
↓
Rodadas 1–3
↓
Conselho de Guerra I — rodada 4
↓
Rodadas 5–9
↓
Aviso da Fratura Dimensional — rodada 10
↓
Fratura Dimensional ativa — rodada 11
↓
Rodadas 12–19
↓
Conselho de Guerra II — rodada 20
↓
Reta final
↓
último jogador vivo
↓
campeão
```

As rodadas `4`, `11` e `20` constituem a **configuração oficial inicial para playtest**. Elas não são promessa de balanceamento definitivo e podem mudar depois de partidas completas e medição da duração real.

## Ciclo de uma rodada

A estrutura recorrente deve conservar esta ordem de autoridade:

```text
Preparação
↓
travamento do board em 0 s
↓
Combate
↓
Resultado
↓
dano da Base
↓
ranking atualizado
↓
evento macro da rodada, quando aplicável
↓
próxima Preparação
```

No runtime, essa autoridade está explicitada pelos estados:

```text
MatchSetup
→ Doctrine
→ Preparation
→ PreCombat
→ Combat
→ Resolution (Result)
→ BaseRankingResolution
→ PostRound
→ Preparation da rodada seguinte
```

`MatchEnded` só é alcançado quando resta no máximo um participante vivo. A
rodada começa em `1` e `TryAdvanceToNextRound` bloqueia qualquer segundo avanço
para o mesmo `PostRound`.

O pareamento e a revelação do adversário são detalhados em [[Phase 7C - Pareamento Scouting Ghost]]. Dano, eliminação e ranking são detalhados em [[Phase 7D - Base Dano Ranking]]. A duração total da Preparação continua **PENDENTE DE PLAYTEST**; somente os últimos `5 s` reservados à revelação do adversário estão fechados.

## Roleta e Doutrina

No início da partida:

```text
Roleta
↓
sorteia 1 tópico
↓
mostra 2 Doutrinas desse tópico
↓
jogador escolhe 1
↓
efeito permanece até o fim da partida
```

A Doutrina deve moldar a estratégia da partida inteira. Efeitos triviais de apenas uma rodada não são sua regra principal.

O catálogo fechado possui `7` tópicos e `14` Doutrinas:

| Tópico | Doutrinas |
| --- | --- |
| Vanguarda | Escudo Humano; Velocista |
| Retaguarda | Atirador de Elite; Concentração |
| Legião | Unidos; Em Fila |
| Dispersão | Dividir e Conquistar; Linhas Rompidas |
| Elite | Convocação; Poder Comum |
| Economia | Ganancioso; Cupom de Economia |
| Base | Mais Soldados; Mais Poder |

`Enxame` foi removido como tópico independente. As regras individuais, valores pendentes e nomenclatura Guerreiro/Soldado normal estão centralizados em [[Phase 7E - Eventos Macro]].

## Conselho de Guerra no loop

Existem exatamente dois Conselhos por partida:

- Conselho I: rodada `4`;
- Conselho II: rodada `20`.

Ambos têm a mesma força; não há escalonamento automático no Conselho II. Somente jogadores ainda vivos participam.

O Conselho ocorre sempre após:

```text
combate
↓
resultado
↓
dano da Base
↓
ranking atualizado
↓
Conselho
↓
próxima Preparação
```

Pool, prioridade de escolha, dez opções únicas, autopick e duração dos efeitos pertencem a [[Phase 7E - Eventos Macro]].

## Fratura Dimensional no loop

- rodada `10`: aviso;
- rodada `11`: ativação;
- a partir da ativação, cada participante recebe suas próprias `3` casas especiais e seus próprios `3` bônus;
- o sorteio não é globalmente igual entre participantes;
- casas reservadas a Soldados normais nunca são elegíveis;
- o bônus pertence à casa e permanece até o fim da partida, não ao Guerreiro.

O pool de bônus, as restrições de posição e a interação recomendada com Igualdade são definidos em [[Phase 7E - Eventos Macro]].

## Reta final e término

Não existe uma rodada máxima fechada. Após o Conselho II, a partida continua enquanto houver mais de um jogador vivo. Em `0 HP`, o participante é eliminado conforme [[Phase 7D - Base Dano Ranking]]. O último jogador vivo é o campeão e aciona o resultado final de [[Phase 7G - Menu Eliminacao Resultados]].

## Baseline de duração

```text
BASELINE DE PLAYTEST
25 rodadas
28 minutos e 6 segundos
```

Este registro não é a duração-alvo definitiva. Partidas completas futuras devem orientar:

- duração ideal;
- número médio de rodadas;
- ajuste eventual das rodadas `4/11/20`;
- dano da Base;
- economia.

## Matriz de decisão

| Item | Estado |
| --- | --- |
| sequência macro | DESIGN FECHADO |
| Conselho nas rodadas 4 e 20 | CONFIGURAÇÃO OFICIAL INICIAL PARA PLAYTEST |
| aviso/ativação da Fratura nas rodadas 10/11 | CONFIGURAÇÃO OFICIAL INICIAL PARA PLAYTEST |
| 7 tópicos / 14 Doutrinas | DESIGN FECHADO |
| Doutrina permanente até o fim | DESIGN FECHADO |
| duração-alvo e média de rodadas | PENDENTE DE PLAYTEST |
| tempo total da Preparação | PENDENTE DE PLAYTEST |
| número máximo de rodadas | NÃO DEFINIDO; NÃO INVENTAR |

## Implementação e evidências

Autoridades principais:

- `UNSMatchFlowComponent`: transições, incremento único e agenda central `4/10/11/20`;
- `ANSMatchGameState`: fase, rodada, oito participantes, marco público, resultado econômico e ranking provisório;
- `ANSBoardGameMode`: orquestra a ordem Resultado → Base/Ranking → evento → próxima Preparação sem duplicar a regra de agenda.

Validações atuais:

- `PHASE7_AB_TEST_SUCCESS`: `74` checks, fluxo canônico, Doutrina antes da Preparação, rodada única e marcos `4/10/11/20`;
- `MATCH_FULL_LOOP_VALIDATION_SUCCESS`: oito jogadores, uma partida concluída, reinício e `33` rodadas resolvidas;
- `WAR_COUNCIL_FLOW_TEST_SUCCESS`: `PostRound → WarCouncil → Preparation`, Conselhos `4/20`, jogador + sete bots;
- screenshots atuais de R1, R4, R10 e R11 em `TestLogs/Rework25D/Phase7/screenshots/`.

## Critério de aceite da 7A

O critério técnico deste Prompt 1/4 foi cumprido. A aceitação manual do usuário
continua pendente, e o percurso integral de produto da [[Phase 7H - E2E]]
continua futuro; isso não reabre a implementação técnica isolada de 7A.
