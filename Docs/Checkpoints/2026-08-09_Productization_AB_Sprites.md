# Productization A/B — baseline e integridade global de sprites

> [!warning] CHECKPOINT HISTÓRICO — BETA 2 / SPRITES
> Preservado como evidência da antiga produção 2D. Não orienta a arte futura do Rework. Consulte [[Rework 2.5D]].

## Resultado

Os defeitos foram reproduzidos antes da correção e eliminados por fontes novas, sem sobrescrever a arte aprovada:

- `unit_steam_base_soldier`: o escudo desaparecia entre `Idle0` e `Idle1`; razão de área 0,693.
- `round_table_camelot_banner`: componente isolado de 654 px, razão 0,013 em relação ao corpo principal.
- `round_table_excalibur_stone`: quatro partículas separadas foram revisadas e preservadas como brilho intencional.

Fontes novas:

- `Content/Art/Units/Steam/Units_Steam_Animation_StyleLocked_V4.png`
- `Content/Art/Fields/RoundTable/Fields_RoundTable_StyleLocked_V4.png`

As fontes anteriores permanecem no repositório. O catálogo visual e o manifesto Paper2D apontam para V4.

## Evidências antes/depois

- `MeuProjeto/Saved/SpriteAudit/Before/`
- `MeuProjeto/Saved/SpriteAudit/After/`

Cada diretório contém quatro folhas de unidades, quatro folhas de Campos, `SpriteSourceManifest.json` com SHA-256/IDs/rects/assets e `SpriteSemanticReport.json`. A captura real do tabuleiro Vapor pós-correção está em `After/BoardRuntime_Steam_After.png`.

## Pipeline e testes

- Paper2D: 8 atlases, 44 identidades, 176 PaperSprites e 88 PaperFlipbooks.
- `-SpriteSemanticIntegrityTest`: 44 unidades, 176 frames, 16 Campos, 0 bloqueios.
- `-SpriteRuntimeConsistencyTest`: PNG → Texture → Region → Widget coerente.
- `-FieldSpriteSemanticTest`: 16 Campos; partículas intencionais reportadas sem remoção automática.
- `-SpriteAllFactionContactSheetTest`: 8 folhas, quatro facções e manifesto completo.
- Regressões de dados, frames, integridade, estresse e VFX passaram.

Logs: `MeuProjeto/Saved/Logs/ProductizationAfterSprites/`.

## Observação honesta

As folhas comparativas usam a mesma `FNSVisualRegion` consumida por `UNSUnitVisualWidget` e registram o caminho de runtime. A captura do tabuleiro confirma o widget real. Uma renderização UMG dedicada de cada identidade, linha a linha, ainda pode ser acrescentada como evidência editorial, mas não há divergência de PNG/Texture/Region no teste de runtime.
