---
tags:
  - dimensional-collision
  - rework25d
  - phase7
  - phase7d
  - ranking
---

# Phase 7D - Base Dano Ranking

> [!important] ESCOPO DOCUMENTAL
> Contrato planejado para a Fase 7D. **Nenhuma implementação da Fase 7 é declarada por esta nota.** HP e fórmula de dano são tuning atual, não balanceamento final.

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

O prompt canônico não define como ordenar dois ou mais participantes eliminados no mesmo passo de resolução. Esse desempate está **PENDENTE DE DESIGN/PLAYTEST** e deve ser resolvido antes de a classificação final ser considerada determinística. Nenhuma regra por HP negativo, sobreviventes, seed ou ordem de processamento é presumida aqui.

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

A implementação futura deve provar resolução determinística, dano sem assimetria atacante/defensor, eliminação segura, retirada imediata dos sistemas ativos e ranking coerente até o campeão. A aceitação E2E pertence a [[Phase 7H - E2E]].

