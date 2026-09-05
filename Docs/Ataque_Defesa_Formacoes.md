# Ataque, defesa e formações

> [!important] ESTADO CANÔNICO
> A arquitetura persistente entregue até a Fase 6D continua válida. 7A + 7B estão implementadas tecnicamente; pareamento/scouting de [[Phase 7C - Pareamento Scouting Ghost|7C]] e dano/resolução profunda de [[Phase 7D - Base Dano Ranking|7D]] continuam pendentes.

## Estado persistente

Cada um dos oito participantes possui Facção, Base, Ouro, unidades e formação persistentes. Os bots compram e melhoram suas formações; uma batalha não é apenas um número sorteado.

## Defesa

O defensor luta em seu próprio cenário. Sua Base, Soldados e Guerreiros são instanciados a partir do estado persistente.

## Ataque

O atacante entra no tabuleiro do defensor com:

- Soldados da Base;
- até quatro Guerreiros e sua formação relativa;
- nível e evolução de cada instância;
- buffs ofensivos globais ou vinculados às unidades.

A Base ofensora fica no tabuleiro de origem. Colunas são espelhadas por `EnemyColumn = TotalColumns - 1 - HomeColumn`; linha e espaçamento permanecem. A transformação inversa recupera exatamente a célula original.

## Simetria canônica entre ataque e defesa

Atacante e defensor não recebem multiplicador automático de dano, atributos ou resistência apenas por ocuparem esses papéis. Em particular, a regra antiga de defensor receber `×1,5` de dano e o antigo `Momentum de Invasão` não fazem parte do Gameplay V2 vigente.

Ao final, o snapshot restaura a arena local sem duplicar Actors. O tuning atual de dano de derrota é `4 + (diferença de sobreviventes × 3)` e depende somente da quantidade de sobreviventes, sem considerar papel atacante/defensor, raridade, nível, custo ou valor do Guerreiro.

### Histórico — removido do contrato atual

O protótipo anterior concedia por `3 s` ao invasor movimento `×1,12`, cadência `×1,10` e duração de controle recebida `×0,65`. Esses números são preservados somente como registro histórico e **não podem ser tratados como regra ativa**. Se ainda existirem no runtime, devem ser removidos ou neutralizados durante a integração da Fase 7.

## Scouting

O scouting planejado para a Fase 7 fica disponível a qualquer momento, inclusive durante Preparação e Combate. Clicar na lista abre a arena de outro participante vivo gratuitamente, em tempo real e somente leitura. Mão e demais informações privadas permanecem ocultas; nenhuma compra, venda, movimentação ou alteração do board adversário é permitida.

A própria batalha do jogador continua normalmente enquanto ele observa outra arena. Uma ação clara de **Voltar para minha arena** retorna e restaura a apresentação anterior. O próximo adversário permanece oculto durante quase toda a Preparação e só é revelado nos últimos `5 s`; reposicionamento continua permitido até o board travar em `0`.
