import unreal

MAP_PATH = "/Game/Core/L_Board2D"

level_editor = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
if unreal.EditorAssetLibrary.does_asset_exist(MAP_PATH):
    unreal.log(f"BOARD_2D_MAP_ALREADY_EXISTS: {MAP_PATH}")
else:
    if not level_editor.new_level(MAP_PATH):
        raise RuntimeError(f"Nao foi possivel criar {MAP_PATH}")
    unreal.EditorAssetLibrary.save_asset(MAP_PATH, only_if_is_dirty=False)
    unreal.log(f"BOARD_2D_MAP_CREATED: {MAP_PATH}")
