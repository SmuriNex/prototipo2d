# Refatoração de gameplay

## Autoridades e responsabilidades

- `UNSCardCatalogSubsystem`: carrega e valida cartas, Facções, raridades e balanceamento JSON.
- `UNSDeckComponent`: mantém mão, descarte e instâncias implantadas; compra do pool infinito por raridade.
- `UNSCardActionComponent`: transações de posicionamento, suporte, fusão, venda, Campeão e Base.
- `UNSBoardStateComponent`: autoridade de ocupação e limites do tabuleiro apresentado.
- `UNSCombatCoordinatorComponent`: unidades/Campos, alvos, combate, Momentum e sinergias recalculadas sem empilhamento por frame.
- `FNSPersistentPlayerBoard`: estado durável de cada um dos oito participantes.
- `FNSCombatBoardSnapshot`: fotografia temporária para entrar numa arena, lutar e restaurar sem duplicatas.
- `ANSBoardGameMode`: fases, bots, pareamento, scouting, troca de arena e resolução.
- `NSFormationTransform`: única função de espelhamento horizontal, reversível e preservando linhas/espaçamento.

## Fluxo transacional

Uma ação valida fase, propriedade, carta, alvo, célula, limite e saldo antes de alterar o estado. Se uma etapa falha, Actor, Ouro, mão e instância implantada permanecem iguais. Essa regra vale para a quinta unidade, terceiro Campo, fusão, venda e Campeão.

## Fluxo de combate

Na Preparação, os oito tabuleiros existem de forma persistente. Ao defender, o jogador permanece em sua arena. Ao atacar, o GameMode fotografa o tabuleiro local, apresenta a arena real do defensor, instancia a defesa e leva somente Soldados, até quatro Guerreiros, Campeão e buffs ofensivos vinculados/globais. A formação atacante é espelhada; Base, Campos e auras territoriais do atacante não viajam. Ao terminar, a arena e a formação locais são restauradas do snapshot.

Invasores recebem Momentum por 3 s: +12% movimento, +10% velocidade de ataque e 35% de resistência à duração de controle. Campos defensores continuam relevantes e podem ser alvos quando bloqueiam o caminho, sem garantir vitória.

## Dados

```text
Content/Data/
├── Cards/pharaoh_cards.json
├── Cards/steam_cards.json
├── Decks/pharaoh_deck.json
├── Decks/steam_deck.json
└── Balance/gameplay_balance.json
```

`FNSCardDefinition` guarda `FactionId`, raridade, peso, custo e atributos permanentes. `FNSCardInstance` guarda somente identidade e estado de partida: nível, cópias, buffs e marca de Campeão.

## Critério para uma nova carta

1. Criar ID estável e metadados completos no JSON da Facção.
2. Definir uma das quatro raridades e custo coerente com impacto, não apenas raridade.
3. Implementar regra fora do HUD.
4. Adicionar cenário automatizado determinístico com rollback inválido.
5. Validar legibilidade visual sem painel quadrado persistente ou microdetalhe difícil de animar.

## Testes

Os dez testes obrigatórios estão no `README.md`. Além deles, regressões cobrem dados, Suportes, Campos, fusão, combate e loop de oito participantes. Capturas são produzidas com `BoardVisualTest` e inspecionadas antes da entrega.
