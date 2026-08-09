o jogo sera em 2D simples, levando em referencia graficos de jogos como worldbox e 9kings, com animações simples e se basear mais em efeitos visuais do que realmente animações e gráficos assim trazendo diversão sem um visual complexo 

exemplo gráfico de como deve ser bonecos do jogo, se puder ser mais simples sera melhor :
![[Pasted image 20260721193422.png]] 

## Implementação vigente

Os primeiros bonecos usam silhuetas procedurais ainda mais simples que a referência: cabeça quadrada, tronco e membros desenhados por linhas. Soldados, cinco variações de Guerreiros e inimigos usam cores e pequenos acessórios diferentes. Movimento e ataques já acontecem independentemente do desenho, permitindo adicionar sprites, animações simples e efeitos visuais sem reescrever a gameplay.

Detalhes em [[unidades e posicionamento]].

## Arquitetura para a evolução gráfica

- Cada deck possui uma identidade temática independente das regras.
- Toda carta e unidade colocada registra um `VisualId` estável.
- Bases possuem chaves próprias: `base_pharaoh_incomplete_pyramid` e `base_steam_machine_house`.
- O HUD procedural é somente o renderer provisório. Sprites, flipbooks, Niagara/VFX, retratos e cenários poderão resolver essas chaves futuramente.
- A troca de arte não deve alterar custo, habilidade, cópias, posicionamento ou lógica de combate.

Direções temáticas: [[Terras do Faraó]] e [[Era do Vapor]].

## Evolução visual de 2026-08-01

- Arenas V4 simplificam as V3 para a mesma linguagem dos bonecos: contorno preto grosso, cores chapadas, formas largas e quase nenhuma microtextura.
- Faraó e Vapor possuem atlas 6×4: Soldado da Base + cinco Guerreiros, com duas poses reais de Idle e duas de Walk.
- Soldados no mesmo slot continuam entidades independentes e recebem fases de animação diferentes.
- A direção segue alvo/movimento apenas no Combate. Quando o Combate termina, as unidades do jogador voltam a olhar para a direita.
- Ataques e Campos concentram a expressividade em projéteis e VFX reutilizáveis, mantendo bonecos simples.
- Ver [[Docs/Sprites_Animacoes]] e [[Docs/Efeitos_Combate]].

## Contrato permanente de consistência visual — 2026-08-09

Esta é uma regra de produção, não apenas uma preferência: todo boneco, base,
campo, carta, arena e efeito novo deve parecer parte do mesmo jogo.

- Manter 2D cartoon simples, contorno escuro, poucas cores locais e leitura
  imediata no tamanho de uma célula do tabuleiro.
- Não usar ilustração realista, textura fotográfica, render 3D/PBR, gradiente
  complexo ou uma animação cara que só exista para uma carta.
- A identidade de cada facção vem de paleta, silhueta e VFX; o traço, a câmera
  e a proporção cartoon permanecem comuns a todas elas.
- Carta e ator de campo usam o mesmo `VisualId`/atlas aprovado, evitando que
  uma unidade pareça diferente ao sair da mão.
- Nenhuma arte aprovada é sobrescrita: criar uma versão `StyleLocked_V<N>`,
  validar tecnicamente e comparar visualmente com assets aprovados antes de
  apontá-la no catálogo.

O contrato completo e a ferramenta de validação estão em
[[Docs/Direcao_de_Arte_2D]]. A checagem técnica não substitui a revisão humana:
antes de integrar, comparar o asset ao menos com duas referências já aprovadas
no tamanho da carta e no tamanho real do tabuleiro.
