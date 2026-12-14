"""Section-built heads. Local X runs ear to ear, -Y faces camera, Z up.
Dimensions in the section tables are millimetres. UV anchors follow the
source portrait from underside of chin to hairline, in source pixels."""
import bpy, math, os
from math import sin,cos,pi,exp,sqrt
from garage import mesh,ball,bar,box,root

# height, half breadth, front, rear. Chin, ramus and cranium have independent profiles.
profiles={
1:[(-272,3,155,-151),(-263,55,189,-104),(-235,99,211,-34),(-185,137,215,34),(-148,159,212,90),(-96,178,205,158),(-34,194,201,204),(26,193,195,223),(79,190,207,231),(150,194,199,225),(207,174,177,200),(258,128,128,162),(290,66,63,97),(303,3,-14,18)],
3:[(-242,3,148,-145),(-226,83,195,-68),(-201,135,202,12),(-156,175,209,94),(-107,193,206,149),(-56,198,195,196),(5,187,190,222),(58,185,196,233),(135,196,203,230),(199,184,184,215),(251,141,139,179),(292,69,67,103),(303,3,-14,18)],
4:[(-276,3,150,-147),(-259,74,193,-67),(-225,126,207,-4),(-180,162,210,71),(-136,177,209,120),(-81,184,204,163),(-20,198,202,207),(29,199,194,228),(90,205,206,235),(162,195,198,222),(220,171,166,200),(270,107,104,144),(295,49,44,80),(300,3,-15,18)]}
# Central feature X/Y, projected half width and camera roll at each landmark.
photos={
1:[(-272,439,550,127),(-194,450,485,125),(-128,458,423,129),(-58,478,355,134),(31,488,294,135),(85,501,250,134),(180,510,166,123),(301,523,100,107)],
3:[(-242,880,597,137),(-194,889,564,143),(-124,879,524,155),(-55,865,463,163),(31,846,394,162),(80,833,349,155),(176,809,247,153),(304,800,159,142)],
4:[(-276,627,1412,398),(-185,631,1244,414),(-133,632,1102,425),(-56,638,913,459),(31,634,687,456),(83,629,581,454),(181,627,313,447),(300,620,60,420)]}
profiles[5]=[(-274,3,155,-151),(-253,80,201,-62),(-203,132,205,20),(-112,165,204,147),(-28,191,197,205),(72,187,190,224),(177,194,197,209),(244,157,154,172),(291,88,78,100),(312,3,-14,18)]
profiles[6]=[(-260,3,154,-150),(-235,85,191,-53),(-166,155,203,39),(-84,187,214,178),(12,197,202,214),(116,204,199,225),(218,175,168,195),(282,106,82,120),(308,3,-14,18)]
photos[5]=[(-274,193,338,86),(-135,193,256,88),(-55,194,217,90),(31,191,174,90),(83,190,146,87),(180,188,99,85),(315,184,47,80)]
photos[6]=[(-260,189,412,120),(-134,196,342,132),(-54,202,305,136),(31,205,231,138),(88,203,192,132),(185,195,104,121),(310,187,35,102)]
def interpolate(table,z):
    for j,(a,b) in enumerate(zip(table,table[1:])):
        if z<=b[0]:
            f=max(0,(z-a[0])/(b[0]-a[0]))
            pre,post=table[max(0,j-1)],table[min(len(table)-1,j+2)]
            def hermite(k):
                m=(b[k]-pre[k])*(b[0]-a[0])/(b[0]-pre[0])
                n=(post[k]-a[k])*(b[0]-a[0])/(post[0]-a[0])
                return a[k]+(b[k]-a[k])*f*f*(3-2*f)+f*(1-f)*((1-f)*m-f*n)
            return [hermite(k) for k in range(1,len(a))]
    return table[-1][1:]

def face(i,base):
    profile=profiles[i];name={1:'host',3:'fox',4:'mc',5:'sam',6:'papa'}[i]
    tex=bpy.data.images.load(os.path.join(root,'assets',name+'.png'),check_existing=True)
    tex.pack()
    W,H=tex.size
    roll={1:.233,3:-.23,4:.012,5:-.03,6:.16}[i]
    eye,nose,tip,lip={1:(79,25,78,83),3:(76,27,64,76),4:(76,34,69,89),5:(76,24,66,79),6:(75,29,71,81)}[i]
    shade={1:0xb87858,3:0xc89278,4:0x6a3b2a,5:0xd9a57e,6:0xf9bd43}[i]
    hair={1:0xb0a595,3:0x977952,4:0x1b1416,5:0x523e32,6:0xe9dbac}[i]
    def relief(x,z):
        X=abs(x)
        def bump(q,y,w,h):return exp(-((X-q)/w)**2-((z-y)/h)**2)
        # Zygoma, temples, masseter, brow ridge, recessed orbit, lid folds.
        a=20*bump(112,-27,51,43)-11*bump(163,55,35,49)+9*bump(136,-139,36,49)
        a+=22*bump(eye,81-13*(X-eye)/75,62,20)-24*bump(eye,33,49,29)
        a+=16*bump(eye,30,31,16)+7*bump(eye,11,45,7)-5*bump(eye,52,37,5)
        lid=(X-eye)/38
        if abs(lid)<1:
            edge=(1-lid*lid)**.7
            a+=edge*(7*bump(X,30+edge*11,1,4)-5*bump(X,35+edge*11,1,4)+4*bump(X,30-edge*11,1,4))
        # Nasal dorsum, tip, paired alae and recessed nostrils.
        a+=35*bump(0,0,nose,73)+tip*.72*bump(0,-49,nose*1.12,26)
        a+=26*bump(nose,-59,16,15)-11*bump(nose*.81,-69,10,6)
        a-=7*bump(nose+13,-65,8,19)
        a+=8*bump(11,-93,9,21)-4*bump(0,-95,6,18)
        # Lip surfaces and corners, nasolabial and mental folds, chin.
        seam=-132+6*(X/lip)**2-2*cos(X*.12)
        a+=14*bump(0,-126,94,46)+12*bump(19,seam+10,47,9)+16*bump(0,seam-14,57,11)
        a-=7*bump(0,seam,68,4)+7*bump(lip,-129,11,12)
        a-=6*bump(48+(-z-70)*.55,-104,8,47)+8*bump(0,-170,49,10)
        a+=17*bump(0,-209,65,25)
        return a
    def vertex(z,a):
        w,f,b=interpolate(profile,z)
        x=w*sin(a);c=cos(a)
        # Superellipse flattens the facial plane while rounding the occiput.
        d=(f-b)*.5+(f+b)*.5*(max(c,0)**.68 if c>0 else c)
        if c>0:d+=relief(x,z)*min(1,c*2)
        return (x*.001,-d*.001,base+z*.001)
    vs=[];fs=[];uv=[];weights=[];count=176
    low,high=profile[0][0],profile[-1][0]
    for j in range(133):
        z=low+(high-low)*j/132
        cx,cy,r=interpolate(photos[i],z)
        for k in range(count):
            angle=2*pi*k/count
            x,y,h=vertex(z,angle)
            vs.append((x,y,h))
            px=x*r/.196
            # The lateral/back region extends a clean temple swatch, avoiding
            # duplicated eyes or background on the back of the head.
            side=max(0,min(1,(.47-cos(angle))/.47))
            px=px*(1-side)+math.copysign(r*.77,x)*side
            fade=max(0,min(1,(.75-cos(angle))/.40))
            weights.append(round(255*fade*fade*(3-2*fade)))
            if i==6:
                fade=max(fade,min(1,max(0,(cx+px-270)/27)),min(1,max(0,(cy-376)/31)))
                weights[-1]=round(255*fade)
            py=cy+px*roll
            uv.append(((cx+px)/W,1-py/H))
            l=j*count+k;m=j*count+(k+1)%count
            if j:fs.append((l-count,m-count,m,l))
    fs.extend([tuple(reversed(range(count))),tuple(range(len(vs)-count,len(vs)))])
    ob=mesh(name+' / facial anatomy',vs,fs,shade,{1:13,3:14,4:15,5:16,6:17}[i])
    data=ob.data
    data.attributes.new('temple','INT','POINT').data.foreach_set('value',weights)
    layer=data.uv_layers.new(name='PortraitUV')
    for loop in data.loops:layer.data[loop.index].uv=uv[loop.vertex_index]
    for poly in data.polygons:poly.use_smooth=True
    mat=data.materials[0].copy();data.materials[0]=mat
    node=mat.node_tree.nodes.new('ShaderNodeTexImage');node.image=tex
    bs=mat.node_tree.nodes.get('Principled BSDF')
    attr=mat.node_tree.nodes.new('ShaderNodeAttribute');attr.attribute_name='temple'
    factor=mat.node_tree.nodes.new('ShaderNodeMath');factor.operation='DIVIDE';factor.inputs[1].default_value=255
    blend=mat.node_tree.nodes.new('ShaderNodeMixRGB');blend.inputs[2].default_value=mat.diffuse_color
    for a,b in [(attr.outputs['Fac'],factor.inputs[0]),(factor.outputs[0],blend.inputs[0]),(node.outputs[0],blend.inputs[1]),(blend.outputs[0],bs.inputs['Base Color'])]:
        mat.node_tree.links.new(a,b)
    # Fitted scalp follows the individual hairline, dropping behind the ears.
    def scalp(a,t):
        side=abs(sin(a))
        start={1:202,3:171,4:210,5:168,6:294}[i]-side**3*104-330*max(0,-cos(a))
        start+=sin(a*9)*6+cos(a*5)*4+sin(a*57)*4+sin(a*27)*4
        if i==5:start+=15*sin(7*a)+9*cos(12*a)
        if i==3:start+=sin(a*2.7)*20-16
        z=start+t*(high-start)
        x,y,h=vertex(z,a)
        grain=sin(a*37+t*4)*.002+cos(a*51-t*6)*.0016
        pad=(.011+grain*(1 if i==4 else 2.8))*(1-t)
        if i!=4:x+=.023*t*sin(t*pi/2);h+=.012*t+.005*sin(21*a+5*t)*sin(t*pi)
        if t==0:pad=-.002
        return (x+sin(a)*pad,y-cos(a)*pad,h+.012*t)
    hairV=[];hairF=[]
    for j in range(19):
        for k in range(count):
            a=2*pi*k/count
            hairV.append(scalp(a,j/18))
            l=j*count+k;m=j*count+(k+1)%count
            if j:hairF.append((l-count,m-count,m,l))
    hairF.append(tuple(range(len(hairV)-count,len(hairV))))
    cap=mesh('Hairline',hairV,hairF,hair)
    for p in cap.data.polygons:p.use_smooth=True
    bar((0,.025,base-.347),(0,.025,base-.095),.121,shade)
    for d in (-1,1):
        ball((d*.195,.009,base-.031),(.038,.041,.08),shade)
        ball((d*.224,-.008,base-.026),(.013,.029,.054),0x914f40 if i!=4 else 0x502e27)
        for k in range(17):
            def ear(t):return (d*(.225+.008*cos(t)),.006+.032*cos(t),base-.025+.066*sin(t))
            bar(ear(k*.34),ear((k+1)*.34),.006,shade)
        if i==4:ball((d*.216,-.021,base-.092),(.013,.012,.014),0xffead3,3)
        if i==3:
            # Rounded rectangular frames wrap the eye sockets.
            def frame(t):
                x=.079*d+.065*math.copysign(abs(cos(t))**.61,cos(t))
                z=.033+.038*math.copysign(abs(sin(t))**.68,sin(t))
                return (x,-.245+.037*(x/.15)**2,base+z)
            for k in range(32):bar(frame(k*pi/16),frame((k+1)*pi/16),.0035,0x42322d,3)
            bar((.144*d,-.21,base+.048),(.203*d,.009,base+.042),.005,0x392f2a)
    if i==3:
        bar((-.019,-.245,base+.05),(.019,-.245,base+.05),.004,0x392f2a)
        bar((-.18,-.129,base+.015),(-.157,-.235,base-.063),.008,0x292635)
        box((-.15,-.239,base-.063),(.049,.024,.021),0x191b23,0,.005)
