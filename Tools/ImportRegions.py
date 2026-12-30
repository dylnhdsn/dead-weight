"""Run with UE 5.9 PythonScript. Use -NullRHI to defer shader compilation."""
from pathlib import Path
import unreal

root = Path(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()))
assets = unreal.EditorAssetLibrary
tools = unreal.AssetToolsHelpers.get_asset_tools()
mat = unreal.MaterialEditingLibrary
folder = "/Game/Art"


def region(name, source):
    path = f"{folder}/{name}"
    if assets.does_asset_exist(path):
        unreal.log(f"Preserving {path}")
        return

    source_path = root / "Art" / "Environments" / source
    texture_path = f"{folder}/{source_path.stem}"
    if assets.does_asset_exist(texture_path):
        tex = assets.load_asset(texture_path)
    else:
        if not source_path.is_file():
            raise FileNotFoundError(source_path)
        import_job = unreal.AssetImportTask()
        import_job.set_editor_property("filename", source_path.as_posix())
        import_job.set_editor_property("destination_path", folder)
        import_job.set_editor_property("automated", True)
        import_job.set_editor_property("replace_existing", False)
        import_job.set_editor_property("save", True)
        tools.import_asset_tasks([import_job])
        tex = import_job.get_objects()[0]
    obj = tools.create_asset(name, folder, unreal.Material, unreal.MaterialFactoryNew())
    obj.set_editor_property("two_sided", True)
    obj.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_UNLIT)
    node = mat.create_material_expression(obj, unreal.MaterialExpressionTextureSample, -360, 0)
    node.set_editor_property("texture", tex)
    if not mat.connect_material_property(node, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR):
        raise RuntimeError(f"Cannot connect emissive output in {obj}")
    # A commandlet running without an RHI can serialize an edited material graph.
    # The game compiles its shader the first time the renderer loads the package.
    if "-nullrhi" not in unreal.SystemLibrary.get_command_line().lower():
        errors = list(mat.recompile_material(obj))
        if errors:
            raise RuntimeError(f"Could not compile {obj}: {errors}")
    if not assets.save_loaded_asset(obj, False):
        raise RuntimeError(f"Could not save {obj}")
    unreal.log(f"Region material {name} saved from {source}")


region("M_Chapel", "02-The-Hide-Chapel.png")
region("M_Cinder", "04-The-Cinder-Tithe.png")
