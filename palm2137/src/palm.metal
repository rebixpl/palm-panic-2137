#include <metal_stdlib>
using namespace metal;
struct Frame {float4x4 vp,light,inv;float4 eye,sun,info,wake;};
struct Instance {float4x4 model;float4 paint;};
struct Vertex {packed_float3 p,n;uint col,k;};
struct Out {float4 pos[[position]];float3 w,n,color;uint k [[flat]];float2 mirrorUV;};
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
    return {f.vp*w,w.xyz,(obj.model*float4(a.n,0)).xyz,c,a.k,float2((.56-a.p.x)/.36,(.352-a.p.y)/.102)};
}
float hash(float2 p){float3 q=fract(p.xyx*.1031);q+=dot(q,q.yzx+33.33);return fract((q.x+q.y)*q.z);}
float noise(float2 p){
    float2 q=floor(p),u=fract(p);u=u*u*(3.-2.*u);
    return mix(mix(hash(q),hash(q+float2(1,0)),u.x),mix(hash(q+float2(0,1)),hash(q+1.),u.x),u.y);
}
float3 sky(float3 d,constant Frame &f){
    float h=max(0.,d.y);bool night=f.info.y==2||f.info.y>=5,day=f.info.y==1||f.info.y==3||f.info.y==4;
    float3 high=night?float3(.016,.017,.096):day?float3(.11,.38,.84):float3(.15,.081,.43);
    float3 mid=night?float3(.15,.064,.39):day?float3(.27,.72,1.):float3(.95,.218,.44);
    float3 low=night?float3(.65,.098,.38):day?float3(1,.84,.61):float3(1.38,.54,.27);
    float3 col=mix(mix(low,mid,smoothstep(.0,.22,h)),high,smoothstep(.11,.48,h));
    float3 sun=normalize(float3(.32,night?.235:(f.info.y<0?.081:.146),-1));
    float ds=length(d-sun),r=night?.051:(f.info.y<0?.079:.105);
    float3 glow=night?float3(.44,.55,1):float3(1,.49,.11);
    col+=glow*(.21*exp(-ds*4)+.48*exp(-abs(ds-r)*23));
    if(ds<r&&(night||day||d.y>.14||fract(d.y*56)>.235))col+=glow*1.52+float3(.66,.62,.34);
    if(night)col+=step(.998,hash(floor(d.xy*650)))*smoothstep(.06,.32,h)*.61;
    else{
        float2 p=d.xz/max(h,.025)*float2(1.8,5.4)+f.eye.w*.026;
        col+=smoothstep(.55,.82,noise(p)*.71+noise(p*2.7)*.29)*smoothstep(0.,.21,h)*float3(.3,.18,.16);
    }
    return col;
}
fragment float4 background(Screen in[[stage_in]],constant Frame&f[[buffer(1)]]){
    float4 w=f.inv*float4(in.uv*float2(2,-2)+float2(-1,1),.98,1);
    return float4(sky(normalize(w.xyz/w.w-f.eye.xyz),f),1);
}
fragment float4 lit(Out in[[stage_in]],constant Frame&f[[buffer(1)]],depth2d<float> depth[[texture(0)]],texture2d<float> rear[[texture(1)]]){
    if(in.k==12){
        constexpr sampler mir(filter::linear,address::clamp_to_edge);
        return float4(rear.sample(mir,in.mirrorUV).rgb*float3(.82,.94,1),1);
    }
    float3 p=in.w,N=normalize(in.n),V=normalize(f.eye.xyz-p),L=f.sun.xyz;
    if(dot(V,N)<0)N=-N;
    float dist=length(f.eye.xyz-p),night=float(f.info.y==2||f.info.y>=5),time=f.eye.w;
    float3 base=in.color,ref=reflect(-V,N);
    float fres=powr(saturate(1-dot(N,V)),3.);
    float3 specLight=mix(float3(1,.83,.65),float3(.64,.77,1.),night);
    float3 fog=mix(float3(.97,.51,.47),float3(.216,.11,.41),night);
    if(f.info.y==1||f.info.y==3||f.info.y==4)fog=float3(.71,.81,.94);
    float3 c;
    float4 shadow=f.light*float4(p+N*.032,1);
    float2 uv=shadow.xy*float2(.5,-.5)+.5;
    float light=1;
    if(all(uv>0.)&&all(uv<1.)&&shadow.z>0&&shadow.z<1){
        constexpr sampler ss(coord::normalized,filter::linear,address::clamp_to_edge,compare_func::less_equal);
        light=depth.sample_compare(ss,uv,shadow.z-.0004);
    }
    float lambert=max(0.,dot(N,L))*light;
    float3 ambient=mix(float3(.54,.56,.71),float3(.37,.32,.61),night)+.13*N.y;
    c=base*(ambient+specLight*(.59*lambert));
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
        float glint=powr(saturate(dot(ray,normalize(float3(.32,.147,-1)))),180.);
        c=mix(water*(.85+.22*ripple),sky(float3(ray.x,abs(ray.y),ray.z),f),fr);
        c+=glint*float3(1,.79,.51)*1.6;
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
        c+=specLight*powr(saturate(dot(ref,L)),13.)*.14;
        c+=night*float3(.143,.054,.21)*(.3+noise(p.xz*.39));
    }
    if(in.k==2||in.k==10)c=base*(in.k==2?1.87:1.28);
    if(in.k==13)c=base*base*.72+base*.16;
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
    float haze=1-exp(-dist*dist*(f.info.y<0?.000031:f.info.y>=3?.000004:.000012));
    if(f.info.y==3&&f.eye.y>200)haze*=.12;
    return float4(mix(c,fog,haze*.95),1);
}
constexpr sampler linearSampler(filter::linear,address::clamp_to_edge);
fragment float4 extractGlow(Screen in[[stage_in]],texture2d<float> image[[texture(0)]]){
    float3 c=image.sample(linearSampler,in.uv).rgb;
    return float4(c*max(0.,max(c.r,max(c.g,c.b))-.98)*.68,1);
}
fragment float4 post(Screen in[[stage_in]],texture2d<float> image[[texture(0)]],texture2d<float> blur[[texture(1)]],constant Frame&f[[buffer(1)]]){
    float2 uv=in.uv,d=uv-.5;
    float3 c=image.sample(linearSampler,uv).rgb;
    float3 glow=0;
    for(int i=-2;i<=2;i++)for(int j=-2;j<=2;j++)glow+=blur.sample(linearSampler,uv+float2(i*.0028,j*.005)).rgb*(1./25.);
    c+=glow*.42;
    if(f.info.z>.001){
        for(int i=1;i<=5;i++)c=mix(c,image.sample(linearSampler,uv-d*(.009*i)).rgb,f.info.z*dot(d,d)*.33);
    }
    c*=1.078-.41*dot(d,d);
    c=mix(c,1.-exp(-1.75*c),smoothstep(.63,1.35,c));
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
