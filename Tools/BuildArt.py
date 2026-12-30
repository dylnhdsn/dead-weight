"""Run inside the Unreal 5.9 editor to rebuild the two unlit art materials.

Reimports the project sky plate, replaces graphs for M_Sky and M_Ink, and
creates a blank Causeway level only if no Causeway map already exists.
"""
from pathlib import Path
import unreal

project = Path(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()))
plate = project / "Art" / "Plates" / "Eclipse.png"
assets = unreal.EditorAssetLibrary
tools = unreal.AssetToolsHelpers.get_asset_tools()
mat = unreal.MaterialEditingLibrary
art = "/Game/Art"
level = "/Game/Maps/Causeway"


def import_plate():
    if not plate.is_file():
        raise FileNotFoundError(plate)
    job = unreal.AssetImportTask()
    job.set_editor_property("filename", plate.as_posix())
    job.set_editor_property("destination_path", art)
    job.set_editor_property("automated", True)
    job.set_editor_property("replace_existing", True)
    job.set_editor_property("save", True)
    tools.import_asset_tasks([job])
    imported = job.get_objects()
    if not imported:
        raise RuntimeError("Eclipse plate import failed")
    return imported[0]


def make_material(name, node_class, texture=None):
    path = f"{art}/{name}"
    if assets.does_asset_exist(path):
        asset = assets.load_asset(path)
        if not isinstance(asset, unreal.Material):
            raise RuntimeError(f"Expected a material at {path}")
        mat.delete_all_material_expressions(asset)
    else:
        asset = tools.create_asset(name, art, unreal.Material, unreal.MaterialFactoryNew())
    asset.set_editor_property("two_sided", True)
    asset.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_UNLIT)
    node = mat.create_material_expression(asset, node_class, -360, 0)
    if texture is not None:
        node.set_editor_property("texture", texture)
    if not mat.connect_material_property(node, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR):
        raise RuntimeError(f"Cannot connect emissive output in {path}")
    mat.recompile_material(asset)
    if not assets.save_loaded_asset(asset, False):
        raise RuntimeError(f"Failed to save {path}")
    return asset


def ensure_level():
    if not assets.does_asset_exist(level):
        if unreal.EditorLoadingAndSavingUtils.get_dirty_map_packages():
            raise RuntimeError("Save the open level before creating Causeway")
        editor = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
        if not editor.new_level(level, False):
            raise RuntimeError(f"Could not create {level}")


ink = make_material("M_Ink", unreal.MaterialExpressionVertexColor)
sky = make_material("M_Sky", unreal.MaterialExpressionTextureSample, import_plate())
ensure_level()
[ink, sky, assets.does_asset_exist(level)]
