# Auditoria semântica visual — 2026-08-13

## Escopo e conclusão

Auditoria somente-leitura do GDD, dos quatro catálogos de cartas e decks, do
catálogo visual, dos atlas ativos, das arenas, das Bases e dos perfis de VFX.
Os quatro decks estão estruturalmente íntegros: cada um possui 15 Guerreiros
ativos, 15 `VisualId`s distintos e exatamente as mesmas 15 entradas no deck.

O problema observado na Poderosa Família não era uma troca de deck ou vazamento
entre facções. O runtime selecionava a arena e os IDs corretos, mas os dois atlas
ligados a esses IDs mostravam humanos. Esses atlas foram desligados do runtime e
substituídos pelo atlas candidato `Units_PowerfulFamily_Rats_Animation_StyleLocked_V2.png`.
Ele contém soldado-base + 15 Guerreiros, todos ratos antropomórficos e sem aliases.

## Matriz das facções

| Facção | Dados ativos | Silhuetas distintas usadas pelos 15 IDs | IDs ligados a outro personagem por alias | Arena e Base | Principais incompatibilidades |
|---|---:|---:|---:|---|---|
| Terras do Faraó | 15/15 | 9 | 14 | Corretas para Pirâmide/arenito | Mestre de Tahtib usa a arte de `desert_chariot`; Amon usa Sacerdote de Rá; Heka e Embalsamador repetem Thoth; Sacerdotisa do Sol usa sacerdote masculino. |
| Era do Vapor | 15/15 | 10 | 8 | Corretas para Casa de Máquinas | Operário da Caldeira aparece como assassino de duas lâminas; Colosso não tem silhueta de colosso; Mecânico repete Médica; Caçador de Bobinas repete Artilheiro. |
| Távola Redonda | 15/15 | 9 | 9 | Corretas para Camelot | Ferro, Graal e Portador repetem Galahad; Lâmina da Névoa repete Lancelot; Sacerdotisa repete Merlin; Caçador repete Arqueiro Real. |
| Poderosa Família | 15/15 | 15 ratos distintos | 0 | Tema mafioso correto; arena requer revisão de detalhe | Corrigida no runtime. A nova arte passou o contrato técnico e o gate de espécie; ainda aguarda aceite visual humano da captura em escala real. |

Os aliases restantes estão declarados como cobertura temporária em
`NSVisualCatalogSubsystem.cpp`, nos elencos Faraó, Vapor e Távola. A Família não
participa mais desse mecanismo. O teste runtime atual mede 42 aparências únicas
para 60 Guerreiros e mantém a dívida global de 18 aliases explicitamente vermelha.

## VFX

| Facção | Perfis de ataque específicos | Quedas para soldado genérico | `action.vfx_id` com definição nominal |
|---|---:|---:|---:|
| Terras do Faraó | 1/15 | 14 | 0/15 |
| Era do Vapor | 7/15 | 8 | 0/15 |
| Távola Redonda | 6/15 | 9 | 0/15 |
| Poderosa Família | 15/15 | 0 | 15/15 |

`FindAttackVisualDefinition` devolve `unit_base_soldier` para qualquer ID sem
perfil. Um `action.vfx_id` desconhecido recebe cor branca e largura padrão. A
Poderosa Família foi corrigida e agora registra os 15 IDs nominais; as outras
três facções ainda precisam do mesmo tratamento. Os testes globais que aceitam
apenas um ponteiro não nulo não comprovam identidade de VFX.

## Gates e estado das referências

- O validador técnico dos 12 assets ativos aprovou dimensões e transparência,
  mas encontrou cinco `STYLE_LOCK_MISSING`: dois atlas de Faraó, o atlas novo
  de Vapor e as arenas de Faraó e Vapor.
- O validador declara explicitamente que não mede espécie, semelhança de traço,
  perspectiva, paleta ou nível de detalhe. Por isso os atlas humanos da Família
  passam no gate técnico.
- `PowerfulFamily_Roster_Concept_StyleLocked_V1.png` está **reprovada** e foi
  removida do conjunto `assets` aprovado do manifesto de referências.
- O nome histórico dessa folha ainda contém `StyleLocked`. O validador técnico
  atual aceita esse sufixo sem consultar a lista negativa; portanto,
  `rejected_assets` é um veto semântico que precisa ser respeitado pelo pipeline
  e pela revisão humana, não uma correção automática do PNG legado.
- `PowerfulFamily_Rat_Roster_Concept_Review_V3.png` declara
  `anthropomorphic_rat`, mas permanece em `review_assets`, com
  `style_locked: false` e `runtime_ready: false`.
- A V3 continua sendo somente conceito de revisão. O runtime usa um atlas de
  produção separado, 4 x 16, com células 320 x 320 e quatro poses por identidade.
- `POWERFUL_FAMILY_VISUAL_SEMANTICS_SUCCESS` confirmou 16/16 vínculos, espécie,
  origem de textura e silhuetas únicas, incluindo o soldado-base.
- `SPRITEFRAMEVALIDATIONTEST_SUCCESS` confirmou o pipeline completo atual:
  7 texturas, 49 identidades físicas, 196 sprites e 98 flipbooks.

## Gate de aceite recomendado

Uma facção só deve ser marcada como visualmente pronta quando, ao mesmo tempo:

1. cada soldado-base e cada um dos 15 Guerreiros possuir silhueta individual;
2. espécie, arma, função e proporção coincidirem com o GDD;
3. carta, fantasma, tabuleiro e inspeção resolverem a mesma identidade;
4. os VFX específicos não dependerem do perfil do soldado genérico;
5. os validadores técnicos passarem e uma captura runtime receber revisão
   visual humana.
