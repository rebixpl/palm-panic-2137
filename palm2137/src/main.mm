#import <AVFoundation/AVFoundation.h>
#include "renderer.hpp"
#include <cassert>
#include <memory>
#include "engine.hpp"

struct Sound {
    AVAudioPlayer* clips[chapterAudio+size(chapterLines)]={};
    AVAudioEngine* motorEngine=nil;
    AVAudioSourceNode* motorSource=nil;
    shared_ptr<EngineControls> controls=make_shared<EngineControls>();
    void startMotor(){
        auto signal=controls;
        auto synth=make_shared<EngineSynth>();
        motorEngine=[AVAudioEngine new];
        AVAudioFormat* format=[[AVAudioFormat alloc] initStandardFormatWithSampleRate:EngineSynth::sampleRate channels:1];
        motorSource=[[AVAudioSourceNode alloc] initWithFormat:format renderBlock:
            ^OSStatus(BOOL*,const AudioTimeStamp*,AVAudioFrameCount frames,AudioBufferList* data){
                synth->render(*signal,(float*)data->mBuffers[0].mData,frames);
                return noErr;
            }];
        [motorEngine attachNode:motorSource];
        NSError* error=nil;
#if __MAC_OS_X_VERSION_MAX_ALLOWED >= 270000
        if(@available(macOS 27.0,*)){
            if(![motorEngine connect:motorSource to:motorEngine.mainMixerNode format:format error:&error]){
                NSLog(@"Silnik audio: %@",error);return;
            }
        }else
#endif
        { [motorEngine connect:motorSource to:motorEngine.mainMixerNode format:format]; }
        if(![motorEngine startAndReturnError:&error])NSLog(@"Silnik audio: %@",error);
    }
    ~Sound(){[motorEngine stop];}
    int loop=-1,speaker=-1;bool paused=false;
    void load(int i,NSString* name,bool repeat=false){
        auto path=resource([NSString stringWithFormat:@"audio/%@.mp3",name]);
        NSError* error=nil;
        auto a=[[AVAudioPlayer alloc] initWithContentsOfURL:[NSURL fileURLWithPath:path] error:&error];
        if(!a)throw runtime_error(path.UTF8String);
        a.numberOfLoops=repeat?-1:0;[a prepareToPlay];clips[i]=a;
    }
    Sound(){
        for(int i=0;i<int(size(speech));i++)load(i,[NSString stringWithFormat:@"%d",i]);
        for(int i=0;i<int(size(chapterLines));i++){
            load(chapterAudio+i,[NSString stringWithFormat:@"astra%d",i]);
            if(fabs(clips[chapterAudio+i].duration-chapterLines[i].duration)>.35)
                throw runtime_error("Dialogue duration mismatch");
        }
        NSArray* names=@[@"loot",@"goose",@"turbo",@"bonk",@"beep",@"jet",@"win",@"radio"];
        for(int j=0;j<8;j++)load(Loot+j,names[j]);
        load(Reactor,@"reactor");load(Boom,@"boom");load(Alarm,@"alarm");
        startMotor();load(91,@"slide",true);load(92,@"sunset",true);load(93,@"night",true);
        load(Disco,@"disco",true);load(Squirt,@"squirt");load(Files,@"file");load(Surf,@"surf",true);
    }
    void update(Game& g,bool active){
        int next=g.mode==Garage?Sunset:g.map==5||g.map==11?Disco:g.map==9?Sunset:g.map==2||g.map>=6?Night:Sunset;
        bool off=g.mute||!active;
        if(next!=loop){if(loop>=0)[clips[loop] pause];loop=next;}
        controls->set(g,!off&&!g.walking()&&!g.astra(),g.radio>0);
        if(off||g.mode==Paused){
            if(!paused){for(auto p:clips)[p pause];paused=true;}
            g.audio.clear();return;
        }
        if(paused&&speaker>=0&&(g.talk==speaker||(g.astra()&&speaker==chapterAudio+g.dub))&&g.radio>0)[clips[speaker] play];
        paused=false;
        for(int i:g.audio){
            if(i==99||i<int(size(speech))||i>=chapterAudio){
                if(speaker>=0)[clips[speaker] stop];
                if(i==99)for(int j=Reactor;j<=Alarm;j++)[clips[j] stop];
                speaker=-1;if(i==99)continue;
                speaker=i;
                if(i>=chapterAudio){clips[i].currentTime=0;clips[i].volume=.99;[clips[i] play];continue;}
                clips[Click].volume=.11;clips[Click].currentTime=0;[clips[Click] play];
            }
            auto a=clips[i];a.currentTime=0;a.volume=i==62?.34f:i==64?.48f:i==Files?.83f:i<int(size(speech))?.99f:i==Click?.14f:i==Win?.37f:i==Reactor?.089f:i==Boom?.36f:i==Alarm?.44f:.55f;[a play];
        }
        g.audio.clear();
        bool talking=speaker>=0&&clips[speaker].playing;
        if(g.station==2)[clips[loop] pause];
        else if(!clips[loop].playing)[clips[loop] play];
        clips[loop].volume=talking?.108f:.305f;
        clips[91].volume=talking?.077f:.143f;
        if(g.sailing()&&g.mode==Race&&g.v>2){
            clips[Surf].volume=(talking?.09f:.25f)*min(1.f,g.v/36);
            if(!clips[Surf].playing)[clips[Surf] play];
        }else [clips[Surf] pause];
        if(g.mode==Race&&g.charge>0){if(!clips[91].playing)[clips[91] play];}
        else if(clips[91].playing)[clips[91] pause];
    }
};
#include "frame_pacer.hpp"
static void profile(Game& g,bool save){
    NSUserDefaults* prefs=NSUserDefaults.standardUserDefaults;
    if(save){
        [prefs setObject:[NSData dataWithBytes:&g.profile length:sizeof(Profile)] forKey:@"profile1"];
        [prefs setBool:g.eco forKey:@"eco30"];
        [prefs setBool:g.cockpit forKey:@"cockpitView"];
        Settings prefs2=g;
        [prefs setObject:[NSData dataWithBytes:&prefs2 length:sizeof prefs2] forKey:@"preferences2"];
        g.dirty=false;
    }else{
        g.eco=[prefs boolForKey:@"eco30"];
        g.cockpit=[prefs boolForKey:@"cockpitView"];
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
static void roadAudioTests(){
    constexpr float dt=1.f/120;
    for(int car=0;car<4;car++){
        Game g;g.profile.car=car;g.start(false);g.count=0;g.v=50;g.held[2]=true;
        V right=g.road.at(g.s).right;
        auto angle=[&](){
            auto a=g.road.at(g.s);
            return asinf(dot3(a.right*sinf(g.yaw)+cross3(up,a.right)*cosf(g.yaw),right));
        };
        for(int i=0;i<12;i++)g.drive(dt);
        float start=angle();g.held[2]=false;
        for(int i=0;i<25;i++)g.drive(dt);
        assert(start>.01f&&start<.035f&&abs(angle()-start)<.004f);
        g.start(false);g.count=0;g.mode=Race;
        EngineControls controls;EngineSynth synth;
        float pcm[400],peak=0;double energy=0;int pulses=0;
        for(int i=0;i<600;i++){
            g.v=min(65.f,i*.15f);g.flying=i>=490&&i<540;
            g.landing=i>=540?max(0.f,1-(i-540)*.035f):0;
            g.drivetrain(dt,i<450,false);
            if(g.flying||g.landing)assert(!g.exhaustPulse());
            if(g.exhaustPulse())pulses++;
            controls.set(g,true,false);synth.render(controls,pcm,400);
            for(float x:pcm){assert(isfinite(x));peak=max(peak,abs(x));energy+=x*x;}
        }
        printf("Motor %d peak %.3f RMS %.3f\n",car,peak,sqrt(energy/240000));
        assert(pulses&&g.gear==6&&energy>1&&peak<.55f);
        controls.set(g,false,false);
        for(int i=0;i<20;i++)synth.render(controls,pcm,400);
        assert(pcm[399]==0);
    }
}

#include "checks.hpp"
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
    FramePacer pacer;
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
            }else if(g.onFoot()&&e.window==window&&(e.type==NSEventTypeLeftMouseDragged||e.type==NSEventTypeRightMouseDragged)){
                g.lookFoot(e.deltaX*.006f,e.deltaY*.005f);
            }else if(g.onFoot()&&e.window==window&&e.type==NSEventTypeScrollWheel){
                float scale=e.hasPreciseScrollingDeltas?.006f:.10f;
                g.lookFoot(-e.scrollingDeltaX*scale,-e.scrollingDeltaY*scale);
            }else if(e.type==NSEventTypeLeftMouseDown&&e.window==window&&(g.mode==Garage||g.mode==Paused)){
                NSPoint p=[view convertPoint:e.locationInWindow fromView:nil];NSSize b=view.bounds.size;
                // Leave the title bar and its traffic lights to AppKit.
                if(!NSPointInRect(p,view.bounds)){[NSApp sendEvent:e];continue;}
                MenuLayout(b.width,b.height).click(g,p.x,b.height-p.y);
            }else [NSApp sendEvent:e];
        }
        if(g.full){[window toggleFullScreen:nil];g.full=false;}
        if(!window.isVisible&&!window.miniaturized)break;
        bool active=NSApp.active&&!window.miniaturized;
        if(live&&!active)g.pause();
        live=active;
        if(!active){sound.update(g,false);[NSThread sleepForTimeInterval:.045];prev=stamp=CACurrentMediaTime();frames=0;continue;}
        pacer.wait(g.eco);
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
            if(argc>1&&string(argv[1])=="--test"){setvbuf(stdout,nullptr,_IONBF,0);roadAudioTests();tests(r);return 0;}
            return play(r,audio);
        }catch(const exception& e){
            fprintf(stderr,"Palm Panic: %s\n",e.what());return 1;
        }
    }
}
