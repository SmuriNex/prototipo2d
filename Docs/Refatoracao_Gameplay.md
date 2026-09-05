# Refatoração de gameplay

> [!note] ARQUITETURA DE RUNTIME ATÉ A FASE 6D
> As autoridades e garantias transacionais continuam válidas no Rework. As Fases 6C e 6D estão concluídas, incluindo o roster oficial de `40 Guerreiros V2`. 7A + 7B estão implementadas tecnicamente; 7C–7H permanecem pendentes.

## Autoridades e responsabilidades

- `UNSCardCatalogSubsystem`: carrega e valida cartas, Facções, raridades e balanceamento JSON.
- `UNSDeckComponent`: mantém mão, descarte e instâncias implantadas; compra do pool infinito por raridade.
- `UNSCardActionComponent`: transações de posicionamento, suporte, fusão, venda e Base.
- `UNSBoardStateComponent`: autoridade de ocupação e limites do tabuleiro apresentado.
- `UNSCombatCoordinatorComponent`: unidades, alvos, combate, efeitos e sinergias recalculadas sem empilhamento por frame.
- `FNSPersistentPlayerBoard`: estado durável de cada um dos oito participantes.
- `FNSCombatBoardSnapshot`: fotografia temporária para entrar numa arena, lutar e restaurar sem duplicatas.
- `ANSBoardGameMode`: fases, bots, pareamento, scouting, troca de arena e resolução.
- `NSFormationTransform`: única função de espelhamento horizontal, reversível e preservando linhas/espaçamento.

## Fluxo transacional

Uma ação valida fase, propriedade, carta, alvo, célula, limite e saldo antes de alterar o estado. Se uma etapa falha, Actor, Ouro, mão e instância implantada permanecem iguais. Essa regra vale para a quinta unidade, fusão e venda.

## Fluxo de combate

Na Preparação, os oito tabuleiros existem de forma persistente. Ao defender, o jogador permanece em sua arena. Ao atacar, o GameMode fotografa o tabuleiro local, apresenta a arena real do defensor, instancia a defesa e leva somente Soldados, até quatro Guerreiros e buffs ofensivos vinculados/globais. A formação atacante é espelhada; a Base do atacante não viaja. Ao terminar, a arena e a formação locais são restauradas do snapshot.

No contrato canônico atual, atacante e defensor não recebem vantagem ou penalidade automática apenas por seus papéis. O antigo `Momentum de Invasão` e a antiga regra de defensor receber `×1,5` de dano são legado e não constituem regra vigente. Se algum caminho do runtime ainda aplicar essa assimetria, ele deve ser corrigido na integração da Fase 7. Consulte [[Ataque_Defesa_Formacoes]] e [[Phase 7D - Base Dano Ranking]].

## Dados

```text
Content/Data/
├── Cards/pharaoh_cards.json
├── Cards/powerful_family_cards.json
├── Cards/round_table_cards.json
├── Cards/steam_cards.json
├── Decks/pharaoh_deck.json
├── Decks/powerful_family_deck.json
├── Decks/round_table_deck.json
├── Decks/steam_deck.json
├── Balance/gameplay_balance.json
├── Combat/status_effects.json
└── Visual/prototype_primitive_profiles.json
```

`FNSCardDefinition` guarda `FactionId`, raridade, peso, custo e atributos permanentes. `FNSCardInstance` guarda somente identidade e estado de partida: nível, cópias e buffs.

## Critério para uma nova carta

1. Criar ID estável e metadados completos no JSON da Facção.
2. Definir uma das três raridades vigentes e seu custo atual: Comum `3`, Incomum `5` ou Rara `7`. Épica e Lendária não são válidas no Gameplay V2.
3. Implementar regra fora do HUD.
4. Adicionar cenário automatizado determinístico com rollback inválido.
5. Validar legibilidade visual sem painel quadrado persistente ou microdetalhe difícil de animar.

## Testes

As evidências e regressões do Rework são registradas nas notas de cada fase, especialmente [[Phase4_BoardSpatialInteraction]], [[Phase5_Combat25D]] e [[Fase 6D - Matriz dos 40 Guerreiros V2]]. As Fases 6C e 6D estão concluídas; 7A + 7B possuem testes/runtime atuais, enquanto os critérios integrais de [[Phase 7H - E2E]] permanecem futuros.
