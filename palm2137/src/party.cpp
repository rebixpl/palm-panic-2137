#include "geometry.hpp"

void Game::enterScene(int id){
    map=id;mode=Race;count=0;sceneTime=hidden=stride=spray=0;
    phase=progress=collected=0;foot={0,0,8};guest={-2,0,-6};
    walkAngle=PiF;s=x=v=air=pitch=input=yaw=cameraYaw=boost=toast=hit=0;
    radio=0;talk=-1;sound(99);
    refill=0;safeSpot=foot;agents={};
    for(int i=0;i<3;i++)agents[i].pos=V{float(i==0?-5:i==1?4:-7),0,4.f-i*4};
    if(id==7){road.make(7);buoys=0;gear=1;rpm=850;load=shift=pop=0;}
    say(id==5?60:id==6?63:id==7?64:65,true);
}
V Game::guard(int i)const{
    if(map==5)return agents[i].pos;
    // The port patrols use the aisles, clear of the actual crate volumes.
    constexpr float aisle[]={6.4f,.42f,-4.f};
    return V{9.5f*sinf(sceneTime*(.69f+i*.095f)+i*2.7f),0,aisle[i]};
}
bool Game::covered()const{
    if(map!=8)return false;
    for(auto box:crates){
        float dz=abs(foot.z-box.z);
        if(abs(foot.x-box.x)<=coverHalfWidth&&dz>=coverNear&&dz<=coverFar)return true;
    }
    return false;
}
void Game::updateAgents(float dt){
    for(int i=0;i<3;i++){
        auto& a=agents[i];
        a.stun=max(0.f,a.stun-dt);
        if(spray>0&&simd_distance(foot,a.pos)<oilRadius&&!a.stun){
            a.stun=1.85f;a.alert=0;a.chasing=false;
            note("POŚLIZG! TERAZ BIEGNIJ");
        }
        if(a.stun)continue;
        bool escort=phase==2;
        bool intercept=escort&&level==2&&i==2;
        V target=intercept?guest:foot;
        bool occupied=escort&&level<2&&!a.chasing&&any_of(agents.begin(),agents.end(),
            [](const AgentState& agent){return agent.chasing;});
        float range=simd_distance(target,a.pos);
        bool sees=!hit&&!occupied&&range<(a.chasing?7.f:escort?4.f:4.7f);
        a.alert=clamp(a.alert+dt*(sees?(escort?.92f:1.55f):-2.8f),0.f,1.f);
        if(a.alert>=1)a.chasing=true;
        if(!a.alert)a.chasing=false;
        V patrol={8.3f*sinf(sceneTime*(.55f+i*.06f)+i*2.7f),0,4.f-i*4};
        V delta=(sees||a.chasing?target:patrol)-a.pos;
        float distance=simd_length(delta);
        if(distance>.001f){
            a.heading=atan2f(delta.x,delta.z);
            float speed=a.chasing?(phase?3.05f+.48f*level:4.25f):sees?0.f:2.65f;
            a.pos+=delta*min(1.f,speed*dt/distance);
        }
        if(hit||!a.chasing)continue;
        bool caughtGuest=intercept&&simd_distance(a.pos,guest)<.94f;
        if(!caughtGuest&&simd_distance(a.pos,foot)>=.94f)continue;
        hit=escort?2.8f:1.7f;refill=spray=0;sound(Click);
        if(escort){foot=safeSpot;guest=foot+V{0,0,-.8f};}
        else foot={0,0,8};
        for(auto& other:agents){other.alert=0;other.chasing=false;}
        note(escort?"ESKORTA WZNOWIONA  /  RUSZAJ!":"FBI CIĘ ZŁAPAŁO! SPRÓBUJ ZNOWU");
        return;
    }
}
V Game::objective()const{
    if(map==8){
        if(hidden>=hideTime)return V{8,0,-7};
        V best={};float distance=100;
        for(auto box:crates)for(float side:{-1.f,1.f}){
            V center=box+V{0,0,side*(coverNear+coverFar)*.5f};
            float d=simd_distance(foot,center);
            if(d<distance){best=center;distance=d;}
        }
        return best;
    }
    if(phase==0){
        V best={};float distance=100;
        for(int i=0;i<3;i++)if(!(collected&(1<<i))){
            float d=simd_distance(foot,spots[i]);
            if(d<distance){distance=d;best=spots[i];}
        }
        return best;
    }
    return phase==1?guest:V{9,0,8};
}
void Game::walk(float dt){
    float old=sceneTime;sceneTime+=dt;
    if(map==5&&old<4.6f&&sceneTime>=4.6f)say(61,true);
    if(intro()||(map==8&&sceneTime<2.6f))return;
    time+=dt;hit=max(0.f,hit-dt);spray=max(0.f,spray-dt);
    V move={float(held[2]||held[124])-float(held[0]||held[123]),0,
            float(held[1]||held[125])-float(held[13]||held[126])};
    if(dot3(move,move)>0){
        walkAngle=atan2f(move.x,move.z);
        move=norm(move)*dt*(held[49]?7.8f:5.2f);
        stride+=simd_length(move)*2.1f;
        for(int a:{0,2}){
            V next=foot;next[a]+=move[a];
            bool blocked=false;
            if(map!=5)for(auto box:crates)
                blocked|=abs(next.x-box.x)<1.68f&&abs(next.z-box.z)<.99f;
            if(!blocked)foot=next;
        }
        foot.x=clamp(foot.x,-11.f,11.f);foot.z=clamp(foot.z,map==8?-9.f:-7.f,9.f);
    }
    if(map==5){
        refill=max(0.f,refill-dt);
        if(held[14]&&!refill){spray=.7f;refill=oilDelay;sound(Squirt);}
        updateAgents(dt);
    }
    if(map==8){
        bool safe=covered();
        if(hidden<hideTime){
            hidden=safe?hidden+dt:0;
            if(hidden+.00001f>=hideTime){
                hidden=hideTime;safeSpot=foot;sound(Loot);note("ZGUBIONO PATROL! DO TAKSÓWKI");
            }
        }
        if(!hit&&!safe)for(int i=0;i<3;i++){
            if(simd_distance(foot,guard(i))>=.94f)continue;
            hit=1.5f;foot=safeSpot;sound(Click);
            note(hidden>=hideTime?"PATROL! WRACASZ ZA SKRZYNIĘ":"PATROL! WRACASZ NA START");
            return;
        }
        if(hidden>=hideTime&&simd_distance(foot,objective())<1.9f){
            finish(true);say(66,true);return;
        }
    }else if(!phase){
        for(int i=0;i<3;i++)if(!(collected&(1<<i))&&simd_distance(foot,spots[i])<1.74f&&held[14]){
            collected|=1<<i;progress++;sound(map==6?Files:Loot);
            if(progress==3){
                phase=map==5?1:2;
                if(map==5)say(62,true);else note("AKTA ZABRANE! DO WYJŚCIA!");
            }
        }
    }else if(phase==1){
        if(simd_distance(foot,guest)<1.8f){
            phase=2;hit=2.2f;refill=0;safeSpot=foot;
            for(auto& a:agents){a.chasing=false;a.alert=0;}
            sound(Loot);note("JEFFREY IDZIE ZA TOBĄ");
        }
    }else{
        if(map==5){
            float gap=simd_distance(guest,foot);
            if(gap>1.05f)guest+=norm(foot-guest)*min(gap-1.f,dt*8.6f);
            if(simd_distance(foot,objective())+3<simd_distance(safeSpot,objective()))safeSpot=foot;
        }
        if(simd_distance(foot,objective())<1.66f){
            if(map==6)enterScene(7);
            else if(simd_distance(foot,guest)<2.7f)finish(true);
            return;
        }
    }
}

void Scene::party(const Game& g){
    V origin=g.map==5?V{-311,6,194}:V{0,1,0};
    auto put=[&](Model id,V p,float angle=0,float size=1){
        list.push_back({id,mul(trans(origin+p),mul(turn(angle),scale(V{size,size,size})))});
    };
    auto light=[&](V p,V size,int color){
        list.push_back({Shard,mul(trans(origin+p),scale(size)),color});
    };
    auto actor=[&](Model id,V p,float direction,float step,float dance=0.f){
        float swing=.53f*sinf(step);
        p.y+=.056f*abs(swing);
        M pose=mul(trans(origin+p),turn(direction));
        list.push_back({id,mul(pose,turn(dance,V{0,0,1}))});
        for(float d:{-.124f,.124f})
            list.push_back({Stride,mul(pose,mul(trans(V{d,.83,0}),turn(d>0?swing:-swing,V{1,0,0})))});
        list.push_back({Shade,mul(trans(origin+V{p.x,.025,p.z}),scale(V{.44,.44,.24}))});
    };
    float t=g.sceneTime;
    bool club=g.map==5;
    if(club){
        for(int i=0;i<34;i++){
            float a=t*.7f+i*2.39f;
            light(V{11*cosf(a),4.6f+.9f*sinf(i*13+t),8*sinf(a)},V{.091,.091,.091},i%2?0x57fdec:0xf16ca7);
        }
        list.push_back({Island,matrix_identity_float4x4});
        put(Club,V{});
        for(float x:{-15.f,15.f})for(float z:{-8.f,0.f,8.f})put(Coconut,V{x,-1,z},z,.87);
        for(int i=-5;i<=5;i++)for(int j=-4;j<=4;j++){
            float beat=sinf(t*6.28f+i*.53f+j*.97f);
            light(V{i*2.f,0,j*2.f},V{1.94,.014,1.94},beat>.78?0x4d2076:beat<-.76?0x124572:0x221c45);
        }
        actor(Host,g.guest,0,g.phase==2?g.stride:0,.033f*sinf(4*t));
        put(Fox,V{1.4,0,-6},-.17f+.13f*sinf(t*3));
        actor(MC,V{3.6,0,-6},-.27f,6*t,.104f*sinf(t*6.28f));
        for(int i=0;i<8;i++){
            float side=i%2?1.f:-1.f;
            actor(Dancer,V{side*9.74f,0,-6+3.4f*(i/2)},-side*1.36f,t*6+i,.13f*cosf(t*6.28f+i));
        }
        if(g.spray>0)for(int j=0;j<39;j++){
            float f=wrap(1-g.spray/.7f+j*.023f,1);
            light(g.foot+V{cosf(j*2.4f)*f*Game::oilRadius,1.83f+f*2.8f-f*f*4.54f,sinf(j*2.4f)*f*Game::oilRadius},
                V{.07,.145,.07},j%3?0xffbe38:0xff68ba);
        }
    }
    if(g.map==6){
        for(float d:{-1.f,1.f})for(int j=0;j<4;j++){
            float z=-7+4.f*j;
            light(V{d*11.73f,2.45f,z},V{.17,.77,.17},0xff972b);
            light(V{d*11.73f,2.94f+.1f*sinf(t*8+j),z},V{.18,.18,.18},0xffdf72);
        }
    }
    if(g.map==8){
        car(1,0xffffff,mul(trans(origin+V{8,0,-7}),turn(1.43f)),0,0,0);
        put(Hotel,V{-27,-1,-19},1,.9);
        for(auto p:Game::crates)for(float side:{-1.f,1.f}){
            V middle=p+V{0,.016f,side*(Game::coverNear+Game::coverFar)*.5f};
            bool active=g.covered()&&simd_distance(g.foot,middle)<2.1f;
            light(middle,V{2*Game::coverHalfWidth,.025f,Game::coverFar-Game::coverNear},active?0x17daa1:0x086768);
        }
    }
    if(g.map!=6)for(int i=0;i<3;i++){
        V p=g.guard(i);
        const auto& a=g.agents[i];
        float facing=club?a.heading:cosf(t*(.69f+i*.095f)+i*2.7f)>0?1.57f:-1.57f;
        actor(club?Agent:Patrol,p,facing,a.stun?0:t*(a.chasing?14:8),a.stun?.38f*sinf(t*13):0);
        int color=!club||a.chasing?0xff3469:a.stun?0x33ffee:0xffae35;
        if(club&&a.stun){
            for(int j=0;j<3;j++)light(p+V{.31f*cosf(t*6+2.1f*j),2.1f,.31f*sinf(t*6+2.1f*j)},V{.11,.11,.11},color);
        }else if(club&&a.alert>0){
            light(p+V{0,2.1,0},V{.14,.14,.14},color);
            light(p+V{0,2.24f+.19f*a.alert,0},V{.14f,.38f*a.alert,.14f},color);
        }
        for(int k=0;k<14;k++)light(p+V{.94f*cosf(k*tau/14),.036f,.94f*sinf(k*tau/14)},V{.13,.02,.13},color);
    }
    actor(Dancer,g.foot,g.walkAngle,g.stride,g.spray?.1f*sinf(t*12):0);
    if(club)put(Oil,g.foot+V{.32f*cosf(g.walkAngle),.99f,-.32f*sinf(g.walkAngle)},g.walkAngle,.44);
    if(!g.phase&&g.map!=8)for(int i=0;i<3;i++)if(!(g.collected&(1<<i))){
        V p=Game::spots[i]+up*(.44f+.13f*sinf(t*3+i));
        if(club)put(Oil,p,t);
        else{
            light(p,V{1,.72,.083},0xfab03d);
            light(p+V{-.29,.38,0},V{.42,.13,.08},0xffdd66);
            for(int j=0;j<3;j++)light(p+V{0,.14f-j*.12f,.05},V{.64,.06,.02},0x121322);
        }
    }
    if(g.phase==2&&g.map!=8){
        for(float d:{-1.42f,1.42f})light(V{9+d,1.56,8},V{.17,3.12,.17},0xff3592);
        light(V{9,3.12,8},V{3,.2,.2},0xff3592);
    }
    V goal=g.objective();
    bool hiding=g.map==8&&g.hidden<Game::hideTime;
    for(int k=0;k<22;k++){
        float a=k*tau/22;
        light(goal+V{1.36f*cosf(a),.055f,(hiding?.72f:1.36f)*sinf(a)},V{.23,.057,.23},0xffdc43);
    }
    eye=origin+V{g.foot.x*.54f,12.7f,g.foot.z*.64f+12.9f};
    aim=origin+V{g.foot.x*.54f,0,g.foot.z*.64f-.84f};lens=64;
    if(g.map==8&&t<2.6f){
        eye=origin+V{2.8f-t*1.2f,2.13f,8.75f-t*1.32f};
        aim=origin+V{0,2.4,-5};lens=57;
    }
    if(g.intro()){
        V focus=t<4.6f?g.guest:V{1.4,0,-6};
        float u=t<4.6f?t/4.6f:(t-4.6f)/5.4f;
        aim=origin+focus+up*(t<4.6f?1.47f:1.04f);
        lens=39;
        if(t>=4.6f){eye=aim+V{-.87f+1.87f*u,.18f,2.29f+.45f*u};aim.y+=.17f;}
        else eye=aim+V{.89f-1.42f*u,.17f,1.8f+.46f*u};
        if(t>=7.4f&&t<8.8f){
            aim=origin+V{3.6,1.53,-6};eye=aim+V{-.55,.09,2.24};
        }
        if(t>=8.8f){aim=origin+V{0,2,-6};eye=origin+V{3,3,4};lens=47;}
    }
}
