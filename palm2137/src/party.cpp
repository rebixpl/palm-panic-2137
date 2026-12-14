#include "geometry.hpp"

void Game::enterScene(int id){
    map=id;mode=Race;count=0;sceneTime=hidden=stride=spray=0;
    phase=progress=collected=0;foot={0,0,8};guest={-2,0,-6};
    walkAngle=PiF;s=x=v=air=pitch=input=yaw=cameraYaw=boost=toast=hit=0;
    radio=0;talk=-1;sound(99);
    if(id==7){road.make(7);buoys=0;gear=1;rpm=850;load=shift=pop=0;}
    say(id==5?60:id==6?63:id==7?64:65,true);
}
V Game::guard(int i)const{
    return V{8.3f*sinf(sceneTime*(.81f+i*.12f)+i*2.7f),0,4.f-i*4};
}
bool Game::covered()const{
    if(map==8)for(auto box:crates)if(abs(foot.x-box.x)<1.9f&&foot.z>box.z&&foot.z<box.z+2.6f)return true;
    return false;
}
V Game::objective()const{
    if(map==8)return hidden>=2?V{8,0,-7}:crates[0]+V{0,0,1.8};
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
        foot.x=clamp(foot.x,-11.f,11.f);foot.z=clamp(foot.z,-7.f,9.f);
    }
    if(map==5&&held[14]&&!spray){spray=.7f;sound(Squirt);}
    if(map==8){
        if(hidden<2)hidden=covered()?min(2.f,hidden+dt):0;
        if(hidden>=2&&simd_distance(foot,objective())<1.9f){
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
        if(simd_distance(foot,guest)<1.8f){phase=2;sound(Loot);note("JEFFREY IDZIE ZA TOBĄ");}
    }else{
        if(map==5&&simd_distance(guest,foot)>1.05f)guest+=norm(foot-guest)*dt*6.9f;
        if(simd_distance(foot,objective())<1.66f){
            if(map==6)enterScene(7);
            else if(simd_distance(foot,guest)<2.7f)finish(true);
            return;
        }
    }
    if((map==8||(map==5&&phase))&&!hit&&!covered())for(int i=0;i<3;i++){
        if(simd_distance(foot,guard(i))>.94f)continue;
        if(spray>0&&map==5)continue;
        hit=1.5f;foot={0,0,8};sound(Click);note("PATROL! WRACASZ NA START");
        if(map==5){phase=1;guest={-2,0,-6};}
        else hidden=0;
        break;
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
            light(g.foot+V{cosf(j*2.4f)*f*1.64f,1.83f+f*2.8f-f*f*4.54f,sinf(j*2.4f)*f*1.64f},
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
        for(auto p:Game::crates)light(p+V{0,.016,1.72},V{3.58,.025,1.39},0x086768);
    }
    if(g.map!=6)for(int i=0;i<3;i++){
        V p=g.guard(i);
        actor(club?Agent:Patrol,p,cosf(t*(.81f+i*.12f)+i*2.7f)>0?1.31f:-1.31f,t*8);
        for(int k=0;k<14;k++)light(p+V{.94f*cosf(k*tau/14),.036f,.94f*sinf(k*tau/14)},V{.13,.02,.13},0xff3469);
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
    for(int k=0;k<22;k++)light(goal+V{1.36f*cosf(k*tau/22),.055f,1.36f*sinf(k*tau/22)},V{.23,.057,.23},0xffdc43);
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
        eye=aim+V{.77f-.94f*u,.17f,1.75f+1.36f*u};lens=39;
        if(t>=4.6f){eye=aim+V{-.29f+.31f*u,.18f,2.52f+.45f*u};aim.y+=.17f;}
        else eye=aim+V{.34f-.42f*u,.17f,1.98f+.46f*u};
        if(t>=7.4f&&t<8.8f){
            aim=origin+V{3.6,1.53,-6};eye=aim+V{-.55,.09,2.24};
        }
        if(t>=8.8f){aim=origin+V{0,2,-6};eye=origin+V{3,3,4};lens=47;}
    }
}
