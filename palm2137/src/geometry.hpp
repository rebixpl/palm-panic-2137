#pragma once
#include "game.hpp"
struct Vertex {float x,y,z,nx,ny,nz;unsigned color,kind;};
static_assert(sizeof(Vertex)==32);
struct Mesh {
    vector<Vertex> data;
    void tri(V a,V b,V c,int col,int kind=0){
        V d=cross3(b-a,c-a);if(simd_length_squared(d)<1e-12f)return;V n=norm(d);
        for(V v:{a,b,c})data.push_back({v.x,v.y,v.z,n.x,n.y,n.z,unsigned(col),unsigned(kind)});
    }
    void quad(V a,V b,V c,V d,int color,int kind=0){tri(a,b,c,color,kind);tri(c,d,a,color,kind);}
    void box(V p,V size,int color,int mat=0,M m=matrix_identity_float4x4);
    void pole(V a,V b,float radius,int color,int mat=0,int sides=7);
    void palm(V pos,float height,float angle);
    void tower(V pos,float h,float w,int color,int seed);
    void district(int map);
    void scenery(const Game& g,int map);
};
inline V point(M m,V p){return simd_mul(m,vec(p,1)).xyz;}
inline M mul(M a,M b){return simd_mul(a,b);}
enum Model {Wagon,Taxi,Sport,Bus,Wheel,World,Crate,Jetliner,Shard,Torus,Shade,Needle,Roll,Ferris,Mech,Arm,Leg,Fire,Block,Bank,Exhibit,Bridge,
    Hotel,Marlin,Flamingo,Control,Hangar,Cinema,Spire,Coconut,Island,Pontoon,Dancer,Host,Agent,Fox,MC,Patrol,Stride,Oil,Club,Sam,Papa,Jumbo,Deck,Cabin,Gear,
    Dash0,Dash1,Dash2,Dash3,Steer0,Steer1,Steer2,Steer3,Count};
Mesh prop(Model which,const string& assetRoot="assets");
struct Draw{Model model;M pose;int color=0;int rim=0;};
struct Scene {
    vector<Draw> list;
    V eye,aim,mirrorEye,mirrorAim;float lens;
    void chapter(const Game& g);
    void party(const Game& g);
    void city(const Game& g);
    void interior(const Game& g,M car);
    void car(int id,int color,M m,float dist,float steer,int rim);
    void compose(const Game& g); void chaseScene(const Game& g);
};
Mesh extraProp(Model id);
