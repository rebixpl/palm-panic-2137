"""Little Saint James. Projected metres, north up. Elevation is artistic."""
import sys,os,json,bpy,math,random
sys.path.insert(0,os.path.dirname(__file__))
sys.dont_write_bytecode=True
import garage as g
from garage import box,mesh,bar,root,scene
from mathutils import Vector,geometry,kdtree
random.seed(2137)
g.collection=bpy.data.collections.new("island")
scene.collection.children.link(g.collection)
data=json.load(open(os.path.join(root,'art','shore.json')))
coast=[Vector((x,-z)) for x,z in data['coast']]
n=len(coast)
tree=kdtree.KDTree(n)
for j,p in enumerate(coast):tree.insert(p.to_3d(),j)
tree.balance()
def height(x,y):
    d=tree.find((x,y,0))[2]
    return min(d*.26,5+15*math.exp(-((x+180)**2+(y-20)**2)/11000)+10*math.exp(-((x-80)**2+(y+28)**2)/6300))
grid=[Vector((x,y)) for x in range(-460,390,10) for y in range(-350,440,10)]
v,_,faces,*_=geometry.delaunay_2d_cdt(coast+grid,[],[list(range(n))],1,.001)
points=[(p.x,p.y,height(*p)-.08) for p in v]
groups=[[] for _ in range(5)]
for face in faces:
    z=sum(points[k][2] for k in face)/3
    groups[0 if z<2.8 else 1 if z<4 else 2 if z<6 else random.choice([3,4])].append(face)
for color,fs in zip([0xffdb91,0xacc966,0x73ad51,0x458858,0x428253],groups):
    mesh("Shore",points,fs,color)
for x,z,w,h in data['buildings']:
    y=-z
    if y>240 and x<0:continue
    level=height(x,y)
    if -350<x<-330 and z>180:
        for i in range(9):box((x,y,level+i*.85),(11,11,.86),0xf9eed7 if i%2 else 0x2879bd)
        box((x,y,level+7.5),(12,12,.72),0xfbe9cc)
        g.ball((x,y,level+7.6),(4.2,4.2,3.8),0xeeb644)
        for d in [-5,5]:
            for a in [-5,5]:bar((x+d,y+a,level),(x+d,y+a,level+8),.4,0xffefcc)
        continue
    H=level+(6 if w>16 else 3.6)
    box((x,y,H/2),(w,h,H),0xffedcf)
    box((x,y,H-1.6),(w+.1,h+.1,1.6),0x22657a)
    box((x,y,H),(w+1,h+1,.45),0xfff9e3)
    mesh('Hip roof',[(x+dx*(w/2+.5),y+dy*(h/2+.5),H)for dx,dy in [(-1,-1),(1,-1),(1,1),(-1,1)]]+[(x,y,H+min(w,h)*.33)],[(j,(j+1)%4,4)for j in range(4)],0x53c8bb)
    for d in [-1,1]:
        for a in [-1,1]:box((x+d*w*.49,y+a*h*.49,H/2),(.42,.42,H),0xffefd7)
bpy.context.view_layer.update()
g.export(g.collection)
bpy.context.preferences.filepaths.save_version=0
bpy.ops.wm.save_as_mainfile(filepath=os.path.join(root,'art','Island.blend'),compress=True)
