// Column-major transforms with D3D's zero-to-one depth range.
cbuffer Frame : register(b0) {
    float4x4 vp, lightMatrix, inv;
    float4 eye, sunDir, info;
};
cbuffer Instance : register(b1) {float4x4 model;float4 paint;};
Texture2D<float4> image : register(t0);
Texture2D<float4> blur : register(t1);
Texture2D<float> depth : register(t2);
Texture2D<float4> portraits[5] : register(t3);
SamplerState linearSampler : register(s0);
SamplerComparisonState ss : register(s1);
struct Vertex {float3 p:POSITION;float3 n:NORMAL;uint col:COLOR;uint k:TEXCOORD;};
struct Out {
    float4 pos:SV_POSITION;
    float3 w:TEXCOORD0;
    float3 n:TEXCOORD1;
    float3 color:COLOR;
    nointerpolation uint k:TEXCOORD2;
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
    Out o={mul(vp,w),w.xyz,mul(model,float4(a.n,0)).xyz,c,a.k&255u};return o;
}
float hash(float2 p){float3 q=frac(p.xyx*.1031);q+=dot(q,q.yzx+33.33);return frac((q.x+q.y)*q.z);}
float valueNoise(float2 p){
    float2 q=floor(p),u=frac(p);u=u*u*(3.-2.*u);
    return lerp(lerp(hash(q),hash(q+float2(1,0)),u.x),lerp(hash(q+float2(0,1)),hash(q+1.),u.x),u.y);
}
float3 sky(float3 d){
    float h=max(0.,d.y);bool night=info.y==2||(info.y>=5&&info.y<=8)||info.y==10,day=info.y==1||info.y==3||info.y==4||info.y==11;
    float3 high=night?float3(.016,.017,.096):day?float3(.11,.38,.84):float3(.15,.081,.43);
    float3 mid=night?float3(.15,.064,.39):day?float3(.27,.72,1.):float3(.95,.218,.44);
    float3 low=night?float3(.65,.098,.38):day?float3(1,.84,.61):float3(1.38,.54,.27);
    float3 col=lerp(lerp(low,mid,smoothstep(.0,.22,h)),high,smoothstep(.11,.48,h));
    float3 sun=normalize(float3(.32,night?.235:(info.y<0?.081:.146),-1));
    float ds=length(d-sun),r=night?.051:(info.y<0?.079:.105);
    float3 glow=night?float3(.44,.55,1):float3(1,.49,.11);
    col+=glow*(.21*exp(-ds*4)+.48*exp(-abs(ds-r)*23));
    if(ds<r&&(night||day||d.y>.14||frac(d.y*56)>.235))col+=glow*1.52+float3(.66,.62,.34);
    if(night)col+=step(.998,hash(floor(d.xy*650)))*smoothstep(.06,.32,h)*.61;
    else{
        float2 p=d.xz/max(h,.025)*float2(1.8,5.4)+eye.w*.026;
        col+=smoothstep(.55,.82,valueNoise(p)*.71+valueNoise(p*2.7)*.29)*smoothstep(0.,.21,h)*float3(.3,.18,.16);
    }
    return col;
}
float4 background(Screen vtx):SV_TARGET{
    float4 w=mul(inv,float4(vtx.uv*float2(2,-2)+float2(-1,1),.98,1));
    return float4(sky(normalize(w.xyz/w.w-eye.xyz)),1);
}
float4 lit(Out vtx):SV_TARGET{
    float3 p=vtx.w,N=normalize(vtx.n),V=normalize(eye.xyz-p),L=sunDir.xyz;
    if(dot(V,N)<0)N=-N;
    float dist=length(eye.xyz-p),night=float(info.y==2||(info.y>=5&&info.y<=8)||info.y==10),time=eye.w;
    float3 base=vtx.color,ref=reflect(-V,N);
    float fres=pow(saturate(1-dot(N,V)),3.);
    float3 specLight=lerp(float3(1,.83,.65),float3(.64,.77,1.),night);
    float3 fog=lerp(float3(.97,.51,.47),float3(.216,.11,.41),night);
    if(info.y==1)fog=float3(.71,.81,.94);
    float3 c;
    float4 shadow=mul(lightMatrix,float4(p+N*.032,1));
    float2 uv=shadow.xy*float2(.5,-.5)+.5;
    float light=1;
    if(all(uv>0.)&&all(uv<1.)&&shadow.z>0&&shadow.z<1){

        light=depth.SampleCmpLevelZero(ss,uv,shadow.z-.0004);
    }
    float lambert=max(0.,dot(N,L))*light;
    float3 ambient=lerp(float3(.54,.56,.71),float3(.37,.32,.61),night)+.13*N.y;
    c=base*(ambient+specLight*(.59*lambert));
    if(vtx.k==6){
        float w=valueNoise(p.xz*float2(.73,2.4)+time*.67)+.56*valueNoise(p.zx*float2(.49,.12)-time*.41);
        float flare=pow(max(0.,dot(normalize(ref+float3(.12*(w-.77),.07*w,.02)),normalize(float3(.32,.147,-1)))),65.);
        c=lerp(float3(.025,.55,.63),float3(.033,.077,.24),night)*(.57+.36*w);
        c+=flare*float3(1,.43,.25)*smoothstep(.52,.98,w)*1.6;
        c+=float3(.28,.65,.79)*smoothstep(1.19,1.52,w)*.46;
    }
    if(vtx.k==7&&abs(N.y)<.8){
        float2 grid=float2((p.x+p.z)*.53,p.y*.46);
        float b=hash(floor(grid));
        float2 q=frac(grid);
        float mask=step(.16,q.x)*step(.25,q.y)*step(q.y,.87);
        c*=.81+mask*.17;
        if(b>.51)c+=mask*(.46+.56*night)*(b>.72?float3(1,.67,.26):float3(.17,.65,1.));
    }
    if(vtx.k==1||vtx.k==3||vtx.k==4||vtx.k==8){
        float angle=atan2(ref.x,ref.z);
        float houses=step(ref.y,.032+.18*hash(float2(floor(angle*17),11)));
        float3 env=sky(ref)*.52;
        env=lerp(env,float3(.057,.118,.24),houses);
        env+=float3(.23,.89,1)*smoothstep(.982,.999,cos(angle*13))*houses*.33;
        float spec=pow(saturate(dot(ref,L)),82.)*light;
        if(vtx.k==4)return float4(env*.49+base*.18+spec*.6,.48+.4*fres);
        if(vtx.k==1)c=c*(1.06-.22*fres)+env*(.17+.59*fres)+spec*1.65+float3(.1,.18,.23)*pow(max(0.,N.y),4.);
        if(vtx.k==3)c=lerp(c,env,.46)+spec;
        if(vtx.k==8){
            c+=env*.22;
            float2 d=p.xz-float2(1.43,0);
            c+=float3(.09,.43,.48)*exp(-abs(length(d)-3.31)*5.)+float3(.43,.11,.19)*exp(-abs(p.z+5.9)*.81);
        }
    }
    if(vtx.k==5){
        float wet=valueNoise(p.xz*.19+valueNoise(p.zx*.48));
        float streak=pow(saturate(1.-abs(sin((p.x+p.z)*.26+wet*.6))),4.);
        c+=lerp(float3(.21,.56,.81),float3(.88,.09,.38),wet)*streak*night*.31;
        c+=sky(ref)*(.11+.18*night)*fres*smoothstep(.23,.74,wet);
        c+=(hash(floor(p.xz*66))-.5)*.043+valueNoise(p.xz*.78)*.036;
        c+=specLight*pow(saturate(dot(ref,L)),13.)*.14;
        c+=night*float3(.143,.054,.21)*(.3+valueNoise(p.xz*.39));
    }
    if(vtx.k==2||vtx.k==10)c=base*(vtx.k==2?1.87:1.28);
    if(vtx.k==11){
        float flame=valueNoise(p.xz*.87+float2(p.y*.35,time*3.))+valueNoise(p.xy*1.5-time*2.)*.47;
        float heat=saturate(.64*dot(N,V)+1.2*flame-.63);
        c=lerp(float3(.17,.085,.12),float3(1.75,.18,.018),smoothstep(.0,.54,heat));
        c=lerp(c,float3(2.,1.43,.32),smoothstep(.52,.98,heat));
    }
    if(vtx.k>=13&&vtx.k<=17){
        float3 photo=0;
        [unroll] for(int i=0;i<5;i++)
            if(vtx.k==13+i)photo=portraits[i].SampleLevel(linearSampler,base.xy,0).rgb;
        float3 tint=vtx.k==17?float3(.98,.75,.27):vtx.k==15?float3(.415,.23,.165):float3(.8,.57,.45);
        c=lerp(photo,tint,base.z)*(.71+.34*saturate(dot(N,normalize(float3(-.5,.65,.76)))));
    }
    if(vtx.k==9)return float4(.01,.012,.038,.74);
    float haze=1-exp(-dist*dist*(info.y<0?.000031:.000012));
    return float4(lerp(c,fog,haze*.95),1);
}

float4 extractGlow(Screen vtx):SV_TARGET{
    float3 c=image.Sample(linearSampler,vtx.uv).rgb;
    return float4(c*max(0.,max(c.r,max(c.g,c.b))-.98)*.68,1);
}
float4 post(Screen vtx):SV_TARGET{
    float2 uv=vtx.uv,d=uv-.5;
    float3 c=image.Sample(linearSampler,uv).rgb;
    float3 glow=0;
    [unroll] for(int i=-2;i<=2;i++)[unroll] for(int j=-2;j<=2;j++)glow+=blur.Sample(linearSampler,uv+float2(i*.0028,j*.005)).rgb*(1./25.);
    c+=glow*.42;
    if(info.z>.001){
        for(int i=1;i<=5;i++)c=lerp(c,image.Sample(linearSampler,uv-d*(.009*i)).rgb,info.z*dot(d,d)*.33);
    }
    c*=1.078-.41*dot(d,d);
    c=lerp(c,1.-exp(-1.75*c),smoothstep(.63,1.35,c));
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
