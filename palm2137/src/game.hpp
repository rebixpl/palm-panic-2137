#pragma once
#if defined(__APPLE__) && !defined(PALM_PORTABLE)
#include <simd/simd.h>
#else
#include "../windows/vectors.hpp"
#endif
#include <cstdint>
#include <string_view>
#include <array>
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <vector>
#include <string>
#include <random>
#include "dialogue.hpp"
using namespace std;
using V=simd_float3; using V2=simd_float2; using V4=simd_float4; using M=simd_float4x4;
inline constexpr float PiF=3.14159265f, tau=2*PiF;
inline constexpr V up={0,1,0};
inline float dot3(V a,V b){return simd_dot(a,b);}
inline V norm(V v){return simd_normalize(v);}
inline V cross3(V a,V b){return simd_cross(a,b);}
inline V4 vec(V v,float w){return {v.x,v.y,v.z,w};}
inline M basis(V x,V y,V z,V p){return simd_matrix(vec(x,0),vec(y,0),vec(z,0),vec(p,1));}
inline M trans(V p){return basis(V{1,0,0},up,V{0,0,1},p);}
inline M scale(V s){return basis(V{s.x,0,0},V{0,s.y,0},V{0,0,s.z},V{});}
inline M turn(float a,V axis=up){
#if defined(__APPLE__) && !defined(PALM_PORTABLE)
    return simd_matrix4x4(simd_quaternion(a,axis));
#else
    return rotation(a,axis);
#endif
}
inline float smooth(float x){x=clamp(x,0.f,1.f);return x*x*(3-2*x);}
inline float wrap(float x,float l){return x-l*floorf(x/l);}
inline float approach(float a,float b,float v){return a+clamp(b-a,-v,v);}
inline V rgb(unsigned c){return V{float(c>>16&255),float(c>>8&255),float(c&255)}/255.f;}
struct Spec {const char* name,*tag; float top,accel,turn,grip; int color;};
constexpr Spec cars[]={
    {"VOLVO V70","P3   /   2009",56,18,1.14f,5.1f,0x21c8b3},
    {"TOYOTA COROLLA","BOLT   /   JANEK",54,20,1.22f,5.9f,0xf3f6ff},
    {"CHILI GT","V6   /   TURBO",61,16,1.04f,4.7f,0xff3e58},
    {"HOT DOG BUS","XL   /   GASTRO",51,23,1.33f,6.1f,0xff6a28}
};
constexpr int paints[]={0xffc52a,0x13c6b3,0xfe4465,0x7d6ef5,0xeaf0ff,0x243650};
constexpr const char* tracks[]={"PORT LAGUNA","LOTNISKO DEL SOL","NEONOWA MILA","LITTLE SAINT JAMES","VICE CITY   /   MARINA"};
constexpr const char* events[]={"Zgubiony bagaż","Ostatni odlot","Nocna taryfa"};
constexpr const char* goals[]={"Zajmij miejsce na podium","Ukończ w pierwszej dwójce","Wygraj finał"};
constexpr const char* powers[]={"","NITRO","STADO GĘSI","IMMUNITET"};
struct Station {V p,dir,right; float bend;
    M pose(float lane=0,float h=0)const{return basis(right,cross3(right,dir),-dir,p+right*lane+up*h);}
};
enum Pickup{Box,Pad,Ramp,Cone,Paper,Stop};
constexpr float rampLength=14, rampHeight=1.35f, rampWidth=2.65f;
inline float rampY(float u){return rampHeight*u*u*(1.65f-.65f*u);}
inline float rampSlope(float u){return rampHeight/rampLength*u*(3.3f-1.95f*u);}
enum Page {Home,MapPage,Jobs,Options};
constexpr const char* stations[]={"Fala 21:37","Sama muzyka","Wyłączone"};
constexpr const char* jobs[]={"Papier na 21:37","Próba podwozia","Trzy krótkie","George Droid","Kurs bez paragonu","Diddy Oil Party","Epstein Files","Lot 2137"};
constexpr const char* tasks[]={"Zbierz 3 rolki w 60 sekund","Wyląduj po 2 skokach z ramp","Zatrąb przy 3 żółtych przystankach","Wywieź łup i unikaj czerwonych pasów","Dopłyń na wyspę i wygraj wyścig","Rozkręć imprezę i uratuj Jeffreya","Zabierz akta i wróć do Vice City","Przejmij odrzutowiec i zdobądź Astrę 7"};
constexpr const char* details[]={"Jan Paweł II w obiektywie","Licencja pilota zastępczego","Janek ma trzy kursy naraz","Napad na Bank Laguny","Wyspa Epsteina   /   Amfibia","DJ Hawking   /   Dwie misje","Lochy   /   Ucieczka","Vice City   /   Tron i kremówki"};
constexpr const int targets[]={3,2,3,1,1,2,3,4};
constexpr int dj=44, optionCount=9;
struct Settings {
    int level=1,sensitivity=1,station=0,done=0;
    bool rubber=true,stats=true,sync=true,mute=false,captions=true;
};
struct Gate {float s,x;Pickup kind;int taken=-1;};
struct Track {
    static constexpr int N=640;
    bool sea=false,reverse=false;
    Station nodes[N];float length=1,step=1,width=8;
    vector<Gate> gates;
    Station at(float s)const;
    void make(int id);
};
struct Bot {float s=0,x=0,v=0,stun=0,lean=0; int car=0,color=0;float rubber=0,push=0,air=0,vz=0,ramp=-1,rampLane=0,pitch=0;};
struct Spark {V p,v;float life;int color;};
struct Profile {int stage=0,car=0,paint=0,rim=0,map=0;float best[3]{};};
enum Mode {Garage,Brief,Race,Paused,Results};
struct Game : Settings {
    bool eco=false;
    Profile profile;
    Track road;Mode mode=Garage;
    bool story=true,dirty=false,exit=false,full=false;
    Page page=Home;
    int cursor=0,job=-1,progress=0,landings=0,contacts=0;
    float pitch=0,ramp=-1,rampLane=0,suspension=0,spring=0,cameraY=0,cameraYaw=0,push=0,skid=0;
    float nextDJ=0;
    bool flying=false,cockpit=false;
    bool flyover()const{return map==3&&count>3&&mode==Race;}
    bool inside()const{return !astra()&&!walking()&&cockpit&&!flyover()&&(mode==Race||mode==Paused)&&!held[11]&&!(chase()&&count>1.3f);}
    float rpm=850,load=0,shift=0,landing=0,pop=0,steerRate=0;
    float exhaustPulse()const{
        if(flying||ramp>=0||landing>0||pop<.19f)return 0;
        float age=.48f-pop;
        auto hit=[&](float t){return age<t?0.f:max(0.f,1-(age-t)*12);};
        float pulse=hit(0);
        if(profile.car==2)pulse+=.72f*hit(.102f)+.45f*hit(.191f);
        return pulse*array<float,4>{.81f,.42f,1.f,.68f}[profile.car];
    }
    int gear=1;
    void drivetrain(float dt,bool gas,bool brake);
    vector<int> playlist;
    array<int,size(speech)> played{};
    int serial=1;
    int route()const{return job==7?1:job>=4?3:job>=0?min(job,2):story?profile.stage:profile.map;}
    void click(float x,float y);
    void setting(int d);
    void chatter(initializer_list<int> ids,bool force=false);
    void broadcast();
    void credit();
    void drive(float dt);
    void rivals(float dt);
    void collide();
    bool sailing()const{return map==4||map==7;}
    bool astra()const{return map>=9&&map<=11;}
    static constexpr V rings[]={{-23,42,-370},{43,75,-620},{-39,58,-850},{0,76,-1110}};
    static constexpr V seals[]={{-6,0,3},{6,0,0},{-4,0,-4}};
    static constexpr int code[]={2,1,3,7};
    int ovens=1,stock=0,coins=0;
    float bake=0;
    void chapter(int id);
    void chapterTick(float dt);
    void chapterKey(int key);
    V chapterGoal()const;
    bool walking()const{return map==5||map==6||map==8;}
    bool intro()const{return map==5&&sceneTime<10;}
    float sceneTime=0,walkAngle=0,stride=0,spray=0,hidden=0;
    float viewHeading=0,viewTilt=0,gait=0;
    bool onFoot()const{return mode==Race&&(walking()||(map==9&&phase==0)||(map==10&&phase!=1)||(map==11&&phase!=2));}
    V forwardFoot()const{return V{sinf(viewHeading),0,-cosf(viewHeading)};}
    V rightFoot()const{return cross3(forwardFoot(),up);}
    void lookFoot(float dx,float dy){
        viewHeading=remainderf(viewHeading+dx,2*PiF);
        viewTilt=clamp(viewTilt+dy,-.19f,.60f);
    }
    V walkInput(float dt){
        lookFoot((held[37]-held[38])*dt*2.35f,0.f);
        return rightFoot()*float((held[2]||held[124])-(held[0]||held[123]))+
               forwardFoot()*float((held[13]||held[126])-(held[1]||held[125]));
    }
    void animateFoot(V previous,float dt){
        V d=foot-previous;
        float distance=simd_length(d);
        gait=approach(gait,distance>.0001f?1.f:0.f,dt*9);
        if(distance>.0001f){
            float delta=remainderf(atan2f(d.x,d.z)-walkAngle,2*PiF);
            walkAngle+=clamp(delta,-dt*15,dt*15);
            stride+=distance*(held[49]?1.95f:2.55f);
        }
    }
    V foot={},guest={},safeSpot={};
    struct AgentState {
        V pos={};
        float heading=0,alert=0,stun=0;
        bool chasing=false;
    };
    array<AgentState,3> agents{};
    float refill=0;
    void updateAgents(float dt);
    static constexpr float coverHalfWidth=1.85f,coverNear=.93f,coverFar=2.78f;
    static constexpr float hideTime=2.f,oilDelay=2.4f,oilRadius=2.85f;
    int collected=0;
    void enterScene(int id);
    void walk(float dt);
    V guard(int i)const;
    V objective()const;
    bool covered()const;
    static constexpr V spots[]={{-9,0,3},{7,0,1},{0,0,-5}};
    static constexpr V crates[]={{-6,0,3},{5,0,-2},{-5,0,-6}};
    int buoys=0;
    void sail(float dt);
    bool chase()const{return job==3;}
    float pursuer=-84,warning=0,attack=0,lane=0,blast=0,blastS=0;
    int hull=3,phase=0,strikes=0;
    void pursuit(float dt);
    void finish(bool success);
    bool held[256]{};
    int map=0,position=6,laps=2,item=0,talk=-1,previousLap=0,support=0;
    float t=0,time=0,count=0,s=0,x=0,v=0,yaw=0,slip=0,input=0,charge=0,boost=0,shield=0;
    float horn=0,air=0,vz=0,hit=0,radio=0,cool=0,toast=0,orbit=0,call=0,shake=0,jet=0;
    float fps=0,ms=0;
    bool won=false,newBest=false;
    string notice;
    vector<int> audio;
    array<Bot,5> bots;
    vector<Spark> sparks;
    mt19937 rng{2137};
    Game(){road.make(0);}
    int color()const{return profile.paint?paints[profile.paint-1]:cars[profile.car].color;}
    int lap()const{return min(laps,1+int(s/road.length));}
    void say(int i,bool force=false);
    void note(string str){notice=std::move(str);toast=1.45f;}
    bool finale()const{return mode==Results&&map==11&&dub>=15;}
    int dub=-1,dubEnd=-1;
    void playChapterLines(int end){
        dubEnd=end;
        if(!radio&&dub<dubEnd){
            radio=chapterLines[++dub].duration;
            sound(chapterAudio+dub);
        }
    }
    void sound(int i){audio.push_back(i);}
    void key(int k);void start(bool brief,bool landed=false);void tick(float dt);
    void garage(){mode=Garage;page=Home;radio=cool=0;talk=-1;sound(99);v=0;charge=0;}
    void pause(){if(mode==Race)mode=Paused;fill(begin(held),end(held),false);}
    void honk(bool flock);
    void burst(int color,int amount);
};
enum FX{Loot=80,Honk,Turbo,Crash,CountdownBeep,Jet,Win,Click,Reactor,Boom,Alarm,Slide,Sunset,Night,Disco,Squirt,Files,Surf};
