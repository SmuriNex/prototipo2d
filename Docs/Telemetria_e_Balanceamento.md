# Telemetria local e resumo de combate

> [!note] RUNTIME ATÉ A FASE 5
> Campos de especialização citados nesta nota são legado técnico da Beta 2. Especializações NV3/NV5 não fazem parte do [[Gameplay V2]].

## Objetivo

O protótipo registra dados de balanceamento somente no computador do jogador. Não existe envio para servidor, conta, analytics externo ou coleta de dados pessoais.

## Arquivos

- Saída: `MeuProjeto/Saved/Telemetry/match_<id aleatório>.json`.
- Um arquivo representa uma sessão local e usa `schema_version: 1`.
- A gravação é incremental após cada resumo de combate.
- `session_id` é um GUID aleatório da partida; não identifica a pessoa ou a máquina.

## Dados atuais

O JSON registra a Facção, duração, Foco de Recrutamento, resultado da rodada, dano total e por Guerreiro, especializações, Diretiva e sinergias relevantes. O Mercado de Guerra não emite mais telemetria; os eventos do Conselho serão registrados quando o Marco 3 estiver ativo. Nenhum nome real, e-mail, caminho do usuário ou dado externo entra no arquivo.

## Desativação

Em `MeuProjeto/Config/DefaultGame.ini`:

```ini
[/Script/MeuProjeto.NSLocalTelemetrySubsystem]
bEnabled=False
```

Com `bEnabled=False`, eventos não são acumulados e `Flush()` não cria nem atualiza arquivos.

## Resumo de combate

Na fase de Resultado, o painel curto apresenta vitória/derrota, dano de Vida, três principais Guerreiros, dano causado e recebido, cura, eliminações, especialização e sinergias. `Abrir detalhes` expande para até seis Guerreiros. O painel desaparece ao sair da fase de Resultado.

## Testes

- `-CombatSummaryTest`: valida dano, cura, Diretivas, especialização, sinergias e fechamento do painel.
- `-LocalTelemetryTest`: valida criação do JSON, conteúdo, ausência de dados pessoais e a opção de desativar.

Os erros `SPRITE_NORMALIZE_FAILED` observados com `-nullrhi` são uma limitação conhecida desse modo sem renderização e não representam falha do resumo ou da telemetria.
