# Facções

Esta nota substitui o conceito antigo de deck finito. A escolha pré-partida define **Facção**, Base, identidade visual e pool infinito de cartas.

| Facção | Base | Identidade | Documento |
|---|---|---|---|
| Terras do Faraó | Pirâmide Incompleta | velocidade, cura, controle de área e reposicionamento | [[Terras do Faraó]] |
| Era do Vapor | Casa de Máquinas | resistência, cadência, atração e artilharia | [[Era do Vapor]] |

## Pool de compra

- Não existe monte com 102 cartas nem esgotamento.
- Cada compra escolhe Guerreiro/Campo com pesos 78/22 e então usa raridade e `draw_weight`.
- Com dois Campos implantados, o peso de Campo é reduzido para 72% do valor normal, sem bloqueio absoluto.
- A mão tem até 5 cartas e é reposta no início de cada rodada.
- As seis cartas de Suporte permanecem como `FutureContent` e não aparecem na abertura, compra ou reroll.

## Evolução e limites

- Duas cópias idênticas e do mesmo nível formam o nível seguinte, na mão ou sobre o Actor implantado.
- Guerreiro: NV5. Campo: NV3. Suporte está temporariamente fora do pool ativo.
- Fusão na mão não cobra Ouro. Fusão de uma cópia da mão sobre Guerreiro/Campo implantado cobra o custo da cópia de origem e preserva identidade de Campeão; qualquer falha preserva Ouro, mão e alvo.
- Máximo simultâneo: 4 Guerreiros e 2 Campos. Rejeições preservam carta e Ouro.
- A Base evolui por sua própria economia até NV5 e não usa fusão. Seus perfis de raridade sobem de 55/28/13/4 no NV1 para 30/30/28/12 no NV5 (Comum/Incomum/Rara/Épica).

## Distribuição atual por Facção

Cada Facção possui 17 definições preservadas: **5 Guerreiros jogáveis**, **4 Campos jogáveis**, 3 Suportes futuros e 5 Guerreiros futuros. O pool jogável atual possui **9 cartas por Facção**. O manifesto da Facção é a fonte de verdade para mão, compras, bots e Mercado; os 5 Guerreiros futuros ficam fora desse manifesto até serem liberados. As quantidades antigas em `copies` permanecem apenas como metadado compatível e não limitam compras.

Ver também: [[tipos de cartas]], [[unidades e posicionamento]], [[loop da partida]] e [[Docs/Faccoes_Pool_Raridades]].
