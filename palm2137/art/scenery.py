"""Blender source for the Palm City kit. Z up, +Y forward, metres."""
import os, sys, bpy
from math import sin, cos, pi, sqrt
from mathutils import Vector
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
sys.dont_write_bytecode=True
import garage as kit
from garage import box, ball, bar, sign, mesh, finish, export, scene, root
ink=0x14182e
blue=0x1d4666
glass=0x21768b
cream=0xffeed3
gold=0xffad39
cherry=0xec395a
pink=0xff478f
ice=0x45ffec
steel=0xb3cad6
dark=0x252c43

def start(name):
    kit.collection=bpy.data.collections.new(name)
    scene.collection.children.link(kit.collection)

def save(x,y):
    bpy.context.view_layer.update()
    export(kit.collection)
    for o in kit.collection.objects:
        o.location+=Vector((x,y,0))

def torus(p,r,t,c,k=0,vertical=False):
    bpy.ops.mesh.primitive_torus_add(major_radius=r,minor_radius=t,major_segments=40,
        minor_segments=8,location=p,rotation=(pi/2 if vertical else 0,0,0))
    return finish(bpy.context.object,c,k,smooth=True)

def drum(p,r,top,h,c,k=0,n=24):
    bpy.ops.mesh.primitive_cone_add(vertices=n,radius1=r,radius2=top,depth=h,location=p)
    return finish(bpy.context.object,c,k)

def arch(p,w,d,h,c,k=0):
    # Floors with rounded ends, long continuous balcony edges.
    x,y,z=p
    r=min(d/2,w/2)
    ring=[(x+s*(w/2-r)+r*cos(pi*(j/10-.5+(s<0))),y+r*sin(pi*(j/10-.5+(s<0)))) for s in (1,-1) for j in range(11)]
    n=len(ring)
    mesh('Streamline',[(a,b,z+t*h/2) for t in (-1,1) for a,b in ring],
        [tuple(reversed(range(n))),tuple(range(n,2*n))]+[(i,(i+1)%n,n+(i+1)%n,n+i) for i in range(n)],c,k)

def plinth(w,d):
    box((0,0,-8),(w,d,16),0x6a5873)
    box((0,0,-.17),(w+.25,d+.25,.38),cream)
    box((0,0,-.58),(w+.16,d+.16,.17),gold,2)

start("riviera")
plinth(26,16)
arch((0,0,2),21,11,4,0xe68c73)
for x in range(-9,10,3):
    box((x,-5.43,1.66),(2.65,.21,3.3),blue)
    box((x,-6.23,1.66),(.24,.24,3.32),cream)
for j in range(5):
    z=3.55+j*3.1
    arch((0,0,z+1.49),21.8,10.7,3.07,0x235574)
    arch((0,0,z),24,13.2,.5,cream)
    arch((0,0,z-.2),24.06,13.26,.105,pink if j%2 else ice,2)
    arch((0,0,z+.87),23.62,12.85,.67,0x43c3b9)
    arch((0,0,z+1.25),23.68,12.92,.1,cream)
    for x in range(-6,7,2):
        box((x,-5.45,z+1.62),(.16,.36,2.95),0xf0b395)
        if (j*7+x)%3==0:box((x+.93,-5.4,z+1.71),(1.6,.15,2.25),0xffb871,2)
arch((0,0,19.12),23.8,12.6,.64,cream)
arch((0,0,19.45),23.76,12.56,.16,ice,2)
arch((0,0,20.44),16,7,1.9,0xec9375)
for x,h in [(-1.55,20),(0,22),(1.55,20)]:
    box((x,-6.65,h/2+1.8),(1.49,1.25,h),0xe48877,0,.15)
    box((x,-7.31,h/2+1.8),(.2,.07,h-.37),cream,2)
box((0,-7.46,15),(12,.55,2.76),ink,0,.26)
sign((0,-7.78,15.1),"RIVIERA",2.32,pink,True,2)
for i in range(3):box((0,-6.42,3.33+i*.32),(10-i,3.2,.21),cream if i!=1 else pink,2 if i==1 else 0)
save(-46,0)

start("marlin")
# Layered, tapered fibreglass hull and twin fabric sails.
for z1,z2,c in [(-.6,.38,blue),(.38,.57,cherry),(.57,1.46,cream),(1.46,1.64,0xa96a47)]:
    vs=[]
    for z in [z1,z2]:
        for j in range(32):
            a=2*pi*j/32
            vs.append((2.29*cos(a)*(1-.48*sin(a))*(.77+.14*z),7.8*sin(a)*(.92+.055*z),z+max(0,sin(a))**4*.54))
    mesh('Hull',vs,[tuple(range(32,64))]+[(j,(j+1)%32,32+(j+1)%32,j+32) for j in range(32)],c)
box((0,-1.76,2.05),(3.36,5.75,1.2),cream,0,.36)
box((0,-1.7,2.38),(3.4,5.73,.5),blue,0,.21)
box((0,-1.7,2.81),(3.63,5.9,.27),cream,0,.12)
bar((0,.6,1.5),(0,.6,17),.115,steel)
bar((0,-6,3.7),(0,.6,3.7),.09,steel)
for d in (-1,1):
    for j in range(12):
        points=[]
        for t in [j/12,(j+1)/12]:
            for q in range(6):
                f=q/5
                points.append((sin(f*pi)*.93*(1-t),.6+d*(.16+f*6.28*(1-t)),3.8+t*12.7))
        mesh('Genoa',points,[(q,q+1,q+7,q+6) for q in range(5)],
             (cherry if d>0 else 0x05bcb0) if j not in (2,3,8) else cream)
    bar((0,6.9*d,1.9),(0,.6,16.75),.03,cream)
    for y in range(-4,3,2):ball((d*2.15,y,1.09),(.11,.29,.26),ink)
save(-21,0)

start("flamingo")
torus((0,0,1.1),4.6,1.32,pink)
for d in [-1,1]:
    for j in range(3):
        wing=ball((d*4.68,j*.92-.87,2.03+j*.26),(1.14,2.08,.72),[0xe62771,0xff5589,0xff86ac][j])
        wing.rotation_euler.x=.27
pts=[(0,-4.43,1.35),(0,-5,2.82),(0,-4.73,4.1),(0,-3.69,5.43),(0,-3.36,6.51),(0,-3.91,7.63),(0,-5.04,8.05)]
curve=bpy.data.curves.new('Neck','CURVE');curve.dimensions='3D';curve.resolution_u=5
curve.bevel_depth=.79;curve.bevel_resolution=3
sp=curve.splines.new('BEZIER');sp.bezier_points.add(len(pts)-1)
for bp,p in zip(sp.bezier_points,pts):
    bp.co=p;bp.handle_left_type=bp.handle_right_type='AUTO'
ob=bpy.data.objects.new('Neck',curve);kit.collection.objects.link(ob)
bpy.context.view_layer.objects.active=ob;ob.select_set(True)
finish(ob,pink)
ball((0,-5.14,8.14),(1.39,1.68,1.41),pink)
ball((0,-6.71,7.97),(.94,1.15,.64),0xffb545)
ball((0,-7.55,7.53),(.71,.65,.82),ink).rotation_euler.x=-.5
for d in (-1,1):
    ball((.81*d,-6.27,8.61),(.89,.42,.64),ink)
    bar((d*.58,-6.67,8.44),(d*.91,-6.67,8.91),.067,ice,2)
    bar((d*1.52,-6.19,8.71),(d*1.22,-4.15,8.58),.13,ink)
bar((-.86,-6.55,8.67),(.86,-6.55,8.67),.11,ink)
save(-6,0)

start("control")
drum((0,0,2),6.2,4,4,cream)
drum((0,0,14),3.7,2.74,22,steel)
for j in range(8):
    a=j*pi/4
    bar((3.65*cos(a),3.65*sin(a),3),(2.78*cos(a),2.78*sin(a),25),.21,blue)
for z,r,t,h,c,k in [(25,3,7,3,cream,0),(26.7,7.8,7.8,.47,cherry,0),(27,7.76,7.76,.18,gold,2),
                    (28.8,5.6,7.05,3.6,blue,3),(30.75,7.76,7.76,.4,cream,0),(31,7.66,7.66,.14,ice,2),
                    (31.7,5.9,4.6,1.36,ink,0),(33,3,2.9,1.52,cream,0)]:
    drum((0,0,z),r,t,h,c,k,16)
for j in range(16):
    a=j*pi/8
    bar((5.65*cos(a),5.65*sin(a),27),(7.17*cos(a),7.17*sin(a),30.65),.115,cream)
    bar((7.53*cos(a),7.53*sin(a),26.91),(7.53*cos(a),7.53*sin(a),28.3),.055,ink)
torus((0,0,28.28),7.55,.064,ink)
ball((0,0,34.1),(2.33,2.33,2.33),cream)
for x in (-4,4):
    bar((x,0,31),(x,0,38),.093,ink)
    ball((x,0,38),(.21,.21,.23),cherry,2)
save(13,0)

start("hangar")
box((0,0,2.15),(25,18,10.5),0x738fa6)
box((0,-9,3.8),(21.3,.3,7.59),ink)
for j in range(8):
    x=(j-3.5)*2.5
    box((x,-9.21,3.58),(2.37,.19,7.1),0x33536c)
    for k in range(3):box((x,-9.35,4.17+k*.8),(2.09,.09,.62),0x6bdbe5,2)
for j in range(21):
    a=pi*j/20
    y0=(13*cos(a),7.31+5.33*sin(a))
    if j:
        mesh("Barrel roof",[(x,y,z) for x,z in [old,y0] for y in (-10,10)],
             [(0,1,3,2)],cream if j%4 else steel)
        mesh("Gable",[(old[0],-9,old[1]),(y0[0],-9,y0[1]),(0,-9,7.31)],[(0,1,2)],blue)
        bar((old[0],-10,old[1]),(y0[0],-10,y0[1]),.16,gold,2)
    old=y0
    if j%2==0:bar((y0[0],-10,y0[1]),(y0[0],10,y0[1]),.09,blue)
for d in (-1,1):
    for j in range(7):box((11.67*d,-9.23,j*1.08+.54),(1.19,.41,1.06),cherry if j%2 else cream)
    ball((d*12,-9,7.78),(.21,.21,.26),cherry,2)
sign((0,-9.14,9.34),"DEL  SOL",2.15,cream,True,2)
save(37,0)

start("cinema")
plinth(25,15)
box((0,0,6),(22,11,12),0x433567,0,.33)
for i in range(-2,1):
    box((0,0,12.5+(2-abs(i))*1.2),(21-5*(2-abs(i)),10,1.3),0x382955)
    box((0,-5.17,13+(2-abs(i))*1.21),(21-5*(2-abs(i)),.31,.2),pink,2)
for x in (-9.8,-7.2,7.2,9.8):
    box((x,-5.71,6),(.6,.81,12),0x9a5c96)
    box((x,-6.14,6),(.19,.11,11.87),ice,2)
for x in range(-5,6,2):
    box((x,-5.62,2.1),(1.85,.29,4.2),blue,3)
    box((x+.86,-5.82,2.08),(.09,.15,4.14),gold)
box((0,-6.17,8.94),(13.8,1.51,3.98),ink,0,.38)
sign((0,-6.97,9.14),"K I N O",3.17,pink,True,2)
for j in range(2):box((0,-6.27,4.32+j*2.44),(17,5.27,.28),pink if j==0 else ice,2,.113)
box((0,-6.55,5.52),(16.6,4.41,2.2),0xffdca1,2)
sign((0,-8.84,5.53),"OSTATNI  KURS",1.56,ink)
for d in (-1,1):
    for j in range(5):ball((d*(5.6+j*.72),-8.94,4.34),(.13,.13,.13),cream,2)
save(-39,31)

start("spire")
plinth(21,19)
for z,r,h in [(0,9,10),(10,7.85,27),(37,6.18,12),(49,4.25,8)]:
    drum((0,0,z+h/2),r,r,h,0x302659,7,12)
    for j in range(12):
        a=j*pi/6
        bar((r*cos(a),r*sin(a),z),(r*cos(a),r*sin(a),z+h),.16,0x776a98)
        if j%3==0:bar(((r+.18)*cos(a),(r+.18)*sin(a),z),((r+.18)*cos(a),(r+.18)*sin(a),z+h),.099,ice,2)
    for k in range(0,h,3):drum((0,0,z+k),r+.15,r+.15,.23,ink,0,12)
    drum((0,0,z+h),r+.56,r+.56,.61,steel,3,12)
    drum((0,0,z+h-.45),r+.53,r+.53,.24,pink,2,12)
drum((0,0,60),4.3,.33,6,0x413773)
bar((0,0,61),(0,0,70),.15,ice,2)
ball((0,0,70),(.38,.38,.38),cherry,2)
save(-12,31)

start("coconut")
# Tapered trunk, individual leaflets, central ribs and a crown of coconuts.
def trunk(t):return Vector((1.21*t*t,.31*sin(t*pi),t*8))
for i in range(12):
    bar(trunk(i/12),trunk((i+1)/12),.29-i*.012,0x905232 if i%2 else 0x784138)
    drum(trunk(i/12),.325-i*.012,.30-i*.012,.11,0xc08658,0,9)
for i in range(12):
    a=2.4*i
    f=Vector((cos(a),sin(a),0));side=Vector((-sin(a),cos(a),0));z=Vector((0,0,1))
    def leaf(t):return trunk(1)+f*t*(3.25+.41*(i%3))+z*(t*(2.3+.97*(i%3))-4.22*t*t)
    for j in range(8):
        t=j/8;u=t+1/8
        p=leaf(t);q=leaf(u)
        for d in (-1,1):
            o=side*d*(.1+.61*sin((t+.05)*pi))-.28*z+.32*f
            mesh('Palm leaflet',[p,q,q+o*.81,p+o],[(0,1,2,3)],[0x06715a,0x259c60,0x6bbd40][(i+j//4)%3])
for d in (-1,0,1):ball(trunk(1)+Vector((.29*d,.19-abs(d)*.32,-.32)),(.25,.25,.32),0xa36229)
drum((0,0,-7.45),2.65,2.65,14.9,0x775969)
drum((0,0,-.14),2.75,2.75,.34,cream)
drum((0,0,-.42),2.77,2.77,.12,ice,2)
save(9,31)


# Cockpit geometry uses the driver's eye as origin. Each steering column has
# a separate rotating mesh, including the driver's gloves.
def glove(d,i,trim,accent):
    # Elliptical sections along the forearm, then four curled fingers.
    leather=[0x5d4036,0x29374d,0xc32e37,0xf29431][i]
    lining=[0xe9c99a,0x89ecff,0xffeee0,0x472437][i]
    def sweep(name,path,c,axis=(1,0,0)):
        v=[];f=[];n=12
        for j,(x,y,z,w,h) in enumerate(path):
            t=(Vector(path[min(j+1,len(path)-1)][:3])-Vector(path[max(0,j-1)][:3])).normalized()
            b=t.cross(Vector(axis)).normalized()
            a=b.cross(t)
            for k in range(n):
                u=2*pi*k/n
                p=Vector((x,y,z))+a*w*cos(u)+b*h*sin(u)
                v.append((p.x*d,p.y,p.z))
                l=j*n+k;r=j*n+(k+1)%n
                if j:f.append((l-n,r-n,r,l))
        f.extend([tuple(reversed(range(n))),tuple(range(len(v)-n,len(v)))])
        obj=mesh(name,v,[face[::d] for face in f],c)
        for p in obj.data.polygons:p.use_smooth=True
    sweep('Sleeve',[(.329,-.17,-.23,.061,.061),(.262,-.13,-.126,.061,.055),(.223,-.09,-.066,.051,.047),(.214,-.075,-.047,.048,.045)],dark)
    sweep('Gauntlet',[(.231,-.101,-.075,.054,.052),(.216,-.078,-.047,.051,.046),(.203,-.063,-.025,.043,.036)],leather)
    sweep('Piping',[(.223,-.09,-.064,.054,.05),(.22,-.086,-.057,.054,.049)],lining)
    sweep('Palm',[(.207,-.064,-.037,.04,.034),(.199,-.05,-.007,.04,.031),(.192,-.035,.028,.039,.028),(.187,-.028,.057,.032,.024),(.18,-.023,.077,.022,.018)],leather)
    for k in range(4):
        z=.069-.02*k
        x=sqrt(.19**2-z**2)
        r=.0115-k*.0006
        sweep('Grip',[(x+.006,-.039,z,r,r*1.35),(x+.028,-.028,z,r,r*1.37),(x+.035,-.009,z,r,r*1.3),(x+.03,.016,z,r,r),(x+.013,.03,z,r,r),(x-.009,.03,z,r,r),(x-.023,.019,z,r*.7,r*.7)],leather,(0,0,1))
        ball((d*(x+.022),-.041,z),(.011,.005,.007),dark)
    sweep('Opposition',[(.184,-.041,.001,.019,.018),(.16,-.036,.022,.018,.017),(.149,-.027,.049,.016,.015),(.145,-.013,.064,.013,.013),(.148,-.004,.07,.009,.009)],leather)
    # Reinforced panel over the knuckles, with twin contrasting ribs.
    ball((d*.195,-.060,.027),(.031,.01,.028),0x1d2534)
    for k in range(3):
        bar((d*(.183+.01*k),-.072,.014),(d*(.179+.01*k),-.069,.039),.0025,lining)
    box((d*.217,-.134,-.047),(.054,.014,.026),ink,0,.004,(-.53,0,0))
    for k in range(3):box((d*(.205+.012*k),-.145,-.047),(.007,.003,.014),accent,2,0,(-.53,.3,0))

def cabin(i):
    accent=[0x71f7da,0x52bbff,0xff4633,0xffbd36][i]
    trim=[0x975034,0xb6c1d3,0xd53532,0xfa8535][i]
    body=[0x22283a,0x2d394e,0x181827,0x604131][i]
    start("dash"+str(i))
    box((.38,.96,-.54),(2.14,.72,.54),body,0,.088)
    box((.37,.64,-.453),(2.09,.116,.103),trim,0,.038)
    box((.37,.58,-.428),(2.04,.013,.008),accent,2)
    box((.37,.699,-.316),(2.13,.14,.078),body,0,.029)
    # Padded binnacle, stitched dash, demister slots and tweeter grilles.
    for side in (-1,1):
        x=.348*side
        box((x,.884,-.267),(.185,.085,.016),ink,0,.007)
        for k in range(6):
            box((x,.853+.012*k,-.257),(.168,.004,.004),body)
        for j in range(29):
            box((side*(.222+j*.011),.687,-.274),(.007,.002,.003),trim)
        for k in range(5):
            box((side*.504,.772+.014*k,-.267),(.058,.006,.003),ink)
        # Column stalks with end caps and switch markings.
        bar((side*.13,.565,-.336),(side*.266,.551,-.299),.012,ink)
        bar((side*.218,.556,-.312),(side*.271,.551,-.298),.018,dark)
        for k in range(3):
            x=.24+k*.009
            bar((side*x,.553,-.306+k*.002),(side*(x+.002),.553,-.306+k*.002),.019,steel,3)
    # Cowl, defroster and painted hood.
    box((.38,1.52,-.411),(2.02,1.09,.14),0x38bba7,1,.067,(-.087,0,0))
    for x in (-.22,.62):
        bar((x-.27,1.16,-.277),(x+.27,1.21,-.278),.012,ink)
        bar((x,1.185,-.28),(x+.19,1.27,-.28),.008,ink)
    for d,x in [(-1,-.563),(1,1.24)]:
        bar((x,.94,-.35),(x-d*.103,.39,.33),.058,body)
        bar((x-.035*d,.94,-.33),(x-d*.14,.4,.32),.018,trim)
        box((x,.38,-.536),(.116,1.19,.54),body,0,.043)
        box((x,.4,-.277),(.121,1.15,.033),trim,0,.014)
    box((.32,.363,.36),(1.85,.265,.224),body,0,.054)
    for x in [-.12,.744]:box((x,.47,.274),(.56,.084,.093),dark,0,.026)
    # Rear-view mirror. Material 12 samples a second, reversed camera.
    bar((.38,.798,.356),(.38,.505,.411),.014,ink)
    box((.38,.798,.301),(.391,.04,.127),ink,0,.019)
    mesh('Rear camera',[(x,.776,z) for x,z in [(.2,.25),(.56,.25),(.56,.352),(.2,.352)]],[(0,1,2,3)],blue,12)
    box((0,.728,-.307),(.493,.211,.242),ink,0,.056)
    for x in (-.103,.103):
        r=.091
        bar((x,.616,-.296),(x,.607,-.296),r,0x080c1a)
        torus((x,.602,-.296),r,.005,steel,3,True)
        torus((x,.599,-.296),r-.008,.0018,accent,2,True)
        steps=8 if i==2 and x<0 else 6
        for t in range(steps*5+1):
            a=(-120+t*48/steps)*pi/180
            def polar(radius):return (x+radius*sin(a),.597,-.296+radius*cos(a))
            bar(polar(.079),polar(.066 if t%5==0 else .073),.00165 if t%5==0 else .00088,
                cherry if t>steps*4 else cream,2)
            if t%5==0:sign(polar(.054),str(t//5*(1 if x<0 else 50)),.0125,cream,True,2)
        sign((x,.592,-.33),"x1000" if x<0 else "km/h",.012,accent,True,2)
        bar((x,.598,-.296),(x,.582,-.296),.009,steel,3)
    for x in [-.346,.516]:
        box((x,.581,-.311),(.142,.046,.078),ink,0,.014)
        for j in range(5):box((x,.555,-.337+j*.013),(.123,.014,.006),steel,3)
        box((x,.543,-.308),(.013,.009,.071),dark,0,.003)
        box((x,.535,-.308),(.034,.009,.01),steel,3,.003)
    # Recessed hazard key and passenger side trim strip.
    box((.67,.626,-.299),(.307,.031,.064),dark,0,.012)
    sign((.67,.606,-.295),["V70   /   NORDIC","COROLLA","SPORT   GT","PALM   EXPRESS"][i],.02,cream,True,2)
    box((.237,.566,-.308),(.043,.029,.045),ink,0,.006)
    for a,b in [((0,1),(-1,-1)),((-1,-1),(1,-1)),((1,-1),(0,1))]:
        bar((.237+.011*a[0],.549,-.308+.01*a[1]),(.237+.011*b[0],.549,-.308+.01*b[1]),.0019,cherry,2)
    if i==0:
        box((.329,.582,-.33),(.187,.069,.175),steel,3,.019)
        box((.329,.541,-.304),(.163,.024,.094),ink,0,.012)
        sign((.329,.526,-.291),"FALA 21:37",.023,ice,True,2)
        for j in range(13):box((.269+.01*j,.526,-.332),(.006,.004,.012+.013*sin(j)**2),ice,2)
        for d in (-1,1):bar((.329+.057*d,.549,-.382),(.329+.057*d,.503,-.382),.021,dark)
        for j in range(5):
            box((.285+j*.022,.54,-.368),(.019,.01,.012),dark,0,.002)
            box((.285+j*.022,.534,-.368),(.009,.001,.002),ice,2)
        for d in (-1,1):
            torus((.329+.057*d,.503,-.382),.019,.002,steel,3,True)
            box((.329+.057*d,.502,-.368),(.002,.003,.008),ice,2)
    if i==1:
        box((.35,.651,-.234),(.239,.047,.162),ink,0,.016)
        box((.35,.624,-.234),(.22,.009,.139),0x0c533f)
        sign((.35,.617,-.21),"Bolt",.061,0x48ff99,True,2)
        sign((.35,.617,-.263),"JANEK   4.99",.022,cream,True,2)
        box((.589,.762,-.244),(.147,.099,.068),ink,0,.014)
        sign((.589,.708,-.244),"21,37 zl",.029,0x8aff73,True,2)
        for j in range(4):
            box((.275+j*.05,.589,-.348),(.045,.018,.031),ink,0,.004)
            sign((.275+j*.05,.578,-.348),["MAP","TEL","A/C","ECO"][j],.012,accent,True,2)
    if i==2:
        for j in range(3):
            x=.286+.097*j
            bar((x,.794,-.236),(x,.641,-.236),.046,ink)
            torus((x,.635,-.236),.042,.0025,cherry,2,True)
            for k in range(9):
                a=(k-4)*.5
                bar((x+.036*sin(a),.631,-.236+.036*cos(a)),(x+.03*sin(a),.631,-.236+.03*cos(a)),.001,cream,2)
            bar((x,.633,-.236),(x-.025*cos(j*2),.633,-.211),.0025,cream,2)
        sign((.36,.568,-.339),"CHILI    /    GT",.031,cream,True,2)
    if i==3:
        for x in [.29,.384,.478]:
            bar((x,.842,-.29),(x,.842,-.161),.038,cherry if x==.29 else gold)
            drum((x,.842,-.143),.032,.006,.04,cream)
        sign((.37,.565,-.317),"SOS  GRATIS",.03,cream,True,2)
        box((.364,.764,-.254),(.289,.017,.041),steel,3,.007)
    # Instrument warning lights, contrasting seat-side trim and centre stack.
    for j in range(7):
        box((-.039+j*.013,.605,-.228),(.008,.003,.004),accent if j<5 else cherry,2)
    for j in range(2):
        x=.271+j*.124
        bar((x,.582,-.415),(x,.531,-.415),.023,ink)
        torus((x,.529,-.415),.021,.002,steel,3,True)
        sign((x,.526,-.415),["21","23"][j],.016,ice,True,2)
    if i!=0:
        box((.33,.572,-.38),(.167,.015,.029),ink,0,.005)
        sign((.33,.558,-.38),["","AUTO   /   21.5","RACE   /   V6","GRILL   180 C"][i],.016,accent,True,2)
    for x in [-.103,.103]:
        box((x,.588,-.353),(.054,.008,.016),dark,0,.003)
        sign((x,.581,-.353),"SPORT" if i==2 else "AUTO" if x<0 else "TRIP A",.009,accent,True,2)
    save(-9+3*i,-19)
    start("steer"+str(i))
    torus((0,0,0),.19,.019,0x161b29 if i<3 else 0x753e23,0,True)
    torus((0,-.015,0),.192,.004,trim,0,True)
    for k in range(84):
        a=k*pi/42
        bar((.18*sin(a),-.016,.18*cos(a)),(.18*sin(a+.036),-.016,.18*cos(a+.036)),.00125,trim)
    for d in (-1,1):
        box((.111*d,0,-.017),(.142,.037,.048),body,0,.011,(0,.15*d,0))
        box((.112*d,-.021,-.031),(.106,.011,.009),steel,3,.003)
        for k in range(3):box(((.088+k*.015)*d,-.021,-.006),(.009,.005,.006),accent,2)
        glove(d,i,trim,accent)
    box((0,0,-.108),(.054,.033,.153),steel,3,.013)
    box((0,-.016,0),(.159,.066,.116),body,0,.024)
    box((0,-.051,.008),(.111,.006,.043),steel,3,.003)
    box((0,-.055,.008),(.105,.005,.037),ink,0,.002)
    sign((0,-.059,.008),["VOLVO","TOYOTA","GT","XL"][i],.023,cream,True,2)
    box((0,-.02,.191),(.021,.014,.038),accent,2,.003)
    save(-9+3*i,-21)

start("pontoon")
# Streamlined inflatable chambers with an upswept bow and stern waterjet.
sections=[(-2.39,.16,.025),(-2.31,.284,0),(-2.13,.345,0),(-1.6,.358,0),
          (1.38,.358,0),(1.85,.34,.075),(2.18,.27,.15),(2.46,.133,.28),(2.54,.02,.34)]
vs=[(r*cos(j*pi/10),y,h+.91*r*sin(j*pi/10)) for y,r,h in sections for j in range(20)]
for a in range(len(sections)-1):
    for j in range(20):
        l=a*20+j;r=a*20+(j+1)%20
        mesh("Tube",[vs[q] for q in [l,l+20,r+20,r]],[(0,1,2,3)],ink if j>=10 or a==0 else 0xff6723)
for y in [-1.96,-1.81,1.15,1.3]:
    ring=torus((0,y,0),.357,.019,cream,0,True)
    ring.scale.z=.91
for d in (-1,1):
    for y in [-1.38,-.3,.77]:
        box((d*.273,y,.21),(.086,.124,.092),ink,0,.02)
        bar((d*.286,y,.24),(d*.286,y+.37,.24),.023,cream)
    bar((d*.35,-2.1,0),(d*.35,1.55,0),.026,ink)
box((0,0,.314),(.33,3.05,.062),dark,0,.024)
for j in range(14):box((0,-1.39+.21*j,.35),(.295,.073,.015),ink)
bar((0,-2.24,0),(0,-2.47,0),.204,ink)
torus((0,-2.466,0),.192,.02,steel,3,True)
torus((0,-2.49,0),.142,.012,ice,2,True)
for j in range(6):
    bar((0,-2.48,0),(.13*sin(j*pi/3),-2.48,.13*cos(j*pi/3)),.018,steel)
save(8,-18)
for i in range(4):cabin(i)
bpy.context.preferences.filepaths.save_version=0
bpy.ops.wm.save_as_mainfile(filepath=os.path.join(root,'art','PalmCity.blend'),compress=True)
