#include "game.hpp"
void Track::make(int id){
    // Catmull-Rom control points; resample the centerline at equal arc lengths.
    static const vector<vector<V>> paths={
        {V{160,5,0},V{146,6,-108},V{55,8,-174},V{-27,11,-119},V{-148,5,-135},V{-201,4,-47},V{-130,4,36},V{-114,8,157},V{10,13,195},V{119,7,141}},
        {V{184,4,0},V{184,4,-157},V{142,5,-231},V{53,5,-227},V{-22,9,-126},V{-137,8,-147},V{-182,5,-74},V{-126,4,9},V{-178,5,131},V{-97,8,196},V{-17,12,116},V{57,5,163},V{161,4,149}},
        {V{145,12,0},V{93,19,-102},V{129,16,-202},V{36,12,-257},V{-60,6,-181},V{-162,13,-212},V{-221,16,-117},V{-127,6,-33},V{-159,5,77},V{-105,12,172},V{-1,15,206},V{99,8,134},V{185,8,104}}
    };
    const auto& a=paths[id];int m=a.size();vector<V> points;vector<float> distances;
    length=0;width=8.9f-id*.35f;
    for(int j=0;j<=m*128;j++){
        int i=j/128;float u=(j%128)/128.f;
        V p=a[(i+m-1)%m],q=a[i%m],r=a[(i+1)%m],z=a[(i+2)%m];
        V now=q+.5f*u*(r-p+u*(2.f*p-5.f*q+4.f*r-z+u*(-p+3.f*q-3.f*r+z)));
        if(j)length+=simd_distance(now,points.back());
        points.push_back(now);distances.push_back(length);
    }
    step=length/N;
    for(int i=0;i<N;i++){
        float d=i*step;int j=upper_bound(distances.begin(),distances.end(),d)-distances.begin();
        nodes[i].p=points[j-1]+(points[j]-points[j-1])*((d-distances[j-1])/(distances[j]-distances[j-1]));
    }
    for(int i=0;i<N;i++){
        auto& n=nodes[i];n.dir=norm(nodes[(i+1)%N].p-nodes[(i+N-1)%N].p);
        n.right=norm(cross3(n.dir,up));
    }
    for(int i=0;i<N;i++)nodes[i].bend=dot3(nodes[(i+1)%N].dir-nodes[(i+N-1)%N].dir,nodes[i].right)/(2*step);
    gates.clear();
    for(int j=0;j<24;j++){
        float f=(j+1)/25.f;
        auto kind=Pickup((j+id*(j%3))%4);
        if(j==0)kind=Box;
        float offset=4.5f*((j*7+id*3+1)%3-1);
        gates.push_back({length*f,offset,kind});
        if(kind==Box)gates.push_back({length*f,offset>0?-4.f:4.f,Box});
        if(kind==Cone)gates.push_back({length*f,offset>0?offset-1.6f:offset+1.6f,Cone});
    }
}
Station Track::at(float s)const{
    float j=wrap(s/step,N);int i=int(j)%N;float f=j-floorf(j);auto &a=nodes[i],&b=nodes[(i+1)%N];
    V d=norm(a.dir+(b.dir-a.dir)*f);
    return {a.p+(b.p-a.p)*f,d,norm(cross3(d,up)),a.bend+(b.bend-a.bend)*f};
}
void Game::say(int i,bool force){
    if(!force&&(radio>0||cool>0))return;
    talk=i;radio=speech[i].duration;cool=radio+4;sound(i);
}
void Game::start(bool brief){
    map=story?profile.stage%3:profile.map;
    road.make(map);mode=brief&&story?Brief:Race;
    s=x=v=time=slip=charge=input=boost=shield=horn=air=vz=hit=yaw=radio=cool=toast=jet=shake=0;
    support=0;call=0;count=3;previousLap=0;position=6;talk=-1;item=0;
    newBest=won=banter=reply=false;
    sparks.clear();audio.clear();sound(99);
    for(int i=0;i<5;i++){
        bots[i]={float(7+7*(i/2)),float((i%2?1:-1)*3),0,0,0,(i+1)%4,(i+2)%6};
    }
    bots[0].color=0;bots[4].car=2;
    if(profile.car==1)bots[0].car=0;
    if(mode==Brief)say(map==0&&profile.car==1?16:map,true);else sound(Beep);
}
void Game::honk(bool flock){
    if(!flock&&horn>0)return;
    horn=flock?horn:4;int n=0;
    for(auto& b:bots)if(b.s>=s-3&&b.s<s+(flock?138:27)){b.stun=flock?2.3f:1.04f;n++;}
    sound(Honk);note(n?"GĘSI PRZEJMUJĄ PAS!":"HONK HONK!");
    if(n)say(11);
}
void Game::key(int k){
    if(k==3){stats=!stats;return;}if(k==9){sync=!sync;return;}
    if(k==46){mute=!mute;return;}if(k==103){full=true;return;}
    if(k==12){exit=true;return;}
    if(k==53){if(mode==Garage)exit=true;else if(mode==Race)pause();else garage();return;}
    bool ok=k==36||k==76;
    if(mode==Garage){
        int dx=(k==2||k==124)-(k==0||k==123);
        if(dx)profile.car=(profile.car+4+dx)%4;
        else if(k==8)profile.paint=(profile.paint+1)%7;
        else if(k==15)profile.rim=(profile.rim+1)%3;
        else if(k==48)story=!story;
        else if(k==1||k==125||k==13||k==126){story=false;profile.map=(profile.map+((k==1||k==125)?1:2))%3;}
        else if(ok||k==49){start(true);return;}
        else return;
        dirty=true;sound(Click);return;
    }
    if(mode==Brief){if(ok||k==49){mode=Race;sound(Beep);}return;}
    if(k==15){
        if(mode==Results&&story&&won){profile.stage=map;dirty=true;}
        start(false);return;
    }
    if(mode==Results&&ok){if(story&&won&&map<2)start(true);else if(story&&!won)start(false);else garage();return;}
    if(mode==Paused){if(k==35||ok)mode=Race;return;}
    if(mode!=Race)return;
    if(k==35){pause();return;}
    if(count>0)return;
    if(call>0&&(k==18||k==19)){
        call=0;support=k==18?2:3;
        if(support==2){boost=3;sound(Turbo);say(17,true);}
        else{shield=8;sound(Loot);say(18,true);}
    }
    if(k==4)honk(false);
    if(k==14&&item){
        if(item==1){boost=2.7f;note("NITRO!");sound(Turbo);}
        if(item==2)honk(true);
        if(item==3){shield=8;note("IMMUNITET NA 8 SEKUND");sound(Loot);}
        item=0;
    }
}
void Game::burst(int c,int amount){
    Station a=road.at(s);
    auto rnd=[&](){return float(rng()%1000)/1000;};
    for(int i=0;i<amount&&sparks.size()<320;i++){
        V p=a.p+a.right*(x+(rng()%2?.9f:-.9f))-a.dir*1.91f+up*(.26f+air);
        sparks.push_back({p,a.right*(rnd()*6-3)+up*(rnd()*4)-a.dir*(1+rnd()*5),.22f+rnd()*.36f,c});
    }
}
void Game::tick(float dt){
    if(mode==Paused)return;
    t+=dt;
    for(float* f:{&radio,&cool,&toast,&shake})*f=max(0.f,*f-dt);
    if(mode==Garage){
        if(held[38]||held[37])orbit+=(held[37]-held[38])*dt;
        return;
    }
    if(mode!=Race)return;
    if(count>0){
        int old=ceilf(count);count=max(0.f,count-dt);
        if(int(ceilf(count))!=old)sound(count==0?Loot:Beep);
        return;
    }
    time+=dt;
    for(float* f:{&horn,&shield,&boost,&hit})*f=max(0.f,*f-dt);
    for(auto& p:sparks){p.p+=p.v*dt;p.v.y-=8*dt;p.life-=dt;}
    erase_if(sparks,[](auto& p){return p.life<=0;});
    auto &spec=cars[profile.car];auto a=road.at(s);
    bool gas=held[13]||held[126],brake=held[1]||held[125];
    float steer=float(held[2]||held[124])-float(held[0]||held[123]);
    input=approach(input,steer,dt*6.8f);
    bool drifting=held[49]&&v>19&&abs(input)>.21f&&air<=0;
    if(drifting)charge=min(1.7f,charge+dt);
    else if(charge>0){
        if(charge>.42f){boost=max(boost,charge*.93f);note("DRIFT   +   NITRO");sound(Turbo);say(10);}
        charge=0;
    }
    float top=spec.top+(boost>0?20:0);
    float acc=brake?-35.f:gas?spec.accel:-7.f;
    if(boost>0)acc+=31;
    v=clamp(v+dt*(v>top?-28.f:acc),0.f,max(v,top));
    // Angular velocity relative to road tangent. Assistance eases turn-in but
    // leaves centrifugal slip to the player, with slower recovery in a drift.
    float turnRate=input*spec.turn*(drifting?1.26f:1.f)*min(v/12,1.f);
    yaw+=dt*(turnRate-.36f*a.bend*v-yaw*(drifting?2.2f:3.58f));
    yaw=clamp(yaw,-.66f,.66f);
    slip+=dt*((sinf(yaw)*v-slip)*(drifting?3.f:spec.grip)-a.bend*v*v*.19f);
    x+=slip*dt;
    float wall=road.width-1.13f;
    if(abs(x)>wall){
        float side=copysignf(1.f,x);x=wall*side;slip=-side*3;yaw=-side*.089f;
        if(!hit&&!shield){v*=.74f;hit=.95f;shake=.34f;burst(0xffaf35,21);sound(Crash);say(8);}
    }
    s+=dt*v*cosf(yaw)/clamp(1-x*a.bend,.83f,1.17f);
    vz-=24*dt;air+=vz*dt;if(air<=0)air=vz=0;
    if(boost||drifting)burst(boost?0x4ffbff:charge>.42?0xffab25:0x9dfaff,1);
    int l=int(s/road.length);
    if(l>previousLap&&l<laps){say(15,true);previousLap=l;note("OSTATNIE OKRĄŻENIE");}
    if(map==1&&wrap(s,road.length)>road.length*.18f&&jet<=l){jet=l+1;sound(Jet);}
    if(air<=0)for(auto& g:road.gates){
        float ds=g.s+l*road.length-s;
        if(g.taken==l||abs(ds)>1.65f||abs(g.x-x)>(g.kind==Cone?1.39f:2.1f))continue;
        if(g.kind==Box&&item)continue;
        g.taken=l;
        if(g.kind==Box){item=1+rng()%3;note(string(powers[item])+"   [E]");sound(Loot);burst(0xffec6a,18);}
        if(g.kind==Pad){boost=max(1.54f,boost);sound(Turbo);}
        if(g.kind==Ramp){vz=12;air=.07f;note("LOT BEZ REZERWACJI");sound(Turbo);}
        if(g.kind==Cone&&!shield){v*=.67f;boost=0;shake=.3f;burst(0xff8536,18);sound(Crash);say(8);}
    }
    int prev=position;position=1;
    for(int i=0;i<5;i++){
        auto& b=bots[i];float before=b.s-s;
        b.stun=max(0.f,b.stun-dt);
        auto n=road.at(b.s+16);
        float lane=clamp(4.5f*sinf(b.s*.021f+i*2.7f)+n.bend*65,-5.75f,5.75f);
        for(int j=0;j<i;j++)if(abs(bots[j].s-b.s)<6&&abs(bots[j].x-lane)<2.4f)
            lane=clamp(bots[j].x+(b.x>bots[j].x?2.5f:-2.5f),-6.f,6.f);
        b.lean=clamp((lane-b.x)*1.7f,-6.f,6.f);b.x+=b.lean*dt;
        float target=46.f+map*1.6f-i*1.25f+clamp(-before*.064f,-5.f,5.f)-abs(n.bend)*210;
        b.v=approach(b.v,b.stun?9.f:target,(b.stun?59.f:16.f+i)*dt);b.s+=b.v*dt;
        if(abs(b.s-s)<4.3f&&abs(b.x-x)<2.06f&&air<1.3f){
            if(shield||boost)b.stun=.82f;
            else{
                float d=(b.x>x?1.f:-1.f);
                b.x=clamp(b.x+d*dt*5,-6.8f,6.8f);slip-=d*dt*23;
                if(!hit){hit=.55f;shake=.13f;burst(0xffd45c,8);sound(Crash);}
            }
        }
        if(b.s>s)position++;
    }
    if(story&&support==0&&s>road.length*.46f){
        support=1;call=10;
        if(profile.car==1)say(19,true);
        else if(map==2)say(9,true);
    }
    call=max(0.f,call-dt);
    if(position<prev&&time>4&&profile.car!=1)say(6);
    if(position>prev&&time>4)say(7);
    if(!banter&&time>11&&cool<=0&&call==0){say(13);banter=true;}
    if(banter&&!reply&&radio<=0&&call==0){say(14,true);reply=true;}
    if(l>=laps){
        mode=Results;won=position<=(story?3-map:1);
        if(!profile.best[map]||time<profile.best[map]){profile.best[map]=time;newBest=true;}
        if(won&&story)profile.stage=(map+1)%3;
        dirty=true;sound(Win);say(story?(won?3+map:12):(won?5:12),true);
    }
}
