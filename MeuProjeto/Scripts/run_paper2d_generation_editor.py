"""Executa a geracao Paper2D em uma instancia isolada do Editor.

O importador Interchange de PNG exige uma aplicacao Slate valida, logo esta
ponte e destinada a `UnrealEditor.exe -ExecutePythonScript`, e nao ao
PythonScriptCommandlet. A instancia fecha somente a si mesma ao terminar;
nunca deve ser executada dentro da sessao interativa do jogador.
"""

import os
import sys

import unreal


PROJECT_DIR = unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir())
SCRIPT_DIR = os.path.join(PROJECT_DIR, "Scripts")
if SCRIPT_DIR not in sys.path:
    sys.path.insert(0, SCRIPT_DIR)

import create_unit_flipbooks  # noqa: E402


try:
    create_unit_flipbooks.main()
    unreal.log("PAPER2D_EDITOR_BATCH_SUCCESS: SlateImport=true AutoExit=true")
finally:
    # Fecha apenas esta instancia temporaria iniciada pelo comando abaixo.
    unreal.SystemLibrary.quit_editor()
