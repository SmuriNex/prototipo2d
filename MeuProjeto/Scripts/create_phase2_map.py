import unreal


MAP_PATH = "/Game/Core/L_Board25D_Prototype"
GAME_MODE = "/Script/MeuProjeto.NSBoardGameMode"

level_editor = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
if unreal.EditorAssetLibrary.does_asset_exist(MAP_PATH):
    if not level_editor.load_level(MAP_PATH):
        raise RuntimeError(f"Nao foi possivel carregar {MAP_PATH}")
    unreal.log(f"PHASE2_MAP_ALREADY_EXISTS: {MAP_PATH}")
else:
    if not level_editor.new_level(MAP_PATH):
        raise RuntimeError(f"Nao foi possivel criar {MAP_PATH}")
    unreal.log(f"PHASE2_MAP_CREATED: {MAP_PATH}")

world = unreal.EditorLevelLibrary.get_editor_world()
settings = world.get_world_settings()
board_mode = unreal.load_class(None, GAME_MODE)
if not board_mode:
    raise RuntimeError("NSBoardGameMode indisponivel; compile o Editor target primeiro")
settings.set_editor_property("default_game_mode", board_mode)
unreal.EditorAssetLibrary.save_loaded_asset(world)
if not unreal.EditorAssetLibrary.does_asset_exist(MAP_PATH):
    raise RuntimeError(f"O pacote do mapa nao foi salvo: {MAP_PATH}")
unreal.log(
    "PHASE2_MAP_GENERATION_SUCCESS: "
    "/Game/Core/L_Board25D_Prototype GameMode=NSBoardGameMode LegacyPreserved=/Game/Core/L_Board2D"
)
