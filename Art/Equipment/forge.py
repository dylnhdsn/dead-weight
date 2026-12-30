"""Blender 4.1 -b ../Peasant/Peasant.blend -P forge.py -- render
Study units are converted to centimeters once, before writing the meshes."""
from pathlib import Path
import bpy,bmesh,random,sys
from math import *
from mathutils import Vector as V, Quaternion
P=Path(__file__).resolve().parent
S=bpy.context.scene; D=bpy.data
assert Path(D.filepath).stem=='Peasant'
rig=D.objects['Armature'];rig.data.pose_position='REST'
bpy.context.preferences.filepaths.save_version=0
bpy.ops.object.select_all(action='DESELECT')
group=D.collections.new('Salt Oath | Armor'); S.collection.children.link(group)
rng=random.Random(23)
pal=dict(abyss='130f16',ink='221d25',iron='383944',dark='242531',steel='656875',temper='898b99',silver='b7b6bd',edge='f2e8db',bone='d9bc92',ivory='ffe6bb',ochre='956137',gold='cf9c58',gilt='f5ce83',bronze='765032',ox='50372a',strap='633a2a',oak='402323',leather='331c1b',wine='4b111d',blood='812231',red='a22c37',light='bc4344',blackred='2e111d',thread='db9f66',gem='bd2e22',rust='8f543d')
materials=[];lookup={}
for name,metal,rough,colors in [('Burnished bronze',.77,.35,'bronze gold gilt ochre'),('Damask',0,.79,'red light wine blood blackred thread'),('Horn',0,.39,'bone ivory'),('Hide',0,.58,'strap oak ox leather rust'),('Enamel',.32,.2,'gem'),('Steel',.69,.37,'iron dark steel temper silver edge ink abyss')]:
    for c in colors.split():lookup[c]=len(materials)
    mat=D.materials.new('Oath | '+name); materials.append(mat); mat.use_nodes=True
    nt=mat.node_tree; shader=nt.nodes.get('Principled BSDF')
    shader.inputs['Metallic'].default_value=metal;shader.inputs['Roughness'].default_value=rough
    vc=nt.nodes.new('ShaderNodeVertexColor');vc.layer_name='Patina';vc.location=(-410,370)
    nt.links.new(vc.outputs[0],shader.inputs['Base Color'])
    noise=nt.nodes.new('ShaderNodeTexNoise');noise.location=(-620,-80);noise.inputs['Scale'].default_value=2.6
    noise.inputs['Detail'].default_value=5
    tc=nt.nodes.new('ShaderNodeTexCoord');tc.location=(-875,-90);nt.links.new(tc.outputs['Object'],noise.inputs['Vector'])
    bump=nt.nodes.new('ShaderNodeBump');bump.location=(-270,-100);bump.inputs['Distance'].default_value=.022;bump.inputs['Strength'].default_value=.32
    nt.links.new(noise.outputs['Fac'],bump.inputs['Height']);nt.links.new(bump.outputs[0],shader.inputs['Normal'])
verts=[];faces=[];mats=[];colors=[];smooth=[]
def W(p):return ((p[0]-265)*.289,p[1]*.289,(705-p[2])*.289)
def pt(p,c,v=1):
    verts.append(W(p)); h=pal[c];tone=v*rng.uniform(.93,1.045)
    colors.append(tuple(min(1,int(h[j:j+2],16)*tone/255) for j in (0,2,4)))
    return len(verts)-1
def poly(ids,c,soft=True):
    faces.append(ids);mats.append(lookup[c]);smooth.append(soft)
def loft(rows,c,soft=True):
    # Closed rings. Either a pigment per row or one per vertex across each row.
    for i,row in enumerate(rows):
        col=c[i] if type(c)==list else c
        cs=col if type(col)==tuple else [col]*len(row)
        ids=[pt(p,cc) for p,cc in zip(row,cs)]
        if i:
            for j in range(len(ids)):poly((last[j-1],last[j],ids[j],ids[j-1]),cs[j],soft)
        else:poly(ids[::-1],cs[0],False)
        last=ids
    poly(ids,cs[0],False)
def angles(n):return [tau*j/n for j in range(n)]
X,Y,Z=V((1,0,0)),V((0,1,0)),V((0,0,1))
def rod(path,r,c,n=8,axis=None,aspect=1,soft=True):
    path=list(map(V,path));rows=[]
    x=V(axis) if axis!=None else None
    for i,p in enumerate(path):
        z=(path[min(len(path)-1,i+1)]-path[max(0,i-1)]).normalized()
        if x==None or abs(x.dot(z))>.97:x=X if abs(z.x)<.9 else Y
        y=z.cross(x).normalized();x=y.cross(z)
        radius=r[i] if type(r)==list else r
        rows.append([p+radius*(x*cos(a)+y*sin(a)*aspect) for a in angles(n)])
    loft(rows,c,soft)
def jewel(p,r,c='gold',n=8):
    p=V(p);r=V((r,r,r) if type(r) in [float,int] else r)
    loft([[p+V((r.x*cos(a)*cos(b),r.y*sin(a)*cos(b),r.z*sin(b))) for a in angles(n)] for b in [-1.46,-.76,0,.76,1.46]],c)
def blend(a,b,t):return V(a).lerp(V(b),t)
def spline(ctrl,n=3):
    q=list(map(V,ctrl));res=[]
    for i in range(len(q)-1):
        a,b,c,d=q[max(i-1,0)],q[i],q[i+1],q[min(i+2,len(q)-1)]
        for j in range(n):
            u=j/n;res.append(.5*(2*b+(c-a)*u+(2*a-5*b+4*c-d)*u*u+(3*b-a-3*c+d)*u**3))
    return res+[q[-1]]
def finish(name,bone):
    me=D.meshes.new(name);me.from_pydata(verts,[],faces)
    ob=D.objects.new(name,me);group.objects.link(ob)
    for m in materials:me.materials.append(m)
    me.polygons.foreach_set('material_index',mats);me.polygons.foreach_set('use_smooth',smooth)
    attr=me.color_attributes.new(name='Patina',type='FLOAT_COLOR',domain='POINT')
    attr.data.foreach_set('color',[v for col in colors for v in (*[a**2.2 for a in col],1)])
    me.update()
    bm=bmesh.new();bm.from_mesh(me)
    bmesh.ops.recalc_face_normals(bm,faces=list(bm.faces))
    bmesh.ops.triangulate(bm,faces=list(bm.faces));bm.to_mesh(me);bm.free();me.update()
    assert not me.validate(verbose=True)
    assert all(len(f.vertices)==3 and f.area>0 for f in me.polygons)
    ob.vertex_groups.new(name=bone).add(list(range(len(verts))),1,'REPLACE')
    ob.modifiers.new('Rigid mount','ARMATURE').object=rig
    ob['socket']=bone
    with (P/(name+'.obj')).open('w',encoding='ascii') as f:
        for v,col in zip(me.vertices,colors):f.write('v %.6f %.6f %.6f %.5f %.5f %.5f\n'%(*v.co,*col))
        for face in me.polygons:f.write('f %d %d %d\n'%tuple(k+1 for k in face.vertices))
    print(name,bone,len(verts),len(me.polygons),flush=True)
    for ls in (verts,colors,mats,smooth,faces):ls.clear()
for item in ['Sword','Shield','Crown','Mantle','Quarrel']:
    source=P/(item+'.py')
    if source.exists():exec(compile(source.read_text('utf8'),str(source),'exec'))
if 'render' in sys.argv:
    exec(compile((P/'studio.py').read_text(),'studio.py','exec'))
