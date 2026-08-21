# Dimensional Collision — Inventário de Migração para o Rework 2.5D

## Estado do documento

- Fase: 0 — inventário, sem implementação.
- Base: arquitetura observada na Beta 2.
- Objetivo: registrar o destino de cada contrato antes de alterar apresentação.

## Legenda

| Decisão | Significado |
|---|---|
| PRESERVAR | manter comportamento, identidade ou contrato semântico |
| ADAPTAR | manter intenção, alterando fronteira, nome ou representação |
| SUBSTITUIR | remover o backend atual depois que o novo caminho atingir paridade |
| INVESTIGAR | decisão depende de prova, validação ou escolha ainda não fechada |

Uma linha pode ter mais de uma decisão quando o contrato contém uma parte lógica reaproveitável e uma implementação visual descartável.

## Inventário principal

| Área/elemento atual | Arquivo/classe | Decisão | Preservar | Adaptar/substituir | Risco |
|---|---|---|---|---|---|
| Fases e roster | Core/NSMatchTypes.h, ANSMatchGameState | PRESERVAR | ENSMatchPhase, jogadores, vida, deck/doutrina pública | Nenhuma mudança visual deve alterar o fluxo | Baixo |
| Ouro local | ANSBoardPlayerState | PRESERVAR | autoridade e replicação do ouro | Apenas novos consumidores de UI | Baixo |
| RNG de partida | UNSMatchRandomComponent | PRESERVAR | seed e streams determinísticos | Evitar RNG dentro do presenter | Baixo |
| Temporização | UNSMatchFlowComponent e timers do GameMode | ADAPTAR | durações e regras de fase | Unificar autoridade de timers | Médio |
| Catálogo de cartas | UNSCardCatalogSubsystem | PRESERVAR | JSON, CardId, VisualId, facção, stats e balanceamento | Não adicionar dependência de mesh à regra | Baixo |
| Instância de carta | FNSCardInstance | PRESERVAR | InstanceId, CardId, Level, buffs | Nenhuma dependência visual nova | Baixo |
| Deck do jogador | UNSDeckComponent | PRESERVAR | mão, compra, descarte, fusão, recrutamento | Expor comandos reutilizáveis por bot | Médio |
| Ações de carta | UNSCardActionComponent | ADAPTAR | validações e efeitos de gameplay | Remover spawn/VFX direto e dependência concreta do GameMode | Alto |
| Estado persistente de unidade | FNSPersistentUnitState | PRESERVAR | IDs, Row/Column, formação, nível e buffs | Acrescentar apenas referências estáveis se comprovado necessário | Baixo |
| Estado persistente do participante | FNSPersistentPlayerBoardState | PRESERVAR | facção, economia, cartas, unidades e estratégia | Manter como fonte de verdade | Baixo |
| Snapshot de combate | FNSCombatBoardSnapshot | ADAPTAR, INVESTIGAR | snapshot dos dois boards | Renomear attacker/defender se o combate permanecer neutro | Médio |
| Constantes da grade | NSBoardGrid | PRESERVAR | 5 rows, 4 colunas por lado, 8 totais | Nenhum valor físico deve substituir esses limites | Baixo |
| Ocupação | UNSBoardStateComponent | PRESERVAR, ADAPTAR | células e registro lógico | Reduzir dependência do Actor concreto | Médio |
| GridRow/GridColumn | ANSBoardUnit | PRESERVAR | posição discreta/persistente | Não derivar do transform físico | Baixo |
| VisualRow/VisualColumn | ANSBoardUnit | ADAPTAR | posição contínua usada pela simulação | Renomear para posição de board/simulação | Crítico |
| Formação interna | GetFormationOffset, ConfigureFormation | PRESERVAR | distribuição determinística dentro da célula | Converter para World por serviço único | Médio |
| Espelhamento | NSFormationTransform | PRESERVAR, ADAPTAR | fórmula 7 - Column | Renomear termos históricos de atacante | Médio |
| Unidade transitória | ANSBoardUnit | ADAPTAR | regras, stats, combate e identidade | Remover chamadas diretas a Visual | Crítico |
| Coordenador de combate | UNSCombatCoordinatorComponent | PRESERVAR, ADAPTAR | registro, targeting, sinergia e log | Trabalhar com posição de simulação explicitamente nomeada | Alto |
| Status V2 | UNSStatusEffectComponent e UNSCombatDataSubsystem | PRESERVAR, ADAPTAR | regras e dados JSON | Emitir evento neutro; não chamar VFX diretamente | Alto |
| Resumo de combate | UNSCombatSummaryComponent | PRESERVAR | métricas e snapshot final | Pode consumir um log neutro no futuro | Baixo |
| Evento de combate | FNSCombatRuntimeEvent | ADAPTAR | source, target, tempo, status e valor | Tornar consumível por apresentação/telemetria ou traduzir para evento comum | Alto |
| Evento visual | FNSVisualGameplayEvent | ADAPTAR | intenção de feedback, InstanceId e posição | Mover para contrato neutro; adicionar source/target, sequência e timing | Crítico |
| Histórico visual | UNSVisualEffectSubsystem | ADAPTAR | limite, ordenação e diagnóstico | Separar broker de evento e renderer | Alto |
| Timing de impacto | NSCombatImpactTiming | INVESTIGAR | intenção de sincronização sem leitura do renderer | Hoje não está ligado à resolução do dano | Crítico |
| VisualId e aliases | UNSVisualCatalogSubsystem | PRESERVAR | identidade lógica/canônica, alias e fallback | Trocar a implementação de asset | Baixo |
| Perfil de apresentação | FNSVisualPresentationProfile | ADAPTAR | CanonicalVisualId, IdentityMode, compartilhamento aprovado | BoardScale, pivots e crops são 2D | Alto |
| Slots de asset | FNSVisualAssetSlots | ADAPTAR | contrato de slots por identidade | Substituir Sprite/Flipbook por assets 2.5D e manter retratos quando útil | Alto |
| Regiões de atlas | FNSVisualRegion | SUBSTITUIR | Nada para o corpo 2.5D; retratos podem ser migrados separadamente | Remover dependência do board após paridade | Alto |
| Set de animação 2D | FNSUnitAnimationSet | SUBSTITUIR | Semântica Idle/Walk | Trocar arrays de UV por animações do novo backend | Alto |
| Importação PNG runtime | UNSVisualCatalogSubsystem::LoadTexture | SUBSTITUIR | Nenhum comportamento de gameplay | Usar assets preparados/cozidos pelo Unreal | Alto |
| Flipbooks Paper2D | AddFlipbookSlots, FNSVisualAssetSlots | SUBSTITUIR | Nenhum uso de produção observado no corpo atual | Remover depois de migrar testes e referências | Médio |
| Arena visual | ArenaImage e PNGs de arena | SUBSTITUIR | identidade temática da arena | Representação world-space coerente | Crítico |
| Ator/câmera da arena | ANSBoardArenaActor | ADAPTAR | ponto central de câmera e transformação | Tornar autoridade BoardPlane → World; rever plano XZ/XY | Crítico |
| BoardToWorld hardcoded | ANSBoardArenaActor::BoardToWorld | ADAPTAR, SUBSTITUIR | Ordem de columns/rows | Remover constantes isoladas em favor de configuração única | Crítico |
| Componente visual de unidade | UNSBoardUnitVisualComponent | SUBSTITUIR, ADAPTAR | lógica de facing/estado pode ser reaproveitada | Remover UWidgetComponent e TakePresentationWidget | Crítico |
| Corpo visual | UNSUnitVisualWidget.CharacterImage | SUBSTITUIR | Identidade indicada pelo VisualId | Mesh/material/animação do backend 2.5D | Crítico |
| Barras/status/floating text | UNSUnitVisualWidget | ADAPTAR | informação de combate e seleção | Overlay projetado ou widget world-space separado do corpo | Alto |
| Tint de inimigo | UNSUnitVisualWidget | INVESTIGAR, SUBSTITUIR | leitura clara de time | Não recolorir indiscriminadamente a arte da facção | Alto |
| VFX UMG | RefreshVisualEffects e pool de Borders/TextBlocks | SUBSTITUIR | orçamento e pooling como conceito | Renderer world-space | Crítico |
| Perfis de ataque | FNSAttackVisualDefinition | ADAPTAR | VfxId, tipo, velocidade, arco e impacto | Corrigir contrato de projectile/timing e ligar ao novo renderer | Alto |
| Áudio procedural | UNSPrototypeAudioSubsystem | ADAPTAR | perfis e rate limiting | Consumir evento neutro, não enum de Visual | Médio |
| Layout de HUD | FNSBoardScreenLayout | PRESERVAR | mão, top bar, standings, base, inspeção | Deixar de posicionar corpos/VFX world-space | Alto |
| HUD raiz | ANSBoardHUD | ADAPTAR | ponte com viewport e hit boxes durante transição | Retirar renderer Canvas após paridade | Alto |
| HUD UMG | UNSBoardHUDWidget | ADAPTAR | composição dos painéis | Remover ownership de unidade e VFX do mundo | Crítico |
| Top bar | UNSMatchTopBarWidget | PRESERVAR | snapshot e feedback de fase/vida/ouro | Ajustar somente estilo/layout | Baixo |
| Standings | UNSStandingsWidget | PRESERVAR | estado público e scouting | Ajustar input para uma rota única | Médio |
| Base info | UNSBaseInfoWidget | PRESERVAR | snapshot read-only e intenção de upgrade | Reancorar se a base virar entidade world-space | Médio |
| Inspeção | UNSEntityInspectionPanel | PRESERVAR, ADAPTAR | informações detalhadas e read-only | Receber entidade por InstanceId/selection service | Médio |
| Cartas | UNSCardWidget, UNSDeckOptionWidget | PRESERVAR, ADAPTAR | conteúdo, raridade, custo, retrato e identidade | Atualizar retrato sem acoplar ao corpo 3D | Médio |
| Sinergia | UNSSynergyPanelWidget | PRESERVAR | leitura do coordenador | Preferir snapshot/evento em vez de acesso amplo | Baixo |
| Doutrina | UNSDoctrineRouletteWidget e choice cards | PRESERVAR | snapshot + intent validada | Somente estilo/layout | Baixo |
| Conselho | UNSWarCouncilWidget e reward cards | PRESERVAR | estado público + OptionIndex validado | Somente estilo/layout | Baixo |
| Resultado | UNSCombatResultWidget | PRESERVAR | snapshot read-only | Somente estilo/layout | Baixo |
| DeckSelectionLayer | UNSBoardHUDWidget | PRESERVAR, ADAPTAR | opções data-driven | Unificar input Slate ou hit-test service | Médio |
| Modal estratégico legado | UNSBoardHUDWidget | SUBSTITUIR | Nenhum após confirmar widgets extraídos | Remover fallback para evitar duas rotas | Médio |
| HUD Canvas legado | ANSBoardHUD com LegacyHUD | SUBSTITUIR | Apenas fallback temporário | Retirar depois de validação visual/funcional | Alto |
| Input principal | ANSBoardPlayerController | ADAPTAR | ordem de comandos e proteção de modais | Extrair debug/testes; seleção world-space por entidade | Crítico |
| Seleção | UNSBoardInteractionComponent | ADAPTAR | InstanceId e estado selecionado | Não procurar corpo móvel apenas por GridRow/GridColumn | Crítico |
| Scouting | ANSBoardGameMode::Enter/ExitBoardScouting | PRESERVAR, ADAPTAR | snapshots e read-only | Presenter deve trocar boards sem assumir tema local | Alto |
| Tema apresentado | PresentedFaction versus ResolveTheme | INVESTIGAR | identidade correta do board observado | Eliminar resolução ambígua por deck local | Alto |
| Decisão de bot | UNSBotStrategyDirector | PRESERVAR | heurísticas e intenção | Não executar regra dentro do director | Baixo |
| Estado do bot | FNSBotBoardState | PRESERVAR, ADAPTAR | economia, cartas, RNG e formação | Aproximar de um modelo compartilhado de participante | Alto |
| Rotinas TryBot* | ANSBoardGameMode | SUBSTITUIR | Nenhuma regra duplicada | Executar intenções pelos mesmos comandos do jogador | Crítico |
| Teste de paridade bot | RunBotParityRulesTest | PRESERVAR | invariantes econômicos e de formação | Manter como defesa adicional | Baixo |
| GameMode monolítico | ANSBoardGameMode | ADAPTAR | autoridade e composição | Separar loop, persistência, bots, estratégia e apresentação | Crítico |
| Controller com testes/debug | ANSBoardPlayerController | ADAPTAR | comandos necessários | Mover fixtures e debug para ferramentas específicas | Alto |
| Telemetria local | UNSLocalTelemetrySubsystem | PRESERVAR | JSON local, opt-out e resumo | Consumir eventos neutros quando disponível | Baixo |
| Runner de testes | UNSPrototypeTestRunner | ADAPTAR | cenários, aliases de command line e marcadores | Separar testes lógicos, visuais e E2E | Alto |
| Validação de identidade | FNSVisualValidation | ADAPTAR | identidade canônica, aliases e revisão humana | Validar assets 2.5D | Alto |
| Integridade anatômica/equipamento | FNSSpriteSemanticIntegrity e JSONs de Validation | PRESERVAR, ADAPTAR | coerência artística e lógica de equipamento | Substituir análise de pixel por validação adequada ao novo asset | Alto |

## Contratos que não devem mudar por consequência visual

### Gameplay

- regras de ouro, compra, venda e fusão;
- limite de mão;
- limite de guerreiros;
- stats e ações V1/V2 congeladas;
- targeting;
- sinergias;
- status;
- dano, cura, crítico, lifesteal e deslocamento;
- vida de jogadores e resolução de rodada;
- scouting read-only;
- Doutrina e Conselho;
- determinismo do RNG.

### Identidade

- CardId;
- VisualId lógico;
- CanonicalVisualId;
- InstanceId;
- facção de cada carta/unidade;
- distinção entre identidades canônicas, compartilhamento aprovado e fallback;
- requisito de coerência de anatomia, arma e equipamento;
- uma mesma identidade deve permanecer reconhecível em carta, inspeção e campo.

### Espaço lógico

- Rows = 5;
- PlayerColumns = 4;
- TotalColumns = 8;
- Row e Column persistentes;
- posição contínua usada pelo combate;
- mirror 7 - Column;
- formação interna determinística.

## APIs/conceitos a preservar

| Contrato | Motivo |
|---|---|
| UNSCardCatalogSubsystem::FindCard/FindDeck/GetBalance | fonte data-driven das regras |
| FNSPersistentPlayerBoardState | snapshot independente da representação |
| UNSBoardStateComponent | autoridade de ocupação lógica |
| UNSCombatCoordinatorComponent | coordenação e targeting compartilhados |
| UNSMatchRandomComponent | determinismo |
| VisualId e resolução canônica | ponte estável entre lógica e arte |
| snapshots dos widgets extraídos | boa separação entre estado e apresentação |
| intents de Doutrina/Conselho | UI não altera autoridade |
| telemetria local | independente do renderer |
| contratos de validação artística | evitam identidades/anatomias incoerentes |

## APIs que não devem permanecer como fronteira final

| API atual | Motivo |
|---|---|
| UNSVisualCatalogSubsystem::GetUnitVisual retornando FNSVisualRegion | expõe atlas/UTexture2D |
| GetUnitAnimation retornando FNSUnitAnimationSet 2D | expõe frames UV Idle/Walk |
| UNSBoardUnitVisualComponent::TakePresentationWidget | transfere o corpo da unidade ao HUD |
| ANSBoardUnit chamando NotifyDamage/Heal/Attack/Death | gameplay conhece presenter |
| ANSBoardUnit chamando EmitNamed/EmitUnitAttack | gameplay escolhe renderer diretamente |
| UNSBoardHUDWidget::RefreshWorldPresentations | HUD posiciona corpos do mundo |
| UNSBoardHUDWidget::RefreshVisualEffects | HUD renderiza efeitos do mundo |
| ANSBoardHUD::HitTestBoardCell como seleção de unidade móvel | usa célula persistente, não entidade mostrada |
| ResolveTheme baseado apenas no deck local | não representa scouting/oponente com segurança |
| Audio incluindo tipos de Visual | evento comum está no módulo errado |

## Lacunas do evento de apresentação

FNSVisualGameplayEvent atual não informa de forma estruturada:

- source e target simultaneamente;
- ActionId;
- timestamp/impact time;
- sequência determinística;
- fase;
- direção;
- posição inicial e final;
- política de atraso;
- resultado crítico como campo próprio;
- estado anterior e posterior.

Context é FString livre e não deve ser a única forma de transportar informação necessária ao renderer.

FNSCombatRuntimeEvent já possui source, target e CombatTime, mas não carrega todos os dados espaciais/visuais. A Fase 1 deve decidir entre:

1. estender o evento de combate e traduzi-lo para presentation cues;
2. criar um evento neutro comum;
3. manter dois níveis, com tradução explícita e testável.

Não deve haver dois broadcasts sem consumidores e um terceiro caminho direto.

## Inventário de ZOrder e destino

| Faixa atual | Conteúdo | Destino |
|---|---|---|
| -20 a 1 | background e arena UImage | arena SUBSTITUIR; background de tela pode permanecer |
| 12 | corpo UMG das unidades | SUBSTITUIR por world-space |
| 13 a 18 | mão, sinergia, top bar e standings | PRESERVAR/ADAPTAR |
| 20 a 22 | célula/área/placement | ADAPTAR para projeção ou decal world-space |
| 23 a 25 | VFX UMG | SUBSTITUIR |
| 25 a 41 | banners, mensagem, inspeção, base e drag | PRESERVAR/ADAPTAR |
| 90 | debug de sprite | SUBSTITUIR por debug do novo presenter |
| 100 a 103 | estratégia legada | SUBSTITUIR |
| 115 a 121 | resultado, doutrina e conselho | PRESERVAR |
| raiz 50 | escolha de facção | PRESERVAR/ADAPTAR |

## Inventário de input

| Interação | Rota atual | Decisão |
|---|---|---|
| seleção de facção | hit boxes no ANSBoardHUD; layer visual HitTestInvisible | ADAPTAR para uma única rota |
| seleção de unidade | screen position → célula → FindUnitAt | SUBSTITUIR para hit por entidade/InstanceId |
| drag de carta | hit box da mão → célula lógica | PRESERVAR regra; ADAPTAR preview/projeção |
| drag de unidade | célula de origem/destino em Preparation | PRESERVAR regra; ADAPTAR seleção do corpo |
| venda | RMB + hit boxes/célula | PRESERVAR validação; ADAPTAR seleção |
| base | BaseBox manual | ADAPTAR conforme representação da base |
| standings/scouting | StandingHitBoxes | PRESERVAR; unificar roteamento |
| inspeção | InspectionBox manual | PRESERVAR painel; unificar input |
| Doutrina/Conselho | UButton + bloqueio no controller | PRESERVAR |
| debug | funções e timers no controller | ADAPTAR para ferramenta separada |

## Riscos por prioridade

### Críticos

| Risco | Evidência atual | Controle necessário antes da substituição |
|---|---|---|
| mudança acidental de regra espacial | VisualRow/Column participa de combate | testes determinísticos antes/depois |
| corpo novo não segue posição lógica | hoje HUD usa fórmula própria | uma única BoardPlane → World |
| feedback diverge do dano | dano ocorre antes do VFX e timing está inativo | contrato explícito de impacto |
| presenter não recebe eventos suficientes | broadcasts sem subscribers | evento/adapter testado |
| bots deixam de seguir mesmas regras | rotinas TryBot* duplicadas | comandos compartilhados + teste de paridade |
| seleção aponta entidade errada | hit test usa Grid enquanto corpo usa Visual | hit proxy/InstanceId |
| regressão em scouting | destrói/reinstancia board e troca PresentedFaction | testes local/oponente/retorno |

### Altos

| Risco | Evidência atual | Controle |
|---|---|---|
| identidade artística muda por tecnologia | atlas/tint/fallback estão no catálogo | catálogo canônico e gates de arte |
| fallback esconde asset ausente | fallback global é permissivo | telemetria/gate por ambiente |
| duas UIs divergem | UMG ativo + Canvas legado | retirar legado depois da paridade |
| DPI/input desalinhado | layout lógico e físico calculados em lugares distintos | matriz de resolução/DPI |
| tema errado em scouting | ResolveTheme usa deck local | fonte explícita de tema por entidade/board |
| acoplamento de servidor | UI usa AuthGameMode | snapshots/serviço de apresentação |
| VFX sobrecarrega/reutiliza slot | pool fixo de 64 | orçamento e teste de stress |
| validação visual antiga perde cobertura | testes olham atlas/pixels | gates equivalentes para 2.5D |

### Médios

| Risco | Evidência atual | Controle |
|---|---|---|
| nomes históricos induzem erro | Attacker/Defender e VisualPosition | renomear após freeze e com testes |
| Paper2D fica como dependência morta | slots existem, runtime não usa | remover somente após auditoria de referências |
| áudio quebra ao separar Visual | inclui enums visuais | mover para evento neutro |
| perfis de ataque mantêm timing incorreto | apenas Arrow/FireArrow são projectile | revisar por VfxId/action |
| excesso de hooks de teste em produção | GameMode/controller contêm fixtures | extrair gradualmente |

## Gates para considerar um item migrado

Um elemento só pode sair do caminho antigo quando:

1. a regra lógica produz o mesmo resultado;
2. a posição discreta e contínua permanecem determinísticas;
3. scouting entra e retorna sem duplicação/perda;
4. bot e jogador continuam sob as mesmas restrições;
5. carta, inspeção e corpo resolvem a mesma identidade;
6. eventos de dano, cura, status, ataque e morte aparecem uma vez;
7. seleção resolve o InstanceId correto;
8. HUD e modais continuam legíveis nas resoluções suportadas;
9. os testes equivalentes passam;
10. o fallback antigo pode ser removido sem alterar gameplay.

## Itens a investigar antes da Fase 1

- qual convenção física usar para o board: plano XZ atual ou XY/Z-up;
- escala lógica por Unreal Unit;
- como representar rows em profundidade e oclusão;
- política de câmera: ortográfica, perspectiva leve ou alternável;
- forma de seleção de unidades agrupadas;
- overlays de vida/status em viewport ou world-space;
- identificação de time sem tint destrutivo;
- momento lógico de impacto para ataques instantâneos e projéteis;
- comportamento específico de Mortar e RailBeam;
- replicação/ordenação de eventos;
- destino dos campos legados de estratégia;
- momento seguro para remover LegacyHUD e Paper2D;
- ferramenta que substituirá SpriteArtifactDebug e a galeria de sprites.

## Ordem arquitetural recomendada

Esta ordem é um inventário de dependências, não uma implementação já iniciada:

1. congelar invariantes lógicos e testes;
2. nomear/encapsular o plano contínuo de simulação;
3. definir evento neutro e adapter de apresentação;
4. definir catálogo de apresentação independente de FNSVisualRegion;
5. centralizar BoardPlane → World;
6. criar presenter sem remover o caminho antigo;
7. migrar unidade, VFX e seleção;
8. validar scouting, bots, HUD e todas as facções;
9. retirar TakePresentationWidget, VFX UMG, arena UImage e Canvas legado;
10. remover dependências Paper2D que ficarem sem uso.

## Critério de preservação artística

Toda representação migrada deve manter uma única linguagem visual:

- anatomia e equipamento logicamente possíveis;
- silhouette reconhecível;
- materiais, proporções e acabamento coerentes entre facções;
- nenhuma arma ou membro duplicado sem justificativa;
- carta, inspeção e unidade de campo identificam o mesmo personagem;
- equipe não é indicada destruindo a paleta original;
- aliases e shared appearances somente quando explicitamente aprovados;
- RuntimeFallback nunca conta como identidade final aprovada.
