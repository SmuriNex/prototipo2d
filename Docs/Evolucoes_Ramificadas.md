# Evoluções Ramificadas

## Fluxo

- NV1 + NV1 gera NV2.
- NV2 + NV2 gera NV3 e abre uma escolha entre duas especializações.
- Fechar a escolha mantém a carta ou unidade em NV3 com `Especialização pendente`.
- Um NV3 pendente não pode evoluir para NV4.
- NV3 + NV3 e NV4 + NV4 exigem o mesmo `SpecializationId`.
- NV5 ativa o Capstone definido no ramo.

## Estado e persistência

`FNSCardInstance`, `ANSBoardUnit` e `FNSPersistentUnitState` armazenam o ID e a confirmação da especialização. A informação acompanha mão, implantação, reposicionamento, snapshots de ataque, scouting, Campeão e buffs permanentes.

O painel de inspeção mostra o nome do ramo, a pendência no NV3 e a ativação do Capstone no NV5. Como o scouting instancia o snapshot persistente, ele usa a mesma informação e não cria uma fonte de verdade paralela.

## Fusão transacional

O `UNSDeckComponent` valida CardId, nível e ramo antes de alterar mão ou registro implantado. Ramos diferentes são recusados sem consumir carta ou Ouro. Falhas ao evoluir um Actor implantado mantêm a carta e restauram o nível anterior.

## Atributos e Capstone

Cada especialização é carregada do JSON e possui modificadores próprios, parâmetros comportamentais e modificadores adicionais de Capstone. O NV5 aplica os valores de Capstone somente quando a especialização foi escolhida.

## Campeão e buffs

Campeão e buffs permanentes são independentes do ramo e permanecem ligados ao mesmo `InstanceId`. Escolher uma especialização recalcula atributos preservando a proporção de Vida; não remove Campeão ou buffs.

## Bots

Ao alcançar NV3, bots usam `UNSBotStrategyDirector` para escolher um dos dois caminhos conforme a composição atual. A escolha é gravada no tabuleiro persistente e reaparece quando o campo é instanciado para combate ou observação.

## Testes

- `-BranchEvolutionTest`: NV3 pendente, duas opções, escolha, implantação, Campeão, buff permanente, snapshot, NV5 e Capstone.
- `-BranchMergeRulesTest`: ramo igual evolui até NV5; ramo diferente é rejeitado sem mutação.
- `-EvolutionTest=Rules`: regressão dos limites NV5/NV3 atualizada para escolher um ramo no NV3.
