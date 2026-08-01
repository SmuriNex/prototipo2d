# Interação: Campeão e Campos

## Moeda de Campeão

O atalho `C` foi removido. A Moeda de Campeão fica no trilho à direita da mão. Na Preparação, arraste-a sobre um Guerreiro aliado válido. Slots elegíveis recebem realce; soltar fora deles preserva a moeda. Uma atribuição válida consome a moeda e vincula a marca ao `InstanceId` do Guerreiro. Evolução preserva a marca; venda devolve a moeda.

## Reposicionamento de Campo

Estruturas aliadas implantadas podem ser arrastadas entre slots livres do lado do jogador durante a Preparação. O movimento custa zero, mantém nível, buffs, Vida lógica e `InstanceId`, e atualiza o estado persistente.

Magias ofensivas como Areia Movediça e Praga não são estruturas reposicionáveis. Movimento para metade inimiga, slot ocupado, Combate ou observação é rejeitado sem alteração transacional.

