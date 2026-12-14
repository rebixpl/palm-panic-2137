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
        box((x,y-10,level-.22),(22,18,.4),0xfff0cf)
        for j in range(9):box((x,y-7-j*1.25,level+.012),(11,.53,.03),0xc75146)
        for d in [-1,1]:
            box((x,y+d*5.53,level+2.35),(3.4,.15,4.7),0x95562e)
            bar((x,y+d*5.54,level+4.7),(x,y+d*5.64,level+4.7),1.69,0xb6753d)
            for j in range(15):
                a=j*math.pi/14
                bar((x+1.7*math.cos(a),y+d*5.61,level+4.7+1.7*math.sin(a)),(x+2.41*math.cos(a),y+d*5.61,level+4.7+2.41*math.sin(a)),.154,0x2458ad if j%2 else 0xfff3e5)
            for h in [1.3,3.8]:box((x,y+d*5.68,level+h),(3.25,.13,.21),0x392745)
            for j in range(6):box((x+d*5.55,y-5+j*1.88,level+3.4),(.16,.11,6.8),0xfff6e2)
        continue
    H=level+(6 if w>16 else 3.6)
    box((x,y,H/2),(w,h,H),0xffedcf)
    box((x,y,H-1.6),(w+.1,h+.1,1.6),0x22657a)
    box((x,y,H),(w+1,h+1,.45),0xfff9e3)
    # Shaded balconies, individual mullions, awnings and veranda rails.
    for d in [-1,1]:
        box((x,y+d*(h/2+.63),H-2.51),(w+1,1.49,.18),0xf9dfaa)
        box((x,y+d*(h/2+1.23),H-1.6),(w+.79,.09,.11),0x593d38)
        for j in range(max(2,round(w/2))+1):
            X=x-w/2+j*w/max(2,round(w/2))
            box((X,y+d*(h/2+.09),H-1.55),(.19,.21,2.7),0xffefd7)
            box((X,y+d*(h/2+1.23),H-2.04),(.08,.08,.92),0x754936)
        box((x+d*w*.51,y,H-1.78),(.18,h*.91,.15),0xffdfae)
    mesh('Hip roof' ,[(x+dx*(w/2+.5),y+dy*(h/2+.5),H)for dx,dy in [(-1,-1),(1,-1),(1,1),(-1,1)]]+[(x,y,H+min(w,h)*.33)],[(j,(j+1)%4,4)for j in range(4)],0x53c8bb)
    for d in [-1,1]:
        for a in [-1,1]:box((x+d*w*.49,y+a*h*.49,H/2),(.42,.42,H),0xffefd7)
bpy.context.view_layer.update()
g.export(g.collection)
bpy.context.preferences.filepaths.save_version=0
bpy.ops.wm.save_as_mainfile(filepath=os.path.join(root,'art','Island.blend'),compress=True)
