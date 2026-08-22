# Fase 2 — Arena fullscreen, câmera 2.5D e HUD overlay

## Escopo e preservação

Esta fase altera somente a apresentação. A lógica continua usando
`BoardPosition` em `FVector2D`, sem altura, obstáculos ou regras novas. O backend
visual continua sendo `Legacy2D`; `PrototypePrimitive3D` e `FinalCharacter3D`
permanecem declarados, mas não implementados.

Nenhuma arte de unidade foi criada ou substituída nesta fase. Os sprites e as
cartas existentes continuam juntos no mesmo estilo artístico, enquanto o cenário
novo usa apenas blockout neutro. Isso evita introduzir uma segunda linguagem
visual antes da fase destinada aos personagens 3D.

Mapas preservados:

- `/Game/Core/L_Board2D`: apresentação histórica da Beta 2 e fallback;
- `/Game/Core/L_Board25D_Prototype`: mapa de desenvolvimento da Fase 2.

O menu principal e o tutorial entram no mapa novo. O mapa legado não foi alterado
nem removido e continua testável diretamente.

## Arena no mundo

`ANSBoardGameMode` detecta o perfil do mapa e cria ou reutiliza um único
`ANSBoardArenaActor`. No mapa 2.5D, esse ator ativa o chão do mundo, a superfície
do tabuleiro, quatro bordas, os blocos de Base dos dois lados, iluminação simples
e a câmera. No mapa legado, esses elementos permanecem ocultos e a apresentação
ortográfica anterior é mantida.

Dimensões funcionais:

| Parâmetro | Valor |
|---|---:|
| `CellSize` | 180 × 180 uu |
| Colunas × linhas | 8 × 5 |
| Área lógica do tabuleiro | 1440 × 900 uu |
| Superfície física do blockout | 1480 × 940 uu |
| `GroundZ` | 14 uu |
| Chão de fundo | 5000 × 6000 uu |

A escala de 180 uu por célula deixa espaço para Guerreiros, grupos de Soldados e
futuros dummies sem transformar Z em gameplay. Verde identifica a Base do
jogador à esquerda e vermelho a Base adversária à direita. O restante usa tons
neutros, pois não é cenário final de nenhuma facção.

O parâmetro de desenvolvimento `-BoardDebugGrid` exibe as 8 × 5 células. A grade
fica oculta por padrão e não usa Tick.

## Board Space Mapper

A configuração 2.5D foi centralizada em
`FNSBoardSpaceMapper::GetPrototype25DConfig()`:

```text
Origin        = (-630, 360, 0)
CellSize      = (180, 180)
BoardRotation = Roll 90°
GroundZ       = 14
Rows          = TopToBottom
```

O Roll transforma o plano lógico X/Z usado pelo legado em um plano de mundo X/Y.
O centro lógico `(3.5, 2.0)` corresponde a `(0, 0, 14)` no mundo. A configuração
`Legacy2D` da Fase 1 permanece intacta.

## Câmera 2.5D

A configuração editável `FNSBoard25DCameraConfig` concentra os parâmetros da
câmera:

```text
Mode              = PerspectiveFixed
CameraLocation    = (0, 1900, 1750)
BoardCenter       = (0, 0, 14)
CameraRotation    = aproximadamente Pitch -42.42°, Yaw -90°, Roll 0°
FieldOfView       = 50°
OrthographicWidth = 2050 (modo de comparação)
```

A perspectiva fixa foi escolhida porque mostra profundidade sem perder a leitura
das cinco linhas e mantém jogador à esquerda/adversário à direita, coerente com a
direção dos sprites. A câmera não possui Tick, movimento, orbit ou WASD.
`-Board25DOrthographic` permite comparação técnica sem criar um segundo sistema.

Ao ativar a câmera, o runtime registra uma única linha `NS 2.5D Camera` com modo,
posição, rotação, FOV e centro, seguida das dimensões da arena. Não há spam por
frame.

## HUD como overlay

No perfil 2.5D, `FNSBoardScreenLayout::CalculateFullscreenOverlay` define
`ArenaBox` como a viewport inteira. O antigo `ScreenBackground`, o quadro central
e a imagem de arena ficam transparentes/ocultos e não dimensionam mais o mundo.
Os containers de composição usam comportamento não bloqueante fora dos bounds
interativos.

Posicionamento atual:

| Widget | Composição da Fase 2 |
|---|---|
| `TopBar` | ilha central no topo, sobre o mundo |
| `Standings` | coluna compacta na lateral direita |
| `Cards` | painel local semiopaco, centralizado na parte inferior |
| `Synergy` | ilha abaixo dos standings, no canto inferior direito |
| `Inspection` | ficha sobreposta à direita; não redimensiona a arena |
| `Doctrine` | modal temporário central sobre o mundo escurecido |
| `WarCouncil` | modal temporário amplo sobre o mundo escurecido |
| `CombatResult` | overlay temporário; não altera a câmera nem o tabuleiro |
| `BaseInfo` | bounds derivados da projeção da Base verde no mundo |

As margens e dimensões são calculadas a partir da viewport e de um `PixelScale`,
com limites mínimos/máximos. O centro do combate permanece sem widget persistente;
somente overlays modais podem cobri-lo temporariamente.

## Input e world picking

O caminho produtivo do mapa novo é:

```text
posição do mouse na tela
    -> DeprojectScreenPositionToWorld
    -> raio da câmera
    -> interseção com o plano do tabuleiro
    -> MapWorldToBoard
    -> arredondamento e validação 8 × 5
    -> célula lógica (row, column)
```

Cliques fora da área útil são rejeitados. Centros e bounds de células, highlights,
preview de posicionamento, hover, VFX e sprites Legacy2D são projetados do mundo
para a tela pela mesma câmera. A hitbox da Base também vem dos bounds reais do
bloco no mundo. Assim UI e arena não mantêm duas geometrias independentes.

Cartas, botões e painéis preservam seus hitboxes próprios. O fundo fullscreen não
intercepta o mouse, e áreas transparentes deixam o HUD encaminhar o clique para a
célula correta.

## Resoluções e safe zones

As validações obrigatórias usam 1920 × 1080 e 1600 × 900, ambas 16:9. As zonas
persistentes são topo, lateral direita e faixa inferior local; o centro é reservado
ao combate. A arquitetura evita depender de offsets exclusivos de 1080p, embora
ultrawide e outros aspect ratios ainda não tenham polish final nesta fase.

## Inspeção visual

As sete capturas atuais foram abertas e inspecionadas. A arena/mundo permanece
visível até as bordas da viewport, o antigo painel/imagem central não aparece e a
câmera enquadra todo o campo. TopBar, standings, mão e sinergias são ilhas locais;
Doctrine e War Council cobrem grande parte da tela apenas durante suas decisões.

Problemas encontrados durante a iteração e corrigidos:

- orientação inicial da câmera invertia jogador e adversário;
- o primeiro chão e materiais deixavam a arena parecida com um painel cinza;
- os blocos de Base não coincidiam com a hitbox de UI;
- a captura concorrente da grade apresentou texto incompleto e foi descartada.

A limitação visual restante é intencional: o cenário é blockout escuro e os
personagens continuam sprites planos em uma câmera com perspectiva. Não há
clipping estrutural, recorte do campo ou painel opaco persistente sobre o centro.

## Evidências

Capturas:

- `TestLogs/Rework25D/Phase2/01_FullscreenArena_Preparation_1080p.png`;
- `TestLogs/Rework25D/Phase2/02_FullscreenArena_Combat_1080p.png`;
- `TestLogs/Rework25D/Phase2/03_InspectionOverlay_1080p.png`;
- `TestLogs/Rework25D/Phase2/04_DoctrineOverlay_1080p.png`;
- `TestLogs/Rework25D/Phase2/05_WarCouncilOverlay_1080p.png`;
- `TestLogs/Rework25D/Phase2/06_FullscreenArena_SecondResolution.png`;
- `TestLogs/Rework25D/Phase2/07_BoardDebugGrid.png`.

Teste arquitetural:

```text
-Phase2FullscreenArchitectureTest
PHASE2_FULLSCREEN_ARCHITECTURE_TEST_SUCCESS
```

O teste verifica mapas, ator da arena, mapper/inversa, câmera, enquadramento,
projeção e picking de pontos conhecidos, rejeição externa, HUD transparente,
widgets overlay, preservação do legado, ausência dos modos 3D e contrato da grade.
Os logs finais de build, testes e runtime ficam em
`TestLogs/Rework25D/Phase2/`.

### Build final

Comando:

```text
Build.bat MeuProjetoEditor Win64 Development D:\NexStudio\projetos\prototipo2d\MeuProjeto\MeuProjeto.uproject -WaitMutex -NoUBA -MaxParallelActions=1
```

Resultado: exit code `0`, `Result: Succeeded`.

```text
DLL: D:\NexStudio\projetos\prototipo2d\MeuProjeto\Binaries\Win64\UnrealEditor-MeuProjeto.dll
Tamanho: 2927616 bytes
SHA-256: 7C89DC54A8FD1A039D02D2B3B6703B2C23750B180144CB010F27326B2C24CAC1
```

### Testes finais

| Teste | Mapa/resolução | Resultado |
|---|---|---|
| Phase2FullscreenArchitecture | 2.5D, 1920×1080 | PASS — projeção 5/5, picking 5/5 |
| Phase2FullscreenArchitecture | 2.5D, 1600×900 | PASS — projeção 5/5, picking 5/5 |
| Phase1VisualArchitecture | Legacy2D, 1920×1080 | PASS — contratos da Fase 1 preservados |
| CardDrag | 2.5D | PASS — carta → grid por mouse |
| DragPreview | 2.5D | PASS — hover, ghost, preview e custo |
| UnitReposition | 2.5D | PASS — drag, bloqueios e sync lógico/visual |
| BaseInteractionVisual | 2.5D | PASS — tooltip, confirmação e hitbox projetada |
| EntityInspection | 2.5D | PASS — unidade, soldado, inimigo, ESC e clique vazio |
| FactionE2E PowerfulFamily | 2.5D | PASS — seleção até resolução de combate |
| MatchLoop | 2.5D | PASS — 13 rodadas, fim e reinício |
| ArchitectureSeparation | 2.5D | PASS |
| DataLoad | 2.5D | PASS — 60 cards, 4 facções, sem IDs duplicados |
| BaseEconomyRules | 2.5D | PASS |
| Synergy | 2.5D | PASS |
| SellCard | 2.5D | PASS — botão direito e restrição à Preparação |
| DoctrineData | 2.5D | PASS — 16 variantes |
| CouncilV2Data | 2.5D | PASS — 15 recompensas |
| MatchHudCleanup | 2.5D | PASS — sem sobreposição estrutural |
| MainMenuFlow | menu | PASS — destino 2.5D e fallback Legacy2D |

Todos os 19 logs finais foram novamente varridos por fatal, assertion, array out
of bounds, exceção não tratada e marcador `_FAILED`: zero ocorrências. O fluxo E2E
também confirma Doutrina, Preparação, deploy, merge, reposicionamento, inspeção,
tick real de combate, dano e resolução.

Os testes antigos de arraste, preview, reposicionamento e Base inicialmente
tentavam interagir enquanto a Doutrina obrigatória ainda estava aberta. Os
roteiros foram corrigidos para escolher uma opção pelo fluxo público, esperar a
Preparação e só então simular input; nenhuma regra de gameplay foi contornada.

### Runtime e PIE

As capturas e os testes foram executados no mapa explícito
`/Game/Core/L_Board25D_Prototype` em runtime real `-game`. O helper editor-only
`Scripts/launch_phase2_pie.py` carrega o mesmo mapa, solicita PIE e registra
`PHASE2_PIE_RUNTIME_SUCCESS`, mantendo o editor aberto para teste manual.

Na validação final, o PIE duplicou explicitamente
`/Game/Core/L_Board25D_Prototype` para `UEDPIE_0_L_Board25D_Prototype`, ativou o
backend `Legacy2D`, aplicou a câmera perspectiva e registrou
`PHASE2_PIE_RUNTIME_SUCCESS`. O log
`TestLogs/Rework25D/Phase2/PIE_Runtime_Final2.log` não contém fatal, assertion,
array out of bounds, `_FAILED` ou erro Python. A sessão foi deixada aberta para o
teste manual do usuário.

## Limites e caminho para a Fase 3

A Fase 2 não cria arte final, modelos, Skeletal Meshes, primitives de unidade,
VFX final, altura ou obstáculos. Na Fase 3, um backend
`PrototypePrimitive3D` poderá consumir o mesmo `FNSUnitPresentationContext` e a
mesma transformação `BoardPosition -> WorldPosition`. A arena, a câmera, o input e
o HUD desta fase não precisam conhecer a implementação concreta do novo backend.

Este documento não inicia a Fase 3.
