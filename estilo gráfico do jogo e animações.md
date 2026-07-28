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
