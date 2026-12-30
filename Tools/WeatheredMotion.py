"""Blender 4.5: blender -b --factory-startup -P Tools/WeatheredMotion.py

Pose the approved rig in its original bone space (+Y up, +Z forward).
Distances in the key table are cm. Frame zero precedes the first combat tick.
"""
from pathlib import Path
from math import radians, sqrt, sin, tau
import bpy
from mathutils import Quaternion as Q, Vector as V

root = Path(__file__).resolve().parents[1]
src = root / 'Art/Peasant/MeshyWeathered/rig/meshy-b8b1bd53.fbx'
out = root / 'Saved/WeatheredMotion/WeatheredMotion.fbx'
proof = root / 'Saved/Progress'
for folder in (out.parent, proof):
    folder.mkdir(parents=True, exist_ok=True)
bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.ops.import_scene.fbx(filepath=str(src), use_anim=False, use_image_search=False)
scene = bpy.context.scene
scene.render.fps = 60
rig = next(o for o in scene.objects if o.type == 'ARMATURE')
bpy.context.view_layer.update()
assert len(rig.pose.bones) == 52 and 'pelvis' in rig.pose.bones

# forward, drop, trunk pitch, shoulder yaw, chin pitch,
# leading upper arm / forearm, trailing upper arm / forearm, airborne tuck.
ready = (0,16,9,34,2, 41,-53,54,-54,0)
coil = (-6,20,3,9,-4, 74,-61,43,-69,0)
straight = (15,18,21,58,5, 6,0,79,-67,0)
wind = (-7,17,-14,8,-12, -126,-169,34,-33,0)
smash = (18,26,35,55,15, 23,25,98,21,0)
low = (20,51,53,49,15, 41,24,110,51,0)
brace = (-5,22,8,43,11, 21,-84,33,-78,0)
ouch = (-9,19,-20,15,-32, 67,-14,94,-26,0)
dead = (-60,91,-87,0,-86, 181,173,177,184,0)
clips = {
    'Idle': [(0,ready),(23,(1,14,7,31,0,37,-56,50,-58,0)),
             (58,(-1,18,11,37,4,46,-49,55,-51,0)),(90,ready)],
    'Walk': [(0,ready),(10,(2,13,11,23,1,54,-54,41,-49,0)),(20,ready),
             (30,(-1,13,8,41,1,29,-40,64,-55,0)),(40,ready)],
    'Jab': [(0,ready),(2,coil),(4,(6,17,14,47,2,19,-28,64,-61,0)),
            (5,straight),(7,straight),(10,(9,19,17,45,6,23,-44,62,-52,0)),(16,ready)],
    'Overhead': [(0,ready),(5,coil),(13,wind),(17,wind),
                 (20,(6,16,10,41,5,-69,-76,71,-17,0)),(22,smash),(25,smash),
                 (29,(15,34,39,53,23,51,42,101,18,0)),(38,coil),(46,ready)],
    'Low': [(0,ready),(5,(-8,42,23,2,6,87,-17,28,-41,0)),
            (8,(5,49,41,25,11,67,16,73,13,0)),(10,low),(12,low),
            (18,(11,44,42,49,21,69,7,81,25,0)),(29,ready)],
    'Guard': [(0,ready),(3,brace),(20,brace)],
    'Hit': [(0,ready),(2,ouch),(5,(-13,26,-18,20,-23,55,-25,82,-9,0)),(15,ready)],
    'Death': [(0,ready),(4,ouch),(12,(-21,39,-20,12,-33,103,29,115,21,0)),
              (20,(-40,75,-37,9,-49,133,125,138,123,0)),
              (24,(-51,83,-62,4,-68,159,166,156,165,0)),(28,dead),
              (32,(-59,88,-83,3,-77,191,163,186,181,0)),(38,dead),(45,dead)],
    'Jump': [(0,ready),(4,(0,26,22,17,2,76,-6,91,19,0)),
             (10,(0,13,6,35,-9,12,-68,41,-53,.35)),
             (20,(0,15,23,40,8,51,-42,92,-10,1)),
             (32,(0,15,12,26,9,21,-19,79,20,.27)),
             (37,(0,29,26,31,8,62,-36,86,0,0)),(40,ready)]
}

def pitch(deg):
    return Q((1,0,0), radians(deg))

def yaw(deg):
    return Q((0,1,0), radians(deg))

def pos(name):
    return rig.data.bones[name].head_local

def interpolate(keys, f):
    for (a, p), (b, q) in zip(keys, keys[1:]):
        if f <= b:
            u = (f-a)/(b-a)
            u = u*u*(3-2*u)
            return [i+(j-i)*u for i,j in zip(p,q)]

def pose(name, f, values):
    x,drop,lean,turn,chin,u,v,w,z,tuck = values
    fall = max(0,(drop-39)/52) if name == 'Death' else 0
    # Allow for the back of the trousers when the hips settle onto the ground.
    move = V((0,-drop+4.6*fall**4,x))*.01
    angles = {
        'pelvis':pitch(lean*fall) @ yaw(turn*.6),
        'spine_01':pitch(lean*(.48+.52*fall)) @ yaw(turn*.7),
        'spine_02':pitch(lean*(.83+.17*fall)) @ yaw(turn*.9),
        'spine_03':pitch(lean) @ yaw(turn),
        'neck_01':pitch((lean+chin)*.5) @ yaw(turn*.32),
        'head':pitch(chin) @ yaw(4),
    }
    for side,s,upper,lower in (('r',-1,u,v),('l',1,w,z)):
        suffix = '_'+side
        angles['clavicle'+suffix] = angles['spine_03']
        points = [pos(b+suffix) for b in ('upperarm','lowerarm','hand','middle_01')]
        for k,(bone,angle) in enumerate((('upperarm',upper),('lowerarm',lower),('hand',lower))):
            vector = points[k+1] - points[k]
            # Roll into a thumb-up knife grip, distributing twist between joints.
            inward = (6 if side=='r' else 21) if k else (-6 if side=='r' else -18)
            roll = Q((0,0,1),radians(-s*(13,52,85)[k]))
            angles[bone+suffix] = (yaw(-s*inward) @ pitch(angle)
                                   @ roll @ yaw(-s*90) @ vector.rotation_difference(V((s,0,0))))
        palm = V((s,0,0)).rotation_difference(points[3]-points[2])
        flex = palm @ V((0,0,1))
        for digit in ('index','middle','ring','pinky'):
            for j, curl in enumerate((86,171,222),1):
                angles[f'{digit}_0{j}'+suffix] = angles['hand'+suffix] @ Q(flex, radians(-s*curl))
        for j,(along,across,up) in enumerate(((36,17,-4),(25,16,-18),(12,9,-25)),1):
            bone = f'thumb_0{j}'+suffix
            axis = pos('thumb_02'+suffix)-pos('thumb_01'+suffix) if j==1 else pos('thumb_03'+suffix)-pos('thumb_02'+suffix)
            angles[bone] = angles['hand'+suffix] @ axis.rotation_difference(palm @ V((s*along,-across,up)))
        # Analytic two-link legs keep the soles planted during weight shifts.
        hip,knee,ankle = [pos(b+suffix) for b in ('thigh','calf','foot')]
        start = pos('pelvis') + move + angles['pelvis'] @ (hip-pos('pelvis'))
        target = V((s*.195,ankle.y,.258 if s<0 else -.462))
        if name == 'Walk':
            phase = tau*f/40
            target.z += s*.175*sin(phase)
            target.y += .105*max(0,-s*sin(phase))**2
        target += V((0,.39,.15) if s<0 else (0,.19,-.02))*tuck
        target.z += (.02 if s<0 else .52)*fall
        target.y += .01*sin(min(1,fall*1.45)*tau*.5)
        direction = (target-start).normalized()
        pole = V((s*(.34 if s<0 else .76),fall,1-fall))
        pole = (pole-direction*pole.dot(direction)).normalized()
        a,b = (knee-hip).length,(ankle-knee).length
        d = min(a+b-.0001, (target-start).length)
        along = (a*a-b*b+d*d)/(2*d)
        bend = start + along*direction + sqrt(max(0,a*a-along*along))*pole
        angles['thigh'+suffix] = (knee-hip).rotation_difference(bend-start)
        angles['calf'+suffix] = (ankle-knee).rotation_difference(start+direction*d-bend)
        angles['foot'+suffix] = pitch(-72*fall+24*tuck) @ yaw(s*(8 if s<0 else 46))
    for pb in rig.pose.bones:
        rest = pb.bone.matrix_local.to_quaternion()
        parent = angles[pb.parent.name] if pb.parent else Q()
        absolute = angles.setdefault(pb.name, parent)
        q = rest.inverted() @ parent.inverted() @ absolute @ rest
        if f and q.dot(pb.rotation_quaternion)<0:
            q.negate()
        pb.rotation_quaternion = q
        pb.keyframe_insert('rotation_quaternion', frame=f, group=pb.name)
        if pb.name == 'pelvis':
            pb.location = rest.inverted() @ move
            pb.keyframe_insert('location', frame=f, group=pb.name)

ad = rig.animation_data_create()
actions = {}
for name, keys in clips.items():
    action = bpy.data.actions.new(name)
    action.use_fake_user = True
    actions[name] = ad.action = action
    for frame in range(keys[-1][0]+1):
        pose(name,frame,interpolate(keys,frame))

scene.frame_start = 0
scene.frame_end = 90
ad.action = actions['Idle']
scene.frame_set(0)
bpy.ops.export_scene.fbx(filepath=str(out), object_types={'ARMATURE','MESH'},
    axis_forward='-Z', axis_up='Y', apply_unit_scale=True, apply_scale_options='FBX_SCALE_UNITS',
    add_leaf_bones=False, bake_anim=True, bake_anim_use_nla_strips=False,
    bake_anim_use_all_actions=True, bake_anim_simplify_factor=0, mesh_smooth_type='FACE',
    path_mode='COPY', embed_textures=True)
print('WEATHERED EXPORTED',out,flush=True)

def aim(obj, at):
    obj.rotation_euler = (V(at)-obj.location).to_track_quat('-Z','Y').to_euler()

scene.world = bpy.data.worlds.new('Overcast')
scene.world.color = (.14,.15,.18)
scene.render.engine = 'CYCLES'
scene.cycles.samples = 6
scene.cycles.use_denoising = True
scene.cycles.max_bounces = 3
scene.render.resolution_percentage = 100
scene.render.resolution_x = scene.render.resolution_y = 960
scene.view_settings.look = 'AgX - Medium High Contrast'
bpy.ops.object.camera_add(location=(-7,-2,1.4))
cam = scene.camera = bpy.context.object
cam.data.type = 'ORTHO'
cam.data.ortho_scale = 2.12
aim(cam,(0,-.07,.88))
for loc,power,tint in [((1.5,-2.1,3.2),185,(1,.83,.66)),((-1,1,2.7),230,(1,.86,.76)),((-2,-2,1),70,(.67,.8,1))]:
    bpy.ops.object.light_add(type='AREA',location=(loc[1],-loc[0],loc[2]))
    lamp = bpy.context.object
    lamp.data.energy = power
    lamp.data.color = tint
    lamp.data.size = 1.25
    aim(lamp,(0,0,.95))
for name,frame in [('Idle',0),('Jab',5)]:
    ad.action = actions[name]
    scene.frame_set(frame)
    scene.render.filepath = str(proof/('Weathered-'+name+'.png'))
    bpy.ops.render.render(write_still=True)
