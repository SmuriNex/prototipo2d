import os
import unreal


project_dir = unreal.Paths.project_dir()
source_dir = os.path.join(project_dir, "Content", "Art", "Board")
asset_tools = unreal.AssetToolsHelpers.get_asset_tools()

tasks = []
for filename in ("Arena_Pharaoh_V2.png", "Arena_Steam_V2.png"):
    task = unreal.AssetImportTask()
    task.filename = os.path.join(source_dir, filename)
    task.destination_path = "/Game/Art/Board"
    task.automated = True
    task.replace_existing = True
    task.save = True
    tasks.append(task)

asset_tools.import_asset_tasks(tasks)
failed = [task.filename for task in tasks if not task.imported_object_paths]
if failed:
    raise RuntimeError("Falha ao importar: " + ", ".join(failed))

for task in tasks:
    unreal.log("ARENA_V2_IMPORT_SUCCESS: " + ",".join(task.imported_object_paths))

