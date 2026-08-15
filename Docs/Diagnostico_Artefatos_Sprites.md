# Diagnóstico de artefatos de sprites

## Escopo vigente

A auditoria visual cobre somente Soldados da Base e Guerreiros ativos. O
catálogo atual deve resolver uma silhueta consistente, uma região de atlas
válida e um único componente visual para cada unidade. Sistemas removidos não
participam de geração, captura, inspeção ou regressão.

## O que a auditoria procura

- recorte que atravessa a célula do atlas;
- frame vazio, duplicado ou com fallback magenta;
- acessórios soltos ao inverter direção, atacar ou morrer;
- barras, nível, status ou seleção espelhados junto do corpo;
- duplicidade de widget, sprite ou emissão de efeito após troca de arena;
- asset sem alpha, padding ou linguagem visual compatível com o contrato 2D.

## Correção de referência

As folhas aprovadas usam células de unidade `320 x 320`, quatro poses
(`Idle A`, `Idle B`, `Walk A`, `Walk B`) e padding físico mínimo de 24 px.
`Clamp`, inset UV, `Nearest`, `NoMipmaps`, `Pixels2D` e `NeverStream`
complementam o padding; não o substituem.

O renderer mantém exatamente uma apresentação visível por entidade. Sombra e
arma que pertencem ao PNG são diagnosticadas como partes da silhueta, sem criar
componentes falsos no painel de debug. O efeito visual nunca aplica dano ou
escolhe alvo.

## Testes vigentes

- `-SpriteArtifactReproductionTest`: percorre Spawn, Idle, Walk, direção,
  combate, evolução, troca de arena, retorno e recriação de Guerreiros.
- `-SpriteFrameValidationTest`: valida todos os `VisualId` ativos de unidade,
  textura, UV, pivot, filtro, mip, endereço, duração, duplicidade e fallback.
- `-SpriteFacingTest`: valida alvo, deslocamento, zona morta e retorno das
  unidades do jogador para a direita ao fim do Combate.
- `-WalkAnimationTest` e `-AttackVisualTest`: validam as poses e os efeitos
  desacoplados de ataque/impacto.
- `-EntityInspectionTest`: valida ficha de unidade e fechamento por `Esc` ou
  clique fora.

## Teste manual

1. Abra `L_Board2D`, escolha uma Facção e observe Idle/Walk de Soldados e
   Guerreiros.
2. Inicie o combate e aguarde mudança de direção, ataque, hit e morte.
3. Volte à Preparação e confirme que as unidades do jogador olham à direita.
4. Posicione, reposicione, evolua Guerreiros e alterne o tabuleiro observado.
5. Para diagnóstico, inicie com `-SpriteArtifactDebug`, selecione uma unidade
   e use F1–F7.

O diagnóstico só é aprovado quando não há recorte residual, fallback,
duplicidade ou quebra do contrato visual em uma captura real de jogo.
