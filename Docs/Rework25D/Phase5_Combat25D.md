# Fase 5 — Combate 2.5D funcional

## Escopo e resultado

A Fase 5 adapta o combate existente ao mapa
`/Game/Core/L_Board25D_Prototype` e ao backend `PrototypePrimitive3D`. Ela não
cria um segundo sistema de combate, não altera o roster e não inicia a Fase 6.
O mapa `/Game/Core/L_Board2D` continua disponível como regressão `Legacy2D`.

O resultado validado cobre targeting, movimento, facing, melee, ranged,
projéteis placeholder, dano, crítico, cura, escudo, status, push/pull, morte,
resultado de rodada, dois combates consecutivos, retorno à preparação e
scouting pós-combate.

## Fonte de verdade e espaços de coordenadas

`ActorLocation` não decide alcance, alvo, dano ou deslocamento. A cadeia de
autoridade permanece:

```text
estado de gameplay
→ Combat logical position (VisualColumn, VisualRow)
→ FNSBoardSpaceMapper
→ world transform da apresentação
```

Na preparação, `BoardPosition`/célula continua sendo a referência lógica. No
combate, `VisualColumn` e `VisualRow` guardam a posição lógica contínua; portanto
uma unidade pode deslizar entre células sem transformar centímetros Unreal em
regra de gameplay.

`FNSBoardSpaceMapper::BoardToWorld` centraliza a projeção lógica para o mundo.
`GameplayDistanceToWorld` converte apenas visualização/debug de distância,
usando a escala média da célula do mapper. Na configuração 2.5D atual, uma
célula mede 180 uu; por exemplo, alcance lógico 3 aparece como 540 uu. A regra
continua sendo 3 unidades lógicas.

## Pipeline real de combate

```text
UNSCombatCoordinatorComponent seleciona o alvo
→ ANSBoardUnit mantém o target lock e atualiza a posição lógica
→ a unidade entra no alcance e executa FNSWarriorActionDefinition
→ o receiver resolve defesa, escudo e vida
→ o Coordinator registra a telemetria autoritativa
→ UNSVisualEffectSubsystem emite um FNSVisualGameplayEvent único
→ PrimitiveUnitComponent/BoardArena apresentam o evento no mundo
```

Ataques Legacy e V2 usam o mesmo pipeline defensivo do receiver. Mark,
modificadores estratégicos, defesa do design, status, escudo e vida são
aplicados uma única vez, independentemente da versão do atacante e do alvo.

## Targeting, movimento e facing

As prioridades existentes são preservadas. Um alvo é adquirido pelo
coordenador e mantido enquanto estiver vivo e válido; ele é trocado quando
morre, se torna inválido ou quando um taunt válido impõe outro alvo. O término
do taunt libera esse lock. Alvos mortos nunca continuam elegíveis.

Melee segue `adquirir → aproximar → parar no alcance → atacar`. O teste
determinístico confirma parada a 0,75 unidade lógica, sem sobreposição e sem
oscilar durante cooldown. Ranged resolve a ação dentro do alcance lógico sem
caminhar até melee.

O dummy deriva seu yaw do vetor lógico `source → target`, convertido pelo mesmo
mapper. A frente dos acessórios indica o alvo sem introduzir rotação física ou
autoridade de mundo. Soldados continuam entidades individuais quando o combate
os move; offsets de formação e separação leve preservam a leitura sem alterar
distância, RNG ou dano.

O Tick de `ANSBoardUnit` fica desligado fora do combate. Ele é habilitado em
`BeginAutoCombat` e desligado no fim, morte ou preparação. O componente de
status só mantém Tick enquanto há status ativos. Primitives não simulam física,
não colidem entre si e não aplicam impulso Chaos.

## Melee, ranged e projéteis

Melee e ranged usam a mesma resolução de gameplay. A diferença de apresentação
é inferida pelo alcance lógico e pelo `ActionV2.VfxId`, inclusive para guerreiros
ativos que ainda não possuem perfil visual específico.

Projéteis são estritamente presentation-only:

```text
gameplay resolve ataque/dano
→ AttackStarted
→ placeholder parte da origem lógica convertida
→ viaja para a última posição conhecida do alvo
→ impacto visual
→ retorno ao pool
```

Arrow, FireArrow, Mortar, Lightning e RailBeam respeitam o tempo de viagem. Se o
alvo morrer ou for destruído durante o voo, o placeholder usa posições copiadas
e não acessa um Actor inválido. O pool de gameplay visual possui 64 entradas e
o pool world-space possui 32 primitives fixas; eventos recentes têm prioridade.

## Dano, cura, crítico, escudo e status

Um ataque gera um `AttackStarted` e uma resolução de dano. O receiver emite um
`DamageReceived`; barra e floating text são atualizados uma vez. Críticos usam
feedback textual dourado sem alterar chance ou multiplicador.

Cura seleciona o aliado previsto, respeita a vida máxima e emite um único
`Healed`. Escudo absorve antes da vida e possui ring/marker geométrico simples.
Um shield com `StackIntensity` só concede valor quando um novo stack realmente
é criado; reaplicar no máximo pode renovar duração, mas não cria escudo grátis.

Status usa um marcador genérico coerente com o estilo primitive. Apply, mudança
de stack, remoção e expiração emitem exatamente um evento correspondente. Ao
ficar vazio, o componente desliga o próprio Tick. Dano periódico pode matar o
dono e limpar o array durante o Tick sem reutilizar índice inválido.

## Push, pull e limites

Push/pull altera primeiro a posição lógica, aplica clamp aos limites do board e
só então sincroniza a apresentação world-space. Não existe knockback físico.
Os testes verificam posição lógica, deslocamento world, término do movimento,
bounds e um único `UnitMoved`/`DisplacementPush` ou
`DisplacementPull`.

## Morte, freeze e transição de partida

Morte é idempotente: a unidade deixa de ser alvo, para Tick, limpa status e
timers, emite um único `Died` e oculta corpo, acessórios, barra, seleção e
picking. Feedback transitório é limpo ao voltar à preparação.

`FreezeCombat` encerra cada geração uma única vez, desliga as unidades e limpa
efeitos pendentes. `ResolveRound` aceita somente a fase `Combat`, evitando uma
segunda resolução do mesmo confronto. A validação completa executa:

```text
Preparation → Combat 1 → Preparation → Combat 2 → Preparation → Scouting
```

Depois do segundo combate existem zero slots de combate/board/presentation
órfãos, zero efeitos ativos ou pendentes, zero status em Tick e pools com a
mesma capacidade inicial. O scouting restaura a facção e o GUID da unidade
local original.

## Eventos visuais e backend

`FNSVisualGameplayEvent` é a fronteira entre regra e apresentação. A Fase 5
valida unicidade para:

- `AttackStarted`;
- `DamageReceived`;
- `Healed` e `ShieldGained`;
- `Died`;
- `StatusApplied`, `StatusStackChanged` e `StatusRemoved`;
- `DisplacementPush` e `DisplacementPull`.

O HUD 2D não desenha uma segunda cópia dos VFX quando o backend efetivo é
`PrototypePrimitive3D`. A arena world-space também não ativa primitives quando
o backend efetivo é `Legacy2D`.

## Debug de combate

`F9` alterna o debug no mapa 2.5D; `-CombatDebug` inicia com ele ligado. O modo
mostra linha source→target, círculos de alcance convertidos pelo mapper e os
campos Entity, Target, Range, Distance, State e Cooldown. Unidade sem alvo é
marcada como `NO_TARGET`. Nada disso aparece no modo normal nem interfere no
gameplay.

## Validação final — 22/08/2026

Build usada:

```powershell
Build.bat MeuProjetoEditor Win64 Development D:\NexStudio\projetos\prototipo2d\MeuProjeto\MeuProjeto.uproject -WaitMutex -NoUBA -MaxParallelActions=1
```

- resultado final: `Succeeded`, exit code `0`;
- DLL: `MeuProjeto/Binaries/Win64/UnrealEditor-MeuProjeto.dll`;
- timestamp: `2026-08-22 23:18:10 -03:00`;
- tamanho: `3.353.600 bytes`;
- SHA-256: `F01F337D86679C2DE35DF0BC69BB21418AE190D850617441BE37A88133FA3F7B`.

| Validação | Resultado observado |
|---|---|
| Phase5CombatCore | targeting, melee, ranged, range 540 uu, cura, escudo, status/expiração, push/pull e eventos únicos |
| ProjectilePresentation | presentation-only, alvo destruído seguro, cleanup, melee sem projétil e pools 64/32 |
| UnitCombat | unidades moveram/atacaram e resultado real do board foi usado |
| Galeria runtime | 11/11, combate real, quatro facções, pools estáveis e lifecycle do segundo combate |
| Faction E2E | Pharaoh, Steam, RoundTable e PowerfulFamily: seleção até resolução |
| Formação/mirror | linhas, mirror horizontal, roundtrip e espaçamento preservados |
| Lifecycle/scouting | dois mapas, sem duplicatas ou órfãos; scouting 2.5D e Legacy aprovado |
| Fases 2–4 | fullscreen, primitive, spatial e Legacy em 1920×1080; matriz 1600×900 onde aplicável |
| Match loop | 13 rodadas resolvidas sem regressão |

Logs e screenshots estão em `TestLogs/Rework25D/Phase5/`. A galeria final é:

1. `01_MeleeCombat.png`;
2. `02_RangedCombat.png`;
3. `03_ProjectilePlaceholder.png`;
4. `04_TargetDebug.png`;
5. `05_RangeDebug.png`;
6. `06_DamageFeedback.png`;
7. `07_StatusOrShield.png`;
8. `08_Displacement.png`;
9. `09_DeathCleanup.png`;
10. `10_SecondCombat.png`;
11. `11_FullCombatArena.png`.

Todas foram geradas na execução final atual em 1920×1080 e abertas em resolução
original. Standings permanece à esquerda; HUD não cobre o centro da luta;
melee, ranged, facing, projétil, status, deslocamento, morte e segundo combate
estão legíveis.

## Limitações deliberadas

- dummies, projéteis e feedback são primitives de protótipo, não arte final;
- não há skeletal mesh, locomotion final, Niagara final ou câmera cinemática;
- o roster ativo V2 não define ação AoE ou summon; essas categorias não foram
  inventadas nesta fase, e os caminhos antigos permanecem cobertos pela
  regressão `Legacy2D`;
- debug circles grandes podem sair do viewport porque exibem o alcance real;
- `FinalCharacter3D` continua não implementado;
- nenhuma mecânica/facção nova ou trabalho da Fase 6 foi iniciado.
