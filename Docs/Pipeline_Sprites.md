# Pipeline de sprites

## Pipeline vigente de productization (2026-08-09)

O manifesto canônico é `MeuProjeto/Scripts/paper2d_unit_manifest.py`: 8 atlases, 44 identidades, 176 sprites e 88 flipbooks. Alterações aprovadas criam um novo nome `StyleLocked_VN`; nunca sobrescrevem o PNG anterior.

1. Gere folhas e métricas sem alterar arte: `python MeuProjeto/Scripts/audit_sprite_semantics.py --phase Before`.
2. Revise área alfa, bounding box, centroide, componentes conexos, histograma e silhueta espacial.
3. Corrija somente achados aprovados em uma versão nova. Partículas intencionais permanecem sob revisão humana.
4. Rode `UnrealEditor.exe MeuProjeto.uproject -ExecutePythonScript=MeuProjeto/Scripts/run_paper2d_generation_editor.py -RenderOffscreen -unattended`.
5. Valide com `run_paper2d_validation_editor.py` e gere `--phase After`.
6. Execute os testes Semantic, RuntimeConsistency, FieldSemantic, ContactSheet, FrameValidation e ArtifactStress.

Não use o PythonScriptCommandlet para importar PNG no frame zero do UE 5.7; o Interchange exige uma aplicação Slate válida. O wrapper fecha somente sua própria instância isolada.

## Regra central

Nenhum pixel opaco de uma pose pode cruzar a margem segura de sua célula. `Clamp`, inset UV e material não substituem padding físico.

## Geração e importação

1. Preserve o atlas-fonte; não sobrescreva.
2. Rode `python MeuProjeto/Scripts/repack_unit_atlases.py`.
3. O script exige 24 componentes grandes por atlas de unidades e 8 no atlas de Campos.
4. Saída: unidades 320×320; Campos 416×512; padding mínimo 24 px.
5. Importe atualizando os assets no lugar:

```powershell
UnrealEditor-Cmd.exe MeuProjeto.uproject -ExecutePythonScript=MeuProjeto/Scripts/create_unit_flipbooks.py -unattended -nosplash -NoSound
```

## Configuração obrigatória

- Address X/Y: Clamp
- Filter: Nearest
- Mip Gen: NoMipmaps
- LOD Group: Pixels2D
- Never Stream: true
- SRGB: true

`ValidateAndNormalizeSpriteAsset` reaplica essas regras no runtime. O material deve respeitar transparência e UV do brush. O runtime apresenta frames por UImage/Slate; os PaperFlipbooks persistentes continuam como fonte de produção e validação.

## Recorte e pivot

- Source rect positivo, dentro da textura.
- Pivot PaperSprite: BottomCenter; pivot UMG: `(0.5, 0.72)`.
- Espelhamento somente no corpo, nunca em barras/textos/ícones.
- Exatamente um `UNSBoardUnitVisualComponent` visível por entidade.

## Validação obrigatória

```powershell
python MeuProjeto/Scripts/validate_sprite_frames.py -SpriteFrameValidationTest --phase Depois
UnrealEditor-Cmd.exe MeuProjeto.uproject -ExecutePythonScript=MeuProjeto/Scripts/validate_paper2d_assets.py -SpriteFrameValidationTest -unattended
```

Critérios: nenhum frame vazio/duplicado, margem mínima, recortes dentro do atlas, 48 sprites, 24 flipbooks, dois frames por estado, FPS positivo, pivot e texturas normalizadas.

O executável também possui `-SpriteFrameValidationTest`. Ele percorre todos os 22 `VisualId`, 88 regiões de Idle/Walk e os 8 Campos carregados pelo catálogo, registrando textura, tamanho, UV, pivot lógico, filtro, mip, address, streaming, duração, duplicidade e fallback. Atlas importado inválido (por exemplo 32×32) é rejeitado em favor do PNG-fonte com células 320×320. A auditoria de assets verifica adicionalmente padding físico, material e geometria editorial Paper2D.

Finalize com `SpriteArtifactReproductionTest`, `SpriteFacingTest`, `WalkAnimationTest`, `AttackVisualTest`, `FieldVfxTest` e `SpriteArtifactStressTest`.

Para os atlas V2 dos dez Guerreiros adicionais, rode também `python MeuProjeto/Scripts/normalize_new_warrior_atlases.py` antes da importação e finalize com `-NewWarriorVisualIntegrityTest`. O critério adicional é 10/10 retratos, animações, flipbooks e perfis de VFX sem fallback, com o pool visual permanecendo fixo em 64 entradas.
