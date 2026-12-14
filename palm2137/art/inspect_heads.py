"""Three angles in plain clay and one shaded frontal view, using actual exported meshes."""
import bpy,os,math
from mathutils import Matrix,Vector
s=bpy.context.scene
s.render.engine='CYCLES';s.cycles.samples=6;s.cycles.use_denoising=True
s.render.resolution_x=1440;s.render.resolution_y=1080;s.render.resolution_percentage=100
s.world=bpy.data.worlds.new("Softbox");s.world.color=(.17,.19,.23)
clay=bpy.data.materials.new("Matte");clay.diffuse_color=(.54,.56,.59,1)
for ob in list(s.objects):ob.hide_render=True
bpy.context.view_layer.update()
for row,(name,x,z) in enumerate([('host',2,1.63),('fox',6,1.36),('mc',8,1.63)]):
    col=bpy.data.collections[name]
    for j,a in enumerate((0,.77,1.57,-.19)):
        mat=Matrix.Translation(((j-1.5)*.75,0,(1-row)*.75))@Matrix.Rotation(a,4,'Z')@Matrix.Translation((-x,0,-z))
        for ob in col.objects:
            if j<3 and 'facial anatomy' not in ob.name:continue
            if j==3 and ob.location.z<z-.18 and not ob.name.startswith(('Hairline',name)):continue
            o=ob.copy();s.collection.objects.link(o);o.hide_render=False;o.matrix_world=mat@ob.matrix_world
            if j<3:o.material_slots[0].link='OBJECT';o.material_slots[0].material=clay
bpy.ops.object.camera_add(location=(0,-6,0),rotation=(math.pi/2,0,0))
s.camera=bpy.context.object;s.camera.data.type='ORTHO';s.camera.data.ortho_scale=3
for pos,power in [((-3,-4,4),490),((4,-3,.5),140),((1,1,2),210)]:
    bpy.ops.object.light_add(type='AREA',location=pos)
    lamp=bpy.context.object;lamp.rotation_euler=(-lamp.location).to_track_quat('-Z','Y').to_euler()
    lamp.data.energy=power;lamp.data.size=2.2
s.render.filepath=os.path.join(os.path.dirname(os.path.dirname(__file__)),'build','sculpts.png')
bpy.ops.render.render(write_still=True)
