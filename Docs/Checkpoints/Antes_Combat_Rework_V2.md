# Antes do Combat Rework V2

> [!warning] CHECKPOINT HISTÓRICO — BETA 2
> Baseline anterior preservada para rastreabilidade; o contrato de ação única não define [[Gameplay V2]].

Data da auditoria: 2026-08-10  
Commit: `ea4221bd50e6593dc8bb9be6c68ae7aa74a26b71`  
Branch: `main`  
Worktree antes da alteração: limpo

## Build e regressões da linha de base

| Verificação | Resultado | Evidência |
|---|---|---|
| `MeuProjetoEditor Win64 Development -NoUBA -NoUnity -NoPCH` | Aprovado | `Result: Succeeded`, 45,30 s |
| `-DataLoadTest` | Aprovado | `DATA_LOAD_TEST_SUCCESS`, exit 0 |
| `-FourFactionDataTest` | Aprovado | `FOURFACTIONDATATEST_SUCCESS`, exit 0 |
| `-ArchitectureSeparationTest` | Aprovado | `ARCHITECTURESEPARATIONTEST_SUCCESS`, exit 0 |
| `-WarMarketRemovalTest` | Aprovado | `WARMARKETREMOVALTEST_SUCCESS`, exit 0 |
| `-MatchLoopTest` | Aprovado | `MATCH_FULL_LOOP_VALIDATION_SUCCESS`, exit 0 |

O primeiro `DataLoadTest` foi interrompido pelo watchdog externo de 45 s durante a criação inicial de cache. A repetição isolada terminou em 9,4 s com exit 0; não houve falha do jogo.

## Contrato de cartas anterior

- `FNSCardDefinition` não possui versão de design. Toda carta usa implicitamente Combat V1.
- O catálogo possui 62 definições, quatro Facções, 40 Guerreiros ativos, 16 Campos ativos e seis Supports legados fora do pool.
- `ENSCardRarity` expõe `Common`, `Uncommon`, `Rare` e `Epic` como raridades normais.
- Os Guerreiros usam `ENSCombatRole`: `Tank`, `Assassin`, `Ranged`, `Bruiser`, `Support`, `Disruptor` e `AntiTank`.
- Os atributos vêm de `base_health`, `base_damage`, `move_speed`, `attack_interval` e `attack_range`; crítico, cura, escudo e roubo de vida são parâmetros específicos de habilidades.
- Não existe um modelo explícito com exatamente nove atributos, papel secundário ou uma única definição de ação.

## Recrutamento e Base anteriores

- A Base já possui níveis NV1–NV5 e quatro pesos de raridade por nível.
- Distribuição legada: NV1 `55/28/13/4`, NV2 `50/28/17/5`, NV3 `44/29/20/7`, NV4 `37/30/24/9`, NV5 `30/30/28/12` para Comum/Incomum/Rara/Epic.
- O sorteio local escolhe primeiro Guerreiro/Campo, depois raridade e por fim a carta.
- Duplicate Protection pode retornar uma duplicata antes do sorteio de raridade.
- Recruitment Focus altera o peso da carta, mas o fluxo V1 não possui um limite formal de raridade para essa alteração.
- Bots mantêm uma implementação paralela do sorteio e da escolha de cartas.

## Combate anterior

- `ANSBoardUnit::Tick` assume inicialmente alvo inimigo e executa ataque básico para todo Guerreiro.
- Cura, buff, debuff, crítico, roubo de vida e deslocamento são branches por `ENSCardAbility` executados depois do ataque básico.
- Supports V1 podem atacar e depois curar/buffar porque não existe uma regra estrutural de ação única.
- Defesa é aplicada em caminhos diferentes de unidade/Campo e não há resolvedor V2 central.
- Buffs persistentes usam `FNSBuffInstance`; lentidão, alcance, raiz, marca e movimento forçado usam variáveis/timers separados dentro de `ANSBoardUnit`.
- Push/Pull já são deslocamentos imediatos em vários pontos, mas não existe contrato unificado de Action.

## UI anterior

- `NSCardWidget` mostra descrição e tipo/raridade V1; cores são Comum cinza, Incomum verde, Rara azul e Epic roxa.
- `NSEntityInspectionPanel` mostra estatísticas resolvidas V1, DPS calculado, efeitos legados e IDs/fontes técnicas em algumas linhas.
- Defesa é apresentada como número cru em partes da inspeção.
- A Base mostra nível, soldados e força, mas não compara chances de raridade atual/próxima.

## Bots e persistência anteriores

- O bot dá preferência fixa a Guerreiro, nível, Tank e custo; não avalia os cinco papéis V2 nem limita Supports puros.
- `FNSPersistentUnitState` preserva CardId, Ability, especialização e buffs V1; não armazena definição V2 separada.
- O `CardId` e o valor ordinal das raridades existentes precisam ser preservados durante a migração.

## Dependências localizadas

| Símbolo/conceito | Ocorrências | Arquivos |
|---|---:|---:|
| `ENSCardRarity` | 68 | 12 |
| `ENSCombatRole` | 76 | 14 |
| `AttackDamage` | 8 | 2 |
| `Defense` | 42 | 13 |
| `AttackSpeed` | 38 | 13 |
| `MoveSpeed` | 28 | 7 |
| `AttackRange` | 14 | 4 |
| `Critical` | 93 | 21 |
| `FNSBuff`/buff temporário | 79 | 20 |
| Debuff de combate | 11 | 4 |

Não há atributo central `LifeSteal`; há parâmetros `lifesteal` específicos em dados e branches de habilidade.

## Estratégia de compatibilidade

1. Introduzir `CombatDesignVersion = 1` como padrão.
2. Adicionar tipos V2 sem obrigar cartas atuais a preenchê-los.
3. Preservar o loop V1 enquanto uma carta não for migrada.
4. Manter Epic somente como valor legado desserializável, fora da validação/pool V2.
5. Criar fixtures V2 internas aos testes, sem adicioná-las a manifests ou pools jogáveis.
6. Somente remover branches V1 quando cada Guerreiro possuir substituto V2 aprovado pelo designer.

## Guerreiros ainda Combat V1

Todos os 40 Guerreiros jogáveis permanecem V1 neste checkpoint: os dez de Terras do Faraó, os dez da Era do Vapor, os dez da Távola Redonda e os dez da Poderosa Família. Nenhuma habilidade individual será redesenhada nesta fundação.
