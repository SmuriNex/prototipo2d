# Marco 2 — Mercado de Guerra removido do produto ativo

> [!warning] CHECKPOINT HISTÓRICO — BETA 2
> Snapshot preservado para rastreabilidade; não é especificação atual. Consulte [[Rework 2.5D]].

Data: 2026-08-09

## Mudança concluída

- O `GameMode` não cria `UNSWarMarketComponent`, fase, temporizador, escolhas,
  telemetria ou recompensas de Mercado.
- O fluxo não agenda `WarMarket`; a duração desse enum legado é zero e a lista
  de rodadas permanece vazia.
- HUD, botões e entrada de escolha do Mercado foram removidos.
- A fila `PendingMarketRewards` e a API de concessão de carta foram removidas
  dos estados novos do jogador e dos bots.
- As chaves `war_market_*` foram removidas do balanceamento e do parser.
- Tipos, enum e componente legados permanecem somente por compatibilidade. O
  componente agora limpa o estado e recusa iniciar ofertas.

## Verificação

| Verificação | Resultado |
|---|---|
| Build `MeuProjetoEditor Win64 Development -NoUnity -NoPCH` | aprovado |
| `-WarMarketTest` (alias histórico) | aprovado |
| `-WarMarketRemovalTest` | aprovado |
| `-ArchitectureSeparationTest` | aprovado |
| `-DataLoadTest` | aprovado |
| `-MatchLoopTest` | aprovado; Resultado voltou para Preparação e reiniciou |

Logs de execução: `MeuProjeto/Saved/Logs/WarMarketAliasRemoval_20260809_1319.log`,
`WarMarketRemoval_Inert_20260809_1324.log`,
`Marco2_Architecture_20260809_1324.log`, `Marco2_DataLoad_20260809_1323.log` e
`Marco2_MatchLoop_20260809_1322.log`.

## Próximo marco

O Conselho de Guerra será integrado como substituto real, com agenda de dados,
opções, bots, persistência e UI próprias. Não reativar o Mercado como atalho.
