# Fase 4 — Board Spatial Interaction 2.5D

## Escopo

A Fase 4 mantém o gameplay autoritativo em coordenadas lógicas 2D e torna o
`PrototypePrimitive3D` interativo no mapa `/Game/Core/L_Board25D_Prototype`.
O mapa `/Game/Core/L_Board2D` e o backend `Legacy2D` permanecem disponíveis.

## Espaços e fonte de verdade

O tabuleiro possui 5 linhas e 8 colunas (4 aliadas e 4 inimigas). Uma célula é
identificada como `(Row, Column)`; sua `BoardPosition` é
`FVector2D(Column, Row)`. O centro lógico é inteiro e os limites pertencentes à
célula são o intervalo semiaberto `[centro - 0.5, centro + 0.5)`.

`FNSBoardSpaceMapper` é a fonte única para:

- centro e limites lógicos de cada célula;
- `BoardPosition → WorldPosition`;
- `WorldPosition → BoardPosition`;
- quantização de `BoardPosition → (Row, Column)`;
- orientação nativa ou espelhada.

No protótipo 2.5D, cada célula mede 180×180 uu. O mapper usa origem
`(-630, 360, 0)`, `GroundZ = 14`, rotação de board `(0, 0, 90)` e soma de
espelhamento de coluna igual a 7.

## Picking e hover

`ANSBoardPlayerController::ResolveBoardCellAtScreenPosition` é a entrada única
de runtime. No backend 2.5D, ela delega para a arena:

1. deprojeção do cursor em um raio de mundo;
2. interseção com o plano do tabuleiro;
3. conversão do ponto de mundo pelo mapper;
4. quantização segura para uma célula válida.

No `Legacy2D`, o mesmo método preserva o hit-test do HUD. Cartas reais, linhas
dos standings, a inspeção e a Base bloqueiam o picking do mundo; espaços
transparentes do overlay continuam pass-through.

O controller mantém um snapshot de hover passivo. A arena apenas lê esse
snapshot e colore a célula, sem usar `ActorLocation` como autoridade.

## Grid visual e debug

A arena contém 40 superfícies finas e sem colisão, uma por célula. Durante a
preparação elas distinguem lado aliado, lado inimigo, ocupação, hover e preview
válido/inválido. Durante combate o grid funcional é ocultado, exceto se o modo
de debug estiver ativo.

O debug pode ser alternado por `F8` ou iniciado com `-BoardDebugGrid`. Ele
mostra linhas reais, `(Row, Column)`, lado, ocupação e centro de mundo. As
superfícies não participam do trace: picking continua matemático e independe da
geometria de apresentação.

## Posicionamento, snap e ocupação

`UNSBoardStateComponent` concentra as consultas `IsCellOccupied`,
`GetCellOccupants` e `CanPlaceUnit`. A UI pergunta; o gameplay decide. A regra
valida limites, lado da equipe, ocupantes e a única ocupação compartilhada
suportada: Soldados da mesma equipe dentro da própria formação.

Deploy e reposicionamento seguem:

`drop → CanPlaceUnit → atualização da BoardPosition → mapper → snap visual`.

Um drop inválido não altera a posição original, não consome carta/Ouro e não
cria outra apresentação. Mover um Guerreiro altera o mesmo Actor e preserva seu
`EntityInstanceId`, nível e estado.

## Formação de Soldados

As formações suportam de 1 a 9 Soldados com layouts determinísticos e
centralizados. O espaçamento preferencial é calculado pelo diâmetro visual do
Soldado mais uma folga proporcional à célula. O valor final é limitado por:

- `CellSizeX` e `CellSizeY` do mapper ativo;
- raio visual do Soldado;
- margem segura nas bordas;
- maior extensão do layout naquela contagem.

O resultado volta para unidades normalizadas de `BoardPosition`, de modo que a
mesma regra se adapta à escala do mapper e preserva deslocamentos de combate já
existentes.

## Merge, venda e persistência

O preview de merge consulta `CanMergeHandCardWithDeployed`; uma célula ocupada
só aparece válida quando a carta e o Guerreiro são realmente compatíveis. O
merge continua usando a transação do deck, atualiza o Actor resultante e remove
apresentações antigas pelo lifecycle existente.

Venda remove a unidade do coordenador/board, destrói sua apresentação e libera
a célula. Deploy, movimento, merge e venda atualizam imediatamente o snapshot
persistente local usado por scouting e transições de combate.

## Scouting e mirror

Scouting instancia o snapshot adversário em orientação nativa e somente
leitura; o grid usa paleta neutra e nenhuma ação de carta, movimento ou venda é
aceita. Ao retornar, o snapshot local é reinstanciado sem alterar suas
coordenadas.

O espelhamento ocorre somente na montagem do confronto. A transformação usa
`mirroredColumn = 7 - nativeColumn`; aplicar a mesma transformação duas vezes
recupera a posição original. Scouting não aplica esse mirror de combate.

## Regressões preservadas

- arena 2.5D fullscreen;
- standings como overlay à esquerda;
- `PrototypePrimitive3D` como backend principal do protótipo;
- seleção e inspeção das primitives;
- Base projetada no mundo com tooltip correspondente;
- regras existentes de compra, merge, venda e combate;
- `/Game/Core/L_Board2D` com `Legacy2D`.

## Lifecycle espacial

O teste dedicado `-Phase4LifecycleTest` executa a sequência real de ações de
board `spawn → move → move → merge → sell → spawn → combat → return`. Ele mede
o baseline, o pico e o estado final de Actors ativos, componentes pertencentes
às unidades ativas, primitives, registros ativos e slots brutos do BoardState e
do CombatCoordinator, apresentações ativas e slots brutos, efeitos visuais e
observadores temporários.

A captura dos slots brutos ocorre antes da sonda de callbacks, impedindo que a
poda normal de weak pointers esconda um órfão. A evidência de combate é filtrada
pelos `EntityInstanceId` das duas unidades da fixture. O retorno de produção
através do GameMode é coberto separadamente por `AttackBoardTransitionTest`,
`MatchLoopTest` e pela captura pós-combate da galeria visual.

## Validação final — 22/08/2026

Build completa:

```powershell
Build.bat MeuProjetoEditor Win64 Development D:\NexStudio\projetos\prototipo2d\MeuProjeto\MeuProjeto.uproject -WaitMutex -NoUBA -MaxParallelActions=3
```

- resultado: `Succeeded`, exit code `0`;
- DLL: `MeuProjeto/Binaries/Win64/UnrealEditor-MeuProjeto.dll`;
- timestamp: `2026-08-22 21:25:19 -03:00`;
- tamanho: `3.248.640 bytes`;
- SHA-256: `69E4F04B7796414E6AC9DB7007B1FFF819FECFDA45A87B47340554062B40D4BD`.

| Validação | Resultado observado |
|---|---|
| Spatial 1920×1080 | 40/40 superfícies, roundtrip, bounds, projeção e rota do controller; erro 0,0136 |
| Spatial 1600×900 | 40/40; erro 0,0147; independente de resolução |
| Ocupação e movimento | inválido rejeitado; identidade e snap preservados |
| Formação | contagens 1–9 determinísticas, centradas, separadas e contidas |
| Lifecycle | baseline/final 5 Actors, 75 componentes, Board 5/5, Coordinator 5/5, apresentações 5/5, efeitos 0 |
| Drag/reposition/merge/sell | todos os marcadores de sucesso emitidos |
| Scouting/mirror | somente leitura, retorno local e mirror único validados |
| Base | interação visual e evolução NV1→NV5 validadas |
| Combate/retorno | transição sem duplicatas e loop completo com 13 rodadas resolvidas |
| Facções | Pharaoh, Steam, RoundTable e PowerfulFamily passaram E2E |
| Regressões | Fases 1–3 e PrototypePrimitive3D preservados; Legacy2D com picking HUD 40/40 e grid 2.5D dormente |

Logs e imagens finais ficam em `TestLogs/Rework25D/Phase4/`. A galeria contém:

1. `01_GridPreparation.png`;
2. `02_CellHover.png`;
3. `03_ValidPlacement.png`;
4. `04_InvalidPlacement.png`;
5. `05_WarriorReposition.png`;
6. `06_SoldierFormation.png`;
7. `07_MergeResult.png`;
8. `08_Scouting.png`;
9. `09_BoardDebugCoordinates.png`;
10. `10_PostCombatPreparation.png`.

Todas as imagens foram produzidas no runtime atual e inspecionadas em resolução
original. O hover corresponde à célula lógica, as unidades ficam centralizadas,
os Soldados permanecem dentro dos limites, o grid é legível, a arena continua
fullscreen e os standings permanecem na lateral esquerda.
