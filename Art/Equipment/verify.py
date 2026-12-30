"""Run in Blender with SaltOath.blend open to check the five socket meshes."""
import bpy,math
from pathlib import Path
P=Path(__file__).resolve().parent
for obj in bpy.data.collections['Salt Oath | Armor'].objects:
    name=obj.name
    mesh=obj.data
    assert obj.modifiers[0].object==bpy.data.objects['Armature']
    assert len(obj.vertex_groups)==1 and obj.vertex_groups[0].name==obj['socket']
    colors=mesh.color_attributes['Patina'].data
    nv=nf=0
    for line in (P/(name+'.obj')).read_text('ascii').splitlines():
        kind,*vals=line.split()
        if kind=='v':
            assert len(vals)==6
            x,y,z,r,g,b=map(float,vals)
            assert all(0<=k<=1 for k in (r,g,b))
            assert all(abs(a-b)<1.e-5 for a,b in zip((x,y,z),mesh.vertices[nv].co))
            assert all(abs(a**2.2-b)<.0001 for a,b in zip((r,g,b),colors[nv].color))
            assert obj.vertex_groups[0].weight(nv)==1
            nv+=1
        else:
            assert kind=='f' and len(vals)==3
            face=mesh.polygons[nf]
            assert [int(k)-1 for k in vals]==list(face.vertices)
            assert face.area>0
            nf+=1
    assert nv==len(mesh.vertices) and nf==len(mesh.polygons)
    print('PASS',name,obj['socket'],nv,nf)
for im in bpy.data.images:
    if im.source=='FILE': assert Path(bpy.path.abspath(im.filepath)).is_file(),im.name
