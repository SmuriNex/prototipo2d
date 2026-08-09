# Facções, pool infinito e raridades

## Regra oficial

“Deck” é apenas um nome legado interno em algumas classes. Na interface e no GDD, o jogador escolhe uma **Facção**. Ela oferece um pool infinito: comprar nunca reduz estoque. O **manifesto da Facção** é a fonte de verdade de mão, compras, bots e Mercado: hoje ele libera 5 Guerreiros e 4 Campos por Facção. Suportes e Guerreiros `FutureContent` continuam preservados no catálogo, mas não podem aparecer em uma partida.

## Algoritmo de compra

1. Sortear raridade com o perfil da Base: NV1 55/28/13/4, NV2 50/28/17/5, NV3 44/29/20/7, NV4 37/30/24/9, NV5 30/30/28/12 (Comum/Incomum/Rara/Épica).
2. Reunir cartas da Facção e raridade escolhidas.
3. Sortear uma delas proporcionalmente a `draw_weight`.
4. Criar uma nova `FNSCardInstance` com identidade própria.

Não existe Lendária. A abertura não força 3 Guerreiros, 1 Suporte e 1 Campo, nem um par. A única proteção é refazer uma compra se a mão inicial terminaria somente com Suportes. Ofertas explícitas do Mercado de Guerra continuam mostrando a raridade informada pela própria oferta; o perfil da Base afeta o recrutamento normal da mão.

## Raridade não é custo

Raridade controla frequência. Custo controla decisão econômica imediata. Uma carta Rara pode custar 2 se for situacional e uma Comum pode custar 4 se exigir investimento para operar. O teste de balanceamento valida faixa 0–8 e piso 3 para Épicas, sem impor uma fórmula artificial.

## Extensão

Para adicionar uma Facção: incluir suas definições com `faction_id`, garantir ao menos uma carta de cada raridade, registrar tema/Base no catálogo, listar explicitamente apenas as cartas liberadas no manifesto e executar `FactionPoolTest` e `RarityBalanceTest`.
