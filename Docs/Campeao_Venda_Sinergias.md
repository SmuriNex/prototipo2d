# Campeão, venda e sinergias

## Campeão

Cada jogador recebe uma única Moeda de Campeão por partida. `C` sobre um Guerreiro consome a moeda e marca aquela instância, não o tipo de carta. O Campeão causa +20% em ataques básicos, mantém a marca ao fundir/evoluir e devolve a moeda se for vendido. Uma estrela pequena identifica o estado sem moldura quadrada.

## Venda

`Delete` sobre Guerreiro ou Campo mostra o valor e exige uma segunda confirmação. Só funciona na Preparação. Valor: `máximo(1, piso(custo base × cópias representadas × 0,5))`. A operação remove registro, Actor e instância implantada antes de creditar Ouro; falhas preservam tudo.

## Sinergias Terras do Faraó

- Medjay perto do Arqueiro: Arqueiro recebe 10% de redução de dano.
- Sacerdote perto da Estátua Guardiã: cura do Sacerdote +15%.
- Bastet atacando alvo sob controle: chance crítica +10 pontos percentuais.
- Carruagem contra alvo afetado por Areia Movediça: empurrão +15%.

## Sinergias Era do Vapor

- Guarda-Chaves perto do Fuzileiro: velocidade de ataque do Fuzileiro +10%.
- Eletroímã marca alvo puxado; Morteiro causa +15% nesse alvo.
- Soldador contra alvo pesado (Vida máxima ≥140): dano +10%.
- Operário perto do Colosso: ambos recebem +8% em dano.

O coordenador recalcula a cada 0,2 s, limpa modificadores anteriores e reaplica apenas pares válidos. Portanto, os bônus não acumulam por frame e desaparecem ao separar/destruir a origem. HUD e unidade exibem nome curto da sinergia e um pulso quando ela entra ou sai.
