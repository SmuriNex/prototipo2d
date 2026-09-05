---
aliases:
  - Poderosa Familia V2
tags:
  - dimensional-collision
  - rework25d
  - faccoes-v2
---

# Poderosa Família V2

> [!success] FASE 6D-1 — IMPLEMENTADA
> 10 Guerreiros oficiais. Identidade: **Dano / Economia**. Poder: **Fortuna**. O roster, seus ataques básicos, Mana e dez estratégias especiais estão implementados e validados sobre a infraestrutura 6C. Este foi o gate da **6D-1**; a Fase 6D está concluída com 40 Guerreiros. Números provisórios permanecem `PROTOTYPE_TUNING / NOT_FINAL_BALANCE`.

[[Facções V2|← Índice de Facções]] · [[Poderes de Facção#Poderosa Família — Fortuna|Fortuna]] · [[Sistema de Mana]] · [[Efeitos do Gameplay V2]]

## Contrato runtime da 6D-1

- existem exatamente 10 cards `Active` da Poderosa Família e 10 entradas no deck;
- `CardId` e `SpecialId` da tabela abaixo são identidades estáveis do conteúdo;
- todos possuem ataque básico, Mana de `0` a `100` e especial automático de custo `100` quando houver condição válida;
- Mana só é consumida após confirmação de efeito aplicado; sem alvo/condição válida permanece em `100`;
- cada `SpecialId` resolve uma estratégia registrada; não há fallback silencioso para os especiais genéricos de debug da 6C;
- a apresentação runtime usa `PrototypePrimitive3D`; personagens 3D finais não fazem parte da 6D-1.

| # | Guerreiro | `CardId` estável | Papel | Ataque básico | Especial / `SpecialId` estável | Regra implementada |
| ---: | --- | --- | --- | --- | --- | --- |
| 1 | **Capo dei Capi** | `powerful_family_caporegime` | Duelista | soco de curta distância | **Presas do Chefe** / `family_presas_do_chefe` | mordida que remove o Escudo atual e ignora somente uma fração configurada da Defesa |
| 2 | **Don Rato** | `powerful_family_don` | Suporte | pistola de dano de suporte | **Ordem do Chefe** / `family_ordem_do_chefe` | fortalece o aliado elegível mais próximo e acelera temporariamente sua geração de Mana por camada nomeada |
| 3 | **Esattore** | `powerful_family_loan_shark` | Duelista | socos | **Extorsão** / `family_extorsao` | ataca inimigo próximo, aplica `Marked` e tenta transferir `1` Gold real do adversário |
| 4 | **Contabile** | `powerful_family_accountant` | Suporte | pistola de baixo dano | **Lavagem Estratégica** / `family_lavagem_estrategica` | concede bônus temporário considerado exclusivamente por Fortuna |
| 5 | **Guarda Roedor** | `powerful_family_bodyguard` | Tank | espingarda de alvo único | **Proteção Particular** / `family_protecao_particular` | aplica Escudo em si e Provocação/Taunt nos inimigos elegíveis |
| 6 | **Executor da Família** | `powerful_family_executor` | Assassino | golpe com o rabo | **Marcado pra Morrer** / `family_marcado_para_morrer` | salta para o inimigo elegível de menor Vida absoluta, causa dano alto e recebe bônus contra `Marked` |
| 7 | **Ratteo** | `powerful_family_gunslinger` | Atirador | pistola pesada, lenta e forte | **Tiro ao Alvo** / `family_tiro_ao_alvo` | três disparos fortes com crítico resolvido por hit dentro de um único cast |
| 8 | **Provenzano** | `powerful_family_dock_gunner` | Atirador | Thompson rápida, com menor dano por bala | **Eliminação Total** / `family_eliminacao_total` | rajada rápida em um inimigo; `Marked` aumenta o dano configurado |
| 9 | **Rato do Beco** | `powerful_family_alley_brawler` | Tank / Duelista | empurrão | **Brutamonte da Rua** / `family_brutamonte_da_rua` | investe, atinge, empurra e aplica `Marked` aos inimigos elegíveis no impacto |
| 10 | **Consigliere** | `powerful_family_consigliere` | Suporte | pistola de dano reduzido | **Jurado de Morte** / `family_jurado_de_morte` | aplica `Marked` usando provisoriamente o seletor determinístico `HighestHealthEnemy` |

## Coerência do roster

Fortuna cria tensão entre gastar e guardar Gold. `Marked` conecta Consigliere, Esattore e Rato do Beco aos finalizadores Executor da Família e Provenzano. Isso não obriga toda composição a usar todas essas peças.

### Gold real e Fortuna temporária

Extorsão usa a carteira oficial local/bot. Se o adversário tiver `0`, dano e `Marked` continuam válidos, mas nenhuma transferência ocorre; o saldo nunca fica negativo. Quando `1` Gold é transferido, os dois lados notificam o coordenador e Fortuna é recalculada.

Lavagem Estratégica obedece ao contrato:

```text
EffectiveGoldForFortune
=
RealGold
+
TemporaryFortuneGoldBonus
```

O bônus é nomeado por jogador/origem, substituível e temporário. Ele fortalece apenas Fortuna, não compra cards, não pode ser gasto, não altera permanentemente `RealGold` e é removido na expiração/cleanup.

### Seletor provisório do Consigliere

Enquanto o design de “melhor inimigo para execução” não definir uma heurística final, Jurado de Morte usa `HighestHealthEnemy`: maior Vida entre os inimigos elegíveis dentro do alcance, com desempate determinístico compartilhado. Essa política está isolada no `TargetSelector` e marcada como `PROTOTYPE_TUNING / NOT_FINAL_BALANCE`; não deve ser escondida dentro da estratégia nem tratada como decisão final.

## Estado da implementação

A **Fase 6D-1 está implementada** no runtime autoritativo e no backend funcional `PrototypePrimitive3D`. Távola Redonda, Era do Vapor e Terras do Faraó avançaram depois nas 6D-2, 6D-3 e 6D-4. O runtime atual possui 40 Guerreiros V2; esta seção preserva as evidências próprias do gate 6D-1.

| Gate da 6D-1 | Evidência atual |
| --- | --- |
| build `MeuProjetoEditor Win64 Development` | **SUCCESS** — `TestLogs/Rework25D/Phase6D1/20260824-final/Build.log` |
| contrato funcional dos 10 Guerreiros | **SUCCESS — 222 checks** — `TestLogs/Rework25D/Phase6D1/20260824-regression-final/PowerfulFamilyV2Test.log` |
| matriz de regressão do escopo | **20/20 SUCCESS** — 8 suítes 6C, suíte da Família e 11 regressões de gameplay |
| galeria ativa transitória no fechamento histórico da 6D-1 | **SUCCESS** — `59/59` identidades, `15` capturas, política então vigente `4/4/4/3`, Família `PrototypePrimitive3D`, arte final `false` |
| runtime correto | **SUCCESS** em `/Game/Core/L_Board25D_Prototype` |
| Milestone A — roster oficial de 10 | `TestLogs/Rework25D/Phase6D1/A_Roster10.png` |
| Milestone B — cadeia de `Marked` | `TestLogs/Rework25D/Phase6D1/B_MarkedChain.png` |
| Milestone C — Esattore, Contabile e Fortuna | `TestLogs/Rework25D/Phase6D1/C_EconomyFortune.png` |
| Milestone D — combate, Mana e especiais | `TestLogs/Rework25D/Phase6D1/D_FullCombatManaSpecials.png` |

Matriz de regressão: `TestLogs/Rework25D/Phase6D1/20260824-regression-final/`. A contagem `20/20` se refere ao gate funcional definido para a 6D-1; o `VisualGalleryTest` adicional também passou, mas não altera essa contagem. Suas três páginas da Família ficam em `TestLogs/Rework25D/Phase6D1/20260824-final/ActiveRuntimeGallery/`.

A suíte comprova roster `10`, auto-special dos dez, consumo de Mana após confirmação, `Marked` sem stacking e com expiração/cleanup, Defesa parcialmente ignorada pelo Capo, aceleração de Mana do Don, transferência oficial de Gold e recálculo de Fortuna, Gold temporário não gastável, Shield/Taunt e consumidores de `Marked`. Os quatro cenários visuais terminaram com marcador de sucesso no mapa 2.5D.

As capturas mostram primitives e acessórios de debug. Elas comprovam leitura funcional, identidade, seleção e estados de gameplay; **não são arte final**. A Fase 6D foi consolidada como concluída no checkpoint pós-6D.

## Limites

Danos, durações, porcentagens, alcances, Escudo, Provocação, Crítico, bônus de Mana, bônus temporário de Fortuna e distâncias de movimento permanecem `PROTOTYPE_TUNING / NOT_FINAL_BALANCE`. São canônicos o intervalo de Mana `0–100`, custo `100`, os três hits de Tiro ao Alvo e a tentativa de transferência de `1` Gold da Extorsão. Consulte [[Pendências de Balanceamento]].
