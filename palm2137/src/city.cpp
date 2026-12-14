#include "geometry.hpp"

void Scene::city(const Game& g){
    auto& track=g.road;
    // Keep architecture vertical even on the elevated, undulating stretches.
    auto place=[&](Model id,float s,float lane,float height,float angle,float size=1.f){
        auto a=track.at(s);
        V p=a.p+a.right*lane;
        if(simd_length_squared(p-track.at(g.s).p)>310.f*310.f)return;
        p.y=height;
        auto transform=basis(a.right,up,cross3(a.right,up),p);
        list.push_back({id,mul(transform,mul(turn(angle),scale(V{size,size,size})))});
    };
    if(g.map>=3){
        list.push_back({Island,matrix_identity_float4x4});
        if(g.sailing()){
            place(Hotel,14,-30,1,1.25f);
            for(int j=0;j<10;j++)place(j%3?Marlin:Flamingo,100+53*j,j%2?-32:31,.17f,j*.78f,1.25f);
        }else for(int i=0;i<Track::N;i+=12)
            place(Coconut,i*track.step,i%24?11:-11,track.nodes[i].p.y-3,i,1.45f);
        return;
    }
    if(g.map==0||g.map==2){
        for(int j=0;j<26;j++){
            float d=j%2?1.f:-1.f;
            float s=wrap(j*track.length/26+g.t*d*16,track.length);
            float gap=remainderf(s-g.s,track.length);
            if(gap< -38||gap>147)continue;
            M pose=track.at(s).pose(17+d*1.86f,-1.62f);
            car(j%4,paints[j%6],mul(pose,turn(d>0?0:PiF)),16*g.t,0,0);
        }
    }
    if(g.map==0){
        for(int i:{44,182,353,418,508,592}){
            float d=i==182||i==418?1.f:-1.f;
            place(Hotel,i*track.step,(d>0?30:22)*d,track.nodes[i].p.y-1.6f,-d*1.14f,.92f);
        }
        for(int i:{34,59,311,457}){
            float side=i==59?-1:1;
            place(Flamingo,i*track.step,side*19.8f,.17f+.21f*sinf(g.t*1.7f+i),-.8f*side,1.08f);
        }
        for(int j=0;j<15;j++){
            float s=(j+.37f)*track.length/15;
            place(Marlin,s,j%2?34:42,.19f+.23f*sinf(g.t*1.23f+j),.76f*j+.035f*sinf(g.t),1);
        }
    }else if(g.map==1){
        for(float s:{55.f,95.f,143.f,354.f,735.f,1100.f,1310.f})
            place(Hangar,s,26,1,-1.23f);
        place(Control,125,-29,1,0);
        place(Control,921,32,1,0,1.26f);
    }else{
        for(int i:{39,105,182,240,337,420,505,581}){
            float side=i%2?1.f:-1.f;
            if(!g.chase())place(Cinema,i*track.step,side*(side>0?32.f:22.2f),track.nodes[i].p.y-1.36f,-side*1.14f);
            place(Spire,i*track.step,-side*(side<0?32.f:26.7f),track.nodes[i].p.y-4,.24f,1.f);
        }
    }
    if(g.map!=1)for(int i=6;i<Track::N;i+=16){
        float side=i%32==6?-1.f:1.f;
        if(g.map==0&&side<0&&i>=120&&i<300)continue;
        place(Coconut,i*track.step,side*11.74f,track.nodes[i].p.y-.41f,i*.43f,.93f+.13f*sinf(i));
    }
}

void Scene::interior(const Game& g,M carPose){
    int id=g.profile.car;
    constexpr float heights[]={1.27f,1.14f,1.038f,1.61f};
    // The cockpit shares the car's pose. Dampen roll and suspension at eye
    // level so that the horizon remains legible over ramps and kerbs.
    M cabin=mul(carPose,turn(-.032f*g.input,V{0,0,1}));
    cabin=mul(cabin,trans(V{-.39f,heights[id]+g.suspension*.26f,-.35f}));
    eye=point(cabin,V{});
    aim=point(cabin,V{0,-.136,-1});
    lens=70+smooth(g.boost*2)*2;
    mirrorEye=point(cabin,V{.39,.025,2.77});
    mirrorAim=point(cabin,V{.39,-.07,3.77});
    list.push_back({Model(Dash0+id),cabin,g.color()});
    auto attach=[&](Model part,V pos,float rotation){
        list.push_back({part,mul(cabin,mul(trans(pos),turn(rotation,V{0,0,1})))});
    };
    attach(Model(Steer0+id),V{0,-.344,-.483},-g.input*1.08f);
    attach(Needle,V{-.103,-.296,-.587},(1-2*min(1.f,g.rpm/(id==2?8000:6000)))*2.0944f);
    attach(Needle,V{.103,-.296,-.587},(1-2*min(1.f,g.v*3.6f/300))*2.0944f);
}
