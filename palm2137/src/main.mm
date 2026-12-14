#import <AVFoundation/AVFoundation.h>
#include "renderer.hpp"
#include <cassert>
#include <memory>

struct Sound {
    AVAudioPlayer* clips[100]={};
    int loop=-1,speaker=-1;bool paused=false;
    void load(int i,NSString* name,bool repeat=false){
        auto path=resource([NSString stringWithFormat:@"audio/%@.mp3",name]);
        NSError* error=nil;
        auto a=[[AVAudioPlayer alloc] initWithContentsOfURL:[NSURL fileURLWithPath:path] error:&error];
        if(!a)throw runtime_error(path.UTF8String);
        a.numberOfLoops=repeat?-1:0;a.enableRate=(i==90);[a prepareToPlay];clips[i]=a;
    }
    Sound(){
        for(int i=0;i<int(size(speech));i++)load(i,[NSString stringWithFormat:@"%d",i]);
        NSArray* names=@[@"loot",@"goose",@"turbo",@"bonk",@"beep",@"jet",@"win",@"radio"];
        for(int j=0;j<8;j++)load(Loot+j,names[j]);
        load(Reactor,@"reactor");load(Boom,@"boom");load(Alarm,@"alarm");
        load(90,@"motor",true);load(91,@"slide",true);load(92,@"sunset",true);load(93,@"night",true);
    }
    void update(Game& g,bool active){
        int next=g.mode!=Garage&&g.map==2?93:92;
        bool off=g.mute||!active;
        if(next!=loop){if(loop>=0)[clips[loop] pause];loop=next;}
        if(off||g.mode==Paused){
            if(!paused){for(auto p:clips)[p pause];paused=true;}
            g.audio.clear();return;
        }
        if(paused&&speaker>=0&&g.talk==speaker&&g.radio>0)[clips[speaker] play];
        paused=false;
        for(int i:g.audio){
            if(i==99||i<int(size(speech))){
                if(speaker>=0)[clips[speaker] stop];
                if(i==99)for(int j=Reactor;j<=Alarm;j++)[clips[j] stop];
                speaker=-1;if(i==99)continue;
                speaker=i;clips[Click].volume=.11;clips[Click].currentTime=0;[clips[Click] play];
            }
            auto a=clips[i];a.currentTime=0;a.volume=i<int(size(speech))?.99f:i==Click?.14f:i==Win?.37f:i==Reactor?.089f:i==Boom?.36f:i==Alarm?.44f:.55f;[a play];
        }
        g.audio.clear();
        bool talking=speaker>=0&&clips[speaker].playing;
        if(g.station==2)[clips[loop] pause];
        else if(!clips[loop].playing)[clips[loop] play];
        clips[loop].volume=talking?.108f:.305f;
        bool drive=g.mode==Race;
        auto engine=clips[90];engine.rate=clamp(.65f+g.v*.014f+fmodf(g.v,14.f)*.018f,.6f,1.98f);
        engine.volume=talking?.16f:.32f;clips[91].volume=.19;
        for(int j=90;j<=91;j++){
            if(drive&&(j==90||g.charge>0)){if(!clips[j].playing)[clips[j] play];}
            else if(clips[j].playing)[clips[j] pause];
        }
    }
};
static void profile(Game& g,bool save){
    NSUserDefaults* prefs=NSUserDefaults.standardUserDefaults;
    if(save){
        [prefs setObject:[NSData dataWithBytes:&g.profile length:sizeof(Profile)] forKey:@"profile1"];
        Settings prefs2=g;
        [prefs setObject:[NSData dataWithBytes:&prefs2 length:sizeof prefs2] forKey:@"preferences2"];
        g.dirty=false;
    }else{
        NSData* config=[prefs dataForKey:@"preferences2"];
        if(config.length==sizeof(Settings)){
            Settings opt;[config getBytes:&opt length:sizeof opt];
            if(unsigned(opt.level)<3&&unsigned(opt.sensitivity)<3&&unsigned(opt.station)<3)
                static_cast<Settings&>(g)=opt;
        }
        NSData* d=[prefs dataForKey:@"profile1"];
        if(d.length==sizeof(Profile)){
            Profile p;[d getBytes:&p length:sizeof p];
            if(unsigned(p.stage)<3&&unsigned(p.map)<3&&unsigned(p.car)<4&&unsigned(p.rim)<3&&unsigned(p.paint)<7)g.profile=p;
        }
    }
}
#include "checks.hpp"
static void tests(Renderer& r){
    mechanics(r);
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
        for(int track=0;track<3;track++){
            race.key(36);assert(race.mode==Brief&&race.map==track);race.key(36);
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
            assert(race.mode==Results&&race.won&&race.profile.best[track]>0);
            if(car==1&&track==2)r.capture(race,"end");
            if(track!=2){race.key(36);assert(race.mode==Brief&&race.map==track+1);race.key(53);}
        }
    }
    puts("PASS: garage, story, 12 races, collisions, pickups, horn, drift, Metal and audio");
}
static int play(Renderer& renderer,Sound& sound){
    Game g;profile(g,false);g.rng.seed(random_device{}());
    [NSApp setActivationPolicy:NSApplicationActivationPolicyRegular];
    [NSApp finishLaunching];
    NSRect screen=NSScreen.mainScreen.visibleFrame;
    CGFloat width=std::min({1280.,double(screen.size.width*.93),double((screen.size.height-60)*16/9)});
    NSWindow* window=[[NSWindow alloc] initWithContentRect:NSMakeRect(0,0,width,width*9/16)
        styleMask:NSWindowStyleMaskTitled|NSWindowStyleMaskClosable|NSWindowStyleMaskResizable|NSWindowStyleMaskMiniaturizable
        backing:NSBackingStoreBuffered defer:NO];
    window.releasedWhenClosed=NO;window.title=@"Palm Panic 2137   /   Ostatni kurs";
    window.collectionBehavior=NSWindowCollectionBehaviorFullScreenPrimary;
    window.contentMinSize=NSMakeSize(800,450);
    CAMetalLayer* layer=[CAMetalLayer layer];layer.device=renderer.device;layer.pixelFormat=Display;
    layer.framebufferOnly=YES;layer.displaySyncEnabled=YES;
    NSView* view=window.contentView;view.wantsLayer=YES;view.layer=layer;
    [window center];[window makeKeyAndOrderFront:nil];[NSApp activate];
    double prev=CACurrentMediaTime(),stamp=prev,acc=0;
    int frames=0;bool live=true;
    while(!g.exit)@autoreleasepool{
        for(;;){
            NSEvent* e=[NSApp nextEventMatchingMask:NSEventMaskAny untilDate:NSDate.distantPast inMode:NSDefaultRunLoopMode dequeue:YES];
            if(!e)break;
            if(e.type==NSEventTypeKeyDown||e.type==NSEventTypeKeyUp){
                int k=e.keyCode;if(k>=256)continue;
                if(e.type==NSEventTypeKeyUp){g.held[k]=false;continue;}
                if(e.isARepeat)continue;
                if(e.modifierFlags&NSEventModifierFlagCommand){
                    if(k==36||k==76||((e.modifierFlags&NSEventModifierFlagControl)&&k==3))g.full=true;
                    else if(k==12||k==13)g.exit=true;
                    else [NSApp sendEvent:e];
                    continue;
                }
                g.held[k]=true;g.key(k);
            }else if(e.type==NSEventTypeLeftMouseDown&&(g.mode==Garage||g.mode==Paused)){
                NSPoint p=[view convertPoint:e.locationInWindow fromView:nil];NSSize b=view.bounds.size;
                float scale=min(b.width/1440.,b.height/810.);
                float x=(p.x-b.width/2)/scale+720,y=(b.height/2-p.y)/scale+405;
                if(y>=0&&y<810)g.click(x,y);
                else [NSApp sendEvent:e];
            }else [NSApp sendEvent:e];
        }
        if(g.full){[window toggleFullScreen:nil];g.full=false;}
        if(!window.isVisible&&!window.miniaturized)break;
        bool active=NSApp.active&&!window.miniaturized;
        if(live&&!active)g.pause();
        live=active;
        if(!active){sound.update(g,false);[NSThread sleepForTimeInterval:.045];prev=stamp=CACurrentMediaTime();frames=0;continue;}
        double now=CACurrentMediaTime();acc+=min(.1,now-prev);prev=now;
        while(acc>=1./120){g.tick(1.f/120);acc-=1./120;}
        if(now-stamp>.5&&frames){
            g.fps=frames/(now-stamp);g.ms=(now-stamp)*1000/frames;frames=0;stamp=now;
        }
        if(g.dirty)profile(g,true);
        sound.update(g,true);
        if(layer.displaySyncEnabled!=g.sync)layer.displaySyncEnabled=g.sync;
        CGSize px=[view convertRectToBacking:view.bounds].size;
        if(px.width<2||px.height<2)continue;
        if(!CGSizeEqualToSize(layer.drawableSize,px)){layer.contentsScale=window.backingScaleFactor;layer.drawableSize=px;}
        id<CAMetalDrawable> frame=[layer nextDrawable];
        if(frame){renderer.draw(g,frame.texture,frame);frames++;}
    }
    if(g.dirty)profile(g,true);
    return 0;
}
int main(int argc,char** argv){
    @autoreleasepool{
        try{
            [NSApplication sharedApplication];
            Renderer r;Sound audio;
            if(argc>1&&string(argv[1])=="--test"){tests(r);return 0;}
            return play(r,audio);
        }catch(const exception& e){
            fprintf(stderr,"Palm Panic: %s\n",e.what());return 1;
        }
    }
}
