# Loop da partida — Fase 7A implementada tecnicamente

> [!success] ESTADO ATUAL
> A máquina de estados, as rodadas e os hooks estruturais da [[Docs/Rework25D/Phase7/Phase 7A - Estrutura da Partida|Fase 7A]] estão implementados tecnicamente. Pareamento, dano/ranking profundo, conteúdo final dos eventos, telas e E2E de 7C–7H continuam pendentes.

```text
início da partida
→ roleta e escolha de 1 Doutrina
→ rodadas 1–3
→ Conselho de Guerra I após a rodada 4
→ rodadas 5–9
→ aviso da Fratura na rodada 10
→ Fratura ativa a partir da rodada 11
→ rodadas 12–19
→ Conselho de Guerra II após a rodada 20
→ reta final
→ último jogador vivo
→ campeão e resultado final
```

As rodadas `4 / 11 / 20` são configuração inicial de playtest. O baseline atual é uma partida de `25` rodadas em `28 min 06 s`, não uma duração-alvo definitiva.

## Ordem de encerramento de rodada

```text
combate
→ resultado
→ dano da Base
→ ranking atualizado
→ Conselho, quando for rodada 4 ou 20
→ próxima Preparação
```

O dano candidato é `4 + (diferença de sobreviventes × 3)`, sem bônus ou penalidade automática por atacar/defender. Empate em sobreviventes compara Vida total restante; empate total não causa dano.

Consulte [[Docs/Rework25D/Phase7/Phase 7A - Estrutura da Partida|Fase 7A]], [[Docs/Rework25D/Phase7/Phase 7E - Eventos Macro|Fase 7E]] e [[Docs/Rework25D/Phase7/Phase 7H - E2E|Fase 7H]].
