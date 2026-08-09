# Facções

Esta nota substitui o conceito antigo de deck finito. A escolha pré-partida define **Facção**, Base, identidade visual e pool infinito de cartas.

| Facção | Base | Identidade | Documento |
|---|---|---|---|
| Terras do Faraó | Pirâmide Incompleta | velocidade, cura, controle de área e reposicionamento | [[Terras do Faraó]] |
| Era do Vapor | Casa de Máquinas | resistência, cadência, atração e artilharia | [[Era do Vapor]] |
| Távola Redonda | Castelo de Camelot | cavalaria, proteção, precisão, controle e formação | [[Távola Redonda]] |
| Poderosa Família | Mansão da Família | comando, marcação, cobertura, emboscada e explosivos | [[Docs/Faccoes/Poderosa_Familia]] |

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

## Distribuição atual por Facção — 2026-08-09

O manifesto de cada Facção é a fonte de verdade para mão, compras e bots. As quantidades antigas em `copies` são apenas metadado compatível e não limitam compras.

| Facção | Pool ativo | Conteúdo preservado fora do pool | Total de definições |
|---|---|---|---:|
| Terras do Faraó | 10 Guerreiros + 4 Campos | 3 Suportes `FutureContent` | 17 |
| Era do Vapor | 10 Guerreiros + 4 Campos | 3 Suportes `FutureContent` | 17 |
| Távola Redonda | 10 Guerreiros + 4 Campos | nenhum Suporte ativo nesta fase | 14 |
| Poderosa Família | 10 Guerreiros + 4 Campos | nenhum Suporte ativo nesta fase | 14 |

As quatro Facções são jogáveis e seguem o mesmo contrato: dez Guerreiros, quatro Campos, limite de mão 5 e limites simultâneos 4/2. Cada Guerreiro possui dois caminhos descritos nos dados; a liberação efetiva das especializações continua sendo validada no marco próprio. A arte usa o contrato obrigatório [[Docs/Direcao_de_Arte_2D]], o mesmo `VisualId` da carta ao tabuleiro e atlas `StyleLocked` aprovados.

Ver também: [[tipos de cartas]], [[unidades e posicionamento]], [[loop da partida]] e [[Docs/Faccoes_Pool_Raridades]].
