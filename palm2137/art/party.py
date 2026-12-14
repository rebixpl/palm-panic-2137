"""Original cast and stage, metres. Performers face local -Y."""
import sys,os,math,bpy
from math import sin,cos,pi
sys.path.insert(0,os.path.dirname(__file__))
sys.dont_write_bytecode=True
import garage as g
from garage import bar,ball,box,sign,mesh,scene,root
navy=0x14162c;gold=0xffbb33;pink=0xff327b;ice=0x20ffce;white=0xffefd7;skin=0xc37d55
def begin(name):
    g.collection=bpy.data.collections.new(name)
    scene.collection.children.link(g.collection)
def save(x,y=0):
    bpy.context.view_layer.update()
    g.export(g.collection)
    for o in g.collection.objects:o.location+=g.Vector((x,y,0))
def ring(p,r,t,c,k=0,rot=(0,0,0)):
    bpy.ops.mesh.primitive_torus_add(major_radius=r,minor_radius=t,major_segments=32,minor_segments=8,location=p,rotation=rot)
    g.finish(bpy.context.object,c,k,smooth=True)
def portrait(i,z):
    import json
    # Colour samples are projected onto the front hemisphere of a sculpted head.
    path=os.path.join(root,'art','cast'+str(i)+'.json')
    coords={1:(1830,417,66,95),3:(1473,639,94,137),4:(179,585,106,158)}
    cx,cy,w,h=coords[i]
    if os.path.exists(path) and len(json.load(open(path)))==129*145:colors=json.load(open(path))
    else:
        im=bpy.data.images.load(os.environ['CAST'+str(i)])
        pixels=im.pixels[:];W,H=im.size;colors=[]
    vs=[];fs=[]
    for j in range(129):
        a=(j/128-.5)*pi
        for k in range(145):
            b=(k/144-.5)*pi
            u=cos(a)*sin(b);v=sin(a)
            nose=.05*math.exp(-40*(u*u+(v+.12)**2))
            vs.append((u*.225,-.065-.205*cos(a)*cos(b)-nose,z+.29*v))
            if len(colors)<len(vs):
                idx=4*((H-1-int(cy-h*v))*W+int(cx+w*u))
                colors.append(sum(int(min(255,255*pixels[idx+c]**.45))<<(16-8*c) for c in range(3)))
            q=len(vs)-1
            if j*k:fs.append((q-146,q-145,q,q-1))
    json.dump(colors,open(path,'w'))
    ob=mesh('Portrait',vs,fs,skin,13)
    attr=ob.data.attributes.new('portrait','INT','POINT')
    attr.data.foreach_set('value',colors)
    for poly in ob.data.polygons:poly.use_smooth=True
for i,name in enumerate(['dancer','host','agent','fox','mc','patrol']):
    begin(name)
    color=[0x17c4ad,0x24222a,0x171933,0xff863b,0xffe6f4,0x1848ae][i]
    fur=i==3
    h=1.02 if not fur else .75
    z=h+.61
    ball((0,0,h+.13),(.278,.179,.38),color)
    box((0,0,h-.107),(.427,.297,.13),navy,0,.043)
    ball((0,.027,z),(.227,.196,.269),color if fur else 0x462e27 if i==4 else skin)
    for d in [-1,1]:
        bar((d*.217,0,h+.33),(d*.322,-.047,h+.066),.1,color)
        bar((d*.322,-.047,h+.066),(d*.284,-.206,h-.008),.076,navy if i==2 else color if fur else skin)
        ball((d*.28,-.218,h-.01),(.091,.085,.098),white if fur else skin)
        if fur:
            ball((d*.14,0,z+.219),(.098,.071,.165),color).rotation_euler.y=d*.39
            ball((d*.14,-.046,z+.22),(.059,.045,.112),pink)
            ball((d*.074,-.187,z-.07),(.097,.086,.092),white)
        else:
            ball((d*.218,0,z),(.045,.054,.084),skin)
        box((d*.097,-.203,z+.023),(.181,.066,.094),navy,0,.023)
        box((d*.093,-.239,z+.044),(.108,.007,.012),[ice,gold,ice,pink,gold,white][i],2)
        if i in (1,2):
            bar((d*.116,-.126,h+.385),(0,-.191,h+.137),.018,ice if i==2 else gold,2)
    ball((0,-.226 if not fur else -.269,z-.032),(.042,.041,.039),navy if fur else skin)
    if i==1:
        for j in range(13):
            a=pi*j/12
            ball((.191*cos(a),-.014,z+.161+.097*sin(a)),(.062,.134,.065),0xac9f92 if j%2 else 0xc3b7a4)
        for d in [-1,1]:ball((d*.063,-.208,z-.088),(.088,.032,.035),0xb9ae9d).rotation_euler.y=-d*.2
        ring((0,-.201,h+.103),.057,.015,gold,2,(pi/2,0,0))
    elif i in (0,2,5):
        ball((0,.027,z+.199),(.253,.225,.108),navy if i==2 else pink)
        box((0,-.176,z+.15),(.42,.273,.033),navy if i==2 else pink,0,.015)
    if i==2:
        sign((0,-.188,h+.14),'FBI',.138,ice,True,2)
        sign((0,.183,h+.14),'FBI',.14,ice,False,2)
        ring((0,0,z+.391),.267,.015,ice,2)
    if i==0:
        box((0,.163,h+.153),(.31,.123,.384),navy,0,.051)
        sign((0,.231,h+.15),'2137',.116,gold,False,2)
    if fur:
        ball((0,.071,z+.023),(.278,.225,.301),color)
        for d in [-1,1]:
            ball((d*.217,.006,z-.141),(.074,.118,.123),white)
        box((0,.087,.48),(.71,.61,.144),navy,0,.046)
        box((0,.294,.817),(.66,.121,.689),navy,0,.051)
        for d in [-1,1]:
            x=d*.41
            ring((x,.066,.413),.372,.044,navy,0,(0,pi/2,0))
            ring((x*1.1,.066,.413),.323,.015,pink,2,(0,pi/2,0))
            for j in range(10):bar((x,.066,.413),(x,.066+.368*cos(j*pi/5),.413+.368*sin(j*pi/5)),.011,white)
            bar((d*.18,0,.581),(d*.18,-.4,.51),.112,color)
            bar((d*.18,-.4,.51),(d*.18,-.46,.209),.092,color)
            ball((d*.18,-.52,.173),(.112,.161,.097),white)
            ring((d*.29,-.441,.104),.075,.028,navy,0,(0,pi/2,0))
            bar((x,.1,.414),(d*.29,-.441,.104),.036,navy)
        box((0,-.328,.879),(.46,.058,.222),navy,0,.024)
        sign((0,-.36,.884),'DJ HAWK',.102,ice,True,2)
    if i in (1,3,4):
        # Remove the generic glasses and muzzle beneath the portrait.
        for o in list(g.collection.objects):
            if o.location.z>z-.16 and o.location.y<-.12 and o.location.z<z+.135:
                bpy.data.objects.remove(o,do_unlink=True)
        portrait(i,z)
        if i==3:
            for d in (-1,1):
                ring((d*.089,-.278,z+.011+d*.034),.073,.007,0x714a38,0,(pi/2,0,0))
                bar((d*.16,-.266,z+.018+d*.034),(d*.223,-.016,z+.014),.007,navy)
            bar((-.019,-.281,z+.004),(.019,-.281,z+.017),.008,navy)
        if i==4:
            sign((0,-.189,h+.13),'OIL',.132,pink,True,2)
            ring((0,-.017,h+.39),.165,.019,gold,2)
    if i==5:
        for d in (-1,1):
            box((0,d*.185,h+.148),(.29,.012,.19),white)
            for s in (-1,1):
                box((0,d*.195,h+.148+s*.072),(.28,.008,.015),0x1149ef)
                pts=[(.055*sin(k*2*pi/3),d*.2,h+.148+s*.055*cos(k*2*pi/3)) for k in range(3)]
                for j in range(3):bar(pts[j-1],pts[j],.006,0x1149ef)
        bpy.ops.object.text_add(location=(0,-.196,h-.008),rotation=(pi/2,0,0))
        ob=bpy.context.object;f=ob.data;f.body='ישראל'[::-1];f.size=.106;f.align_x='CENTER';f.align_y='CENTER'
        f.font=bpy.data.fonts.load('/System/Library/Fonts/Supplemental/Arial.ttf')
        bpy.ops.object.convert(target='MESH');g.finish(bpy.context.object,white,2)
    save(i*2)
begin('stride')
bar((0,0,0),(0,0,-.69),.109,navy)
ball((0,-.048,-.724),(.121,.191,.107),white)
box((0,-.045,-.798),(.227,.34,.047),pink,0,.022)
save(9)
begin('oil')
bar((0,0,.1),(0,0,.65),.23,gold)
ball((0,0,.653),(.23,.23,.137),gold)
bar((0,0,.72),(0,0,.878),.089,navy)
box((.062,0,.89),(.27,.094,.062),ice,2,.017)
bar((0,0,.219),(0,0,.52),.238,pink)
sign((0,-.241,.408),'Diddy',.097,white,True,2)
sign((0,-.241,.296),'OIL',.087,white,True,2)
save(11)
begin('club')
box((0,0,-.29),(27,24,.56),navy)
for x in [-12,12]:
    for y in range(-10,12,4):
        bar((x,y,0),(x,y,4.7),.092,navy)
        bar((x,y,1),(x,y,4.6),.065,pink if y%8==2 else ice,2)
for d in [-1,1]:
    x=d*5.2
    box((x,9,1.67),(1.85,1.47,3.34),navy,0,.115)
    for z in [.94,2.4]:
        ring((x,8.231,z),.613,.042,pink,2,(pi/2,0,0))
        ball((x,8.239,z),(.486,.136,.486),0x44405f)
    bar((d*8,9,0),(d*8,9,6.52),.119,navy)
    for y in [-10,10]:bar((-12,y,.04),(12,y,.04),.054,ice,2)
box((0,9.79,2.1),(16,.36,4.2),0x24103d)
box((0,9.43,4.7),(15.8,.46,2.11),0x2d1a51,0,.16)
sign((0,9.16,4.73),'DIDDY  OIL  PARTY',1.31,gold,True,2)
for z in [3.7,5.7]:bar((-8,9.15,z),(8,9.15,z),.043,pink,2)
for j in range(27):
    x=j*.58-7.54
    box((x,9.14,2),(.29,.2,1.1+sin(j*3.4)),ice if j%2 else pink,2)
save(0,20)
bpy.context.preferences.filepaths.save_version=0
bpy.ops.wm.save_as_mainfile(filepath=os.path.join(root,'art','Party.blend'),compress=True)
