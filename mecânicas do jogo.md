# Mecânicas vigentes

- 8 participantes começam com 100 de Vida.
- O jogador escolhe um dos decks oficiais antes da partida.
- A mão é completada até 5 cartas no início de cada rodada.
- Posicionar um Guerreiro custa Ouro. Fusão de duas cartas na mão é gratuita; ao arrastar uma cópia sobre um Guerreiro já implantado, a cópia de origem custa seu valor normal em Ouro.
- Dois Guerreiros idênticos e do mesmo nível formam o nível seguinte, até NV5.
- Nesta beta, Guerreiro é a única carta implantável e evolutiva. Suportes permanecem fora do pool ativo e não evoluem.
- A Base começa no NV1 com 5 Soldados e evolui até NV5. Além de Soldados/atributos, cada nível melhora a qualidade do recrutamento: NV1 55/28/13/4, NV2 50/28/17/5, NV3 44/29/20/7, NV4 37/30/24/9 e NV5 30/30/28/12 (Comum/Incomum/Rara/Épica).
- A compra da Base exige dois cliques durante a Preparação.
- Na Preparação, cartas e unidades podem ser organizadas. No Combate, o input é bloqueado e as unidades agem sozinhas.
- O dano de derrota cresce conforme a diferença de sobreviventes. Uma derrota defendendo recebe multiplicador de 1,5.

Detalhes: [[tipos de cartas]], [[unidades e posicionamento]] e [[loop da partida]].

## Atualização de combate e adversários (2026-07-30)

- O jogador alterna entre defender e atacar; o HUD informa o papel da rodada.
- Cada bot mantém Ouro, Base, Guerreiros e formação persistente entre rodadas.
- O exército encontrado no combate local vem do tabuleiro montado pelo bot adversário.
- A arena é apenas o espaço de posicionamento e combate; ela não cria entidades ou cartas próprias.

## Paridade de preparação dos bots (2026-08-08)

- Cada um dos sete bots tem um tabuleiro persistente real: Ouro, Base, mão, descarte, Guerreiros, Soldados da Base, cartas descobertas e foco de recrutamento.
- Em cada Preparação os bots usam as mesmas regras econômicas do jogador: Ouro inicial, renda, mão até cinco, custo de implantação, limite de 4 Guerreiros, fusão gratuita na mão, fusão implantada paga, descarte da mão sem reembolso, venda implantada com o mesmo reembolso e dois cliques para evoluir a Base.
- O sorteio de cartas usa os mesmos pesos de raridade por nível da Base e o mesmo pool ativo da Facção. A decisão de qual carta jogar é automatizada por estratégia, mas o resultado fica salvo como cartas e entidades reais no tabuleiro daquele bot.
- Contra o jogador, a luta é encenada a partir desse tabuleiro persistente. Confrontos sem o jogador usam uma resolução abreviada calculada a partir das entidades persistentes; uma simulação headless completa de movimentação entre dois bots permanece melhoria futura, sem inventar unidades ou recursos.

## Conselho de Guerra (Marco 3 — validação pendente)

- Após as rodadas 3, 6, 9 e 12, cada participante vivo entra na mesma fase estratégica e recebe três Diretivas distintas, sem custo de Ouro.
- Uma Diretiva começa no Tier I e pode ser escolhida de novo para chegar aos Tiers II e III. Diretivas no Tier III não são elegíveis para nova oferta.
- Diretivas individuais exigem um Guerreiro implantado e guardam o `InstanceId` dessa unidade. Se ela sair do tabuleiro, o alvo é removido com segurança, evitando que um efeito alcance uma unidade diferente por engano.
- O estado das Diretivas é persistente tanto para o jogador quanto para cada bot, inclusive para reconstruir buffs depois de uma troca de arena e para valorar confrontos entre bots.
- Bots escolhem Diretiva e alvo pelas mesmas regras de elegibilidade do jogador; caso o jogador não confirme antes do cronômetro, recebe uma escolha automática válida.
- O Conselho substitui qualquer Mercado de Guerra ativo. Mais detalhes: [[Docs/Conselho_de_Guerra]].
