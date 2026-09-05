---
aliases:
  - Poderes de Faccao
tags:
  - dimensional-collision
  - rework25d
  - faccoes-v2
---

# Poderes de Facção

> [!important] DESIGN CANÔNICO + INFRAESTRUTURA DA FASE 6C
> Pressão, Eternidade, Igualdade e Fortuna possuem um núcleo funcional comum implementado e aprovado pelas validações automatizada e visual da Fase 6C. O checkpoint pós-6D encerrou formalmente essa fase. Todas as fórmulas usadas para exercitar o núcleo continuam marcadas `PROTOTYPE_TUNING / NOT_FINAL_BALANCE`.

> [!success] FASE 6D-1 — PODEROSA FAMÍLIA IMPLEMENTADA
> Fortuna continua global e orientada a eventos. Esattore altera Gold real pela carteira oficial; Contabile altera temporariamente somente o Gold efetivo lido por Fortuna.

> [!success] FASE 6D-2 — TÁVOLA REDONDA IMPLEMENTADA
> Igualdade continua sendo uma única camada global da 6C. A Távola apenas fornece dez unidades com atributos variados para a referência; a troca remove a camada anterior e não acumula bônus.

> [!success] FASE 6D-3 — ERA DO VAPOR IMPLEMENTADA
> Pressão usa o receptor real escolhido em Preparação e injeta um contexto genérico no especial. A categoria declarativa de cada card controla qual grandeza pode escalar; quantidade de alvos, raio e exatamente dois summons não são alterados.

> [!success] FASE 6D-4 — TERRAS DO FARAÓ IMPLEMENTADA
> Eternidade reage às mortes elegíveis dos dez Guerreiros Faraó reais, gera uma Alma por morte sem duplicação e aplica a camada atual ao receptor provisório. Os quatro poderes estão integrados aos 40 Guerreiros V2; a Fase 6D está concluída.

[[Gameplay V2|← Gameplay V2]] · [[Sistema de Mana]] · [[Facções V2]] · [[Pendências de Balanceamento]]

| Facção | Especialidade | Poder |
| --- | --- | --- |
| [[Era do Vapor V2|Era do Vapor]] | Tank / Resistência | **Pressão** |
| [[Terras do Faraó V2|Terras do Faraó]] | Regeneração / Sobrevivência | **Eternidade** |
| [[Távola Redonda V2|Távola Redonda]] | Mana / Adaptação | **Igualdade** |
| [[Poderosa Família V2|Poderosa Família]] | Dano / Economia | **Fortuna** |

Especialidade é tendência, não composição obrigatória.

## Arquitetura comum implementada

`UNSGameplayV2CoordinatorComponent`, pertencente ao `ANSBoardGameMode`, é o ponto autoritativo e orientado a eventos dos quatro poderes. Uma tabela de `FPowerDefinition` associa cada facção a handlers de preparação, início/fim de combate, eventos de combate, seleção, mudança de Ouro e entrada/saída de unidade. Assim, a lógica não fica espalhada em cadeias de `if Faction == ...`.

O coordenador:

- registra explicitamente jogador, facção, Ouro e unidades por `InstanceId` estável, sem inferir ownership a partir da representação visual ou do espelhamento de scouting;
- consome o stream tipado já existente de `UNSCombatCoordinatorComponent`;
- mantém estado por jogador e expõe `FNSGameplayV2FactionDebugSnapshot` para UI/testes;
- emite eventos tipados de mudança de Pressão/receptor, geração de Alma/receptor, referência/modificador de Igualdade, Fortuna e reset;
- aplica modificadores por fontes nomeadas e substituíveis (`GameplayV2.Faction.Eternity`, `Equality` e `Fortune`), sem alterar atributos base;
- limpa recursos e camadas temporárias no fim do combate e no reset da partida.

Pressão usa `FNSGameplayV2SpecialPowerContext`, um contexto genérico entregue ao especial. Eternidade, Igualdade e Fortuna usam `FNSGameplayV2StatModifier`, cuja estrutura já suporta Vida máxima, Ataque, Defesa, Velocidade de Ataque, Movimento, Alcance, Chance/Dano Crítico e Roubo de Vida. Os tipos são genéricos; os efeitos escolhidos abaixo são somente os protótipos atuais.

## Era do Vapor — Pressão

```text
dano recebido por unidades Vapor durante a rodada
                         ↓
                Pressão acumulada
                         ↓
especial de 100 Mana do Receptor da Pressão é fortalecido
```

- na Preparação, o jogador escolhe **uma** unidade da Era do Vapor como Receptor da Pressão;
- o receptor pode ser alterado entre rodadas;
- o dano recebido pelas unidades Vapor acumula Pressão durante a rodada;
- quando o receptor executa seu especial de 100 Mana, a Pressão fortalece esse especial;
- o tipo de fortalecimento depende do especial e pode afetar dano, cura, duração, área, intensidade ou resistência de summon quando aplicável.

Limite, ganho por dano, consumo e multiplicadores: **PENDENTE DE BALANCEAMENTO**. A lista de possíveis tipos não autoriza aplicar todos eles a todo especial.

### Núcleo implementado

- somente `DamageApplied > 0` em unidade registrada do jogador e da Era do Vapor acumula Pressão;
- a seleção por `InstanceId` é aceita somente na Preparação e somente para um Guerreiro vivo/elegível da própria facção;
- no início do combate, a escolha válida é congelada como receptor ativo daquela rodada;
- o receptor recebe `ResourceAmount`, `Scalar` e política de consumo no contexto do seu especial;
- Pressão só é consumida depois do callback de cast confirmado; cast rejeitado preserva Mana e Pressão;
- fim de combate zera Pressão e invalida o receptor ativo, mas preserva a escolha de preparação enquanto a unidade continuar válida.

### PROTOTYPE_TUNING / NOT_FINAL_BALANCE — Pressão

| Campo | Valor provisório |
| --- | ---: |
| contribuição | `dano aplicado × 1,0` |
| cap | `100` |
| scalar do especial | `1 + Pressão × 0,005` |
| consumo confirmado | `100%` do recurso entregue no contexto |

Esses valores existem somente para validação funcional. **NÃO SÃO BALANCEAMENTO FINAL.**

## Terras do Faraó — Eternidade

```text
unidade da facção morre
          ↓
         Alma
          ↓
outra unidade é fortalecida
```

Eternidade sustenta regeneração, sobrevivência, desgaste e a fantasia de vida e morte da facção.

- a morte de uma unidade das Terras do Faraó produz uma Alma;
- a Alma fortalece outra unidade;
- a forma exata de escolher o receptor não foi aprovada;
- o fortalecimento exato e seus números não foram aprovados.

Regra definitiva de seleção do receptor: **PENDENTE DE DESIGN**. Valores e escalas: **PENDENTE DE BALANCEAMENTO**. A política temporária da Fase 6C está explicitada abaixo.

### Núcleo implementado

- o evento tipado `UnitDied` gera uma Alma apenas para a morte de uma unidade registrada das Terras do Faraó;
- o `InstanceId` morto é contado no máximo uma vez por combate;
- a escolha do receptor está isolada em uma estratégia substituível;
- o protótipo usa explicitamente `StableFirstEligible`: primeira unidade viva/elegível da mesma facção e jogador após ordenação determinística por `InstanceId`;
- a camada de Eternidade anterior é removida antes de reaplicar o total de Almas, evitando duplicação;
- fim de combate limpa Alma, receptor, mortes processadas e modificador.

### PROTOTYPE_TUNING / NOT_FINAL_BALANCE — Eternidade

| Campo | Valor provisório |
| --- | ---: |
| política de receptor | `StableFirstEligible` |
| cap de Almas | `5` |
| camada por Alma | `+0,03` de Defesa efetiva |

A infraestrutura do modificador não limita Eternidade à Defesa; essa é apenas a camada temporária usada para provar o fluxo. Política, atributo e números definitivos continuam pendentes e serão substituíveis sem reescrever o poder.

## Távola Redonda — Igualdade

- durante a Preparação, o jogador escolhe **uma** unidade da Távola como referência;
- a referência pode ser trocada entre rodadas;
- o sistema identifica o atributo mais forte da unidade escolhida;
- as demais unidades recebem um benefício baseado nesse atributo.

A diversidade de atributos entre os Guerreiros é intencional e essencial para a decisão. Igualdade não deve homogeneizar o roster.

Fórmula, percentual, critérios definitivos de desempate e limites: **PENDENTES DE BALANCEAMENTO / DESIGN**. É proibido presumir cópia de 100% do atributo sem uma especificação posterior.

### Núcleo implementado

- a referência é selecionável somente na Preparação e precisa ser um Guerreiro vivo/elegível da Távola do próprio jogador;
- a escolha válida é congelada no início do combate;
- o atributo dominante é calculado por valor efetivo dividido por uma referência de comparação central, para não comparar diretamente grandezas incompatíveis;
- os nove atributos atualmente elegíveis são Vida máxima, Ataque, Defesa, Velocidade de Ataque, Movimento, Alcance, Chance de Crítico, Dano Crítico e Roubo de Vida;
- a ordem acima é também o desempate determinístico provisório;
- a referência não recebe seu próprio compartilhamento;
- antes de recalcular ou trocar a referência, a camada anterior é removida de todas as unidades elegíveis, impedindo stacking acidental.

### PROTOTYPE_TUNING / NOT_FINAL_BALANCE — Igualdade

| Campo | Valor provisório |
| --- | ---: |
| fração compartilhada | `0,15` |
| referências de comparação, na ordem de desempate | Vida `1000`; Ataque `100`; Defesa `0,50`; Velocidade de Ataque `2`; Movimento `2`; Alcance `8`; Chance Crítica `0,50`; Dano Crítico `2,5`; Roubo de Vida `0,50` |

Para atributos multiplicativos, o protótipo usa `1 + (valor/referência) × 0,15`; para atributos aditivos, usa `valor × 0,15`. Essa fórmula é apenas prova técnica e **NÃO É BALANCEAMENTO FINAL**.

## Poderosa Família — Fortuna

```text
mais Ouro conservado
        ↓
exército da Poderosa Família mais forte
```

Fortuna cria a decisão econômica entre gastar Ouro para melhorar o board e guardá-lo para fortalecer o exército. Sua especialidade principal é dano, ligada à economia.

Thresholds de `EffectiveGoldForFortune`, multiplicadores, caps e efeito exato por nível: **PENDENTE DE BALANCEAMENTO**.

### Núcleo implementado

- `ANSBoardPlayerState` emite `OnGoldChanged` tanto ao ganhar quanto ao gastar Ouro;
- o coordenador atualiza Fortuna por evento de Ouro, entrada/saída de unidade, Preparação e início do combate, sem recálculo dedicado por quadro;
- uma curva central converte `EffectiveGoldForFortune` em scalar com interpolação linear;
- o atributo afetado é configurável no tuning e a camada anterior sempre é substituída;
- fim de combate remove a camada das unidades, e a Preparação seguinte a recalcula a partir do Ouro vigente.

### Integrações implementadas na Fase 6D-1

- Extorsão do Esattore tenta transferir `1` Gold real pela operação autoritativa `TryTransferGameplayGold`; saldo `0` preserva dano e `Marked`, nunca cria saldo negativo;
- a transferência notifica oficialmente origem e destino, atualiza o snapshot e emite `FortuneChanged` para cada jogador registrado cuja Fortuna precise ser recalculada;
- Lavagem Estratégica do Contabile usa uma fonte temporária nomeada sem alterar a carteira:

```text
EffectiveGoldForFortune
=
RealGold
+
TemporaryFortuneGoldBonus
```

- `TemporaryFortuneGoldBonus` não compra cards, não pode ser gasto, expira e é removido no cleanup;
- todos os dez Guerreiros continuam recebendo a camada global de Fortuna; não existem hooks individuais de Fortuna espalhados pelo roster.

### PROTOTYPE_TUNING / NOT_FINAL_BALANCE — Fortuna

| `EffectiveGoldForFortune` | Scalar provisório |
| ---: | ---: |
| `0` | `1,00` |
| `10` | `1,05` |
| `20` | `1,10` |
| `40` ou mais | `1,20` |

O protótipo usa interpolação linear entre pontos e aplica o scalar ao Ataque. Tanto a curva quanto o atributo são substituíveis e **NÃO SÃO BALANCEAMENTO FINAL**.

## Preparação e debug

Durante a Preparação, o jogador seleciona um Guerreiro e pressiona `F`. A fachada do `ANSBoardGameMode` encaminha a escolha ao handler da facção; somente Pressão e Igualdade aceitam um alvo nesta fase. Scouting e snapshots de combate são somente leitura.

O painel de Sinergias ganhou uma seção temporária de poder de facção:

- Pressão: total e existência do receptor;
- Eternidade: Almas e estado do receptor;
- Igualdade: referência, atributo dominante e magnitude compartilhada;
- Fortuna: `RealGold`, `TemporaryFortuneGoldBonus`, `EffectiveGoldForFortune` e scalar atual.

Essa UI é exclusivamente de debug/protótipo e não define apresentação final.

## Limites e validação

- o coordenador e suas camadas são gameplay autoritativo, mas o estado completo dos poderes ainda não constitui uma solução final de replicação/multiplayer;
- os eventos atuais cobrem as mudanças funcionais dos quatro poderes; uma taxonomia completa de telemetria de solicitação/rejeição/início/fim dos especiais ainda pode ser ampliada;
- build e runtime automatizado usaram `/Game/Core/L_Board25D_Prototype` e passaram;
- as oito suítes da Fase 6C passaram com `245` checks no total;
- `17/17` regressões e `4/4` fluxos `FactionE2E` também passaram;
- a matriz visual específica de Mana/Pressão/Eternidade/Igualdade/Fortuna passou no runtime e gerou sete capturas atuais;
- o checkpoint documental pós-6D registra o fechamento formal da fase; tuning e balanceamento final permanecem fora desse aceite.

### Resultado por poder

| Suíte | Checks | Cobertura principal | Resultado |
| --- | ---: | --- | --- |
| `Phase6CPressureTest` | `28` | troca/lock do receptor, dano, contexto, auto-special, consumo, isolamento e reset | **SUCCESS** |
| `Phase6CEternityTest` | `29` | mortes distintas, policy estável, deduplicação, isolamento, camada e reset | **SUCCESS** |
| `Phase6CEqualityTest` | `34` | troca de referência/atributo, remoção da camada, share abaixo de 100%, base intacta | **SUCCESS** |
| `Phase6CFortuneTest` | `18` | evento de Ouro, curva central, refresh de unidade, camada substituível e ausência de polling | **SUCCESS** |
| `Phase6CIntegrationTest` | `47` | quatro poderes, ownership, isolamento cruzado, snapshots, Mana, UI, telemetria e cleanup | **SUCCESS** |

Evidências principais: `TestLogs/Rework25D/Phase6C/20260823-2240-final-verification/`, `TestLogs/Rework25D/Phase6C/20260823-2242-e2e-final/` e `TestLogs/Rework25D/Phase6C/20260823-visual-final/`.

### Evidência visual por poder

| Poder | Estado validado | Captura atual |
| --- | --- | --- |
| Pressão | ganho após hit válido, total `9,2` e receptor definido | `Steam_ManaGainPressure_639231311889860000.png` |
| Eternidade | morte de Guerreiro, `1` Alma, receptor ativo e camada aplicada | `Pharaoh_EternitySoul_639231312687330000.png` |
| Igualdade | referência definida, modificador compartilhado e camada aplicada | `RoundTable_EqualityReference_639231312852990000.png` |
| Fortuna | Ouro `10`, scalar `×1,05` e Ataque `110,7` | `PowerfulFamily_FortuneGold10_639231322658170000.png` |
| Fortuna após gasto real | Ouro `4`, scalar `×1,02` e Ataque `107,5` | `PowerfulFamily_FortuneGold4_639231322980410000.png` |

As imagens estão em `MeuProjeto/Saved/TestLogs/Phase6CVisual/`. Esses números continuam sendo somente `PROTOTYPE_TUNING / NOT_FINAL_BALANCE`.

### Evidência específica da Fase 6D-1

`PowerfulFamilyV2Test` terminou com **222 checks**, incluindo transferência sem saldo negativo, exatamente um evento oficial de Fortuna para o devedor, atualização de `RealGold`/`EffectiveGoldForFortune`/revisão/scalar e expiração do bônus não gastável do Contabile.

O Milestone C terminou com `PHASE6D1_VISUAL_AUDIT_SUCCESS` no mapa `/Game/Core/L_Board25D_Prototype`: Extorsão alterou Gold `4 → 5`, Contabile forneceu bônus temporário `3`, Gold efetivo ficou `8` e o scalar provisório de Fortuna foi `×1,04`. Esses valores observados são **PROTOTYPE_TUNING / NOT_FINAL_BALANCE**, não balanceamento final. Evidências: `TestLogs/Rework25D/Phase6D1/20260824-visual-final/C_EconomyFortune-fixed.log` e `TestLogs/Rework25D/Phase6D1/C_EconomyFortune.png`.

### Evidência específica da Fase 6D-2

`RoundTableV2Test` terminou com **218 checks**, incluindo referência válida, diversidade de atributos, troca de referência sem stacking e preservação do atributo base. As oito suítes da 6C passaram novamente com **245 checks**.

O Milestone C terminou com `PHASE6D2_VISUAL_AUDIT_SUCCESS`: Merlin aplicou Cegueira, a Mana avançou por aceleração normal `0 → 31,2` e Igualdade exibiu referência definida/compartilhamento `14,790`. Evidências em `TestLogs/Rework25D/Phase6D2/`.

## Escopo restante após o fechamento técnico da Fase 6D

- fórmulas finais dos quatro poderes;
- arte, VFX e UI finais;
- substituição de `PrototypePrimitive3D` por personagens finais.
- fechamento dos valores provisórios de tuning e das decisões de design ainda listadas em [[Pendências de Balanceamento]].

Poderosa Família, Távola Redonda, Era do Vapor e Terras do Faraó pertencem às **6D-1, 6D-2, 6D-3 e 6D-4 concluídas**. Os 40 Guerreiros e seus 40 especiais já integram Fortuna, Igualdade, Pressão e Eternidade. Magnitudes continuam provisórias e poderes antigos permanecem apenas em notas marcadas como legado. A [[Phase7/Phase 7 - Overview|Fase 7]] está consolidada documentalmente e é a próxima fase de implementação.
