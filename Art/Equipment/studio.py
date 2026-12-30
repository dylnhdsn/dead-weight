# Use the studio lights and actor in the open Peasant file, save as a new scene.
cam=S.camera;cam.data.ortho_scale=220
S.render.resolution_x=1120;S.render.resolution_y=1190;S.render.resolution_percentage=100
S.cycles.samples=6;S.cycles.max_bounces=3
S.render.image_settings.file_format='PNG'
def view(p,target,scale,file):
    cam.location=p;cam.rotation_euler=(V(target)-cam.location).to_track_quat('-Z','Y').to_euler()
    cam.data.ortho_scale=scale;S.render.filepath=str(P/file)
def snap():bpy.ops.render.render(write_still=True)
view((0,-540,105),(-1,0,98),219,'Side.png')
if 'test' not in sys.argv:bpy.ops.wm.save_as_mainfile(filepath=str(P/'SaltOath.blend'),relative_remap=True)
if 'test' in sys.argv:
    S.cycles.samples=2;S.render.resolution_percentage=62
snap()
view((370,-305,178),(6,-5,95),223,'Front.png');snap()
view((-390,-255,215),(-14,0,92),231,'Back.png');snap()
if 'motion' in sys.argv:
    rig.data.pose_position='POSE';S.render.resolution_percentage=55;S.cycles.samples=2
    for name,frame,pan in [('Jab',138,32),('Overhead',177,28),('Guard',242,3)]:
        S.frame_set(frame)
        view((pan,-540,105),(pan,0,98),314,name+'.png');snap()
