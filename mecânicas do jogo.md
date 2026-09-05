# Mecânicas do jogo — índice canônico atual

> [!important] ESTADO DO PROJETO
> As Fases 0–6D estão concluídas. A [[Docs/Rework25D/Phase7/Phase 7 - Overview|Fase 7]] está em andamento: 7A + 7B estão implementadas tecnicamente e 7C–7H permanecem pendentes. Para qualquer conflito de design atual, `Docs/Rework25D/` prevalece.

## Contratos mantidos

- 8 participantes começam com Base em `100 HP`.
- Existem quatro facções, cada uma com 10 Guerreiros V2 e poder próprio.
- **Guerreiro** é a unidade comprável, posicionável e evoluível; **Soldado normal** é a unidade automática ligada à Base.
- Mana usa o intervalo `0–100`; o especial custa `100` e só consome Mana após confirmação válida.
- A Base progride de NV1 a NV5 conforme [[Docs/Rework25D/Phase7/Phase 7B - Economia Cartas Base|Fase 7B]].
- O backend visual atual continua `PrototypePrimitive3D`; personagens e arte 3D finais pertencem a fase futura, sempre sob uma única direção artística coerente.

## Contratos aprovados para a próxima implementação

- três raridades: Comum, Incomum e Rara; custos `3 / 5 / 7`;
- pool de Guerreiros ilimitado;
- merge máximo NV4: `2 NV1 → NV2`, `2 NV2 → NV3`, `2 NV3 → NV4`;
- Guerreiro evoluído na mão preserva a dívida de implantação: custo necessário do nível menos o valor já pago;
- renda por resultado com proteção a partir da terceira derrota consecutiva; sem juros e sem cap de Gold;
- pareamento automático, scouting sempre disponível e adversário revelado somente nos 5 segundos finais;
- dano de derrota candidato `4 + diferença de sobreviventes × 3`, sem multiplicador de defensor;
- Conselhos nas rodadas 4 e 20; Fratura avisada na 10 e ativa na 11.

Detalhes: [[Docs/Rework25D/Phase7/Phase 7A - Estrutura da Partida|estrutura da partida]], [[Docs/Rework25D/Phase7/Phase 7B - Economia Cartas Base|economia/cartas/Base]], [[Docs/Rework25D/Phase7/Phase 7C - Pareamento Scouting Ghost|pareamento/scouting/Ghost]], [[Docs/Rework25D/Phase7/Phase 7D - Base Dano Ranking|dano/ranking]] e [[Docs/Rework25D/Phase7/Phase 7E - Eventos Macro|eventos macro]].

As regras antigas de Conselho `3/6/9/12`, quatro raridades, Guerreiro NV5, defensor `×1,5`, scouting restrito à Preparação e renda fixa por rodada são **legado removido do contrato atual**.
