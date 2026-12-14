#include "game.hpp"

// Track coordinates describe position only. A change of basis is not a turn.
static float heading(const Station& a,const Station& b){
    return atan2f(dot3(b.dir,a.right),dot3(b.dir,cross3(up,a.right)));
}

// The mesh and contact surface use the same cubic. Free flight uses world Y.
static bool vertical(const Track& road,float oldS,float s,float lane,float speed,float dt,
                     float& ramp,float& rampLane,float& air,float& vz,float& pitch){
    float before=road.at(oldS).p.y,after=road.at(s).p.y;
    // A tyre can reach the deck even when the car centre is outside it.
    constexpr float tyreOffset=.86f;
    if(ramp<0&&air<=0)for(auto& gate:road.gates)if(gate.kind==Ramp){
        float entry=gate.s-rampLength*.5f+floorf(s/road.length)*road.length;
        if(s<entry||oldS>=entry+rampLength||abs(gate.x-lane)>=rampWidth+tyreOffset)continue;
        ramp=entry;rampLane=gate.x;break;
    }
    float target=0;
    if(ramp>=0){
        float u=clamp((s-ramp)/rampLength,0.f,1.f);
        float forward=max(0.f,(s-oldS)/dt);
        // Blend onto a raised edge across the outer wheel. Never pull the
        // chassis down through the side if that wheel rolls off again.
        float overlap=rampWidth+tyreOffset-abs(lane-rampLane);
        float support=smooth(overlap/tyreOffset);
        float deck=rampY(u);
        air=max(air,deck*support);
        float slope=rampSlope(u)*(deck>0?air/deck:support);
        target=atanf(slope);
        vz=slope*forward+(after-before)/dt;
        if(u>=1||overlap<=0||s<ramp)ramp=-1;
    }else if(air>0){
        air+=(before-after)+(vz-10*dt)*dt;vz-=20*dt;
        target=clamp(atan2f(vz-(after-before)/dt,max(speed,18.f)),-.136f,.16f)*smooth(air/1.26f);
        if(air<=0){air=vz=0;pitch*=.77f;return true;}
    }
    pitch+=(target-pitch)*min(1.f,dt*(ramp>=0?36:20));
    return false;
}
void Game::drivetrain(float dt,bool gas,bool brake){
    // Shift hysteresis prevents repeated gear changes near a speed threshold.
    constexpr float limits[]={0,14,24,36,49,63,82};
    constexpr float redline[]={5900,6100,7300,4550};
    pop=max(0.f,pop-dt);
    bool lifted=!gas&&load>.68f;
    bool upshift=false;
    shift=max(0.f,shift-dt);
    if(!flying&&shift<=0){
        int was=gear;
        if(gear<6&&v>limits[gear])gear++;
        else if(gear>1&&v<limits[gear-1]*.77f)gear--;
        upshift=gear>was&&gas;
        if(gear!=was)shift=.18f;
    }
    if(flying||ramp>=0||landing>0)pop=0;
    else if(!pop&&v>19&&rpm>redline[profile.car]*.72f&&(lifted||upshift))pop=.48f;
    float throttle=gas&&!brake?(boost>0?1.f:.84f):.07f;
    load=approach(load,shift>.09f?.08f:throttle,dt*6.4f);
    float rev=clamp(v/limits[gear]+load*.045f,0.f,1.f);
    if(flying&&gas)rev=min(1.f,rev+.09f);
    rpm=approach(rpm,850+(redline[profile.car]-850)*rev,dt*(shift?13800:8500));
}
void Game::drive(float dt){
    auto &spec=cars[profile.car];auto a=road.at(s);
    bool gas=held[13]||held[126],brake=held[1]||held[125];
    float steer=float(held[2]||held[124])-float(held[0]||held[123]);
    // Short taps give small corrections. Countersteering clears the old
    // direction first, independently of the speed at which lock builds.
    float fast=smooth((v-17)/43);
    float wind=(5.65f-.95f*fast)*(.8f+.2f*sensitivity);
    float response=steer==0?16.f:steer*input<0?24.f:wind;
    input=approach(input,steer,dt*response);
    bool drifting=held[49]&&v>19&&abs(input)>.21f&&air<=0;
    if(drifting)charge=min(1.7f,charge+dt);
    else if(charge>0){
        if(charge>.42f){boost=max(boost,charge*.93f);note("POŚLIZG   +   NITRO");if(ramp<0&&!flying)sound(Turbo);chatter({10,32,33});}
        charge=0;
    }
    float top=spec.top+(boost>0?17:0);
    float acc=brake?-39.f:gas?spec.accel:-7.f;
    if(boost>0&&!brake)acc+=31;
    v=clamp(v+dt*(v>top&&!brake?-26.f:acc),0.f,max(v,top));
    drivetrain(dt,gas,brake);
    float amount=abs(input);
    float rate=input*(.54f+.46f*amount)*spec.turn*(.90f+.1f*sensitivity);
    rate*=min(1.f,v/10)*(1.36f-.23f*fast)*(drifting?1.31f:1.f);
    if(flying)rate*=.22f;
    if(steer*input<=0)rate*=.20f;
    steerRate=approach(steerRate,rate,dt*(steer*steerRate<=0?44.f:15.f));
    // Keep velocity continuous as the body rotates into and out of a drift.
    float previous=skid;
    skid=approach(skid,drifting?steerRate*.13f:0,dt*(drifting?.86f:spec.grip*.24f));
    yaw+=steerRate*dt+skid-previous;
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
            v*=max(.57f,cosf(yaw));yaw=0;skid=0;steerRate=0;
            push=-side*min(3.2f,.76f+impact*.17f);
            if(impact>3&&!hit&&!shield){
                v*=1-clamp(impact*.014f,.12f,.25f);hit=.58f;shake=.12f;burst(0xffaf35,18);sound(Crash);chatter({8,20,21,22});
            }
            if(!shield)v=max(0.f,v-37.f*dt);
        }
    }
    landing=max(0.f,landing-dt*3.8f);
    float descent=max(0.f,-vz+b.dir.y*v);
    bool landed=vertical(road,oldS,s,x,v,dt,ramp,rampLane,air,vz,pitch);
    if(landed){
        landing=clamp(descent*.071f,.17f,1.f);
        spring=-1.48f*landing;landings++;burst(0xffdc83,8);
        if(job==1)credit();
        if(landings==1||landings%4==0)chatter({23,24,25});
    }
    flying=ramp<0&&air>0;
    spring-=dt*(240*suspension+19*spring);suspension+=spring*dt;
    cameraY+=(air*.41f-cameraY)*min(1.f,dt*5.4f);
    cameraYaw+=remainderf(yaw-.68f*skid-cameraYaw,tau)*min(1.f,dt*10.6f);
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
        vertical(road,was,b.s,b.x,b.v,dt,b.ramp,b.rampLane,b.air,b.vz,b.pitch);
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

// Water leg uses thrust and rudder drag. The race starts at a separate grid.
void Game::sail(float dt){
    bool gas=held[13]||held[126],brake=held[1]||held[125];
    float steer=float(held[2]||held[124])-float(held[0]||held[123]);
    input=approach(input,steer,dt*(steer==0?8.f:steer*input<0?10.f:4.7f));
    float u=road.reverse?road.length-s:s;
    float wet=smooth((u-40)/30)*(1-smooth((u-576)/25));
    v=approach(v,brake||!gas?0.f:boost?52.f:36.f,dt*(brake?27:gas?13:7));
    yaw=approach(yaw,input*(.29f+.12f*abs(input)),dt*(steer?2.45f:4.f));
    cameraYaw=approach(cameraYaw,yaw*.35f,dt*.91f);
    slip=approach(slip,min(34.f,v)*sinf(yaw),dt*((!steer||steer*slip<0)?70:42-6*wet));
    x+=slip*dt;
    float edge=6+15*smooth((u-45)/40)*(1-smooth((u-545)/31));
    if(abs(x)>edge){x=copysignf(edge,x);slip=0;v=max(min(v,12.f),v-12*dt);}
    float last=s;s+=v*cosf(yaw)*dt;
    drivetrain(dt,gas,brake);
    air=wet*(.035f+.035f*sinf(t*4.4f)+.021f*sinf(s*.38f+t));
    pitch=.018f*wet*sinf(t*4.2f)+atanf((road.at(s+1).p.y-road.at(s-1).p.y)*.5f);
    if(map==4&&last<70&&s>=70)say(67,true);
    if(last<550&&s>=550)note("POMOST NA WPROST");
    for(auto& gate:road.gates)if(last<gate.s&&s>=gate.s&&abs(x-gate.x)<5.5f){
        gate.taken=0;buoys++;boost=1.1f;sound(Loot);
        note(map==4&&buoys==3?"NITRO NA START WYŚCIGU!":"BOJA   +   PRZYSPIESZENIE");
    }
    if(s>=road.length&&map==7){enterScene(8);return;}
    if(s>=road.length){start(false,true);count=5.6f;toast=7;}
}
