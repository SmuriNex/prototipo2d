# Rework 2.5D — Fase 3: PrototypePrimitive3D

## Escopo e estado arquitetural

Esta fase acrescenta uma apresentação 3D temporária e deliberadamente simples às unidades do tabuleiro. Ela não altera economia, cartas, atributos, combate, targeting, merge, facções nem a posição lógica 2D. As cartas da mão continuam 2D; somente a representação dos personagens no mundo muda no mapa de protótipo.

Os três modos de representação continuam separados:

| Modo | Uso nesta fase |
| --- | --- |
| `Legacy2D` | Implementado e preservado no mapa `/Game/Core/L_Board2D` |
| `PrototypePrimitive3D` | Implementado no mapa `/Game/Core/L_Board25D_Prototype` |
| `FinalCharacter3D` | Declarado para evolução futura, mas **não implementado** |

`UNSVisualRepresentationSubsystem::ResolveRepresentationModeForMap` faz o roteamento. Um nome de mapa que contenha `L_Board25D_Prototype` solicita `PrototypePrimitive3D`; os demais mapas, inclusive `L_Board2D`, usam `Legacy2D`. Uma troca de modo é rejeitada depois que a primeira apresentação é registrada, evitando misturar tecnologias durante a mesma execução. Um pedido para um modo ainda não implementado produz warning e resolve defensivamente para `Legacy2D`.

## Uma entidade, um backend

`ANSBoardUnit` contém os componentes dos dois backends, mas somente o componente correspondente ao modo efetivo é ativado:

- `UNSBoardUnitVisualComponent` cria o widget/sprite apenas em `Legacy2D`;
- `UNSPrototypePrimitiveUnitComponent` cria a hierarquia de primitives apenas em `PrototypePrimitive3D`;
- `UNSBoardHUDWidget` remove e deixa de injetar apresentações Legacy quando o modo efetivo não é `Legacy2D`.

O registro central aceita somente um backend compatível com o modo ativo e uma identidade estável. Ele rejeita uma segunda apresentação com o mesmo `EntityInstanceId`. Atualizações mantêm o GUID já registrado, e `EndPlay` remove o backend do registro. Essa combinação impede sprite e dummy simultâneos e também impede duplicação durante evolução.

O snapshot compartilhado, `FNSUnitPresentationContext`, transporta apenas dados de leitura necessários à apresentação: GUID, `VisualId`, `CardId`, posição, time, facção, tipo, função, nível, formação, vida, escudo, seleção, hover, estado de vida e direção. Não contém componentes visuais nem regras de combate.

## Hierarquia do dummy

`UNSPrototypePrimitiveUnitComponent` é um `USceneComponent` anexado à unidade lógica. Quando habilitado, cria em runtime:

```text
PrototypePrimitiveUnitComponent
├── PrimitiveSelectionIndicator
├── PrimitiveHoverIndicator
├── PrimitiveGroundBase
├── PrimitiveBodyPickProxy          (Cylinder; único bloqueador de Visibility)
├── PrimitiveFactionBand            (Cylinder)
├── PrimitiveRoleAccessoryA         (Cube por padrão)
├── PrimitiveRoleAccessoryB         (Cube por padrão)
├── PrimitiveRoleOrb                (Sphere)
├── PrimitiveIdentityAccessoryA     (Cylinder/Cube/Cone/Sphere)
├── PrimitiveIdentityAccessoryB     (Sphere)
└── PrimitiveWorldUI                (UMG em screen space, sem sprite)
```

As meshes reutilizam `Cylinder`, `Cube`, `Sphere` e `Cone` de `Engine/BasicShapes` e o material-base simples da Engine. O corpo cilíndrico deixa explícito que esta é uma representação funcional de protótipo, não um personagem artístico final. Cores, geometria e escala são reaplicadas quando o perfil ou o estado relevante muda; não são recalculadas por spawn com valores arbitrários.

`PrimitiveWorldUI` apresenta barra de vida, barra de escudo quando aplicável, nível `NVn`, função e feedback numérico breve. Soldados usam um widget compacto para reduzir sobreposição. O flag `-PrimitiveDebugLabels` também mostra o `VisualId` para auditoria, sem deixar o rótulo permanente no jogo normal.

## Profiles data-driven

`UNSPrototypePrimitiveProfileSubsystem` carrega:

```text
Content/Data/Visual/prototype_primitive_profiles.json
```

O JSON centraliza os parâmetros globais, quatro paletas e seis estilos de função. Gameplay e catálogo não dependem desse arquivo; o subsistema apenas consome a definição existente da carta/unidade e produz `FNSPrototypePrimitiveVisualProfile` com:

```text
VisualId
ProfileId
FactionId
Role / RoleAccessory
IdentityAccessory / VariantIndex
PrimaryColor / SecondaryColor / AccentColor
BodyScale / AccessoryScale
bSoldier / bFallback
```

Parâmetros globais atuais:

| Parâmetro | Valor |
| --- | ---: |
| `WarriorHeight` | 112 uu |
| `SoldierHeight` | 92 uu |
| Relação Soldier/Warrior | 82,1% |
| `BodyRadius` | 31 uu |
| `BaseRadius` | 42 uu |
| `AccessoryScale` | 1,0 |
| `WorldUIHeight` | 142 uu |

### Paletas de facção

| Facção | `FactionId` | Primary | Secondary | Accent |
| --- | --- | --- | --- | --- |
| Terras do Faraó | `pharaoh` | ouro/areia `(0.82, 0.48, 0.07)` | turquesa `(0.02, 0.48, 0.55)` | ouro claro `(0.98, 0.78, 0.26)` |
| Império do Vapor | `steam` | cobre `(0.56, 0.23, 0.08)` | aço `(0.32, 0.39, 0.44)` | laranja industrial `(1.00, 0.35, 0.04)` |
| Távola | `round_table` | prata/aço `(0.62, 0.70, 0.78)` | azul heráldico `(0.04, 0.18, 0.55)` | azul claro `(0.24, 0.58, 1.00)` |
| Família dos Ratos | `powerful_family` | verde oliva `(0.28, 0.34, 0.08)` | marrom `(0.27, 0.13, 0.05)` | ferrugem `(0.76, 0.22, 0.05)` |

A facção colore corpo, faixa e detalhes. O time não substitui essa identidade: aliado/inimigo é indicado pela base no chão.

### Funções e silhueta

As funções são lidas dos papéis reais do catálogo (`PrimaryRole`, com compatibilidade para o `CombatRole` legado):

| Função | Acessório | Leitura geométrica |
| --- | --- | --- |
| `Tank` | `Shield` | corpo mais largo e um escudo lateral |
| `Duelist` | `ShortBlade` | corpo normal e uma lâmina curta |
| `Assassin` | `TwinBlades` | corpo mais estreito e duas lâminas separadas |
| `Support` | `StaffOrb` | cajado vertical com uma orb |
| `Marksman` | `LongWeapon` | arma longa com marcador frontal |
| `Soldier` | `SoldierSpear` | corpo menor e uma lança |

O perfil não tenta construir anatomia humana. Cada papel usa somente as peças necessárias para uma silhueta legível e logicamente possível.

### Identidade determinística do personagem

Não existe escolha aleatória por spawn nem um `switch` por `UnitId`. Para Guerreiros, as cartas da mesma facção e função são ordenadas lexicalmente pelo `VisualId`; a posição estável nessa lista seleciona um dos cinco acessórios secundários:

```text
TopDisc, TopSphere, TopCone, FrontCube, TwinPins
```

Assim, personagens da mesma função continuam distinguíveis e resolvem a mesma aparência em todas as execuções. O resolver genérico e os Soldados usam um hash estável do `VisualId` como variante determinística. `ProfileId` combina facção, função e variante.

## Soldados e formação organizada

Cada Soldado lógico continua com sua própria entidade e apresentação. A Fase 3 não reduz nem altera sua quantidade de gameplay. A altura de 92 uu mantém leitura próxima à do Guerreiro (112 uu) sem retornar a miniaturas microscópicas.

`ResolveSoldierFormationOffset` distribui os membros em torno do centro da célula:

- 1: centro;
- 2: linha de dois;
- 3: triângulo;
- 4: grade 2 × 2;
- 5: duas unidades na primeira linha e três na segunda;
- 6 a 9: grade de até 3 × 3 com passo de 0,30 célula nos dois eixos. Isso cobre toda a progressão configurada da Base (5–9 Soldados), mantém as bases físicas separadas e limita os centros a ±0,30 célula.

A posição visual não substitui movimento autoritativo. Para o Soldado, o backend parte de `VisualPosition`, remove somente o offset circular antigo de gameplay (`GameplayFormationOffset`) e adiciona o offset organizado. Deslocamentos, avanço, recuo, push e pull continuam vindo do estado lógico existente.

## Board → World e orientação

Toda projeção continua centralizada. O backend pede `ANSBoardArenaActor::MapBoardToWorld`; se a arena ainda não estiver disponível, usa `FNSBoardSpaceMapper::BoardToWorld` com a configuração oficial do protótipo 2.5D. Não há uma segunda fórmula de tabuleiro dentro do dummy.

O estado lógico 2D permanece autoritativo. Quando `BoardPosition` muda, o ator visual é reposicionado pela mesma projeção. A direção começa coerente com o time e pode seguir a coluna do alvo ou o evento `FacingChanged`; não existe sistema de locomotion, root motion ou animação esquelética nesta fase.

## Seleção, hover, clique e inspeção

O corpo é o único componente com collision de consulta. Ele ignora todos os canais, exceto `Visibility`, e recebe a tag `PrototypePrimitiveUnitPickProxy`. Acessórios, bases, rings e World UI não interferem no picking.

A ordem de input é:

```text
posição de tela
→ trace direto no BodyPickProxy
→ ANSBoardUnit / SourceCardInstanceId
→ seleção e inspeção existentes
→ se não houver dummy: fallback para HitTestBoardCell
```

Portanto, clicar diretamente no dummy tem prioridade. Clicar no chão continua usando o fluxo de célula do Board. O sistema não deduz identidade por textura ou posição aproximada: a seleção emite `EntitySelected` com o GUID real da unidade, e o painel de inspeção continua resolvendo a própria entidade de gameplay.

Seleção e hover usam discos distintos no chão. O ring de seleção permanece visível enquanto a unidade é selecionada; o ring menor de hover aparece apenas quando não há seleção. A base amigável/inimiga não altera a paleta da facção.

## Eventos e lifecycle

O `UNSVisualEffectSubsystem` entrega eventos ao backend registrado pelo `EntityInstanceId`, com compatibilidade defensiva para eventos antigos sem GUID. O backend primitivo implementa feedback mínimo:

| Evento | Resposta do protótipo |
| --- | --- |
| `DamageReceived` | flash vermelho e valor negativo temporário |
| `Healed` / `ShieldGained` | flash verde e valor positivo temporário |
| `AttackStarted` | pulso curto no acessório principal |
| `FacingChanged` | atualização de direção |
| `EntitySelected` | sincronização do indicador |
| `Evolved` | resolução e atualização da apresentação no mesmo backend |
| `Died` | ocultação de todas as peças/UI e desativação da collision |

Os outros tipos continuam roteáveis pelo contrato central, mas não recebem VFX artístico específico nesta fase.

Lifecycle real:

1. `InitializeUnit` define identidade, estado e posição; o backend resolve o perfil e registra o mesmo `SourceCardInstanceId` usado pelo gameplay.
2. Mudanças de posição, vida, escudo, seleção, nível e facing sincronizam o contexto existente.
3. Na morte, o ator pode continuar reciclável pelo loop da partida, mas sua apresentação inteira fica invisível e sem picking; não há corpo, barra ou acessório fantasma.
4. `ResetForPreparation` revive a mesma entidade reciclada, que volta a ser apresentada pelo estado autoritativo.
5. Evolução/merge atualiza nível e geometria/UI no mesmo ator e GUID; o registro de unicidade impede um segundo dummy para a entidade.
6. Venda, unload ou destruição executa `EndPlay`, limpa timers e remove a apresentação do registro, eliminando delegates/backends órfãos.

## Fallback e auditoria do roster

Qualquer combinação com configuração, facção, função ou `VisualId` inválido resolve um fallback explícito:

```text
Body: cinza neutro
Secondary: quase preto
Accent: magenta
ProfileId: MISSING_PROFILE
```

O warning `PROTOTYPE_PRIMITIVE_MISSING_PROFILE` é emitido uma vez por `VisualId`, evitando tanto erro silencioso quanto spam por frame.

`UNSPrototypePrimitiveProfileSubsystem::RunCatalogAudit` percorre os Guerreiros V2 ativos das quatro facções e acrescenta um Soldado-base por facção. Desde o fechamento da Fase 6D-4, o contrato atual da auditoria é **40 Guerreiros + 4 Soldados**, exatamente `10/10/10/10`; o contrato anterior de 60 pertence apenas à fotografia histórica da Fase 3. Cada entidade produz uma linha contendo:

```text
UnitId | VisualId | FactionId | Role | ProfileId | Status
```

Os estados possíveis são `OK`, `MISSING_PROFILE`, `INVALID_ROLE` e `INVALID_FACTION`. `WriteCatalogAudit` grava o resultado em:

```text
TestLogs/Rework25D/Phase3/PrimitiveProfileAudit.md
```

## HUD e Standings

No layout fullscreen, `ArenaBox` continua ocupando todo o viewport. `StandingsBox` voltou para a safe area esquerda como overlay; ele não cria uma coluna de layout nem reduz o mundo. Sinergias permanecem na direita, e os painéis de contexto/inspeção respeitam a área ocupada pela lista.

## Modos de execução e testes

Os comandos abaixo documentam as entradas da Fase 3. Eles não constituem, por si só, evidência de sucesso:

| Flag | Mapa | Objetivo |
| --- | --- | --- |
| `-Phase3PrimitivePresentationTest` (alias `-Phase3PrimitiveTest`) | `L_Board25D_Prototype` | profiles, quatro facções, papéis, variantes, formação, mapper, backend único, seleção/hover, update, evolução, morte, cleanup e auditoria |
| `-Phase3LegacyRegressionTest` | `L_Board2D` | roteamento Legacy, backend único, evento único e cleanup sem habilitar primitives |
| `-Phase3VisualAudit` | `L_Board25D_Prototype` | galeria/capturas runtime das facções e fixtures visuais da fase |
| `-PrimitiveDebugLabels` | `L_Board25D_Prototype` | exibir `VisualId` sobre os dummies durante diagnóstico |

Exemplo de teste estrutural (Editor standalone, sem afirmar resultado):

```powershell
UnrealEditor-Cmd.exe MeuProjeto.uproject /Game/Core/L_Board25D_Prototype `
  -game -unattended -NoSplash -NoSound -RenderOffscreen `
  -Phase3PrimitivePresentationTest -stdout -FullStdOutLogOutput
```

Exemplo de regressão Legacy:

```powershell
UnrealEditor-Cmd.exe MeuProjeto.uproject /Game/Core/L_Board2D `
  -game -unattended -NoSplash -NoSound -RenderOffscreen `
  -Phase3LegacyRegressionTest -stdout -FullStdOutLogOutput
```

Build completa prevista pela fase:

```powershell
Build.bat MeuProjetoEditor Win64 Development `
  D:\NexStudio\projetos\prototipo2d\MeuProjeto\MeuProjeto.uproject `
  -WaitMutex -NoUBA -MaxParallelActions=1
```

## Contrato da galeria e das evidências

A galeria de debug deve exercitar as quatro famílias de dummies e as situações funcionais sem modificar o catálogo. As capturas finais pertencem a:

```text
TestLogs/Rework25D/Phase3/
├── 01_Farao_Primitives.png
├── 02_Vapor_Primitives.png
├── 03_Tavola_Primitives.png
├── 04_Ratos_Primitives.png
├── 05_SoldierFormation.png
├── 06_MixedRoles.png
├── 07_Preparation.png
├── 08_Combat.png
├── 09_SelectedUnit.png
├── 10_Inspection.png
├── 11_Standings_Left.png
└── PrimitiveProfileAudit.md
```

Os logs finais devem registrar separadamente build, teste primitivo, regressão Legacy e execução/captura visual. Esta documentação não marca esses artefatos como aprovados: exit codes, hash da DLL, marcadores de teste e inspeção visual das imagens devem ser preenchidos pelo relatório final a partir das execuções reais.

Na inspeção das capturas, validar explicitamente:

- quatro paletas reconhecíveis e funções distinguíveis sem depender de nomes;
- diferença coerente entre Guerreiro e Soldado;
- formação organizada e limitada à célula;
- ausência de sprite Legacy duplicado atrás dos dummies;
- vida, nível, time, seleção, hover e inspeção legíveis;
- morte/merge sem visual órfão ou duplicado;
- Standings à esquerda como overlay e arena ainda fullscreen.

## Substituição futura por FinalCharacter3D

`FinalCharacter3D` deve futuramente implementar o mesmo `INSUnitPresentationBackend`, consumir `FNSUnitPresentationContext`, registrar-se pelo mesmo GUID e usar o mesmo mapper e barramento de eventos. A troca poderá então ocorrer no roteamento de representação, sem alterar `VisualId`, unidade de gameplay, Board lógico ou regras de combate.

Esta fase não importa FBX, não cria Skeletal Mesh, skeleton, Animation Blueprint, root motion nem humanoides. As primitives permanecem uma camada substituível e isolada até uma fase futura aprovar e implementar o backend final.
