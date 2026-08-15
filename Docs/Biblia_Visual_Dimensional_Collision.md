# Bíblia Visual — Dimensional Collision

Status: contrato de produção obrigatório. Versão 1.0 — pré-produção artística.

## Princípio de identidade

Dimensional Collision é um auto-battler 2D de fantasia dimensional com leitura de ação imediata. A arte não imita obras existentes: usa silhueta forte, exagero controlado, luz dramática e materiais claros para que cada guerreiro seja reconhecido em carta, tabuleiro e combate.

Regra de aprovação: se um personagem perder nome, texto e cor, sua silhueta ainda deve sugerir função, facção e arma. Se depender de um acessório minúsculo para ser identificado, o design falha.

## Linguagem compartilhada

- Ilustração 2D cartoon de alto acabamento, nunca foto-realista nem pixel-art aleatória.
- Contorno externo escuro azul-carvão `#14212A`, peso aparente uniforme de 3–5 px no tamanho de produção.
- Sombra curta em cel-shading: uma massa de sombra fria e, no máximo, um tom de luz quente. Sem gradientes lavados.
- Volume por forma, não por textura: 2–3 tons por material, detalhes apenas onde ajudam a leitura.
- Luz de cena vem de cima e levemente de trás; unidade recebe borda de luz da cor de sua facção quando necessário.
- Fundo é menos contrastado e menos saturado que a unidade. A unidade nunca usa a mesma luminosidade do solo atrás dela.
- Evitar anatomia genérica, clip-art, olhos realistas, ruído, logos, símbolos de franquias e referências proprietárias.

## Escala, pivô e sprite

| Elemento | Regra |
| --- | --- |
| Célula de atlas | 320×320 px RGBA |
| Pivô | centro horizontal, 72% vertical; base dos pés na mesma linha em todos os frames |
| Padding mínimo | 24 px em todos os lados |
| Poses mínimas | Idle A, Idle B, Walk A, Walk B |
| Ataque | animação própria quando disponível; caso contrário pose, deslocamento, flash, efeito e impacto coerentes |
| Filtro | nearest/pixel-art somente se a folha tiver sido desenhada para isso; no padrão atual usar filtro consistente sem mipmap borrado |
| Transparência | alpha real; nenhum fundo chroma, vazamento de frame, borda cortada ou arte de outra célula |

Soldado normal ocupa aproximadamente 72% da altura do Guerreiro. Tanques podem ser 112–120% da largura média; Assassinos devem ler mais estreitos e inclinados; Atiradores precisam ter arma e linha de tiro legíveis; Suportes devem mostrar a fonte de utilidade sem necessariamente serem magos.

## Hierarquia de papéis

- **Tanque:** massa baixa/larga, escudo, armadura, postura fixa e centro visual pesado.
- **Duelista:** arma dominante, pernas abertas, diagonal de movimento e silhueta de confronto individual.
- **Assassino:** assimetria, capa/cauda/tecido ou lâmina curta, inclinação à frente e peso concentrado.
- **Suporte:** objeto funcional reconhecível — kit médico, estandarte, instrumento, runa, ferramenta ou autoridade.
- **Atirador:** postura lateral, arma longa/arca/besta/fuzil/magia de trajetória e espaço negativo ao redor do projétil.

## Facções

### Terras do Faraó

Materiais: pedra arenito, linho, ouro envelhecido, turquesa ritual, obsidiana. Paleta: areia `#C48A45`, ouro `#E7B94F`, teal `#38BFC2`, sombra violeta profunda `#32254A`.

Cada identidade deve responder visualmente se é guarda, caçador, sacerdote, criatura ou emissário de uma divindade. Sobek deve parecer guerreiro/guardião de Sobek; Bastet deve ser veloz e felina; Anúbis deve comunicar caçada e funerário; não basta aplicar adereços egípcios a corpos genéricos.

### Era do Vapor

Materiais: ferro, latão, cobre, carvão, vidro teal e vapor. Paleta: carvão `#26313A`, cobre `#B66A36`, latão `#D8A845`, teal `#45BBC1`.

Silhuetas devem distinguir equipamento industrial, pressão, ferramentas e artilharia. Nada de “medieval pintado de cinza”.

### Távola Redonda

Materiais: aço frio, couro, pedra, tecido real e ouro discreto. Paleta: azul real `#315D9C`, prata `#B9C7D4`, vermelho real `#A43C3F`, ouro `#D0A44B`.

Camelot não é quinze homens de armadura: arqueiro, feiticeira, guardião, cavaleiro negro, médico/místico e duelista precisam ser distinguíveis por arma, proporção, capa, escudo e postura.

### Poderosa Família — Máfia dos Ratos

Todos são ratos antropomórficos, nunca humanos com orelhas ou máscara. Orelhas, focinho, cauda e proporções de roedor devem sobreviver à leitura em tamanho de tabuleiro.

Materiais: lã de terno, couro, madeira escura, metal de arma e letreiros noturnos. Paleta: vinho `#713344`, verde-petróleo `#244E51`, creme sujo `#D7C6A1`, dourado velho `#B99043`.

Hierarquia aparece na silhueta: Don largo e impecável; guarda-costas massivo; atirador fino e comprido; infiltrador baixo e inclinado; médico com bolsa/equipamento; contrabandista carregando mercadoria.

## Arenas

Arena é cenário e leitura, não uma carta nem uma entidade separada. Cada arena tem primeiro plano, moldura/arquitetura e centro de combate limpo. Não embutir grade, texto ou indicadores de UI no PNG.

O lado do jogador e o lado inimigo são separados por iluminação e composição, não por uma divisão opaca. O fundo atrás de unidades deve ter menor contraste. Bases já pertencem à composição da arena: nunca duplicar com uma segunda imagem sobreposta.

## VFX

Todo efeito deve responder: origem → trajetória → impacto → consequência.

- flecha: projétil com ponta/núcleo, trilha curta e impacto físico;
- tiro: recuo/flash, traçador curto e faísca no alvo;
- raio: núcleo energizado, ramificação pequena e clarão de contato;
- cura: pulso, partículas ascendentes e mudança visual no alvo;
- escudo: contorno/placa translúcida com leitura imediata;
- status: marca distinta acima ou junto ao alvo, sem poluir a silhueta;
- morte: flash, fragmentos coerentes com material e dissipação curta.

Não usar círculos semânticos genéricos como solução final. VFX nunca encobre barra de vida, retrato ou célula inteira por mais de um instante.

## Cartas, HUD e inspeção

Cartas sempre mostram: retrato, nome, raridade (Comum branco, Incomum verde, Rara amarelo), função e custo. Moldura e fundo carregam facção; raridade não é substituída por cor de facção.

HUD segue três níveis: informação de partida (vida/ouro/rodada), decisão imediata (mão/tabuleiro) e detalhe sob demanda (inspeção/conselho). Painéis não podem parecer caixas cinza de ferramenta. Toda informação clicada deve fechar ao clicar fora/ESC.

Conselho de Guerra usa ícone, categoria, impacto e retrato quando há alvo. Sinergia informa progresso, envolvidos e benefício, sem virar parede técnica de texto.

## Gate de revisão

Todo asset novo precisa passar:

1. `StyleLocked`: paleta, linha, sombra e proporção compatíveis com esta bíblia.
2. Integridade técnica: RGBA, dimensões, grade, pivô, padding e referências válidas.
3. Leitura em carta e no tabuleiro em 1280×720 e 1920×1080.
4. Comparação direta com duas unidades da mesma facção e duas de outra facção: coerente sem ser clone.
5. Captura runtime aprovada antes de substituir alias ou placeholder.

Assets abaixo desse padrão ficam marcados como `ReferenceOnly` ou `Prototype`; jamais como final.
