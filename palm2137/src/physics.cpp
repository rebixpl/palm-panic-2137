#include "game.hpp"

// Track coordinates describe position only. A change of basis is not a turn.
static float heading(const Station& a,const Station& b){
    return atan2f(dot3(b.dir,a.right),dot3(b.dir,cross3(up,a.right)));
}

// The mesh and contact surface use the same cubic. Free flight uses world Y.
static bool vertical(const Track& road,float oldS,float s,float lane,float speed,float dt,
                     float& ramp,float& air,float& vz,float& pitch){
    float before=road.at(oldS).p.y,after=road.at(s).p.y;
    if(ramp<0&&air<=0)for(auto& gate:road.gates)if(gate.kind==Ramp){
        float entry=gate.s-rampLength*.5f+floorf(s/road.length)*road.length;
        if(oldS<=entry&&s>entry&&abs(gate.x-lane)<2.06f){ramp=entry;break;}
    }
    float target=0;
    if(ramp>=0){
        float u=clamp((s-ramp)/rampLength,0.f,1.f);
        air=rampY(u);target=atanf(rampSlope(u));
        vz=rampSlope(u)*speed+(after-before)/dt;
        if(u>=1)ramp=-1;
    }else if(air>0){
        air+=before-after+(vz-11*dt)*dt;vz-=22*dt;
        target=clamp(atan2f(vz-(after-before)/dt,max(speed,18.f)),-.19f,.22f)*smooth(air/.97f);
        if(air<=0){air=vz=0;return true;}
    }
    pitch+=(target-pitch)*min(1.f,dt*(ramp>=0?36:20));
    return false;
}
void Game::drive(float dt){
    auto &spec=cars[profile.car];auto a=road.at(s);
    bool gas=held[13]||held[126],brake=held[1]||held[125];
    float steer=float(held[2]||held[124])-float(held[0]||held[123]);
    input=approach(input,steer,dt*(steer*input<=0?12.f:5.7f));
    bool drifting=held[49]&&v>19&&abs(input)>.21f&&air<=0;
    if(drifting)charge=min(1.7f,charge+dt);
    else if(charge>0){
        if(charge>.42f){boost=max(boost,charge*.93f);note("POŚLIZG   +   NITRO");sound(Turbo);chatter({10,32,33});}
        charge=0;
    }
    float top=spec.top+(boost>0?17:0);
    float acc=brake?-39.f:gas?spec.accel:-7.f;
    if(boost>0&&!brake)acc+=31;
    v=clamp(v+dt*(v>top&&!brake?-26.f:acc),0.f,max(v,top));
    float rate=input*(.61f+.39f*abs(input))*spec.turn*(.83f+.17f*sensitivity);
    rate*=min(1.f,v/11)*(1.26f-.22f*smooth((v-20)/44))*(drifting?1.27f:1.f);
    if(flying)rate*=.31f;
    yaw+=rate*dt;
    skid=approach(skid,drifting?rate*.145f:0,dt*(drifting?.96f:spec.grip*.44f));
    float oldS=s;
    slip=v*sinf(yaw-skid)+push;push*=expf(-6*dt);
    float advance=v*cosf(yaw-skid)*dt;
    // Project the world-space step back onto the road's centreline.
    V dest=a.p+a.right*(x+slip*dt)+a.dir*advance;
    s+=advance/clamp(1-x*a.bend,.65f,1.35f);
    auto b=road.at(s);
    s+=dot3(dest-b.p,b.dir)/clamp(1-x*b.bend,.65f,1.35f);
    b=road.at(s);x=dot3(dest-b.p,b.right);
    float delta=heading(a,b);
    yaw=remainderf(yaw-delta,tau);cameraYaw-=delta;
    float wall=road.width-1.11f;
    if(abs(x)>wall){
        float side=copysignf(1.f,x);x=wall*side;
        if(side*sinf(yaw)>0){
            float impact=abs(slip);
            v*=max(.35f,cosf(yaw));yaw=0;skid=push=0;
            if(impact>3&&!hit&&!shield){
                v*=.78f;hit=.58f;shake=.16f;burst(0xffaf35,18);sound(Crash);chatter({8,20,21,22});
            }
            if(!shield)v=max(0.f,v-39*dt);
        }
    }
    bool landed=vertical(road,oldS,s,x,v,dt,ramp,air,vz,pitch);
    if(landed){
        spring=-1.85f;landings++;burst(0xffdc83,10);
        if(job==1)credit();
        chatter({23,24,25});
    }
    if(!flying&&ramp<0&&air>0){sound(Turbo);note("LOT BEZ REZERWACJI");}
    flying=ramp<0&&air>0;
    spring-=dt*(240*suspension+19*spring);suspension+=spring*dt;
    cameraY+=(air*.49f-cameraY)*min(1.f,dt*6.2f);
    cameraYaw+=remainderf(yaw-cameraYaw,tau)*min(1.f,dt*9.f);
    if(boost||drifting)burst(boost?0x4ffbff:charge>.42?0xffab25:0x9dfaff,1);
}
void Game::rivals(float dt){
    for(int i=0;i<5;i++){
        auto& b=bots[i];b.stun=max(0.f,b.stun-dt);
        auto n=road.at(b.s+18);
        float lane=clamp(2.4f*sinf(b.s*.014f+i*2.7f)+n.bend*124,-5.75f,5.75f);
        float limit=road.width-1.15f;
        auto pass=[&](float d,float side){
            if(d>0&&d<17&&abs(lane-side)<2.6f){
                float sign=b.x>side?1:-1;
                if(abs(side+sign*2.85f)>limit)sign=-sign;
                lane=side+sign*2.85f;
            }
        };
        for(auto& o:bots)if(&o!=&b)pass(o.s-b.s,o.x);
        pass(s-b.s,x);
        for(auto& g:road.gates)if(g.kind==Cone)pass(remainderf(g.s-b.s,road.length),g.x);
        b.lean=approach(b.lean,clamp((lane-b.x)*2.f,-5.5f,5.5f),dt*16);
        b.x=clamp(b.x+(b.lean+b.push)*dt,-limit,limit);b.push*=expf(-6*dt);
        // Catch-up changes engine pace only, never position or player controls.
        float adjust=rubber?clamp((s-b.s)*.127f,-9.f,10.f):0.f;
        b.rubber=approach(b.rubber,adjust,dt*2.5f);
        float bend=max(abs(n.bend),abs(road.at(b.s+7).bend));
        float target=(level==0?47.8f:level==1?53.7f:59.f)+max(0.f,cars[profile.car].top-56)*.45f-i*1.04f+b.rubber-min(14.f,bend*268);
        b.v=approach(b.v,b.stun?12.f:target,(b.stun?46.f:b.v>target?27.f:17.f+i)*dt);
        float was=b.s;b.s+=b.v*dt/clamp(1-road.at(b.s).bend*b.x,.84f,1.17f);
        vertical(road,was,b.s,b.x,b.v,dt,b.ramp,b.air,b.vz,b.pitch);
    }
    collide();
}
void Game::collide(){
    // Three discs per chassis, resolved along the deepest contact normal.
    struct Body {float &s,&x,&v,&push;float lateral,yaw,y,weight;};
    auto body=[&](int i)->Body{
        if(i==5)return {s,x,v,push,slip,yaw,air,shield?0.f:profile.car==3?.72f:1.f};
        auto& b=bots[i];return {b.s,b.x,b.v,b.push,b.lean+b.push,b.lean*.027f,b.air,b.car==3?.72f:1.f};
    };
    float bound=road.width-1.11f;
    for(int i=0;i<5;i++)for(int j=i+1;j<6;j++){
        Body a=body(i),b=body(j);
        float ds=remainderf(b.s-a.s,road.length);
        if(abs(ds)>5.3f||abs(a.y-b.y)>1.24f||abs(a.x-b.x)>5)continue;
        float dist=2.06f;V2 normal={1,0};
        for(float u:{-1.32f,0.f,1.32f})for(float w:{-1.32f,0.f,1.32f}){
            V2 d={b.x-a.x+sinf(b.yaw)*w-sinf(a.yaw)*u,ds+cosf(b.yaw)*w-cosf(a.yaw)*u};
            float r=simd_length(d);
            if(r<dist){dist=r;normal=r>.001f?d/r:V2{1,0};}
        }
        if(dist>=2.06f)continue;
        float sum=a.weight+b.weight;
        float closing=simd_dot(V2{a.lateral-b.lateral,a.v-b.v},normal);
        float impulse=clamp(1.19f*closing/sum,0.f,23.f);
        auto resolve=[&](Body& o,float direction){
            float k=direction*o.weight;
            float offset=(2.06f-dist+.001f)*k/sum;
            o.x=clamp(o.x+normal.x*offset,-bound,bound);
            o.s+=normal.y*offset;
            o.v=clamp(o.v+normal.y*impulse*k,0.f,80.f);
            o.push=clamp(o.push+normal.x*impulse*k,-6.f,6.f);
        };
        float old=s;resolve(a,-1);resolve(b,1);
        if(j==5){
            float delta=heading(road.at(old),road.at(s));yaw-=delta;cameraYaw-=delta;
            if(!hit&&closing>1.3f){
                contacts++;hit=.45f;shake=.1f;burst(0xffd45c,11);sound(Crash);chatter({20,21,22});
            }
        }
    }
}
