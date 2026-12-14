#include <metal_stdlib>
using namespace metal;
struct Frame {float4x4 vp,light,inv;float4 eye,sun,info,wake,headlamps,shutter;};
struct Instance {float4x4 model;float4 paint;uint surface;};
struct Vertex {packed_float3 p,n;uint col,k;};
struct Out {float4 pos[[position]];float3 w,n,color;uint k [[flat]];float2 mirrorUV,st;float3 tangent;float signB;uint layer [[flat]];};
struct Screen {float4 pos[[position]];float2 uv;};
vertex Screen screen(uint i[[vertex_id]]){
    float2 p=float2(i==2?3:-1,i==1?3:-1);
    return {float4(p,1,1),p*float2(.5,-.5)+.5};
}
vertex float4 depthVert(uint i[[vertex_id]],device const Vertex *v[[buffer(0)]],constant Frame &f[[buffer(1)]],constant Instance &obj[[buffer(2)]]){
    return f.light*obj.model*float4(v[i].p,1);
}
vertex Out worldVert(uint i[[vertex_id]],device const Vertex *v[[buffer(0)]],constant Frame &f[[buffer(1)]],constant Instance &obj[[buffer(2)]]){
    Vertex a=v[i];float4 w=obj.model*float4(a.p,1);
    float3 c=float3((a.col>>16)&255,(a.col>>8)&255,a.col&255)/255.;
    if(a.k==1||a.k==10)c=obj.paint.rgb;
    if(a.k==3&&obj.paint.a>0)c=obj.paint.a==1?float3(1,.64,.19):float3(.118,.14,.18);
    uint k=a.k&255u;
    if(k>=13&&k<=17)c=float3(float(a.col&65535u)/65535.,1.-float(a.col>>16)/65535.,float(a.k>>8)/255.);
    uint layer=obj.surface;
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
    constexpr float size[]={3.8,4.,4.,5.,3.,.84,.48,1.1,4.,.36,2.,1.4,.75,2.,.19,.33};
    // Choose a single projection per triangle even on smoothly shaded meshes.
    uint j=i-i%3;
    float3 n=abs(cross(float3(v[j+1].p)-float3(v[j].p),float3(v[j+2].p)-float3(v[j].p)));
    bool side=n.x>max(n.y,n.z),top=!side&&n.y>n.z;
    float3 t=side?float3(0,0,1):float3(1,0,0);
    float3 b=top?float3(0,0,1):float3(0,1,0);
    float2 st=float2(dot(float3(a.p),t),dot(float3(a.p),b))/size[layer];
    float2 uv=k==9?float2(a.p.x/1.36,a.p.z/2.71):float2((.56-a.p.x)/.36,(.352-a.p.y)/.102);
    if(k==5)uv=float2((a.k&256u)?1.:-1.,float(a.k>>9)-1.);
    return {f.vp*w,w.xyz,(obj.model*float4(a.n,0)).xyz,c,k,uv,st,
            (obj.model*float4(t,0)).xyz,sign(dot(cross(float3(a.n),t),b)),layer};
}
float hash(float2 p){float3 q=fract(p.xyx*.1031);q+=dot(q,q.yzx+33.33);return fract((q.x+q.y)*q.z);}
float noise(float2 p){
    float2 q=floor(p),u=fract(p);u=u*u*(3.-2.*u);
    return mix(mix(hash(q),hash(q+float2(1,0)),u.x),mix(hash(q+float2(0,1)),hash(q+1.),u.x),u.y);
}
float3 sky(float3 d,constant Frame &f){
    float h=max(0.,d.y);bool night=f.info.y==2||(f.info.y>=5&&f.info.y<=8)||f.info.y==10,day=f.info.y==1||f.info.y==3||f.info.y==4||f.info.y==11;
    float3 high=night?float3(.009,.021,.054):day?float3(.105,.32,.61):float3(.13,.135,.39);
    float3 mid=night?float3(.104,.09,.26):day?float3(.37,.63,.85):float3(.79,.34,.51);
    float3 low=night?float3(.45,.14,.29):day?float3(.87,.89,.92):float3(1.05,.61,.35);
    float3 col=mix(mix(low,mid,smoothstep(.0,.28,h)),high,smoothstep(.13,.74,h));
    float3 sun=f.sun.xyz;
    float ds=length(d-sun),r=night?.027:.025;
    float3 glow=night?float3(.44,.55,1):float3(1,.70,.38);
    col+=glow*((night?.13:.51)*exp(-ds*4)+.48*exp(-abs(ds-r)*34));
    if(night){
        col+=step(.998,hash(floor(d.xy*650)))*smoothstep(.06,.32,h)*.61;
        if(ds<r){
            float2 uv=(d.xy-sun.xy)/r;
            float crater=noise(uv*5)*.24+noise(uv*13)*.11;
            col=float3(.83,.94,1.18)*(1.36-crater-.3*uv.x);
        }
    }else col+=float3(4.,3.7,2.9)*(1.-smoothstep(r-.001,r+.001,ds));
    return col;
}
float density(texture3d<float> volume,float3 p,float time){
    constexpr sampler repeat3(filter::linear,address::repeat);
    float h=(p.y-95.)/86.;
    float3 q=(p+float3(2.2,0,.68)*time)*float3(.011,.016,.011)/64.;
    float v=.58*volume.sample(repeat3,q,level(0)).r+
            .28*volume.sample(repeat3,q*2.35,level(0)).r+
            .14*volume.sample(repeat3,q*6.2,level(0)).r;
    return saturate(5.2*(v-.49-.52*(h-.45)*(h-.45)))*smoothstep(0.,.21,h)*(1-smoothstep(.72,1.,h));
}
float cloudShadow(texture3d<float> volume,float3 p,constant Frame &f){
    float3 stepSun=f.sun.xyz/f.sun.y;
    float3 samplePos=p+(132.-p.y)*stepSun;
    float optical=density(volume,samplePos,f.eye.w)+density(volume,samplePos+stepSun*21.,f.eye.w);
    return exp(-.54*optical);
}
fragment float4 background(Screen in[[stage_in]],constant Frame&f[[buffer(1)]],texture3d<float> volume[[texture(6)]]){
    float4 w=f.inv*float4(in.uv*float2(2,-2)+float2(-1,1),.98,1);
    float3 d=normalize(w.xyz/w.w-f.eye.xyz),clearSky=sky(d,f);
    if(d.y<.025||f.eye.y>180.)return float4(clearSky,1);
    bool night=f.info.y==2||(f.info.y>=5&&f.info.y<=8)||f.info.y==10;
    bool sunset=f.info.y<=0||f.info.y==9;
    float3 key=night?float3(.48,.57,.97):sunset?float3(1.47,.72,.44):float3(1.25,1.14,1.02);
    float3 fill=night?float3(.043,.061,.10):sunset?float3(.40,.23,.385):float3(.41,.57,.79);
    float ds=86./(20.*d.y);
    float3 p=f.eye.xyz+d*(max(0.,95.-f.eye.y)/d.y+ds*hash(floor(in.pos.xy)));
    float rim=powr(saturate(dot(d,f.sun.xyz)),12.);
    float trans=1.;
    float3 scatter=0;
    for(int i=0;i<20&&trans>.035;i++,p+=ds*d){
        float rho=density(volume,p,f.eye.w);
        if(rho<.003)continue;
        float shade=exp(-1.6*density(volume,p+f.sun.xyz*29.,f.eye.w)-.8*density(volume,p+f.sun.xyz*66.,f.eye.w));
        float a=1.-exp(-rho*ds*.042);
        scatter+=trans*a*(fill*(.65+.005*(p.y-95.))+key*shade*(.58+.76*rim));
        trans*=1.-a;
    }
    return float4(mix(clearSky,clearSky*trans+scatter,smoothstep(.025,.16,d.y)),1);
}
// Inverse of the four 90 degree views in captureSurroundings.
float4 localReflection(float3 d,texture2d<float> panorama){
    constexpr sampler linear(filter::linear,address::clamp_to_edge);
    bool side=abs(d.x)>abs(d.z);
    float major=max(.001,max(abs(d.z),abs(d.x)));
    float2 tile=side?float2(1,d.x<0?1:0):float2(0,d.z>0?1:0);
    float x=side?d.z*sign(d.x):-d.x*sign(d.z);
    float2 q=float2(x,-d.y)/major;
    float2 st=clamp(q*.5+.5,.003,.997);
    float4 color=panorama.sample(linear,(tile+st)*.5,level(0));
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
        energy+=mix(teal,pink,.5+.5*sin(q.z*.55+time))*exp(-abs(abs(q.x)-11.)*.52)*.64;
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
            energy+=mix(teal,pink,smoothstep(-.8,.8,sin(time*6.)))*spill(p,n,beacon,4.)*1.36;
        }
    }else if(map==10){
        energy+=pink*exp(-abs(abs(p.x)-8.9)*.58)*.76;
        energy+=teal*spill(p,n,float3(0,3,-3),3.2)*.86;
        energy+=float3(.16,.29,1.)*exp(-abs(p.z+6.2)*.46)*.66;
    }
    return energy*(.19+base*.82)+mist;
}
fragment float4 lit(Out in[[stage_in]],constant Frame&f[[buffer(1)]],depth2d<float> depth[[texture(0)]],texture2d<float> rear[[texture(1)]],
    texture2d<float> previous[[texture(10)]],texture2d<float> panorama[[texture(9)]],texture2d<float> host[[texture(2)]],texture2d<float> fox[[texture(3)]],texture2d<float> mc[[texture(4)]],
    texture2d<float> sam[[texture(7)]],texture2d<float> papa[[texture(8)]],
    texture2d_array<float> maps[[texture(5)]],texture3d<float> volume[[texture(6)]]){
    if(in.k==12){
        constexpr sampler mir(filter::linear,address::clamp_to_edge);
        return float4(rear.sample(mir,in.mirrorUV).rgb*float3(.82,.94,1),1);
    }
    float3 p=in.w,N=normalize(in.n),V=normalize(f.eye.xyz-p),L=f.sun.xyz;
    if(dot(V,N)<0)N=-N;
    float dist=length(f.eye.xyz-p),night=float(f.info.y==2||(f.info.y>=5&&f.info.y<=8)||f.info.y==10),time=f.eye.w;
    float3 base=in.color;
    float rough=.82;
    if(in.layer==6&&in.k==0){
        // Fine satin dashboard plastic. Fade the grain below pixel scale.
        float2 grain=in.st*180.;
        float detail=1.-smoothstep(.35,1.1,length(fwidth(grain)));
        base*=1.+.065*(noise(grain)-.5)*detail;
        rough=.74;
    }else if(in.k==0||in.k==1||in.k==3||in.k==4||in.k==5||in.k==7||in.k==8){
        constexpr sampler tile(filter::linear,mip_filter::linear,address::mirrored_repeat,max_anisotropy(4));
        uint layer=in.layer;
        float3 axis=in.tangent-N*dot(in.tangent,N);
        float3 T=axis*rsqrt(max(1.e-8,dot(axis,axis)));
        float3 B=cross(N,T)*in.signB;
        float2 st=in.st;
        float4 m=maps.sample(tile,st,layer);
        if(dist<15.&&layer!=7){
            st+=(m.b-.5)*float2(dot(V,T),dot(V,B))*.009*(1.-smoothstep(5.,15.,dist));
            m=maps.sample(tile,st,layer);
        }
        float4 albedo=maps.sample(tile,st,layer+16);
        float intensity=layer==0?.58:layer==14?.24:layer==9?.48:layer==12?.32:1.;
        base*=mix(float3(1),2.*albedo.rgb*albedo.a,intensity);
        rough=m.a;
        float2 slope=(2.*m.xy-1.)*mix(float2(1),float2(-1),step(.5,fract(st*.5)));
        N=normalize(N+(slope.x*T+slope.y*B)*intensity*(layer==7||layer==13?.08:.46));
    }
    float3 ref=reflect(-V,N);

    float fres=powr(saturate(1-dot(N,V)),3.);
    float3 specLight=mix(float3(1,.83,.65),float3(.64,.77,1.),night);
    float3 fog=mix(float3(.93,.57,.51),float3(.16,.12,.32),night);
    if(f.info.y==1||f.info.y==3||f.info.y==4||f.info.y==11)fog=float3(.71,.81,.94);
    float3 c;
    float4 shadow=f.light*float4(p+N*.019,1);
    float2 uv=shadow.xy*float2(.5,-.5)+.5;
    float light=1;
    if(all(uv>0.)&&all(uv<1.)&&shadow.z>0&&shadow.z<1){
        constexpr sampler ss(coord::normalized,filter::linear,address::clamp_to_edge,compare_func::less_equal);
        light=0.;
        for(int i=-1;i<=1;i+=2)for(int j=-1;j<=1;j+=2)
            light+=.25*depth.sample_compare(ss,uv+float2(i,j)*.62/float(depth.get_width()),shadow.z-.000048);
    }
    light=mix(1.,light,1.-smoothstep(.41,.5,max(abs(uv.x-.5),abs(uv.y-.5))));
    if(light>.01&&f.info.y!=6)light*=cloudShadow(volume,p,f);
    float lambert=max(0.,dot(N,L))*light;
    float3 ambient=mix(float3(.446,.488,.55),float3(.24,.295,.408),night)+.14*N.y;
    bool dusk=f.info.y<=0||f.info.y==9;
    if(dusk)specLight=float3(1.32,.93,.62);
    float edgeLight=powr(saturate(1.-dot(N,V)),2.)*saturate(.45+dot(N,L));
    ambient+=float3(.09,.045,.02)*saturate(-N.y);
    ambient+=specLight*edgeLight*.26*light;
    c=base*(ambient+specLight*(1.04*lambert));
    c+=specLight*light*(1.-rough)*.31*powr(saturate(dot(ref,L)),mix(115.,7.,rough));
    if(in.layer==14&&in.k==0)c+=base*float3(.28,.22,.17)*(1.-smoothstep(.65,1.3,dist));
    if(f.info.y==5&&in.layer==3)c*=float3(.18,.24,.39);
    if(f.info.y==5&&in.k==0&&in.layer!=3){
        float key=saturate(dot(N,normalize(float3(-.5,.65,.76))));
        c+=base*(.15+.45*key)*float3(1,.86,.72);
        c+=fres*base*float3(.12,.28,.45);
    }
    if(in.k==18){
        // Clear coat over painted aluminium, with subtle seams in model space.
        float2 uv=in.st*float2(.45,.31);
        float2 seam=abs(fract(uv+.5)-.5);
        float2 fw=max(fwidth(uv),float2(.0001));
        float score=max(0.,1.-min(seam.x/fw.x,seam.y/fw.y));
        float highlight=powr(saturate(dot(ref,L)),106.)*light;
        float3 ambientSky=sky(float3(ref.x,abs(ref.y),ref.z),f);
        c*=1.-score*.105*(1.-smoothstep(24.,94.,dist));
        c+=specLight*highlight*.94+ambientSky*(.046+.21*fres)*smoothstep(-.4,.4,ref.y);
        c+=float3(.12,.19,.29)*fres;
    }
    if(f.info.y==9&&in.layer==0&&in.k==0&&abs(p.y-2.)<.08){
        float patch=noise(p.xz*.19);
        float tyre=abs(abs(p.x)-4.)+.24*patch;
        c*=1.-.24*(1.-smoothstep(.25,1.23,tyre));
        c+=sky(ref,f)*fres*smoothstep(.32,.85,patch)*.38;
    }
    if(f.info.y==11&&in.k==0){
        float3 cell=floor(p*8.+N*.02);
        c*=.93+.14*hash(cell.xz+cell.y*13.);
        c+=base*float3(.28,.155,.05)*saturate(N.y+.45);
    }
    if(in.k==6){
        float2 q=p.xz;
        float2 slope=float2(0);
        float2 dir=float2(.81,.586);
        float footprint=max(length(dfdx(q)),length(dfdy(q)));
        q+=float2(noise(q*.038+time*.067),noise(q*.057-time*.041))*3.2;
        float freq=.52,amp=.075;
        for(int i=0;i<6;i++){
            slope+=dir*cos(dot(q,dir)*freq+time*(1.4+sqrt(freq)))*amp*(1.-smoothstep(.72,3.,freq*footprint));
            dir=float2(dir.x*.36-dir.y*.933,dir.x*.933+dir.y*.36);
            freq*=1.83;amp*=.81;
        }
        float ripple=noise(q*float2(2.1,6.3)+time*1.7);
        slope+=(ripple-.5)*.11*(1.-smoothstep(.08,.38,footprint));
        float3 wn=normalize(float3(slope.x,1,slope.y));
        float3 ray=reflect(-V,wn);
        float fr=.035+.74*powr(1-saturate(dot(V,wn)),4.);
        float shoal=f.info.y==9?.27+.29*noise(q*.016):smoothstep(495.,635.,abs(q.y-895.));
        float3 water=mix(float3(.012,.153,.245),float3(.025,.55,.49),shoal);
        water=mix(water,float3(.016,.047,.128),night);
        float glint=powr(saturate(dot(ray,L)),180.);
        float3 reflected=sky(float3(ray.x,abs(ray.y),ray.z),f);
        if(ray.y>.04){
            float3 cloudPos=p+ray*((136.-p.y)/ray.y);
            float cloud=density(volume,cloudPos,time)*smoothstep(.04,.18,ray.y);
            reflected=mix(reflected,mix(float3(.84,.84,.91),float3(.12,.13,.31),night),cloud*.72);
        }
        c=mix(water*(.73+.12*light+.22*ripple),reflected,fr);
        c+=glint*specLight*light*1.6;
        float2 trail=(p.xz-f.wake.xy)*f.wake.z;
        if(f.wake.w>0&&trail.y>0&&trail.y<27){
            float d=abs(trail.x)-1.4-.26*trail.y;
            float foam=(1-smoothstep(.04,1.2+trail.y*.052,abs(d+ripple*.78)));
            foam+=.62*(1-smoothstep(.25,1.35,abs(abs(trail.x)-1.32)))*exp(-trail.y*.11);
            float churn=noise(trail*float2(5.,2.)-time*2.7);
            float turbulence=noise(trail*float2(1.7,.64)-time*1.35);
            foam+=smoothstep(.41,.78,churn*.58+turbulence*.42)*(1.-smoothstep(.35,2.+trail.y*.18,abs(trail.x)));
            c=mix(c,float3(.79,.97,1),saturate(foam*(.38+ripple)*f.wake.w*(1-trail.y/27)));
        }
    }
    if(in.k==7&&abs(N.y)<.8){
        constexpr sampler walls(filter::linear,mip_filter::linear,address::repeat,max_anisotropy(4));
        float2 wallUV=float2(p.x+p.z,-p.y)/float2(15.,13.2);
        wallUV.x+=in.color.g*6.;
        uint variant=uint((in.color.r+in.color.g)*255.+.5)%3u;
        uint facade=night>.5?35u:32u+variant;
        float3 tileColor=maps.sample(walls,wallUV,facade).rgb;
        if(night>.5)tileColor*=.69+.45*hash(floor(float2(wallUV.x,wallUV.y)*4.));
        float skyLight=saturate(ref.y*2.+.16);
        float3 reflection=sky(ref,f)*(.11+.26*skyLight);
        float glass=1.-smoothstep(.24,.68,dot(tileColor,float3(.3,.55,.15)));
        float3 indirect=ambient+specLight*lambert*.97;
        c=tileColor*indirect*mix(float3(.91),in.color,.16)+reflection*glass;
        if(night>.5){
            float3 neon=mix(float3(.14,.66,1.),float3(1.,.09,.39),step(.5,fract(in.color.g*19.)));
            float falloff=exp(-abs(fract(wallUV.x)-.5)*15.);
            c=tileColor*float3(1.08,1.09,1.23)+reflection*.45+neon*(falloff*.12+.11*exp(-abs(p.y-5.)*.17));
        }
        c+=specLight*powr(saturate(dot(ref,L)),82.)*light*glass*.81;
    }
    if(in.k==1||in.k==3||in.k==4||in.k==8){
        float angle=atan2(ref.x,ref.z);
        float houses=step(ref.y,.032+.18*hash(float2(floor(angle*17),11)));
        float3 env=sky(ref,f)*.73;
        if(ref.y>.04&&dist<32.){
            float3 cloudPos=p+ref*((136.-p.y)/ref.y);
            float cover=density(volume,cloudPos,time)*smoothstep(.04,.24,ref.y);
            env=mix(env,night>.5?float3(.21,.22,.38):dusk?float3(1.,.51,.37):float3(.98,.99,1.),cover*.76);
        }
        float skyline=hash(float2(floor(angle*24),1.));
        float strip=smoothstep(.006,.026,ref.y)*(1.-smoothstep(.025,.055,ref.y));
        env+=float3(.78,.77,.71)*strip;
        env=mix(env,float3(.035,.058,.081)+skyline*.077,houses);
        env+=float3(1.,.79,.52)*smoothstep(.96,.996,cos(angle*26))*houses*(.19+.57*night);
        env+=float3(.73,.84,1.)*powr(saturate(1.-abs(ref.y-.24)),17.)*.35;
        float spec=powr(saturate(dot(ref,L)),82.)*light;
        float3 neon=mix(float3(.06,.68,1.),float3(1.,.06,.36),step(0.,ref.x));
        env+=night*neon*(.28*exp(-abs(ref.y-.21)*9.)+.52*powr(abs(sin(angle*5.)),24.));
        // Long, narrow highlights on the clear coat from the horizon and roadside strips.
        float horizon=exp(-abs(ref.y-.105)*44.);
        env+=horizon*mix(float3(.82,.78,.62),neon*1.7,night);
        env+=night*neon*1.13*exp(-abs(ref.y+.13)*52.);
        if(f.sun.w>.5&&dist<32.){
            float4 local=localReflection(ref,panorama);
            if(f.shutter.w<1.)local=mix(localReflection(ref,previous),local,f.shutter.w);
            float strength=local.a*(1.-smoothstep(14.,32.,dist));
            env=mix(env,local.rgb*(1.17+.28*night),strength*.91);
        }
        if(in.k==4)return float4(env*.84+base*.09+spec*.76,.69+.26*fres);
        if(in.k==1){
            float facing=saturate(dot(N,V));
            float coat=.17+.73*powr(1.-facing,3.);
            float flake=powr(saturate(dot(ref,L)),26.)*light;
            c=c*(.96-.42*coat)+env*(coat+.15+night*.14)+specLight*spec*1.54;
            c+=base*flake*.31+float3(.055,.078,.099)*powr(max(0.,N.y),4.);
        }
        if(in.k==3)c=mix(c,env,.46)+spec;
        if(in.k==8&&f.info.y<0){
            c+=env*.22;
            float2 d=p.xz-float2(1.43,0);
            c+=float3(.09,.43,.48)*exp(-abs(length(d)-3.31)*5.)+float3(.43,.11,.19)*exp(-abs(p.z+5.9)*.81);
        }
    }
    if(in.k==5){
        float wet=noise(p.xz*.19+noise(p.zx*.48));
        if(in.mirrorUV.y>=0.){
            float x=in.mirrorUV.x,s=in.mirrorUV.y;
            float edge=1.-abs(x);
            float track=abs(fract(x*1.5+.5+.026*sin(s*.07854))-.5);
            float rubber=1.-smoothstep(.105,.21,abs(track-.154)+.065*wet);
            float grit=noise(p.xz*4.2);
            c*=1.-rubber*(.085+.15*grit)-.24*exp(-edge*16.);
            if(f.info.y==2){
                float3 rail=x>0.?float3(1.,.045,.28):float3(.04,.93,.91);
                float lamp=fract(s/16.+.5)-.5;
                float pool=exp(-lamp*lamp*28.-edge*edge*3.);
                float streak=abs(edge-.22+(grit-.5)*.11);
                c+=rail*(.19*exp(-edge*6.)+.36*exp(-streak*14.)*fres)*(.31+wet);
                c+=float3(.58,.78,1.)*pool*(.16+.19*wet);
            }
        }
        float streak=powr(saturate(1.-abs(sin((p.x+p.z)*.26+wet*.6))),4.);
        c+=mix(float3(.48,.64,.78),float3(.94,.58,.23),wet)*streak*night*.14;
        c+=sky(ref,f)*(.11+.18*night)*fres*smoothstep(.23,.74,wet);
        c+=noise(p.xz*.78)*.024;
        float sheen=smoothstep(.27,.75,wet)*(.13+.87*fres);
        c+=float3(1.,.51,.21)*sheen*powr(saturate(dot(ref,L)),22.)*light*.92;
        c+=night*sheen*float3(.09,.17,.23)*(.4+.6*noise(p.zx*float2(.21,1.4)));
        c+=specLight*powr(saturate(dot(ref,L)),13.)*.14*light;
        c+=night*float3(.035,.042,.054)*(.3+noise(p.xz*.39));
        if(f.info.y==2){
            float2 delta=p.xz-f.headlamps.xy,dir=f.headlamps.zw;
            float travel=dot(delta,dir),side=abs(dot(delta,float2(dir.y,-dir.x)));
            float cone=(side-.79)/(.68+.178*max(travel,0.));
            float beam=exp(-cone*cone)*smoothstep(2.,5.,travel)*(1.-smoothstep(10.,34.,travel));
            c+=float3(.87,.93,1.)*beam*(.12+base*.68);
            float2 tail=float2(side-.78,travel+2.42);
            c+=float3(.39,.012,.003)*exp(-dot(tail*float2(3.2,.56),tail));
        }
    }
    if(in.k==2||in.k==10)c=base*(in.k==2?1.89:1.14);
    if(in.k==2&&base.r>.9&&base.g<.17&&base.b<.24){
        // Saturated LED cores with a hot center under bloom.
        c+=float3(1.7,.065,.028);
    }
    if(in.k==2&&night>.5)c=mix(c,float3(dot(c,float3(.24,.62,.14))),.08);
    if(in.layer==11&&in.k==0){
        float transmission=powr(saturate(dot(L,-V)),3.)*light;
        c+=base*float3(.83,.64,.22)*(.22+transmission);
    }
    if(in.layer==3&&in.k==0)c*=float3(.77,.82,.59)*(.84+.29*noise(p.xz*.19));
    if(in.k>=13&&in.k<=17){
        constexpr sampler skin(filter::linear,mip_filter::linear,address::clamp_to_edge);
        float3 photo=in.k==13?host.sample(skin,base.xy).rgb:in.k==14?fox.sample(skin,base.xy).rgb:in.k==15?mc.sample(skin,base.xy).rgb:in.k==16?sam.sample(skin,base.xy).rgb:papa.sample(skin,base.xy).rgb;
        float3 tint=in.k==13?float3(.72,.47,.35):in.k==14?float3(.78,.57,.47):float3(.415,.23,.165);
        if(in.k==16)tint=float3(.85,.65,.49);
        if(in.k==17)tint=float3(.98,.75,.27);
        float key=saturate(dot(N,normalize(float3(-.5,.65,.76))));
        c=mix(photo,tint,base.z)*(.66+key*.35+lambert*.12)+float3(.045,.07,.13)*fres;
    }
    if(in.k==11){
        float flame=noise(p.xz*.87+float2(p.y*.35,time*3.))+noise(p.xy*1.5-time*2.)*.47;
        float heat=saturate(.64*dot(N,V)+1.2*flame-.63);
        c=mix(float3(.17,.085,.12),float3(1.75,.18,.018),smoothstep(.0,.54,heat));
        c=mix(c,float3(2.,1.43,.32),smoothstep(.52,.98,heat));
    }
    if(f.info.y==5||f.info.y==6||f.info.y==8||f.info.y==10){
        bool portrait=in.k>=13&&in.k<=17;
        float3 spillLight=missionLight(p,N,f.eye.xyz,V,dist,time,f.info.y,portrait?c:base);
        c+=spillLight*(portrait?.21:in.layer==14?.44:1.);
    }
    if(in.k==9)return float4(.009,.012,.021,.67*(1.-smoothstep(.38,1.,length(in.mirrorUV))));
    if(f.info.y==6&&in.k!=2&&in.k!=10){
        float2 delta=float2(abs(p.x)-5,p.z+7);
        c*=.81+float3(1.,.51,.19)*exp(-dot(delta,delta)*.045)*(.94+.05*sin(6*time));
    }
    float haze=1-exp(-dist*dist*(f.info.y==9?.0000021:f.info.y<0?.000031:f.info.y>=3?.000004:.000012));
    if(f.info.y==3&&f.eye.y>200)haze*=.12;
    return float4(mix(c,fog,haze*.95),1);
}
constexpr sampler linearSampler(filter::linear,address::clamp_to_edge);
fragment float4 extractGlow(Screen in[[stage_in]],texture2d<float> image[[texture(0)]]){
    float3 c=image.sample(linearSampler,in.uv).rgb;
    float peak=max(c.r,max(c.g,c.b));
    float knee=clamp(peak-.66,0.,.56);
    return float4(c*(max(knee*knee/1.12,peak-.94)/max(peak,.001)),1);
}
// Opposite depth taps cancel the slope of a flat surface. Suppress distant
// discontinuities so silhouettes do not darken unrelated background objects.
float contact(depth2d<float> z,float2 uv,float2 px){
    constexpr sampler nearest(filter::nearest,address::clamp_to_edge);
    float mid=z.sample(nearest,uv);
    if(mid>.9989)return 1.;
    float depth=.115/max(1.-mid,.0001);
    float radius=clamp(.24/depth,.002,.024);
    float occ=0.;
    float2 axis=float2(.966,.259);
    for(int i=0;i<6;i++){
        float r=radius*(i<3?.32:1.);
        float2 offset=round(axis*r/px.y)*px;
        float2 pair=float2(z.sample(nearest,uv+offset),z.sample(nearest,uv-offset));
        float2 slope=(pair-mid)*(depth/.115)/r;
        float2 angle=clamp(slope,-1.,1.)*(1.-smoothstep(2.,7.,abs(slope)));
        occ+=saturate(-angle.x-angle.y-.075);
        axis=float2(.5*axis.x-.866*axis.y,.866*axis.x+.5*axis.y);
        if(i==2)axis=float2(.707,.707);
    }
    return 1.-occ*.078*(1.-smoothstep(45.,95.,depth));
}
float3 unproject(float2 uv,float depth,constant Frame& f){
    float4 w=f.inv*float4(uv*float2(2,-2)+float2(-1,1),depth,1);
    return w.xyz/w.w;
}
// March only on near-horizontal pavement. Retain the sky/environment term
// when reflected geometry is occluded or leaves the screen.
float3 pavementReflection(float2 uv,float2 px,depth2d<float> depth,texture2d<float> image,constant Frame& f){
    constexpr sampler nearest(filter::nearest,address::clamp_to_edge);
    float z=depth.sample(nearest,uv);
    float3 p=unproject(uv,z,f);
    float3 dx=unproject(uv+float2(px.x,0),depth.sample(nearest,uv+float2(px.x,0)),f)-p;
    float3 dy=unproject(uv+float2(0,px.y),depth.sample(nearest,uv+float2(0,px.y)),f)-p;
    float3 n=cross(dx,dy);
    float3 ray=p-f.eye.xyz;
    if(z>.9978||n.y*n.y<.94*dot(n,n)||ray.y>-.45)return 0.;
    bool sea=f.info.y==4||f.info.y==7;
    if((sea||f.info.y>=5)&&abs(p.y-(sea?0.:f.info.y==5?6.:1.))>.09)return 0.;
    float wet=noise(p.xz*.54)+noise(p.xz*2.7)*.18;
    if(f.info.y==5||f.info.y==10)wet=.92;
    if(f.info.y==6)wet*=.7;
    float3 dir=normalize(ray*float3(1,-1,1));
    dir.y+=(noise(p.xz*10.)-.5)*(f.info.y==10?.006:.032);
    if(sea){
        float wave=noise(p.xz*float2(.7,1.9)+f.eye.w);
        dir.xz+=(float2(wave,wet)-.5)*.11;
        dir.y+=(wave-.5)*.13;
        wet=.72;
    }
    float2 hit=uv;
    float last=.18;
    for(int i=1;i<=16;i++){
        float t=.18+.115*float(i*i);
        float4 clip=f.vp*float4(p+dir*t,1.);
        if(clip.w<=0.)break;
        hit=clip.xy/clip.w*float2(.5,-.5)+.5;
        if(any(hit<.001)||any(hit>.999))break;
        float sceneZ=depth.sample(nearest,hit);
        float delta=(clip.z/clip.w-sceneZ)*clip.w*clip.w/.115;
        if(delta>0.){
            if(delta>1.3*(t-last)+.42)break;
            if(f.info.y==10||f.info.y==5){
                float lo=last,hi=t;
                for(int j=0;j<4;j++){
                    float mid=(lo+hi)*.5;
                    float4 pos=f.vp*float4(p+dir*mid,1.);
                    float2 at=pos.xy/pos.w*float2(.5,-.5)+.5;
                    if(pos.z/pos.w>depth.sample(nearest,at)){hi=mid;hit=at;}
                    else lo=mid;
                }
            }
            float margin=min(min(hit.x,1.-hit.x),min(hit.y,1.-hit.y));
            float fade=smoothstep(.0,.09,margin)*(1.-smoothstep(14.,31.,t));
            float2 smear=px*float2(.8,2.4)*min(t*.4,3.);
            float3 r=image.sample(linearSampler,hit,level(0)).rgb*.5;
            r+=.25*(image.sample(linearSampler,hit-smear,level(0)).rgb+image.sample(linearSampler,hit+smear,level(0)).rgb);
            return r*fade*smoothstep(.19,.89,wet)*(.18+.34*powr(1.-saturate(dir.y),3.));
        }
        last=t;
    }
    return 0.;
}
fragment float4 post(Screen in[[stage_in]],texture2d<float> image[[texture(0)]],texture2d<float> blur[[texture(1)]],depth2d<float> z[[texture(2)]],constant Frame&f[[buffer(1)]]){
    float2 uv=in.uv,d=uv-.5;
    float3 c=image.sample(linearSampler,uv).rgb;
    float2 px=1./float2(f.info.x,f.info.w);
    float3 neighbors=image.sample(linearSampler,uv+float2(px.x,0)).rgb+image.sample(linearSampler,uv-float2(px.x,0)).rgb
                    +image.sample(linearSampler,uv+float2(0,px.y)).rgb+image.sample(linearSampler,uv-float2(0,px.y)).rgb;
    c+=clamp((c-neighbors*.25)*.12,-.025,.025);
    // Camera travel over a short shutter interval, attenuated near the
    // chase car and excluded on cockpit surfaces and distant sky.
    if(dot(f.shutter.xyz,f.shutter.xyz)>.001){
        constexpr sampler nearest(filter::nearest,address::clamp_to_edge);
        float depth=z.sample(nearest,uv);
        float3 world=unproject(uv,depth,f);
        float4 prev=f.vp*float4(world+f.shutter.xyz,1.);
        float edge=smoothstep(.145,.39,length(d*float2(1.35,.8)));
        if(prev.w>2.25&&prev.w<74.&&edge>.001){
            float2 motion=(prev.xy/prev.w*float2(.5,-.5)+.5-uv)*edge;
            motion*=min(1.,.026/max(length(motion),.0001));
            float3 sum=c;
            float weight=1.;
            for(int j=1;j<=6;j++){
                float2 at=uv+motion*(float(j)/6.-.58);
                float diff=abs(z.sample(nearest,at)-depth);
                float w=1.-smoothstep(.006,.035,diff*prev.w);
                sum+=image.sample(linearSampler,at,level(0)).rgb*w;
                weight+=w;
            }
            c=sum/weight;
        }
    }
    float3 glow=0;
    for(int i=-2;i<=2;i++)for(int j=-2;j<=2;j++){
        float2 offset=float2(i,j);
        float weight=exp(-dot(offset,offset)*.36);
        glow+=weight*blur.sample(linearSampler,uv+offset*px*6.).rgb;
        glow+=.38*weight*blur.sample(linearSampler,uv+offset*px*17.).rgb;
    }
    bool missionFloor=(f.info.y>=4&&f.info.y<=8)||f.info.y==10;
    if((f.info.y==2&&uv.y>.32)||(f.info.y<0&&uv.y>.5)||missionFloor){
        float3 bounce=pavementReflection(uv,px,z,image,f);
        c+=bounce*(f.info.y<0?.58:1.);
    }
    c*=contact(z,uv,px);
    c+=glow*.039;
    // Soft glare around the visible sun; sample scene brightness for occlusion.
    if(f.info.y==0||f.info.y==9||f.info.y<0){
        float4 sunClip=f.vp*float4(f.sun.xyz,0.);
        if(sunClip.w>.01){
            float2 sunUV=sunClip.xy/sunClip.w*float2(.5,-.5)+.5;
            float2 offset=(uv-sunUV)*float2(f.info.x/f.info.w,1.);
            float strength=smoothstep(.32,1.4,blur.sample(linearSampler,sunUV,level(0)).r);
            strength*=1.-smoothstep(.42,.52,max(abs(sunUV.x-.5),abs(sunUV.y-.5)));
            // Integrate light through gaps in silhouettes using the resolved sky.
            if(strength>.01&&dot(offset,offset)<.52){
                constexpr sampler nearest(filter::nearest,address::clamp_to_edge);
                float shafts=0.;
                float jitter=hash(floor(in.pos.xy));
                for(int j=0;j<12;j++){
                    float t=(float(j)+jitter)/12.;
                    float2 at=mix(uv,sunUV,t*.86);
                    shafts+=step(.99999,z.sample(nearest,at))*(1.-t);
                }
                c+=float3(1.,.59,.31)*strength*shafts*.019*exp(-dot(offset,offset)*11.);
            }
            c+=strength*float3(1.,.51,.22)*(.22*exp(-dot(offset,offset)*14.)+.17*exp(-abs(offset.y)*165.-abs(offset.x)*4.));
        }
    }
    if(f.info.z>.001){
        for(int i=1;i<=5;i++)c=mix(c,image.sample(linearSampler,uv-d*(.009*i)).rgb,f.info.z*dot(d,d)*.33);
    }
    c*=1.078-.41*dot(d,d);
    // Continuous highlight roll-off, with a different shadow lift at night.
    float3 excess=max(c-.69,0.);
    c=min(c,.69)+.31*(1.-exp(-excess/.31));
    float luma=dot(c,float3(.2126,.7152,.0722));
    bool night=f.info.y==2||(f.info.y>=5&&f.info.y<=8)||f.info.y==10;
    // Filmic toe with cool shadows and warmer mids on the waterfront.
    float shadows=1.-smoothstep(.03,.46,luma);
    c+=.16*(c-.5)*c*(1.-c)*4.;
    c=mix(float3(luma),c,night?1.12:1.045);
    c+=shadows*float3(-.004,.009,.018);
    if(f.info.y<=0)c+=float3(.047,.014,-.02)*luma*(1.-luma)*3.;
    c+=float3(.007,.013,.021)*(1.-smoothstep(.0,.48,luma))*(night?.84:.46);
    c+=float3(.022,.009,-.018)*smoothstep(.38,.88,luma)*(night?.12:1.);
    c+=(hash(in.pos.xy)-.5)/255.;
    if(f.info.y<0)c*=.30+.7*smoothstep(.06,.51,uv.x);
    return float4(saturate(c),1);
}
struct Glyph {float2 point,uv;float4 color;};
struct Mark {float4 position[[position]];float2 uv;float4 color;};
vertex Mark uiVert(uint i[[vertex_id]],device const Glyph *g[[buffer(0)]]){
    return {float4(g[i].point,0,1),g[i].uv,g[i].color};
}
fragment float4 uiFrag(Mark m[[stage_in]],texture2d<float> atlas[[texture(0)]]){
    return float4(m.color.rgb,m.color.a*(m.uv.x<0?1.:atlas.sample(linearSampler,m.uv).r));
}
