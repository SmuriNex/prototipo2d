# Marco 4 — Távola Redonda e consistência artística

> [!warning] CHECKPOINT HISTÓRICO — BETA 2 / ARTE 2D
> Snapshot preservado para rastreabilidade; o contrato 2D não é a direção final. Consulte [[Rework 2.5D]].

Data: 2026-08-09  
Estado: implementado e validado em processo Unreal isolado.

## Entrega

- Terceira Facção jogável: **Távola Redonda**.
- Base: **Castelo de Camelot**.
- Pool ativo: 10 Guerreiros e 4 Campos; sem Suportes ativos nesta fase.
- Arena, unidades e Campos em arte 2D cartoon simples, com contorno escuro, cores chapadas e leitura de tabuleiro.
- Quatorze `VisualId` de carta/ator/VFX resolvidos para a mesma identidade visual.
- Dois atlas de unidades, um atlas de Campos e flipbooks Paper2D para os 11 slots da Facção (soldado da Base + 10 Guerreiros).

## Contrato de arte obrigatório

Naquele checkpoint, `Docs/Direcao_de_Arte_2D.md` era a regra vigente para qualquer asset novo; esse contrato foi retirado do Vault atual:

1. Não misturar arte realista, 3D/PBR, textura fotográfica ou microdetalhe com o estilo 2D cartoon do jogo.
2. Trabalhar a diferença entre Facções por paleta, silhueta e VFX; manter contorno, câmera, proporção e nível de detalhe em comum.
3. Versionar arte aprovada como `StyleLocked_V<N>`; nunca sobrescrever arte aprovada silenciosamente.
4. Rodar `validate_art_style_contract.py` e realizar revisão humana contra ao menos duas referências aprovadas, em escala de carta e de tabuleiro, antes de integração.

O validador garante formato, alpha, dimensões/grade, fundo permitido e trava de versão. Ele não pode julgar sozinho a autoria visual ou a semelhança de traço; a revisão humana é obrigatória.

## Validações aprovadas

| Validação | Resultado |
|---|---|
| Build `MeuProjetoEditor Win64 Development -NoUnity -NoPCH` | aprovado |
| `-RoundTableDataTest` | `ROUND_TABLE_DATA_TEST_SUCCESS` — 14 ativas, 10 Guerreiros, 4 Campos, 20 especializações descritas |
| Evolução | `CARD_EVOLUTION_LIMITS_SUCCESS` — Guerreiro NV5, Campo NV3, Facção sem Suporte tratada corretamente |
| Fusão | `MERGE_TRANSACTION_TEST_SUCCESS` |
| Campo/VFX | `FIELD_VISUAL_TEST_SUCCESS` |
| Integridade de modelos | `NEWWARRIORVISUALINTEGRITYTEST_SUCCESS` — 20 modelos validados, incluindo os 10 da Távola |
| Paper2D | `PAPER2D_FLIPBOOK_GENERATION_SUCCESS` e `SPRITEFRAMEVALIDATIONTEST_SUCCESS` — 132 sprites, 66 flipbooks |
| Contrato de arte | `ART_STYLE_CONTRACT_SUCCESS assets=4` |
| Tabuleiro | `BOARD_2D_VISUAL_TEST_SUCCESS` |

## Evidência visual

- `MeuProjeto/Saved/Screenshots/Board2D.png`
- `MeuProjeto/Saved/Screenshots/FieldVisual.png`

As duas capturas foram renderizadas em execução isolada, sem fechar ou alterar a sessão de Editor do usuário.
