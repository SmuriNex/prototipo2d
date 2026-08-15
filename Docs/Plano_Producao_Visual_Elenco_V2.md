# Plano de producao visual — elenco Combat V2

## Regra de identidade

O elenco Combat V2 possui **60 Guerreiros jogaveis** (15 por faccao). Cada carta
tem `VisualId` proprio e usa exatamente o mesmo identificador na mao, fantasma,
tabuleiro, inspecao e VFX. Nenhuma faccao pode reutilizar arte de outra faccao.

O contrato de estilo aplicavel e [Direcao_de_Arte_2D.md](Direcao_de_Arte_2D.md):
2D cartoon de leitura imediata, contorno escuro consistente, cor chapada,
silhueta forte, perspectiva 3/4 e animacao economica. Arte realista, 3D, foto,
textura detalhada e sprites sem alpha nao entram no projeto.

## Estado honesto em 2026-08-13

O jogo esta funcional, mas **ainda nao esta visualmente aprovado**. Os 60
`VisualId`s resolvem retrato, sprite, animacao e VFX sem fallback magenta, porem
isso mede encadeamento tecnico, nao identidade artistica. Os atlas humanos V1 da
Poderosa Familia foram reprovados e desligados. O candidato V2 de ratos cobre as
16 identidades da faccao sem alias e passou os gates de especie e Paper2D. Farao,
Vapor e Tavola ainda mantem uma divida global de 18 aliases entre os 60 Guerreiros.

Ainda nao se deve chamar isso de arte final individual: parte do elenco V2 usa
uma pose aprovada da mesma faccao como cobertura temporaria enquanto suas
silhuetas finais sao produzidas. Isto e intencional, visivel no catalogo
`NSVisualCatalogSubsystem`, e evita introduzir sprites de estilo incompativel so
para preencher lacunas.

### Referencia de producao aprovada tecnicamente

`Content/Art/References/Pharaoh/Pharaoh_Roster_Concept_StyleLocked_V1.png` e a
folha de conceito dos 15 Faraos. Ela possui RGBA real, bordas transparentes e
as quinze silhuetas previstas. Ainda e uma referencia de identidade: nao e
atlas runtime, pois nao contem as quatro poses por unidade nem a grade 320x320
final. Ela so pode orientar os proximos atlas, nunca substituir uma folha de
animacao sem passar os validadores e a revisao humana.

`Content/Art/References/Steam/Steam_Roster_Concept_StyleLocked_V1.png` cumpre o
mesmo papel para os 15 Guerreiros da Era do Vapor: RGBA real, fundo removido e
paleta carvao/cobre/teal. Tambem nao e um atlas de runtime e continua sujeita ao
mesmo processo de quatro poses e grade final.

`Content/Art/References/RoundTable/RoundTable_Roster_Concept_StyleLocked_V1.png`
continua como referencia da Tavola. A antiga
`PowerfulFamily_Roster_Concept_StyleLocked_V1.png` foi reprovada: ela mostra
humanos e nao pode orientar a faccao. A substituta
`PowerfulFamily_Rat_Roster_Concept_Review_V3.png` esta em revisao e apresenta
soldado-base + 15 ratos mafiosos distintos. Ela declara a especie correta, mas
nao e `StyleLocked`, nao e atlas de animacao e ainda depende de aprovacao humana
de traco, proporcao e legibilidade. Nenhuma referencia entra no runtime antes de
virar atlas de animacao validado.

## Entrega obrigatoria por faccao

Cada faccao recebera folhas de producao `StyleLocked` com capacidade real para
**16 identidades** (soldado-base + 15 Guerreiros). O plano anterior 4 x 6 + 4 x
5 comportava apenas 11 linhas e foi invalidado.

| Faccao | Folha A | Folha B | Conteudo |
|---|---:|---:|---|
| Terras do Farao | 4 x 8 | 4 x 8 | soldado + 15 guerreiros |
| Era do Vapor | 4 x 8 | 4 x 8 | soldado + 15 guerreiros |
| Tavola Redonda | 4 x 8 | 4 x 8 | soldado + 15 guerreiros |
| Poderosa Familia | 4 x 16 | — | soldado + 15 guerreiros; candidato V2 materializado |

- Celula: `320 x 320`; quatro colunas representam Idle A, Idle B, Walk A e
  Walk B.
- Cada linha e uma silhueta unica; padding minimo de 20 px e pe no centro
  inferior.
- A arena continua sem personagens ou texto embutido; somente unidades e Base
  recebem atlas de produção.
- Cada substituicao cria uma nova versao `*_StyleLocked_V<N>.png`; nunca
  sobrescreve uma folha aprovada.

## Ordem de producao e aceite

1. Fazer a folha de cada faccao a partir da referencia aprovada dela, mantendo
   espessura de contorno, escala e poucas cores locais.
2. Rodar `validate_art_style_contract.py` e os validadores de sprites/Paper2D.
3. Importar a nova versao, apontar o `VisualId` da unidade e remover somente o
   alias temporario correspondente.
4. Validar carta, fantasma, tabuleiro, animacao e VFX na mesma captura de jogo.
5. Comparar visualmente com duas pecas aprovadas e registrar a revisao no
   `Log_da_IA.md`.

Uma folha nao e aceita por passar apenas no teste tecnico: ela tambem precisa
ser aprovada visualmente contra o contrato. Assim evitamos que um boneco novo
pareca pertencer a outro jogo.
