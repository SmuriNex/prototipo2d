# Dimensional Collision — Arquitetura antes do Rework 2.5D

## Estado do documento

- Fase: 0 — auditoria e freeze da Beta 2.
- Escopo: arquitetura existente antes de qualquer implementação 2.5D.
- Método: inspeção estática e somente leitura do código e dos dados atuais.
- Este documento não autoriza nem descreve alterações já implementadas.

## Resumo executivo

A lógica da partida possui bases reaproveitáveis: IDs estáveis, catálogos de dados, estado persistente do tabuleiro, RNG determinístico, regras de cartas, combate, estratégia e telemetria. A representação visual, porém, ainda está fortemente ligada a UMG, Paper2D, atlas PNG e coordenadas de tela.

O desacoplamento Gameplay → evento → apresentação existe apenas parcialmente:

1. ANSBoardUnit e outros componentes emitem FNSVisualGameplayEvent e FNSCombatRuntimeEvent.
2. UNSVisualEffectSubsystem guarda histórico e faz broadcast.
3. Não existe assinante de produção para OnGameplayVisualEvent ou OnCombatEvent.
4. O feedback que aparece no jogo nasce principalmente de chamadas diretas a NotifyDamage, NotifyHeal, NotifyAttack, NotifyDeath, EmitNamed e EmitUnitAttack.
5. UNSBoardHUDWidget consulta o estado e os efeitos por polling.

A unidade vista pelo jogador também não é atualmente uma entidade visual do mundo. UNSBoardUnitVisualComponent cria um UNSUnitVisualWidget, mas TakePresentationWidget o retira do UWidgetComponent. O HUD então adiciona esse widget ao GameLayer e o posiciona diretamente em screen space.

Consequências para o rework:

- preservar a simulação e o estado persistente;
- preservar VisualId, CardId e InstanceId como identidades;
- tratar VisualRow e VisualColumn como coordenadas de simulação, apesar do nome;
- substituir o corpo UMG/Paper2D da unidade;
- separar eventos neutros de gameplay dos renderizadores visual e sonoro;
- estabelecer uma única conversão entre o plano lógico do tabuleiro e o mundo;
- manter o HUD informativo em screen space, sem fazê-lo carregar os corpos das unidades.

## Fluxo de runtime atual

    JSONs de cartas, decks, balanceamento, combate e estratégia
        → GameInstanceSubsystems de catálogo
        → ANSBoardGameMode
            → jogador: UNSDeckComponent e UNSCardActionComponent
            → bots: estado e rotinas DrawBot*/TryBot* dentro do GameMode
            → FNSPersistentPlayerBoardState
            → ANSBoardUnit transitório
                → simulação de combate
                → chamadas diretas ao widget e ao VFX
                → FNSCombatRuntimeEvent
                → FNSVisualGameplayEvent
        → ANSBoardHUD
            → UNSBoardHUDWidget
                → polling de estado
                → unidades UMG reparentadas
                → VFX desenhado com primitivas UMG

## Inventário por módulo

| Módulo | Arquivos e classes centrais | Responsabilidade atual | Dependências relevantes | Situação para a migração |
|---|---|---|---|---|
| Core | NSMatchTypes, ANSMatchGameState, ANSBoardPlayerState, ANSMainMenuGameMode | Fases, roster público, vida, oponente, deck escolhido, doutrina pública e ouro | Tipos de Cards e Strategy; menu conhece UI | Base lógica estável; apresentação de menu é separável |
| Match | UNSMatchFlowComponent, UNSMatchRandomComponent | Durações, transições temporizadas e RNG determinístico | Core, Cards e Strategy | Reaproveitável; hoje GameMode também agenda timers diretamente |
| Board | ANSBoardGameMode, UNSBoardStateComponent, ANSBoardHUD, ANSBoardPlayerController, NSPersistentBoardState, NSBoardGrid | Orquestra partida, board, persistência, spawn, scouting, bots, input e HUD | Quase todos os módulos | Principal concentração de responsabilidade e risco |
| Units | ANSBoardUnit | Entidade transitória, stats, habilidades, movimento, dano, status e contadores | Cards, Combat, Board e Visual | Lógica reaproveitável, mas ligada diretamente à apresentação |
| Cards | UNSCardCatalogSubsystem, UNSDeckComponent, UNSCardActionComponent, NSCardTypes | Catálogo JSON, compra, mão, deploy, fusão, venda, suporte e economia de carta | Board, Units, Base e Visual | Dados/regras estáveis; execução conhece GameMode e VFX |
| Combat | UNSCombatCoordinatorComponent, UNSStatusEffectComponent, UNSCombatDataSubsystem, UNSCombatSummaryComponent | Registro de unidades, targeting, sinergias, status V2, eventos e resumo | Units, Cards, Strategy e Visual | Simulação reaproveitável; posição e feedback precisam de fronteira neutra |
| Strategy | UNSDoctrineComponent, UNSWarCouncilV2Component, UNSWarCouncilComponent, catálogos, UNSBotStrategyDirector | Doutrinas, Conselho, efeitos estratégicos e decisão dos bots | Cards, Core, Match, Board e Units | V2 é majoritariamente data-driven; há estruturas legadas |
| Bots | FNSBotBoardState e rotinas em ANSBoardGameMode; UNSBotStrategyDirector | Estado econômico, cartas, formação e escolha de ações de IA | Board, Cards, Strategy e Match | Combate compartilhado; preparação/economia duplicadas |
| Interaction | UNSBoardInteractionComponent | Seleção e venda contextual | Board, Units, Cards e Visual | Hit test depende da grade de tela e da célula discreta |
| UI | UNSBoardHUDWidget e widgets de Match, Strategy, Combat, cartas, inspeção e sinergia | Composição visual, painéis, overlays, mão e modais | Board, Core, Cards, Combat, Strategy, Units e Visual | Painéis informativos reaproveitáveis; corpo de unidade/VFX não |
| Visual | UNSVisualCatalogSubsystem, UNSBoardUnitVisualComponent, UNSUnitVisualWidget, UNSVisualEffectSubsystem, ANSBoardArenaActor | Catálogo de atlas, sprites, animação UMG, câmera e VFX | UMG, Paper2D, Audio, Board, Cards, Core, UI e Units | Backend a substituir, preservando IDs e contratos semânticos |
| Telemetry | UNSLocalTelemetrySubsystem | Sessão e eventos locais em JSON | Strategy | Independente da apresentação e reaproveitável |
| Tests | UNSPrototypeTestRunner, FNSVisualValidation, FNSSpriteSemanticIntegrity | Testes por command line, E2E, dados, gameplay, screenshots e integridade visual | Quase todos os módulos | Cobertura a preservar; harness e asserts visuais precisam adaptação |

## Concentração de responsabilidades

Métricas observadas no código atual:

| Arquivo | Tamanho aproximado | Responsabilidades misturadas |
|---|---:|---|
| Board/NSBoardGameMode.cpp | 4.234 linhas | fluxo, spawn, persistência, scouting, bots, estratégia, telemetria e fixtures |
| Board/NSBoardPlayerController.cpp | 3.386 linhas | input, drag, seleção, debug visual e vários testes |
| Board/NSBoardHUD.cpp | 1.187 linhas | hit test, layout e renderer Canvas legado |
| UI/NSBoardHUDWidget.cpp | 2.479 linhas | composição de HUD, unidade, VFX, modais e polling |
| Units/NSBoardUnit.cpp | 1.943 linhas | combate V1/V2, habilidades, movimento, estado e apresentação direta |
| Visual/NSVisualCatalogSubsystem.cpp | 1.091 linhas | carga de arquivos, catálogo, aliases, atlas e calibração |
| Tests/NSPrototypeTestRunner.cpp | 3.069 linhas | dados, lógica, integração, visual, screenshots e encerramento do processo |

O maior risco arquitetural não está nas regras isoladas, mas na quantidade de pontos em que Board, Units, UI e Visual conhecem uns aos outros.

## Fonte de verdade do tabuleiro

### Estado persistente

Board/NSPersistentBoardState.h declara que os Actors de combate são representações transitórias.

FNSPersistentUnitState guarda:

- InstanceId;
- CardId e VisualId;
- Kind, Ability e CombatDesignVersion;
- Row e Column;
- Variant e Level;
- FormationIndex e FormationCount;
- multiplicadores, shield e buffs;
- efeito pendente para o próximo combate;
- buffs permanentes.

FNSPersistentPlayerBoardState guarda:

- PlayerIndex e Faction;
- Gold e BaseLevel;
- Hand, DiscardPile e DeployedCards;
- DiscoveredWarriors;
- Warriors e BaseSoldiers;
- StrategicState.

Esse estado é a melhor fronteira atual entre regras persistentes e representações transitórias.

### Instanciação

ANSBoardGameMode::InstantiateBoard:

1. lê FNSPersistentUnitState;
2. aplica espelhamento opcional;
3. cria ANSBoardUnit;
4. restaura seed, formação, stats e buffs;
5. registra no UNSBoardStateComponent;
6. registra no UNSCombatCoordinatorComponent.

Uma representação 2.5D deve ser criada a partir desse mesmo ciclo, sem transformar mesh, animação ou transform físico em fonte de verdade.

## Coordenadas do tabuleiro

### Grade discreta

Board/NSBoardGrid.h define:

| Constante | Valor | Significado |
|---|---:|---|
| Rows | 5 | linhas da arena |
| PlayerColumns | 4 | profundidade de cada lado |
| TotalColumns | 8 | colunas totais |
| CenterRow | 2 | linha central |
| PlayerBackColumn | 0 | retaguarda local |
| PlayerFrontColumn | 3 | frente local |
| EnemyFrontColumn | 4 | frente oposta |
| EnemyEntryColumn | 7 | fundo/entrada oposta |

GridRow e GridColumn em ANSBoardUnit são inteiros replicados. São usados por:

- ocupação;
- deploy;
- reposicionamento;
- captura persistente;
- hit test;
- scouting;
- restauração de formação.

UNSBoardStateComponent trabalha nesse espaço.

### Posição contínua de simulação

VisualRow e VisualColumn são floats replicados. Apesar do nome, eles afetam diretamente:

- distância e alcance;
- movimento e recuo;
- targeting;
- preferência de backline;
- isolamento;
- sinergia por proximidade;
- dano/cura em área;
- push e pull;
- habilidades condicionadas por coluna.

Logo, eles não são apenas apresentação e não podem ser descartados durante o rework. O nome deve ser tratado como dívida técnica.

### Formação dentro de uma célula

Ao definir uma célula:

    VisualColumn = GridColumn + FormationOffset.X
    VisualRow = GridRow + FormationOffset.Y

Para FormationCount maior que um:

    Angle = -PI/2 + 2*PI*FormationIndex/FormationCount
    HorizontalRadius = 0,22 ou 0,25
    VerticalRadius = 0,23 ou 0,28
    Offset = cos/sin do ângulo multiplicado pelos raios

ResetForPreparation restaura a posição contínua para Grid + FormationOffset.

### Espelhamento

NSFormationTransform::ToAttackerColumn usa:

    MirroredColumn = 7 - clamp(HomeColumn, 0, 3)

A linha permanece igual.

No combate normal:

- a formação local permanece nas colunas 0 a 3;
- o oponente é instanciado nas colunas 7 a 4;
- o espelhamento não concede bônus de atacante ou defensor.

Os nomes ToAttackerColumn, Attacker, Defender e bLocalPlayerAttacking são históricos e não descrevem integralmente o comportamento neutro atual.

## Board → mundo

Visual/NSBoardArenaActor.cpp usa uma câmera ortográfica:

- OrthoWidth: 1600;
- posição relativa: 0, -1000, 0;
- rotação: 0, 90, 0;
- plano atual: XZ, com Y usado como Depth.

BoardToWorld:

    World.X = -535 + Column * 152,8
    World.Y = Depth
    World.Z = 198 - Row * 95

UNSBoardUnitVisualComponent::UpdateWorldAnchor aplica esse resultado ao Actor.

Entretanto, após TakePresentationWidget, o corpo visível já não está no UWidgetComponent. Assim, o transform do Actor e a posição visual observada pelo jogador percorrem caminhos diferentes.

## Board → tela

FNSBoardScreenLayout calcula o layout responsivo da viewport:

- ArenaBox;
- StatusBox;
- StandingsBox;
- HandBox;
- BaseBox;
- InfoRailBox;
- GridOrigin;
- CellSize;
- hit boxes da mão e demais painéis.

UNSBoardHUDWidget::RefreshWorldPresentations converte a posição contínua em tela:

    ScreenCenter.X = GridOrigin.X + (VisualColumn + 0,5) * CellSize.X
    ScreenCenter.Y = GridOrigin.Y + (VisualRow + 0,5) * CellSize.Y

Dimensões atuais:

| Tipo | Largura | Altura |
|---|---:|---:|
| Warrior | CellSize.X × 1,02 | CellSize.Y × 1,42 |
| Soldier | CellSize.X × 0,64 | CellSize.Y × 1,02 |

O widget é colocado com uma âncora aproximada de 0,5 na horizontal e 0,72 na vertical.

RefreshVisualEffects repete a conversão Board → tela para os VFX.

Há, portanto, duas projeções independentes:

1. ANSBoardArenaActor::BoardToWorld;
2. FNSBoardScreenLayout + fórmulas UMG.

Uma migração segura precisa de uma única autoridade para BoardPlane → World. FNSBoardScreenLayout deve continuar responsável somente por HUD.

## Scouting

ANSBoardGameMode permite scouting apenas em Preparation.

Entrada:

1. captura o board local se necessário;
2. destrói atores vivos do board;
3. limpa efeitos visuais;
4. instancia o board observado como Team Player e sem mirror;
5. altera PresentedFaction;
6. marca o modo como somente leitura.

Saída:

1. destrói o board observado;
2. reinstancia o snapshot local sem mirror;
3. restaura PresentedFaction;
4. limpa o estado de scouting.

Risco identificado: UNSBoardUnitVisualComponent::ResolveTheme consulta o deck local selecionado no MatchGameState, e não PresentedFaction. VisualIds canônicos reduzem o problema, mas aliases genéricos podem resolver contra a facção errada durante scouting ou apresentação de oponentes.

## Combate e bots

### Paridade em combate

Depois que o exército do bot é instanciado, ambos os lados usam:

- ANSBoardUnit;
- UNSCombatCoordinatorComponent;
- UNSStatusEffectComponent;
- as mesmas regras de stats, targeting e habilidades.

Essa parte possui paridade estrutural.

### Paridade na preparação

FNSBotBoardState mantém mão, descarte, ouro, base, RNG e formação. Contudo, bots não executam a preparação pelo mesmo UNSDeckComponent, UNSCardActionComponent e UNSBaseProgressionComponent usados pelo jogador.

ANSBoardGameMode contém versões paralelas:

- DrawBotToHand;
- ChooseBotDrawDefinition;
- TryBotDeployCard;
- TryBotMergeHand;
- TryBotMergeIntoDeployed;
- TryBotDiscardHandCard;
- TryBotSellDeployedCard;
- TryBotUpgradeBase;
- ExecuteBotPreparation.

RunBotParityRulesTest valida invariantes, mas não impede divergência futura entre as duas implementações.

UNSBotStrategyDirector deve continuar responsável por decisões. A execução dessas decisões precisa, no futuro, passar pelas mesmas regras/comandos do jogador.

## Arquitetura visual atual

### FNSVisualPresentationProfile

Visual/NSVisualTypes.h define:

- VisualId lógico;
- CanonicalVisualId;
- IdentityMode;
- permissão de aparência compartilhada;
- escala e pivot do board;
- crop, escala e pivot de retrato.

A governança de identidade canônica, alias, compartilhamento aprovado e fallback deve sobreviver. Escalas, pivôs e crops atuais são específicos do renderer 2D.

### FNSVisualAssetSlots

Campos:

- Sprite;
- Idle, Walk, Attack, Hit e Death como UPaperFlipbook;
- BuffIcon e SynergyIcon;
- AttackEffect, ImpactEffect e Aura como materiais.

Situação observada:

- AddFlipbookSlots preenche principalmente Idle e Walk;
- Attack, Hit, Death e vários slots de efeito não formam o runtime atual;
- código de produção do tabuleiro não usa esses flipbooks para renderizar unidades;
- GetAssetSlots é consumido principalmente por testes no controller;
- a apresentação real usa FNSVisualRegion e FNSUnitAnimationSet.

A estrutura representa uma intenção de contrato, não o backend efetivo.

### UNSVisualCatalogSubsystem

O catálogo:

- é um UGameInstanceSubsystem;
- registra arenas e unidades manualmente em Initialize;
- importa PNG com FImageUtils::ImportFileAsTexture2D;
- tenta assets UTexture importados e usa PNG de origem como fallback;
- trabalha com atlas de quatro colunas;
- monta duas poses Idle e duas Walk;
- mantém aliases e perfis;
- deriva retratos de IdleFrames[0];
- mantém fallback global;
- depende de ENSDeckTheme.

O conceito VisualId → identidade canônica → apresentação deve permanecer. O carregamento de PNG, o layout de atlas e FNSVisualRegion são específicos da implementação atual.

### UNSBoardUnitVisualComponent

É um UWidgetComponent configurado como:

- Screen space;
- shared layer BoardUnits;
- Z inicial 20;
- draw size 160 × 190;
- pivot 0,5 × 0,78;
- sem colisão.

Responsabilidades atuais:

- criar UNSUnitVisualWidget;
- consultar catálogo e tema;
- fazer polling de vida, shield e status;
- calcular facing;
- detectar movimento;
- escolher Idle, Walk, Attack, Hit e Death;
- emitir eventos de facing/walk;
- atualizar o transform do Actor;
- entregar o widget ao HUD.

TakePresentationWidget chama SetWidget(nullptr). Depois disso, o HUD é o verdadeiro proprietário visual do corpo.

### UNSUnitVisualWidget

O corpo é uma UImage. A animação:

- troca regiões de atlas para Idle/Walk;
- simula Attack com translação/scale;
- simula Hit com shake/tint;
- simula Death com deslocamento/fade;
- espelha apenas CharacterImage com escala X negativa.

O mesmo widget contém:

- barras de vida e shield;
- status;
- nível/evolução;
- seleção;
- floating text.

O corpo UMG é substituível. Os overlays informativos são conceitos adaptáveis.

### Tint de inimigo

UNSUnitVisualWidget aplica tint vermelho global às unidades inimigas. Isso altera as cores autorais. A identificação de equipe precisa ser separada da identidade artística, especialmente no rework em que todas as facções devem manter uma linguagem visual coerente.

## Eventos de gameplay e apresentação

### FNSVisualGameplayEvent

Payload atual:

| Campo | Conteúdo |
|---|---|
| Type | tipo de feedback |
| EntityInstanceId | uma entidade |
| VisualId | identidade/efeito |
| BoardPosition | uma posição no board |
| Value | magnitude |
| Context | texto livre |

Tipos declarados:

- FacingChanged;
- WalkStarted;
- AttackStarted;
- DamageReceived;
- Healed;
- Died;
- Evolved;
- PermanentBuffApplied;
- TemporaryBuffApplied;
- BuffRemoved;
- SynergyActivated;
- SynergyLevelUp;
- SynergyDeactivated;
- AreaUpdated;
- EntitySelected;
- StatusApplied;
- StatusRemoved;
- StatusStackChanged;
- DisplacementPush;
- DisplacementPull;
- ActionMissed.

Produtores localizados:

- ANSBoardUnit;
- UNSStatusEffectComponent;
- UNSBoardInteractionComponent;
- UNSBoardUnitVisualComponent.

UNSVisualEffectSubsystem::EmitGameplayEvent:

1. guarda até 128 eventos;
2. encaminha o evento ao áudio;
3. faz broadcast.

Não existe assinante de produção de OnGameplayVisualEvent.

### FNSCombatRuntimeEvent

O evento de combate contém:

- source e target;
- SourceCardId;
- StatusId;
- CombatTime;
- Value;
- Context.

UNSCombatCoordinatorComponent guarda até 512 eventos e faz broadcast. Não existe assinante de produção de OnCombatEvent. UNSCombatSummaryComponent consulta contadores diretamente nas unidades.

### Caminho realmente visível

ANSBoardUnit chama diretamente:

- VisualComponent.NotifyAttack;
- VisualComponent.NotifyDamage;
- VisualComponent.NotifyHeal;
- VisualComponent.NotifyDeath;
- VisualEffectSubsystem.EmitNamed;
- VisualEffectSubsystem.EmitUnitAttack.

UNSStatusEffectComponent, UNSCardActionComponent e ANSBoardGameMode também acessam apresentação diretamente.

O estado atual é:

    Gameplay → widget/VFX direto
    Gameplay → evento visual → histórico, áudio e broadcast sem renderer
    Gameplay → evento de combate → histórico e broadcast sem renderer
    HUD → polling de unidades e efeitos

### Timing entre dano e efeito

Combat/NSCombatImpactTiming.h define ImpactFeedbackSeconds = 0,36, mas esse valor não é usado pela resolução de gameplay.

Nos caminhos V1 e V2:

- o dano é aplicado;
- somente depois o efeito é emitido.

Também há um comentário no renderer de RailBeam que cita NSCombatImpactTiming, embora o contrato não seja consultado. O momento lógico do impacto e o momento de feedback precisam ser definidos explicitamente antes da troca do renderer.

## VFX atual

UNSVisualEffectSubsystem é um UWorldSubsystem com:

- pool fixo de 64 FNSVisualEffectEvent;
- definições e mapeamentos de ataque registrados em código;
- deduplicação de efeitos contínuos próximos;
- contadores de emissão, reciclagem e pico;
- Start/End em coordenadas do board;
- StartTime, Duration, ArcHeight, Intensity, Tint e LineWidth.

O HUD chama GetActiveEffects e desenha:

- linhas;
- bursts;
- labels;
- projéteis e feixes simulados.

Esse pooling é um conceito aproveitável. As primitivas UMG e a conversão Board → tela pertencem ao backend atual.

Observações:

- EmitUnitAttack trata apenas Arrow e FireArrow como projéteis para duração de viagem;
- Mortar e RailBeam recebem o tempo fixo dos efeitos não projéteis;
- bRotateToDirection existe na definição de ataque, mas não é propagado de forma efetiva ao evento renderizado.

## HUD e ZOrder

ANSBoardHUD::DrawHUD:

1. calcula hit boxes;
2. cria UNSBoardHUDWidget;
3. adiciona ao viewport em Z 0;
4. chama Refresh;
5. retorna quando a UI UMG está ativa.

O parâmetro LegacyHUD ativa o renderer Canvas antigo.

### Hierarquia ativa

| Elemento | ZOrder |
|---|---:|
| ScreenBackground | -20 |
| GameLayer | 0 |
| ArenaFrame | 0 |
| ArenaImage | 1 |
| unidades reparentadas | 12 |
| cartas da mão | 13 |
| SynergyPanel | 14 |
| MatchTopBarWidget | 18 |
| StandingsWidget | 18 |
| cell highlights | 20 |
| AreaPreview | 21 |
| PlacementPreview | 22 |
| VFX bursts | 23 |
| VFX lines | 24 |
| VFX labels | 25 |
| RoundBanner | 25 |
| InteractionText | 30 |
| InspectionPanel | 31 |
| BaseInfoWidget | 36 |
| DragGhost | 40 |
| DragGhostText | 41 |
| SpriteArtifactDebug | 90 |
| modal estratégico legado | 100 a 103 |
| CombatResultWidget | 115 |
| DoctrineRouletteWidget | 120 |
| WarCouncilWidget | 121 |
| DeckSelectionLayer na raiz | 50 |

Top bar, standings e base antigos ainda são construídos, mas ficam Collapsed. O modal estratégico genérico permanece como fallback, embora bUseLegacyStrategicPresentation seja false.

### Widgets extraídos

Os seguintes componentes já se aproximam de uma boa fronteira de apresentação:

- UNSMatchTopBarWidget;
- UNSStandingsWidget;
- UNSBaseInfoWidget;
- UNSDoctrineRouletteWidget;
- UNSWarCouncilWidget;
- UNSCombatResultWidget.

Eles recebem snapshots/estado e, quando interativos, devolvem intents que ainda são validados pelo GameMode. Esse padrão deve ser mantido.

## Input e hit testing

ANSBoardPlayerController usa:

- cursor visível;
- FInputModeGameAndUI;
- LMB, RMB e Escape;
- atalhos de debug em builds de desenvolvimento.

Fluxo aproximado do LMB:

1. bloqueio do board durante Doctrine/WarCouncil;
2. seleção de facção;
3. proteção da ficha de inspeção;
4. standings e scouting;
5. seleção ou limpeza de entidade;
6. bloqueio read-only do scouting;
7. interação com base;
8. drag de carta ou unidade.

A maior parte dos elementos é HitTestInvisible ou SelfHitTestInvisible. ANSBoardHUD mantém hit boxes manuais para:

- deck options;
- standings;
- mão;
- base;
- inspeção;
- grade.

Widgets com UButton, como Doutrina e Conselho, usam o input normal do Slate.

### Riscos de input

- desenho, layout e hit test estão divididos entre AHUD, UMG e controller;
- seleção procura a unidade por GridRow/GridColumn;
- em combate, o corpo é desenhado em VisualRow/VisualColumn;
- uma unidade movida pode não estar visualmente sobre sua célula persistente;
- UI consulta GetAuthGameMode diretamente;
- UMG compensa DPI dividindo a geometria pelo viewport scale, enquanto AHUD calcula hit boxes em coordenadas Canvas; requer validação por resolução/DPI;
- um board world-space precisará de raycast, deprojection ou hit proxy por InstanceId.

## Paper2D e UMG

MeuProjeto.Build.cs declara Paper2D, UMG, Slate e SlateCore como dependências públicas do módulo.

### Dependências Paper2D

- FNSVisualAssetSlots expõe UPaperFlipbook.
- UNSVisualCatalogSubsystem cria soft paths para flipbooks.
- testes carregam esses slots.
- o runtime visual principal não usa os flipbooks para apresentar as unidades.

### Dependências UMG

- UNSBoardUnitVisualComponent deriva de UWidgetComponent.
- UNSUnitVisualWidget é o corpo da unidade.
- UNSBoardHUDWidget posiciona unidades e desenha VFX.
- arena é exibida como UImage.
- cartas, retratos, inspeção, top bar, standings, base e modais também usam UMG.

Não é necessário remover UMG do produto: ele continua adequado para HUD, cartas, menus e overlays. O que precisa ser removido é a responsabilidade de UMG pelo corpo e pelo espaço físico das unidades.

## Testes e validação visual

UNSPrototypeTestRunner é um ActorComponent acionado por parâmetros de command line. Ele cobre:

- dados das quatro facções;
- combate V2;
- fusão/evolução;
- estratégia;
- bots;
- economia;
- telemetria;
- áudio;
- identidade visual;
- E2E com screenshots.

Os testes chamam FPlatformMisc::RequestExitWithStatus ao terminar.

FNSVisualValidation verifica:

- identidade de personagem;
- identidade de carta;
- bounds;
- aliases;
- promoção visual;
- galeria.

FNSSpriteSemanticIntegrity audita os pixels de origem, anatomia e equipamento.

O princípio de identidade única e validação humana deve permanecer. Regras específicas de atlas/sprite precisarão ser substituídas por validação de assets, materiais, animação, silhouette e equipamento do backend 2.5D.

## Riscos priorizados

### P0 — bloqueadores arquiteturais

1. Gameplay ainda chama apresentação diretamente.
2. O corpo visível da unidade pertence ao HUD, não ao mundo.
3. VisualRow/VisualColumn é estado real de simulação com nome enganoso.
4. Existem duas projeções Board → apresentação.
5. Dano e feedback de impacto não possuem contrato ativo de sincronização.
6. Preparação/economia dos bots duplicam as regras do jogador.
7. GameMode, controller, HUD e unidade concentram muitas responsabilidades.

### P1 — alto risco de regressão

1. PNGs e topologia de atlas estão hardcoded.
2. FNSVisualAssetSlots não representa o backend executado.
3. Eventos visual e de combate se sobrepõem e não têm consumidores.
4. FNSVisualGameplayEvent não possui source/target completos, sequência ou tempo de impacto.
5. O componente visual emite eventos classificados como gameplay.
6. Audio depende de tipos do módulo Visual.
7. Seleção em combate usa a célula persistente, não a posição mostrada.
8. ResolveTheme pode divergir de PresentedFaction.
9. Tint global de inimigo altera a identidade artística.
10. UI depende de AuthGameMode.
11. Renderer Canvas e elementos legados continuam no código ativo.

### P2 — decisões a investigar na Fase 1

1. Manter o plano XZ atual ou converter para XY com Z vertical.
2. Escala entre uma unidade de board e Unreal Units.
3. Profundidade/oclusão por row sem alterar distâncias lógicas.
4. Seleção de várias unidades agrupadas na mesma célula.
5. Cadáveres, transições e limpeza de VFX.
6. Replicação futura de eventos/presenters.
7. Política visual de time sem recolorir a arte.
8. Timing de projéteis, Mortar e RailBeam.

## Fronteiras recomendadas para a próxima fase

Sem implementar nesta fase, a arquitetura alvo deve reconhecer cinco responsabilidades:

1. Board Simulation: grade, posição contínua e regras, sem dependência de UMG, Paper2D, mesh ou material.
2. Gameplay Event Stream: eventos neutros, ordenados, com source, target, posição e timing.
3. Presentation Catalog: VisualId para assets, materiais, animações, VFX e retratos.
4. Board Presentation: BoardPlane para World, atores visuais, animação, VFX e overlays.
5. Screen HUD: mão, top bar, standings, inspeção e modais.

Essa separação permite trocar a representação sem reescrever as regras congeladas da Beta 2.
