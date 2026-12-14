#pragma once
#include <cassert>
static void mechanics(Renderer& r){
    constexpr float dt=1.f/120;
    Game g;g.stats=false;
    g.key(5);r.capture(g,"maps");g.key(2);g.key(36);assert(g.route()==1&&!g.story);
    g.key(31);g.key(2);assert(g.level==2);g.key(1);g.key(2);assert(!g.rubber);
    r.capture(g,"settings");g.key(53);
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
        float high=0,last=0;
        for(int i=0;i<210;i++){
            g.drive(dt);high=max(high,g.air);
            assert(abs(g.air-last)<.15f&&abs(g.pitch)<.29f&&g.air>=0);last=g.air;
            if(!g.landings&&i==22)r.capture(g,"ramp");
            if(!g.landings&&i==55)r.capture(g,"jump");
        }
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
        if(i==542)r.capture(g,"warning");
        if(i==675)r.capture(g,"pulse");
        if(i==736)r.capture(g,"explosion");
        if(i==1160)r.capture(g,"pursuit");
    }
    r.capture(g,"escaped");
    printf("Escape %.2f sec, %d strikes, %d hull\n",g.time,g.strikes,g.hull);
    assert(g.won&&g.mode==Results&&g.done==15&&g.strikes>3);
    puts("PASS: steering, ramp, contacts, catch-up, radio, menus, missions, chase");
}
