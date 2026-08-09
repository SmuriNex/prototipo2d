# Protótipo 2D — Auto-battler horizontal

Vertical slice em Unreal Engine 5.7 inspirado na leitura estratégica de TFT e 9 Kings, com câmera horizontal e arte 2D simples. O jogador escolhe uma **Facção**, prepara um tabuleiro persistente e alterna entre defender sua arena e invadir a arena real de outro participante.

## Abrir e compilar

1. Abra `MeuProjeto/MeuProjeto.uproject` no Unreal Engine 5.7.
2. O mapa inicial é `/Game/Core/L_Board2D`.
3. Compile o Editor com:

```powershell
& 'C:\Program Files\Epic Games\UE_5.7\Engine\Build\BatchFiles\Build.bat' MeuProjetoEditor Win64 Development 'D:\NexStudio\projetos\prototipo2d\MeuProjeto\MeuProjeto.uproject' -WaitMutex -NoUBA
```

## Loop e controles

- Escolha **Terras do Faraó** ou **Era do Vapor**.
- Na Preparação, arraste Guerreiros e Campos; o limite é 4 Guerreiros e 2 Campos implantados.
- Solte cartas idênticas e de mesmo nível uma sobre a outra para fundir. Guerreiro chega ao NV5 e Campo ao NV3.
- Arraste unidades implantadas para reposicionar. Soldados da Base compartilham um slot lógico, mas lutam individualmente.
- Arraste a **Moeda de Campeão** do trilho à direita da mão sobre um Guerreiro; ele recebe +20% em ataques básicos e mantém a marca ao evoluir. Soltar fora de um alvo válido preserva a moeda.
- Clique em unidades ou Campos para inspecionar atributos finais, buffs e sinergias. `Esc` fecha o painel.
- Arraste estruturas já implantadas para reposicioná-las gratuitamente na Preparação. Magias ofensivas não são estruturas móveis.
- Clique com o botão direito numa carta da mão para descartá-la por **+0 Ouro**. Clique com o botão direito num Guerreiro ou Campo implantado para vendê-lo imediatamente durante a Preparação; o reembolso é `máximo(1, piso(custo × cópias × 50%))`.
- Clique num participante da lista para observar seu tabuleiro gratuitamente e em tempo real. A mão fica oculta e o modo é somente leitura.
- No Combate, o input estratégico é bloqueado. Ao atacar, suas tropas são espelhadas horizontalmente na arena do defensor; Base e Campos ofensores permanecem em casa.
- O Combate termina por eliminação do lado inteiro: Soldados, Guerreiros e qualquer carta de Campo viva contam. Estruturas e magias de Campo podem ser atacadas; há apenas um timeout de segurança de 60 segundos contra impasses.
- Clique em uma área vazia, na mão ou fora da entidade selecionada para fechar o painel de informações; `Esc` continua disponível.

## Facções, compras e raridades

Não há monte finito. O pool ativo escolhe primeiro **Guerreiro 78% / Campo 22%** e depois aplica raridade e `draw_weight` orientados pelos JSONs. Ao atingir dois Campos, o peso de Campo cai de forma configurável, mas nunca é bloqueado. As seis definições de Suporte estão preservadas como `FutureContent`, fora da abertura, compra e reroll.

Dados editáveis ficam em `MeuProjeto/Content/Data`. Consulte [Faccoes_Pool_Raridades.md](Docs/Faccoes_Pool_Raridades.md) e [Balanceamento_Raridades.md](Docs/Balanceamento_Raridades.md).

## Arte e apresentação

- UMG é a interface principal; `-LegacyHUD` mantém apenas o fallback procedural.
- Cenários Faraó e Vapor V4 usam formas grandes, contorno escuro, cores chapadas e quase nenhuma microtextura, alinhados aos bonecos. V2/V3 permanecem preservados.
- Guerreiros e Soldados possuem duas poses reais de Idle e duas de Walk. Cada instância usa fase própria; ao fim do Combate, unidades do jogador voltam a olhar para a direita.
- Recortes de atlas usam `Clamp`, margem de meio texel e `NoTile`. Unidades mortas escondem barras/marcas, dissipam em 0,7 s e não deixam fragmentos ou pilhas de sprites.
- Cada um dos dez Guerreiros possui perfil de ataque próprio. Ataques e oito Campos usam VFX reutilizáveis com projéteis, impactos atrasados, Tesla segmentada, morteiro em arco, ondas arredondadas, auras e feedback de status.
- Não há grade ou painéis translúcidos permanentes. A grade aparece somente ao arrastar; áreas de Campo e estados aparecem como sinais compactos.
- Os PNGs-fonte estão em `Content/Art/Board`; os assets importados equivalentes ficam no mesmo diretório.

## Testes obrigatórios

Execute `MeuProjeto.exe -game -unattended -nosound -<Teste>` na build Development. Cada teste termina com código 0 e marcador `*_SUCCESS`:

`FactionPoolTest`, `RarityBalanceTest`, `AttackFormationTest`, `AttackBoardTransitionTest`, `BoardLimitsTest`, `SellCardTest`, `ChampionTest`, `BoardScoutingTest`, `SynergyTest` e `AttackDefenseBalanceTest`.

Testes da nova camada visual/interativa: `SpriteFacingTest`, `PermanentBuffTest`, `EntityInspectionTest`, `SynergyPanelTest`, `FieldRepositionTest`, `ChampionTokenDragTest` e `MatchHudCleanupTest`.

Testes da evolução visual: `WalkAnimationTest`, `AttackVisualTest`, `FieldVfxTest`, `BaseSoldierVisualTest`, `SupportPoolRemovalTest` e `VisualStressTest`.

As regressões antigas continuam disponíveis: `DataLoadTest`, `EvolutionTest=Rules`, `CardPlayTest=Support` (compatibilidade forçada, fora do pool), `CardPlayTest=Field`, `MergeTransactionTest`, `BaseUpgradeTest`, `BaseEconomyRulesTest`, `UnitCombatTest` e `MatchLoopTest`. `BaseEconomyRulesTest` valida Base NV1–NV5, perfis de raridade, descarte da mão por 0 Ouro e fusões implantadas pagas com rollback. `BoardVisualTest -TestDeck=Pharaoh|Steam` salva `Saved/Screenshots/Board2D.png`.

## Limites atuais

- Os sete adversários são agentes locais com tabuleiros persistentes; multiplayer de rede ainda não foi implementado.
- Idle e Walk usam frames reais e possuem 24 flipbooks Paper2D persistentes, ligados por `VisualId`; Attack/Hit/Death ainda usam poses curtas apoiadas pelos VFX.
- Balanceamento é de vertical slice e deverá ser refinado com telemetria de partidas humanas.

Documentação técnica: [Sprites_Animacoes.md](Docs/Sprites_Animacoes.md), [Efeitos_Combate.md](Docs/Efeitos_Combate.md), [Remocao_Temporaria_Suportes.md](Docs/Remocao_Temporaria_Suportes.md), [Refatoracao_Gameplay.md](Docs/Refatoracao_Gameplay.md), [Buffs_Permanentes.md](Docs/Buffs_Permanentes.md) e [Preparacao_Visual_Proxima_Fase.md](Docs/Preparacao_Visual_Proxima_Fase.md).
