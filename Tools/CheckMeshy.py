"""Local Blender 4.5 LTS QA for a single rigged Meshy FBX or GLB.

blender -b -t 6 --factory-startup --disable-autoexec --python-exit-code 1 \
  -P Tools/CheckMeshy.py -- character.glb --out Saved/QA/Hero --forward=-Y
Use --samples 9 for a spot check, --require-animation for motion deliveries,
--static for a sculpture, --no-render for data only, --strict for CI failures.
Only use in a disposable background Blender instance. No input file is saved.
Units are world-space meters, including FBX scene-unit conversion on import.
"""
import argparse
import json
import math
import re
import sys
from pathlib import Path

import bpy
import numpy as np
from mathutils import Vector

UP = Vector((0, 0, 1))
AXES = {"+X": Vector((1, 0, 0)), "-X": Vector((-1, 0, 0)),
        "+Y": Vector((0, 1, 0)), "-Y": Vector((0, -1, 0))}


def parse():
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument("source", type=Path)
    p.add_argument("--out", type=Path, help="QA folder. Default is <stem>_QA beside the input.")
    p.add_argument("--forward", choices=["auto", *AXES], default="auto",
                   help="Horizontal facing in imported Blender axes. Use --forward=-Y for negative axes.")
    p.add_argument("--samples", type=int, default=0, help="Frames per take including ends. 0 means every frame (default).")
    p.add_argument("--glb-fps", type=int, default=60, help="Resample glTF seconds at this FPS. FBX uses source FPS.")
    p.add_argument("--size", type=int, default=800, help="Square orthographic render size in pixels.")
    p.add_argument("--static", action="store_true", help="Accept an unrigged model.")
    p.add_argument("--require-animation", action="store_true")
    p.add_argument("--strict", action="store_true", help="Raise after report is written if errors were found.")
    p.add_argument("--no-render", action="store_true")
    a = p.parse_args(sys.argv[sys.argv.index("--")+1:] if "--" in sys.argv else [])
    a.source = a.source.resolve()
    if not a.source.is_file() or a.source.suffix.lower() not in {".fbx", ".glb"}:
        p.error("Expected an existing .fbx or .glb file.")
    if a.samples < 0 or a.samples == 1 or not 1 <= a.glb_fps <= 240 or not 128 <= a.size <= 4096:
        p.error("Use samples 0 or >=2, glb-fps 1..240, size 128..4096.")
    a.out = (a.out or a.source.with_name(a.source.stem+"_QA")).resolve()
    a.out.mkdir(exist_ok=True, parents=True)
    return a


def import_local(a):
    if not bpy.app.background:
        raise RuntimeError("Run in background mode (-b) to protect your open scene.")
    bpy.ops.wm.read_factory_settings(use_empty=True)
    scene = bpy.context.scene
    scene.unit_settings.system = "METRIC"
    scene.unit_settings.scale_length = 1
    if a.source.suffix.lower() == ".fbx":
        rc = bpy.ops.import_scene.fbx(filepath=str(a.source), anim_offset=0, use_image_search=False)
    else:
        scene.render.fps = a.glb_fps
        rc = bpy.ops.import_scene.gltf(filepath=str(a.source), disable_bone_shape=True)
    if "FINISHED" not in rc:
        raise RuntimeError(f"Import failed: {a.source.name}")
    scene = bpy.context.scene
    # Disable auto-play and NLA layering. Preserve static object placement.
    for obj in scene.objects:
        for owner in (obj, getattr(obj.data, "shape_keys", None)):
            ad = getattr(owner, "animation_data", None)
            if ad:
                ad.use_nla = False
                ad.action = None
        if obj.type == "ARMATURE":
            obj.data.pose_position = "REST"
            for pb in obj.pose.bones:
                pb.matrix_basis.identity()
    bpy.context.view_layer.update()
    return scene


def vec(v):
    return [round(float(x), 7) for x in v]


def xyz_bounds(meshes):
    """Evaluate skinned geometry, avoiding both oriented bounding box inflation and per-vertex Python calls."""
    graph = bpy.context.evaluated_depsgraph_get()
    low, high = np.full(3, np.inf), np.full(3, -np.inf)
    for ob in meshes:
        obj = ob.evaluated_get(graph)
        vertices = obj.data.vertices
        if not len(vertices):
            continue
        co = np.empty((len(vertices), 3), dtype=np.float32)
        vertices.foreach_get("co", co.ravel())
        mat = np.asarray(obj.matrix_world, dtype=np.float32)
        for axis in range(3):
            points = np.einsum("ij,j->i", co, mat[axis, :3]) + mat[axis, 3]
            low[axis] = min(float(points.min()), low[axis])
            high[axis] = max(float(points.max()), high[axis])
    if not np.isfinite([low, high]).all():
        raise ValueError("Empty or non-finite evaluated mesh bounds.")
    return low, high


def mesh_record(obj, findings):
    mesh = obj.data
    rig = obj.find_armature()
    info = dict(name=obj.name, vertices=len(mesh.vertices), triangles=len(mesh.loop_triangles),
                uv_layers=list(mesh.uv_layers.keys()), colors=list(mesh.color_attributes.keys()),
                materials=[s.material.name if s.material else None for s in obj.material_slots],
                armature=rig.name if rig else None, transform_scale=vec(obj.scale))
    if not rig:
        return info
    valid = {g.index for g in obj.vertex_groups if g.name in rig.data.bones and rig.data.bones[g.name].use_deform}
    unweighted = nonunit = high = 0
    worst = 0.
    for v in mesh.vertices:
        w = [g.weight for g in v.groups if g.group in valid and g.weight > 1e-6]
        high = max(high, len(w))
        if not w:
            unweighted += 1
        else:
            err = abs(1-sum(w))
            worst = max(worst, err)
            nonunit += int(err > 0.001)
    info.update(unweighted=unweighted, max_influences=high, nonunit_weights=nonunit, max_weight_error=worst)
    if unweighted:
        findings["errors"].append(f"{obj.name} has {unweighted} vertices without positive deform weights.")
    if high > 4 or nonunit:
        findings["warnings"].append(f"{obj.name} has up to {high} influences, {nonunit} weight sums outside 1 ± 0.001.")
    return info


# Match common Mixamo / Meshy, UE and Rigify limb names. Avoid twist and end bones.
ROLES = {"upper_arm": ("upperarm", "arm", "uparm", "humerus"),
         "shoulder": ("clavicle", "shoulder", "collar"),
         "forearm": ("lowerarm", "forearm"), "hand": ("hand", "wrist"),
         "thigh": ("thigh", "upleg", "upperleg"), "calf": ("calf", "leg", "lowerleg", "shin"),
         "foot": ("foot", "ankle")}


def landmarks(rig):
    out = {}
    for bone in rig.data.bones:
        name = re.sub("[^a-z0-9]", "", bone.name.lower().split(":")[-1])
        name = re.sub(r"^(?:mixamorig\d*|bip\d*|def|jnt|ccbase)", "", name)
        if name in ("hips", "pelvis", "hip", "head", "head01"):
            out["head" if name.startswith("head") else "pelvis"] = bone
        for side in ("left", "right"):
            for role, tokens in ROLES.items():
                if any(name in (s+t, t+s) for t in tokens for s in (side, side[0])):
                    out[side+"_"+role] = bone
    return out


def rig_record(rig, findings):
    bones = rig.data.bones
    lm = landmarks(rig)
    roots = [b.name for b in bones if not b.parent]
    zero = [b.name for b in bones if (rig.matrix_world.to_3x3() @ (b.tail_local-b.head_local)).length < 1e-6]
    result = dict(name=rig.name, bone_count=len(bones), roots=roots, zero_length=zero,
                  parents={b.name: b.parent.name if b.parent else None for b in bones},
                  landmarks={k: v.name for k, v in lm.items()}, shoulders=None)
    if len(roots) != 1 or zero:
        findings["warnings"].append(f"{rig.name} has {len(roots)} roots and {len(zero)} near-zero-length bones.")
    missing = [k for k in ("head", "pelvis", "left_hand", "right_hand", "left_foot", "right_foot") if k not in lm]
    if missing:
        findings["warnings"].append("Unrecognized bone roles: "+", ".join(missing)+". Verify naming or missing bones.")
    for key, attr in (("upper_arm", "head_local"), ("shoulder", "tail_local")):
        if all(s+"_"+key in lm for s in ("left", "right")):
            pair = [lm[s+"_"+key] for s in ("left", "right")]
            l, r = [rig.matrix_world @ getattr(b, attr) for b in pair]
            result["shoulders"] = dict(bones=[b.name for b in pair], landmark=attr, left_m=vec(l), right_m=vec(r),
                                       span_m=(l-r).length, horizontal_m=math.hypot(l.x-r.x, l.y-r.y),
                                       height_difference_m=l.z-r.z)
            break
    if result["shoulders"] is None:
        findings["warnings"].append(f"No paired shoulder landmarks recognized on {rig.name}.")
    if "left_foot" in lm and "right_foot" in lm:
        feet = [lm["left_foot"], lm["right_foot"]]
        foot_dir = sum((rig.matrix_world.to_3x3() @ (b.tail_local-b.head_local)
                        for b in feet), Vector((0, 0, 0)))
        result["foot_direction"] = vec(foot_dir)
    return result


def facing(a, rig_info, findings):
    if a.forward != "auto":
        return a.forward, "explicit"
    for rig in rig_info:
        sh = rig["shoulders"]
        if sh:
            forward = (Vector(sh["left_m"])-Vector(sh["right_m"])).cross(UP)
            if forward.length > 1e-6:
                # A combat stance can put the shoulder line diagonally across both axes.
                # Only break a near tie with a compatible ankle-to-toe direction.
                foot = Vector(rig.get("foot_direction", [0, 0, 0]))
                foot.z = 0
                if (abs(abs(forward.x)-abs(forward.y)) < .18*forward.length
                        and foot.length > .01 and foot.normalized().dot(forward.normalized()) > .4):
                    axis = max(AXES, key=lambda k: AXES[k].dot(foot))
                    return axis, "diagonal shoulders resolved using foot bones, verify visually"
                axis = max(AXES, key=lambda k: AXES[k].dot(forward))
                return axis, "nearest cardinal from shoulder joints, verify visually"
    findings["warnings"].append("Facing defaults to -Y. Set --forward if the profile is incorrect.")
    return "-Y", "fallback"


def curves_of(action, slot):
    for layer in action.layers:
        for strip in layer.strips:
            bag = strip.channelbag(slot)
            if bag:
                yield from bag.fcurves


def choose_actions(rigs, findings):
    """Support layered actions, including glTF actions with more than one slot."""
    for action in bpy.data.actions:
        best, score = None, -1
        for slot in action.slots:
            if slot.target_id_type != "OBJECT":
                continue
            curves = list(curves_of(action, slot))
            names = {m.group(1) for f in curves if (m := re.match(r'^pose\.bones\["(.*?)"\]', f.data_path))}
            if not names:
                continue
            for rig in rigs:
                hits = names.intersection(rig.data.bones.keys())
                rank = len(hits) + 0.1 * (slot.identifier[2:] == rig.name)
                if rank > score and hits:
                    best = (rig, action, slot, curves, names, hits)
                    score = rank
        if best:
            yield best
        else:
            findings["unsampled_actions"].append(action.name)


def sample_clips(a, scene, rigs, meshes, rest_floor, findings):
    clips = []
    fps = scene.render.fps/scene.render.fps_base
    for rig, act, slot, curves, names, hits in choose_actions(rigs, findings):
        rig.data.pose_position = "POSE"
        basis = rig.matrix_basis.copy()
        ad = rig.animation_data_create()
        ad.action = act
        ad.action_slot = slot
        start, end = map(float, act.frame_range)
        # Imported glTF timestamps are float32 seconds. Do not create an extra
        # fractional sample for endpoints like 100.000015 frames.
        start, end = (float(round(f)) if abs(f-round(f)) < 0.0001 else f for f in (start, end))
        count = max(1, int(math.ceil(end-start))+1)
        times = np.linspace(start, end, min(a.samples or count, count))
        sample = dict(action=act.name, armature=rig.name, slot=slot.identifier, key_channels=len(curves),
                      start=start, end=end, duration_s=(end-start)/fps, sampled_frames=len(times),
                      keyed_bones=sorted(hits), missing_bones=sorted(names-hits))
        if names-hits:
            findings["errors"].append(f"{act.name} keys unrecognized bones: {sorted(names-hits)}")
        bone_names = list(rig.data.bones.keys())
        root = next((b for b in rig.pose.bones if b.parent is None), None)
        heights, roots, animated = [], [], set()
        first = None
        for t in times:
            scene.frame_set(math.floor(t), subframe=float(t % 1))
            graph = bpy.context.evaluated_depsgraph_get()
            evaluated = rig.evaluated_get(graph)
            pose = np.array([b.matrix_basis for b in evaluated.pose.bones])
            if not np.isfinite(pose).all() or not np.isfinite(np.asarray(evaluated.matrix_world)).all():
                findings["errors"].append(f"Non-finite transforms in {act.name} at {t:.3f}.")
                continue
            if first is None:
                first = pose.copy()
            animated.update(np.nonzero(np.abs(pose-first).max(axis=(1, 2)) > 1e-5)[0].tolist())
            if root:
                roots.append(vec(evaluated.matrix_world @ evaluated.pose.bones[root.name].head))
            try:
                lo, hi = xyz_bounds(meshes)
            except ValueError:
                findings["errors"].append(f"Invalid evaluated geometry in {act.name} at {t:.3f}.")
                continue
            heights.append((float(t), float(lo[2]), float(hi[2])))
        if heights:
            bottom = min(heights, key=lambda row: row[1])
            sample.update(min_floor_m=bottom[1], min_floor_frame=bottom[0],
                          max_floor_m=max(h[1] for h in heights), max_top_m=max(h[2] for h in heights),
                          lowest_vs_rest_m=bottom[1]-rest_floor)
            if bottom[1] < rest_floor-0.02:
                findings["warnings"].append(f"{act.name} dips {(rest_floor-bottom[1])*100:.1f} cm below the rest floor at {bottom[0]:.2f}.")
        if roots:
            sample.update(root_bone=root.name, root_delta_m=vec(np.subtract(roots[-1], roots[0])),
                          root_motion_extent_m=vec(np.ptp(roots, axis=0)))
        sample["moving_bones"] = [bone_names[i] for i in sorted(animated)]
        if not animated:
            findings["warnings"].append(f"{act.name} has no detected bone-local motion in {len(times)} samples.")
        clips.append(sample)
        ad.action = None
        rig.matrix_basis = basis
        for pb in rig.pose.bones:
            pb.matrix_basis.identity()
        rig.data.pose_position = "REST"
    bpy.context.view_layer.update()
    return clips


def turnaround(a, scene, lo, hi, axis):
    # All four cameras use one scale so proportions can be compared directly.
    scene.render.engine = "BLENDER_WORKBENCH"
    scene.render.resolution_x = scene.render.resolution_y = a.size
    scene.render.resolution_percentage = 100
    scene.render.image_settings.file_format = "PNG"
    scene.render.image_settings.color_mode = "RGBA"
    scene.render.film_transparent = True
    scene.render.use_sequencer = False
    scene.render.use_compositing = False
    scene.display.render_aa = "8"
    shade = scene.display.shading
    shade.light = "STUDIO"
    shade.color_type = "SINGLE"
    shade.single_color = (0.71, 0.66, 0.59)
    shade.show_specular_highlight = True
    shade.show_cavity = True
    shade.cavity_type = "BOTH"
    shade.curvature_valley_factor = 1.35
    shade.curvature_ridge_factor = 1.1
    shade.show_shadows = True
    shade.shadow_intensity = .28
    scene.display.light_direction = (.45, -.8, .7)
    scene.display.shadow_shift = .14
    center = Vector((hi+lo)*.5)
    scale = float(max(hi-lo))
    if scale <= 1e-6:
        raise ValueError("Cannot frame zero-size geometry.")
    forward = AXES[axis]
    side = forward.cross(UP)
    cam = bpy.data.objects.new("QA camera", bpy.data.cameras.new("QA lens"))
    scene.collection.objects.link(cam)
    cam.data.type = "ORTHO"
    cam.data.ortho_scale = scale*1.1
    cam.data.clip_start = max(.00001, scale/1000)
    cam.data.clip_end = scale*12
    scene.camera = cam
    paths = []
    for name, direction in [("Front", forward), ("RightProfile", side), ("Back", -forward), ("LeftProfile", -side)]:
        cam.location = center+direction*(scale*4)
        cam.rotation_euler = (-direction).to_track_quat("-Z", "Y").to_euler()
        scene.render.filepath = str(a.out/(name+".png"))
        bpy.ops.render.render(write_still=True)
        paths.append(name+".png")
    return paths


def markdown(data):
    def fmt(v):
        return " × ".join(f"{x*100:.2f}" for x in v)+" cm"
    def safe(name):
        return name.replace("|", r"\|").replace("\n", " ")
    geo, clips = data["rest"], data["clips"]
    floor_z = round(geo["floor_m"] * 100, 2) or 0.
    lines = ["# "+data["source"], "", f"**{data['status']}** · Blender {data['blender']} · {data['fps']:.3f} fps",
             "", f"World X × Y × Z dimensions are {fmt(geo['size_m'])}. The lowest visible vertex is at Z = {floor_z:.2f} cm.",
             f"Facing {data['forward']} ({data['forward_basis']}). {geo['vertices']:,} vertices and {geo['triangles']:,} triangles.", ""]
    if data["views"]:
        lines += ["| Front | Right profile | Back | Left profile |", "|---|---|---|---|",
                  "| "+" | ".join(f"[![{name}]({name})]({name})" for name in data["views"])+" |", ""]
    lines += ["## Rig and skinning", ""]
    for rig in data["rigs"]:
        lines.append(f"- {rig['name']} has {rig['bone_count']} bones. Roots include {', '.join(rig['roots'])}.")
        sh = rig["shoulders"]
        if sh:
            lines.append(f"- Shoulder joints ({', '.join(sh['bones'])}) span {sh['span_m']*100:.2f} cm in 3D and {sh['horizontal_m']*100:.2f} cm horizontally. Left minus right height is {sh['height_difference_m']*100:.2f} cm.")
    if not data["rigs"]:
        lines.append("No armature. Shoulder joints cannot be measured.")
    for mesh in data["meshes"]:
        detail = (f"{mesh['unweighted']} unweighted vertices, {mesh['max_influences']} maximum influences"
                  if mesh["armature"] else "no armature")
        lines.append(f"- {mesh['name']} · {detail} · UV layers {len(mesh['uv_layers'])}")
    lines.extend(["", "## Animation", ""])
    if clips:
        lines += ["| Take | Frames | Samples | Moving bones | Floor range (cm) |",
                  "|---|---:|---:|---:|---:|"]
        for c in clips:
            floor = f"{c['min_floor_m']*100:.2f} to {c['max_floor_m']*100:.2f}" if 'min_floor_m' in c else "unavailable"
            lines.append(f"| {safe(c['action'])} | {c['start']:g}–{c['end']:g} | {c['sampled_frames']} | {len(c['moving_bones'])} | {floor} |")
    else:
        lines.append("No matching skeletal actions.")
    for title in ["errors", "warnings", "unsampled_actions"]:
        if data[title]:
            lines += ["", "## "+title.replace("_", " ").capitalize(), ""]
            lines.extend("- "+v for v in data[title])
    lines += ["", "Measurements cover visible meshes including accessories. Shoulder width uses rig landmarks, excluding clothing thickness. Animation checks isolate a matching skeletal slot per action. Object-only and shape-key motion are outside this check. Confirm face direction and actual foot contact visually.", ""]
    return "\n".join(lines)


def main():
    args = parse()
    scene = import_local(args)
    findings = dict(source=args.source.name, blender=bpy.app.version_string,
                    fps=scene.render.fps/scene.render.fps_base, errors=[], warnings=[], unsampled_actions=[])
    rigs = [o for o in scene.objects if o.type == "ARMATURE"]
    meshes = [o for o in scene.objects if o.type == "MESH" and not o.hide_render and len(o.data.vertices)]
    if not meshes:
        raise RuntimeError("No renderable mesh with vertices in this file.")
    if not rigs and not args.static:
        findings["errors"].append("A rigged character was expected but no armature was found.")
    if len(rigs) > 1:
        findings["warnings"].append("Multiple armatures. Only the best matching rig slot is evaluated per action.")
    findings["meshes"] = [mesh_record(m, findings) for m in meshes]
    findings["rigs"] = [rig_record(r, findings) for r in rigs]
    if rigs and not any(m["armature"] for m in findings["meshes"]):
        findings["errors"].append("No mesh bound to an armature.")
    findings["images"] = [dict(name=i.name, size=list(i.size), packed=bool(i.packed_file))
                          for i in bpy.data.images if i.source == "FILE"]
    for image in findings["images"]:
        if not all(image["size"]):
            findings["warnings"].append(f"Missing or unreadable image {image['name']}.")
    lo, hi = xyz_bounds(meshes)
    findings["rest"] = dict(min_m=vec(lo), max_m=vec(hi), size_m=vec(hi-lo), floor_m=float(lo[2]),
                            to_ground_m=-float(lo[2]), vertices=sum(m["vertices"] for m in findings["meshes"]),
                            triangles=sum(m["triangles"] for m in findings["meshes"]))
    if abs(lo[2]) > .01:
        findings["warnings"].append(f"Rest geometry needs {-lo[2]*100:+.2f} cm in world Z to place its lowest point at zero.")
    findings["forward"], findings["forward_basis"] = facing(args, findings["rigs"], findings)
    findings["clips"] = sample_clips(args, scene, rigs, meshes, float(lo[2]), findings)
    if not findings["clips"] and (rigs or args.require_animation):
        findings["errors" if args.require_animation else "warnings"].append("No matching skeletal animation.")
    findings["views"] = []
    if not args.no_render:
        try:
            findings["views"] = turnaround(args, scene, lo, hi, findings["forward"])
        except Exception as exc:
            findings["errors"].append(f"Turnaround failed. {exc}")
    findings["status"] = "FAIL" if findings["errors"] else ("REVIEW" if findings["warnings"] else "PASS")
    (args.out/"Report.json").write_text(json.dumps(findings, ensure_ascii=False, indent=2, allow_nan=False), encoding="utf8")
    (args.out/"Report.md").write_text(markdown(findings), encoding="utf8")
    print(f"QA {findings['status']}  {args.out/'Report.md'}", flush=True)
    if args.strict and findings["errors"]:
        raise RuntimeError("QA errors. See Report.md.")


if __name__ == "__main__":
    main()
