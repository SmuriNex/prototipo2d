# Proveniência de assets — Parte Visual 2

> Última atualização: 2026-08-16  
> Escopo: somente sprites/retratos de unidades e seus candidatos de produção.  
> Fonte de verdade técnica: `TestLogs/VisualAudit/CharacterVisualAudit.json` e
> `TestLogs/VisualAudit/CharacterVisualAudit.md` (fase `Before`), em conjunto
> com `TestLogs/VisualAudit/AnatomyEquipmentContractValidation.md`. A decisão
> humana posterior registrada nesta página substitui o estado `Before` somente
> para os onze `VisualId` Faraó explicitamente listados como promovidos.

## Regra de entrada no runtime

Um candidato da Parte 2 é evidência diagnóstica, **não é automaticamente** um
asset aprovado de runtime nem uma referência StyleLocked. O destino diagnóstico
previsto é `Saved/Diagnostics/VisualPart2/Generated/<Faccao>`. A exceção atual
é o lote de **onze candidatos individuais Faraó** na seção
"Candidatos individuais do Faraó": eles concluíram a revisão humana e estão
**promovidos para runtime** por `VisualId`. Esta decisão de proveniência autoriza
o vínculo no catálogo, carta, fantasma, tabuleiro, spawn e inspeção; ela não
autoriza reutilizar qualquer outro PNG de staging nem o lote Batch A rejeitado.

Todo candidato que não estiver nomeado na tabela de promoção só pode ser
importado ou referenciado pelo catálogo visual após cumprir, nesta ordem:

1. validação de formato, alpha, grade, padding e estilo técnico;
2. revisão humana de estilo contra `Direcao_de_Arte_2D.md`;
3. revisão humana frame a frame de anatomia e equipamento;
4. vínculo 1:1 entre o `VisualId`, carta, fantasma, tabuleiro e inspeção;
5. captura no jogo e regressões visuais registradas.

Os testes automáticos detectam problemas técnicos, aliases e consumo de atlas.
Eles **não** conseguem provar que duas mãos, armas, escudos ou membros são
fisicamente possíveis. Após a revisão humana posterior, há **11/64**
identidades aprovadas para anatomia/equipamento/estilo: os onze Guerreiros
Faraó listados abaixo. As outras **53/64** permanecem `REVIEW_REQUIRED`.
Uma passagem estrutural automática, por si só, não libera nenhuma arte.

Os quatro Guerreiros Faraó ainda pendentes — `pharaoh_nakhtu_aa`,
`pharaoh_medjay_warrior`, `pharaoh_ra_archer` e `pharaoh_horus_eye` — continuam
em `REVIEW_REQUIRED` e seus aliases são **temporários**, nunca arte final. A
unidade-base Faraó continua fora deste lote de onze e conserva sua revisão
própria. A promoção parcial não altera a proibição de importar ou reutilizar
PNGs não listados explicitamente nesta página.

## Baseline da auditoria vigente

| Métrica | Resultado |
|---|---:|
| Identidades lógicas | 64 (60 Guerreiros + 4 soldados de Base) |
| Identidades físicas nos atlas | 49 |
| Aparências únicas resolvidas no runtime | 47 |
| Aliases em runtime | 31 |
| Dívida de identidade | 17 |
| Carta = tabuleiro | 64/64 |
| Carta = primeiro frame de spawn | 48/64 |
| Carta = inspeção | 64/64 |
| Assets ausentes | 0 |
| Lote Pharaoh Animation Batch A referenciado pelo runtime | não |
| Candidatos individuais Faraó promovidos para runtime | 11/15 Guerreiros |
| Guerreiros Faraó ainda pendentes / aliases temporários | 4/15 |
| Aprovações humanas de anatomia/equipamento/estilo | 11/64 |

Portanto, a cadeia técnica não possui asset ausente, mas o elenco ainda não tem
identidade visual final: quatro aliases Faraó permanecem temporários e há dívida
de produção também em Vapor e Távola. A Poderosa Família é a única facção sem
alias na auditoria atual; isso não equivale a aprovação humana final.

## Matriz de aceite visual — obrigatória para as quatro facções

Esta matriz é um **requisito de aceite**, não um relatório de conclusão. Ela se
aplica integralmente às quatro facções, inclusive à Poderosa Família: estar sem
alias técnico não torna os ratos automaticamente aprovados em anatomia,
equipamento, escala ou leitura. A Parte Visual 2 só poderá ser aceita quando
toda linha atender aos onze itens abaixo e tiver evidência registrada.

| Facção | Escopo lógico | Identidade que deve ser preservada | Estado atual de alias | Gate humano atual | Candidatos Parte 2 no runtime | Aceite da Parte 2 |
|---|---:|---|---|---|---|---|
| Terras do Faraó | 15 Guerreiros + 1 Base | humanos do culto/império; animais somente como máscara, elmo ou ornamento | 4 aliases temporários nos Guerreiros pendentes | 11/15 Guerreiros `APPROVED`; 4/15 `REVIEW_REQUIRED`; Base em revisão própria | sim, 11 Guerreiros | pendente — promoção parcial |
| Era do Vapor | 15 Guerreiros + 1 Base | humanos industriais e autômatos humanoides; arma/ferramenta legível | 8 aliases ativos | 16/16 `REVIEW_REQUIRED` | não | pendente |
| Távola Redonda | 15 Guerreiros + 1 Base | humanos de cavalaria e magia arturiana; função distinta por silhueta | 9 aliases ativos | 16/16 `REVIEW_REQUIRED` | não | pendente |
| Poderosa Família dos Ratos | 15 Guerreiros + 1 Base | ratos antropomórficos mafiosos; nunca humanos como fallback | 0 aliases ativos | 16/16 `REVIEW_REQUIRED` | não | pendente |

### Checklist de aceite por facção e por identidade — 11 itens

Cada uma das 16 identidades de cada facção deve cumprir todos os itens. A
marcação `OK` técnica sem a inspeção humana dos quadros não fecha este checklist.

1. `VisualId` lógico, carta, fantasma, tabuleiro, primeiro spawn e inspeção
   resolvem a mesma identidade visual aprovada.
2. Nenhum alias, duplicata deliberada, fallback de outra facção ou asset
   rejeitado participa da cadeia ativa.
3. A espécie e a facção estão corretas: Faraó humano, Vapor humano/autômato,
   Távola humana e Poderosa Família rato antropomórfico.
4. O papel de combate é reconhecível pela silhueta, postura e equipamento em
   escala de carta e tabuleiro.
5. Cada quadro mostra exatamente dois braços e duas mãos visíveis ou
   plausivelmente ocultos, sem fusões, membros extras ou desaparecimentos.
6. Cada mão segura no máximo um objeto; arma, escudo, ferramenta e foco ocupam
   posições fisicamente possíveis e consistentes.
7. A lateral de arma, escudo e acessórios permanece coerente entre Idle A,
   Idle B, Walk A e Walk B; item de duas mãos permanece um único item.
8. Os quatro quadros respeitam célula, alpha, padding, pivô inferior e escala
   do atlas sem corte, encolhimento ou salto perceptível.
9. O estilo corresponde ao jogo: cartoon 2D em 3/4, contorno escuro, 2–3 tons
   locais, leitura simples e sem realismo/fotografia/PBR.
10. Carta, retrato, fantasma e unidade de campo usam a mesma paleta, espécie,
    silhueta e equipamento; não há ilustração de carta contraditória.
11. Capturas reais de carta, tabuleiro, spawn, inspeção e galeria foram
    revisadas por humano, anexadas à auditoria e receberam decisão explícita
    `APPROVED` ou `REJECTED` para cada identidade.

Enquanto houver um único item pendente em qualquer uma das quatro linhas da
matriz, a Parte Visual 2 continua **em andamento**.

## Referências de estilo aprovadas para orientar produção

| Facção | Referência de identidade | Uso permitido |
|---|---|---|
| Terras do Faraó | `Content/Art/References/Pharaoh/Pharaoh_Roster_Concept_StyleLocked_V1.png` | guiar paleta, silhueta e papel; não é atlas de runtime |
| Era do Vapor | `Content/Art/References/Steam/Steam_Roster_Concept_StyleLocked_V1.png` | guiar paleta, silhueta e papel; não é atlas de runtime |
| Távola Redonda | `Content/Art/References/RoundTable/RoundTable_Roster_Concept_StyleLocked_V1.png` | guiar paleta, silhueta e papel; não é atlas de runtime |
| Poderosa Família | `Content/Art/Units/PowerfulFamily/Units_PowerfulFamily_Rats_Animation_StyleLocked_V2.png` | atlas ativo de ratos; manter espécie e linguagem atuais |

O contrato comum é: cartoon 2D em 3/4, contorno escuro consistente, 2–3 tons
locais, leitura em escala pequena e animação econômica. Realismo, PBR, textura
fotográfica e uma ilustração de carta diferente do boneco de campo são proibidos.

## Lote definitivamente rejeitado

Os arquivos abaixo são evidência de tentativa e **nunca podem ser promovidos ao
runtime**, inclusive se passarem em validação de alpha ou tamanho. A revisão
humana encontrou anatomia/equipamento impossíveis — por exemplo, personagem com
duas espadas e escudo, ou espada e escudo ocupando a mesma mão.

| Arquivo | Estado | Motivo |
|---|---|---|
| `Docs/ArtReferences/Part2/Pharaoh/Pharaoh_Animation_Batch_A_StyleLocked_Candidate_V1.png` | `REJECTED` | anatomia/equipamento impossíveis; staging, fora do runtime |
| `Docs/ArtReferences/Part2/Pharaoh/Pharaoh_Animation_Batch_A_StyleLocked_Chroma_Candidate_V1.png` | `REJECTED` | mesma origem rejeitada; fundo cromático não altera a decisão |
| `Docs/ArtReferences/Part2/Pharaoh/Pharaoh_Animation_Batch_A_StyleLocked_RGBA_Candidate_V1.png` | `REJECTED` | mesma origem rejeitada; conversão para RGBA não altera a decisão |
| `Docs/ArtReferences/Part2/Pharaoh/Pharaoh_Animation_Batch_A_StyleLocked_RGBA_Candidate_V2.png` | `REJECTED` | mesma origem rejeitada |
| `Docs/ArtReferences/Part2/Pharaoh/Pharaoh_Animation_Batch_A_StyleLocked_RGBA_Candidate_V3.png` | `REJECTED` | mesma origem rejeitada |
| `Docs/ArtReferences/Part2/Pharaoh/Pharaoh_Animation_Batch_A_StyleLocked_RGBA_Candidate_V4.png` | `REJECTED` | mesma origem rejeitada |

`REJECTED` é permanente para esse lote. Não reutilizar nenhum frame, recorte ou
variante dele para compor atlas novo.

## Candidatos individuais do Faraó

Após revisão humana de estilo, anatomia, equipamento e leitura nos quatro
quadros, os onze candidatos abaixo foram promovidos para runtime. A coluna de
arquivo fixa a variante aprovada; Chroma, variantes anteriores e qualquer
arquivo não listado não herdam aprovação. A autorização é por `VisualId`, não
por recorte reutilizável.

| VisualId | Variante aprovada | Ocupação revisada de mãos/equipamento | Estado |
|---|---|---|---|
| `pharaoh_sobek_scale` | `Docs/ArtReferences/Part2/Pharaoh/pharaoh_sobek_scale_AnimationRow_StyleLocked_RGBA_Candidate_V4.png` | mão esquerda: um escudo; mão direita: um khopesh; exatamente dois braços e duas mãos | `APPROVED` / `RUNTIME_PROMOTED` |
| `pharaoh_necropolis_sentinel` | `Docs/ArtReferences/Part2/Pharaoh/pharaoh_necropolis_sentinel_AnimationRow_StyleLocked_RGBA_Candidate_V1.png` | guerreiro humano funerário; escudo e arma em mãos distintas | `APPROVED` / `RUNTIME_PROMOTED` |
| `pharaoh_tahtib_master` | `Docs/ArtReferences/Part2/Pharaoh/pharaoh_tahtib_master_AnimationRow_StyleLocked_RGBA_Candidate_V2.png` | bastão longo de madeira controlado por duas mãos; sem carruagem | `APPROVED` / `RUNTIME_PROMOTED` |
| `pharaoh_desert_champion` | `Docs/ArtReferences/Part2/Pharaoh/pharaoh_desert_champion_AnimationRow_StyleLocked_RGBA_Candidate_V1.png` | guerreiro humano com uma lâmina cerimonial; sem arma duplicada | `APPROVED` / `RUNTIME_PROMOTED` |
| `pharaoh_bastet_assassin` | `Docs/ArtReferences/Part2/Pharaoh/pharaoh_bastet_assassin_AnimationRow_StyleLocked_RGBA_Candidate_V1.png` | humana com máscara felina vestível; uma lâmina por mão apenas quando ambas forem visíveis e distintas | `APPROVED` / `RUNTIME_PROMOTED` |
| `pharaoh_anubis_hunter` | `Docs/ArtReferences/Part2/Pharaoh/pharaoh_anubis_hunter_AnimationRow_StyleLocked_RGBA_Candidate_V1.png` | humano com elmo/máscara de chacal; lança de perseguição de duas mãos coerente | `APPROVED` / `RUNTIME_PROMOTED` |
| `pharaoh_anubis_blade` | `Docs/ArtReferences/Part2/Pharaoh/pharaoh_anubis_blade_AnimationRow_StyleLocked_RGBA_Candidate_V1.png` | humano com meia máscara; uma arma principal coerente | `APPROVED` / `RUNTIME_PROMOTED` |
| `pharaoh_amon_follower` | `Docs/ArtReferences/Part2/Pharaoh/pharaoh_amon_follower_AnimationRow_StyleLocked_RGBA_Candidate_V1.png` | humano com plumas/incenso e cajado; sem cabeça/animal literal | `APPROVED` / `RUNTIME_PROMOTED` |
| `pharaoh_heka_priest` | `Docs/ArtReferences/Part2/Pharaoh/pharaoh_heka_priest_AnimationRow_StyleLocked_RGBA_Candidate_V1.png` | sacerdote humano, cajado/papiro; nenhum membro ou foco extra | `APPROVED` / `RUNTIME_PROMOTED` |
| `pharaoh_embalmer` | `Docs/ArtReferences/Part2/Pharaoh/pharaoh_embalmer_AnimationRow_StyleLocked_RGBA_Candidate_V2.png` | embalsamador humano, ferramentas de cânopo coerentes | `APPROVED` / `RUNTIME_PROMOTED` |
| `pharaoh_sun_priestess` | `MeuProjeto/Saved/Diagnostics/VisualPart2/Generated/Pharaoh/pharaoh_sun_priestess_AnimationRow_StyleLocked_RGBA_Candidate_V1.png` | sacerdotisa humana com um único cajado solar de duas mãos; sem escudo/arma secundária | `APPROVED` / `RUNTIME_PROMOTED` |

Quatro Guerreiros Faraó seguem pendentes e conservam somente aliases
temporários da própria facção; não podem ser marcados como arte final nem usar
Batch A como fallback:

| VisualId pendente | Estado | Regra |
|---|---|---|
| `pharaoh_nakhtu_aa` | `REVIEW_REQUIRED` / `RUNTIME_ALIAS_TEMPORARY` | escudo e lança em mãos distintas; produzir/revisar linha própria |
| `pharaoh_medjay_warrior` | `REVIEW_REQUIRED` / `RUNTIME_ALIAS_TEMPORARY` | escudo e khopesh em mãos distintas; produzir/revisar linha própria |
| `pharaoh_ra_archer` | `REVIEW_REQUIRED` / `RUNTIME_ALIAS_TEMPORARY` | arco solar de duas mãos; produzir/revisar linha própria |
| `pharaoh_horus_eye` | `REVIEW_REQUIRED` / `RUNTIME_ALIAS_TEMPORARY` | arco composto de duas mãos; produzir/revisar linha própria |

### Gate humano obrigatório por linha e por quadro

- Há exatamente dois braços e duas mãos; não há mão fundida, membro extra ou
  membro desaparecido.
- Cada mão segura no máximo um objeto. Escudo precisa estar preso a uma mão/antebraço
  visível ou em posição de repouso plausível; não pode compartilhar a mesma mão
  de espada, cajado, arco ou arma de fogo.
- Armas, escudos, bolsas e emblemas permanecem no mesmo lado lógico em Idle A,
  Idle B, Walk A e Walk B. O movimento pode variar, a posse do objeto não.
- A unidade é humana quando o GDD a descreve como humana. Animal é símbolo,
  máscara, elmo ou ornamento — não uma troca literal de espécie.
- O rosto, o tronco, a base dos pés e a silhueta continuam legíveis na escala de
  carta e de tabuleiro, sem cortar a célula de `320 x 320`.

Falha em qualquer item devolve o candidato para `REJECTED`; não há “correção”
por alias, espelhamento ou recorte parcial. Os onze itens aprovados acima não
reduzem o gate dos quatro pendentes nem das outras facções.

## Produção assistida de candidatos

O gerador de imagens está disponível novamente, mas isso não autoriza promoção
automática de arte. Cada candidato deve ser produzido **uma identidade por vez**
e declarar explicitamente espécie, duas mãos, arma, escudo, papel e os quatro
quadros de animação. O arquivo primeiro fica em diagnóstico; só entra no
runtime depois dos gates técnico, anatômico, de estilo e da revisão humana.

Nenhuma lacuna pode ser preenchida com asset de facção errada, sprite de outro
jogo, alias novo ou recorte do lote rejeitado.

## Histórico de promoção

| Data | Asset/decisão | Estado de runtime | Evidência |
|---|---|---|---|
| 2026-08-15 | Pharaoh Animation Batch A e variantes | bloqueado definitivamente | auditoria `CharacterVisualAudit` + revisão humana |
| 2026-08-15 | candidatos individuais do Faraó | bloqueado até revisão | diagnósticos em `Saved/Diagnostics/VisualPart2/Generated/Pharaoh` |
| 2026-08-15 | atlas de ratos da Poderosa Família | ativo, preservado | auditoria: 0 aliases para a facção |
| 2026-08-16 | roster completo de 64 identidades | promoção bloqueada no snapshot `Before` | 0/64 revisões humanas de anatomia/equipamento aprovadas naquele snapshot; substituído parcialmente pela revisão humana posterior abaixo |
| 2026-08-16 | candidata Sacerdotisa do Sol | bloqueada no snapshot `Before` | RGBA diagnóstica; estado substituído pela promoção individual posterior abaixo |
| 2026-08-16 | 11 candidatos individuais Faraó | `APPROVED` / `RUNTIME_PROMOTED` | revisão humana posterior: estilo, anatomia, equipamento, quatro quadros e leitura no jogo; variantes exatas na tabela desta página |
| 2026-08-16 | `pharaoh_nakhtu_aa`, `pharaoh_medjay_warrior`, `pharaoh_ra_archer`, `pharaoh_horus_eye` | `REVIEW_REQUIRED` / alias temporário | os quatro Guerreiros restantes do Faraó ainda não receberam promoção individual |
| 2026-08-16 | `Pharaoh_Animation_Batch_A_*` | `REJECTED` permanente | decisão preservada; nenhuma aprovação individual a revoga |

Qualquer linha nova nesta tabela deve informar: caminho exato, `VisualId`, versão,
resultado técnico, resultado de anatomia/equipamento, screenshots de carta e
tabuleiro e decisão explícita de promoção ou bloqueio.
