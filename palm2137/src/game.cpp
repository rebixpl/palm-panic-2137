#include "game.hpp"
void Track::make(int id){
    reverse=id==7;sea=id==4||reverse;
    if(sea){
        length=615;width=23;step=length/N;gates.clear();
        for(int i=0;i<N;i++)nodes[i]=at(i*step);
        for(int j=0;j<5;j++)gates.push_back({126.f+j*104,float(array<int,5>{0,-9,7,-6,3}[j]),Pad});
        return;
    }
    // Catmull-Rom control points; resample the centerline at equal arc lengths.
    static const vector<vector<V>> paths={
        {V{160,5,0},V{146,6,-108},V{55,8,-174},V{-27,11,-119},V{-148,5,-135},V{-201,4,-47},V{-130,4,36},V{-114,8,157},V{10,13,195},V{119,7,141}},
        {V{184,4,0},V{184,4,-157},V{142,5,-231},V{53,5,-227},V{-22,9,-126},V{-137,8,-147},V{-182,5,-74},V{-126,4,9},V{-178,5,131},V{-97,8,196},V{-17,12,116},V{57,5,163},V{161,4,149}},
        {V{145,12,0},V{93,19,-102},V{129,16,-202},V{36,12,-257},V{-60,6,-181},V{-162,13,-212},V{-221,16,-117},V{-127,6,-33},V{-159,5,77},V{-105,12,172},V{-1,15,206},V{99,8,134},V{185,8,104}},
        {V{-310,6,151},V{-387,6,133},V{-396,6,44},V{-305,6,-49},V{-284,6,-130},
         V{-170,6,-112},V{-80,6,-91},V{8,6,-118},V{83,6,-74},V{102,6,4},
         V{172,6,66},V{254,6,103},V{294,6,157},
         V{211,6,172},V{98,6,116},V{4,6,62},V{-122,6,71},V{-222,6,124}}
    };
    const auto& a=paths[id];int m=a.size();vector<V> points;vector<float> distances;
    length=0;width=8.9f-id*.35f;
    for(int j=0;j<=m*128;j++){
        int i=j/128;float u=(j%128)/128.f;
        V p=a[(i+m-1)%m],q=a[i%m],r=a[(i+1)%m],z=a[(i+2)%m];
        V now=q+.5f*u*(r-p+u*(2.f*p-5.f*q+4.f*r-z+u*(-p+3.f*q-3.f*r+z)));
        if(id==3){
            auto hill=[&](float x,float z,float r){return expf(-(x*x+z*z)/r);};
            now.y=7.8f+15*hill(now.x+180,now.z+20,11000)+10*hill(now.x-80,now.z-28,6300);
        }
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
    if(sea){
        float u=reverse?length-s:s,d=reverse?-1.f:1.f;
        float y=.025f+2.4f*(1-smooth((u-16)/55))+2.6f*smooth((u-576)/35);
        return {V{-342,y,900-u},V{0,0,-d},V{d,0,0},0};
    }
    float j=wrap(s/step,N);int i=int(j)%N;float f=j-floorf(j);auto &a=nodes[i],&b=nodes[(i+1)%N];
    V d=norm(a.dir+(b.dir-a.dir)*f);
    return {a.p+(b.p-a.p)*f,d,norm(cross3(d,up)),a.bend+(b.bend-a.bend)*f};
}
void Game::say(int i,bool force){
    if(!force&&(radio>0||cool>0||i==talk))return;
    played[i]=serial++;
    talk=i;radio=speech[i].duration;cool=radio+3;sound(i);
}
void Game::chatter(initializer_list<int> ids,bool force){
    int best=*ids.begin();
    for(int id:ids)if(played[id]<played[best]||(played[id]==played[best]&&rng()%2))best=id;
    say(best,force);
}
void Game::broadcast(){
    if(playlist.empty()){
        for(int i=dj;i<54;i++)playlist.push_back(i);
        shuffle(playlist.begin(),playlist.end(),rng);
        if(played[playlist.back()]==serial-1)swap(playlist.back(),playlist.front());
    }
    say(playlist.back(),true);playlist.pop_back();nextDJ=time+radio+14;
}
void Game::start(bool brief,bool landed){
    if(!landed)buoys=0;
    map=job==4&&!landed?4:route();page=Home;road.make(map);mode=brief&&(story||job>=0)?Brief:Race;
    s=x=v=time=slip=charge=input=boost=shield=horn=air=vz=hit=yaw=radio=cool=toast=jet=shake=0;
    pitch=suspension=spring=cameraY=cameraYaw=push=skid=0;ramp=-1;flying=false;rpm=850;gear=1;load=shift=landing=pop=steerRate=0;
    progress=landings=contacts=0;nextDJ=5;support=0;call=0;count=3;previousLap=0;position=6;talk=-1;item=0;
    newBest=won=false; laps=chase()||job==4?1:2;
    pursuer=-24;attack=4;warning=blast=lane=blastS=0;phase=strikes=0;hull=3;
    sparks.clear();audio.clear();sound(99);
    for(int i=0;i<5;i++){
        bots[i]={float(7+7*(i/2)),float((i%2?1:-1)*3),0,0,0,(i+1)%4,(i+2)%6};
    }
    bots[0].color=0;bots[4].car=2;
    if(profile.car==1)bots[0].car=0;
    if(job==0||job==2)for(int j=0;j<7;j++)
        road.gates.push_back({road.length*(.10f+j*.12f),job==0?float(j%3-1)*3.3f:5.7f,job==0?Paper:Stop});
    if(chase()){
        erase_if(road.gates,[](auto& g){return g.kind==Cone||g.kind==Box;});
        item=3;sound(Reactor);
    }
    if(job==7){chapter(9);return;}
    if(job>=5){enterScene(job==5?5:6);return;}
    if(job==4){
        if(landed){item=buoys>=3?1:0;note(item?"NITRO NA START   /   E":"WYGRAJ WYŚCIG NA WYSPIE");toast=5;}
        if(!brief)sound(CountdownBeep);
    }else if(mode==Brief)say(chase()?54:job>=0?36+job*2:map==0&&profile.car==1?16:map,true);
    else sound(CountdownBeep);
}
void Game::credit(){
    if(progress>=targets[job])return;
    progress++;sound(Loot);burst(0xffdf53,24);
    note(progress==targets[job]?"CEL ZALICZONY! TERAZ DO METY":to_string(progress)+" / "+to_string(targets[job]));
}
void Game::honk(bool flock){
    if(!flock&&horn>0)return;
    horn=flock?horn:job==2?1.2f:4;int n=0;
    if(!chase()&&!sailing())for(auto& b:bots)if(b.s>=s-3&&b.s<s+(flock?138:27)){
        b.stun=flock?1.7f:.49f;n++;
    }
    sound(Honk);
    if(job==2)for(auto& g:road.gates)if(g.kind==Stop&&g.taken<0&&abs(remainderf(g.s-s,road.length))<30){
        g.taken=1;credit();return;
    }
    note(n?"GĘSI PRZEJMUJĄ PAS!":"GĘ GĘ!");
    if(n)chatter({11,29,30,31});
}
void Game::setting(int d){
    switch(cursor){
        case 0: level=(level+d+3)%3;break;
        case 1: rubber=!rubber;break;
        case 2: sensitivity=(sensitivity+d+3)%3;break;
        case 3: key(17);return;
        case 4: captions=!captions;break;
        case 5: mute=!mute;break;
        case 6: stats=!stats;break;
        case 7: sync=!sync;break;
        case 8: eco=!eco;break;
    }
    dirty=true;sound(Click);
}
void Game::key(int k){
    if(k==3||k==9||k==46){
        bool& flag=k==3?stats:k==9?sync:mute;flag=!flag;dirty=true;return;
    }
    if(k==17){
        station=(station+1)%3;dirty=true;nextDJ=time+.5f;
        if(talk>=dj&&talk<54){radio=cool=0;talk=-1;sound(99);}
        note(stations[station]);sound(Click);return;
    }
    if(k==103){full=true;return;}
    if(k==12){exit=true;return;}
    bool ok=k==36||k==76;
    int dx=(k==2||k==124)-(k==0||k==123),dy=(k==1||k==125)-(k==13||k==126);
    if((mode==Garage||mode==Paused||mode==Race)&&(k==5||k==40||k==31)){
        if(mode==Race)pause();
        Page dest=k==5?MapPage:k==40?Jobs:Options;
        page=page==dest?Home:dest;cursor=page==MapPage?min(route(),2):page==Jobs?job+1:0;
        sound(Click);return;
    }
    if(page!=Home){
        if(k==53){page=Home;return;}
        int n=page==Options?optionCount:page==Jobs?int(size(jobs))+1:3;
        if(dy||(dx&&page!=Options)){cursor=(cursor+n+(dy?dy:dx))%n;sound(Click);}
        else if(page==Options&&(dx||ok||k==49))setting(dx?dx:1);
        else if(ok||k==49){
            if(mode==Garage){
                if(page==MapPage){story=false;job=-1;profile.map=cursor;}
                else {job=cursor-1;story=job<0;}
                dirty=true;
            }
            page=Home;sound(Click);
        }
        return;
    }
    if(k==53){if(mode==Garage)exit=true;else if(mode==Race)pause();else garage();return;}
    if(mode==Garage){
        if(dx)profile.car=(profile.car+4+dx)%4;
        else if(k==8)profile.paint=(profile.paint+1)%7;
        else if(k==15)profile.rim=(profile.rim+1)%3;
        else if(k==48){story=!story;job=-1;}
        else if(dy){story=false;job=-1;profile.map=(profile.map+dy+3)%3;}
        else if(ok||k==49){start(true);return;}
        else return;
        dirty=true;sound(Click);return;
    }
    if(mode==Brief){if(ok||k==49){mode=Race;sound(CountdownBeep);}return;}
    if(k==8&&(mode==Race||mode==Paused)){cockpit=!cockpit;dirty=true;return;}
    if(k==15){
        if(mode==Results&&story&&won){profile.stage=map;dirty=true;}
        start(false,job==4&&map==3);return;
    }
    if(mode==Results&&ok&&won&&(job==4||job==5||job==6)){
        job++;start(false);return;
    }
    if(mode==Results&&ok){if(story&&won&&map<2)start(true);else if((story||job>=0)&&!won)start(false,job==4&&map==3);else garage();return;}
    if(mode==Paused){if(k==35||ok)mode=Race;return;}
    if(mode!=Race)return;
    if(k==35){pause();return;}
    if(astra()){chapterKey(k);return;}
    if(walking()){
        if(map==8&&ok)sceneTime=max(sceneTime,2.6f);
        if(intro()&&ok){sceneTime=10;radio=0;talk=-1;sound(99);}
        return;
    }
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
void Game::finish(bool success){
    won=success;mode=Results;call=warning=toast=0;
    if(job<0&&(!profile.best[map]||time<profile.best[map])){profile.best[map]=time;newBest=true;}
    if(won&&story)profile.stage=(map+1)%3;
    if(won&&job>=0)done|=1<<job;
    dirty=true;sound(won?Win:Crash);
    if(astra())return;
    if(job>=4){radio=0;talk=-1;return;}
    if(chase())say(won?55:58,true);
    else if(!won)chatter({12,42,43},true);
    else say(job>=0?37+2*job:story?3+map:5,true);
}
void Game::pursuit(float dt){
    // Two changes of pace as the mech drives the getaway car toward the bridge.
    int zone=min(2,int(3*s/road.length));
    if(zone>phase){phase=zone;if(phase==1)chatter({56,59},true);else say(57,true);}
    if(time>1.4f)pursuer+=dt*clamp(22+phase*2+level*2+(s-pursuer-21)*1.45f,13.f,79.f);
    if(s-pursuer<5){hull=0;finish(false);return;}
    blast=max(0.f,blast-dt);
    if(warning>0){
        warning-=dt;
        if(warning<=0){
            strikes++;blast=1.38f;blastS=s;shake=.27f;sound(Boom);
            V origin=road.at(s).p+road.at(s).right*lane;
            for(int i=0;i<60;i++){
                V vel={float(int(rng()%24)-12),float(rng()%24),float(int(rng()%24)-12)};
                sparks.push_back({origin,vel,.6f+.015f*(rng()%40),i%2?0xff9928:0xffec6b});
            }
            if(abs(x-lane)<3.15f&&air<1.38f&&!shield){
                hull--;v*=.69f;note("TRAFIENIE!");if(!hull){finish(false);return;}
            }else {note(shield?"OSŁONA TRZYMA":"UNIK!");boost=max(boost,.63f);}
            attack=3.45f-phase*.44f;
        }
    }else if((attack-=dt)<=0){
        lane=x< -2.35f?-5.f:x>2.35f?5.f:0.f;
        warning=1.9f-phase*.18f;sound(Alarm);
    }
    if(s>=road.length){progress=1;finish(true);}
}
void Game::tick(float dt){
    if(mode==Paused)return;
    t+=dt;
    for(float* f:{&radio,&cool,&toast,&shake})*f=max(0.f,*f-dt);
    if(mode==Garage){
        if(page==Home&&(held[38]||held[37]))orbit+=(held[37]-held[38])*dt;
        return;
    }
    if(mode==Results&&astra()){
        if(!finale())sceneTime=0;
        playChapterLines(16);
        if(finale())sceneTime+=dt;
    }
    if(mode!=Race)return;
    if(astra()){chapterTick(dt);return;}
    if(walking()){walk(dt);return;}
    if(count>0){
        int old=ceilf(count);count=max(0.f,count-dt);
        if(count<=3&&int(ceilf(count))!=old)sound(count==0?Loot:CountdownBeep);
        if(!count&&chase())sound(Boom);
        return;
    }
    time+=dt;
    for(float* f:{&horn,&shield,&boost,&hit,&call})*f=max(0.f,*f-dt);
    for(auto& p:sparks){p.p+=p.v*dt;p.v.y-=12*dt;p.life-=dt;}
    erase_if(sparks,[](auto& p){return p.life<=0;});
    if(sailing()){sail(dt);return;}
    drive(dt);
    int l=int(s/road.length);
    if(l>previousLap&&l<laps){chatter({15,34,35});previousLap=l;note("OSTATNIE OKRĄŻENIE");}
    if(map==1&&wrap(s,road.length)>road.length*.18f&&jet<=l){jet=l+1;sound(Jet);}
    if(air<=0)for(auto& g:road.gates){
        float ds=g.s+l*road.length-s;
        if(g.taken==l||abs(ds)>1.65f||abs(g.x-x)>(g.kind==Cone?1.39f:2.1f))continue;
        if(g.kind==Stop||g.kind==Ramp||(g.kind==Box&&item))continue;
        if(g.kind==Paper){if(g.taken<0&&progress<3&&time<=60){g.taken=l;credit();}continue;}
        g.taken=l;
        if(g.kind==Box){item=1+rng()%3;note(string(powers[item])+"   [E]");sound(Loot);burst(0xffec6a,18);}
        if(g.kind==Pad){boost=max(1.54f,boost);sound(Turbo);}
        if(g.kind==Cone&&!shield){v*=.8f;boost=0;shake=.2f;burst(0xff8536,18);sound(Crash);say(8);}
    }
    if(chase()){pursuit(dt);return;}
    int prev=position;position=1;
    rivals(dt);
    for(auto& b:bots)if(b.s>s)position++;
    if(story&&support==0&&s>road.length*.46f){
        support=1;call=10;
        if(!radio&&profile.car==1)say(19);
        else if(!radio&&map==2)say(9);
        else if(!radio&&played[13]==0)say(13);
    }
    if(job==4){
        constexpr const char* lines[]={"JANEK: KTO JEST NA LIŚCIE PASAŻERÓW?",
            "CENTRALA: NAZWISKO ZACZERNIONE.",
            "JANEK: NAWET NAPIWEK ZACZERNILI?!"};
        if(phase<3&&s>road.length*(.12f+.32f*phase)){
            note(lines[phase++]);toast=3.1f;
        }
    }
    if(job==0&&time>60&&progress<3){finish(false);return;}
    if(talk==13&&radio<=0&&cool>0)say(14,true);
    if(station==0&&time>=nextDJ&&radio<=0&&!call)broadcast();
    if(position<prev&&time>4)chatter({6,26,27,28});
    if(position>prev&&time>4)chatter({7,26,28});
    if(l>=laps&&job==4)progress=position==1;
    if(l>=laps)finish(job>=0?progress==targets[job]:position<=(story?3-map:1));
}
