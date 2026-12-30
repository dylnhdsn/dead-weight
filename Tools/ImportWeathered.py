"""Import the approved Weathered rig and its local 60 Hz actions in UE 5.9.

UnrealEditor-Cmd <project> -run=PythonScript -script=<absolute path to this file>
    -unattended -nop4 -NullRHI -ini:Engine:[SystemSettings]:Interchange.FeatureFlags.Import.FBX=False

To verify an existing rig and recompile only M_Weathered, replace -NullRHI
with -AllowCommandletRendering -DWWeatheredMaterialOnly.

The only mesh source is the approved binary FBX. Stage a copy in Saved so that
the FBX SDK cannot write an extracted-media folder beside the original artwork.
Only /Game/Weathered packages and the Saved staging files are written.
"""
import hashlib
import struct
from pathlib import Path

import unreal as ue


PROJECT = Path(ue.Paths.convert_relative_path_to_full(ue.Paths.project_dir()))
SOURCE = PROJECT / "Art/Peasant/MeshyWeathered/rig/meshy-b8b1bd53.fbx"
SOURCE_SHA256 = "858377e79974fbbe2da850cfdd0251707978952257317e0e276ee1be57893e0f"
STAGING = PROJECT / "Saved/WeatheredImport"
MOTION = PROJECT / "Saved/WeatheredMotion"
DEST = "/Game/Weathered"
CLIPS = ("Idle", "Walk", "Jab", "Overhead", "Low", "Guard", "Hit", "Death", "Jump")
TOOLS = ue.AssetToolsHelpers.get_asset_tools()
ASSETS = ue.EditorAssetLibrary
MAT = ue.MaterialEditingLibrary


def configure(obj, **values):
    for key, value in values.items():
        obj.set_editor_property(key, value)
    return obj


def save(asset):
    if not asset.get_path_name().startswith(DEST + "/"):
        raise ValueError(f"Unexpected destination {asset.get_path_name()}")
    if not ASSETS.save_loaded_asset(asset, only_if_is_dirty=False):
        raise RuntimeError(f"Cannot save {asset.get_path_name()}")


def stage_source():
    data = SOURCE.read_bytes()
    if hashlib.sha256(data).hexdigest() != SOURCE_SHA256:
        raise ValueError("Weathered FBX differs from the approved rig")
    STAGING.mkdir(parents=True, exist_ok=True)
    staged_mesh = STAGING / "SK_Weathered.fbx"
    staged_mesh.write_bytes(data)
    # Read just the Objects/Video records of this FBX 7400. The Autodesk
    # importer can otherwise omit roughness and metal from this material.
    raw = memoryview(data)

    def children(offset):
        while offset + 13 <= len(raw):
            end, _, size, name_size = struct.unpack_from("<IIIB", raw, offset)
            if not end:
                return
            start = offset + 13
            props = start + name_size
            yield bytes(raw[start:props]), raw[props:props + size], props + size
            offset = end

    maps = {
        b"Material_0_baseColor.jpg": "Albedo",
        b"Material_0_normal.png": "Relief",
        b"Material_0_roughness.png": "Roughness",
        b"Material_0_metallic.png": "Metallic",
    }
    textures = {}
    objects = next(pos for key, _, pos in children(27) if key == b"Objects")
    for key, _, pos in children(objects):
        if key != b"Video":
            continue
        records = {name: props for name, props, _ in children(pos)}
        filename = bytes(records[b"Filename"][5:])
        parameter = maps[filename]
        content = records[b"Content"]
        if content[0] != ord("R") or struct.unpack_from("<I", content, 1)[0] != len(content) - 5:
            raise ValueError(f"Malformed embedded texture {filename}")
        target = STAGING / ("T_Weathered_" + parameter + Path(filename.decode()).suffix)
        target.write_bytes(content[5:])
        textures[parameter] = target
    if set(textures) != set(maps.values()):
        raise ValueError("Incomplete Weathered texture set")
    return staged_mesh, textures


def task(path, folder, name, **settings):
    return configure(ue.AssetImportTask(), filename=path.as_posix(), destination_path=folder,
                     destination_name=name, automated=True, replace_existing=True,
                     replace_existing_settings=True, save=False, **settings)


def import_maps(paths):
    jobs = {key: task(path, DEST + "/Textures", path.stem) for key, path in paths.items()}
    TOOLS.import_asset_tasks(list(jobs.values()))
    compression = ue.TextureCompressionSettings
    result = {}
    for key, job in jobs.items():
        texture, = [item for item in job.get_objects() if isinstance(item, ue.Texture2D)]
        mode = {"Albedo": compression.TC_DEFAULT, "Relief": compression.TC_NORMALMAP}
        configure(texture, compression_settings=mode.get(key, compression.TC_MASKS),
                  srgb=(key == "Albedo"), flip_green_channel=(key == "Relief"), never_stream=True)
        save(texture)
        result[key] = texture
        ue.log(f"DW_WEATHERED {key} {texture.get_path_name()}")
    return result


# Orthographic side view. Preserve the painted pores and folds inside two broad
# planes of light. The normal-based rim emphasizes the silhouette on gray decks.
PAINT = """
float3 viewDir = float3(0.0,-0.990268,0.139173);
float3 n = normalize(WNormal.xyz);
n *= dot(n,viewDir) < 0.0 ? -1.0 : 1.0;
float3 lightDir = normalize(float3(0.38,-0.51,0.86));
float3 base = Albedo.rgb * Tint.rgb;
float ndl = dot(n,lightDir);
float key = smoothstep(0.16,0.30,ndl);
float3 lit = lerp(float3(0.48,0.52,0.64), float3(1.25,1.17,1.08), key);
float3 value = base * lit * (0.91 + 0.20*saturate(ndl));
float facing = saturate(dot(n,viewDir));
float rough = saturate(Roughness.r);
float metal = saturate(Metallic.r);
float spec = pow(saturate(dot(n,normalize(viewDir+lightDir))),lerp(96.0,8.0,rough));
float3 shine = lerp(float3(0.064,0.059,0.052),base,metal);
value += shine * (1.0-rough) * smoothstep(0.34,0.72,spec);
float rim = (1.0-smoothstep(0.07,0.31,facing))*saturate(0.46+n.z);
value += float3(1.0,0.82,0.60)*rim*(0.078+0.19*metal+0.20*base.r);
return lerp(value,float3(1.05,0.87,0.69),saturate(HitFlash));
"""


def material(textures):
    path = DEST + "/M_Weathered"
    mat = (ASSETS.load_asset(path) if ASSETS.does_asset_exist(path) else
           TOOLS.create_asset("M_Weathered", DEST, ue.Material, ue.MaterialFactoryNew()))
    if not isinstance(mat, ue.Material):
        raise RuntimeError(f"Cannot open {path}")
    configure(mat, shading_model=ue.MaterialShadingModel.MSM_UNLIT, two_sided=True,
              used_with_skeletal_mesh=True)
    MAT.delete_all_material_expressions(mat)

    def node(cls, x, y, **values):
        return configure(MAT.create_material_expression(mat, cls, x, y), **values)

    def connect(src, dest, pin=""):
        if not MAT.connect_material_expressions(src, "", dest, pin):
            raise RuntimeError(f"Cannot connect {dest.get_name()}.{pin}")

    def sample(name, sampler, y):
        return node(ue.MaterialExpressionTextureSampleParameter2D, -1130, y,
                    parameter_name=name, texture=textures[name], sampler_type=sampler)

    sampler = ue.MaterialSamplerType
    normal = node(ue.MaterialExpressionTransform, -760, -225)
    connect(sample("Relief", sampler.SAMPLERTYPE_NORMAL, -270), normal)
    sources = {
        "Albedo": sample("Albedo", sampler.SAMPLERTYPE_COLOR, -590),
        "WNormal": normal,
        "Roughness": sample("Roughness", sampler.SAMPLERTYPE_MASKS, 50),
        "Metallic": sample("Metallic", sampler.SAMPLERTYPE_MASKS, 370),
        "Tint": node(ue.MaterialExpressionVectorParameter, -680, 580,
                     parameter_name="Tint", default_value=ue.LinearColor(1.0, 1.0, 1.0, 1.0)),
        "HitFlash": node(ue.MaterialExpressionScalarParameter, -680, 785,
                         parameter_name="HitFlash", default_value=0.0),
    }
    shader = node(ue.MaterialExpressionCustom, -340, -30,
                  inputs=[configure(ue.CustomInput(), input_name=pin) for pin in sources],
                  output_type=ue.CustomMaterialOutputType.CMOT_FLOAT3,
                  code=PAINT, description="Weathered side light")
    for pin, expr in sources.items():
        connect(expr, shader, pin)
    if not MAT.connect_material_property(shader, "", ue.MaterialProperty.MP_EMISSIVE_COLOR):
        raise RuntimeError("Missing emissive output")
    if "-nullrhi" not in ue.SystemLibrary.get_command_line().lower():
        errors = list(MAT.recompile_material(mat))
        if errors:
            raise RuntimeError(f"Weathered material failed to compile: {errors}")
    save(mat)
    return mat


def import_fbx(path, name, skeleton=None):
    clips_only = skeleton is not None
    folder = DEST + "/Animations" if clips_only else DEST
    kind = ue.FBXImportType.FBXIT_ANIMATION if clips_only else ue.FBXImportType.FBXIT_SKELETAL_MESH
    options = configure(ue.FbxImportUI(), automated_import_should_detect_type=False,
                        import_as_skeletal=True, original_import_type=kind, mesh_type_to_import=kind,
                        import_mesh=not clips_only, import_animations=clips_only,
                        import_materials=False, import_textures=False, create_physics_asset=False,
                        override_full_name=True)
    if clips_only:
        configure(options, skeleton=skeleton)
        data = options.get_editor_property("anim_sequence_import_data")
        configure(data, use_default_sample_rate=False, custom_sample_rate=60, import_bone_tracks=True,
                  animation_length=ue.FBXAnimationLengthImportType.FBXALIT_EXPORTED_TIME)
    else:
        data = options.get_editor_property("skeletal_mesh_import_data")
        configure(data, normal_import_method=ue.FBXNormalImportMethod.FBXNIM_IMPORT_NORMALS,
                  import_meshes_in_bone_hierarchy=True)
    # Source is +Y up, +Z forward, in metres. Use the identical conversion for every take.
    configure(data, convert_scene=True, convert_scene_unit=True, force_front_x_axis=True,
              import_uniform_scale=1.0, import_rotation=ue.Rotator(), import_translation=ue.Vector())
    job = task(path, folder, name, factory=ue.FbxFactory(), options=options)
    TOOLS.import_asset_tasks([job])
    result = job.get_objects()
    if not result:
        raise RuntimeError(f"No assets from {path}")
    ue.log("DW_WEATHERED " + " ".join(obj.get_path_name() for obj in result))
    return result


def check_facing(mesh):
    # A transient component exposes reference pose transforms without loading a level.
    view = ue.SkeletalMeshComponent()
    view.set_skeletal_mesh_asset(mesh)

    def position(name):
        point = ue.Vector()
        index = view.get_bone_index(name)
        if index < 0:
            raise ValueError(f"Missing bone {name}")
        while index >= 0:
            point = view.get_ref_pose_transform(index).transform_location(point)
            if index == 0:
                break
            name = view.get_parent_bone(name)
            index = view.get_bone_index(name)
        return point

    foot, toe = position("foot_l"), position("ball_l")
    ue.log(f"DW_WEATHERED {view.get_num_bones()} bones, root {view.get_bone_name(0)}")
    ue.log(f"DW_WEATHERED reference pelvis {position('pelvis')}, head {position('head')}")
    ue.log(f"DW_WEATHERED ankle {foot}, toe {toe}, bounds {mesh.get_bounds()}")
    if toe.x <= foot.x or abs(toe.y - foot.y) >= toe.x - foot.x:
        ue.log_warning("DW_WEATHERED unexpected facing. Check reference foot positions before spawning.")


def recompile_surface():
    if "-nullrhi" in ue.SystemLibrary.get_command_line().lower():
        raise RuntimeError("Recompiling the material requires -AllowCommandletRendering")
    mesh = ASSETS.load_asset(DEST + "/SK_Weathered")
    surface = ASSETS.load_asset(DEST + "/M_Weathered")
    if not isinstance(mesh, ue.SkeletalMesh) or not isinstance(surface, ue.Material):
        raise RuntimeError("Missing existing Weathered rig or material")
    slots = mesh.get_editor_property("materials")
    view = ue.SkeletalMeshComponent()
    view.set_skeletal_mesh_asset(mesh)
    assigned = view.get_material(0) if slots else None
    ue.log(f"DW_WEATHERED slot count {len(slots)}, slot 0 {assigned}")
    if assigned != surface:
        ue.log_warning("DW_WEATHERED slot 0 does not resolve to M_Weathered")
        view.set_material(0, surface)
        if view.get_material(0) != surface:
            raise RuntimeError("Transient slot override failed")
        ue.log("DW_WEATHERED component override verified")
    output = MAT.get_material_property_input_node(surface, ue.MaterialProperty.MP_EMISSIVE_COLOR)
    if not output:
        raise RuntimeError("M_Weathered has no connected emissive output")
    ue.log(f"DW_WEATHERED emissive source {output.get_path_name()}")
    errors = list(MAT.recompile_material(surface))
    if errors:
        raise RuntimeError(f"Weathered material failed to compile: {errors}")
    save(surface)
    ue.log("DW_WEATHERED_MATERIAL_PASS")


def run():
    src, paths = stage_source()
    surface = material(import_maps(paths))
    mesh, = [obj for obj in import_fbx(src, "SK_Weathered") if isinstance(obj, ue.SkeletalMesh)]
    if mesh.get_path_name() != DEST + "/SK_Weathered.SK_Weathered":
        raise RuntimeError(f"Unexpected mesh path {mesh.get_path_name()}")
    # Editing a live slot in place can leave the saved asset with a null material.
    # Assign the modified copy back and check the component's resolved interface.
    slots = [slot.copy() for slot in mesh.get_editor_property("materials")]
    if len(slots) != 1:
        raise RuntimeError("Expected a single Weathered material slot")
    configure(slots[0], material_interface=surface)
    configure(mesh, materials=slots)
    view = ue.SkeletalMeshComponent()
    view.set_skeletal_mesh_asset(mesh)
    if view.get_material(0) != surface:
        raise RuntimeError("Weathered material slot 0 was not assigned")
    skeleton = mesh.get_editor_property("skeleton")
    save(skeleton)
    save(mesh)
    ue.log(f"DW_WEATHERED saved {mesh.get_path_name()}, {skeleton.get_path_name()}")
    check_facing(mesh)
    animations(skeleton)


def animations(skeleton):
    source = MOTION / "WeatheredMotion.fbx"
    if not source.is_file():
        ue.log_warning(f"DW_WEATHERED no motion file yet at {source}. Imported the rig and material only.")
        return
    import_fbx(source, "A", skeleton)
    # The legacy factory reports only the final take. Resolve the other loaded
    # objects in memory before the commandlet discards their dirty packages.
    for clip in CLIPS:
        name = "A_SmartRigArmature_" + clip
        path = f"{DEST}/Animations/{name}.{name}"
        seq = ue.find_object(None, path)
        if not isinstance(seq, ue.AnimSequence) or seq.get_skeleton() != skeleton:
            raise RuntimeError(f"Missing or invalid take {path}")
        if seq.get_play_length() <= 0.0:
            raise RuntimeError(f"Empty take {path}")
        save(seq)
        ue.log(f"DW_WEATHERED {clip} {seq.get_play_length():.4f}s {seq.get_path_name()}")
    save(skeleton)


if __name__ == "__main__":
    if "-dwweatheredmaterialonly" in ue.SystemLibrary.get_command_line().lower():
        recompile_surface()
    else:
        run()
