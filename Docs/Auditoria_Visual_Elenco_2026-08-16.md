# Auditoria visual do elenco — 2026-08-16

## Regra global de direção de arte

Todo elemento visível de **Dimensional Collision** deve pertencer à mesma
família visual: `dimensional_collision_2d_cartoon_v1`.

- Cartoon 2D estratégico, formas legíveis em visão afastada e contorno
  azul-carvão firme;
- poucos tons por material, cel-shading curto e paletas por facção;
- sem foto, 3D/PBR, realismo pictórico, pixel-art isolada ou arte de outra
  linguagem visual;
- carta, fantasma, tabuleiro, inspeção e animação devem representar a mesma
  identidade, com proporção e leitura compatíveis;
- personagens têm exatamente dois braços e duas mãos. A combinação de armas,
  escudo, ferramentas e poses deve ser fisicamente possível em todos os quatro
  quadros;
- uma arte não é promovida por estar tecnicamente válida: é necessária revisão
  humana de estilo, anatomia, equipamento, papel e continuidade de animação.

## Estado da auditoria

A fonte de dados detalhada é `TestLogs/VisualAudit/CharacterVisualAudit.json`
e `CharacterVisualAudit.md`. O conjunto atual possui 64 identidades lógicas:
60 Guerreiros e 4 soldados-base.

| Facção | Identidades | Aliases temporários | Situação principal |
|---|---:|---:|---|
| Terras do Faraó | 16 | 14 | P0: animais/deuses literais, papéis errados e identidades compartilhadas. |
| Império do Vapor | 16 | 8 | P1: silhuetas e equipamentos que não comunicam vários papéis. |
| Távola | 16 | 9 | P1: cavaleiros, suportes e arqueiros reutilizados fora do seu papel. |
| Poderosa Família dos Ratos | 16 | 0 | P2: espécie correta e visuais únicos, mas equipamento/papel ainda requer revisão. |

O encadeamento técnico Carta → Tabuleiro → primeiro frame de Spawn → Inspeção
está coberto para 64/64 identidades. Isso não constitui aprovação artística:
repetir a mesma arte incorreta em todos os pontos continua incorreto.

## Gates de promoção

Uma arte só pode substituir um atlas ativo quando todos os gates abaixo forem
verdes:

1. `VisualId` e facção corretos, sem fallback ou alias não aprovado;
2. espécie e identidade narrativas legíveis;
3. papel/arma/escudo coerentes com a carta;
4. anatomia possível: duas mãos, um uso coerente por mão e item de duas mãos
   quando aplicável;
5. quatro poses com continuidade de equipamento e silhueta;
6. escala, pivô, recorte e alpha corretos;
7. comparação humana com peças já aprovadas da mesma família de estilo;
8. capturas reais em carta, tabuleiro, inspeção e galeria runtime;
9. revisão humana marcada explicitamente como aprovada.

Até isso ocorrer, o estado correto é `REVIEW_REQUIRED` e
`runtime_allowed = false` para candidatos novos.

## Decisões vigentes

- O lote `Pharaoh_Animation_Batch_A_*` está rejeitado definitivamente por
  anatomia/equipamento impossível. Não pode ser reprocessado nem usado como
  referência de runtime.
- A candidata individual da Sacerdotisa do Sol usa um único cajado solar de
  duas mãos e permanece somente em diagnóstico. Ela não foi aprovada nem
  promovida porque ainda precisa comparação de estilo e revisão humana.
- A Poderosa Família é exclusivamente uma máfia de ratos antropomórficos.
  Referências humanas dessa facção são incompatíveis e não podem voltar ao
  runtime.
- Aliases atuais são dívida temporária explicitamente auditada, nunca uma forma
  de considerar duas cartas visualmente concluídas.
