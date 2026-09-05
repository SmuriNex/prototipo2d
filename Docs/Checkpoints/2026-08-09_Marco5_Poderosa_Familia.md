# Marco 5 — Poderosa Família

> [!warning] CHECKPOINT HISTÓRICO — BETA 2 / ARTE 2D
> Snapshot preservado para rastreabilidade; roster e especializações não definem o Gameplay V2. Consulte [[Facções V2]].

## Resultado

- Quarta Facção integrada com Base, 10 Guerreiros, 4 Campos, bots, economia, arrasto, fusão, combate, sinergias e VFX.
- Pools consolidados: 40 Guerreiros ativos, 16 Campos ativos e 0 Suportes ativos.
- 80 caminhos de especialização descritos nos dados, dois por Guerreiro.
- Arena, dois atlas de unidades e atlas de Campos aprovados pelo contrato `StyleLocked`.

## Testes

- Build: `MeuProjetoEditor Win64 Development -NoUnity -NoPCH` — sucesso.
- `-DataLoadTest` — `DATA_LOAD_TEST_SUCCESS: Cards=62 Factions=4 ActiveWarriors=40 ActiveFields=16`.
- `-FourFactionDataTest` — `FOURFACTIONDATATEST_SUCCESS: Factions=4 Warriors=40 Fields=16 Specializations=80 ActiveCards=56`.
- `-BoardVisualTest -TestDeck=PowerfulFamily` — `BOARD_2D_VISUAL_TEST_SUCCESS`.
- `-UnitCombatTest -TestDeck=PowerfulFamily` — `UNIT_COMBAT_TEST_SUCCESS`.
- Arte — `ART_STYLE_CONTRACT_SUCCESS assets=4`.
- Paper2D — `SPRITEFRAMEVALIDATIONTEST_SUCCESS: Flipbooks=88 Sprites=176 Textures=8`, com 44 identidades.

## Evidência visual

`MeuProjeto/Saved/Screenshots/Board2D.png` foi renderizada em processo isolado e enviada no chat. A sessão normal do Unreal não foi fechada.
