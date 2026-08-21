# Backlog de assets visuais — Parte 2

> Atualizado em 2026-08-16 a partir de
> `TestLogs/VisualAudit/CharacterVisualAudit.md` (fase `Before`).
>
> Este backlog não autoriza trocar assets diretamente. Toda substituição deve
> respeitar [Asset_Provenance.md](Asset_Provenance.md),
> [Direcao_de_Arte_2D.md](Direcao_de_Arte_2D.md) e
> [Pipeline_Sprites.md](Pipeline_Sprites.md).

## Regra de priorização

`P0` interrompe promoção de arte insegura; `P1` corrige identidade que já está
errada em jogo; `P2` elimina duplicação/alias de facções seguintes; `P3` protege
o que está correto; `P4` é a regressão final de todo o catálogo. Uma prioridade
maior só é considerada concluída quando a evidência técnica e a revisão humana
forem registradas — nunca apenas porque um PNG existe.

## Gate transversal — revisão humana do roster inteiro

O contrato estrutural cobre **64/64** identidades ativas (60 Guerreiros e 4
soldados de Base), mas cobre apenas regras declaradas. A validação automática
não enxerga anatomia plausível em cada quadro. Após a revisão humana posterior,
**11/64** identidades — os onze Guerreiros Faraó listados em
[Asset_Provenance.md](Asset_Provenance.md) — estão `APPROVED` e promovidas para
runtime. As outras **53/64** linhas permanecem `REVIEW_REQUIRED`. Essa decisão
parcial não libera qualquer arte não nomeada, inclusive da Poderosa Família.

Cada aprovação futura deve registrar, para Idle A, Idle B, Walk A e Walk B:

1. dois braços e duas mãos visíveis ou plausivelmente ocultos;
2. um objeto por mão, com arma, escudo e ferramenta em mãos distintas quando
   necessário;
3. continuidade lateral de equipamento entre os quatro quadros;
4. espécie, papel e silhueta compatíveis com a facção e com o contrato;
5. carta, fantasma, tabuleiro, primeiro spawn e inspeção usando a mesma
   identidade aprovada.

Uma falha devolve o arquivo para `REJECTED`; uma validação técnica de atlas não
substitui esse gate humano.

### Matriz de aceite das quatro facções

O mesmo aceite vale para Faraó, Vapor, Távola e Poderosa Família dos Ratos. Não
há exceção para uma facção que possua 0 aliases: os ratos preservam sua arte
ativa, mas ainda precisam da revisão humana de anatomia/equipamento antes de
serem declarados prontos. A matriz não representa conclusão.

| Facção | 16 identidades cobertas | Estado de identidade atual | Revisão humana | Resultado do aceite |
|---|---:|---|---|---|
| Terras do Faraó | 15 Guerreiros + Base | 11/15 Guerreiros promovidos; 4 aliases temporários ainda em correção P0 | 11 Guerreiros `APPROVED`; 4 Guerreiros `REVIEW_REQUIRED`; Base em revisão própria | pendente — promoção parcial |
| Era do Vapor | 15 Guerreiros + Base | aliases e primeiro frame em correção P1 | 16/16 `REVIEW_REQUIRED` | pendente |
| Távola Redonda | 15 Guerreiros + Base | duplicatas/aliases em correção P2 | 16/16 `REVIEW_REQUIRED` | pendente |
| Poderosa Família dos Ratos | 15 Guerreiros + Base | cadeia técnica preservada; espécie rato deve continuar correta | 16/16 `REVIEW_REQUIRED` | pendente |

O checklist de onze itens que decide essa matriz está em
[Asset_Provenance.md](Asset_Provenance.md). Ele deve ser marcado por identidade
e pelos quatro quadros; um único item pendente mantém a Parte Visual 2 em
andamento.

## P0 — Terras do Faraó: bloqueio de anatomia e identidade

**Estado após revisão humana:** onze Guerreiros Faraó foram promovidos para
runtime com aprovação individual. Restam exatamente quatro aliases temporários
da própria facção: `pharaoh_nakhtu_aa`, `pharaoh_medjay_warrior`,
`pharaoh_ra_archer` e `pharaoh_horus_eye`. A Base Faraó não pertence a esse lote
de onze e mantém sua revisão própria. A promoção parcial não transforma a
facção em arte final.

1. Manter `Pharaoh_Animation_Batch_A_*` em `REJECTED`; não importar, copiar ou
   apontar suas variantes para o catálogo.
2. Preservar o vínculo runtime dos onze `VisualId` promovidos; não os substituir
   por Batch A, por uma variante cromática ou por alias de outra identidade.
3. Produzir e aprovar uma linha individual somente para os quatro pendentes:
   `pharaoh_nakhtu_aa`,
   `pharaoh_medjay_warrior`, `pharaoh_ra_archer` e `pharaoh_horus_eye`.
4. Remover os quatro aliases temporários do catálogo e provar Carta = Spawn para
   as 15 cartas Faraó e o soldado-base.

**Critério P0:** nenhum asset rejeitado referenciado; 0 alias Faraó; os 15
Guerreiros e o soldado-base com carta, spawn e inspeção coerentes; revisão humana
de anatomia/equipamento aprovada em todos os quatro quadros. Os onze já
promovidos contam como concluídos e não voltam ao pool de produção.

## P1 — Era do Vapor: identidade de função e primeiro frame

**Estado da auditoria:** 8 aliases em runtime e 5 falhas de Carta = primeiro
frame de spawn. As identidades abaixo precisam de silhuetas próprias, sem trocar
papel por uma cópia próxima.

- `steam_armored_guard` → atualmente usa `steam_key_guard`;
- `steam_bastion_automaton` → `steam_brass_automaton`;
- `steam_pneumatic_hammer` e `steam_gear_duelist` → `steam_armored_welder`;
- `steam_pneumatic_agent` → `steam_soot_saboteur`;
- `steam_coil_hunter` → `steam_rail_gunner`;
- `steam_field_mechanic` → `steam_field_medic`;
- `steam_tesla_conductor` → `steam_tesla_engineer`.

Também revisar o primeiro frame de `steam_armored_guard`, `steam_coal_colossus`,
`steam_boiler_worker`, `steam_pneumatic_hammer`, `steam_gear_duelist`,
`steam_pressure_rifleman` e do soldado-base Vapor para que a arte da carta não
divirja do spawn.

**Critério P1:** 0 alias Vapor; cada máquina/arma é segura e lógica em todas as
poses; 16/16 carta = primeiro frame = tabuleiro = inspeção.

## P2 — Távola Redonda: eliminar duplicatas de cavaleiros

**Estado da auditoria:** 9 aliases em runtime e diversas linhas `DUPLICATED`,
mas Carta = Spawn está tecnicamente 15/15. A prioridade é recuperar leitura de
papel, não corrigir um asset ausente.

- `round_table_guardian` precisa se separar de `round_table_table_guardian`;
- `round_table_iron_knight`, `round_table_grail_knight` e
  `round_table_grail_bearer` não podem compartilhar `round_table_sir_galahad`;
- `round_table_mist_blade` não pode compartilhar `round_table_sir_lancelot`;
- `round_table_avalon_hunter` e `round_table_camelot_archer` não podem
  compartilhar `round_table_royal_archer`;
- `round_table_avalon_priestess` não pode compartilhar `round_table_merlin`;
- `round_table_avalon_mage` não pode compartilhar `round_table_avalon_witch`.

**Critério P2:** 0 alias Távola; cada cavaleiro, arqueiro e arcanista comunica
seu papel pela silhueta/arma, com proporções e contorno comuns ao restante do
jogo; 16/16 cadeia visual consistente após a troca.

## P3 — Poderosa Família: proteger a Máfia dos Ratos

**Estado da auditoria:** 0 aliases, 0 assets ausentes, 15/15 Guerreiros e Base
com cadeia Carta = Tabuleiro = Spawn = Inspeção. Não há tarefa de redesenho
autorizada para esta facção agora. Isso não é uma aprovação artística: as 16
identidades da facção também seguem `REVIEW_REQUIRED` até inspeção humana de
anatomia/equipamento.

1. Preservar `Units_PowerfulFamily_Rats_Animation_StyleLocked_V2.png` como atlas
   ativo; não substituir por humanos, mesmo como fallback.
2. Realizar apenas revisão humana de espécie, equipamento e coerência de mãos
   quando houver alteração futura.
3. Usar a facção como comparador de escala, contorno e leitura ao avaliar assets
   novos, sem copiar os personagens.

**Critério P3:** manter 0 alias e 16/16 identidades de ratos antropomórficos;
nenhuma regressão de espécie ou de conexão entre carta e tabuleiro.

## P4 — Regressão de catálogo e aceite visual global

Executar somente após as prioridades das facções acima:

1. Rodar a auditoria final e gerar `CharacterVisualAudit.json/.md` em fase
   `After`; alvo: 64 identidades lógicas, 64 aparências runtime únicas, 0 alias,
   0 `WRONG_IDENTITY`, 0 `DUPLICATED`, 0 `MISSING_ASSET`, e 64/64 em todas as
   comparações Carta/Board/Spawn/Inspeção.
2. Validar cada atlas em células `320 x 320`, quatro quadros, alpha real,
   padding, pivô e escala; uma aprovação técnica não substitui a revisão humana.
3. Capturar a galeria de carta, retrato, fantasma e tabuleiro nas resoluções
   requeridas; revisar a leitura contra duas peças aprovadas da mesma família.
4. Rodar os testes de identidade visual, card visual, bounds/pivô e alias; anexar
   os resultados ao `Log_da_IA.md` e a este backlog.
5. Só depois permitir que o catálogo aponte as versões `StyleLocked` aprovadas.

## Regra operacional atual

O backlog segue **em andamento**. O gerador de imagens pode produzir candidatos
diagnósticos, mas não fecha nenhum gate por si só: não se deve preencher lacunas
com aliases novos, arte de outra facção ou candidatos rejeitados. Cada peça deve
ser analisada individualmente quanto a estilo, anatomia, equipamento e leitura
de papel antes de uma promoção explícita.

Os onze candidatos Faraó nomeados em [Asset_Provenance.md](Asset_Provenance.md)
são a exceção documentada: foram `APPROVED` e `RUNTIME_PROMOTED` depois da
revisão humana. Os quatro pendentes continuam com aliases temporários; nenhum
arquivo Batch A, variante não aprovada ou candidato de outra facção é runtime.
A próxima produção começa por uma única das quatro linhas P0 restantes.
