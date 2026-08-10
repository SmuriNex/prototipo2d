# Sprites e animações

## Estado vigente após quatro facções

O catálogo ativo possui 44 identidades (40 Guerreiros + 4 soldados-base), 176 PaperSprites, 88 PaperFlipbooks e 16 Campos. Números antigos de 22/88/44 abaixo são históricos.

O soldado-base Vapor usa `Units_Steam_Animation_StyleLocked_V4.png`, que preserva escudo e chave nos dois frames de Idle e Walk. Os Campos da Távola usam `Fields_RoundTable_StyleLocked_V4.png`; o Estandarte é contínuo e os brilhos separados da Pedra de Excalibur permanecem intencionais.

A auditoria compara área alfa, bounding box, centroide, componentes, histograma e silhueta espacial, registra SHA-256 e confirma no runtime a cadeia PNG → UTexture2D → FNSVisualRegion → UNSUnitVisualWidget.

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

Os atlas são recortados em 88 `PaperSprite` persistentes. Há 44 `PaperFlipbook` — Idle e Walk para cada uma das 22 unidades — em `Content/Art/Units/Flipbooks`. `FNSVisualAssetSlots` liga cada `VisualId` aos flipbooks por referências suaves; o teste carrega os assets e exige pelo menos dois keyframes em cada estado. Quando uma textura importada não possui resolução de atlas válida, o catálogo usa o PNG-fonte equivalente para manter os frames íntegros.

O renderer UMG atual reproduz as mesmas regiões e timings para preservar a composição horizontal do HUD. Se a apresentação migrar depois para componentes Paper2D no mundo, os assets e IDs já estão prontos sem alteração no gameplay. Slots Attack/Hit/Death continuam reservados para animações corporais futuras; hoje esses estados usam pose curta e VFX desacoplado.

O gerador reproduzível fica em `MeuProjeto/Scripts/create_unit_flipbooks.py` e registra `PAPER2D_FLIPBOOK_GENERATION_SUCCESS` ao concluir os assets.

## Ampliação visual dos dez novos Guerreiros

Os novos atlas V2 foram produzidos usando os atlas vigentes como referência direta de estilo. Eles preservam contorno preto limpo, cel shading, proporções humanoides, leitura lateral e as paletas ouro/azul do Faraó e cobre/ciano do Vapor:

- `Content/Art/Units/Pharaoh/Units_Pharaoh_NewWarriors_Isolated_V2.png`
- `Content/Art/Units/Steam/Units_Steam_NewWarriors_Isolated_V2.png`

Cada atlas novo tem 5 linhas por 4 colunas (`Idle A`, `Idle B`, `Walk A`, `Walk B`). O normalizador `normalize_new_warrior_atlases.py` remove franjas do chroma, isola cada célula e garante padding. O gerador Paper2D agora conclui 88 sprites e 44 flipbooks para 22 identidades visuais, além das quatro texturas importadas: 136 assets persistentes no conjunto.

O teste `-NewWarriorVisualIntegrityTest` exige, para os dez novos IDs, retrato sem fallback, dois frames de Idle, dois de Walk, flipbooks carregáveis, perfil próprio de ataque/impacto, orientação bilateral e estabilidade do pool fixo de efeitos. A captura comparativa real fica em `Saved/Screenshots/NewWarriorsUI.png`.
