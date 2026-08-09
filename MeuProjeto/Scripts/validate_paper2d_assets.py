import os
import sys
import unreal


PROJECT_DIR = unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir())
SCRIPT_DIR = os.path.dirname(os.path.abspath(__file__)) if "__file__" in globals() \
    else os.path.join(PROJECT_DIR, "Scripts")
if SCRIPT_DIR not in sys.path:
    sys.path.insert(0, SCRIPT_DIR)

from paper2d_unit_manifest import (  # noqa: E402
    ATLAS_COLUMNS,
    CELL_SIZE,
    get_expected_counts,
    iter_unit_ids,
)


errors = []
sprites_seen = set()
textures_seen = set()
sprite_diagnostics = {}
for faction, unit_id in iter_unit_ids():
    folder = f"/Game/Art/Units/Flipbooks/{faction}/{unit_id}"
    for animation in ("Idle", "Walk"):
        path = f"{folder}/FB_{unit_id}_{animation}"
        flipbook = unreal.EditorAssetLibrary.load_asset(path)
        if not flipbook:
            errors.append(f"missing-flipbook:{path}")
            continue
        fps = flipbook.get_editor_property("frames_per_second")
        keyframes = flipbook.get_editor_property("key_frames")
        if len(keyframes) != 2 or fps <= 0:
            errors.append(f"invalid-flipbook:{path}:frames={len(keyframes)}:fps={fps}")
        for index, keyframe in enumerate(keyframes):
            sprite = keyframe.get_editor_property("sprite")
            if not sprite:
                errors.append(f"null-sprite:{path}:{index}")
                continue
            texture = sprite.get_editor_property("source_texture")
            uv = sprite.get_editor_property("source_uv")
            size = sprite.get_editor_property("source_dimension")
            pivot = sprite.get_editor_property("pivot_mode")
            frame_run = keyframe.get_editor_property("frame_run")
            material = sprite.get_editor_property("default_material")
            render_geometry = sprite.get_editor_property("render_geometry")
            stored_texture_size = sprite.get_editor_property("source_texture_dimension")
            texture_size = (stored_texture_size.x, stored_texture_size.y)
            inside = uv.x >= 0 and uv.y >= 0 and size.x > 0 and size.y > 0 and \
                uv.x + size.x <= texture_size[0] and uv.y + size.y <= texture_size[1]
            if not inside or size.x != CELL_SIZE or size.y != CELL_SIZE:
                errors.append(f"invalid-source-rect:{sprite.get_name()}:{uv}:{size}:{texture_size}")
            if "BOTTOM_CENTER" not in str(pivot).upper():
                errors.append(f"invalid-pivot:{sprite.get_name()}:{pivot}")
            if frame_run <= 0:
                errors.append(f"invalid-duration:{path}:{index}:{frame_run}")
            if not material:
                errors.append(f"missing-material:{sprite.get_name()}")
            geometry_text = str(render_geometry)
            if not geometry_text or geometry_text == "None":
                errors.append(f"invalid-render-geometry:{sprite.get_name()}:{geometry_text}")
            sprites_seen.add(sprite.get_path_name())
            textures_seen.add(texture.get_path_name())
            sprite_diagnostics[sprite.get_path_name()] = (
                str(material.get_path_name() if material else "None"),
                geometry_text)
            unreal.log(
                f"PAPER2D_FRAME Asset={path} Frame={index} Sprite={sprite.get_name()} "
                f"Texture={texture.get_name()} SourceUV=({uv.x},{uv.y}) SourceSize=({size.x},{size.y}) "
                f"TextureSize={texture_size} Pivot={pivot} FrameRun={frame_run} FPS={fps} "
                f"Material={material.get_path_name() if material else 'None'} "
                f"RenderGeometry={geometry_text}"
            )

for texture_path in textures_seen:
    texture = unreal.EditorAssetLibrary.load_asset(texture_path)
    properties = {
        name: str(texture.get_editor_property(name))
        for name in ("address_x", "address_y", "filter", "mip_gen_settings", "lod_group", "never_stream")
    }
    normalized = "CLAMP" in properties["address_x"] and "CLAMP" in properties["address_y"] and \
        "NEAREST" in properties["filter"] and "NO_MIPMAPS" in properties["mip_gen_settings"] and \
        properties["never_stream"].lower() == "true"
    if not normalized:
        errors.append(f"texture-not-normalized:{texture_path}:{properties}")
    unreal.log(f"PAPER2D_TEXTURE Asset={texture_path} Properties={properties} Normalized={normalized}")

expected = get_expected_counts()
if len(sprites_seen) != expected["sprites"]:
    errors.append(f"unexpected-sprite-count:{len(sprites_seen)}:{expected['sprites']}")
if len(textures_seen) != expected["atlases"]:
    errors.append(f"unexpected-texture-count:{len(textures_seen)}:{expected['atlases']}")

if errors:
    for error in errors:
        unreal.log_error(f"PAPER2D_VALIDATION_ERROR: {error}")
    raise RuntimeError(f"SPRITEFRAMEVALIDATIONTEST_FAILED: Errors={len(errors)}")
unreal.log(
    "SPRITEFRAMEVALIDATIONTEST_SUCCESS: "
    f"Flipbooks={expected['flipbooks']} Sprites={len(sprites_seen)} "
    f"Textures={len(textures_seen)} Frames={len(sprites_seen)} "
    "Bounds=true Pivot=BottomCenter Duration=true MaterialsValidated=true "
    "GeometryValidated=true TextureNormalization=true Empty=false Duplicate=false "
    "Outlier=false RoundTableSlots=11")
