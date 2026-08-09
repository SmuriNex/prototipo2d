# Contrato obrigatório de direção de arte 2D

> Estado: obrigatório para qualquer arte nova ou substituída a partir de 2026-08-09.
> Referências de linguagem: o protótipo atual, WorldBox e 9 Kings — não copiar seus assets.

## Objetivo

`DIMENSIONAL COLLISION` precisa parecer um único jogo, mesmo quando Faraó, Vapor,
Távola Redonda e futuras facções coexistirem no mesmo tabuleiro. A identidade é
**2D cartoon estratégico, simples e legível à distância**. A variedade vem das
silhuetas, cores de facção, efeitos e leitura de jogo; não de realismo, volume
3D ou excesso de detalhe.

Este contrato é uma regra de produção. Um asset que não o cumprir não entra no
catálogo visual nem substitui um asset aprovado.

## Pilares que não mudam

1. **Contorno:** silhuetas e elementos importantes usam contorno escuro,
   consistente e claramente mais escuro que o preenchimento. O traço deve ter
   espessura visual próxima entre unidades, estruturas, campos e cartas.
2. **Cor chapada:** cada elemento usa poucos tons locais (base, sombra simples,
   luz simples e, quando necessário, um acento). Gradientes suaves, ruído,
   pintura realista, reflexos fotográficos e texturas muito detalhadas não são
   permitidos.
3. **Leitura instantânea:** a função da peça deve ser entendida em cerca de um
   segundo na escala do tabuleiro: corpo/silhueta, arma ou acessório e cor de
   tipo têm prioridade sobre detalhes pequenos.
4. **Proporções cartoon:** cabeças, armas, capacetes e estruturas podem ser
   levemente exagerados para leitura. Anatomia realista, microdetalhe de rosto,
   materiais PBR e sombreado 3D não pertencem ao estilo.
5. **Câmera e perspectiva:** arte vista de cima/3/4, adequada à arena
   horizontal. Não misturar perspectiva frontal realista com peças cartunescas
   de visão superior.

## Regras por família de asset

### Unidades e bases

- Cada guerreiro deve caber em uma silhueta simples e preservar a mesma
  espessura de contorno dos soldados existentes.
- A identidade de facção é dada por paleta, arma, capacete e emblema; não por
  uma mudança de renderização. Um Cavaleiro da Távola e um Soldado do Vapor
  devem parecer feitos pelo mesmo ilustrador.
- Atlas de unidade de produção usam células `320 x 320`, quatro colunas e
  padding físico mínimo de `20 px` em todos os lados. A pose não pode atravessar
  a célula vizinha.
- Para animação, reutilizar a mesma estrutura de poses (idle, caminhada, ataque
  curto e hit simples) e variar arma/VFX. Animações devem ser econômicas;
  movimento, impacto e projétil explicam mais que muitos quadros.
- Bases seguem a mesma paleta chapada e borda escura das unidades. A base no
  cenário é a única representação clicável; cards/miniaturas não criam uma
  segunda base sobre ela.

### Arenas e cenário

- Arena é uma moldura de tabuleiro horizontal: borda temática, área central
  desobstruída e contraste suficiente com unidade, grade, projétil e barra de
  vida.
- Pedra, areia, metal e madeira são sugeridos por formas largas e 2–4 marcas
  gráficas, nunca por fotografia, ruído de alta frequência ou textura realista.
- Uma arena pode ter fundo opaco, desde que ele seja uma composição cartoon
  plausível. Atlas de unidades/campos precisam de alpha real.
- O cenário não usa personagens, textos ou VFX que possam ser confundidos com
  peças de jogo.

### Cartas, campos e estruturas

- Carta é UI limpa: moldura, ícone/silhueta, nome e informações legíveis. O
  ícone deve repetir a linguagem de contorno e paleta do ator em campo.
- Campo/estrutura deve comunicar o papel por forma e cor: defesa robusta,
  dano apontado, buff luminoso controlado, debuff com cor contrastante.
- Não criar uma ilustração detalhada na mão e outro boneco de linguagem
  diferente no tabuleiro. `VisualId` e atlas aprovados são a fonte visual dos
  dois locais.

### VFX, projéteis e animação

- VFX são curtos, legíveis e reutilizáveis: pulso, brilho, projétil, impacto,
  aura e ícone de status.
- Usar paleta da facção/tipo e contorno ou núcleo contrastante. Evitar partículas
  realistas, fumaça volumétrica, blur forte, faíscas excessivas e efeitos que
  escondem o tabuleiro.
- Um efeito não altera a silhueta-base da unidade nem exige uma animação
  exclusiva para cada carta.

## Proibições explícitas

- Foto, pintura realista, render 3D/PBR, anatomia detalhada ou textura de alta
  frequência.
- Gradiente complexo, filtro de IA com acabamento incompatível, brilho plástico
  e sombra difusa realista.
- Contorno claro/inexistente em uma peça quando os demais atores usam contorno
  escuro.
- Ícones ou sprites sem alpha quando forem destinados a atlas de unidades ou
  campos.
- Alterar arte aprovada no mesmo arquivo sem revisão. Criar uma versão nova
  (`*_StyleLocked_V<N>.png`) e atualizar o catálogo depois da aprovação.

## Trava de estilo e revisão obrigatória

1. Use a referência aprovada mais próxima da família (unidade, arena, campo ou
   carta) antes de desenhar/gerar qualquer asset novo.
2. Nomeie a arte aprovada com `StyleLocked`, por exemplo
   `Units_RoundTable_Animation_StyleLocked_V3.png`, **ou** registre-a em um
   manifest de referência com caminho, dimensão e referência aprovada.
3. Rode a checagem técnica antes de importar:

   ```powershell
   python MeuProjeto/Scripts/validate_art_style_contract.py `
     --unit-atlas MeuProjeto/Content/Art/Units/RoundTable/Units_RoundTable_Animation_StyleLocked_V3.png `
     --unit-atlas MeuProjeto/Content/Art/Units/RoundTable/Units_RoundTable_NewWarriors_StyleLocked_V3.png `
     --field-atlas MeuProjeto/Content/Art/Fields/RoundTable/Fields_RoundTable_StyleLocked_V3.png
   ```

4. Faça revisão humana em tamanho de carta e em tamanho de célula do tabuleiro.
   Verifique: contorno, paleta, perspectiva, silhueta, legibilidade, coerência
   com pelo menos duas peças já aprovadas e ausência de aparência realista.
5. Só então importe/aponte o `VisualId` no catálogo e faça screenshot de
   validação no jogo.

## O que a validação automática garante — e o que não garante

`validate_art_style_contract.py` é não destrutivo. Ele verifica formato PNG,
RGBA quando necessário, dimensão/grade esperada, alpha ou fundo de arena
plausível, ausência de chroma-key dominante e trava de nome/manifest.

Ele **não consegue provar sozinho** que dois desenhos parecem ter sido feitos
pelo mesmo artista. A revisão humana acima é obrigatória para semelhança de
traço, nível de detalhe, paleta e linguagem visual. Uma aprovação técnica sem
essa revisão não é aprovação artística.

## Critério de aceite visual

Uma implementação nova só é aceita quando:

- passa na validação técnica sem erro;
- mantém a leitura dos bonecos e campos em screenshot de jogo;
- é aprovada visualmente contra o contrato por comparação direta;
- não quebra atlas, padding, animação, `VisualId` nem fallback de runtime.
