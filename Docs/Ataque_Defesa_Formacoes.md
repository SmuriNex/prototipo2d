# Ataque, defesa e formações

## Estado persistente

Cada um dos oito participantes possui Facção, Base, Ouro, unidades, Campos e formação persistentes. Os bots compram e melhoram suas formações; uma batalha não é apenas um número sorteado.

## Defesa

O defensor luta em seu próprio cenário. Sua Base, Soldados, Guerreiros e até dois Campos são instanciados. Campos podem ser atingidos quando bloqueiam o avanço e seus efeitos territoriais permanecem locais.

## Ataque

O atacante entra no tabuleiro do defensor com:

- Soldados da Base;
- até quatro Guerreiros e sua formação relativa;
- Campeão e evolução de cada instância;
- buffs ofensivos globais ou vinculados às unidades.

Base, Campos e auras territoriais ofensoras ficam no tabuleiro de origem. Colunas são espelhadas por `EnemyColumn = TotalColumns - 1 - HomeColumn`; linha e espaçamento permanecem. A transformação inversa recupera exatamente a célula original.

## Entrada e equilíbrio

Momentum de Invasão dura 3 s: movimento ×1,12, cadência ×1,10 e duração de controle recebida ×0,65. Isso evita que o atacante seja travado na entrada sem apagar a vantagem de uma defesa construída.

Ao final, o snapshot restaura a arena local sem duplicar Actors. A diferença de sobreviventes alimenta o dano proporcional de Vida da rodada.

## Observação

Durante a Preparação, clicar na lista abre qualquer tabuleiro gratuitamente, em tempo real e somente leitura. Mão e interações ficam ocultas; clicar no jogador local retorna e restaura a apresentação anterior.
