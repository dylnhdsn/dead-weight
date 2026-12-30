"""Run in UE 5.9 Editor or PythonScript commandlet with -AllowCommandletRendering.

Existing textures and levels remain intact. Only the original bare vertex-color
graph is upgraded. A custom graph is never cleared or silently replaced.
Run node Tools/BakeEtching.mjs first if the source tile is missing.
"""
from pathlib import Path
import unreal

project = Path(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()))
assets = unreal.EditorAssetLibrary
tools = unreal.AssetToolsHelpers.get_asset_tools()
mat = unreal.MaterialEditingLibrary
art = "/Game/Art"
level = "/Game/Maps/Causeway"
emissive = unreal.MaterialProperty.MP_EMISSIVE_COLOR


def texture(path):
    dest = f"{art}/{path.stem}"
    if assets.does_asset_exist(dest):
        return assets.load_asset(dest)
    if not path.is_file():
        raise FileNotFoundError(path)
    job = unreal.AssetImportTask()
    job.set_editor_property("filename", path.as_posix())
    job.set_editor_property("destination_path", art)
    job.set_editor_property("automated", True)
    job.set_editor_property("replace_existing", False)
    job.set_editor_property("save", True)
    tools.import_asset_tasks([job])
    result = job.get_objects()
    if not result:
        raise RuntimeError(f"Import failed for {path}")
    return result[0]


def material(name):
    path = f"{art}/{name}"
    if assets.does_asset_exist(path):
        obj = assets.load_asset(path)
        if not isinstance(obj, unreal.Material):
            raise RuntimeError(f"Expected a material at {path}")
        return obj
    obj = tools.create_asset(name, art, unreal.Material, unreal.MaterialFactoryNew())
    obj.set_editor_property("two_sided", True)
    obj.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_UNLIT)
    return obj


def connect(source, sink, pin):
    if not mat.connect_material_expressions(source, "", sink, pin):
        raise RuntimeError(f"Cannot connect {source} to {sink} input {pin}")


def publish(obj, output):
    if not mat.connect_material_property(output, "", emissive):
        raise RuntimeError(f"Cannot connect emissive output in {obj}")
    # Changes remain in memory until the shader compiles successfully.
    errors = list(mat.recompile_material(obj))
    if errors:
        raise RuntimeError(f"Failed to compile {obj}: {errors}")
    if not assets.save_loaded_asset(obj, False):
        raise RuntimeError(f"Failed to save {obj}")


def ensure_ink():
    ink = material("M_Ink")
    tile = texture(project / "Art" / "Materials" / "T_Etching.png")
    existing = list(mat.get_material_expressions(ink))
    vertex = unreal.MaterialExpressionVertexColor
    if len(existing) == 1 and isinstance(existing[0], vertex):
        pigment = existing[0]
    elif not existing:
        pigment = mat.create_material_expression(ink, vertex, -360, 0)
    else:
        has_tile = any(isinstance(node, unreal.MaterialExpressionTextureSample) and
                       node.get_editor_property("texture") == tile for node in existing)
        if not has_tile:
            raise RuntimeError("Preserving an unrecognized M_Ink graph. Review it before editing.")
        unreal.log("M_Ink already contains the etching sample. Preserving graph.")
        return
    sample = mat.create_material_expression(ink, unreal.MaterialExpressionTextureSample, -770, 260)
    sample.set_editor_property("texture", tile)
    gain = mat.create_material_expression(ink, unreal.MaterialExpressionMultiply, -410, 250)
    # Inverse mean linear luminance of the tile keeps the original painted values.
    gain.set_editor_property("const_b", 1.51938)
    product = mat.create_material_expression(ink, unreal.MaterialExpressionMultiply, -165, 70)
    connect(sample, gain, "A")
    connect(pigment, product, "A")
    connect(gain, product, "B")
    publish(ink, product)
    unreal.log(f"Detail material compiled and saved. Nodes: {mat.get_num_material_expressions(ink)}")


def ensure_sky():
    sky = material("M_Sky")
    if mat.get_num_material_expressions(sky):
        return
    tex = texture(project / "Art" / "Plates" / "Eclipse.png")
    node = mat.create_material_expression(sky, unreal.MaterialExpressionTextureSample, -360, 0)
    node.set_editor_property("texture", tex)
    publish(sky, node)


def ensure_level():
    if not assets.does_asset_exist(level):
        if unreal.EditorLoadingAndSavingUtils.get_dirty_map_packages():
            raise RuntimeError("Save the open level before creating Causeway")
        editor = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
        if not editor.new_level(level, False):
            raise RuntimeError(f"Could not create {level}")


ensure_ink()
ensure_sky()
ensure_level()
