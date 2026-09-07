---
tags:
  - dimensional-collision
  - rework25d
  - roadmap
---

# Roadmap Rework 2.5D

[[Rework 2.5D|← Página central]] · [[Phase 7 - Overview|Fase 7]] · [[DocumentationAudit|Auditoria documental]]

> [!important] ESTADO CANÔNICO — FASE 7 IMPLEMENTADA TECNICAMENTE
> As Fases 0–6D estão concluídas. **7A–7H e a Fase 7 estão implementadas tecnicamente**, aguardando teste manual de Smuri Nex. A Fase 7.5 e a Fase 8 não foram iniciadas.

| Fase | Entrega | Estado |
| --- | --- | --- |
| 0 | Freeze da Beta 2 | ✅ **CONCLUÍDA** |
| 1 | Fundação arquitetural 2.5D | ✅ **CONCLUÍDA** |
| 2 | Arena fullscreen + câmera 2.5D + HUD | ✅ **CONCLUÍDA** |
| 3 | `PrototypePrimitive3D` | ✅ **CONCLUÍDA** |
| 4 | Grid e interação espacial | ✅ **CONCLUÍDA** |
| 5 | Combate 2.5D | ✅ **CONCLUÍDA** |
| 6A | Design Gameplay V2 | ✅ **CONCLUÍDA** |
| 6B | Design Facções V2 | ✅ **CONCLUÍDA** |
| 6C | Mana + poderes de facção | ✅ **CONCLUÍDA** |
| 6D | 40 Guerreiros V2 | ✅ **CONCLUÍDA** |
| 7 | Loop completo da partida | ✅ **IMPLEMENTADA TECNICAMENTE — AGUARDANDO TESTE MANUAL** |
| 8 | Estabilização | ⏳ **FUTURA** |
| 9 | Arte/personagens 3D finais | ⏳ **FUTURA** |
| 10 | Polish | ⏳ **FUTURA** |

## Fase 6D concluída

As subfases 6D-1, 6D-2, 6D-3 e 6D-4 conectaram, respectivamente, Poderosa Família, Távola Redonda, Era do Vapor e Terras do Faraó à infraestrutura da 6C.

O runtime autoritativo possui:

- `10/10/10/10 = 40` Guerreiros V2;
- 40 ataques básicos;
- 40 especiais;
- Mana e quatro poderes de facção;
- nenhum Guerreiro legado no pool V2 ativo;
- galeria final `44/44` e regressão integrada `18/18` no fechamento técnico.

A matriz nominal está em [[Fase 6D - Matriz dos 40 Guerreiros V2]]. Evidências técnicas e visuais permanecem em `TestLogs/Rework25D/Phase6D1/` até `Phase6D4/`. Os valores marcados `PROTOTYPE_TUNING / NOT_FINAL_BALANCE` continuam abertos a balanceamento; isso não reabre a fase.

## Fase 7 — implementada tecnicamente

O Prompt 1/4 implementou 7A + 7B; o Prompt 2/4, 7C + 7D; o Prompt 3/4, 7E + 7F; e o Prompt 4/4, 7G + 7H. Build, regressão consolidada e runtime E2E passaram. Evidências atuais: `TestLogs/Rework25D/Phase7/`. O contrato documental completo permanece consolidado em:

- [[Phase 7 - Overview]];
- [[Phase 7A - Estrutura da Partida]];
- [[Phase 7B - Economia Cartas Base]];
- [[Phase 7C - Pareamento Scouting Ghost]];
- [[Phase 7D - Base Dano Ranking]];
- [[Phase 7E - Eventos Macro]];
- [[Phase 7F - Bots]];
- [[Phase 7G - Menu Eliminacao Resultados]];
- [[Phase 7H - E2E]].

Configuração inicial de playtest: Conselhos nas rodadas `4` e `20`, aviso da Fratura na `10`, ativação na `11`, revelação do adversário nos últimos `5 s` da Preparação e baseline observada de `25 rodadas / 28 minutos e 6 segundos`.

## Sequência preservada

1. executar a Fase 7.5 — auditoria automatizada de bugs;
2. estabilizar na Fase 8;
3. produzir personagens e arte 3D finais na Fase 9;
4. aplicar polish na Fase 10.

Até a Fase 9, primitives, arena blockout, projéteis e VFX funcionais continuam placeholders deliberados. A direção futura da arena fullscreen integrada ao cenário está documentada em [[Phase 7G - Menu Eliminacao Resultados]], sem autorizar um mapa novo nesta etapa.
