---
aliases:
  - Faccoes V2
tags:
  - dimensional-collision
  - rework25d
  - faccoes-v2
---

# Facções V2

> [!success] DESIGN CANÔNICO — 40 GUERREIROS V2 ATIVOS
> Os quatro rosters abaixo substituem os rosters legados de 15 Guerreiros por facção. A infraestrutura comum veio da Fase 6C e as quatro subfases 6D-1/2/3/4 estão concluídas. **FASE 6D = CONCLUÍDA.**

[[Rework 2.5D|← Página central]] · [[Gameplay V2]] · [[Poderes de Facção]]

| Facção | Identidade | Poder | Roster canônico | Estado runtime |
| --- | --- | --- | --- | --- |
| Poderosa Família | Dano / Economia | Fortuna | [[Poderosa Família V2]] — 10 | **6D-1 — CONCLUÍDA** |
| Távola Redonda | Mana / Adaptação | Igualdade | [[Távola Redonda V2]] — 10 | **6D-2 — CONCLUÍDA** |
| Era do Vapor | Tank / Resistência | Pressão | [[Era do Vapor V2]] — 10 | **6D-3 — CONCLUÍDA** |
| Terras do Faraó | Regeneração / Sobrevivência | Eternidade | [[Terras do Faraó V2]] — 10 | **6D-4 — CONCLUÍDA** |

**Total runtime atual: `10 + 10 + 10 + 10 = 40` Guerreiros V2 ativos na ordem Faraó/Vapor/Távola/Família. Não há Guerreiro legado no pool V2.**

Cada roster registra nome, papel, ataque básico, especial e efeito aprovado. Todos obedecem ao contrato `Ataque Básico + Mana + Especial de 100 Mana` de [[Gameplay V2]].

## Princípios de composição

- identidade de facção é tendência, não trilho obrigatório;
- papéis e atributos diversos devem permitir composições alternativas;
- híbridos explicitamente aprovados permanecem híbridos;
- nenhuma nota de roster atribui números ainda não aprovados;
- arte futura deve compartilhar a mesma linguagem artística global, sem apagar a identidade de cada facção.

## Legado

Listas antigas com 15 Guerreiros, 60 Guerreiros totais, uma única ação ou especializações NV3/NV5 são história da Beta 2 e não alteram o design nem o runtime atual. Contratos visuais históricos continuam isolados para regressão e não têm autoridade sobre o pool V2 ativo.

## Estado de implementação

Mana, o executor extensível de especiais e os núcleos de Pressão, Eternidade, Igualdade e Fortuna existem no fonte da Fase 6C sob `PROTOTYPE_TUNING / NOT_FINAL_BALANCE`.

A 6D-1 conecta à infraestrutura 6C os 10 ataques básicos, as 10 configurações de Mana `0–100` e as 10 estratégias especiais da Poderosa Família. `Marked`, Fortuna e transferências de Gold passam pelos sistemas autoritativos compartilhados. A apresentação continua em `PrototypePrimitive3D`; personagens finais pertencem à fase de arte 3D.

Status atual da 6D-1: **CONCLUÍDA**. A validação registrou build `SUCCESS`, suíte funcional com `222` checks, matriz de regressão do escopo `20/20 SUCCESS`, runtime em `/Game/Core/L_Board25D_Prototype` e os quatro milestones visuais A–D em `TestLogs/Rework25D/Phase6D1/`.

A 6D-2 conecta os 10 ataques básicos, as 10 configurações de Mana e as 10 estratégias especiais da Távola Redonda. Igualdade reutiliza a camada global da 6C; status e seleção de alvo continuam genéricos. `RoundTableV2Test` passou com `218` checks, as regressões 6C com `245`, a Família com `222`, e os cinco milestones A–E estão em `TestLogs/Rework25D/Phase6D2/`.

Status atual da 6D-2: **CONCLUÍDA**.

A 6D-3 conecta os 10 ataques básicos, Mana, Pressão declarativa e as 10 estratégias oficiais da Era do Vapor. `SteamV2Test` passou com `207` checks; os seis milestones A–F e suas evidências ficam em `TestLogs/Rework25D/Phase6D3/`. Mini Robôs usa a categoria genérica `NonRosterSummon`, exatamente duas entidades e formação inicial legível no mesmo backend visual.

Status atual da 6D-3: **CONCLUÍDA**.

A 6D-4 conecta os 10 ataques básicos, Mana, Eternidade e as 10 estratégias oficiais de Terras do Faraó. `PharaohV2Test` passou com `272` checks; a regressão integrada passou `18/18`; os seis milestones A–F e a galeria ativa `44/44` ficam em `TestLogs/Rework25D/Phase6D4/`.

Status documental global: **FASE 6D — CONCLUÍDA**. Todos os números individuais implementados são `PROTOTYPE_TUNING / NOT_FINAL_BALANCE`, salvo regras explicitamente fechadas. O backend continua `PrototypePrimitive3D`; arte 3D final permanece futura e deverá conservar uma linguagem artística única em todo o jogo, com anatomia e equipamentos fisicamente coerentes. Próxima etapa: [[Phase 7 - Overview|Fase 7]].
