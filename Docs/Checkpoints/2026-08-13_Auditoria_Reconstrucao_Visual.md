# Auditoria — Reconstrução visual e limpeza de sistemas

> [!warning] CHECKPOINT HISTÓRICO — BETA 2 / ARTE 2D
> Preservado como evidência anterior ao Rework 2.5D. Consulte [[Arquitetura 2.5D]].

Data: 2026-08-13  
Projeto: **Dimensional Collision**  
Escopo: preservar a gameplay de Guerreiros, remover Campo/Campeão e reconstruir a apresentação por fases.

## Estado confirmado antes de alterar

- Quatro facções, 60 Guerreiros ativos e 16 cartas de Campo ativas nos quatro manifests.
- O loop de preparação, combate, ouro, compra, venda, fusão, Base, PvP, Conselho e sinergias está concentrado principalmente em `Board`, `Cards`, `Combat`, `Strategy` e `UI`.
- O catálogo de cartas, os componentes de Deck/Ações e o `GameMode` são as fontes de verdade do fluxo de cartas.
- O HUD UMG é o caminho visual ativo; o HUD Canvas continua apenas como fallback legado.
- O pipeline de unidades usa `UNSVisualCatalogSubsystem`, regiões de atlas, `UNSBoardUnitVisualComponent` e `UNSUnitVisualWidget`; o contrato de arte existente é `Docs/Direcao_de_Arte_2D.md`.

## Dependências a remover

| Sistema | Cobertura encontrada | Plano seguro |
|---|---:|---|
| Cartas de Campo | 16 dados ativos, `ANSBoardField`, estado de tabuleiro, ações, interação, bots, HUD, persistência e testes | retirar primeiro dos dados/pool e então remover os caminhos de spawn, venda, fusão, reposicionamento e snapshot |
| Campeão | 37 arquivos com referências: token, drag, stats, VFX, áudio, bot, UI, persistência e telemetria | remover token e marcas do estado primeiro; depois desligar multiplicadores, drag, visual, testes e telemetria |

## Sistemas que não podem ser afetados

- Guerreiros, soldados normais, 4 slots de Guerreiro, base e evolução;
- economia, compra, venda e fusão de Guerreiros;
- fases de preparação/combate/resultado, ataque/defesa/PvP e visualização inimiga;
- raridades, atributos, status, sinergias e Conselho de Guerra.

## Riscos e decisões

1. Campo não será apenas ocultado: o objetivo é reduzir dados ativos para zero e eliminar fluxos que esperam `ENSCardType::Field`.
2. O enum pode conservar um valor legado somente enquanto for necessário ler saves antigos; ele não poderá aparecer em deck, loja, mão, bot ou tabuleiro.
3. A remoção do Campeão será feita sem confundir identificadores de personagens cujo nome contém `Champion` (por exemplo, `pharaoh_desert_champion`): são nomes de cartas, não o sistema de token.
4. O novo padrão visual será validado primeiro em Terras do Faraó, com fotos de runtime e validação de frames, antes de atingir as outras facções.

## Evidências antes da refatoração

- `DATA_LOAD_TEST_SUCCESS`: 76 cartas, 4 facções, 60 Guerreiros e 16 Campos ativos.
- `WARRIORROSTERVALIDATIONTEST_SUCCESS`: 60 Guerreiros e distribuição 12/12/12/12/12 de papéis.
- `NEWWARRIORVISUALINTEGRITYTEST_SUCCESS`: 60 VisualIds atuais têm retrato, tabuleiro, VFX e fallback controlado.

Nenhum asset novo foi aceito nesta auditoria. A primeira entrega visual será uma prova de conceito StyleLocked revisada no jogo, não uma troca indiscriminada de sprites.
