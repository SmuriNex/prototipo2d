# Facções, pool infinito e raridades

## Regra oficial

“Deck” é apenas um nome legado interno em algumas classes. Na interface e no GDD, o jogador escolhe uma **Facção**. Ela oferece um pool infinito: comprar nunca reduz estoque e todas as definições continuam disponíveis durante a partida.

## Algoritmo de compra

1. Sortear raridade com pesos globais: Comum 55, Incomum 28, Rara 13, Épica 4.
2. Reunir cartas da Facção e raridade escolhidas.
3. Sortear uma delas proporcionalmente a `draw_weight`.
4. Criar uma nova `FNSCardInstance` com identidade própria.

Não existe Lendária. A abertura não força 3 Guerreiros, 1 Suporte e 1 Campo, nem um par. A única proteção é refazer uma compra se a mão inicial terminaria somente com Suportes.

## Raridade não é custo

Raridade controla frequência. Custo controla decisão econômica imediata. Uma carta Rara pode custar 2 se for situacional e uma Comum pode custar 4 se exigir investimento para operar. O teste de balanceamento valida faixa 0–8 e piso 3 para Épicas, sem impor uma fórmula artificial.

## Extensão

Para adicionar uma Facção: incluir suas definições com `faction_id`, garantir ao menos uma carta de cada raridade, registrar tema/Base no catálogo e executar `FactionPoolTest` e `RarityBalanceTest`.
