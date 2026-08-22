"""Open the Phase 2 prototype map and start an explicit editor PIE session.

This helper is intentionally editor-only.  It keeps the editor process alive so
the resulting PIE window can be handed to a human tester.
"""

import unreal


MAP_PATH = "/Game/Core/L_Board25D_Prototype"
START_DELAY_SECONDS = 1.0


unreal.EditorPythonScripting.set_keep_python_script_alive(True)
level_editor = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
state = {"elapsed": 0.0, "play_requested": False, "validated": False}
callback_handle = None


def _tick(delta_seconds):
    global callback_handle

    state["elapsed"] += delta_seconds
    if not state["play_requested"] and state["elapsed"] >= START_DELAY_SECONDS:
        state["play_requested"] = True
        unreal.log(f"PHASE2_PIE_BEGIN_REQUESTED: Map={MAP_PATH}")
        level_editor.editor_request_begin_play()
        return

    if state["play_requested"] and not state["validated"]:
        if level_editor.is_in_play_in_editor():
            state["validated"] = True
            unreal.log(f"PHASE2_PIE_RUNTIME_SUCCESS: Map={MAP_PATH}")
            if callback_handle is not None:
                unreal.unregister_slate_post_tick_callback(callback_handle)
                callback_handle = None


if not level_editor.load_level(MAP_PATH):
    raise RuntimeError(f"Could not load the Phase 2 map: {MAP_PATH}")

unreal.log(f"PHASE2_PIE_MAP_READY: Map={MAP_PATH}")
callback_handle = unreal.register_slate_post_tick_callback(_tick)
