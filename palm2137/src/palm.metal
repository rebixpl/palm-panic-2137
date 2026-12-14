#include <metal_stdlib>
using namespace metal;
struct Frame {float4x4 vp,light,inv;float4 eye,sun,info,wake;};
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
    if(k==5||a.col==0x3e4253)layer=0;
    else if(k==1)layer=7;
    else if(k==3||a.col==0x49385b||a.col==0x5d4167)layer=12;
    else if(k==4||k==7)layer=13;
    else if(a.col==0xb0a595||a.col==0x977952||a.col==0x1b1416||a.col==0x523e32||a.col==0xe9dbac||a.col==0x241d24)layer=15;
    else if(a.col==0xc37d55||a.col==0xb87858||a.col==0xc89278||a.col==0x6a3b2a||a.col==0xb96e46||a.col==0xca8460||a.col==0xd9a57e||a.col==0xf9bd43)layer=14;
    else if(a.col==0x06715a||a.col==0x259c60||a.col==0x6bbd40||a.col==0x108468||a.col==0x56b865)layer=11;
    else if(a.col==0x905232||a.col==0x784138||a.col==0xc08658||a.col==0x663747)layer=10;
    else if(a.col==0xffedcf||a.col==0x675770||a.col==0x584961||a.col==0xf9eed7)layer=8;
    else if(a.col==0xffdb91)layer=2;
    else if(a.col==0xacc966||a.col==0x73ad51||a.col==0x458858||a.col==0x428253||a.col==0x577060)layer=3;
    else if(a.col==0xb88153||a.col==0xc79568||a.col==0x95562e||a.col==0x82412e||a.col==0x945d3d)layer=4;
    constexpr float size[]={3.8,4.,4.,5.,3.,.84,.48,1.1,4.,.36,2.,1.4,.75,2.,.19,.33};
    // Choose a single projection per triangle even on smoothly shaded meshes.
    uint j=i-i%3;
    float3 n=abs(cross(float3(v[j+1].p)-float3(v[j].p),float3(v[j+2].p)-float3(v[j].p)));
    bool side=n.x>max(n.y,n.z),top=!side&&n.y>n.z;
    float3 t=side?float3(0,0,1):float3(1,0,0);
    float3 b=top?float3(0,0,1):float3(0,1,0);
    float2 st=float2(dot(float3(a.p),t),dot(float3(a.p),b))/size[layer];
    return {f.vp*w,w.xyz,(obj.model*float4(a.n,0)).xyz,c,k,float2((.56-a.p.x)/.36,(.352-a.p.y)/.102),st,
            (obj.model*float4(t,0)).xyz,sign(dot(cross(float3(a.n),t),b)),layer};
}
float hash(float2 p){float3 q=fract(p.xyx*.1031);q+=dot(q,q.yzx+33.33);return fract((q.x+q.y)*q.z);}
float noise(float2 p){
    float2 q=floor(p),u=fract(p);u=u*u*(3.-2.*u);
    return mix(mix(hash(q),hash(q+float2(1,0)),u.x),mix(hash(q+float2(0,1)),hash(q+1.),u.x),u.y);
}
float3 sky(float3 d,constant Frame &f){
    float h=max(0.,d.y);bool night=f.info.y==2||(f.info.y>=5&&f.info.y<=8)||f.info.y==10,day=f.info.y==1||f.info.y==3||f.info.y==4||f.info.y==11;
    float3 high=night?float3(.016,.017,.096):day?float3(.11,.38,.84):float3(.15,.081,.43);
    float3 mid=night?float3(.15,.064,.39):day?float3(.27,.72,1.):float3(.95,.218,.44);
    float3 low=night?float3(.65,.098,.38):day?float3(1,.84,.61):float3(1.38,.54,.27);
    float3 col=mix(mix(low,mid,smoothstep(.0,.22,h)),high,smoothstep(.11,.48,h));
    float3 sun=f.sun.xyz;
    float ds=length(d-sun),r=night?.051:(f.info.y<0?.079:.105);
    float3 glow=night?float3(.44,.55,1):float3(1,.49,.11);
    col+=glow*(.21*exp(-ds*4)+.48*exp(-abs(ds-r)*23));
    if(night){
        col+=step(.998,hash(floor(d.xy*650)))*smoothstep(.06,.32,h)*.61;
        if(ds<r){
            float2 uv=(d.xy-sun.xy)/r;
            float crater=noise(uv*5)*.24+noise(uv*13)*.11;
            col=float3(.83,.94,1.18)*(1.36-crater-.3*uv.x);
        }
    }else if(ds<r&&(day||d.y>.14||fract(d.y*56)>.235))col+=glow*1.52+float3(.66,.62,.34);
    return col;
}
float density(texture3d<float> volume,float3 p,float time){
    constexpr sampler repeat3(filter::linear,address::repeat);
    float h=(p.y-95.)/86.;
    float3 q=(p+float3(2.2,0,.68)*time)*float3(.008,.015,.008)/64.;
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
    bool sunset=f.info.y<=0;
    float3 key=night?float3(.48,.57,.97):sunset?float3(1.47,.72,.44):float3(1.25,1.14,1.02);
    float3 fill=night?float3(.066,.055,.16):sunset?float3(.48,.16,.35):float3(.41,.57,.79);
    float ds=86./(16.*d.y);
    float3 p=f.eye.xyz+d*(max(0.,95.-f.eye.y)/d.y+ds*hash(floor(in.pos.xy)));
    float rim=powr(saturate(dot(d,f.sun.xyz)),12.);
    float trans=1.;
    float3 scatter=0;
    for(int i=0;i<16&&trans>.035;i++,p+=ds*d){
        float rho=density(volume,p,f.eye.w);
        if(rho<.003)continue;
        float shade=exp(-1.6*density(volume,p+f.sun.xyz*29.,f.eye.w)-.8*density(volume,p+f.sun.xyz*66.,f.eye.w));
        float a=1.-exp(-rho*ds*.042);
        scatter+=trans*a*(fill*(.65+.005*(p.y-95.))+key*shade*(.58+.76*rim));
        trans*=1.-a;
    }
    return float4(mix(clearSky,clearSky*trans+scatter,smoothstep(.025,.16,d.y)),1);
}
fragment float4 lit(Out in[[stage_in]],constant Frame&f[[buffer(1)]],depth2d<float> depth[[texture(0)]],texture2d<float> rear[[texture(1)]],
    texture2d<float> host[[texture(2)]],texture2d<float> fox[[texture(3)]],texture2d<float> mc[[texture(4)]],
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
    if(in.k==0||in.k==1||in.k==3||in.k==4||in.k==5||in.k==7||in.k==8){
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
        float intensity=layer==14?.24:layer==9?.48:layer==12?.32:1.;
        base*=mix(float3(1),2.*albedo.rgb*albedo.a,intensity);
        rough=m.a;
        float2 slope=(2.*m.xy-1.)*mix(float2(1),float2(-1),step(.5,fract(st*.5)));
        N=normalize(N+(slope.x*T+slope.y*B)*intensity*(layer==7||layer==13?.08:.46));
    }
    float3 ref=reflect(-V,N);

    float fres=powr(saturate(1-dot(N,V)),3.);
    float3 specLight=mix(float3(1,.83,.65),float3(.64,.77,1.),night);
    float3 fog=mix(float3(.97,.51,.47),float3(.216,.11,.41),night);
    if(f.info.y==1||f.info.y==3||f.info.y==4||f.info.y==11)fog=float3(.71,.81,.94);
    float3 c;
    float4 shadow=f.light*float4(p+N*.032,1);
    float2 uv=shadow.xy*float2(.5,-.5)+.5;
    float light=1;
    if(all(uv>0.)&&all(uv<1.)&&shadow.z>0&&shadow.z<1){
        constexpr sampler ss(coord::normalized,filter::linear,address::clamp_to_edge,compare_func::less_equal);
        light=0.;
        for(int i=-1;i<=1;i+=2)for(int j=-1;j<=1;j+=2)
            light+=.25*depth.sample_compare(ss,uv+float2(i,j)*.62/float(depth.get_width()),shadow.z-.0004);
    }
    if(light>.01&&f.info.y!=6)light*=cloudShadow(volume,p,f);
    float lambert=max(0.,dot(N,L))*light;
    float3 ambient=mix(float3(.54,.56,.71),float3(.37,.32,.61),night)+.13*N.y;
    c=base*(ambient+specLight*(.72*lambert));
    c+=specLight*light*(1.-rough)*.31*powr(saturate(dot(ref,L)),mix(115.,7.,rough));
    if(f.info.y==5&&in.k==0){
        float key=saturate(dot(N,normalize(float3(-.5,.65,.76))));
        c+=base*(.15+.45*key)*float3(1,.86,.72);
        c+=fres*base*float3(.12,.28,.45);
    }
    if(in.k==6){
        float2 q=p.xz;
        float2 slope=float2(0);
        float2 dir=float2(.81,.586);
        float freq=.82,amp=.087;
        for(int i=0;i<6;i++){
            slope+=dir*cos(dot(q,dir)*freq+time*(1.4+sqrt(freq)))*amp;
            dir=float2(dir.x*.36-dir.y*.933,dir.x*.933+dir.y*.36);
            freq*=1.83;amp*=.81;
        }
        float ripple=noise(q*float2(2.1,6.3)+time*1.7);
        slope+=(ripple-.5)*.11;
        float3 wn=normalize(float3(slope.x,1,slope.y));
        float3 ray=reflect(-V,wn);
        float fr=.035+.74*powr(1-saturate(dot(V,wn)),4.);
        float shoal=smoothstep(495.,635.,abs(q.y-895.));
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
        float2 trail=(q-f.wake.xy)*f.wake.z;
        if(f.wake.w>0&&trail.y>0&&trail.y<27){
            float d=abs(trail.x)-1.4-.26*trail.y;
            float foam=(1-smoothstep(.04,1.2+trail.y*.052,abs(d+ripple*.78)));
            foam+=.62*(1-smoothstep(.25,1.35,abs(abs(trail.x)-1.32)))*exp(-trail.y*.11);
            c=mix(c,float3(.79,.97,1),saturate(foam*(.38+ripple)*f.wake.w*(1-trail.y/27)));
        }
    }
    if(in.k==7&&abs(N.y)<.8){
        float2 grid=float2((p.x+p.z)*.53,p.y*.46);
        float b=hash(floor(grid));
        float2 q=fract(grid);
        float mask=step(.16,q.x)*step(.25,q.y)*step(q.y,.87);
        c*=.81+mask*.17;
        if(b>.51)c+=mask*(.46+.56*night)*(b>.72?float3(1,.67,.26):float3(.17,.65,1.));
    }
    if(in.k==1||in.k==3||in.k==4||in.k==8){
        float angle=atan2(ref.x,ref.z);
        float houses=step(ref.y,.032+.18*hash(float2(floor(angle*17),11)));
        float3 env=sky(ref,f)*.52;
        env=mix(env,float3(.057,.118,.24),houses);
        env+=float3(.23,.89,1)*smoothstep(.982,.999,cos(angle*13))*houses*.33;
        float spec=powr(saturate(dot(ref,L)),82.)*light;
        if(in.k==4)return float4(env*.49+base*.18+spec*.6,.48+.4*fres);
        if(in.k==1)c=c*(1.06-.22*fres)+env*(.17+.59*fres)+spec*1.65+float3(.1,.18,.23)*powr(max(0.,N.y),4.);
        if(in.k==3)c=mix(c,env,.46)+spec;
        if(in.k==8&&f.info.y<0){
            c+=env*.22;
            float2 d=p.xz-float2(1.43,0);
            c+=float3(.09,.43,.48)*exp(-abs(length(d)-3.31)*5.)+float3(.43,.11,.19)*exp(-abs(p.z+5.9)*.81);
        }
    }
    if(in.k==5){
        float wet=noise(p.xz*.19+noise(p.zx*.48));
        float streak=powr(saturate(1.-abs(sin((p.x+p.z)*.26+wet*.6))),4.);
        c+=mix(float3(.21,.56,.81),float3(.88,.09,.38),wet)*streak*night*.31;
        c+=sky(ref,f)*(.11+.18*night)*fres*smoothstep(.23,.74,wet);
        c+=(hash(floor(p.xz*66))-.5)*.043+noise(p.xz*.78)*.036;
        c+=specLight*powr(saturate(dot(ref,L)),13.)*.14*light;
        c+=night*float3(.143,.054,.21)*(.3+noise(p.xz*.39));
    }
    if(in.k==2||in.k==10)c=base*(in.k==2?1.87:1.28);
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
    if(in.k==9)return float4(.01,.012,.038,.74);
    if(f.info.y==6&&in.k!=2&&in.k!=10){
        float2 delta=float2(abs(p.x)-5,p.z+7);
        c*=.81+float3(1.,.51,.19)*exp(-dot(delta,delta)*.045)*(.94+.05*sin(6*time));
    }
    float haze=1-exp(-dist*dist*(f.info.y==9?.00000058:f.info.y<0?.000031:f.info.y>=3?.000004:.000012));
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
fragment float4 post(Screen in[[stage_in]],texture2d<float> image[[texture(0)]],texture2d<float> blur[[texture(1)]],constant Frame&f[[buffer(1)]]){
    float2 uv=in.uv,d=uv-.5;
    float3 c=image.sample(linearSampler,uv).rgb;
    float2 px=1./float2(f.info.x,f.info.w);
    float3 neighbors=image.sample(linearSampler,uv+float2(px.x,0)).rgb+image.sample(linearSampler,uv-float2(px.x,0)).rgb
                    +image.sample(linearSampler,uv+float2(0,px.y)).rgb+image.sample(linearSampler,uv-float2(0,px.y)).rgb;
    c+=clamp((c-neighbors*.25)*.21,-.032,.032);
    float3 glow=0;
    for(int i=-2;i<=2;i++)for(int j=-2;j<=2;j++){
        float2 offset=float2(i,j);
        float weight=exp(-dot(offset,offset)*.36);
        glow+=weight*blur.sample(linearSampler,uv+offset*px*6.).rgb;
        glow+=.38*weight*blur.sample(linearSampler,uv+offset*px*17.).rgb;
    }
    c+=glow*.045;
    if(f.info.z>.001){
        for(int i=1;i<=5;i++)c=mix(c,image.sample(linearSampler,uv-d*(.009*i)).rgb,f.info.z*dot(d,d)*.33);
    }
    c*=1.078-.41*dot(d,d);
    // Continuous highlight roll-off, with a different shadow lift at night.
    float3 excess=max(c-.69,0.);
    c=min(c,.69)+.31*(1.-exp(-excess/.31));
    float luma=dot(c,float3(.2126,.7152,.0722));
    bool night=f.info.y==2||(f.info.y>=5&&f.info.y<=8)||f.info.y==10;
    c=mix(float3(luma),c,night?1.035:1.06);
    c+=float3(.012,.024,.044)*(1.-smoothstep(.0,.48,luma))*(night?.84:.46);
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
