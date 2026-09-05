---
tags:
  - dimensional-collision
  - rework25d
  - gameplay-v2
---

# Sistema de Mana

> [!important] DESIGN CANÔNICO + INFRAESTRUTURA DA FASE 6C
> A regra `0–100`, o custo `100`, a retenção em `100` e o gasto somente após um cast confirmado são canônicos. A infraestrutura passou por build, suítes isoladas, runtime automatizado e validação visual específica no mapa 2.5D. O checkpoint pós-6D encerrou formalmente a fase.

> [!success] APLICAÇÃO NOS ROSTERS — FASES 6D-1, 6D-2, 6D-3 E 6D-4 IMPLEMENTADAS
> Os 40 Guerreiros V2 usam a infraestrutura canônica: Mana `0–100`, auto-special em `100` e consumo somente após confirmação. Os valores individuais são `PROTOTYPE_TUNING / NOT_FINAL_BALANCE`; a Fase 6D está concluída sem converter esses valores em balanceamento final.

[[Gameplay V2|← Gameplay V2]] · [[Pendências de Balanceamento]]

## Regra universal

| Propriedade | Regra |
| --- | --- |
| Mana mínima | `0` |
| Mana necessária para o especial | `100` |
| Custo do especial | `100` para todos os Guerreiros |
| Disparo | automático, quando houver alvo/condição válida |
| Sem alvo/condição válida | mantém `100` Mana |
| Depois do especial | retorna a `0` |

```text
0 Mana
  ↓ ataques aplicados + golpes recebidos + geração/regeneração individual
100 Mana
  ↓ aguarda alvo ou condição válida, se necessário
Especial automático
  ↓
0 Mana
```

## Fontes naturais

Cada Guerreiro pode gerar Mana por:

- golpes aplicados;
- golpes recebidos;
- atributo individual de geração/regeneração de Mana.

Os valores podem ser diferentes entre Guerreiros para apoiar identidade, papel e balanceamento.

## Condição de execução

Alcançar 100 Mana não autoriza executar um especial contra alvo inválido nem ignorar sua condição. A unidade guarda 100 Mana até a primeira oportunidade válida e então utiliza o especial automaticamente.

Após uma execução válida, o custo é integral e a Mana fica em 0.

## Implementação da Fase 6C

`UNSManaComponent`, criado em cada `ANSBoardUnit`, concentra o estado autoritativo e não depende de mesh, primitive, sprite, material ou HUD. O componente mantém e replica:

- `CurrentMana`;
- `FNSManaConfig` (`MaxMana`, `ManaOnAttack`, `ManaOnHitTaken`, `PassiveManaRegen`, passo de regeneração e `SpecialCost`);
- a definição do especial genérico de protótipo;
- o indicador de que o Gameplay V2 está habilitado para a unidade.

Na Fase 6C, Mana é habilitada somente para Guerreiros configurados com `ENSCombatDesignVersion::ModularV2`. Soldados e unidades do contrato legado não recebem silenciosamente o novo comportamento.

### Fluxo implementado

1. `ReceiveV2ActionDamage` classifica a procedência do dano como ataque básico, especial, status ou outro.
2. Um ataque básico que realmente aplica dano concede `ManaOnAttack` ao atacante uma única vez pelo hit aplicado.
3. Um hit direto válido de ataque básico ou especial concede `ManaOnHitTaken` ao receptor; dano de status não usa essa fonte.
4. A regeneração acumula tempo de combate e avança em passos fixos configuráveis; o componente não possui Tick próprio.
5. Toda adição é limitada a `0–100`. Ao alcançar `100`, o componente tenta o especial imediatamente.
6. Sem alvo válido, com a unidade morta, fora de combate ou Atordoada, o cast é rejeitado e a Mana continua em `100`.
7. Início de combate e eventos relevantes do coordenador — dano, cura, status aplicado/removido, movimento, morte e mudança do board — reavaliam unidades com Mana cheia. Não existe polling dedicado de especial por quadro.
8. Só um efeito positivo realmente aplicado confirma o cast. Apenas depois dessa confirmação a Mana é reduzida em `100` e o evento de especial confirmado é emitido.

A seleção dos alvos dos especiais de teste também é determinística: dano escolhe o inimigo válido mais próximo; cura escolhe o aliado válido com menor proporção de Vida; empates usam o `InstanceId` estável.

### Ciclo, snapshot e observabilidade

- `BeginCombat` habilita geração/regeneração e reavalia Mana cheia;
- `EndCombat` interrompe geração e limpa o acumulador de regeneração;
- `ResetForPreparation` retorna Mana a `0`;
- `RestoreMana` permite restauração autoritativa sem executar especial como efeito colateral; durante combate a restauração exige autorização explícita;
- `FNSPersistentUnitState::GameplayV2Mana` torna capturas de board e scouting snapshot-friendly;
- `OnManaChanged`, `OnManaFull` e `OnSpecialConfirmed` são os eventos atuais para UI, testes e integração;
- a ficha de inspeção mostra `MANA  atual / máxima`, barra normalizada e a definição do especial de protótipo.

## PROTOTYPE_TUNING / NOT_FINAL_BALANCE

Os números abaixo nasceram como defaults para provar o fluxo da Fase 6C. **NÃO SÃO BALANCEAMENTO FINAL**: o default comum fica em `NSGameplayV2Tuning`, enquanto as configurações individuais runtime ficam em `MeuProjeto/Content/Data/Cards/powerful_family_cards.json` e `MeuProjeto/Content/Data/Cards/round_table_cards.json`.

| Campo | Valor provisório |
| --- | ---: |
| `ManaOnAttack` | `25` por ataque básico com dano aplicado |
| `ManaOnHitTaken` | `15` por hit direto válido recebido |
| `PassiveManaRegen` | `5` Mana/s |
| passo de regeneração | `0,25 s` (`1,25` Mana por passo) |

`MaxMana = 100` e `SpecialCost = 100` não pertencem ao tuning provisório: são regras canônicas fechadas.

Na **Ordem do Chefe** do Don Rato, a camada nomeada multiplica provisoriamente por `1,25` as três fontes de Mana do aliado durante `5 s`. Multiplicador e duração são `PROTOTYPE_TUNING / NOT_FINAL_BALANCE`; a habilidade reutiliza o mesmo `UNSManaComponent` e não cria um segundo sistema de Mana.

## Campos individuais ainda não fechados

Os seguintes valores continuam sem balanceamento final. Poderosa Família, Távola Redonda, Era do Vapor e Terras do Faraó possuem números individuais provisórios nos dados de seus 10 cards por facção; esses números tornam 6D-1, 6D-2, 6D-3 e 6D-4 jogáveis, mas permanecem `PROTOTYPE_TUNING / NOT_FINAL_BALANCE`:

- `ManaOnAttack` — **PENDENTE DE BALANCEAMENTO**;
- `ManaOnHitTaken` — **PENDENTE DE BALANCEAMENTO**;
- `PassiveManaRegen` — **PENDENTE DE BALANCEAMENTO**.

Também permanecem pendentes quaisquer modificadores numéricos de Aceleração de Mana definidos por Guerreiros ou poderes de facção.

Os valores e especiais individuais dos 10 Guerreiros de Terras do Faraó foram integrados na **Fase 6D-4**. As fixtures genéricas da 6C continuam preservadas apenas para testar a infraestrutura; as quatro facções já usam ataques básicos, configurações de Mana e especiais oficiais no runtime, totalizando `10/10/10/10 = 40` Guerreiros V2.

## Validação técnica e visual executada

As suítes relacionadas a Mana foram executadas em runtime real `-game -RenderOffscreen` no mapa `/Game/Core/L_Board25D_Prototype`:

| Suíte | Checks | Resultado |
| --- | ---: | --- |
| `Phase6CManaTest` | `32` | **SUCCESS** |
| `Phase6CSpecialAbilityTest` | `18` | **SUCCESS** |
| `Phase6CRoundResetTest` | `39` | **SUCCESS** |
| `Phase6CIntegrationTest` | `47` | **SUCCESS** |

Essas suítes comprovam, entre outros pontos, autoridade, geração após hit válido, exclusão de dano de status, regeneração em passo fixo, cap, retenção sem alvo, restauração de snapshot, cast aplicado antes do consumo, reavaliação por evento, telemetria de ciclo e reset entre rodadas.

Evidência final: `TestLogs/Rework25D/Phase6C/20260823-2240-final-verification/`. O conjunto completo das oito suítes da Fase 6C encerrou com **8/8 SUCCESS, 245 checks e 0 marcador de falha**.

### Evidência visual de Mana

| Estado validado no runtime | Captura atual |
| --- | --- |
| ganho por hit válido, Mana `50` e Pressão `9,2` no receptor | `Steam_ManaGainPressure_639231311889860000.png` |
| Mana `100`, sem alvo, cast rejeitado e Mana retida | `Steam_ManaFullNoTarget_639231312361580000.png` |
| auto-special aplicado, Mana `100 → 0` | `Steam_AutoSpecial_639231312524460000.png` |

Os logs em `TestLogs/Rework25D/Phase6C/20260823-visual-final/` encerraram esses cenários com `PHASE6C_VISUAL_AUDIT_SUCCESS` no mapa `/Game/Core/L_Board25D_Prototype`. As imagens estão em `MeuProjeto/Saved/TestLogs/Phase6CVisual/`.

A validação visual dedicada e o fechamento pós-6D estão concluídos. Nenhum resultado altera valores `PROTOTYPE_TUNING / NOT_FINAL_BALANCE` para regra definitiva.

## Aplicação e validação na Fase 6D-1

`PowerfulFamilyV2Test` executou os dez Guerreiros por meio do fluxo real `AddManaForTest(100) → seleção válida → special confirmado → Mana 0`. O resultado final foi **SUCCESS — 222 checks**, incluindo exatamente uma confirmação por Guerreiro e preservação do custo canônico de `100`.

O Milestone D também validou no runtime `/Game/Core/L_Board25D_Prototype` uma formação com os dez vivos, seis auto-specials observados e estados de Mana `0/50/75`. Evidências: `TestLogs/Rework25D/Phase6D1/20260824-audit-fixes/PowerfulFamilyV2Test-audit.log`, `TestLogs/Rework25D/Phase6D1/20260824-visual-final/D_FullCombatManaSpecials.log` e `TestLogs/Rework25D/Phase6D1/D_FullCombatManaSpecials.png`.

Esse resultado é o gate histórico da **6D-1**. Ele não aprova valores individuais como balanceamento final e não substitui `PrototypePrimitive3D` por arte final; a promoção posterior da Távola é registrada separadamente abaixo.

## Aplicação e validação na Fase 6D-2

`RoundTableV2Test` executou os dez Guerreiros da Távola pelo fluxo real de Mana e especial automático. O resultado final foi **SUCCESS — 218 checks**, incluindo exatamente dez `SpecialId` registrados, custo canônico de `100`, retenção quando aplicável, confirmação única de casts multi-hit e interação com Igualdade sem stacking.

O Milestone E validou os dez vivos, dez especiais configurados, efeitos ativos e estados de Mana `50/75` no mapa `/Game/Core/L_Board25D_Prototype`. Merlin acelera as fontes normais de Mana, sem ganho instantâneo. Evidências em `TestLogs/Rework25D/Phase6D2/`.

Esse resultado é a fotografia histórica do gate **6D-2**. Não aprova números individuais como balanceamento final e não substitui `PrototypePrimitive3D` por arte final; Era do Vapor e Terras do Faraó foram promovidas posteriormente.

## Aplicação e validação nas Fases 6D-3 e 6D-4

`SteamV2Test` passou com `207` checks e `PharaohV2Test` passou com `272` checks. Os vinte Guerreiros finais confirmaram auto-special, retenção quando não havia condição válida, consumo único após confirmação e integração com Pressão/Eternidade. O fechamento global validou 40 configurações de Mana e 40 especiais, sem fixture genérica como habilidade oficial. Evidências: `TestLogs/Rework25D/Phase6D3/` e `TestLogs/Rework25D/Phase6D4/`.
