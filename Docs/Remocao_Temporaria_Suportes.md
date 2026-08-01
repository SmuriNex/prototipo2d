# Remoção temporária das cartas de Suporte

## Regra ativa

As seis cartas abaixo continuam definidas, com os mesmos IDs, enums, habilidades, custos e código, mas usam `availability: FutureContent` e não entram na distribuição jogável:

- Terras do Faraó: Vento do Deserto, Ritual de Embalsamamento e Riquezas do Nilo.
- Era do Vapor: Sobrecarga de Pressão, Engrenagens Lubrificadas e Apito da Fábrica.

Elas não aparecem na abertura, compra, reroll ou proteção de mão e não são apresentadas como opção ativa.
O resumo da seleção de Facção mostra apenas o pool ativo `78% Guerreiros / 22% Campos`; o antigo contador de três Suportes foi removido.

## Compatibilidade

`SanitizeUnavailableCards` remove instâncias suspensas carregadas por uma mão antiga, registra `SUPPORT_SUSPENDED_REMOVED_FROM_HAND`, não concede Ouro e repõe a mão somente até o tamanho anterior, limitado a cinco. O caminho forçado de teste permanece para comprovar que definições e código não foram destruídos.

## Pool ativo

- Guerreiro: peso 78.
- Campo: peso 22.
- Com dois Campos implantados, o peso de Campo é multiplicado por 0,72, sem bloqueio absoluto.

O teste final mediu aproximadamente 16,8% de Campos quando dois já estavam ativos, confirmando a redução sem impedir cartas usadas para fusão ou substituição.

Depois, raridade e `draw_weight` continuam orientados pelos JSONs. Todos os valores ficam em `gameplay_balance.json`.
