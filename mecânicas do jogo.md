# Mecânicas vigentes

- 8 participantes começam com 100 de Vida.
- O jogador escolhe um dos decks oficiais antes da partida.
- A mão é completada até 5 cartas no início de cada rodada.
- Posicionar um Guerreiro custa Ouro. Fusão de duas cartas na mão é gratuita; ao arrastar uma carta da mão sobre uma unidade ou Campo já implantado, a cópia de origem custa seu valor normal em Ouro.
- Dois Guerreiros idênticos e do mesmo nível formam o nível seguinte, até NV5.
- Cartas de Campo evoluem até NV3; Suportes não evoluem.
- A Base começa no NV1 com 5 Soldados e evolui até NV5. Além de Soldados/atributos, cada nível melhora a qualidade do recrutamento: NV1 55/28/13/4, NV2 50/28/17/5, NV3 44/29/20/7, NV4 37/30/24/9 e NV5 30/30/28/12 (Comum/Incomum/Rara/Épica).
- A compra da Base exige dois cliques durante a Preparação.
- Na Preparação, cartas e unidades podem ser organizadas. No Combate, o input é bloqueado e as unidades agem sozinhas.
- O dano de derrota cresce conforme a diferença de sobreviventes. Uma derrota defendendo recebe multiplicador de 1,5.

Detalhes: [[tipos de cartas]], [[unidades e posicionamento]] e [[loop da partida]].

## Atualizacao de combate e adversarios (2026-07-30)

- O jogador alterna entre defender e atacar; o HUD informa o papel da rodada.
- Cada bot mantem Ouro, Base, Guerreiros e Campos e prepara um tabuleiro persistente entre rodadas.
- O exercito encontrado no combate local vem do tabuleiro montado pelo bot adversario.
- Estruturas de Campo ocupam o lado de seu dono. Magias de Campo ofensivas ocupam o lado adversario.

## Paridade de preparação dos bots (2026-08-08)

- Cada um dos sete bots tem um tabuleiro persistente real: Ouro, Base, mão, descarte, Guerreiros, Campos, Soldados da Base, cartas descobertas e foco de recrutamento.
- Em cada Preparação os bots usam as mesmas regras econômicas do jogador: Ouro inicial, renda, mão até cinco, custo de implantação, limite de 4 Guerreiros e 2 Campos, fusão gratuita na mão, fusão implantada paga, descarte da mão sem reembolso, venda implantada com o mesmo reembolso e dois cliques para evoluir a Base.
- O sorteio de cartas usa os mesmos pesos de raridade por nível da Base e o mesmo pool ativo da Facção. A decisão de qual carta jogar é automatizada por estratégia, mas o resultado fica salvo como cartas e entidades reais no tabuleiro daquele bot.
- Contra o jogador, a luta é encenada a partir desse tabuleiro persistente. Confrontos sem o jogador usam uma resolução abreviada calculada a partir das entidades persistentes; uma simulação headless completa de movimentação entre dois bots permanece melhoria futura, sem inventar unidades ou recursos.
