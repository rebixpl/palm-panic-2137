#pragma once
#include <cassert>
static void sideEntries(Renderer& r){
    constexpr float dt=1.f/120;
    for(float side:{-1.f,1.f})for(bool miss:{false,true}){
        Game g;g.job=1;g.start(false);g.count=0;
        // Straight stretch with a centred ramp, starting past the front edge.
        g.road.gates={{70,0,Ramp}};
        g.s=65+g.road.length*(side>0);g.x=side*3.95f;g.v=36;
        g.yaw=miss?0.f:-side*.32f;
        bool onDeck=false,launched=false;
        for(int i=0;i<195;i++){
            g.drive(dt);
            onDeck|=g.ramp>=0;
            launched|=g.flying&&g.air>rampHeight;
            if(!miss&&side>0&&i==24)r.capture(g,"sideRamp");
        }
        assert(onDeck==!miss&&launched==!miss);
        assert(g.air==0&&g.landings==int(!miss)&&g.progress==g.landings);
    }
}
static void patrolChecks(Renderer& r){
    constexpr float dt=1.f/120;
    Game g;g.job=5;g.start(false);g.key(36);
    g.foot={0,0,4};g.agents[0].pos={-3,0,4};
    for(int i=0;i<85;i++)g.tick(dt);
    assert(g.agents[0].chasing&&g.agents[0].pos.x>-3);
    r.capture(g,"fbiChase");
    g.held[14]=true;g.tick(dt);
    assert(g.agents[0].stun>0&&!g.agents[0].chasing);
    r.capture(g,"oilSlip");
    for(int i=0;i<120;i++)g.tick(dt);
    assert(!g.spray&&g.refill>0&&!g.hit);
    g.held[14]=false;
    for(int i=0;i<480&&!g.hit;i++)g.tick(dt);
    assert(g.hit>0&&g.foot.z==8);
    g.enterScene(5);g.key(36);g.level=2;g.phase=2;g.progress=3;
    g.agents[2].pos=g.guest;g.agents[2].chasing=true;g.agents[2].alert=1;
    g.tick(dt);assert(g.hit>0&&g.phase==2&&g.progress==3&&simd_distance(g.foot,g.guest)<1);
    g.job=6;
    for(auto box:Game::crates)for(float side:{-1.f,1.f}){
        g.enterScene(8);g.key(36);
        g.foot=box+V{0,0,side*1.04f};
        for(int i=0;i<119;i++)g.tick(dt);
        assert(g.covered()&&g.hidden>0&&g.hidden<1);
        g.foot={0,0,8};g.tick(dt);assert(!g.hidden);
        g.foot=box+V{0,0,side*1.04f};
        for(int i=0;i<240;i++)g.tick(dt);
        assert(g.hidden==Game::hideTime&&g.objective().x==8);
        g.foot=g.guard(0);g.tick(dt);
        assert(g.hit&&g.hidden==Game::hideTime&&g.covered());
    }
}
static void flightTest(Renderer& r){
    Game g;g.stats=false;
    constexpr float dt=1.f/120;
    g.key(40);g.key(13);assert(g.cursor==8);r.capture(g,"flightMenu");
    g.key(36);g.key(36);assert(g.job==7&&g.map==9);
    auto move=[&](V d){
        g.held[0]=d.x<-.09f;g.held[2]=d.x>.09f;
        g.held[13]=d.z<-.09f;g.held[1]=d.z>.09f;
    };
    auto walkToGoal=[&](){
        int map=g.map;
        for(int i=0;i<800&&g.map==map;i++){
            V d=g.chapterGoal()-g.foot;
            if(simd_length(d)<.91f)break;
            move(V{dot3(d,g.rightFoot()),0,-dot3(d,g.forwardFoot())});g.tick(dt);
        }
        move(V{});
        assert(g.map!=map||simd_distance(g.foot,g.chapterGoal())<1);
    };
    r.capture(g,"apron");
    {
        V start=g.foot;
        g.lookFoot(PiF/2,0);
        g.held[13]=true;
        for(int i=0;i<24;i++)g.tick(dt);
        assert(dot3(g.foot-start,g.forwardFoot())>.98f);
        g.held[13]=false;g.held[2]=true;start=g.foot;
        for(int i=0;i<24;i++)g.tick(dt);
        assert(dot3(g.foot-start,g.rightFoot())>.98f);
        g.held[2]=false;g.chapter(9);
    }
    walkToGoal();g.key(14);assert(g.phase==3);r.capture(g,"seats");
    assert(g.dub==0);
    g.audio.clear();
    for(int i=0;i<1800&&g.phase==3;i++)g.tick(dt);
    assert(g.phase==1&&g.dub==3);
    for(int i=0;i<1300;i++)g.tick(dt);
    assert(g.progress==0&&g.s<150); // missed the first ring, runway reset
    bool outside=false,cabin=false;
    for(int i=0;i<3800&&g.phase==1;i++){
        V gate=g.chapterGoal();
        move(V{gate.x-g.x,0,g.air-gate.y});
        g.tick(dt);
        if(!outside&&g.s>431){r.capture(g,"flight");g.held[11]=true;r.capture(g,"flyby");g.held[11]=false;outside=true;}
        if(!cabin&&g.s>700){g.key(8);r.capture(g,"deck");g.key(8);cabin=true;}
    }
    move(V{});assert(g.phase==2&&g.progress==4&&outside&&cabin);
    for(int i=0;i<660;i++){g.tick(dt);if(i==266)r.capture(g,"collapse");if(i==510)r.capture(g,"hatch");}
    assert(g.map==10);r.capture(g,"lab");walkToGoal();g.key(14);assert(g.phase==1);
    g.key(20);assert(!g.progress);g.key(19);g.key(18);r.capture(g,"sam");
    g.key(20);g.key(26);assert(g.phase==2);r.capture(g,"portal");walkToGoal();
    assert(g.map==11);r.capture(g,"blocks");
    for(int j=0;j<3;j++){walkToGoal();g.key(14);}
    assert(g.phase==1);walkToGoal();r.capture(g,"papa");g.key(14);assert(g.phase==2);
    for(int j=0;j<3;j++){
        for(int i=0;i<410;i++)g.tick(dt);
        if(j==2)r.capture(g,"bakery");
        g.key(14);if(j<2)g.key(49);
    }
    bool cab=false,receipt=false;
    for(int i=0;i<5300;i++){
        g.tick(dt);
        if(!g.finale())continue;
        if(!cab&&g.sceneTime>2){r.capture(g,"lastRide");cab=true;}
        if(!receipt&&g.sceneTime>14){r.capture(g,"ending");receipt=true;}
    }
    assert(cab&&receipt);
    int expected=1;
    for(int sound:g.audio)if(sound>=chapterAudio){assert(sound==chapterAudio+expected);expected++;}
    assert(expected==int(size(chapterLines))&&!g.radio);
    assert(g.won&&g.ovens==3&&g.coins>=21&&(g.done&128));g.key(36);assert(g.mode==Garage);
    puts("PASS: Flight 2137, rings, console, portal, seals, succession and bakery");
}
static void mechanics(Renderer& r){
    flightTest(r);
    sideEntries(r);patrolChecks(r);
    constexpr float dt=1.f/120;
    {
        Game boat;boat.stats=false;boat.key(40);for(int i=0;i<4;i++)boat.key(13);
        assert(boat.cursor==5);r.capture(boat,"islandJobs");boat.key(36);
        assert(boat.job==4);r.capture(boat,"islandHome");boat.start(true);
        assert(boat.mode==Brief&&boat.sailing());r.capture(boat,"marina");
        boat.key(36);boat.count=0;boat.held[13]=true;
        for(int i=0;i<3600&&boat.sailing();i++){
            float target=0;
            for(auto& gate:boat.road.gates)if(gate.s>boat.s){target=gate.x;break;}
            float e=target-boat.x-.31f*boat.slip;
            boat.held[0]=e<-.7f;boat.held[2]=e>.7f;boat.tick(dt);
            if(i==460)r.capture(boat,"water");
            if(i==1050){boat.cockpit=true;r.capture(boat,"seaCabin");boat.cockpit=false;}
            if(i==1800)r.capture(boat,"arrival");
            if(boat.s>604&&boat.s<605)r.capture(boat,"dock");
        }
        assert(boat.map==3&&boat.buoys>=3&&boat.item==1&&boat.laps==1);
        assert(boat.flyover());r.capture(boat,"aerial");
        boat.count=0;r.capture(boat,"island");
        boat.s=boat.road.length*.4f;r.capture(boat,"villas");
        boat.s=boat.road.length-1;boat.v=50;boat.bots[0].s=boat.s+30;
        for(int i=0;i<6;i++)boat.tick(dt);
        assert(!boat.won&&boat.mode==Results);boat.key(36);
        assert(boat.map==3&&boat.s==0);boat.count=0;boat.s=boat.road.length+.1f;boat.tick(dt);
        assert(boat.won&&(boat.done&16));r.capture(boat,"islandWin");
    }
    {
        Game g;g.stats=false;g.story=false;g.job=5;g.start(false);
        r.capture(g,"host");g.tick(4.8);r.capture(g,"fox");g.tick(3.1);r.capture(g,"mc");g.tick(1.2);r.capture(g,"stage");
        g.key(36);g.held[49]=g.held[14]=true;
        auto steerFoot=[&](V d){
            g.held[0]=d.x<-.06f;g.held[2]=d.x>.06f;
            g.held[1]=d.z>.06f;g.held[13]=d.z<-.06f;
        };
        bool escort=false;
        for(int i=0;i<1500&&g.mode==Race;i++){
            steerFoot(g.objective()-g.foot);
            int before=g.phase;g.tick(dt);
            if(!before&&g.phase==1)r.capture(g,"dance");
            if(g.phase==2){g.held[49]=g.held[14]=false;escort=true;}
        }
        assert(escort&&g.progress==3&&g.won);
        steerFoot(V{});g.held[49]=false;g.held[14]=true;
        g.key(36);assert(g.map==6);r.capture(g,"vault");
        // Traverse the vault with normal inputs, including the passage between crates.
        auto go=[&](int axis,float target){
            int key=axis==0?(target>g.foot.x?2:0):(target>g.foot.z?1:13);
            g.held[key]=true;
            for(int i=0;i<650&&g.map==6&&abs(g.foot[axis]-target)>.05f;i++)g.tick(dt);
            g.held[key]=false;
            assert(g.map!=6||abs(g.foot[axis]-target)<.06f);
        };
        go(0,-9);go(2,3);go(2,6);go(0,7);go(2,1);go(0,0);go(2,-5);
        assert(g.progress==3);go(2,8);go(0,9);assert(g.map==7);g.held[13]=true;
        for(int i=0;i<4000&&g.map==7;i++){g.tick(dt);if(i==650)r.capture(g,"moon");if(i==1500)r.capture(g,"return");}
        assert(g.map==8);g.held[13]=false;r.capture(g,"skyline");
        for(int i=0;i<320;i++)g.tick(dt);
        r.capture(g,"port");
        g.held[49]=true;
        for(int i=0;i<1500&&g.mode==Race;i++){
            V d=g.objective()-g.foot;
            if(g.hidden<Game::hideTime){
                if(g.covered())d={};
                else if(g.foot.x> -5.95f)d={-1,0,0};
            }else if(g.foot.x<7.7f)d.z=0;
            steerFoot(d);g.tick(dt);
            if(i==250)r.capture(g,"inCover");
        }
        assert(g.hidden==Game::hideTime&&g.won);
        for(int id:{4,7})for(int d:{-1,1}){
            Game edge;edge.job=4;edge.story=false;edge.start(false);
            if(id==7)edge.enterScene(7);
            edge.held[13]=edge.held[d==1?2:0]=true;
            for(int i=0;i<9000&&edge.sailing();i++){
                if(edge.s>600)assert(abs(edge.x)<=6.01&&edge.road.at(edge.s).p.y>1.8);
                edge.sail(dt);
            }
            assert(!edge.sailing());
        }
    }
    Game g;g.stats=false;
    g.key(5);r.capture(g,"maps");g.key(2);g.key(36);assert(g.route()==1&&!g.story);
    g.key(31);g.key(2);assert(g.level==2);g.key(1);g.key(2);assert(!g.rubber);
    assert(!g.eco);
    g.click(980,642);assert(g.cursor==8&&g.eco);
    g.key(9);assert(g.eco&&!g.sync);
    r.capture(g,"settings");
    g.key(36);assert(!g.eco&&!g.sync);
    g.key(9);g.key(1);assert(g.cursor==0&&g.sync);g.key(53);
    g.key(40);g.key(1);r.capture(g,"jobs");g.key(36);g.start(true);
    assert(g.job==0&&g.mode==Brief&&g.talk==36);
    r.capture(g,"museum");g.key(36);g.count=0;
    for(auto& gate:g.road.gates)if(gate.kind==Paper){
        if(!g.progress){g.x=gate.x;g.s=gate.s-12;r.capture(g,"paper");}
        g.x=gate.x;g.s=gate.s;g.tick(dt);
        if(g.progress==3)break;
    }
    assert(g.progress==3);g.s=2*g.road.length-40;g.x=0;g.radio=0;g.v=38;g.time=51.2f;
    r.capture(g,"exhibit");g.s=2*g.road.length+1;g.tick(dt);assert(g.won&&g.done==1);
    g.start(false);g.count=0;g.time=60;g.tick(dt);assert(g.mode==Results&&!g.won);
    g.job=2;g.start(false);g.count=0;
    g.s=g.road.length*.1f-16;r.capture(g,"stop");
    for(auto& gate:g.road.gates)if(gate.kind==Stop){
        g.s=gate.s-15;g.horn=0;g.key(4);if(g.progress==3)break;
    }
    assert(g.progress==3);g.s=2*g.road.length+1;g.tick(dt);assert(g.won);
    g.job=1;g.start(false);g.count=0;
    for(auto& gate:g.road.gates)if(gate.kind==Ramp){
        g.x=gate.x;g.s=gate.s-rampLength*.5f-.1f;g.v=36;g.yaw=g.input=0;
        g.audio.clear();float high=0,last=0;
        for(int i=0;i<210;i++){
            g.drive(dt);high=max(high,g.air);
            assert(abs(g.air-last)<.15f&&abs(g.pitch)<.29f&&g.air>=0);last=g.air;
            if(!g.landings&&i==22)r.capture(g,"ramp");
            if(!g.landings&&i==85){g.cockpit=true;r.capture(g,"cabinJump");g.cockpit=false;}
            if(!g.landings&&i==55)r.capture(g,"jump");
        }
        assert(find(g.audio.begin(),g.audio.end(),Turbo)==g.audio.end());
        assert(high>rampHeight&&g.air==0);
        if(g.landings==2)break;
    }
    assert(g.progress==2);g.s=2*g.road.length+1;g.tick(dt);assert(g.won);
    Game a;a.start(false);a.count=0;a.s=115;a.v=33;a.held[13]=true;
    auto facing=[&](){auto n=a.road.at(a.s);return n.right*sinf(a.yaw)+cross3(up,n.right)*cosf(a.yaw);};
    V forward=facing();
    for(int i=0;i<46;i++)a.drive(dt);
    assert(abs(a.yaw)>.04f&&simd_distance(forward,facing())<.0002f);
    Scene rig;rig.car(0,0,matrix_identity_float4x4,0,1,0);
    assert(rig.list[1].pose.columns[2].x<-.3f&&abs(rig.list[2].pose.columns[2].x)<.001f);
    a.start(false);a.s=110;a.v=41;
    auto& other=a.bots[0];other.x=0;other.s=114;other.v=20;a.collide();
    assert(a.v<41&&other.v>20&&a.contacts==1&&other.s-a.s>4.5f);
    a.start(false);a.s=110;a.slip=5;other.s=a.s;other.x=1.8f;a.collide();
    assert(a.x<0&&other.x>1.8f&&a.push<0&&other.push>0);
    a.start(false);a.s=110;other.s=a.s;other.x=1.8f;a.air=2;a.collide();assert(a.x==0);
    a.start(false);a.s=400;other.s=320;a.bots[1].s=480;a.rivals(dt);
    assert(other.rubber>0&&a.bots[1].rubber<0);
    a.rubber=false;a.rivals(dt);assert(other.rubber==0);
    bool heard[60]{};
    for(int i=0;i<10;i++){a.broadcast();assert(a.talk>=44&&a.talk<54&&!heard[a.talk]);heard[a.talk]=true;}
    a.key(17);assert(a.station==1&&a.radio==0);
    a.key(31);float pos=a.s;a.tick(.1);assert(a.mode==Paused&&a.s==pos);
    g.job=3;g.start(true);r.capture(g,"boss");g.key(36);g.count=0;
    for(int i=0;i<1800&&g.mode==Race;i++)g.tick(dt);
    assert(!g.won&&g.mode==Results&&g.hull==0);
    g.start(false);g.count=0;g.warning=.01f;g.x=g.lane=0;
    g.pursuit(.02f);assert(g.hull==2);
    g.warning=.01f;g.x=4;g.pursuit(.02f);assert(g.hull==2);
    g.start(false);g.count=0;g.level=1;g.held[13]=true;
    for(int i=0;i<120*90&&g.mode==Race;i++){
        float target=g.warning>0?(g.lane==0?4.6f:0.f):0.f;
        float steer=clamp((g.road.at(g.s+g.v*.12f).bend*g.v-g.yaw*4.f-(g.x-target)*.149f)/cars[g.profile.car].turn,-1.f,1.f);
        g.held[0]=steer<g.input-.04f;g.held[2]=steer>g.input+.04f;
        if(g.hull==1&&g.item)g.key(14);
        g.tick(dt);
        if(i==52)r.capture(g,"bank");
        if(i==542){r.capture(g,"warning");g.cockpit=true;r.capture(g,"cabinBoss");g.cockpit=false;}
        if(i==675)r.capture(g,"pulse");
        if(i==736)r.capture(g,"explosion");
        if(i==1160)r.capture(g,"pursuit");
    }
    r.capture(g,"escaped");
    printf("Escape %.2f sec, %d strikes, %d hull\n",g.time,g.strikes,g.hull);
    assert(g.won&&g.mode==Results&&g.done==15&&g.strikes>3);
    puts("PASS: steering, ramp, contacts, catch-up, radio, menus, missions, chase");
}
static void tests(Renderer& r){
    mechanics(r);
    for(auto size:{V2{1440,810},V2{2000,1255},V2{1920,1200},V2{1024,768},V2{2560,1080}}){
        MenuLayout layout(size.x,size.y);
        Game menu;menu.stats=true;menu.fps=120;menu.ms=8.33f;
        layout.click(menu,size.x/2,50*layout.scale);
        assert(menu.page==Jobs);
        layout.click(menu,size.x/2,50*layout.scale);
        assert(menu.page==Home);
        layout.click(menu,size.x/2-500*layout.scale,size.y/2-125*layout.scale);
        assert(menu.profile.car==1);
        if(size.x==2000)r.capture(menu,"fullscreen",2000,1255);
        layout.click(menu,size.x/2+450*layout.scale,size.y-105*layout.scale);
        assert(menu.mode==Brief);
    }
    {
        Game drive;drive.story=false;drive.stats=false;
        for(int i=0;i<4;i++){
            drive.profile.car=i;drive.profile.map=i%3;drive.start(false);
            if(!drive.cockpit)drive.key(8);
            drive.count=0;drive.s=i==1?21:74;drive.v=37;drive.gear=4;drive.rpm=3750;drive.input=i==2?-.55f:.18f;
            assert(drive.inside());r.capture(drive,"cabin"+to_string(i));
            drive.held[11]=true;assert(!drive.inside());drive.held[11]=false;
            drive.key(8);assert(!drive.inside());r.capture(drive,"city"+to_string(i));
            if(i==2){drive.pop=.48f;r.capture(drive,"flames");}
        }
    }
    Game g;g.stats=false;
    for(int i=0;i<4;i++){g.profile.car=i;r.capture(g,"model"+to_string(i));}
    g.profile.car=0;g.orbit=-1.43;r.capture(g,"wagon-rear");
    g.profile.car=1;g.orbit=-1.43;r.capture(g,"taxi-rear");
    g.orbit=0;g.key(36);assert(g.mode==Brief);r.capture(g,"brief");
    g.key(36);assert(g.mode==Race);g.key(35);g.tick(.1);assert(g.mode==Paused&&g.count==3);g.key(35);
    g.s=g.road.gates[0].s;g.count=0;g.tick(.008f);assert(g.item);
    g.key(14);assert(!g.item);
    g.start(false);g.count=0;g.held[13]=g.held[49]=g.held[0]=true;g.v=30;
    for(int i=0;i<65;i++)g.tick(1.f/120);
    g.held[49]=false;g.tick(1.f/120);assert(g.boost>0);
    g.start(false);g.count=0;g.honk(false);assert(g.bots[0].stun>0);
    for(int choice:{18,19}){
        g.start(false);g.count=0;g.s=g.road.length*.49f;
        g.tick(1.f/120);assert(g.call>0);
        if(choice==18)r.capture(g,"support");
        g.key(choice);assert(!g.call&&(choice==18?g.boost>0:g.shield>0));
    }
    for(int car=0;car<4;car++){
        Game race;race.profile.car=car;
        for(int track=0;track<4;track++){
            if(track==3){race.story=false;race.job=4;race.start(false,true);}
            else {
                race.key(36);assert(race.mode==Brief&&race.map==track);race.key(36);
            }
            race.held[13]=true;
            int taxi=(car==1);for(auto b:race.bots)taxi+=b.car==1;assert(taxi==1);
            for(int j=0;j<120*180&&race.mode==Race;j++){
                float curve=race.road.at(race.s+race.v*.12f).bend;
                float steer=clamp((curve*race.v-race.yaw*4.f-race.x*.12f)/cars[car].turn,-1.f,1.f);
                race.held[0]=steer<race.input-.04f;race.held[2]=steer>race.input+.04f;
                if(race.item)race.key(14);
                if(!race.horn&&race.position>1)race.key(4);
                race.tick(1.f/120);
                assert(isfinite(race.s)&&abs(race.x)<=race.road.width);
                if(car==1&&j==580){race.stats=false;r.capture(race,"race"+to_string(track));}
                if(car==0&&track==1&&j==1295)r.capture(race,"airport");
            }
            printf("car %d track %d time %.2f position %d\n",car,track,race.time,race.position);
            assert(race.mode==Results&&race.won&&(track==3?race.done&16:race.profile.best[track]>0));
            if(car==1&&track==2)r.capture(race,"end");
            if(track<2){race.key(36);assert(race.mode==Brief&&race.map==track+1);race.key(53);}
        }
    }
    puts("PASS: party, escort, vault, return, hiding, both docks, garage, story, 16 races, collisions, pickups, horn, drift, rendering and audio");
}
