---
tags:
  - dimensional-collision
  - rework25d
  - phase7
  - phase7d
  - ranking
---

# Phase 7D - Base Dano Ranking

> [!important] IMPLEMENTADA TECNICAMENTE — PROMPT 2/4
> Resolução, dano, eliminação, ranking e encerramento lógico passaram por build, testes e runtime. HP e fórmula continuam tuning atual; o checkpoint canônico inclui 7A–7H e a Fase 7 implementadas tecnicamente. **AGUARDANDO TESTE MANUAL DE SMURI NEX.**

## Navegação

[[Rework 2.5D|Página central]] · [[Roadmap Rework 2.5D|Roadmap]] · [[Gameplay V2]] · [[Pendências de Balanceamento]]

[[Phase 7 - Overview|Overview]] · [[Phase 7A - Estrutura da Partida|7A]] · [[Phase 7B - Economia Cartas Base|7B]] · [[Phase 7C - Pareamento Scouting Ghost|7C]] · [[Phase 7D - Base Dano Ranking|7D]] · [[Phase 7E - Eventos Macro|7E]] · [[Phase 7F - Bots|7F]] · [[Phase 7G - Menu Eliminacao Resultados|7G]] · [[Phase 7H - E2E|7H]]

## Vida da Base

Cada participante começa com:

```text
100 HP
```

Esse valor é o **TUNING ATUAL** e deve ser mantido na Fase 7 até que playtests completos justifiquem uma revisão.

## Resolução do combate

O vencedor é determinado primeiro pela quantidade de sobreviventes. Se os dois lados terminarem com a mesma quantidade:

```text
comparar Vida restante total
```

Quem tiver mais Vida restante total vence. Se esse valor também empatar:

```text
empate total
→
nenhuma Base recebe dano
```

## Dano de derrota

Manter como candidato atual:

```text
Damage = 4 + (diferença de sobreviventes × 3)
```

Esse cálculo é **TUNING ATUAL / PENDENTE DE PLAYTEST**, não balanceamento final.

O dano depende exclusivamente da diferença na quantidade de sobreviventes. Não considera:

- raridade;
- nível;
- custo;
- valor do Guerreiro.

## Simetria entre ataque e defesa

A regra antiga em que o defensor recebia `×1,5` de dano, ou qualquer equivalente, foi removida do Gameplay V2. A fórmula não ganha multiplicador com base no papel de atacante ou defensor.

## Ordem autoritativa após o combate

```text
combate termina
↓
resultado é determinado
↓
dano da Base é aplicado
↓
eliminações são registradas
↓
ranking é atualizado
↓
se restar um vivo: campeão / fim da partida
senão:
↓
Conselho, quando aplicável
ou
próxima Preparação
```

Essa ordem garante que o Conselho das rodadas `4` e `20` receba apenas jogadores vivos e use o ranking/HP já atualizados. Consulte [[Phase 7A - Estrutura da Partida]] e [[Phase 7E - Eventos Macro]].

## Eliminação

Quando a Base chega a `0 HP`, o jogador é eliminado. Ele não participa mais de:

- pareamento normal;
- Conselho de Guerra;
- Fratura futura;
- decisões de gameplay.

A escolha do jogador humano entre assistir ou sair e as permissões do modo espectador pertencem a [[Phase 7G - Menu Eliminacao Resultados]].

## Ranking enquanto vivo

Enquanto o participante estiver vivo, a Vida da Base pode ser usada como indicador principal de posição. Nenhum critério secundário completo para empates entre jogadores vivos foi aprovado; a implementação não deve inventá-lo silenciosamente.

## Classificação final por eliminação

Quando um jogador é eliminado, a ordem de eliminação fixa sua classificação final:

```text
primeiro eliminado = 8º
segundo eliminado = 7º
...
último jogador vivo = 1º
```

O último jogador vivo é o campeão. O histórico deve registrar eventos no formato conceitual:

```text
Rodada X
Jogador A eliminou Jogador B
```

A tela final deverá mostrar ranking `1º–8º`, estatísticas e quem eliminou quem conforme [[Phase 7G - Menu Eliminacao Resultados]].

## Eliminações simultâneas

O desempate definitivo continua **PENDENTE DE DESIGN/PLAYTEST**. O Prompt 2/4 autoriza uma solução técnica provisória mínima: registrar o lote de resolução e ordenar seus eliminados por índice crescente de participante. Cada registro mantém ordinal, lote, rodada, eliminador e marca `bProvisionalSimultaneousOrder` quando aplicável. Isso torna a execução reproduzível, mas **NÃO representa regra definitiva de design** (`PROVISIONAL / DESIGN PENDING`). Entre lotes, a ordem de eliminação é preservada.

## Ghost e dano de Base

Conforme [[Phase 7C - Pareamento Scouting Ghost]]:

- uma vitória do Ghost causa dano normal à Base do jogador real derrotado;
- uma derrota do Ghost não causa dano à Base do dono copiado;
- o combate da cópia nunca altera o estado persistente do dono;
- empate total não causa dano.

## Matriz de decisão

| Item | Estado |
| --- | --- |
| Vida inicial de 100 HP | TUNING ATUAL |
| dano `4 + diferença × 3` | TUNING ATUAL; PENDENTE DE PLAYTEST |
| dano baseado apenas em sobreviventes | DESIGN FECHADO |
| desempate por Vida total restante | DESIGN FECHADO |
| empate total sem dano | DESIGN FECHADO |
| multiplicador defensivo `×1,5` | REMOVIDO |
| eliminação em 0 HP | DESIGN FECHADO |
| ordem de eliminação define colocação | DESIGN FECHADO |
| desempate de eliminações simultâneas | PENDENTE; NÃO INVENTAR |

## Critério documental de aceite da 7D

O checkpoint do Prompt 2/4 validou resolução determinística, dano sem assimetria atacante/defensor, eliminação segura e ranking até o campeão nos cenários de teste. A aceitação E2E integral pertence a [[Phase 7H - E2E]].

## Implementação técnica — Prompt 2/4

- `NSMatchResolutionComponent` centraliza a política. `gameplay_balance.json` fornece Vida inicial `100`, dano fixo `4`, fator por sobrevivente `3` e tolerância numérica de HP `0,01`.
- NV4 e NV1 contam como uma unidade cada. Nível, raridade e investimento não entram no cálculo. Não existe multiplicador defensivo no resultado atual.
- Se o HP desempata exércitos com igual quantidade, a diferença de sobreviventes permanece **zero** e o dano é **4**, sem inventar um sobrevivente adicional. Empate total causa **0**.
- O resultado usa sobreviventes e HP capturados ao terminar **cada** confronto, antes de remover poderes temporários/atores. A resolução global aguarda todos os confrontos ou o tempo limite.
- Vida sofre clamp em zero, cura não revive eliminados e a classificação final é preservada explicitamente pelo ordinal de eliminação.
- Vivos são classificados por Vida; com Vida igual compartilham posição, sem critério secundário de design inventado. O índice ordena apenas a apresentação estável.
- O último vivo é campeão em `MatchEnded`. Essa decisão precede Conselho/Fratura, bloqueia nova Preparação e não reinicia automaticamente a partida normal. Tela final completa e Jogar Novamente continuam na 7G.

## Evidências

`TestLogs/Rework25D/Phase7/Prompt2/Phase7CDExpandedTest.log` cobre dano simétrico, diferenças de 1 a 16 sobreviventes, NV4, desempate por HP, empate total, overkill, ordem/lotes e campeão. `CD_Ranking_verified.log` comprova primeiro eliminado em 8º e fora de pareamento/scouting. `CD_Champion_acceptance.log` comprova campeão na rodada 4 com prioridade sobre o Conselho e rejeição de nova rodada. As capturas e os limites das fixtures estão indexados em `TestLogs/Rework25D/Phase7/Prompt2/EXECUCAO.md`.
