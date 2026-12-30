"""Open SM_Causeway.blend and run this script in background mode."""
import bpy
from mathutils import Vector as V
from pathlib import Path
P=Path(__file__).resolve().parent
S=bpy.context.scene
mesh=bpy.data.objects['SM_Causeway']
pos=[];rgb=[];tr=[]
for line in (P/'SM_Causeway.obj').read_text().splitlines():
    f=line.split()
    if f[0]=='v':
        assert len(f)==7
        pos.append(V(tuple(map(float,f[1:4]))))
        rgb.append(tuple(map(float,f[4:])))
    if f[0]=='f':
        assert len(f)==4
        tr.append(tuple(int(i)-1 for i in f[1:]))
assert len(tr)==len(mesh.data.polygons)<65000
assert len(pos)==len(mesh.data.vertices)
assert all(0<=x<=1 for t in rgb for x in t)
assert max(max(abs(a-b) for a,b in zip(c,e.color_srgb)) for c,e in zip(rgb,mesh.data.color_attributes[0].data))<.0001
assert min(min(f) for f in tr)==0 and max(max(f) for f in tr)==len(pos)-1
print('OBJ',len(pos),'points',len(tr),'triangles, sRGB matches Patina',flush=True)
print('Minimum double area',min((pos[b]-pos[a]).cross(pos[c]-pos[a]).length for a,b,c in tr))
def seam(x):
    return {(round(p.y,4),round(p.z,4),c) for p,c in zip(pos,rgb) if p.x==x and p.z>=0}
print('Seam samples',len(seam(-600)),len(seam(600)),'unmatched',len(seam(-600)^seam(600)),flush=True)
assert seam(-600)==seam(600)
S.camera.data.ortho_scale=2450;S.camera.location.x=600
S.render.resolution_x=2450;S.render.resolution_y=760
dup=mesh.copy();dup.location.x=1200;S.collection.objects.link(dup)
S.render.filepath=str(P/'Causeway-Seam.png')
bpy.ops.render.render(write_still=True)
bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.context.scene.unit_settings.system='METRIC';bpy.context.scene.unit_settings.scale_length=.01
bpy.ops.import_scene.fbx(filepath=str(P/'SM_Causeway.fbx'),colors_type='SRGB')
o,=[m for m in bpy.context.scene.objects if m.type=='MESH']
print('FBX',o.name,tuple(o.dimensions),len(o.data.polygons),len(o.material_slots),list(o.data.color_attributes.keys()))
assert len(o.data.polygons)==len(tr) and len(o.material_slots)==1 and len(o.data.color_attributes)==1
print('FBX coordinates',o.matrix_world)
print('Verified')
