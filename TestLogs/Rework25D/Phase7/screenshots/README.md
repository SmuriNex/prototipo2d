# Fase 7A + 7B — evidências visuais atuais

Capturas produzidas em 30/08/2026 pelo runtime real de
`/Game/Core/L_Board25D_Prototype`, com RHI ativo (`-RenderOffscreen`) e HUD do
jogo. Nenhuma imagem desta lista veio de uma execução anterior à implementação
da Fase 7.

| Marco | Screenshot final | Evidência validada pelo runtime |
|---|---|---|
| Rodada 1 | `Phase7_Round1_20260830_201538.png` | Preparação; Doutrina antes da Preparação; mão 5; Ouro 10; 8 jogadores |
| Rodada 4 | `Phase7_Round4_20260830_201537.png` | Conselho I; fase WarCouncil; 8 opções; ordem de 8 jogadores; turno local |
| Rodada 10 | `Phase7_Round10_20260830_201558.png` | alerta da Fratura; marco consumido uma vez |
| Rodada 11 | `Phase7_Round11_20260830_201600.png` | ativação da Fratura; conteúdo da 7C ainda ausente |
| Proteção de derrotas | `Phase7_EconomyProtection_20260830_201439.png` | 3 derrotas; proteção ativa; renda 3; Ouro 17; Fortuna sincronizada |
| Fusão/implantação | `Phase7_MergeDeployment_20260830_201440.png` | NV3; 4 cópias; exigido 12; pago 12; pendente 0; Ouro 88 |

Logs correspondentes: `../runtime/Phase7Visual_<Marco>.log`. Cada um encerra
com `PHASE7_VISUAL_AUDIT_SUCCESS` e registra o caminho e o tamanho da imagem.

## Inspeção visual

- O banner autoritativo não se sobrepõe mais à mensagem contextual.
- R10 e R11 são legíveis e visualmente distintas.
- A linha de proteção cabe no painel e expõe resultado, renda, sequência e estado protegido.
- A unidade NV3 está integralmente visível, fora da área da classificação.
- Não foram observados recortes, sobreposições bloqueantes ou incoerências de equipamento nestes marcos.
