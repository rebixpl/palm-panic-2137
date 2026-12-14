"""Frame each Blender landmark at comparable scale in a studio overview."""
import bpy, math, os
from mathutils import Vector, Matrix
s=bpy.context.scene
s.render.engine='CYCLES';s.cycles.samples=6;s.cycles.use_denoising=True
s.render.resolution_x=1800;s.render.resolution_y=1000;s.render.resolution_percentage=100
s.world=bpy.data.worlds.new("Softbox");s.world.color=(.5,.57,.72)
s.world.use_nodes=True
s.world.node_tree.nodes.get('Background').inputs[0].default_value=(.48,.57,.73,1)
s.world.node_tree.nodes.get('Background').inputs[1].default_value=.65
bpy.ops.object.camera_add(location=(0,-55,19))
cam=bpy.context.object;s.camera=cam;cam.data.type='ORTHO';cam.data.ortho_scale=42
cam.rotation_euler=(-cam.location).to_track_quat('-Z','Y').to_euler()
vertical=cam.rotation_euler.to_matrix()@Vector((0,1,0))
for pos,power in [((-8,-14,18),7500),((15,1,12),3100)]:
    bpy.ops.object.light_add(type='AREA',location=pos)
    lamp=bpy.context.object;lamp.rotation_euler=(-lamp.location).to_track_quat('-Z','Y').to_euler()
    lamp.data.energy=power;lamp.data.shape='DISK';lamp.data.size=14
for col in bpy.data.collections:
    if col.name.startswith(('dash','steer')):col.hide_render=True
bpy.context.view_layer.update()
for i,name in enumerate(['riviera','marlin','flamingo','control','hangar','cinema','spire','coconut']):
    col=bpy.data.collections[name]
    for ob in col.objects:
        if ob.location.z < -4:ob.hide_render=True
    pts=[o.matrix_world@Vector(p) for o in col.objects for p in o.bound_box]
    lo=Vector(min(p[j] for p in pts) for j in range(3));hi=Vector(max(p[j] for p in pts) for j in range(3))
    lo.z=max(lo.z,-.6)
    size=8.6/max(hi-lo)
    center=Vector(((i%4-1.5)*10.4,0,0))+vertical*((.5-i//4)*11.3)
    mat=Matrix.Translation(center)@Matrix.Rotation(.43 if i!=1 else 1.12,4,'Z')@Matrix.Scale(size,4)@Matrix.Translation(-(lo+hi)*.5)
    for o in col.objects:
        o.matrix_world=mat@o.matrix_world
s.render.filepath=os.path.join(os.path.dirname(os.path.dirname(__file__)),'build','city-check.png')
bpy.ops.render.render(write_still=True)
