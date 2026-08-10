# Evoluções ramificadas

## Regra ativa

- Duas cópias da mesma carta e do mesmo nível formam o próximo nível.
- A fusão funciona na mão ou ao arrastar uma carta compatível sobre uma unidade/Campo implantado.
- Guerreiro evolui de NV1 até NV5; Campo evolui de NV1 até NV3; Suporte não está no pool e não evolui.
- A fusão na mão não custa Ouro. A fusão sobre um Actor implantado cobra a cópia arrastada e preserva `InstanceId`, Campeão e buffs permanentes do destino.

## Escolha no NV3

Ao alcançar NV3, cada Guerreiro apresenta exatamente dois caminhos definidos no catálogo. O jogador pode escolher um deles imediatamente ou minimizar a escolha e reabri-la durante a Preparação. A decisão é irreversível.

A escolha altera atributos e parâmetros de habilidade em runtime, não apenas o texto da carta. Carta na mão, unidade implantada, snapshot persistente, inspeção e HUD carregam o mesmo `SpecializationId`.

## Fusões depois do NV3

- NV3 sem caminho escolhido não pode evoluir para NV4.
- Duas cópias NV3/NV4 só podem se fundir quando possuem o mesmo caminho.
- Caminhos diferentes são rejeitados antes de consumir carta ou Ouro.
- Em falha transacional, nível, atributos e Capstone são recalculados; nenhum bônus fica preso no Actor.

## Poder Máximo no NV5

No NV5 o Capstone do caminho é ativado automaticamente. Seus modificadores e parâmetros de habilidade são aplicados pelo mesmo resolvedor de atributos do combate. A ficha mostra a especialização e a seção **Poder Máximo (NV5)** com nome público e descrição.

## Bots

Os bots escolhem um dos dois caminhos quando uma fusão alcança NV3. A escolha é determinística e pondera função de combate, modificadores do caminho e composição atual. O estado persistente rejeita caminhos ausentes ou pertencentes a outro Guerreiro. A resolução abreviada bot-versus-bot também contabiliza os bônus de especialização e Capstone.

## Cobertura atual

- 4 Facções;
- 40 Guerreiros ativos;
- 80 especializações válidas e distintas;
- 2 caminhos por Guerreiro;
- Capstone funcional no NV5.

## Testes

- `-SpecializationGameplayTest`
- `-SpecializationPersistenceTest`
- `-SpecializationMergeRulesTest`
- `-SpecializationBotTest`
- `-FourFactionSpecializationTest`
- `-CapstoneRuntimeTest`
- `-SpecializationUXTest -TestDeck=Steam`
