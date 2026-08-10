# Diagnóstico de artefatos de sprites

## Auditoria semântica global de productization (2026-08-09)

Os testes antigos detectavam recorte, fallback e duplicidade, mas não perda semântica de equipamento. A nova auditoria encontrou dois bloqueios reais apesar de todos os testes legados passarem: o escudo ausente no `Idle1` do soldado Vapor e um fragmento isolado no Estandarte de Camelot.

Ambos foram reproduzidos em `Saved/SpriteAudit/Before`, corrigidos em fontes V4 versionadas e confirmados em `Saved/SpriteAudit/After`. `SpriteSemanticIntegrityTest` percorre 44 identidades/176 frames/16 Campos diretamente nos pixels carregados pelo runtime. O resultado posterior possui 0 bloqueios; quatro partículas de Excalibur continuam como achados não bloqueantes para manter revisão humana explícita.

Data: 2026-08-01

## Reprodução do erro

`-SpriteArtifactReproductionTest` monta simultaneamente 3 Guerreiros das Terras do Faraó, 3 Guerreiros da Era do Vapor, os dois Soldados e 2 Campos por Facção. A cena percorre Spawn, Idle, Walk, múltiplas inversões, Combate, projéteis, área, reposicionamento, evolução, troca temporária de `VisualId`, fallback, destruição/recriação, scouting, ataque no tabuleiro adversário e retorno para casa. `-SpriteArtifactUseLegacyAtlases` carrega somente os fontes V1 preservados e fica desativado no jogo normal.

```powershell
UnrealEditor-Cmd.exe MeuProjeto.uproject /Game/Core/L_Board2D -game -TestDeck=Pharaoh -SpriteArtifactReproductionTest -SpriteArtifactUseLegacyAtlases -SpriteArtifactCapturePhase=Before -unattended -nosplash -NoSound
```

Resultado: código 0 e 13 capturas. No Rifleiro de Pressão aparece à esquerda um pedaço do cano pertencente à pose anterior; pés, escudos e armas de outros frames também ficam visíveis no atlas legado.

## Evidências anteriores

- [Spawn](Screenshots/SpriteArtifacts/SpriteArtifact_Before_Spawn.png)
- [Idle](Screenshots/SpriteArtifacts/SpriteArtifact_Before_Idle.png)
- [Walk](Screenshots/SpriteArtifacts/SpriteArtifact_Before_Walk.png)
- [Facing](Screenshots/SpriteArtifacts/SpriteArtifact_Before_Facing.png)
- [Combat](Screenshots/SpriteArtifacts/SpriteArtifact_Before_Combat.png)
- [Fields](Screenshots/SpriteArtifacts/SpriteArtifact_Before_Fields.png)
- [VisualId/fallback](Screenshots/SpriteArtifacts/SpriteArtifact_Before_VisualSwap.png)
- [Recriação](Screenshots/SpriteArtifacts/SpriteArtifact_Before_Recreated.png)
- [Scouting](Screenshots/SpriteArtifacts/SpriteArtifact_Before_BoardSwitch.png)
- [Ataque](Screenshots/SpriteArtifacts/SpriteArtifact_Before_AttackBoard.png)
- [Retorno](Screenshots/SpriteArtifacts/SpriteArtifact_Before_ReturnHome.png)
- Log: `MeuProjeto/TestLogs/SpriteArtifacts/Final_SpriteArtifact_Before.log`

O teste anterior `python Scripts/validate_sprite_frames.py -SpriteFrameValidationTest --phase Antes` encerrou intencionalmente com código 31: 49 violações em 48 frames de unidade e 8 Campos.

## Causa encontrada

- Os atlas V1 foram divididos em células 256×256, mas a arte atravessava as divisões horizontais e verticais.
- O primeiro frame do Rifleiro ocupa X 55–276, embora a célula termine em X 256. Os 20 px excedentes entram na pose seguinte.
- Pés, capacetes, armas e escudos de outras poses repetiam o problema.
- A Estátua Guardiã invadia 6 px da célula anterior; o Canhão Ferroviário, 31 px.
- Cada entidade tinha exatamente 1 componente visual e 1 visível, sem child actors ou material UV customizado.
- `Clamp` e meio texel não removem pixels que já pertencem ao source rect. Mipmaps/bilinear ampliavam o risco, mas não eram a causa primária.
- O pool não era a causa: lifetime/origem/destino foram registrados e o estresse terminou sem resíduo.

## Correção aplicada

- `repack_unit_atlases.py` encontra os componentes conexos completos no RGBA e isola cada pose.
- Unidades: atlas 4×6, células 320×320, padding mínimo 24 px.
- Campos: atlas 4×2, células 416×512, padding mínimo 24 px.
- Os 48 PaperSprites e 24 PaperFlipbooks foram atualizados no lugar, preservando referências.
- `ValidateAndNormalizeSpriteAsset` centraliza `Clamp`, `Nearest`, `NoMipmaps`, `Pixels2D`, `NeverStream` e dimensão válida.
- O brush continua `NoTile` com inset seguro. Não existe ajuste isolado por unidade.
- Materiais transparentes padrão Slate/Paper2D foram mantidos. O visual não aplica dano.
- Pool fixo de 64 slots, componentes e limpeza foram auditados, sem duplicação.

## Modo de diagnóstico

`-SpriteArtifactDebug` é desligado por padrão. Exibe entidade, VisualId, textura, sprite/flipbook ou região UMG, frame, source rect, tamanho, pivot, escala, direção, material, componentes visíveis, filhos e origens/lifetime dos efeitos. F1–F7 alternam corpo, projéteis, efeitos, barras e ícones; sombra e arma são registradas explicitamente como `EmbeddedInBody=true`, pois o PNG achatado não oferece componentes independentes que possam ser escondidos sem falsificar o diagnóstico. Captura: [Debug Idle](Screenshots/SpriteArtifacts/Debug_Idle.png).

## Comparação antes/depois

| Área | Antes | Depois |
|---|---|---|
| Guerreiros | partes de poses vizinhas separadas | 24 poses por Facção isoladas |
| Soldados | pés/capacetes podiam cruzar células | formação compartilhada preservada; sprites íntegros |
| Campos | Anúbis e Canhão invadiam vizinhos | 8 Campos com padding real |
| Efeitos | suspeita de resíduo | origens/destinos e lifetime auditados; zero resíduo |
| Facing | Scale X negativo evidenciava o fragmento | apenas o personagem completo é espelhado |
| Combate | artefato variava por frame/direção | ataque, hit, death e projéteis intactos |
| Scouting | troca de tabuleiro era suspeita possível | mesmo atlas normalizado em todos os tabuleiros |

## Testes posteriores

Build `MeuProjetoEditor Win64 Development`: sucesso. Todos os comandos seguintes saíram com código 0:

- `-SpriteArtifactReproductionTest`: 13 capturas, 3+3 Guerreiros, 2 Soldados, 2 Campos por Facção e todas as transições descritas acima.
- `-SpriteFrameValidationTest`: runtime com 22 visuais/88 frames de unidades + 8 Campos, todos com células úteis de pelo menos 64×64; atlas importado 32×32 é rejeitado e o PNG-fonte 320×320 é usado. Tudo com 0 erros.
- `-SpriteFacingTest`: alvo, deslocamento, dead zone, espelho do corpo e retorno à direita.
- `-WalkAnimationTest`: 22 unidades e ciclo Idle/Walk/Idle.
- `-AttackVisualTest`: 11 perfis, projétil, impacto atrasado, crítico/cura e sem dano duplicado.
- `-FieldVfxTest`: 8 Campos e ativações reais.
- `-SpriteArtifactStressTest`: 26 atores, 344 emissões, 2,4 s de múltiplos frames, ataques, projéteis, buff, debuff, facing e scouting; capacidade/pico 64, 298 reciclagens e zero resíduo.
- `-EntityInspectionTest`: unidade/Campo, atributos e buffs; `EscapeClose=true`, `ClickOutsideClose=true` e o clique vazio continua disponível para outras interações.

Logs finais: `MeuProjeto/TestLogs/SpriteArtifacts/Final_*.log`.

## Evidências posteriores

- [Spawn](Screenshots/SpriteArtifacts/SpriteArtifact_After_Spawn.png)
- [Idle](Screenshots/SpriteArtifacts/SpriteArtifact_After_Idle.png)
- [Walk](Screenshots/SpriteArtifacts/SpriteArtifact_After_Walk.png)
- [Facing](Screenshots/SpriteArtifacts/SpriteArtifact_After_Facing.png)
- [Combat](Screenshots/SpriteArtifacts/SpriteArtifact_After_Combat.png)
- [Fields](Screenshots/SpriteArtifacts/SpriteArtifact_After_Fields.png)
- [VisualId/fallback](Screenshots/SpriteArtifacts/SpriteArtifact_After_VisualSwap.png)
- [Recriação](Screenshots/SpriteArtifacts/SpriteArtifact_After_Recreated.png)
- [Scouting](Screenshots/SpriteArtifacts/SpriteArtifact_After_BoardSwitch.png)
- [Ataque](Screenshots/SpriteArtifacts/SpriteArtifact_After_AttackBoard.png)
- [Retorno](Screenshots/SpriteArtifacts/SpriteArtifact_After_ReturnHome.png)

## Como testar manualmente

1. Abra `L_Board2D`, escolha uma Facção e observe Idle/Walk de Rifleiro, Soldados e armas largas.
2. Inicie combate, aguarde inversões de direção e ataques/hits.
3. Volte à preparação e confirme que unidades do jogador olham à direita.
4. Posicione, reposicione e evolua unidades/Campos; alterne o tabuleiro observado.
5. Para diagnóstico, inicie com `-SpriteArtifactDebug`, selecione uma unidade e use F1–F7.

## Problemas restantes

Nenhum artefato residual de sprite, Campo, projétil, pooling ou componente foi reproduzido. Sombra e arma continuam embutidas no sprite 2D; o debug informa essa condição em vez de sugerir componentes inexistentes.
