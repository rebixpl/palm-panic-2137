"""Studio turntable contact sheet for QA, never alters the saved garage."""
import bpy,math,os
from mathutils import Vector, Matrix
from math import pi
s=bpy.context.scene
s.render.engine='CYCLES'
s.cycles.samples=6
s.cycles.use_denoising=True
s.render.resolution_x=1800;s.render.resolution_y=1560;s.render.resolution_percentage=100
s.world=bpy.data.worlds.new("Softbox");s.world.color=(.5,.57,.72)
s.world.use_nodes=True
s.world.node_tree.nodes.get('Background').inputs[0].default_value=(.58,.65,.82,1)
s.world.node_tree.nodes.get('Background').inputs[1].default_value=.65
for m in bpy.data.materials:
    if m.name.endswith('_4'):
        m.use_nodes=True;nt=m.node_tree;out=nt.nodes.get("Material Output")
        glass=nt.nodes.new("ShaderNodeBsdfTransparent");glass.inputs[0].default_value=(.61,.79,.87,1)
        nt.links.new(glass.outputs[0],out.inputs[0])
bpy.ops.object.camera_add(location=(0,-26,10))
cam=bpy.context.object;s.camera=cam;cam.data.type='ORTHO';cam.data.ortho_scale=18
cam.rotation_euler=(-cam.location).to_track_quat('-Z','Y').to_euler()
vertical=cam.rotation_euler.to_matrix()@Vector((0,1,0))
for pos,power in [((-6,-6,12),2600),((8,2,7),1600)]:
    bpy.ops.object.light_add(type='AREA',location=pos)
    lamp=bpy.context.object;lamp.rotation_euler=(-lamp.location).to_track_quat('-Z','Y').to_euler()
    lamp.data.energy=power;lamp.data.shape='DISK';lamp.data.size=9
bpy.data.collections['Assembled wheels'].hide_render=True
names=['wagon','corolla','chili','bus','wheel']
for i,name in enumerate(names):
    col=bpy.data.collections[name];col.hide_render=True
    for ob in col.objects:ob.location.x-=(i-2)*3.2
bpy.context.view_layer.update()
def add(col,mat):
    for ob in bpy.data.collections[col].objects:
        obj=ob.copy();s.collection.objects.link(obj)
        obj.matrix_world=mat@ob.matrix_world
for i,name in enumerate(names[:-1]):
    for j,yaw in enumerate([2.31,pi/2,-.68]):
        p=Vector(((j-1)*5.95,0,-1.04))+vertical*((1.5-i)*3.86)
        m=Matrix.Translation(p)@Matrix.Rotation(yaw,4,'Z')
        add(name,m)
        for x in (-.966,.966):
            x*=[.944,.887,1.021,1.011][i]
            for y in (-1.424,1.424):add('wheel',m@Matrix.Translation((x,y,.397)))
s.render.filepath=os.path.join(os.path.dirname(os.path.dirname(__file__)),'build','garage-check.png')
bpy.ops.render.render(write_still=True)
cam.data.ortho_scale=2.06
focus=Vector((.35,0,1.21))+vertical*1.93+Vector((0,0,-1.04))
cam.location=focus+Vector((0,-12,1.52))
cam.rotation_euler=(focus-cam.location).to_track_quat('-Z','Y').to_euler()
s.render.resolution_x=850;s.render.resolution_y=566
s.render.filepath=os.path.join(os.path.dirname(os.path.dirname(__file__)),'build','janek.png')
bpy.ops.render.render(write_still=True)
