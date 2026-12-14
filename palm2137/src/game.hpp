#pragma once
#include <simd/simd.h>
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
inline M turn(float a,V axis=up){return simd_matrix4x4(simd_quaternion(a,axis));}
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
constexpr const char* tracks[]={"PORT LAGUNA","LOTNISKO DEL SOL","NEONOWA MILA"};
constexpr const char* events[]={"Zgubiony bagaż","Ostatni odlot","Nocna taryfa"};
constexpr const char* goals[]={"Zajmij miejsce na podium","Ukończ w pierwszej dwójce","Wygraj finał"};
constexpr const char* powers[]={"","NITRO","STADO GĘSI","IMMUNITET"};
struct Station {V p,dir,right; float bend;
    M pose(float lane=0,float h=0)const{return basis(right,cross3(right,dir),-dir,p+right*lane+up*h);}
};
enum Pickup{Box,Pad,Ramp,Cone};
struct Gate {float s,x;Pickup kind;int taken=-1;};
struct Track {
    static constexpr int N=640;
    Station nodes[N];float length=1,step=1,width=8;
    vector<Gate> gates;
    Station at(float s)const;
    void make(int id);
};
struct Bot {float s=0,x=0,v=0,stun=0,lean=0; int car=0,color=0;};
struct Spark {V p,v;float life;int color;};
struct Profile {int stage=0,car=0,paint=0,rim=0,map=0;float best[3]{};};
enum Mode {Garage,Brief,Race,Paused,Results};
struct Game {
    Profile profile;
    Track road;Mode mode=Garage;
    bool story=true,stats=true,sync=true,mute=false,dirty=false,exit=false,full=false;
    bool held[256]{};
    int map=0,position=6,laps=2,item=0,talk=-1,previousLap=0,support=0;
    float t=0,time=0,count=0,s=0,x=0,v=0,yaw=0,slip=0,input=0,charge=0,boost=0,shield=0;
    float horn=0,air=0,vz=0,hit=0,radio=0,cool=0,toast=0,orbit=0,call=0,shake=0,jet=0;
    float fps=0,ms=0;
    bool won=false,newBest=false,banter=false,reply=false;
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
    void sound(int i){audio.push_back(i);}
    void key(int k);void start(bool brief);void tick(float dt);
    void garage(){mode=Garage;radio=cool=0;talk=-1;sound(99);v=0;charge=0;}
    void pause(){if(mode==Race)mode=Paused;fill(begin(held),end(held),false);}
    void honk(bool flock);
    void burst(int color,int amount);
};
enum FX{Loot=20,Honk,Turbo,Crash,Beep,Jet,Win,Click};
