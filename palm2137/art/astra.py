"""Flight 2137. Blender axes are X right, Y forward, Z up."""
import bpy,sys,os
from math import sin,cos,pi
sys.path.insert(0,os.path.dirname(__file__))
sys.dont_write_bytecode=True
import garage as g
from garage import box,ball,bar,mesh,sign
from heads import face
def start(name):
    g.collection=bpy.data.collections.new(name)
    g.scene.collection.children.link(g.collection)
def save(x):
    bpy.context.view_layer.update()
    g.export(g.collection)
    for o in g.collection.objects:o.location.x+=x
ink=0x141d33;gold=0xffbc28;mint=0x39e5ce;white=0xfff6df;red=0xc52e41
for i in [5,6]:
    start('sam' if i==5 else 'papa')
    sam=i==5
    face(i,1.51 if sam else 1.68)
    coat=0x263855 if sam else white
    skin=0xd9a57e if sam else 0xf9bd43
    ball((0,0,1.04),(.35,.21,.42),coat)
    if sam:
        box((0,.24,.92),(.84,.16,1.29),ink,0,.065)
        box((0,0,.61),(.8,.65,.15),ink,0,.06)
        bar((0,0,0),(0,0,.61),.077,ink)
        mesh('Collar',[(-.15,-.184,1.33),(.15,-.184,1.33),(0,-.224,.93)],[(0,1,2)],white)
        bar((0,-.226,1.27),(0,-.226,1.04),.037,0x366beb)
    else:
        ball((0,.022,1.96),(.153,.164,.058),white)
        box((0,0,.56),(.65,.39,1.04),white,0,.08)
        bar((0,-.265,1.17),(0,-.265,.84),.025,gold,2)
        bar((-.095,-.265,1.07),(.095,-.265,1.07),.022,gold,2)
    for d in (-1,1):
        if sam:
            bar((.17*d,0,.69),(.18*d,-.47,.65),.14,ink)
            bar((.18*d,-.47,.65),(.18*d,-.49,.07),.11,ink)
        else:
            box((.236*d,-.19,.97),(.12,.068,.88),red,0,.02)
            for z in [.63,.78,1.18]:box((.236*d,-.23,z),(.078,.012,.023),gold,2)
        elbow=(.41*d,-.04,.91)
        hand=(.31*d,-.52,1.01) if sam else (.52*d,-.21,1.39 if d==1 else .82)
        bar((.25*d,0,1.23),elbow,.121,coat)
        bar(elbow,hand,.106,coat)
        ball(hand,(.082,.071,.112),skin)
    save(-26 if sam else 26)
start('jumbo')
# Tapered pressurised cabin, rising tail cone and rounded nose.
sections=[(-28,.17,2.1),(-23,1.29,1.3),(-17,2.73,.14),(-14,2.95,0),(17,2.95,0),(21,2.77,-.05),(24,2.1,-.38),(26,1.31,-.71),(27,.22,-.78)]
vs=[];fs=[]
for j,(y,r,h) in enumerate(sections):
    for k in range(32):
        a=k*pi/16
        vs.append((r*cos(a),y,h+r*sin(a)))
        l=j*32+k;m=j*32+(k+1)%32
        if j:fs.append((l-32,l,m,m-32))
fs.extend([tuple(range(32)),tuple(range(len(vs)-32,len(vs)))])
f=mesh('Fuselage',vs,fs,0xeaf0ff)
for p in f.data.polygons:p.use_smooth=True
for d in (-1,1):
    for y in range(-13,18):
        box((d*2.9,y,.56),(.14,.46,.54),ink,0,.067)
    box((d*2.94,1.6,-.21),(.07,31,.27),0x079fad)
    for y in (-13,13):
        box((d*2.95,y,.28),(.11,1.02,2.2),0xadc2db,0,.04)
    bar((0,23.91,.73),(d*2.16,22.26,.75),.42,ink)
    for back in (False,True):
        width=10 if back else 30
        y=-20 if back else 0
        z=1.6 if back else -.92
        verts=[(x*d,y+v,z+h) for x,v,h in [(1,5,0),(width,-8,2),(width,-10,2),(1,-5,0)]]
        mesh('Swept aerofoil',verts+[(x,y,z-.43) for x,y,z in verts],[(0,1,2,3),(7,6,5,4),(0,4,5,1),(1,5,6,2),(2,6,7,3),(3,7,4,0)],0xb6cadd,0,.09)
    bar((d*30,-9,1),(d*30.6,-10,3.8),.37,0xff4278)
    ball((d*30.6,-10,3.8),(.23,.35,.23),red if d<0 else mint,2)
    for x in (9,18):
        y=5-(x-9)*.39;z=-2.4+(x-9)*.06
        box((d*x,y-2,z+1.4),(.59,4,2.5),0x79849c)
        bar((d*x,y-5,z),(d*x,y,z),1.69,0x13809b)
        bar((d*x,y+.02,z),(d*x,y-.13,z),1.71,0xbdcbd8)
        bar((d*x,y+.05,z),(d*x,y+.08,z),1.45,ink)
        bar((d*x,y-5.06,z),(d*x,y-5.12,z),1.23,ink)
        ball((d*x,y+.1,z),(.41,.37,.41),0x9097ac)
    for y in (-5,18):
        x=d*(4 if y<0 else .44)
        bar((x,y,-1),(x,y,-4.58),.17,ink)
        bar((x-.35,y,-4.54),(x+.35,y,-4.54),.59,ink)
mesh('Tail',[(-.22,-25,2),(-.22,-23,11),(-.22,-19,11),(-.22,-12,2),(.22,-25,2),(.22,-23,11),(.22,-19,11),(.22,-12,2)],[(0,1,2,3),(4,7,6,5),(0,4,5,1),(1,5,6,2),(2,6,7,3),(3,7,4,0)],0xf23572)
sign((0,-25.1,3.1),'2137',.56,white,True,2)
save(0)
start('flightdeck')
box((0,1.35,-.84),(4.5,.9,1.02),ink,0,.064)
box((0,1.29,-.306),(4.67,.94,.13),0x344256,0,.035)
for d in (-1,1):
    bar((2*d,.95,-.31),(1.6*d,.45,1.07),.11,ink)
    bar((.065*d,1.63,-.26),(.084*d,1.01,1.05),.046,ink)
    box((d*2.08,.46,-.62),(.22,1.62,.76),ink)
    for x in (.47,1.19):
        box((x*d,.89,-.676),(.64,.08,.54),0x09121e,0,.021)
        for j in range(6):
            box((x*d,.843,-.545-j*.055),(.16+.27*abs(sin(j+x)),.02,.016),mint if j%3 else gold,2)
    for j in range(12):
        box((d*(.2+j*.125),.806,-.317),(.094,.052,.034),mint if j%3 else 0xfe8736,2)
box((0,.75,1.09),(4.3,1.76,.32),ink)
box((0,.78,-.685),(.23,.26,.41),0x23505b,0,.026)
sign((0,.804,-.393),'VICE AIR     /     2137',.067,white,True,2)
save(0)
start('cabin')
# Two fictional travellers on the front row, looking toward the flight deck.
box((0,0,-.08),(5,8,.16),0x445470)
box((0,0,2.52),(5,8,.16),white)
for d in (-1,1):
    box((d*2.35,0,1.25),(.25,8,2.5),0xd2dae5)
    for j in range(5):
        box((d*2.19,1.6-j*1.23,1.51),(.12,.63,.83),0x7ad4fa,2,.05)
    box((d*1.32,0,2.1),(1.6,8,.51),0xbfc6d7,0,.105)
    box((d*.58,0,1.84),(.08,8,.058),mint,2)
box((0,-3.9,1.25),(5,.1,2.5),0x293449)
for row in range(3):
    for x in (-1.64,-.74,.74,1.64):
        y=-row*1.21
        box((x,y-.23,1.02),(.84,.24,1.39),0x24427b,0,.11)
        box((x,y-.076,1.51),(.72,.15,.41),0xe8ecf1,0,.06)
        box((x,y+.13,.53),(.84,.77,.21),0x285699,0,.08)
        box((x,y,.26),(.58,.52,.52),ink)
        for side in (-1,1):box((x+side*.4,y+.13,.79),(.081,.68,.093),ink,0,.034)
for j,x in enumerate((-.74,-1.64)):
    c=[0xb96e46,0xca8460][j];shirt=[0x1f968b,0xdd6842][j]
    ball((x,.13,1.01),(.294,.195,.437),shirt)
    ball((x,.15,1.57),(.202,.208,.253),c)
    ball((x,.13,1.733),(.212,.21,.139),0x241d24)
    ball((x,.346,1.54),(.047,.046,.069),c)
    if j:ball((x,.242,1.422),(.174,.132,.107),0x392730)
    box((x,.36,1.456),(.105,.015,.022),ink)
    for d in (-1,1):
        ball((x+d*.082,.346,1.608),(.067,.029,.045),ink if j else white)
        ball((x+d*.082,.369,1.608),(.023,.011,.029),ink)
        bar((x+d*.222,.12,1.22),(x+d*.32,.24,.89),.079,shirt)
        bar((x+d*.32,.24,.89),(x+d*.17,.49,.93),.065,c)
        bar((x+d*.128,.12,.728),(x+d*.145,.64,.676),.113,ink)
        bar((x+d*.145,.64,.676),(x+d*.145,.68,.12),.107,ink)
    box((x,.472,.992),(.32,.036,.235),0x142439,0,.018)
    box((x,.49,1.02),(.053,.01,.052),mint,2)
save(9)
bpy.context.preferences.filepaths.save_version=0
bpy.ops.wm.save_as_mainfile(filepath=os.path.join(g.root,'art','Astra.blend'),compress=True)
