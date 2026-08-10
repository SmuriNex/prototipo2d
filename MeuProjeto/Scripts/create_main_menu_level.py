import unreal

LEVEL_PATH = "/Game/Core/L_MainMenu"
GAME_MODE = "/Script/MeuProjeto.NSMainMenuGameMode"

subsystem = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
if not unreal.EditorAssetLibrary.does_asset_exist(LEVEL_PATH):
    if not subsystem.new_level(LEVEL_PATH):
        raise RuntimeError("Could not create L_MainMenu")
else:
    subsystem.load_level(LEVEL_PATH)

world = unreal.EditorLevelLibrary.get_editor_world()
settings = world.get_world_settings()
menu_mode = unreal.load_class(None, GAME_MODE)
if not menu_mode:
    raise RuntimeError("NSMainMenuGameMode class unavailable; build the Editor target first")
settings.set_editor_property("default_game_mode", menu_mode)
unreal.EditorAssetLibrary.save_loaded_asset(world)
unreal.log("MAIN_MENU_LEVEL_GENERATION_SUCCESS: /Game/Core/L_MainMenu GameMode=NSMainMenuGameMode")

