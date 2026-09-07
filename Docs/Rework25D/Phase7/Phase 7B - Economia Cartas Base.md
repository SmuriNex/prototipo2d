---
tags:
  - dimensional-collision
  - rework25d
  - phase7
  - phase7b
  - economy
---

# Phase 7B - Economia Cartas Base

> [!success] IMPLEMENTADA TECNICAMENTE — PROMPT 1/4
> Economia, cartas, fusão, dívida de implantação e Base da 7B passaram por build, testes e runtime real. Os valores de tuning continuam sujeitos a playtest. No checkpoint atual, 7A–7H e a Fase 7 estão implementadas tecnicamente; o conjunto aguarda teste manual de Smuri Nex.

## Navegação

[[Rework 2.5D|Página central]] · [[Roadmap Rework 2.5D|Roadmap]] · [[Gameplay V2]] · [[Facções V2]] · [[Pendências de Balanceamento]]

[[Phase 7 - Overview|Overview]] · [[Phase 7A - Estrutura da Partida|7A]] · [[Phase 7B - Economia Cartas Base|7B]] · [[Phase 7C - Pareamento Scouting Ghost|7C]] · [[Phase 7D - Base Dano Ranking|7D]] · [[Phase 7E - Eventos Macro|7E]] · [[Phase 7F - Bots|7F]] · [[Phase 7G - Menu Eliminacao Resultados|7G]] · [[Phase 7H - E2E|7H]]

## Nomenclatura canônica

```text
GUERREIROS
=
cards/unidades compráveis,
posicionáveis e evoluíveis
```

```text
SOLDADOS NORMAIS
=
unidades automáticas ligadas à Base
```

`Soldado` não deve ser usado genericamente quando o sistema estiver se referindo a Guerreiro/card. O roster oficial dos Guerreiros está em [[Fase 6D - Matriz dos 40 Guerreiros V2]].

## Gold

Regras fechadas:

- não existem juros por Gold guardado;
- não existe cap máximo de Gold;
- Gold pode continuar crescendo;
- não existe bônus econômico adicional por sequência de vitórias;
- a curva de retorno decrescente de Fortuna, da Poderosa Família, continua permitida e independe da ausência de cap de Gold.

## Renda por resultado e proteção econômica

A filosofia aprovada é:

```text
Vitória → renda maior
Derrota → renda menor
```

Ao atingir a `3ª` derrota consecutiva, a proteção econômica entra em vigor. A partir dessa terceira derrota e enquanto o participante continuar perdendo, ele recebe a mesma renda de uma vitória. Ao vencer:

```text
Lose Streak = 0
Proteção econômica = desativada
```

Tuning implementado neste checkpoint:

| Resultado | Renda implementada para playtest |
| --- | ---: |
| Vitória | 3 Gold |
| Derrota sem proteção | 2 Gold |
| 3ª derrota consecutiva e seguintes | 3 Gold |

Esses valores estão **IMPLEMENTADOS PARA PLAYTEST** e não constituem balanceamento final.

## Raridades e custos

Existem somente três raridades válidas:

| Raridade | Custo atual |
| --- | ---: |
| Comum | 3 |
| Incomum | 5 |
| Rara | 7 |

Os custos `3/5/7` são considerados adequados por enquanto e só devem ser revistos se playtests justificarem. Épica e Lendária não são raridades válidas do Gameplay V2; registros antigos dessas raridades são legado/obsoletos.

## Pool de Guerreiros

O pool é **ILIMITADO**:

- comprar um Guerreiro não reduz a disponibilidade dele para outros jogadores;
- não existe estoque global compartilhado de cópias;
- raridade define oferta, não escassez global.

## Merge e evolução

O nível máximo de Guerreiro é `NV4`.

| Operação | Resultado | Cópias NV1 equivalentes |
| --- | --- | ---: |
| — | NV1 | 1 |
| 2 NV1 | NV2 | 2 |
| 2 NV2 | NV3 | 4 |
| 2 NV3 | NV4 | 8 |

Subir de nível fortalece o Guerreiro de maneira geral por meio de atributos/números. Não altera:

- identidade do ataque básico;
- regra da habilidade especial;
- funcionamento conceitual do personagem.

Assim, Bastet NV1 e NV4 possuem a mesma habilidade; a versão NV4 é apenas mais forte. Especializações antigas de NV3/NV5 não fazem parte deste contrato.

## Custo de implantação de Guerreiros evoluídos

Um Guerreiro evoluído criado na mão não pode entrar em campo por menos do que o equivalente montado diretamente no campo.

```text
Custo de implantação necessário
=
CustoBase × número de cópias NV1 equivalentes
```

Valores de implantação já pagos não devem ser cobrados novamente:

```text
Custo a pagar
=
Valor necessário para aquele nível
−
Valor de implantação já pago
```

Exemplos fechados:

- dois NV1 já pagos em campo fazem merge para NV2 com custo adicional `0`;
- um NV2 criado totalmente na mão paga, ao entrar em campo, o equivalente a dois NV1;
- a mesma regra de equivalência e crédito de valor já pago vale para NV3 e NV4.

O valor já pago acompanha o estado persistente do Guerreiro em
`PaidDeploymentValue`, incluindo mão, campo, snapshots e bots.

## Progressão da Base

A estrutura atual `NV1–NV5` deve ser mantida:

| Base | Custo | Soldados normais | Força |
| --- | ---: | ---: | ---: |
| NV1 | — | 5 | ×1.00 |
| NV2 | 6 | 6 | ×1.12 |
| NV3 | 10 | 7 | ×1.25 |
| NV4 | 16 | 8 | ×1.40 |
| NV5 | 24 | 9 | ×1.55 |

Essa progressão está **APROVADA COMO ESTÁ** e não deve ser reestruturada sem playtest futuro. Vida inicial e dano recebido pela Base pertencem a [[Phase 7D - Base Dano Ranking]].

As ofertas preservadas por nível de Base usam somente as três raridades oficiais:

| Base | Comum | Incomum | Rara |
| --- | ---: | ---: | ---: |
| NV1 | 55% | 28% | 17% |
| NV2 | 50% | 28% | 22% |
| NV3 | 44% | 29% | 27% |
| NV4 | 37% | 30% | 33% |
| NV5 | 30% | 30% | 40% |

## Doutrinas relacionadas à economia e à Base

As regras completas ficam em [[Phase 7E - Eventos Macro]]. O vínculo sistêmico é:

- **Ganancioso:** aumenta geração de Gold durante a partida;
- **Cupom de Economia:** reduz custo de compra de Guerreiros/cartas, nunca de Soldados normais;
- **Mais Soldados:** Base começa com mais Soldados normais e cada evolução fornece `+1` adicional em relação à progressão padrão;
- **Mais Poder:** conserva a quantidade padrão, mas cada upgrade fortalece mais os Soldados normais; valores exatos pendem de balanceamento.

## Venda, limites e mão

O comportamento atual desses três sistemas está **APROVADO COMO ESTÁ**. A Fase 7B não deve redesenhá-los. Esta decisão preserva o comportamento efetivamente validado, mas não promove números contraditórios de notas legadas sobre raridade, merge ou nível máximo.

## Matriz de decisão

| Item | Estado |
| --- | --- |
| sem juros / sem Gold cap | DESIGN FECHADO |
| proteção a partir da 3ª derrota consecutiva | DESIGN FECHADO |
| renda absoluta `3/2/3` | IMPLEMENTADA PARA PLAYTEST; NÃO É BALANCEAMENTO FINAL |
| três raridades | DESIGN FECHADO |
| custos `3/5/7` | TUNING ATUAL APROVADO |
| pool ilimitado | DESIGN FECHADO |
| merge até NV4 | DESIGN FECHADO |
| correção do custo de implantação | DESIGN FECHADO |
| progressão da Base NV1–NV5 | APROVADA COMO ESTÁ |
| venda / limites / mão | APROVADOS COMO ESTÃO |

## Implementação e evidências

- `UNSMatchEconomyComponent` é a autoridade única de renda e proteção; o `GameState` persiste resultado, sequência, proteção e renda pendente;
- toda renda oficial chega às carteiras existentes e ao fluxo de eventos usado por Fortuna;
- `FNSCardInstance::PaidDeploymentValue` acompanha o crédito já pago na mão, no campo, nos snapshots e nos sete bots;
- `Outstanding = BaseCost × EquivalentCopies − PaidDeploymentValue`, limitado a nunca ficar negativo;
- fusões lineares preservam identidade e terminam em NV4 (`1/2/4/8` cópias equivalentes);
- custos `3/5/7`, pool infinito, mão, venda, limite de quatro Guerreiros e Base NV1–NV5 permanecem integrados.

Evidências:

- `PHASE7_AB_TEST_SUCCESS` (`74` checks);
- `BOT_PARITY_TEST_SUCCESS` (sete bots, renda oficial, Base NV5 e livro-caixa de fusão);
- `BASEECONOMYRULESTEST_SUCCESS`, `FUSIONEVOLUTIONTEST_SUCCESS`, `MERGE_TRANSACTION_TEST_SUCCESS` e suítes de raridade;
- capturas `EconomyProtection` e `MergeDeployment` indexadas em `TestLogs/Rework25D/Phase7/screenshots/README.md`.

## Critério de aceite da 7B

O critério técnico deste Prompt 1/4 foi cumprido. A aceitação manual do usuário
continua pendente, e a validação integral de produto da [[Phase 7H - E2E]]
permanece futura.
