# Vertical slice visual

## Arquitetura

A lógica permanece nos Actors e componentes de gameplay. A apresentação foi separada em três camadas:

- `UNSVisualCatalogSubsystem`: carrega texturas, resolve `VisualId`, regiões de atlas, cores e fallbacks.
- `UNSVisualEffectSubsystem`: recebe eventos visuais efêmeros de gameplay e mantém até 32 eventos leves.
- `UNSBoardUnitVisualComponent` e `UNSBoardFieldVisualComponent`: pertencem aos Actors, traduzem estado de gameplay em apresentação e mantêm widgets persistentes.
- `UNSBoardHUDWidget`: UMG principal; organiza arena, barra superior, ranking, Base, mão, feedback de interação e apresentações do mundo.

`ANSBoardArenaActor::BoardToWorld` é o ponto único de conversão da grade lógica para posição no mundo. A câmera é ortográfica. O HUD procedural antigo só é habilitado com `-LegacyHUD`, como fallback de diagnóstico.

## Direção de arte

Os cenários são estáticos e podem conter mais detalhe. Unidades, Campos e retratos usam silhuetas simples, contorno forte, poucas cores chapadas e sem microdetalhes. Isso facilita separar braços/equipamentos, criar poses e futuramente migrar para flipbooks ou animação por partes.

- Terras do Faraó: areia, pedra, ouro e turquesa.
- Era do Vapor: ferro, cobre, fuligem e azul frio.

## Cadastrar um VisualId

1. Defina `VisualId` no JSON da carta em `MeuProjeto/Content/Data`.
2. Coloque a textura em `MeuProjeto/Content/Art/Units`, `Fields` ou `Board`.
3. Adicione o mapeamento de textura/região em `UNSVisualCatalogSubsystem::BuildCatalog`.
4. Para atlas, informe UV/posição normalizada e cor de destaque em `FNSVisualRegion`.
5. Execute `-DataLoadTest` e um teste visual.

Os retratos das cartas reutilizam a mesma definição visual da unidade ou Campo. Trocar o mapeamento no catálogo atualiza carta e apresentação no tabuleiro sem tocar na lógica da carta.

## Fallbacks

Se o arquivo não puder ser carregado, o catálogo cria uma textura quadriculada magenta/preta em memória e registra `VISUAL_ID_FALLBACK`. Há resolução por `VisualId`, tema e variante; um ID ausente nunca impede a partida.

## HUD UMG

O HUD cria a árvore UMG uma única vez. As cinco cartas e painéis são reaproveitados e somente seus dados/estado visual são atualizados. Os componentes visuais dos Actors entregam seus widgets persistentes ao canvas principal, mas continuam responsáveis por animação, vida, escudo e status.

Durante drag-and-drop, UMG mostra células válidas/inválidas, fantasma da carta/unidade, preview no slot, área de Campo e mensagens contextuais. A grade não fica permanentemente desenhada.

## Feedback visual

- Unidade: Idle, Walk, Attack, Hit e Death por transformação leve; flash; dano/cura/crítico flutuante; Vida, escudo e estados.
- Campo: estrutura própria, Vida, pulso de ativação, reação ao dano e estado destruído.
- Base: construção reconhecível no cenário, painel com nível/custo e pulso de melhoria nos soldados.
- Suporte: escudo, cura, buff/debuff e textos de estado aparecem no alvo correspondente.
- VFX: um pool fixo de 20 linhas/pulsos UMG representa flechas, Tesla, Morteiro, Praga, Areia, escudo, vapor e buffs sem criar widgets durante o combate.

## Testes visuais automatizados

- `-DragPreviewTest -TestDeck=Pharaoh`: captura `DragPreview.png` com grade, fantasma, preview e custo.
- `-FieldVisualTest -TestDeck=Steam`: captura `FieldVisual.png` com estrutura, Vida e pulso ativo.
- `-UnitCombatTest -TestDeck=Steam`: captura `UnitCombat.png` com unidades em combate e VFX.
- `-BoardVisualTest -TestDeck=Pharaoh|Steam`: captura a composição geral em `Board2D.png`.

## Resoluções

`FNSBoardScreenLayout` calcula a composição para 1280×720, 1920×1080 e ultrawide. A escala DPI do viewport é compensada antes de posicionar widgets e interpretar hover.

## Assets atuais

- `Art/Board/Arena_Pharaoh.png`
- `Art/Board/Arena_Steam.png`
- `Art/Units/Units_Pharaoh.png`
- `Art/Units/Units_Steam.png`
- `Art/Fields/Fields_All.png`

São PNGs prototípicos carregados em runtime para acelerar a vertical slice. Uma futura produção pode convertê-los para assets nativos Paper2D mantendo os mesmos `VisualId`.
