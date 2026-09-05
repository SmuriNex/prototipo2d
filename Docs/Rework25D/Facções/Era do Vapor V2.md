---
aliases:
  - Era do Vapor V2
tags:
  - dimensional-collision
  - rework25d
  - faccoes-v2
---

# Era do Vapor V2

> [!success] FASE 6D-3 — CONCLUÍDA
> Os 10 Guerreiros oficiais, ataques básicos, Mana `0–100` e 10 especiais da Era do Vapor estão conectados ao runtime. `SteamV2Test` passou com `207` checks após build `MeuProjetoEditor Win64 Development` bem-sucedida. Este foi o gate da 6D-3; posteriormente Terras do Faraó fechou tecnicamente a Fase 6D na 6D-4.

[[Facções V2|← Índice de Facções]] · [[Poderes de Facção#Era do Vapor — Pressão|Pressão]] · [[Sistema de Mana]] · [[Efeitos do Gameplay V2]]

Todos possuem ataque básico, Mana de `0` a `100` e especial automático de custo `100` quando houver condição válida.

| # | Guerreiro | Papel | Ataque básico | Especial | Efeito implementado | Categoria de Pressão |
| ---: | --- | --- | --- | --- | --- | --- |
| 1 | **Condutor Tesla** | Assassino | choque de média distância | **Descarga Múltipla** | começa no inimigo válido mais próximo, encadeia sem repetir alvo e cada salto seguinte exige distância estritamente **menor que 2 casas** | `Damage` |
| 2 | **Colosso a Carvão** | Tank | socos normais | **Liberação de Vapor** | dano em área ao redor de si e Queimadura | `Damage` |
| 3 | **Guarda Blindado** | Tank | socos | **Trem Louco** | investida, Push, Atordoamento e Imunidade durante/após a carga | `Duration` |
| 4 | **Sabotador de Fuligem** | Assassino | pedaço de cano | **Tampando a Visão** | dano pequeno e Cegueira | `Damage` |
| 5 | **Médica de Campanha** | Suporte | ataques com engrenagens | **Cura Industrial** | cura aliados a partir da Vida máxima da Médica, com clamp normal de Vida | `Heal` |
| 6 | **Fuzileiro de Pressão** | Atirador | rifle antigo | **Disparo de Pressão** | dano, Atordoamento e Vulnerável | `Damage` |
| 7 | **Mecânico de Campo** | Suporte | pequenas bombas | **Mini Robôs** | cria exatamente dois mini robôs a vapor atacantes/targetáveis com Vida própria escalada pelo nível | `SummonMagnitude` |
| 8 | **Bliss** | Atirador | tiros de pistola | **Torpedo a Vapor** | escolhe deterministicamente o agrupamento relevante, causa dano em área e Queimadura | `Damage` |
| 9 | **Martelo Pneumático** | Tank / Duelista | marteladas lentas | **Esmagamento** | grande dano em área | `Damage` |
| 10 | **Operário da Caldeira** | Duelista | golpe com chave | **Regulando Velocidade** | modifier temporário de Velocidade de Ataque e Chance de Crítico, sem mutar atributos-base | `BuffMagnitude` |

## Contratos funcionais fechados na 6D-3

- roster runtime da Era do Vapor com exatamente `10` Guerreiros oficiais;
- Mana `0–100`, custo universal `100`, retenção sem condição válida e consumo somente após confirmação;
- dez `SpecialId` registrados e auto-special funcional para os dez;
- Descarga Múltipla inicia no inimigo válido mais próximo, não repete alvo e **não salta quando a distância for `>= 2` casas**;
- Mini Robôs cria exatamente `2` entidades por cast confirmado;
- Imunidade bloqueia status negativos e controle/deslocamento hostil, mas não bloqueia dano comum;
- Vulnerável amplia dano recebido por um modificador central e temporário;
- Bliss desempata a escolha de agrupamento de maneira determinística, sem RNG desnecessário.

## Mini Robôs e `NonRosterSummon`

Cada mini robô é um corpo de combate normal: possui Vida, ataca, pode ser alvo e permanece até morrer ou até o cleanup/fim do combate. Os dois surgem em posições livres e legíveis ao redor do Mecânico, com fallback determinístico nas bordas/tabuleiro cheio. A categoria genérica `ENSCombatEntityCategory::NonRosterSummon` os exclui, sem listas de exceções por habilidade, de:

- tamanho do exército e slots persistentes do roster;
- sinergias;
- Igualdade, Eternidade e geração/recepção de Pressão como Guerreiro;
- efeitos de Doutrina;
- persistência entre rodadas;
- recompensa/crédito de eliminação e resumo de performance.

O cleanup central destrói toda entidade transitória `NonRosterSummon`. O summon não recebe Mana nem um especial próprio.

## Pressão declarativa

O Receptor da Pressão recebe o mesmo `FNSGameplayV2SpecialPowerContext` genérico da Fase 6C. Cada definição seleciona uma única categoria declarativa, mostrada na tabela do roster. O scalar pode amplificar somente essa magnitude: não altera silenciosamente quantidade de alvos, quantidade de summons, raio, alcance nem a regra estrutural de cada especial.

As conversões atuais — `Damage`, `Duration`, `Heal`, `SummonMagnitude` e `BuffMagnitude` — são **`PROTOTYPE_TUNING / NOT_FINAL_BALANCE`**. Para o Mecânico, `SummonMagnitude` afeta a Vida dos robôs, nunca o número fechado de dois summons.

## PROTOTYPE_TUNING / NOT_FINAL_BALANCE

> [!danger] NÃO É BALANCEAMENTO FINAL
> Salvo os contratos estruturais explicitamente fechados acima, **todos** os stats, valores, alcances, áreas, durações, percentuais, escalas e configurações de Mana desta seção são provisórios. A fonte runtime é `MeuProjeto/Content/Data/Cards/steam_cards.json`.

### Mana comum provisória dos dez

| Campo | Valor `PROTOTYPE_TUNING / NOT_FINAL_BALANCE` |
| --- | ---: |
| Mana inicial | `0` |
| `ManaOnAttack` | `25` |
| `ManaOnHitTaken` | `15` |
| `PassiveManaRegen` | `5/s` |
| passo de regeneração | `0.25 s` |

`MaxMana = 100` e `SpecialCost = 100` são contratos globais fechados, não tuning individual.

### Stats e ataques básicos provisórios

| Guerreiro | Vida | Ataque | Defesa | Vel. Ataque | Movimento | Alcance | Crítico | Dano Crítico | Roubo de Vida |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Condutor Tesla | `440` | `58` | `0.09` | `0.70` | `0.75` | `4.5` | `0.05` | `1.50` | `0` |
| Colosso a Carvão | `1000` | `62` | `0.28` | `0.55` | `0.60` | `1.0` | `0.05` | `1.50` | `0.02` |
| Guarda Blindado | `900` | `32` | `0.35` | `0.60` | `0.65` | `1.0` | `0` | `1.50` | `0` |
| Sabotador de Fuligem | `410` | `64` | `0.08` | `0.90` | `1.25` | `1.0` | `0.15` | `1.65` | `0.02` |
| Médica de Campanha | `450` | `30` | `0.13` | `0.65` | `0.75` | `5.0` | `0` | `1.50` | `0` |
| Fuzileiro de Pressão | `410` | `52` | `0.08` | `0.90` | `0.75` | `6.0` | `0.10` | `1.55` | `0` |
| Mecânico de Campo | `470` | `34` | `0.15` | `0.65` | `0.70` | `5.0` | `0` | `1.50` | `0` |
| Bliss | `420` | `60` | `0.08` | `0.82` | `0.80` | `5.5` | `0.14` | `1.65` | `0` |
| Martelo Pneumático | `650` | `68` | `0.21` | `0.65` | `0.90` | `1.0` | `0.05` | `1.55` | `0` |
| Operário da Caldeira | `580` | `54` | `0.18` | `0.80` | `0.90` | `1.0` | `0.05` | `1.50` | `0` |

Os `BaseValue` e alcances dos ataques básicos acompanham provisoriamente Ataque e Alcance da linha correspondente.

### Parâmetros provisórios dos especiais

| Especial | Valores `PROTOTYPE_TUNING / NOT_FINAL_BALANCE` |
| --- | --- |
| Descarga Múltipla | dano `42`; alcance inicial `4.5`; crítico habilitado |
| Liberação de Vapor | dano `72`; raio `3.0`; Queimadura `6` por tick/configuração durante `4.0 s` |
| Trem Louco | alcance `4.0`; carga `4.0`; parada `0.8`; movimento `0.25 s`; raio `1.25`; Push `2.0`; Atordoamento `2.0 s`; Imunidade durante o movimento e por `3.0 s` após a carga (baseline total aproximado `3.25 s`) |
| Tampando a Visão | dano `32`; alcance `5.0`; chance de erro da Cegueira `0.35`; duração `4.0 s` |
| Cura Industrial | cura por aliado igual a `0.12` da Vida máxima da Médica |
| Disparo de Pressão | dano `95`; alcance `6.0`; Atordoamento `2.0 s`; Vulnerável `+0.20` por `4.0 s` |
| Mini Robôs | Vida `120 + 30 × (nível - 1)` antes do scalar; Ataque `22`; Defesa `0.10`; Vel. Ataque `0.90`; Movimento `0.90`; Alcance `1.0` |
| Torpedo a Vapor | dano `65`; alcance `6.0`; raio `2.2`; Queimadura `6` durante `4.0 s`; crítico habilitado |
| Esmagamento | dano `135`; alcance `1.5`; raio `2.0`; crítico habilitado |
| Regulando Velocidade | multiplicador de Vel. Ataque `1.35`; Chance de Crítico `+0.20`; duração `5.0 s` |

## Coerência do roster

Resistência é tendência, não obrigação. Condutor Tesla, Sabotador, Bliss e Operário permitem linhas agressivas/rápidas. Pressão fortalece provisoriamente a categoria declarada de cada especial sem alterar sua estrutura.

## Validação da Fase 6D-3

| Gate | Resultado |
| --- | --- |
| build `MeuProjetoEditor Win64 Development` | **SUCCESS** |
| `SteamV2Test` | **SUCCESS — 207 checks** |
| regressões 6C/6D-1/6D-2 + dados/status | **SUCCESS** |
| mapa runtime | **SUCCESS** — `/Game/Core/L_Board25D_Prototype` |
| milestones visuais A–F | **SUCCESS — 6 capturas atuais** |
| estado pós-6D | **CONCLUÍDA** |

Evidências funcionais, regressões, build e capturas: `TestLogs/Rework25D/Phase6D3/`. O marcador final `STEAM_V2_TEST_SUCCESS: Checks=207` está em `functional/SteamV2Test-triangle-final.log`.

Status documental deste gate: **6D-3 — CONCLUÍDA**. A 6D-4 foi implementada depois e o checkpoint pós-6D consolidou o runtime global de 40 Guerreiros V2 como Fase 6D concluída.

## Limites

Roster `10`, Mana `0–100`/custo `100`, distância estrita dos saltos da Descarga Múltipla e exatamente dois Mini Robôs são contratos funcionais. Todo outro número permanece em [[Pendências de Balanceamento]] como `PROTOTYPE_TUNING / NOT_FINAL_BALANCE`.
