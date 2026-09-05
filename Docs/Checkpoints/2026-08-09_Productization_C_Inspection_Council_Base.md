# Checkpoint de productização — Marco C

> [!warning] CHECKPOINT HISTÓRICO — BETA 2
> Snapshot preservado para rastreabilidade; não é especificação atual. Consulte [[Rework 2.5D]].

Data: 2026-08-09

## Resultado

O Marco C fecha a leitura estratégica antes de ativar as especializações:

- a ficha de entidade usa retrato 2D do mesmo catálogo do card/ator, barras separadas de Vida e Escudo, atributos em duas colunas e área rolável;
- Guerreiros exibem função, raridade, nível, célula, DPS, defesa, ritmo, alcance, crítico, valor de venda, desempenho do combate, sinergias e efeitos com nomes públicos;
- o layout já possui as seções de Especialização e Poder Máximo para quando a escolha funcional for ativada no Marco D;
- Campos usam a mesma linguagem visual e mostram integridade, defesa, pulso, cobertura, ativações e efeitos permanentes;
- o Conselho apresenta três Diretivas com categoria, Tier, escopo e valores do Tier; a etapa de alvo apresenta retrato real, função, nível, posição, estado de Campeão, especialização e efeitos;
- a Base não recebe uma segunda imagem nem um retângulo permanente. O cenário continua sendo a arte principal e um tooltip pequeno aparece apenas no hover, confirmação ou pulso de upgrade.

## Evidências

- build `MeuProjetoEditor Win64 Development -NoUnity -NoPCH`: sucesso;
- `ENTITYINSPECTIONUXTEST_SUCCESS` em 1280x720, 1280x800, 1920x1080 e 2560x1080; as dimensões físicas dos PNGs foram verificadas após repetir com `-ForceRes`;
- `COUNCILPORTRAITTARGETTEST_SUCCESS`;
- `BASEINTERACTIONVISUALTEST_SUCCESS`;
- regressões aprovadas: `ENTITYINSPECTIONTEST_SUCCESS`, `BASE_UPGRADE_TEST_SUCCESS`, `WARCOUNCILDATATEST_SUCCESS`, `WAR_COUNCIL_FLOW_TEST_SUCCESS` e `DATA_LOAD_TEST_SUCCESS`.

Capturas principais:

- `Saved/Screenshots/EntityInspectionUX.png`;
- `Saved/Screenshots/CouncilPortraitTarget.png`;
- `Saved/Screenshots/WarCouncilUI.png`;
- `Saved/Screenshots/BaseInteractionVisual.png`.

## Próximo marco

O Marco D ativará a escolha irreversível entre duas Especializações no NV3 e o Poder Máximo no NV5. A UI já está preparada, mas a comprovação de efeitos funcionais pertence ao teste dedicado de especialização, não a este checkpoint.
