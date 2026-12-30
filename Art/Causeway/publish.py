section('End')
name='SM_Causeway'
me=D.meshes.new(name)
me.from_pydata(pts,[],tris)
me.update()
ob=D.objects.new(name,me);S.collection.objects.link(ob)
C.view_layer.objects.active=ob;ob.select_set(True)
for (label,start),end in zip(sections.items(),list(sections.values())[1:]):
    ob.vertex_groups.new(name=label).add(list(range(start,end)),1,'REPLACE')
attr=me.color_attributes.new(name='Patina',type='BYTE_COLOR',domain='POINT')
for elem,c in zip(attr.data,cols):
    elem.color_srgb=(*[p/255 for p in c],1)
me.color_attributes.active_color_index=0
uv=me.uv_layers.new(name='Etching')
for l in me.loops:
    x,y,z=pts[l.vertex_index]
    uv.data[l.index].uv=(x/620,(z+y*.42)/620)
m=D.materials.new('M_Causeway_Unlit');m.use_nodes=True
n=m.node_tree;n.nodes.clear()
vc=n.nodes.new('ShaderNodeVertexColor');vc.layer_name='Patina';vc.location=(-330,45)
em=n.nodes.new('ShaderNodeEmission');em.location=(-60,45)
out=n.nodes.new('ShaderNodeOutputMaterial');out.location=(190,45)
n.links.new(vc.outputs[0],em.inputs[0]);n.links.new(em.outputs[0],out.inputs[0])
me.materials.append(m)
cam=D.objects.new('Causeway proof 17 degrees',D.cameras.new('Quayside'));S.collection.objects.link(cam)
cam.data.type='ORTHO';cam.data.ortho_scale=1290;cam.data.clip_end=12000
cam.rotation_euler=(radians(73),0,0);cam.location=(0,-3200*cos(radians(17)),3200*sin(radians(17))-156);S.camera=cam
S.world=D.worlds.new('Coal');S.world.color=(.0015,.0025,.003)
S.render.engine='CYCLES';S.cycles.samples=4;S.cycles.max_bounces=0;S.cycles.use_denoising=False
S.render.resolution_percentage=100;S.render.resolution_x=2160;S.render.resolution_y=1250
S.view_settings.view_transform='Standard'
S.render.filepath=str(P/'Causeway-Proof.png')
for screen in D.screens:
    for area in screen.areas:
        if area.type=='VIEW_3D':
            a=area.spaces.active;a.clip_end=20000;a.shading.color_type='VERTEX';a.shading.light='FLAT'
            a.region_3d.view_perspective='CAMERA';a.region_3d.view_distance=1800;a.overlay.show_overlays=False
for f in ['causeway.py','wear.py','stains.py','arcade.py','gutter.py','publish.py']:
    D.texts.load(str(P/f),internal=True)
print('Bounds',[(min(ax),max(ax)) for ax in zip(*pts)],'Triangles',len(tris),'Verts',len(pts),flush=True)
bpy.ops.wm.save_as_mainfile(filepath=str(P/(name+'.blend')),relative_remap=True)
if len(tris)<65000:
    bpy.ops.export_scene.fbx(filepath=str(P/(name+'.fbx')),use_selection=True,axis_forward='-Y',axis_up='Z',apply_unit_scale=True,object_types={'MESH'},bake_anim=False,use_triangles=True,colors_type='SRGB',prioritize_active_color=True,mesh_smooth_type='FACE',path_mode='RELATIVE')
    with (P/(name+'.obj')).open('w',newline='\n') as out:
        out.write('# cm | XYZ Z-up | normalized sRGB | counter-clockwise\no SM_Causeway\n')
        for (x,y,z),(r,g,b) in zip(pts,cols):
            out.write('v %.5f %.5f %.5f %.6f %.6f %.6f\n'%(x,y,z,r/255,g/255,b/255))
        for a,b,c in tris:out.write('f %d %d %d\n'%(a+1,b+1,c+1))
bpy.ops.render.render(write_still=True)
