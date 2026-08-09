import os
import sys
import unreal


PROJECT_DIR = unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir())
SOURCE_ROOT = os.path.join(PROJECT_DIR, "Content", "Art", "Units")
ASSET_ROOT = "/Game/Art/Units/Flipbooks"

SCRIPT_DIR = os.path.dirname(os.path.abspath(__file__)) if "__file__" in globals() \
    else os.path.join(PROJECT_DIR, "Scripts")
if SCRIPT_DIR not in sys.path:
    sys.path.insert(0, SCRIPT_DIR)

from paper2d_unit_manifest import (  # noqa: E402
    ATLAS_COLUMNS,
    CELL_SIZE,
    UNIT_ATLASES,
    get_expected_counts,
)


def import_texture(asset_tools, source_file, folder, texture_name):
    if not os.path.isfile(source_file):
        raise RuntimeError(f"Atlas PNG ausente: {source_file}")
    asset_path = f"{ASSET_ROOT}/{folder}/Textures/{texture_name}"
    texture = unreal.EditorAssetLibrary.load_asset(asset_path) \
        if unreal.EditorAssetLibrary.does_asset_exist(asset_path) else None
    if texture:
        unreal.log(f"PAPER2D_TEXTURE_REUSED: {asset_path}")
    else:
        task = unreal.AssetImportTask()
        task.set_editor_property("filename", source_file)
        task.set_editor_property("destination_path", f"{ASSET_ROOT}/{folder}/Textures")
        task.set_editor_property("destination_name", texture_name)
        task.set_editor_property("automated", True)
        # O atlas e versionado. Uma versao ja importada e reutilizada acima;
        # este caminho so cria o asset quando ele ainda nao existe.
        task.set_editor_property("replace_existing", False)
        task.set_editor_property("save", True)
        asset_tools.import_asset_tasks([task])
        objects = task.get_objects()
        if not objects:
            raise RuntimeError(f"Falha ao importar atlas: {source_file}")
        texture = objects[0]
    texture.set_editor_property("srgb", True)
    texture.set_editor_property("never_stream", True)
    # Atlas 2D: sem mips (que misturam celulas), sem wrap e com amostragem estavel.
    for property_name, value in (
        ("address_x", unreal.TextureAddress.TA_CLAMP),
        ("address_y", unreal.TextureAddress.TA_CLAMP),
        ("filter", unreal.TextureFilter.TF_NEAREST),
        ("mip_gen_settings", unreal.TextureMipGenSettings.TMGS_NO_MIPMAPS),
        ("lod_group", unreal.TextureGroup.TEXTUREGROUP_PIXELS2D),
    ):
        try:
            texture.set_editor_property(property_name, value)
        except Exception as error:
            unreal.log_warning(f"SPRITE_NORMALIZE_PROPERTY_WARNING: {property_name}: {error}")
    unreal.EditorAssetLibrary.save_loaded_asset(texture, only_if_is_dirty=False)
    return texture


def create_sprite(asset_tools, texture, package_path, asset_name, x, y, width, height):
    full_path = f"{package_path}/{asset_name}"
    sprite = unreal.EditorAssetLibrary.load_asset(full_path) \
        if unreal.EditorAssetLibrary.does_asset_exist(full_path) else None
    if not sprite:
        sprite = asset_tools.create_asset(asset_name, package_path,
                                          unreal.PaperSprite, unreal.PaperSpriteFactory())
    if not sprite:
        raise RuntimeError(f"Falha ao criar sprite: {full_path}")
    sprite.set_editor_property("source_texture", texture)
    sprite.set_editor_property("source_uv", unreal.Vector2D(float(x), float(y)))
    sprite.set_editor_property("source_dimension", unreal.Vector2D(float(width), float(height)))
    sprite.set_editor_property("source_texture_dimension",
                               unreal.Vector2D(float(texture.blueprint_get_size_x()),
                                              float(texture.blueprint_get_size_y())))
    sprite.set_editor_property("pixels_per_unreal_unit", 1.0)
    sprite.set_editor_property("pivot_mode", unreal.SpritePivotMode.BOTTOM_CENTER)
    unreal.EditorAssetLibrary.save_loaded_asset(sprite, only_if_is_dirty=False)
    return sprite


def create_flipbook(asset_tools, package_path, asset_name, sprites, fps):
    full_path = f"{package_path}/{asset_name}"
    flipbook = unreal.EditorAssetLibrary.load_asset(full_path) \
        if unreal.EditorAssetLibrary.does_asset_exist(full_path) else None
    if not flipbook:
        flipbook = asset_tools.create_asset(asset_name, package_path,
                                            unreal.PaperFlipbook, unreal.PaperFlipbookFactory())
    if not flipbook:
        raise RuntimeError(f"Falha ao criar flipbook: {full_path}")
    frames = []
    for sprite in sprites:
        frame = unreal.PaperFlipbookKeyFrame()
        frame.set_editor_property("sprite", sprite)
        frame.set_editor_property("frame_run", 1)
        frames.append(frame)
    flipbook.set_editor_property("frames_per_second", fps)
    flipbook.set_editor_property("key_frames", frames)
    unreal.EditorAssetLibrary.save_loaded_asset(flipbook, only_if_is_dirty=False)
    return flipbook


def main():
    asset_tools = unreal.AssetToolsHelpers.get_asset_tools()
    created_sprites = 0
    created_flipbooks = 0
    for data in UNIT_ATLASES:
        folder = data["folder"]
        source_file = os.path.join(SOURCE_ROOT, *data["source_relative"])
        texture = import_texture(asset_tools, source_file, folder, data["texture_name"])
        texture_width = texture.blueprint_get_size_x()
        texture_height = texture.blueprint_get_size_y()
        expected_width = ATLAS_COLUMNS * CELL_SIZE
        expected_height = CELL_SIZE * len(data["units"])
        if texture_width != expected_width or texture_height != expected_height:
            raise RuntimeError(
                f"Atlas isolado invalido {data['key']}: {texture_width}x{texture_height}; "
                f"esperado {expected_width}x{expected_height}")
        column_edges = [index * CELL_SIZE for index in range(ATLAS_COLUMNS + 1)]
        row_edges = [index * CELL_SIZE for index in range(len(data["units"]) + 1)]
        for row, unit_id in enumerate(data["units"]):
            package_path = f"{ASSET_ROOT}/{folder}/{unit_id}"
            sprites = []
            for column, state_frame in enumerate(("Idle_0", "Idle_1", "Walk_0", "Walk_1")):
                sprite = create_sprite(
                    asset_tools,
                    texture,
                    package_path,
                    f"S_{unit_id}_{state_frame}",
                    column_edges[column],
                    row_edges[row],
                    column_edges[column + 1] - column_edges[column],
                    row_edges[row + 1] - row_edges[row],
                )
                sprites.append(sprite)
                created_sprites += 1
            create_flipbook(asset_tools, package_path, f"FB_{unit_id}_Idle",
                            sprites[0:2], data["idle_fps"])
            create_flipbook(asset_tools, package_path, f"FB_{unit_id}_Walk",
                            sprites[2:4], data["walk_fps"])
            created_flipbooks += 2
    unreal.EditorAssetLibrary.save_directory(ASSET_ROOT, only_if_is_dirty=False, recursive=True)
    expected = get_expected_counts()
    if created_sprites != expected["sprites"] or created_flipbooks != expected["flipbooks"]:
        raise RuntimeError(
            f"Contagem Paper2D inesperada: Sprites={created_sprites}/{expected['sprites']} "
            f"Flipbooks={created_flipbooks}/{expected['flipbooks']}")
    unreal.log(
        "PAPER2D_FLIPBOOK_GENERATION_SUCCESS: "
        f"Atlases={expected['atlases']} Sprites={created_sprites} "
        f"Flipbooks={created_flipbooks} Units={expected['units']} "
        "RoundTableSlots=11")


if __name__ == "__main__":
    main()
