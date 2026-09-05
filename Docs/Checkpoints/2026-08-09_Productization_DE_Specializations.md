# Checkpoint — Productização D/E: Especializações e bots

> [!warning] MECÂNICA REMOVIDA DO GAMEPLAY V2
> As especializações NV3/NV5 registradas aqui pertencem à Beta 2 e não fazem parte de [[Gameplay V2]]. O checkpoint permanece apenas como histórico.

Data: 2026-08-09

## Resultado

O fluxo ramificado NV3/NV5 deixou de ser conteúdo somente descrito em JSON. A escolha funciona na mão e no campo, persiste em snapshots, restringe fusões por ramo, aplica modificadores reais e ativa o Capstone no NV5. Os bots usam as mesmas regras de nível, ramo e fusão.

## Implementação

- `NSDeckComponent`: validação/seleção de ramo e compatibilidade de fusão.
- `NSCardActionComponent`: ações de escolha somente durante Preparação.
- `NSBoardUnit`: restauração de ramo, modificadores runtime, parâmetros de habilidade e Capstone.
- `NSBoardGameMode`: snapshot local, estado persistente de bots, fusão/implantação com ramo e força bot-versus-bot sensível à especialização.
- `NSBotStrategyDirector`: escolha determinística baseada no papel e composição.
- `NSBoardHUDWidget`: escolha com dois caminhos, valores exatos, Capstone, adiar/minimizar/reabrir.
- `NSCardWidget` e `NSEntityInspectionPanel`: identidade visual do caminho e leitura pública no NV5.

## Build

`MeuProjetoEditor Win64 Development -NoUnity -NoPCH`: **Succeeded** em 31,47 s; recompilação incremental dos aliases obrigatórios: **Succeeded** em 14,51 s.

## Testes aprovados

- `SPECIALIZATIONGAMEPLAYTEST_SUCCESS`
- `SPECIALIZATIONPERSISTENCETEST_SUCCESS`
- `SPECIALIZATIONMERGERULESTEST_SUCCESS`
- `SPECIALIZATIONBOTTEST_SUCCESS`
- `FOURFACTIONSPECIALIZATIONTEST_SUCCESS`
- `CAPSTONERUNTIMETEST_SUCCESS`
- `ENTITYINSPECTIONUXTEST_SUCCESS` com `SpecializationNV5=true` e `CapstoneActive=true`
- regressões: `CARD_HAND_EVOLUTION_TEST_SUCCESS`, `BOT_PARITY_TEST_SUCCESS`, `DATA_LOAD_TEST_SUCCESS`, `FOURFACTIONDATATEST_SUCCESS` e `WAR_COUNCIL_FLOW_TEST_SUCCESS`.

Todos os processos terminaram com exit code 0. Os primeiros ensaios de Gameplay/Persistence/Capstone feitos com `-TestDeck=Steam` foram corretamente rejeitados porque a fixture escolhe Faraó e troca de Facção após início é proibida; a repetição correta, sem deck forçado, passou.

## Evidência visual

`MeuProjeto/Saved/Screenshots/EntityInspectionUX.png`: ficha real de um Guarda-Chaves NV5, caminho Sentinela da Fábrica e Poder Máximo ativo.

## Pendências fora deste marco

Menu principal, introdução e tela final pertencem ao Marco F e ainda não são declarados concluídos neste checkpoint.
