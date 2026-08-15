# Remoção temporária das cartas de Suporte

## Regra ativa

As seis cartas abaixo continuam definidas, com os mesmos IDs, enums, habilidades, custos e código, mas usam `availability: FutureContent` e não entram na distribuição jogável:

- Terras do Faraó: Vento do Deserto, Ritual de Embalsamamento e Riquezas do Nilo.
- Era do Vapor: Sobrecarga de Pressão, Engrenagens Lubrificadas e Apito da Fábrica.

Elas não aparecem na abertura, compra, reroll ou proteção de mão e não são apresentadas como opção ativa.
O resumo da seleção de Facção mostra somente Guerreiros ativos; o antigo contador de três Suportes foi removido.

## Compatibilidade

`SanitizeUnavailableCards` remove instâncias suspensas carregadas por uma mão antiga, registra `SUPPORT_SUSPENDED_REMOVED_FROM_HAND`, não concede Ouro e repõe a mão somente até o tamanho anterior, limitado a cinco. O caminho forçado de teste permanece para comprovar que definições e código não foram destruídos.

## Pool ativo

O sorteio usa somente Guerreiros liberados pelo manifesto da Facção. Raridade e `draw_weight` continuam orientados pelos JSONs; todos os valores ficam em `gameplay_balance.json`.
