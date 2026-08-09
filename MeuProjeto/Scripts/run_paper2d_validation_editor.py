"""Valida os assets Paper2D numa instancia isolada e encerra apenas ela."""

import os
import runpy

import unreal


PROJECT_DIR = unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir())
VALIDATOR = os.path.join(PROJECT_DIR, "Scripts", "validate_paper2d_assets.py")

try:
    runpy.run_path(VALIDATOR, run_name="__main__")
    unreal.log("PAPER2D_VALIDATION_EDITOR_BATCH_SUCCESS: AutoExit=true")
finally:
    unreal.SystemLibrary.quit_editor()
