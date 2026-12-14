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
pearl=0xe7edf3;alloy=0x9caab5;blue=0x093857;teal=0x06bac5;coral=0xff3368
def loft(x,z,rows,color,kind=0):
    vertices=[];faces=[]
    for j,(y,r,h) in enumerate(rows):
        for i in range(48):
            a=i*pi/24
            vertices.append((x+r*cos(a),y,z+h+r*sin(a)))
            l=j*48+i;m=j*48+(i+1)%48
            if j:faces.append((l-48,l,m,m-48))
    obj=mesh('Lathed shell',vertices,faces,color,kind)
    for poly in obj.data.polygons:poly.use_smooth=True
    return obj
def fin(points,thickness,color):
    n=len(points)
    vs=[(x+s*thickness,y,z) for s in (-1,1) for x,y,z in points]
    mesh('Fin',vs,[tuple(range(n)),tuple(range(n,2*n))]+[(i,(i+1)%n,(i+1)%n+n,i+n) for i in range(n)],color,0,.035)
sections=[(-28,.025,1.98),(-27,.45,1.91),(-24,1.16,1.46),(-20,2.1,.68),(-17,2.7,.18),(-14,2.95,0),(17,2.95,0),(19,2.91,0),(21,2.76,-.07),(22.5,2.53,-.19),(24,2.12,-.4),(25,1.78,-.59),(26,1.28,-.73),(26.65,.79,-.79),(27,.12,-.8),(27.01,.001,-.8)]
loft(0,0,sections,pearl)
# Painted belly and pinstripes follow the curved pressure hull.
for lo,hi,c in [(-2.87,-.27,blue),(-.27,-.17,teal),(-.135,-.105,coral)]:
    vs=[];fs=[]
    for j,(y,r,h) in enumerate(sections):
        for k in range(33):
            a=lo+(hi-lo)*k/32
            vs.append(((r+.016)*cos(a),y,h+(r+.016)*sin(a)))
            i=j*33+k
            if k and j:fs.append((i-34,i-33,i,i-1))
    o=mesh('Ocean stripe',vs,fs,c)
    for poly in o.data.polygons:poly.use_smooth=True
fin([(0,-26,1.62),(0,-24.4,11.1),(0,-21.6,11.1),(0,-14,3.8),(0,-10,2.4)],.24,blue)
for d in (-1,1):
    for j in range(43):
        y=-13.6+.76*j
        if min(abs(y-p) for p in (-12,3,13,17))<.8:continue
        for offset,w,h,c in [(0,.395,.57,alloy),(.025,.31,.48,0x102037)]:
            ball((d*(2.895+offset),y,.59),(.055,w/2,h/2),c)
    for y in (-12,3,13,17):
        box((d*2.915,y,.18),(.135,1.02,2.15),0x637789,0,.058)
        box((d*2.945,y,.18),(.103,.953,2.08),pearl,0,.047)
        box((d*3.004,y,.46),(.022,.24,.31),ink,0,.01)
        box((d*3.008,y,-.04),(.028,.33,.06),red)
    for y,z,r in [(8,1.52,.62),(-7,1.38,.29)]:
        o=sign((d*(2.95**2-z**2)**.5,y,z),'VICE AIR' if y>0 else 'VA - 2137',r,blue)
        o.rotation_euler=(pi/2-.51,d*0,d*pi/2)
    # Project the six windscreen panes onto the tapered nose.
    def windshield(u,v):
        y=25.38-3.68*u*u-.94*v
        for (ya,ra,ha),(yb,rb,hb) in zip(sections,sections[1:]):
            if ya<=y<=yb:
                f=(y-ya)/(yb-ya)
                r=ra+(rb-ra)*f+.038
                angle=.028+u*1.08
                return (d*r*sin(angle),y,ha+(hb-ha)*f+r*cos(angle))
    for j in range(3):
        for i in range(6):
            a=j/3+i*.0525
            b=a+.0525
            mesh('Cockpit glazing',[windshield(a,0),windshield(b,0),windshield(b,1),windshield(a,1)],[(0,1,2,3)],0x102336)
    for j,c in enumerate([teal,coral,white]):
        h=4.2+j*1.35
        mesh('Speed tape',[(d*.252,y,z) for y,z in [(-25.45+j*.24,h),(-25.31+j*.24,h+.97),(-17.55-j*1.42,h+2.35),(-16.65-j*1.42,h+1.48)]],[(0,1,2,3)],c)
    # Airfoil sections: span, leading edge, trailing edge, dihedral, thickness
    for tail in (False,True):
        stations=[(1,-17,-24,1.52,.35),(5,-20.4,-25,2.06,.22),(11,-25,-26.7,2.94,.09)] if tail else [(1,6,-6,-.93,.74),(6,3.7,-6.9,-.85,.61),(12,.8,-7.7,-.45,.42),(22,-4.2,-9.6,.64,.26),(30,-8.7,-10.65,2.19,.115),(31,-9.54,-10.81,2.65,.058)]
        def pt(row,u,top=1):
            x,a,b,h,w=row
            return (d*x,a+(b-a)*u,h+w*top*(sin(pi*u)**.52)*(1.43-u))
        for a,b in zip(stations,stations[1:]):
            for side in (-1,1):
                cuts=[0,.022,.09,.102,.3,.56,.67,.681,.83,.844,1]
                for i,(l,r) in enumerate(zip(cuts,cuts[1:])):
                    color=alloy if i in (0,1,7) else 0x5e7181 if i in (2,6,8) else 0xc9d2dd if i<6 else 0xadb9ca
                    mesh('Wing skin',[pt(a,l,side),pt(b,l,side),pt(b,r,side),pt(a,r,side)],[(0,1,2,3)],color)
            if not tail:
                bar(pt(b,.13),pt(b,.96),.018,0x697683)
                if b[0]<30:ball(pt(b,.95,-1),(.2,1.64,.23),alloy)
    fin([(d*30,-8.7,2.15),(d*31.12,-10.2,5.1),(d*31.25,-11,5.17),(d*30.6,-10.85,2.28)],.077,coral)
    ball((d*31.1,-10.23,5.1),(.135,.23,.13),red if d<0 else mint,2)
    for x,y,z in ((9,4.7,-2.61),(18,.45,-1.99)):
        x*=d
        fin([(x,y-4,z+.9),(x,y-4,z+2.5),(x,y-1.6,z+2.2),(x,y,z+1.15)],.26,alloy)
        def tube(rows,c,k=0):loft(x,z,[(y+a,r,0) for a,r in rows],c,k)
        tube([(-6.3,.03),(-5.3,.68),(-3.9,.99)],0x374150,3)
        tube([(-5.21,1.09),(-4.3,1.26),(-3,1.49)],alloy,3)
        tube([(-5.21,1.09),(-5.18,.77),(-4.3,.71)],ink)
        tube([(-4.45,1.33),(-4.06,1.49),(-2.9,1.67),(-.65,1.71),(-.2,1.68)],blue)
        tube([(-4.48,1.35),(-4.28,1.44)],teal)
        tube([(-.22,1.68),(0,1.61),(.06,1.49),(-.1,1.39)],0xc2ced9,3)
        tube([(-.1,1.39),(-.73,1.36),(-.76,.01)],ink)
        for k in range(23):
            def fan(r,a):return (x+r*cos(a),y-.66,z+r*sin(a))
            a=k*2*pi/23
            mesh('Fan blade',[fan(.28,a),fan(1.37,a+.28),fan(1.37,a+.47),fan(.28,a+.21)],[(0,1,2,3)],0x596979)
        ball((x,y-.62,z),(.39,.55,.39),alloy,3)
for y in [-9,8]:
    ball((0,y,2.946),(.13,.21,.115),red,2)
ball((0,-27.9,1.97),(.14,.16,.13),white,2)
save(0)
start('undercarriage')
for d in (-1,1):
    for y in (-4,18):
        x=d*(3.92 if y<0 else .34)
        bar((x,y,-1),(x,y,-4.58),.147,alloy,3)
        bar((x,y,-3.91),(x*.64,y+1,-1.85),.098,alloy)
        for j in ([-.71,.71] if y<0 else [0]):
            bar((x-.46,y+j,-4.54),(x+.46,y+j,-4.54),.11,alloy)
            for s in (-1,1) if y<0 else [d]:
                a=x+.32*s
                bar((a-.16,y+j,-4.54),(a+.16,y+j,-4.54),.59,0x171b23)
                bar((a,y+j,-4.54),(a+.18*s,y+j,-4.54),.33,alloy,3)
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
        if x>.8:
            for r in (.065,.13,.19):
                for i in range(15):
                    a=i*pi/15
                    bar((x*d+r*cos(a),.84,-.73+r*sin(a)),(x*d+r*cos(a+.21),.84,-.73+r*sin(a+.21)),.003,0x4697b9,2)
            bar((x*d,.833,-.75),(x*d+.098,.833,-.543),.005,mint,2)
        else:
            box((x*d,.84,-.567),(.33,.013,.124),0x226391,2)
            box((x*d,.84,-.709),(.33,.013,.151),0x744832)
            for i in range(-3,4):
                box((x*d,.827,-.636+i*.032),(.045 if i%2 else .094,.008,.004),white,2)
            for q in (-1,1):
                for i in range(10):
                    box((x*d+q*.219,.83,-.507-i*.035),(.028 if i%2 else .054,.012,.007),mint,2)
    for j in range(12):
        box((d*(.2+j*.125),.806,-.317),(.077,.023,.013),mint if j%3 else 0xfe8736,2)
box((0,.75,1.09),(4.3,1.76,.32),ink)
box((0,.78,-.685),(.23,.26,.41),0x23505b,0,.026)
sign((0,.621,-.609),'VA 2137',.043,white,True,2)
# Glareshield, flight controls and backlit selectors.
for d in (-1,1):
    for i in range(9):
        x=d*(.205+i*.158)
        bar((x,.8,-.4),(x,.74,-.4),.037,0x6a7584,3)
        box((x,.736,-.388),(.006,.006,.026),white,2)
    bar((d*.52,.67,-.94),(d*.52,.5,-.51),.038,ink)
    for q in (-1,1):
        bar((d*.52,.5,-.51),(d*.52+.17*q,.5,-.48),.024,ink)
        bar((d*.52+.17*q,.5,-.48),(d*.52+.18*q,.5,-.346),.034,ink)
        box((d*.52+.18*q,.496,-.345),(.044,.045,.02),red)
    for y in (.22,.36,.5,.64):
        box((d*.54,y,.899),(.72,.104,.062),0x38465a)
        for i in range(7):
            box((d*(.29+i*.083),y,.86),(.045,.041,.018),gold if i%4==0 else ink,2 if i%4==0 else 0)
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
