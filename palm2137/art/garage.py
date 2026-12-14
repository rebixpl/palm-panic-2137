"""Run with Blender -b --factory-startup --python art/garage.py.
Authoring axes are X right, Y forward, Z up. Export X right, Y up, -Z forward."""
import bpy, math, struct, os
from mathutils import Vector, Quaternion
from math import sin,cos,pi
root=os.path.dirname(os.path.dirname(os.path.realpath(__file__)))
bpy.ops.wm.read_factory_settings(use_empty=True)
scene=bpy.context.scene
mats={}
paint=0x1fbbbd; black=0x101725; rubber=0x192030; chrome=0xb3c6d6
white=0xf5f2d9; red=0xff203d; amber=0xff9a20
def finish(o,c,k=0,b=0,smooth=False):
    key=(c,k)
    if key not in mats:
        m=bpy.data.materials.new('finish_%06x_%d'%key)
        m.diffuse_color=tuple((((c>>i)&255)/255)**2.2 for i in [16,8,0])+(1,)
        m.metallic=0.55 if k in (1,3) else 0
        m.roughness=0.18 if k in (1,3,4) else 0.55
        m.use_nodes=True
        bs=m.node_tree.nodes.get('Principled BSDF')
        bs.inputs['Base Color'].default_value=m.diffuse_color
        bs.inputs['Roughness'].default_value=m.roughness
        bs.inputs['Metallic'].default_value=m.metallic
        if k==2:
            bs.inputs['Emission Color'].default_value=m.diffuse_color
            bs.inputs['Emission Strength'].default_value=1.6
        if k==4:
            nt=m.node_tree;tr=nt.nodes.new("ShaderNodeBsdfTransparent")
            tr.inputs[0].default_value=(.61,.79,.87,1)
            nt.links.new(tr.outputs[0],nt.nodes.get("Material Output").inputs[0])
        mats[key]=m
    o.data.materials.append(mats[key]);o['rgb']=c;o['kind']=k
    if b:
        bevel=o.modifiers.new('Rolled edge','BEVEL');bevel.width=b;bevel.segments=3;bevel.harden_normals=True
        o.modifiers.new('Panel normals','WEIGHTED_NORMAL')
    if smooth:
        for f in o.data.polygons:f.use_smooth=True
    if collection not in o.users_collection:
        for old in list(o.users_collection):old.objects.unlink(o)
        collection.objects.link(o)
    return o
def mesh(name,vs,fs,c,k=0,b=0):
    m=bpy.data.meshes.new(name);m.from_pydata(vs,[],fs);m.update()
    o=bpy.data.objects.new(name,m);collection.objects.link(o)
    return finish(o,c,k,b)
def box(p,d,c,k=0,b=0,rot=(0,0,0)):
    x,y,z=[a/2 for a in d]
    v=[(a*x,b*y,w*z) for w in (-1,1) for a,b in [(-1,-1),(1,-1),(1,1),(-1,1)]]
    o=mesh('panel',v,[(3,2,1,0),(4,5,6,7)]+[(i,(i+1)%4,(i+1)%4+4,i+4) for i in range(4)],c,k,b)
    o.location=p;o.rotation_euler=rot;return o
def ball(p,d,c,k=0):
    bpy.ops.mesh.primitive_uv_sphere_add(segments=16,ring_count=10,location=p)
    o=bpy.context.object;o.scale=d;return finish(o,c,k,smooth=True)
def bar(a,b,r,c,k=0):
    u=Vector(b)-Vector(a)
    bpy.ops.mesh.primitive_cylinder_add(vertices=40 if collection.name=="wheel" else 10,radius=r,depth=u.length,location=(Vector(b)+Vector(a))/2)
    o=bpy.context.object;o.rotation_euler=u.to_track_quat('Z','Y').to_euler()
    return finish(o,c,k)
def sign(p,txt,size,c,back=True,k=0):
    bpy.ops.object.text_add(location=p,rotation=(pi/2,0,0 if back else pi))
    ob=bpy.context.object;f=ob.data;f.body=txt;f.align_x='CENTER';f.align_y='CENTER';f.size=size;f.extrude=.002;f.resolution_u=3
    bpy.ops.object.convert(target='MESH');return finish(bpy.context.object,c,k)
def shell(rings,c,k=1,b=.04):
    # Tighter loops at the sill and shoulder preserve the highlight lines.
    profile=[(.82,0),(.93,.04),(.98,.13),(.997,.28),(.989,.51),
             (1,.707),(1,.765),(.978,.858),(.927,.946),(.804,.99),(.47,1.032)]
    profile+= [(0,1.044)]+[(-x,t) for x,t in reversed(profile)]
    n=len(profile)
    vs=[];fs=[]
    for j,(y,w,base,top) in enumerate(rings):
        for x,t in profile:
            vs.append((x*w,y,base+(top-base)*t))
        if j:
            for i in range(n):
                a=(j-1)*n+i;z=(j-1)*n+(i+1)%n
                fs.append((a,a+n,z+n,z))
    fs+=[tuple(range(n)),tuple(reversed(range(len(vs)-n,len(vs))))]
    o=mesh('Coachwork',vs,fs,c,k)
    for face in o.data.polygons:face.use_smooth=True
    edge=o.modifiers.new('Round nose and tail','BEVEL')
    edge.width=b;edge.segments=4;edge.angle_limit=1.1
    sub=o.modifiers.new('Continuous body curvature','SUBSURF')
    sub.levels=1;sub.render_levels=1

def driver(t,high):
    z=high;x=-.42
    ball((x,.27,z-.29),(.24,.18,.28),[0x1f7579,0x2364ad,0xd5355c,0x56b670][t])
    ball((x,.31,z),(.197,.187,.222),0xf3ab73)
    ball((x,.28,z+.115),(.207,.191,.145),0x381c24)
    ball((x,.487,z-.029),(.05,.049,.048),0xe48756)
    box((x,.487,z+.035),(.34,.029,.035),black)
    for s in (-1,1):
        ball((x+s*.083,.478,z+.015),(.079,.04,.063),black)
        ball((x+s*.061,.491,z-.087),(.075,.019,.032),0x40232a)
        bar((x+s*.194,.32,z-.29),(x+s*.142,.68,z-.149),.053,0xf3ab73)
    bpy.ops.mesh.primitive_torus_add(major_radius=.142,minor_radius=.018,major_segments=24,minor_segments=6,location=(x,.69,z-.14),rotation=(1.03,0,0))
    finish(bpy.context.object,black)
    if t==1:
        ball((x,.302,z+.177),(.221,.206,.113),0xf4af27)
        box((x,.49,z+.126),(.389,.224,.036),0xffb016,0,.014)
def fascia(s,y,shape,c,k=0):
    # Front or rear swept lamp panel, coordinates from centerline
    vs=[(s*x,y+(-1 if y>0 else 1)*max(0,x-.76)*.44,z) for x,z in shape]
    mesh("Light cluster",vs,[tuple(range(len(vs)))],c,k)
def fleet(s,x,y,z,size):
    o=sign((s*x,y,z),'Bolt',size,0x029555)
    o.rotation_euler=(pi/2,0,s*pi/2)
    o.scale=(.91,1,1)
    for dy in (-size*.042,size*.042):
        copy=o.copy();collection.objects.link(copy);copy.location.y+=dy
    ball((s*(x+.002),y-s*.035,z-size*.455),(.008,.066*size,.066*size),0x019055)
def vehicle(i):
    global paint
    L=[2.414,2.318,2.25,2.16][i];h=[1.56,1.466,1.32,2.12][i];w=[.961,.922,1.04,1.03][i]
    paint=[0x28c5bd,0xf3f6ff,0xfb4359,0xe7784d][i]
    roofBack=[-2.02,-.856,-.75,-1.89][i];roofFront=[.695,.56,.47,1.72][i]
    baseBack=[-2.295,-1.806,-1.56,-1.92][i];baseFront=[1.47,1.407,1.42,1.88][i]
    belt=[1,.94,.826,1.0][i]
    shell([(-L,.838,.34,belt*.92),(-L+.18,w,.297,belt),(-1.43,w,.279,belt+.02),(0,w*.986,.27,belt),(1.41,w,.279,belt),(L-.22,w*.98,.31,belt-.061),(L,.80,.36,belt-.158)],paint)
    box((0,0,.323),(1.81,2.22,.202),black,0,.064)
    # Recessed lower bumper with fins and rolled exhaust finishers.
    box((0,-L+.009,.328),(1.6,.19,.155),rubber,0,.047)
    box((0,-L-.081,.368),(1.49,.018,.016),chrome,3,.005)
    for j in range(-3,4):
        box((j*.136,-L+.008,.278),(.016,.259,.097),black,0,.006)
    for d in (-1,1):
        for j in range(2 if i==2 else 1):
            x=d*(.564+j*.144)
            bar((x,-L+.07,.299),(x,-L-.123,.299),.068,chrome,3)
            bar((x,-L-.124,.299),(x,-L-.127,.299),.054,0x080912)
        box((d*.69,-L-.056,.425),(.192,.024,.021),0xec1127,2,.009)
        # Slim side skirt with a polished edge and mirror repeaters.
        box((d*(w+.026),0,.29),(.088,1.995,.076),paint,1,.028)
        box((d*(w+.071),0,.272),(.013,1.963,.012),chrome,3)
        box((d*(w+.196),1.072,belt+.127),(.122,.016,.011),0xffbd63,2,.005)
    if i!=3:
        box((0,baseBack-.018,belt+.03),(.51,.036,.027),red,2,.009)
    # roof, glass and interior
    if i!=1:box((0,(roofBack+roofFront)*.5,h),(1.61,roofFront-roofBack+.15,.125),paint if i!=3 else white,1 if i!=3 else 0,.061)
    if i==1:
        roof=[(-1.806,.865,.94),(-1.42,.824,1.176),(-1.04,.775,1.373),(-.83,.747,1.447),(-.38,.731,1.486),(.23,.734,1.477),(.555,.743,1.425),(.902,.795,1.244),(1.407,.865,.94)]
        for j in range(len(roof)-1):
            y,u,z=roof[j];yy,v,zz=roof[j+1]
            isglass=j<2 or j>5
            for side in (-1,1):
                mesh('Curved roof',[(0,y,z+.031),(u*side,y,z),(v*side,yy,zz),(0,yy,zz+.031)],[(0,1,2,3)],0x3f657a if isglass else paint,4 if isglass else 1)
                bar((u*side,y,z),(v*side,yy,zz),.048,paint,1)
                bar((u*side,y,z-.042),(v*side,yy,zz-.042),.023,black)
                mesh('Side window',[(side*.865,y,belt),(side*.865,yy,belt),(side*v,yy,zz),(side*u,y,z)],[(0,1,2,3)],paint if j<1 else 0x294e6b,1 if j<1 else 4)
        for side in (-1,1):
            mesh('C pillar',[(side*.865,-1.806,.94),(side*.865,-1.398,.94),(side*.785,-1.097,1.342),(side*.824,-1.42,1.176)],[(0,1,2,3)],paint,1)
            bar((side*.867,-.261,.942),(side*.736,-.296,1.48),.048,black)
            bar((side*.861,-1.161,.942),(side*.795,-1.109,1.299),.02,black)
            bar((side*.861,-1.388,.942),(side*.79,-1.174,1.309),.068,paint,1)
    bar((-.861,baseFront,belt),(.861,baseFront,belt),.039,black)
    bar((-.861,baseBack,belt),(.861,baseBack,belt),.039,black)
    for front,by,ty in [(True,baseFront,roofFront),(False,baseBack,roofBack)]:
        if i==1:continue
        mesh('Laminated screen',[(-.888,by,belt),(.888,by,belt),(.789,ty,h),(-.789,ty,h)],[(0,1,2,3) if not front else (3,2,1,0)],0x488ba9,4)
    for s in (-1,1):
        for by,ty in [(baseBack,roofBack),(baseFront,roofFront),(-.19,-.22)]:
            if i==1:continue
            bar((s*.899,by,belt-.021),(s*.781,ty,h),.059,paint if by!=-.19 else black,1 if by!=-.19 else 0)
        if i!=1:mesh('Side glass',[(s*.899,baseBack,belt),(s*.899,baseFront,belt),(s*.78,roofFront,h),(s*.78,roofBack,h)],[(0,1,2,3) if s==1 else (3,2,1,0)],0x3577a0,4)
        bar((s*(w-.045),baseBack,belt),(s*(w-.045),baseFront,belt),.026,chrome,3)
        if i in (0,3):
            bar((s*.896,-1.24,belt),(s*.782,-1.17,h),.051,black)
        for y in ((.043,-1.044) if i!=2 else (.094,)):
            box((s*w,y,belt-.161),(.051,.221,.044),chrome,3,.019)
            bar((s*(w-.01),y-.18,.38),(s*w,y-.18,belt-.079),.008,black)
        box((s*w,0,.334),(.108,2.18,.117),black,0,.035)
        bar((s*(w-.071),1,belt),(s*(w+.084),1,belt+.104),.037,black)
        ball((s*(w+.109),1,belt+.131),(.16,.109,.083),paint,1)
        ball((s*(w+.112),.938,belt+.126),(.14,.059,.062),chrome,3)
        for y in (-1.424,1.424):
            for j in range(20):
                a=j*pi/20;d=a+pi/20
                bar((s*(w+.014),y+.453*cos(a),.38+.453*sin(a)),(s*(w+.014),y+.453*cos(d),.38+.453*sin(d)),.022,rubber)
        box((s*.419,-.027,belt+.064),(.55,.215,.603),0x252333,0,.09)
        box((s*.419,-.035,belt+.283),(.297,.167,.224),0x252333,0,.077)
        # rear lamps and DRL
        if i==1:
            fascia(s,-L-.025,[(.259,.804),(.804,.844),(.923,.774),(.811,.643),(.455,.657)],0x481325)
            fascia(s,-L-.037,[(.266,.798),(.815,.833),(.897,.766),(.783,.771),(.759,.672),(.668,.685),(.688,.756),(.345,.757)],red,2)
            fascia(s,-L-.044,[(.35,.728),(.641,.731),(.615,.68),(.446,.673)],chrome,3)
            fascia(s,L+.028,[(.15,.715),(.912,.803),(.787,.599),(.403,.594)],0x142438)
            fascia(s,L+.042,[(.28,.701),(.873,.775),(.834,.721),(.394,.658)],0xd6faff,2)
            bar((s*.404,L+.031,.61),(s*.768,L+.033,.625),.014,chrome,3)
            box((s*.701,-L-.011,.352),(.217,.034,.033),0xd6102e)
            fascia(s,L+.029,[(.621,.335),(.812,.34),(.786,.523),(.756,.51),(.718,.389)],0x232938)
            bar((s*.857,-L+.004,.736),(s*.918,-L+.231,.788),.058,0x65132a)
            mesh('Upper rear quarter',[(s*.869,-1.785,.925),(s*.870,-1.294,.94),(s*.785,-1.023,1.399),(s*.82,-1.42,1.205)],[(0,1,2,3)],paint,1)
        elif i==0:
            fascia(s,-L-.05,[(.61,.712),(.881,.712),(.894,.812),(.63,.809)],red,2)
            fascia(s,-L-.054,[(.65,.84),(.877,.84),(.826,.984),(.694,.978)],0xc9d2d7,3)
            box((s*.663,L+.006,.73),(.436,.082,.177),0x678094,3,.04)
            box((s*.644,L+.041,.728),(.333,.038,.112),0xe8faff,2,.014)
            box((s*.856,L+.031,.726),(.038,.03,.127),amber,2)
            box((s*.698,L+.007,.425),(.289,.068,.106),black,0,.024)
            # Continuous wrap from the tailgate to the shoulder and D pillar.
            layers=[(.674,.541,-2.445,.89,-2.391,.979,-2.104),
                    (.798,.597,-2.445,.902,-2.388,.978,-2.136),
                    (.978,.661,-2.429,.884,-2.373,.947,-2.209),
                    (1.045,.713,-2.382,.887,-2.328,.929,-2.245),
                    (1.524,.739,-2.094,.824,-2.068,.829,-1.974)]
            for j in range(len(layers)-1):
                vs=[]
                for z,xi,yi,xj,yj,xk,yk in layers[j:j+2]:
                    vs.extend([(s*xi,yi,z),(s*xj,yj,z),(s*xk,yk,z)])
                # Follow the rounded corner past the widest part of the fender.
                def elbow(q):
                    x,y,z=q
                    return (s*.978,-2.253,z) if z<1.02 else (s*.944,-2.293,z) if z<1.1 else (s*.842,-2.021,z)
                mesh('V70 lens edge',vs+[elbow(vs[2]),elbow(vs[5])],[(1,6,7,4),(6,2,5,7)],0xc31626)
                mesh('V70 lens face',vs,[(0,1,4,3)],red if j!=1 else 0x9b192a,2 if j in [0,3] else 0)
        else:
            box((s*.672,-L-.012,belt-.182),(.39,.066,.156),0x700622,0,.029)
            for z in (belt-.149,belt-.21):
                box((s*.661,-L-.053,z),(.375,.02,.031),red,2,.008)
            box((s*.67,L-.009,belt-.24),(.398,.073,.164),0x143245,3,.031)
            box((s*.654,L+.037,belt-.206),(.369,.02,.045),0xd6faff,2,.009)
        if i==2:
            box((s*.627,1.804,.872),(.431,.504,.236),paint,1,.046,(.25,0,0))
            box((s*.627,2.05,.915),(.403,.062,.196),black,0,.027)
            box((s*.627,2.086,.92),(.332,.013,.141),0xffface,2,.006)
        if i>1:box((s*.702,-L-.003,.351),(.253,.093,.088),chrome,3,.027)
    box((0,.176,belt-.042),(1.713,2.336,.099),black,0,.028)
    box((0,.97,belt+.015),(1.67,.43,.132),black,0,.06)
    if i==1:
        mesh('Trapezoid grille',[(-.716,L+.042,.317),(.716,L+.042,.317),(.497,L+.042,.562),(-.497,L+.042,.562)],[(0,1,2,3)],black)
        for j in range(5):box((0,L+.051,.334+.046*j),(1.31-j*.081,.017,.013),0x3b4149)
        box((0,L+.043,.684),(.671,.027,.067),black,0,.012)
        box((0,L+.078,.441),(.527,.029,.127),white)
        sign((0,L+.097,.441),'WA 2137J',.091,black,False)
        box((0,-L-.024,.768),(.773,.034,.033),chrome,3)
        ball((0,-L-.038,.834),(.083,.012,.056),chrome,3)
        ball((0,-L-.049,.834),(.064,.014,.042),black)
    else:
        box((0,L+.006,belt-.269),(.883,.074,.27),black,0,.034)
        for z in range(4):box((0,L+.045,belt-.179-z*.054),(.787,.009,.012),chrome,3)
        box((0,L-.004,.413),(1.34,.097,.097),black,0,.027)
    box((0,-L-.018,.599),(.546,.042,.148),white,0,.013)
    sign((0,-L-.044,.599),['V70 09','JAN 2137','CHILI GT','KE BAB'][i],.091,black)
    if i in (0,1):
        for x in [-.42,.42]:
            box((x,-1.11,belt+.08),(.52,.18,.39),0x212737,0,.063)
            box((x,-1.11,belt+.28),(.269,.145,.154),0x212737,0,.062)
    if i==0:
        sign((0,-L-.013,.853),'V O L V O',.103,black)
        sign((-.559,-L-.028,.597),'V70',.067,chrome,True,3)
        box((0,-L-.012,.444),(1.593,.074,.053),black,0,.019)
        bar((-.36,-2.323,1.046),(.36,-2.323,1.069),.02,black)
        for s in (-1,1):
            bar((s*.66,-1.93,h+.14),(s*.66,.63,h+.14),.036,chrome,3)
            for y in (-1.74,.53):box((s*.66,y,h+.083),(.066,.17,.148),black,0,.019)
        box((0,-2.064,h+.01),(1.662,.225,.081),paint,1,.04)
        bar((-.407,L+.069,.574),(.407,L+.069,.857),.02,chrome,3)
        ball((0,L+.078,.727),(.103,.022,.103),chrome,3)
        ball((0,L+.092,.727),(.074,.023,.074),0x185398)
    elif i==1:
        for sx,sz in [(.11,.072),(.041,.065),(.089,.035)]:
            bpy.ops.mesh.primitive_torus_add(major_radius=1,minor_radius=.096,major_segments=28,minor_segments=6,location=(0,L+.067,.678),rotation=(pi/2,0,0))
            o=bpy.context.object;o.scale=(sx,sz,.093);finish(o,chrome,3)
        sign((-.458,-L-.019,.501),'COROLLA',.052,black)
        box((0,-.17,h+.166),(.497,.393,.193),0xf3fff9,0,.029)
        box((0,-.17,h+.076),(.524,.398,.043),black,0,.013)
        for side in (-1,1):
            sign((0,-.17+side*.201,h+.17),'TAXI',.148,black,side==-1)
            fleet(side,.252,-.17,h+.175,.144)
            fleet(side,w+.017,-.628,.604,.394)
            sign((side*(w+.012),.581,.467),'beter',.154,0x0c5b40).rotation_euler=(pi/2,0,side*pi/2)
            box((side*(w+.012),.506,.371),(.017,.519,.019),0x008e60)
    elif i==2:
        box((0,-1.98,1.113),(2.195,.318,.08),black,3,.034)
        for s in (-1,1):
            box((s*.695,-1.98,.945),(.047,.142,.338),black)
            box((s*.173,-.113,h+.066),(.162,1.197,.012),white)
    else:
        for s in (-1,1):
            box((s*.914,-1.053,1.558),(.085,1.643,1.036),white,0,.038)
            box((s*.963,-1.048,1.571),(.027,1.389,.564),0xe94227,0,.013)
            sign((s*.981,-1.043,1.58),'HOT DOG',.226,white).rotation_euler=(pi/2,0,s*pi/2)
            bar((s*.897,1.88,.838),(s*.781,roofFront,h),.068,paint,1)
        box((0,-1.949,1.302),(1.708,.079,.586),white,0,.036)
        ball((0,-.08,2.397),(.334,.991,.28),0xffb144)
        ball((0,-.08,2.519),(.218,1.126,.196),0xe84328)
        for j in range(14):bar((.094*sin(j),j*.12-.88,2.705),(.094*sin(j+1),j*.12-.76,2.705),.025,0xffd42f)
    if i<3:
        box((0,roofFront-.052,h-.112),(.345,.061,.084),black,0,.02)
        bar((0,roofFront-.05,h),(0,roofFront-.05,h-.112),.012,black)
    # Rubber blades and their short pivot arms follow each windscreen.
    for cx in (-.39,.36):
        y=baseFront+(roofFront-baseFront)*.12+.016
        z=belt+(h-belt)*.12+(.024 if i==1 else 0)
        bar((cx-.19,baseFront+.012,belt+.015),(cx,y,z),.014,black)
        bar((cx-.31,y+.019,z-.016),(cx+.31,y-.019,z+.016),.016,black)
    if i==0:
        bar((-.04,baseBack-.04,belt+.042),(.31,baseBack-.035,belt+.093),.021,black)
        bar((.02,baseBack-.035,belt+.084),(.62,baseBack-.035,belt+.103),.016,black)
    driver(i,[1.251,1.105,.987,1.543][i])
def wheel():
    def lathe(name,section,c,k=0):
        v=[];faces=[];n=56
        for j,(x,r) in enumerate(section):
            for i in range(n):
                a=2*pi*i/n
                v.append((x,r*sin(a),r*cos(a)))
                if j:
                    u=j*n+i;t=j*n+(i+1)%n
                    faces.append((u-n,t-n,t,u))
        obj=mesh(name,v,faces,c,k)
        for f in obj.data.polygons:f.use_smooth=True
    section=[(.144,.268),(.151,.29),(.156,.318),(.151,.346),(.134,.372),(.107,.388),(.083,.394),
             (.06,.394),(.056,.387),(.05,.387),(.046,.394),(.009,.394),(.006,.387)]
    lathe('Radial tyre',section+[(-x,r) for x,r in reversed(section)],rubber)
    for s in (-1,1):
        def rim(name,profile,c,k=0):
            lathe(name,[(s*x,r) for x,r in profile],c,k)
        rim('Rim flange',[(.01,.26),(.156,.26),(.163,.265),(.163,.277),(.152,.282),(.14,.28)],chrome,3)
        rim('Raised sidewall',[(.154,.312),(.158,.314),(.158,.317),(.155,.319)],0x303343)
        rim('Brake disc',[(.118,.01),(.12,.231),(.128,.231),(.13,.01)],0x606574)
        for j in range(24):
            a=pi*j/12
            for r in (.19,.213):
                box((s*.131,r*sin(a),r*cos(a)),(.003,.012,.012),black)
        bar((s*.128,0,0),(s*.18,0,0),.079,chrome,3)
        bar((s*.18,0,0),(s*.188,0,0),.045,black)
        for j in range(5):
            a=2*pi*j/5
            box((s*.183,.061*sin(a),.061*cos(a)),(.019,.018,.018),0xd8dfea,3,.003)
            for d in (-1,1):
                angle=a+d*.126
                box((s*.157,.165*sin(angle),.165*cos(angle)),(.036,.031,.222),chrome,3,.006,(-a-d*.205,d*.085,0))
    for j in range(48):
        a=pi*j/24
        for side in (-1,1):
            box((side*.084,.391*sin(a),.391*cos(a)),(.066,.036,.009),0x212433,0,0,(-a,0,.29*side))

def export(col):
    graph=bpy.context.evaluated_depsgraph_get();output=[bytearray(),bytearray()]
    for ob in col.objects:
        obj=ob.evaluated_get(graph);m=obj.to_mesh();m.calc_loop_triangles()
        model=obj.matrix_world;normal=model.to_3x3().inverted().transposed()
        out=output[int(ob['kind']==4)]
        for tri in m.loop_triangles:
            for loop in tri.loops:
                v=model@m.vertices[m.loops[loop].vertex_index].co
                n=(normal@m.corner_normals[loop].vector).normalized()
                payload=ob['rgb']
                material=ob['kind']
                if material in (13,14,15,16,17):
                    material|=m.attributes['temple'].data[m.loops[loop].vertex_index].value<<8
                    uv=m.uv_layers['PortraitUV'].data[loop].uv
                    payload=round(max(0,min(1,uv.x))*65535) | (round(max(0,min(1,uv.y))*65535)<<16)
                out.extend(struct.pack('<6fII',v.x,v.z,-v.y,n.x,n.z,-n.y,payload,material))
        obj.to_mesh_clear()
    with open(os.path.join(root,'assets',col.name+'.mesh'),'wb') as f:
        f.write(struct.pack('<II',*[len(data)//32 for data in output]))
        for data in output:f.write(data)
    print(col.name, sum(map(len,output))//96,'triangles')
if __name__ == "__main__":
    for i,name in enumerate(['wagon','corolla','chili','bus','wheel']):
        collection=bpy.data.collections.new(name);scene.collection.children.link(collection)
        if i==4:wheel()
        else:vehicle(i)
        bpy.context.view_layer.update();export(collection)
        for obj in collection.objects: obj.location.x+=(i-2)*3.2
    rig=bpy.data.collections.new("Assembled wheels");scene.collection.children.link(rig)
    for i,x in enumerate((.912,.857,.984,.984)):
        for side in (-1,1):
            for y in (-1.424,1.424):
                wheelset=bpy.data.objects.new('Wheel assembly',None)
                wheelset.instance_type='COLLECTION'
                wheelset.instance_collection=bpy.data.collections['wheel']
                wheelset.location=((i-4)*3.2+x*side,y,.397)
                rig.objects.link(wheelset)
    scene.render.engine='CYCLES'
    bpy.context.preferences.filepaths.save_version=0
    bpy.ops.wm.save_as_mainfile(filepath=os.path.join(root,'art','PalmGarage.blend'),compress=True)
