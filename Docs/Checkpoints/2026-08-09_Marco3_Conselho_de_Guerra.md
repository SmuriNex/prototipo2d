# Marco 3 — Conselho de Guerra ativo

> [!warning] CHECKPOINT HISTÓRICO — BETA 2
> Snapshot preservado para rastreabilidade; não é especificação atual. Consulte [[Rework 2.5D]].

Data: 2026-08-09

## Mudança concluída

- O Conselho de Guerra substitui o evento estratégico retirado no Marco 2 e é
  agendado após as rodadas 3, 6, 9 e 12.
- Cada participante vivo recebe três Diretivas distintas e válidas. A escolha
  registra uma Diretiva em Tier I–III e descarta as duas opções restantes.
- Diretivas individuais escolhem um Guerreiro persistente por `InstanceId`.
  A venda/remoção da unidade limpa esse vínculo com segurança.
- O jogador escolhe por modal UMG; o tabuleiro, a mão e a Base ficam bloqueados
  enquanto o Conselho está aberto. Após 40 s, há autopick seguro.
- Bots recebem as mesmas três opções, escolhem por estado persistente e usam
  campeão, nível e `InstanceId` como prioridade de alvo determinística.
- Diretivas e efeitos entram nos snapshots dos oito tabuleiros, reaplicam-se ao
  restaurar unidades/Campos e contribuem para a resolução abreviada bot versus
  bot. O Mercado continua desligado.
- O catálogo agora tem 28 Diretivas: 12 genéricas, 4 Faraó, 4 Vapor, 4 Távola
  Redonda e 4 Poderosa Família. As duas últimas são dados de expansão, ainda
  não facções selecionáveis.

## Verificação

| Verificação | Resultado |
|---|---|
| Build `MeuProjetoEditor Win64 Development -NoUnity -NoPCH` | aprovado |
| `-WarCouncilDataTest` | aprovado: agenda, catálogo, tiers, alvo e persistência |
| `-WarCouncilFlowTest` | aprovado: Resultado → Conselho → Preparação, 8 estados, autopick |
| `-SupportDirectiveMigrationTest` | aprovado: 6 Suportes migrados e nenhum ativo |
| `-WarMarketRemovalTest` | aprovado: Mercado permanece destacado do fluxo |
| `-ArchitectureSeparationTest` | aprovado |
| `-DataLoadTest` | aprovado |
| `-BotParityTest` | aprovado |
| `-MatchLoopTest` | aprovado |
| `-StrategicUITest=Council` | aprovado; captura de UI produzida |

Logs: `MeuProjeto/Saved/Logs/Marco3_WarCouncilDataTest_20260809.log`,
`Marco3_WarCouncilFlowTest_20260809.log`,
`Marco3_WarCouncilUI_20260809.log`,
`Marco3_WarMarketRemovalRegression_20260809.log`,
`Marco3_ArchitectureRegression_20260809.log`,
`Marco3_DataLoadRegression_20260809.log`,
`Marco3_BotParityRegression_20260809.log`,
`Marco3_MatchLoopRegression_20260809.log` e
`Marco3_SupportDirectiveMigration_20260809.log`.

Captura: `MeuProjeto/Saved/Screenshots/WarCouncilUI.png`.

## Próximo marco

Marco 4: tornar Távola Redonda uma facção jogável com Base, dez Guerreiros,
quatro Campos, identidades visuais e participação completa nas simulações.
