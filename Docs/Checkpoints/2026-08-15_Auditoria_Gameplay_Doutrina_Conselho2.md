# Auditoria de gameplay — 15/08/2026

> [!warning] CHECKPOINT HISTÓRICO — BETA 2
> Snapshot do runtime anterior às Fases 6A/6B. Consulte [[Gameplay V2]] para o design atual.

## Fonte de verdade e validação inicial

Esta auditoria foi feita no código e nos dados ativos. A documentação anterior foi tratada apenas como contexto.

- Build-base validada: `MeuProjeto Win64 Development` compilou com sucesso antes das alterações.
- O loop atual é `DeckSelection -> Preparation -> Combat -> Resolution -> WarCouncil -> Preparation`.
- Há 8 participantes, Vida no `ANSMatchGameState`, Ouro no `ANSBoardPlayerState`, Base no `UNSBaseProgressionComponent`, mão/deck no `UNSDeckComponent` e tabuleiros persistentes para os bots.
- O combate local usa Actors e o combate bot-vs-bot usa a potência calculada dos mesmos estados persistentes. Isso será preservado nesta tarefa.

## Sistemas reutilizáveis

- `UNSMatchFlowComponent`: timers e transições de fase.
- `ANSMatchGameState`: estado replicado público da partida.
- `FNSPersistentPlayerBoardState`: estado persistente de cada jogador, inclusive bots e scouting.
- `UNSBotStrategyDirector`: heurísticas de decisão isoladas.
- `UNSCombatCoordinatorComponent`: registro de unidades, alvo e sinergias.
- `UNSCombatSummaryComponent` e `UNSLocalTelemetrySubsystem`: resumo e telemetria existentes.
- `UNSBaseProgressionComponent`: custo de Base com desconto já centralizado.

## Problemas ativos encontrados

1. **Especialização NV3 ainda é lógica ativa.** Os dados V2 já não possuem especializações, porém `CanMergeInstances` ainda exige especializações iguais no NV3+, bloqueando NV3→NV4/NV5. Há ainda APIs, persistência, bots, HUD, testes e telemetria relacionados.
2. **Ataque/defesa ainda altera gameplay.** O atacante recebe Momentum de Invasão; o dano de rodada aumenta 50% quando o perdedor era defensor; a UI expõe ATACANDO/DEFENDENDO; o Conselho antigo tem efeitos de invasão.
3. **RNG não é central.** O GameMode inicializa um `FRandomStream` com data/hora e o Conselho atual usa uma seed própria baseada em rodada/jogador.
4. **Conselho atual não é compartilhado.** Ele gera três diretivas privadas por jogador, tem tiers/raridade, todos os bots escolhem simultaneamente e não existe ordem por Vida, pool exclusivo ou contador máximo de dois Conselhos.
5. **Sinergias recalculam a cada 0,20 s.** Há Tick contínuo mesmo sem mudança de tabuleiro.
6. **Targeting V2 está duplicado.** O alvo V2 é escolhido por lógica privada da unidade, diferente do seletor legado do coordenador; não há API de previsão que reutilize a regra real.
7. **Status/resumo são incompletos.** Status não expõe duração total, categoria, prioridade visual, fonte de forma limpa ou permanência; o resumo mantém apenas métricas básicas da última rodada.

## Arquitetura escolhida

- Criar RNG central de partida com `MatchSeed` replicado e streams determinísticos por domínio.
- Adicionar fase `Doctrine` ao `ENSMatchPhase` e componente/data-driven de Doutrina.
- Evoluir o Conselho para um pool compartilhado, mantendo a escolha e validação no servidor.
- Guardar escolhas públicas em `ANSMatchGameState` e estados persistentes dos tabuleiros, para UI e scouting.
- Reutilizar efeitos modulares, descontos de Base, mão e recrutamento existentes; não introduzir reroll infinito, moeda nova ou controle manual.
- Converter sinergia para modelo `dirty/event-driven`; extrair a seleção V2 de alvo para o coordenador.
- Expandir structs de evento/resumo/status em gameplay, sem construir o redesign visual da Tarefa 2.

## Escopo deliberadamente fora desta tarefa

- Sprites, recortes, VFX, arte de facção, redesign visual da roleta/conselho/cartas e painéis finais.
- Itens/equipamentos, segunda moeda, reroll TFT, talentos individuais e habilidades manuais.
