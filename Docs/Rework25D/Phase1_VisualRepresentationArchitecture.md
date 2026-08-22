# Fase 1 — Arquitetura de representação visual

## Escopo

Esta fase separa a identidade lógica da tecnologia que a apresenta. Ela não muda
câmera, arena, HUD, grid, regras, facções, sprites ou VFX. O resultado visual
esperado continua sendo a Beta 2 em `Legacy2D`.

O `VisualId` permanece a identidade estável da unidade. O modo de representação
é uma decisão da camada visual e pode mudar sem criar outro card ou outra entidade.

## Antes e depois

Antes, `ANSBoardUnit` e alguns fluxos de partida acionavam diretamente métodos de
`UNSBoardUnitVisualComponent`:

```text
Gameplay -> componente/widget 2D
```

Depois da Fase 1:

```text
ANSBoardUnit (estado autoritativo, BoardPosition FVector2D)
    -> FNSVisualGameplayEvent
    -> UNSVisualEffectSubsystem (barramento existente)
    -> UNSVisualRepresentationSubsystem (fachada/lifecycle)
    -> INSUnitPresentationBackend (contrato plugável)
    -> UNSBoardUnitVisualComponent (backend Legacy2D)
    -> UNSUnitVisualWidget (renderização preservada)
```

O HUD ainda pode obter o widget do backend `Legacy2D`, pois ele pertence à camada
de apresentação. Combate e regras não escolhem Sprite, Widget, PaperFlipbook,
Static Mesh, Skeletal Mesh ou Niagara.

## Modos de representação

`ENSVisualRepresentationMode` declara três opções:

| Modo | Estado na Fase 1 |
|---|---|
| `Legacy2D` | Implementado e padrão |
| `PrototypePrimitive3D` | Declarado, não implementado |
| `FinalCharacter3D` | Declarado, não implementado |

`UNSVisualRepresentationSubsystem` possui configuração `Config=Game`, inicializa
em `Legacy2D` e resolve apenas modos implementados. Uma solicitação prematura de
modo 3D registra warning e usa `Legacy2D`; não cria cilindro, mesh ou backend falso.
Na inicialização do mundo há um único log:

```text
NS Visual Representation Backend: Legacy2D
```

## Contrato de backend

`INSUnitPresentationBackend` é o ponto plugável e Unreal-friendly. Um backend
informa seu modo, expõe um contexto observado e recebe eventos visuais. O registry
da fachada guarda `UActorComponent`, não uma classe concreta 2D; por isso um futuro
componente 3D poderá implementar a mesma interface.

`FNSUnitPresentationContext` contém somente:

- `EntityInstanceId`;
- `VisualId`;
- `BoardPosition` (`FVector2D` lógico);
- time/lado;
- facção;
- tipo de unidade;
- nível;
- selecionado;
- vivo/morto.

Ele não copia atributos de combate e não vira segunda fonte de verdade. O backend
`Legacy2D` recompõe o contexto a partir de `ANSBoardUnit` e só atualiza o registry
quando algum campo observado muda.

Todos os atores apresentáveis possuem um `SourceCardInstanceId` válido. Guerreiros
preservam o GUID da carta; soldados-base recebem um GUID autoritativo na
inicialização e o replicam pelo campo já existente. Assim seleção, dano, evolução,
escudo e upgrade de Base usam a mesma identidade do lifecycle visual.

## Lifecycle

```text
Unit criada
 -> BeginPlay do backend Legacy2D
 -> identidade definitiva atribuída por InitializeUnit
 -> RegisterPresentation(contexto)
 -> UpdatePresentation apenas quando o contexto muda
 -> eventos entregues pelo registry à identidade exata
 -> EndPlay
 -> UnregisterPresentation
```

O registro é idempotente para o mesmo componente e rejeita um segundo backend para
o mesmo `EntityInstanceId`. O delegate do barramento é inscrito uma vez na
inicialização do subsystem e removido em `Deinitialize`. Entradas fracas inválidas
são podadas, evitando visual órfão e subscription vazada.

## Eventos e entrega única

Ataque, dano, cura, morte, evolução, escudo e upgrade de Base não chamam mais o
feedback concreto 2D e o evento correspondente ao mesmo tempo. O gameplay emite
`FNSVisualGameplayEvent`; a fachada localiza uma apresentação e chama
`HandlePresentationEvent` uma vez. O backend `Legacy2D` traduz o contrato para as
mesmas animações e textos flutuantes existentes.

Eventos de observação como direção, caminhada, seleção, status e deslocamento
também atravessam o mesmo barramento. O backend atual reage somente aos eventos
para os quais a Beta 2 já possuía apresentação, sem inventar VFX nesta fase.

## Board Space Mapper

`FNSBoardSpaceMapper` é a autoridade central de Board Space para World Space.
`ANSBoardArenaActor::BoardToWorld` permanece como API compatível, mas encaminha ao
mapper.

Configuração `Legacy2D`:

- `Origin = (-535, 0, 0)`;
- `GroundZ = 198` como offset do plano;
- `CellSize = (152.8, 95)`;
- colunas avançam em `+X`;
- linhas avançam em `-Z`;
- profundidade de apresentação usa `+Y`.

Exemplos:

```text
Board (0, 0), Depth 0 -> World (-535.0,   0.0, 198.0)
Board (1, 2), Depth 3 -> World (-382.2,   3.0,   8.0)
```

`WorldToBoard` implementa a inversa com tolerância numérica. A configuração também
prevê origem, tamanho da célula, rotação, offset do chão, profundidade e orientação
de coluna/linha, sem introduzir gameplay vertical.

O espelhamento autoritativo de formações continua em `NSFormationTransform`:

```text
HomeColumn 0..3 -> ToAttackerColumn -> CombatColumn 7..4
```

Posições já transformadas entram no mapper como `Native`. Usar `Mirrored` é uma
opção explícita para uma formação ainda não orientada; isso evita mirror duplo.

## Arquivos centrais

- `Visual/NSVisualTypes.h` — modos, contexto e eventos;
- `Visual/NSUnitPresentationBackend.h` — interface de backend;
- `Visual/NSVisualRepresentationSubsystem.h/.cpp` — fachada, modo, registry e eventos;
- `Visual/NSBoardUnitVisualComponent.h/.cpp` — adaptador `Legacy2D`;
- `Visual/NSBoardSpaceMapper.h/.cpp` — conversão central;
- `Visual/NSBoardArenaActor.h/.cpp` — compatibilidade delegada ao mapper;
- `Units/NSBoardUnit.h/.cpp` — emissão do contrato e GUID estável;
- `Tests/NSPrototypeTestRunner.h/.cpp` — teste arquitetural da Fase 1.

`FNSVisualAssetSlots` permanece intacto. Assets 2D não foram misturados com futuros
assets 3D.

## Validação automatizada

Flag:

```text
-Phase1VisualArchitectureTest
```

Marcador esperado:

```text
PHASE1_VISUAL_ARCHITECTURE_TEST_SUCCESS
```

O teste cobre backend padrão e fallback, modos declarados, identidade estável,
contexto mínimo, mapper/inversa/profundidade, mirror em conjunto com
`NSFormationTransform`, lifecycle real, registro idempotente, rejeição de duplicata,
soldado sem GUID externo, evento produtivo entregue uma vez e silêncio pós-destroy.

## Como adicionar o backend da Fase 3

1. Criar um `UActorComponent` que implemente `INSUnitPresentationBackend`.
2. Retornar `PrototypePrimitive3D` em `GetRepresentationMode`.
3. Consumir `FNSUnitPresentationContext` e o `FVector` produzido pelo mapper.
4. Registrar o componente na fachada.
5. Implementar somente a tradução de eventos para primitives.
6. Marcar o modo como implementado após testes; até lá, o fallback permanece.

Isso não exige mudar `VisualId`, `BoardPosition`, targeting, economia, merge,
Doutrina, Conselho ou combate.

## Limite desta fase

Nenhuma primitive 3D, arena fullscreen, câmera 2.5D, personagem, modelo, material,
VFX novo ou redesign de HUD foi criado. A próxima fase não é iniciada por este
documento.

## Evidências da validação final

A validação final foi executada no projeto explícito
`D:\NexStudio\projetos\prototipo2d\MeuProjeto\MeuProjeto.uproject`, mapa
`/Game/Core/L_Board2D`, com o backend `Legacy2D`. O teste arquitetural confirmou
fallback seguro, mapper/inversa/mirror, identidade, lifecycle e entrega única de
eventos. As baterias de regressão cobriram dados, economia, fusão, Doutrina,
Conselho, scouting, inspeção, combate, bots, HUD, sinergia, venda, as quatro
facções e um match loop completo de 13 rodadas com reinício.

A build final foi feita com:

```text
Build.bat MeuProjetoEditor Win64 Development D:\NexStudio\projetos\prototipo2d\MeuProjeto\MeuProjeto.uproject -WaitMutex -NoUBA -MaxParallelActions=1
```

Resultado: exit code `0`, `Result: Succeeded`. Artefato:

```text
D:\NexStudio\projetos\prototipo2d\MeuProjeto\Binaries\Win64\UnrealEditor-MeuProjeto.dll
SHA-256: 4D9FDCD993359CFDAEDE1984AF92D981403E9681DDB209CDD83EBBE9CB6E5D45
```

Evidências visuais, todas em 1920x1080:

- `TestLogs/Rework25D/Phase1/01_Preparation_Legacy2D.png`;
- `TestLogs/Rework25D/Phase1/02_Units_Positioned.png`;
- `TestLogs/Rework25D/Phase1/03_Combat_Legacy2D.png`;
- `TestLogs/Rework25D/Phase1/04_Inspection.png`;
- `TestLogs/Rework25D/Phase1/05_PostCombat.png`.

Os logs completos estão em `TestLogs/Rework25D/Phase1/`. Cada execução de mapa
registrou o backend uma única vez; não houve fatal, assertion, array out of
bounds, evento visual duplicado, visual órfão ou marcador de teste falho.
