// Column-major transforms with D3D's zero-to-one depth range.
cbuffer Frame : register(b0) {
    float4x4 vp, lightMatrix, inv;
    float4 camEye, sunDir, info, wake, headlamps, shutter;
};
cbuffer Instance : register(b1) {float4x4 model;float4 paint;uint surface;};
Texture2D<float4> image : register(t0);
Texture2D<float4> blur : register(t1);
Texture2D<float> depth : register(t2);
Texture2D<float4> portraits[5] : register(t3);
SamplerState linearSampler : register(s0);
SamplerComparisonState ss : register(s1);
struct Vertex {float3 p:POSITION;float3 n:NORMAL;uint col:COLOR;uint k:TEXCOORD;uint projection:TEXCOORD1;};
struct Out {
    float4 pos:SV_POSITION;
    float3 w:TEXCOORD0;
    float3 n:TEXCOORD1;
    float3 color:COLOR;
    nointerpolation uint k:TEXCOORD2;
    float2 mirrorUV:TEXCOORD3;
    float2 st:TEXCOORD4;
    float3 tangent:TEXCOORD5;
    float signB:TEXCOORD6;
    nointerpolation uint layer:TEXCOORD7;
};
struct Screen {float4 pos:SV_POSITION;float2 uv:TEXCOORD;};
Screen screen(uint i:SV_VertexID){
    float2 p=float2(i==2?3:-1,i==1?3:-1);
    Screen o={float4(p,1,1),p*float2(.5,-.5)+.5};return o;
}
float4 depthVert(Vertex a):SV_POSITION{
    return mul(lightMatrix,mul(model,float4(a.p,1)));
}
Out worldVert(Vertex a){
    float4 w=mul(model,float4(a.p,1));
    float3 c=float3((a.col>>16)&255,(a.col>>8)&255,a.col&255)/255.;
    if(a.k==1||a.k==10)c=paint.rgb;
    if(a.k==3&&paint.a>0)c=paint.a==1?float3(1,.64,.19):float3(.118,.14,.18);
    uint kind=a.k&255u;
    if(kind>=13&&kind<=17)c=float3(float(a.col&65535u)/65535.,1.-float(a.col>>16)/65535.,float(a.k>>8)/255.);

    uint k=kind;
    uint layer=surface;
    if(layer==18){
        layer=12;
        if(k==0)k=18;
    }
    if(k==5||a.col==0x3e4253)layer=0;
    else if(k==1)layer=7;
    else if(k==3||a.col==0x49385b||a.col==0x5d4167)layer=12;
    else if(k==4||k==7)layer=13;
    else if(a.col==0xb0a595||a.col==0x977952||a.col==0x1b1416||a.col==0x523e32||a.col==0xe9dbac||a.col==0x241d24)layer=15;
    else if(a.col==0xc37d55||a.col==0xb87858||a.col==0xc89278||a.col==0x6a3b2a||a.col==0xb96e46||a.col==0xca8460||a.col==0xd9a57e||a.col==0xf9bd43)layer=14;
    else if(a.col==0x306842||a.col==0x63833b||a.col==0x06715a||a.col==0x259c60||a.col==0x6bbd40||a.col==0x108468||a.col==0x56b865)layer=11;
    else if(a.col==0x905232||a.col==0x784138||a.col==0xc08658||a.col==0x663747)layer=10;
    else if(a.col==0xffedcf||a.col==0x675770||a.col==0x584961||a.col==0xf9eed7)layer=8;
    else if(a.col==0xffdb91)layer=2;
    else if(a.col==0xacc966||a.col==0x73ad51||a.col==0x458858||a.col==0x428253||a.col==0x79b954||a.col==0x9aca53||a.col==0x577060)layer=3;
    else if(a.col==0xb88153||a.col==0xc79568||a.col==0x95562e||a.col==0x82412e||a.col==0x945d3d)layer=4;
    static const float size[16]={3.8,4.,4.,5.,3.,.84,.48,1.1,4.,.36,2.,1.4,.75,2.,.19,.33};
    // Choose a single projection per triangle even on smoothly shaded meshes.

    bool side=a.projection==1,top=a.projection==2;
    float3 t=side?float3(0,0,1):float3(1,0,0);
    float3 b=top?float3(0,0,1):float3(0,1,0);
    float2 st=float2(dot(a.p,t),dot(a.p,b))/size[layer];
    float2 uv=k==9?float2(a.p.x/1.36,a.p.z/2.71):float2((.56-a.p.x)/.36,(.352-a.p.y)/.102);
    if(k==5)uv=float2((a.k&256u)?1.:-1.,float(a.k>>9)-1.);

    Out o={mul(vp,w),w.xyz,mul(model,float4(a.n,0)).xyz,c,k,uv,st,
        mul(model,float4(t,0)).xyz,sign(dot(cross(a.n,t),b)),layer};
    return o;
}
Texture2DArray<float4> maps : register(t8);
Texture3D<float> volume : register(t9);
Texture2D<float4> rear : register(t10);
Texture2D<float4> surroundings : register(t11);
Texture2D<float4> previous : register(t12);
Texture2DMS<float,2> msDepth : register(t13);
SamplerState tile : register(s2);
SamplerState repeat3 : register(s3);
SamplerState nearest : register(s4);
float resolveDepth(Screen vtx):SV_TARGET{
    int2 p=int2(vtx.pos.xy);
    return min(msDepth.Load(p,0),msDepth.Load(p,1));
}
float hash(float2 p){float3 q=frac(p.xyx*.1031);q+=dot(q,q.yzx+33.33);return frac((q.x+q.y)*q.z);}
float valueNoise(float2 p){
    float2 q=floor(p),u=frac(p);u=u*u*(3.-2.*u);
    return lerp(lerp(hash(q),hash(q+float2(1,0)),u.x),lerp(hash(q+float2(0,1)),hash(q+1.),u.x),u.y);
}
float3 sky(float3 d){
    float h=max(0.,d.y);bool night=info.y==2||(info.y>=5&&info.y<=8)||info.y==10,day=info.y==1||info.y==3||info.y==4||info.y==11;
    float3 high=night?float3(.009,.021,.054):day?float3(.105,.32,.61):float3(.13,.135,.39);
    float3 mid=night?float3(.104,.09,.26):day?float3(.37,.63,.85):float3(.79,.34,.51);
    float3 low=night?float3(.45,.14,.29):day?float3(.87,.89,.92):float3(1.05,.61,.35);
    float3 col=lerp(lerp(low,mid,smoothstep(.0,.28,h)),high,smoothstep(.13,.74,h));
    float3 sun=sunDir.xyz;
    float ds=length(d-sun),r=night?.027:.025;
    float3 glow=night?float3(.44,.55,1):float3(1,.70,.38);
    col+=glow*((night?.13:.51)*exp(-ds*4)+.48*exp(-abs(ds-r)*34));
    if(night){
        col+=step(.998,hash(floor(d.xy*650)))*smoothstep(.06,.32,h)*.61;
        if(ds<r){
            float2 uv=(d.xy-sun.xy)/r;
            float crater=valueNoise(uv*5)*.24+valueNoise(uv*13)*.11;
            col=float3(.83,.94,1.18)*(1.36-crater-.3*uv.x);
        }
    }else col+=float3(4.,3.7,2.9)*(1.-smoothstep(r-.001,r+.001,ds));
    return col;
}
float density(float3 p,float time){
    float h=(p.y-95.)/86.;
    float3 q=(p+float3(2.2,0,.68)*time)*float3(.011,.016,.011)/64.;
    float v=.58*volume.SampleLevel(repeat3,q,0).r+
            .28*volume.SampleLevel(repeat3,q*2.35,0).r+
            .14*volume.SampleLevel(repeat3,q*6.2,0).r;
    return saturate(5.2*(v-.49-.52*(h-.45)*(h-.45)))*smoothstep(0.,.21,h)*(1-smoothstep(.72,1.,h));
}
float cloudShadow(float3 p){
    float3 stepSun=sunDir.xyz/sunDir.y;
    float3 samplePos=p+(132.-p.y)*stepSun;
    float optical=density(samplePos,camEye.w)+density(samplePos+stepSun*21.,camEye.w);
    return exp(-.54*optical);
}
float4 background(Screen vtx):SV_TARGET{
    float4 w=mul(inv,float4(vtx.uv*float2(2,-2)+float2(-1,1),.98,1));
    float3 d=normalize(w.xyz/w.w-camEye.xyz),clearSky=sky(d);
    if(d.y<.025||camEye.y>180.)return float4(clearSky,1);
    bool night=info.y==2||(info.y>=5&&info.y<=8)||info.y==10;
    bool sunset=info.y<=0||info.y==9;
    float3 key=night?float3(.48,.57,.97):sunset?float3(1.47,.72,.44):float3(1.25,1.14,1.02);
    float3 fill=night?float3(.043,.061,.10):sunset?float3(.40,.23,.385):float3(.41,.57,.79);
    float ds=86./(20.*d.y);
    float3 p=camEye.xyz+d*(max(0.,95.-camEye.y)/d.y+ds*hash(floor(vtx.pos.xy)));
    float rim=pow(saturate(dot(d,sunDir.xyz)),12.);
    float trans=1.;
    float3 scatter=0;
    for(int i=0;i<20&&trans>.035;i++,p+=ds*d){
        float rho=density(p,camEye.w);
        if(rho<.003)continue;
        float shade=exp(-1.6*density(p+sunDir.xyz*29.,camEye.w)-.8*density(p+sunDir.xyz*66.,camEye.w));
        float a=1.-exp(-rho*ds*.042);
        scatter+=trans*a*(fill*(.65+.005*(p.y-95.))+key*shade*(.58+.76*rim));
        trans*=1.-a;
    }
    return float4(lerp(clearSky,clearSky*trans+scatter,smoothstep(.025,.16,d.y)),1);
}
// Inverse of the four 90 degree views in captureSurroundings.
float4 localReflection(float3 d,Texture2D<float4> panorama){
    bool side=abs(d.x)>abs(d.z);
    float major=max(.001,max(abs(d.z),abs(d.x)));
    float2 tile=side?float2(1,d.x<0?1:0):float2(0,d.z>0?1:0);
    float x=side?d.z*sign(d.x):-d.x*sign(d.z);
    float2 q=float2(x,-d.y)/major;
    float2 st=clamp(q*.5+.5,.003,.997);
    float4 color=panorama.SampleLevel(linearSampler,(tile+st)*.5,0);
    color.a*=1.-smoothstep(.72,1.,abs(q.y));
    return color;
}
// Finite light shafts. Evaluate the distance between the viewing ray and
// the fixture axis, stopping the integration at the first visible surface.
float shaft(float3 eye,float3 ray,float dist,float3 lamp,float3 target){
    float3 axis=target-lamp;
    float len=length(axis);
    axis/=len;
    float3 w=eye-lamp;
    float b=dot(axis,ray);
    float t=clamp((dot(axis,w)*b-dot(ray,w))/max(.001,1.-b*b),0.,dist);
    float3 q=w+t*ray;
    float h=clamp(dot(axis,q),0.,len);
    float radius=.12+.105*h;
    float3 delta=q-axis*h;
    return exp(-dot(delta,delta)/(radius*radius))*(1.-exp(-t*.6))/(1.+h*.23);
}
float spill(float3 p,float3 n,float3 source,float radius){
    float3 v=source-p;
    float r2=dot(v,v);
    float cosine=saturate(dot(n,v)*rsqrt(.001+r2));
    return (.18+.82*cosine)*exp(-r2/(radius*radius));
}
float3 missionLight(float3 p,float3 n,float3 eye,float3 view,float dist,float time,float map,float3 base){
    float3 energy=0.,mist=0.;
    float3 teal=float3(.035,.68,1.),pink=float3(1.,.04,.39),warm=float3(1.,.42,.09);
    if(map==5){
        float3 origin=float3(-311,6,194);
        float3 q=p-origin;
        for(int i=0;i<4;i++){
            float side=(i%2==0)?-1.:1.;
            float phase=time*1.28+float(i)*1.57;
            float3 lamp=float3(side*(i<2?7.:3.),6.4,-8.7);
            float3 target=float3(side*4.+4.8*sin(phase),0.,1.5+5.*cos(phase));
            float3 tint=i==0||i==3?teal:pink;
            float3 delta=q-target;
            energy+=tint*(.85*exp(-dot(delta,delta)*.32)+.41*spill(q,n,lamp,5.));
            mist+=tint*shaft(eye-origin,-view,dist,lamp,target)*.49;
        }
        energy+=lerp(teal,pink,.5+.5*sin(q.z*.55+time))*exp(-abs(abs(q.x)-11.)*.52)*.64;
    }else if(map==6||map==8){
        bool vault=map==6;
        float spacing=vault?4.:6.;
        float row=clamp(round((p.z+(vault?7.:6.))/spacing),0.,vault?3.:2.);
        float3 lamp=float3(p.x<0.?-11.73:11.73,vault?3.9:5.7,row*spacing-(vault?7.:6.));
        float3 tint=vault?warm*(.93+.055*sin(time*9.+row)+.04*sin(time*14.)):p.x<0.?teal:float3(1.,.48,.21);
        energy+=tint*spill(p,n,lamp,vault?4.6:5.4)*1.6;
        if(vault){
            float3 arch=float3(p.x<0.?-5.:5.,4.,-8.56);
            energy+=warm*spill(p,n,arch,5.)*1.22;
            energy+=teal*spill(p,n,float3(0,3,-10),3.7)*.53;
        }else{
            float3 beacon=float3(8,2.8,-7);
            energy+=lerp(teal,pink,smoothstep(-.8,.8,sin(time*6.)))*spill(p,n,beacon,4.)*1.36;
        }
    }else if(map==10){
        energy+=pink*exp(-abs(abs(p.x)-8.9)*.58)*.76;
        energy+=teal*spill(p,n,float3(0,3,-3),3.2)*.86;
        energy+=float3(.16,.29,1.)*exp(-abs(p.z+6.2)*.46)*.66;
    }
    return energy*(.19+base*.82)+mist;
}
float4 lit(Out vtx):SV_TARGET{
    if(vtx.k==12){
        return float4(rear.Sample(linearSampler,vtx.mirrorUV).rgb*float3(.82,.94,1),1);
    }
    float3 p=vtx.w,N=normalize(vtx.n),V=normalize(camEye.xyz-p),L=sunDir.xyz;
    if(dot(V,N)<0)N=-N;
    float dist=length(camEye.xyz-p),night=float(info.y==2||(info.y>=5&&info.y<=8)||info.y==10),time=camEye.w;
    float3 base=vtx.color;
    float rough=.82;
    if(vtx.layer==6&&vtx.k==0){
        // Fine satin dashboard plastic. Fade the grain below pixel scale.
        float2 grain=vtx.st*180.;
        float detail=1.-smoothstep(.35,1.1,length(fwidth(grain)));
        base*=1.+.065*(valueNoise(grain)-.5)*detail;
        rough=.74;
    }else if(vtx.k==0||vtx.k==1||vtx.k==3||vtx.k==4||vtx.k==5||vtx.k==7||vtx.k==8){
        uint layer=vtx.layer;
        float3 axis=vtx.tangent-N*dot(vtx.tangent,N);
        float3 T=axis*rsqrt(max(1.e-8,dot(axis,axis)));
        float3 B=cross(N,T)*vtx.signB;
        float2 st=vtx.st;
        float4 m=maps.Sample(tile,float3(st,layer));
        if(dist<15.&&layer!=7){
            st+=(m.b-.5)*float2(dot(V,T),dot(V,B))*.009*(1.-smoothstep(5.,15.,dist));
            m=maps.Sample(tile,float3(st,layer));
        }
        float4 albedo=maps.Sample(tile,float3(st,layer+16));
        float intensity=layer==0?.58:layer==14?.24:layer==9?.48:layer==12?.32:1.;
        base*=lerp(((float3)1),2.*albedo.rgb*albedo.a,intensity);
        rough=m.a;
        float2 slope=(2.*m.xy-1.)*lerp(((float2)1),((float2)-1),step(.5,frac(st*.5)));
        N=normalize(N+(slope.x*T+slope.y*B)*intensity*(layer==7||layer==13?.08:.46));
    }
    float3 ref=reflect(-V,N);

    float fres=pow(saturate(1-dot(N,V)),3.);
    float3 specLight=lerp(float3(1,.83,.65),float3(.64,.77,1.),night);
    float3 fog=lerp(float3(.93,.57,.51),float3(.16,.12,.32),night);
    if(info.y==1||info.y==3||info.y==4||info.y==11)fog=float3(.71,.81,.94);
    float3 c;
    float4 shadow=mul(lightMatrix,float4(p+N*.019,1));
    float2 uv=shadow.xy*float2(.5,-.5)+.5;
    uint shadowWidth,shadowHeight;depth.GetDimensions(shadowWidth,shadowHeight);
    float light=1;
    if(all(uv>0.)&&all(uv<1.)&&shadow.z>0&&shadow.z<1){
        light=0.;
        for(int i=-1;i<=1;i+=2)for(int j=-1;j<=1;j+=2)
            light+=.25*depth.SampleCmpLevelZero(ss,uv+float2(i,j)*.62/shadowWidth,shadow.z-.000048);
    }
    light=lerp(1.,light,1.-smoothstep(.41,.5,max(abs(uv.x-.5),abs(uv.y-.5))));
    if(light>.01&&info.y!=6)light*=cloudShadow(p);
    float lambert=max(0.,dot(N,L))*light;
    float3 ambient=lerp(float3(.446,.488,.55),float3(.24,.295,.408),night)+.14*N.y;
    bool dusk=info.y<=0||info.y==9;
    if(dusk)specLight=float3(1.32,.93,.62);
    float edgeLight=pow(saturate(1.-dot(N,V)),2.)*saturate(.45+dot(N,L));
    ambient+=float3(.09,.045,.02)*saturate(-N.y);
    ambient+=specLight*edgeLight*.26*light;
    c=base*(ambient+specLight*(1.04*lambert));
    c+=specLight*light*(1.-rough)*.31*pow(saturate(dot(ref,L)),lerp(115.,7.,rough));
    if(vtx.layer==14&&vtx.k==0)c+=base*float3(.28,.22,.17)*(1.-smoothstep(.65,1.3,dist));
    if(info.y==5&&vtx.layer==3)c*=float3(.18,.24,.39);
    if(info.y==5&&vtx.k==0&&vtx.layer!=3){
        float key=saturate(dot(N,normalize(float3(-.5,.65,.76))));
        c+=base*(.15+.45*key)*float3(1,.86,.72);
        c+=fres*base*float3(.12,.28,.45);
    }
    if(vtx.k==18){
        // Clear coat over painted aluminium, with subtle seams in model space.
        float2 uv=vtx.st*float2(.45,.31);
        float2 seam=abs(frac(uv+.5)-.5);
        float2 fw=max(fwidth(uv),((float2).0001));
        float score=max(0.,1.-min(seam.x/fw.x,seam.y/fw.y));
        float highlight=pow(saturate(dot(ref,L)),106.)*light;
        float3 ambientSky=sky(float3(ref.x,abs(ref.y),ref.z));
        c*=1.-score*.105*(1.-smoothstep(24.,94.,dist));
        c+=specLight*highlight*.94+ambientSky*(.046+.21*fres)*smoothstep(-.4,.4,ref.y);
        c+=float3(.12,.19,.29)*fres;
    }
    if(info.y==9&&vtx.layer==0&&vtx.k==0&&abs(p.y-2.)<.08){
        float patch=valueNoise(p.xz*.19);
        float tyre=abs(abs(p.x)-4.)+.24*patch;
        c*=1.-.24*(1.-smoothstep(.25,1.23,tyre));
        c+=sky(ref)*fres*smoothstep(.32,.85,patch)*.38;
    }
    if(info.y==11&&vtx.k==0){
        float3 cell=floor(p*8.+N*.02);
        c*=.93+.14*hash(cell.xz+cell.y*13.);
        c+=base*float3(.28,.155,.05)*saturate(N.y+.45);
    }
    if(vtx.k==6){
        float2 q=p.xz;
        float2 slope=((float2)0);
        float2 dir=float2(.81,.586);
        float footprint=max(length(ddx(q)),length(ddy(q)));
        q+=float2(valueNoise(q*.038+time*.067),valueNoise(q*.057-time*.041))*3.2;
        float freq=.52,amp=.075;
        for(int i=0;i<6;i++){
            slope+=dir*cos(dot(q,dir)*freq+time*(1.4+sqrt(freq)))*amp*(1.-smoothstep(.72,3.,freq*footprint));
            dir=float2(dir.x*.36-dir.y*.933,dir.x*.933+dir.y*.36);
            freq*=1.83;amp*=.81;
        }
        float ripple=valueNoise(q*float2(2.1,6.3)+time*1.7);
        slope+=(ripple-.5)*.11*(1.-smoothstep(.08,.38,footprint));
        float3 wn=normalize(float3(slope.x,1,slope.y));
        float3 ray=reflect(-V,wn);
        float fr=.035+.74*pow(1-saturate(dot(V,wn)),4.);
        float shoal=info.y==9?.27+.29*valueNoise(q*.016):smoothstep(495.,635.,abs(q.y-895.));
        float3 water=lerp(float3(.012,.153,.245),float3(.025,.55,.49),shoal);
        water=lerp(water,float3(.016,.047,.128),night);
        float glint=pow(saturate(dot(ray,L)),180.);
        float3 reflected=sky(float3(ray.x,abs(ray.y),ray.z));
        if(ray.y>.04){
            float3 cloudPos=p+ray*((136.-p.y)/ray.y);
            float cloud=density(cloudPos,time)*smoothstep(.04,.18,ray.y);
            reflected=lerp(reflected,lerp(float3(.84,.84,.91),float3(.12,.13,.31),night),cloud*.72);
        }
        c=lerp(water*(.73+.12*light+.22*ripple),reflected,fr);
        c+=glint*specLight*light*1.6;
        float2 trail=(p.xz-wake.xy)*wake.z;
        if(wake.w>0&&trail.y>0&&trail.y<27){
            float d=abs(trail.x)-1.4-.26*trail.y;
            float foam=(1-smoothstep(.04,1.2+trail.y*.052,abs(d+ripple*.78)));
            foam+=.62*(1-smoothstep(.25,1.35,abs(abs(trail.x)-1.32)))*exp(-trail.y*.11);
            float churn=valueNoise(trail*float2(5.,2.)-time*2.7);
            float turbulence=valueNoise(trail*float2(1.7,.64)-time*1.35);
            foam+=smoothstep(.41,.78,churn*.58+turbulence*.42)*(1.-smoothstep(.35,2.+trail.y*.18,abs(trail.x)));
            c=lerp(c,float3(.79,.97,1),saturate(foam*(.38+ripple)*wake.w*(1-trail.y/27)));
        }
    }
    if(vtx.k==7&&abs(N.y)<.8){
        float2 wallUV=float2(p.x+p.z,-p.y)/float2(15.,13.2);
        wallUV.x+=vtx.color.g*6.;
        uint variant=uint((vtx.color.r+vtx.color.g)*255.+.5)%3u;
        uint facade=night>.5?35u:32u+variant;
        float3 tileColor=maps.Sample(repeat3,float3(wallUV,facade)).rgb;
        if(night>.5)tileColor*=.69+.45*hash(floor(float2(wallUV.x,wallUV.y)*4.));
        float skyLight=saturate(ref.y*2.+.16);
        float3 reflection=sky(ref)*(.11+.26*skyLight);
        float glass=1.-smoothstep(.24,.68,dot(tileColor,float3(.3,.55,.15)));
        float3 indirect=ambient+specLight*lambert*.97;
        c=tileColor*indirect*lerp(((float3).91),vtx.color,.16)+reflection*glass;
        if(night>.5){
            float3 neon=lerp(float3(.14,.66,1.),float3(1.,.09,.39),step(.5,frac(vtx.color.g*19.)));
            float falloff=exp(-abs(frac(wallUV.x)-.5)*15.);
            c=tileColor*float3(1.08,1.09,1.23)+reflection*.45+neon*(falloff*.12+.11*exp(-abs(p.y-5.)*.17));
        }
        c+=specLight*pow(saturate(dot(ref,L)),82.)*light*glass*.81;
    }
    if(vtx.k==1||vtx.k==3||vtx.k==4||vtx.k==8){
        float angle=atan2(ref.x,ref.z);
        float houses=step(ref.y,.032+.18*hash(float2(floor(angle*17),11)));
        float3 env=sky(ref)*.73;
        if(ref.y>.04&&dist<32.){
            float3 cloudPos=p+ref*((136.-p.y)/ref.y);
            float cover=density(cloudPos,time)*smoothstep(.04,.24,ref.y);
            env=lerp(env,night>.5?float3(.21,.22,.38):dusk?float3(1.,.51,.37):float3(.98,.99,1.),cover*.76);
        }
        float skyline=hash(float2(floor(angle*24),1.));
        float strip=smoothstep(.006,.026,ref.y)*(1.-smoothstep(.025,.055,ref.y));
        env+=float3(.78,.77,.71)*strip;
        env=lerp(env,float3(.035,.058,.081)+skyline*.077,houses);
        env+=float3(1.,.79,.52)*smoothstep(.96,.996,cos(angle*26))*houses*(.19+.57*night);
        env+=float3(.73,.84,1.)*pow(saturate(1.-abs(ref.y-.24)),17.)*.35;
        float spec=pow(saturate(dot(ref,L)),82.)*light;
        float3 neon=lerp(float3(.06,.68,1.),float3(1.,.06,.36),step(0.,ref.x));
        env+=night*neon*(.28*exp(-abs(ref.y-.21)*9.)+.52*pow(abs(sin(angle*5.)),24.));
        // Long, narrow highlights on the clear coat from the horizon and roadside strips.
        float horizon=exp(-abs(ref.y-.105)*44.);
        env+=horizon*lerp(float3(.82,.78,.62),neon*1.7,night);
        env+=night*neon*1.13*exp(-abs(ref.y+.13)*52.);
        if(sunDir.w>.5&&dist<32.){
            float4 local=localReflection(ref,surroundings);
            if(shutter.w<1.)local=lerp(localReflection(ref,previous),local,shutter.w);
            float strength=local.a*(1.-smoothstep(14.,32.,dist));
            env=lerp(env,local.rgb*(1.17+.28*night),strength*.91);
        }
        if(vtx.k==4)return float4(env*.84+base*.09+spec*.76,.69+.26*fres);
        if(vtx.k==1){
            float facing=saturate(dot(N,V));
            float coat=.17+.73*pow(1.-facing,3.);
            float flake=pow(saturate(dot(ref,L)),26.)*light;
            c=c*(.96-.42*coat)+env*(coat+.15+night*.14)+specLight*spec*1.54;
            c+=base*flake*.31+float3(.055,.078,.099)*pow(max(0.,N.y),4.);
        }
        if(vtx.k==3)c=lerp(c,env,.46)+spec;
        if(vtx.k==8&&info.y<0){
            c+=env*.22;
            float2 d=p.xz-float2(1.43,0);
            c+=float3(.09,.43,.48)*exp(-abs(length(d)-3.31)*5.)+float3(.43,.11,.19)*exp(-abs(p.z+5.9)*.81);
        }
    }
    if(vtx.k==5){
        float wet=valueNoise(p.xz*.19+valueNoise(p.zx*.48));
        if(vtx.mirrorUV.y>=0.){
            float x=vtx.mirrorUV.x,s=vtx.mirrorUV.y;
            float edge=1.-abs(x);
            float track=abs(frac(x*1.5+.5+.026*sin(s*.07854))-.5);
            float rubber=1.-smoothstep(.105,.21,abs(track-.154)+.065*wet);
            float grit=valueNoise(p.xz*4.2);
            c*=1.-rubber*(.085+.15*grit)-.24*exp(-edge*16.);
            if(info.y==2){
                float3 rail=x>0.?float3(1.,.045,.28):float3(.04,.93,.91);
                float lamp=frac(s/16.+.5)-.5;
                float pool=exp(-lamp*lamp*28.-edge*edge*3.);
                float streak=abs(edge-.22+(grit-.5)*.11);
                c+=rail*(.19*exp(-edge*6.)+.36*exp(-streak*14.)*fres)*(.31+wet);
                c+=float3(.58,.78,1.)*pool*(.16+.19*wet);
            }
        }
        float streak=pow(saturate(1.-abs(sin((p.x+p.z)*.26+wet*.6))),4.);
        c+=lerp(float3(.48,.64,.78),float3(.94,.58,.23),wet)*streak*night*.14;
        c+=sky(ref)*(.11+.18*night)*fres*smoothstep(.23,.74,wet);
        c+=valueNoise(p.xz*.78)*.024;
        float sheen=smoothstep(.27,.75,wet)*(.13+.87*fres);
        c+=float3(1.,.51,.21)*sheen*pow(saturate(dot(ref,L)),22.)*light*.92;
        c+=night*sheen*float3(.09,.17,.23)*(.4+.6*valueNoise(p.zx*float2(.21,1.4)));
        c+=specLight*pow(saturate(dot(ref,L)),13.)*.14*light;
        c+=night*float3(.035,.042,.054)*(.3+valueNoise(p.xz*.39));
        if(info.y==2){
            float2 delta=p.xz-headlamps.xy,dir=headlamps.zw;
            float travel=dot(delta,dir),side=abs(dot(delta,float2(dir.y,-dir.x)));
            float cone=(side-.79)/(.68+.178*max(travel,0.));
            float beam=exp(-cone*cone)*smoothstep(2.,5.,travel)*(1.-smoothstep(10.,34.,travel));
            c+=float3(.87,.93,1.)*beam*(.12+base*.68);
            float2 tail=float2(side-.78,travel+2.42);
            c+=float3(.39,.012,.003)*exp(-dot(tail*float2(3.2,.56),tail));
        }
    }
    if(vtx.k==2||vtx.k==10)c=base*(vtx.k==2?1.89:1.14);
    if(vtx.k==2&&base.r>.9&&base.g<.17&&base.b<.24){
        // Saturated LED cores with a hot center under bloom.
        c+=float3(1.7,.065,.028);
    }
    if(vtx.k==2&&night>.5)c=lerp(c,(float3)dot(c,float3(.24,.62,.14)),.08);
    if(vtx.layer==11&&vtx.k==0){
        float transmission=pow(saturate(dot(L,-V)),3.)*light;
        c+=base*float3(.83,.64,.22)*(.22+transmission);
    }
    if(vtx.layer==3&&vtx.k==0)c*=float3(.77,.82,.59)*(.84+.29*valueNoise(p.xz*.19));
    if(vtx.k>=13&&vtx.k<=17){
        float3 photo=vtx.k==13?portraits[0].SampleLevel(linearSampler,base.xy,0).rgb:vtx.k==14?portraits[1].SampleLevel(linearSampler,base.xy,0).rgb:vtx.k==15?portraits[2].SampleLevel(linearSampler,base.xy,0).rgb:vtx.k==16?portraits[3].SampleLevel(linearSampler,base.xy,0).rgb:portraits[4].SampleLevel(linearSampler,base.xy,0).rgb;
        float3 tint=vtx.k==13?float3(.72,.47,.35):vtx.k==14?float3(.78,.57,.47):float3(.415,.23,.165);
        if(vtx.k==16)tint=float3(.85,.65,.49);
        if(vtx.k==17)tint=float3(.98,.75,.27);
        float key=saturate(dot(N,normalize(float3(-.5,.65,.76))));
        c=lerp(photo,tint,base.z)*(.66+key*.35+lambert*.12)+float3(.045,.07,.13)*fres;
    }
    if(vtx.k==11){
        float flame=valueNoise(p.xz*.87+float2(p.y*.35,time*3.))+valueNoise(p.xy*1.5-time*2.)*.47;
        float heat=saturate(.64*dot(N,V)+1.2*flame-.63);
        c=lerp(float3(.17,.085,.12),float3(1.75,.18,.018),smoothstep(.0,.54,heat));
        c=lerp(c,float3(2.,1.43,.32),smoothstep(.52,.98,heat));
    }
    if(info.y==5||info.y==6||info.y==8||info.y==10){
        bool portrait=vtx.k>=13&&vtx.k<=17;
        float3 spillLight=missionLight(p,N,camEye.xyz,V,dist,time,info.y,portrait?c:base);
        c+=spillLight*(portrait?.21:vtx.layer==14?.44:1.);
    }
    if(vtx.k==9)return float4(.009,.012,.021,.67*(1.-smoothstep(.38,1.,length(vtx.mirrorUV))));
    if(info.y==6&&vtx.k!=2&&vtx.k!=10){
        float2 delta=float2(abs(p.x)-5,p.z+7);
        c*=.81+float3(1.,.51,.19)*exp(-dot(delta,delta)*.045)*(.94+.05*sin(6*time));
    }
    float haze=1-exp(-dist*dist*(info.y==9?.0000021:info.y<0?.000031:info.y>=3?.000004:.000012));
    if(info.y==3&&camEye.y>200)haze*=.12;
    return float4(lerp(c,fog,haze*.95),1);
}
float4 extractGlow(Screen vtx):SV_TARGET{
    float3 c=image.Sample(linearSampler,vtx.uv).rgb;
    float peak=max(c.r,max(c.g,c.b));
    float knee=clamp(peak-.66,0.,.56);
    return float4(c*(max(knee*knee/1.12,peak-.94)/max(peak,.001)),1);
}
// Opposite depth taps cancel the slope of a flat surface. Suppress distant
// discontinuities so silhouettes do not darken unrelated background objects.
float contact(Texture2D<float> z,float2 uv,float2 px){
    float mid=z.SampleLevel(nearest,uv,0);
    if(mid>.9989)return 1.;
    float depth=.115/max(1.-mid,.0001);
    float radius=clamp(.24/depth,.002,.024);
    float occ=0.;
    float2 axis=float2(.966,.259);
    for(int i=0;i<6;i++){
        float r=radius*(i<3?.32:1.);
        float2 offset=round(axis*r/px.y)*px;
        float2 pair=float2(z.SampleLevel(nearest,uv+offset,0),z.SampleLevel(nearest,uv-offset,0));
        float2 slope=(pair-mid)*(depth/.115)/r;
        float2 angle=clamp(slope,-1.,1.)*(1.-smoothstep(2.,7.,abs(slope)));
        occ+=saturate(-angle.x-angle.y-.075);
        axis=float2(.5*axis.x-.866*axis.y,.866*axis.x+.5*axis.y);
        if(i==2)axis=float2(.707,.707);
    }
    return 1.-occ*.078*(1.-smoothstep(45.,95.,depth));
}
float3 unproject(float2 uv,float depth){
    float4 w=mul(inv,float4(uv*float2(2,-2)+float2(-1,1),depth,1));
    return w.xyz/w.w;
}
// March only on near-horizontal pavement. Retain the sky/environment term
// when reflected geometry is occluded or leaves the screen.
float3 pavementReflection(float2 uv,float2 px,Texture2D<float> depth,Texture2D<float4> image){
    float z=depth.SampleLevel(nearest,uv,0);
    float3 p=unproject(uv,z);
    float3 dx=unproject(uv+float2(px.x,0),depth.SampleLevel(nearest,uv+float2(px.x,0),0))-p;
    float3 dy=unproject(uv+float2(0,px.y),depth.SampleLevel(nearest,uv+float2(0,px.y),0))-p;
    float3 n=cross(dx,dy);
    float3 ray=p-camEye.xyz;
    if(z>.9978||n.y*n.y<.94*dot(n,n)||ray.y>-.45)return 0.;
    bool sea=info.y==4||info.y==7;
    if((sea||info.y>=5)&&abs(p.y-(sea?0.:info.y==5?6.:1.))>.09)return 0.;
    float wet=valueNoise(p.xz*.54)+valueNoise(p.xz*2.7)*.18;
    if(info.y==5||info.y==10)wet=.92;
    if(info.y==6)wet*=.7;
    float3 dir=normalize(ray*float3(1,-1,1));
    dir.y+=(valueNoise(p.xz*10.)-.5)*(info.y==10?.006:.032);
    if(sea){
        float wave=valueNoise(p.xz*float2(.7,1.9)+camEye.w);
        dir.xz+=(float2(wave,wet)-.5)*.11;
        dir.y+=(wave-.5)*.13;
        wet=.72;
    }
    float2 hit=uv;
    float last=.18;
    for(int i=1;i<=16;i++){
        float t=.18+.115*float(i*i);
        float4 clip=mul(vp,float4(p+dir*t,1.));
        if(clip.w<=0.)break;
        hit=clip.xy/clip.w*float2(.5,-.5)+.5;
        if(any(hit<.001)||any(hit>.999))break;
        float sceneZ=depth.SampleLevel(nearest,hit,0);
        float delta=(clip.z/clip.w-sceneZ)*clip.w*clip.w/.115;
        if(delta>0.){
            if(delta>1.3*(t-last)+.42)break;
            if(info.y==10||info.y==5){
                float lo=last,hi=t;
                for(int j=0;j<4;j++){
                    float mid=(lo+hi)*.5;
                    float4 pos=mul(vp,float4(p+dir*mid,1.));
                    float2 at=pos.xy/pos.w*float2(.5,-.5)+.5;
                    if(pos.z/pos.w>depth.SampleLevel(nearest,at,0)){hi=mid;hit=at;}
                    else lo=mid;
                }
            }
            float margin=min(min(hit.x,1.-hit.x),min(hit.y,1.-hit.y));
            float fade=smoothstep(.0,.09,margin)*(1.-smoothstep(14.,31.,t));
            float2 smear=px*float2(.8,2.4)*min(t*.4,3.);
            float3 r=image.SampleLevel(linearSampler,hit,0).rgb*.5;
            r+=.25*(image.SampleLevel(linearSampler,hit-smear,0).rgb+image.SampleLevel(linearSampler,hit+smear,0).rgb);
            return r*fade*smoothstep(.19,.89,wet)*(.18+.34*pow(1.-saturate(dir.y),3.));
        }
        last=t;
    }
    return 0.;
}
float4 post(Screen vtx):SV_TARGET{
    float2 uv=vtx.uv,d=uv-.5;
    float3 c=image.Sample(linearSampler,uv).rgb;
    float2 px=1./float2(info.x,info.w);
    float3 neighbors=image.Sample(linearSampler,uv+float2(px.x,0)).rgb+image.Sample(linearSampler,uv-float2(px.x,0)).rgb
                    +image.Sample(linearSampler,uv+float2(0,px.y)).rgb+image.Sample(linearSampler,uv-float2(0,px.y)).rgb;
    c+=clamp((c-neighbors*.25)*.12,-.025,.025);
    // Camera travel over a short shutter interval, attenuated near the
    // chase car and excluded on cockpit surfaces and distant sky.
    if(dot(shutter.xyz,shutter.xyz)>.001){
        float sceneDepth=depth.SampleLevel(nearest,uv,0);
        float3 world=unproject(uv,sceneDepth);
        float4 prev=mul(vp,float4(world+shutter.xyz,1.));
        float edge=smoothstep(.145,.39,length(d*float2(1.35,.8)));
        if(prev.w>2.25&&prev.w<74.&&edge>.001){
            float2 motion=(prev.xy/prev.w*float2(.5,-.5)+.5-uv)*edge;
            motion*=min(1.,.026/max(length(motion),.0001));
            float3 sum=c;
            float weight=1.;
            for(int j=1;j<=6;j++){
                float2 at=uv+motion*(float(j)/6.-.58);
                float diff=abs(depth.SampleLevel(nearest,at,0)-sceneDepth);
                float w=1.-smoothstep(.006,.035,diff*prev.w);
                sum+=image.SampleLevel(linearSampler,at,0).rgb*w;
                weight+=w;
            }
            c=sum/weight;
        }
    }
    float3 glow=0;
    for(int i=-2;i<=2;i++)for(int j=-2;j<=2;j++){
        float2 offset=float2(i,j);
        float weight=exp(-dot(offset,offset)*.36);
        glow+=weight*blur.Sample(linearSampler,uv+offset*px*6.).rgb;
        glow+=.38*weight*blur.Sample(linearSampler,uv+offset*px*17.).rgb;
    }
    bool missionFloor=(info.y>=4&&info.y<=8)||info.y==10;
    if((info.y==2&&uv.y>.32)||(info.y<0&&uv.y>.5)||missionFloor){
        float3 bounce=pavementReflection(uv,px,depth,image);
        c+=bounce*(info.y<0?.58:1.);
    }
    c*=contact(depth,uv,px);
    c+=glow*.039;
    // Soft glare around the visible sun; sample scene brightness for occlusion.
    if(info.y==0||info.y==9||info.y<0){
        float4 sunClip=mul(vp,float4(sunDir.xyz,0.));
        if(sunClip.w>.01){
            float2 sunUV=sunClip.xy/sunClip.w*float2(.5,-.5)+.5;
            float2 offset=(uv-sunUV)*float2(info.x/info.w,1.);
            float strength=smoothstep(.32,1.4,blur.SampleLevel(linearSampler,sunUV,0).r);
            strength*=1.-smoothstep(.42,.52,max(abs(sunUV.x-.5),abs(sunUV.y-.5)));
            // Integrate light through gaps in silhouettes using the resolved sky.
            if(strength>.01&&dot(offset,offset)<.52){
                float shafts=0.;
                float jitter=hash(floor(vtx.pos.xy));
                for(int j=0;j<12;j++){
                    float t=(float(j)+jitter)/12.;
                    float2 at=lerp(uv,sunUV,t*.86);
                    shafts+=step(.99999,depth.SampleLevel(nearest,at,0))*(1.-t);
                }
                c+=float3(1.,.59,.31)*strength*shafts*.019*exp(-dot(offset,offset)*11.);
            }
            c+=strength*float3(1.,.51,.22)*(.22*exp(-dot(offset,offset)*14.)+.17*exp(-abs(offset.y)*165.-abs(offset.x)*4.));
        }
    }
    if(info.z>.001){
        for(int i=1;i<=5;i++)c=lerp(c,image.Sample(linearSampler,uv-d*(.009*i)).rgb,info.z*dot(d,d)*.33);
    }
    c*=1.078-.41*dot(d,d);
    // Continuous highlight roll-off, with a different shadow lift at night.
    float3 excess=max(c-.69,0.);
    c=min(c,.69)+.31*(1.-exp(-excess/.31));
    float luma=dot(c,float3(.2126,.7152,.0722));
    bool night=info.y==2||(info.y>=5&&info.y<=8)||info.y==10;
    // Filmic toe with cool shadows and warmer mids on the waterfront.
    float shadows=1.-smoothstep(.03,.46,luma);
    c+=.16*(c-.5)*c*(1.-c)*4.;
    c=lerp(((float3)luma),c,night?1.12:1.045);
    c+=shadows*float3(-.004,.009,.018);
    if(info.y<=0)c+=float3(.047,.014,-.02)*luma*(1.-luma)*3.;
    c+=float3(.007,.013,.021)*(1.-smoothstep(.0,.48,luma))*(night?.84:.46);
    c+=float3(.022,.009,-.018)*smoothstep(.38,.88,luma)*(night?.12:1.);
    c+=(hash(vtx.pos.xy)-.5)/255.;
    if(info.y<0)c*=.30+.7*smoothstep(.06,.51,uv.x);
    return float4(saturate(c),1);
}
struct Glyph {float2 p:POSITION;float2 uv:TEXCOORD;float4 color:COLOR;};
struct Mark {float4 pos:SV_POSITION;float2 uv:TEXCOORD;float4 color:COLOR;};
Mark uiVert(Glyph g){
    Mark o={float4(g.p,0,1),g.uv,g.color};return o;
}
float4 uiFrag(Mark m):SV_TARGET{
    return float4(m.color.rgb,m.color.a*(m.uv.x<0?1.:image.Sample(linearSampler,m.uv).r));
}
