# Sprites e animações

## Direção visual vigente

O protótipo usa personagens 2D simples, com contorno escuro, cores chapadas e poucos detalhes. A prioridade é leitura rápida, silhueta reconhecível e baixo custo de produção. As arenas V4 seguem a mesma linguagem; versões anteriores foram preservadas.

## Atlases atuais

- `Content/Art/Units/Pharaoh/Units_Pharaoh_Animation_V1.png`
- `Content/Art/Units/Steam/Units_Steam_Animation_V1.png`

Cada atlas possui 6 linhas por 4 colunas. As linhas representam Soldado da Base e cinco Guerreiros. As colunas são `Idle A`, `Idle B`, `Walk A` e `Walk B`. São poses realmente diferentes; o movimento não depende mais de bob, rotação ou escala do desenho estático.

O catálogo resolve regiões por `VisualId`. `FNSUnitAnimationSet` mantém Idle/Walk; `UNSUnitVisualWidget` troca frames; `UNSBoardUnitVisualComponent` escolhe o estado. Cada unidade recebe um deslocamento de fase determinístico para que Soldados no mesmo slot não marchem sincronizados.

## Máquina visual de estados

Estados: `Idle`, `Walk`, `Attack`, `Hit` e `Death`.

- Idle e Walk usam frames reais.
- Attack usa pose mais deslocamento curto; o ataque visual vem do subsistema de efeitos.
- Hit aplica flash curto e texto de dano.
- Death aplica pose de queda e dissipação.
- No Combate, a direção segue alvo e depois movimento, com zona morta de 0,015.
- Ao terminar o Combate, as unidades do jogador voltam obrigatoriamente a olhar para a direita.
- Somente `CharacterImage` espelha; barras, Campeão, nível e status nunca são invertidos.
- Os atlas usam endereçamento `Clamp`, `NoTile` e recorte interno de meio texel para impedir vazamento de pés, armas ou capacetes de células vizinhas.
- Death não rotaciona mais a imagem para fora do widget: barras, status, Campeão e seleção somem imediatamente; o corpo dissipa por completo em 0,7 s e a UI é restaurada na Preparação.

## Assets Paper2D persistentes

Os dois atlases também foram importados como `Texture2D` e recortados em 48 `PaperSprite` persistentes. Há 24 `PaperFlipbook` — Idle e Walk para cada uma das 12 unidades — em `Content/Art/Units/Flipbooks`. `FNSVisualAssetSlots` liga cada `VisualId` aos flipbooks por referências suaves; o teste carrega os assets e exige pelo menos dois keyframes em cada estado.

O renderer UMG atual reproduz as mesmas regiões e timings para preservar a composição horizontal do HUD. Se a apresentação migrar depois para componentes Paper2D no mundo, os assets e IDs já estão prontos sem alteração no gameplay. Slots Attack/Hit/Death continuam reservados para animações corporais futuras; hoje esses estados usam pose curta e VFX desacoplado.

O gerador reproduzível fica em `MeuProjeto/Scripts/create_unit_flipbooks.py` e registra `PAPER2D_FLIPBOOK_GENERATION_SUCCESS` ao concluir os 74 assets.
