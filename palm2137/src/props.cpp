#include "geometry.hpp"

namespace {
constexpr int ink=0x14162e,steel=0x94a9c5,red=0xff162b,cyan=0x29ffe0,gold=0xffad33;
void ellipsoid(Mesh& m,V p,V radius,int c,int k=0,int n=16){
    auto pt=[&](float i,float j){
        float a=tau*i/n,b=PiF*(j/(n/2)-.5f);
        return p+radius*V{cosf(a)*cosf(b),sinf(b),sinf(a)*cosf(b)};
    };
    for(int i=0;i<n;i++)for(int j=0;j<n/2;j++)m.quad(pt(i,j),pt(i+1,j),pt(i+1,j+1),pt(i,j+1),c,k);
}
void ring(Mesh& m,V p,float r,float w,int c,int k=0,int n=24){
    auto pt=[&](float i){return p+V{cosf(tau*i/n)*r,sinf(tau*i/n)*r,0};};
    for(int i=0;i<n;i++)m.pole(pt(i),pt(i+1),w,c,k,7);
}
}
Mesh extraProp(Model id){
    Mesh m;
    if(id==Jump){
        auto at=[](float x,float u){return V{x,rampY(u),rampLength*(.5f-u)};};
        for(int i=0;i<20;i++){
            float a=i*.05f,b=a+.05f;
            m.quad(at(-2,a),at(2,a),at(2,b),at(-2,b),i%4?0xbb2049:0xe83168);
            for(float q:{-2.f,2.f}){
                m.quad(at(q,a),at(q,b),at(q,b)*V{1,0,1},at(q,a)*V{1,0,1},ink);
                m.pole(at(q,a),at(q,b),.046,gold,2);
            }
        }
        m.box(V{0,rampHeight*.5f,-5},V{4,rampHeight,.05},ink);
        for(float u:{.14f,.38f,.62f,.86f})for(float q:{-1.f,1.f})
            m.quad(at(q*1.6f,u-.04f)+up*.03f,at(0,u+.04f)+up*.03f,at(0,u+.09f)+up*.03f,at(q*1.6f,u+.01f)+up*.03f,0xffdd52,2);
    }else if(id==Roll){
        m.pole(V{0,0,-.7},V{0,0,.7},.68,0xfff7df,0,28);
        for(float d:{-.7f,.7f}){
            ring(m,V{0,0,d},.422,.26,0xfff7df);
            ring(m,V{0,0,d},.176,.04,0xb16d36);
        }
        m.box(V{.67,-.51,0},V{.043,1.05,1.39},0xfff7df);
        ring(m,V{},1.13,.052,gold,2);
    }else if(id==Ferris){
        for(float z:{-.95f,.95f}){
            ring(m,V{0,0,z},15,.13,cyan,2,48);
            ring(m,V{0,0,z},13.8,.12,0xff2e86,2,48);
        }
        for(int i=0;i<20;i++){
            V p={15*cosf(tau*i/20),15*sinf(tau*i/20),0};
            m.pole(V{},p,.091,0xf1bd93);ellipsoid(m,p,V{1,1,1.55},i%2?gold:0xff376d,2,8);
        }
        ellipsoid(m,V{},V{2.3,2.3,1.5},gold,2);
    }else if(id==Mech){
        // Armoured chest, luminous reactor and heavy linked chain.
        ellipsoid(m,V{0,1,0},V{5.7,4.7,3.8},ink,3);
        m.box(V{0,-2.8,0},V{6.5,2.6,4.3},0x363857,3);
        for(float d:{-1.f,1.f}){
            M tilt=turn(d*.23f,V{0,0,1});
            m.box(V{d*3.4f,2,2.4},V{3.9,3.6,2},steel,3,tilt);
            for(int j=0;j<4;j++)m.box(V{d*3.3f,1.5f+j*.52f,3.47},V{2.1,.22,.21},ink,0,tilt);
            m.box(V{d*4.4f,4.4,-1.7},V{1.8,5.1,2.3},steel,3);
            m.box(V{d*4.4f,7,-1.7},V{1.63,.32,2.1},red,2);
        }
        for(int j=0;j<=22;j++){
            float u=(j-11)/11.f;
            ring(m,V{u*4.91f,-1.3f+u*u*5.8f,3.89f-abs(u)*.53f},.39f,.128f,gold,j%2?2:0,10);
        }
        ring(m,V{0,1.47,3.87},2.07,.38,ink);
        ring(m,V{0,1.47,4.1},1.85,.13,cyan,2);
        ellipsoid(m,V{0,1.47,3.94},V{1.45,1.45,.78},0x00ffad,2);
        m.pole(V{0,4,0},V{0,7,0},1.8,steel,3,16);
        // Asymmetric faceplate, single red optic and segmented jaw.
        ellipsoid(m,V{0,7.66,.57},V{3.26,3.48,2.95},steel,3,24);
        m.box(V{0,6.51,2.56},V{4.45,3.31,1.61},ink);
        m.box(V{-.93,8.33,3},V{3.39,1.53,1.28},0x394263,3,turn(.12f,V{0,0,1}));
        m.box(V{-.97,7.92,3.7},V{2.22,.33,.15},cyan,2,turn(.12f,V{0,0,1}));
        for(float d:{-1.f,1.f}){
            ellipsoid(m,V{3.1f*d,7.51,.59},V{.67,1.35,1.36},ink);
            m.box(V{2.15f*d,6.35,2.94},V{.63,2.63,1.22},steel,3);
        }
        for(int j=0;j<4;j++)m.box(V{0,5.04f+j*.39f,3.43},V{3.47,.24,.34},steel,3);
        for(V p:{V{1.21,8.13,3.75},V{0,9.98,2.54}}){
            float r=p.x?1.15f:.65f;
            ellipsoid(m,p,V{r,r,r*.49f},ink);
            ring(m,p+V{0,0,.32},r*.81,.14f,red,2);
            ellipsoid(m,p+V{0,0,.55},V{.53,.53,.26}*r,red,2);
        }
    }else if(id==Arm||id==Leg){
        bool arm=id==Arm;
        ellipsoid(m,V{},V{2.74,2.51,2.56},steel,3);
        m.pole(V{},V{0,-7,0},1.44,ink,3,12);
        for(int j=0;j<5;j++)m.pole(V{0,-2.5f-j*.58f,0},V{0,-2.79f-j*.58f,0},1.58,j==2?red:steel,j==2?2:3,12);
        m.box(V{0,-7.2,.54},V{3.58,4.15,3.77},0x596887,3);
        m.box(V{0,-6.7,2.47},V{2.43,.44,.17},arm?red:cyan,2);
        m.box(V{0,-9.6,1},V{3.95,2.15,5.1},ink);
        for(int i=0;i<4;i++)m.box(V{float(i)-1.5f,-9.5,3.4},V{.84,1.51,1.37},steel,3);
    }else if(id==Fire){
        ellipsoid(m,V{},V{1,1,1},0xff5616,11,10);
        ellipsoid(m,V{.2,-.18,.34},V{.74,.78,.85},0xffcc34,11,10);
    }else if(id==Block){
        m.box(V{0,11,0},V{9,36,9},0x4c4875,7);
        for(int j=0;j<5;j++)m.box(V{0,5.f*j+7,0},V{9.1,.21,9.1},j%2?cyan:0xf63994,2);
        m.box(V{0,29,0},V{7,4,7},ink,7);
    }else if(id==Exhibit){
        for(float d:{-1.f,1.f}){
            m.box(V{d*8.74f,4,0},V{.41,8,.35},gold,2);
            m.box(V{d*9,8,0},V{1,5,.24},0xf8f1df);
            m.box(V{d*10,8,0},V{1,5,.24},0xffbd19);
        }
        m.box(V{0,8,0},V{17.2,3.8,.56},ink);
        for(float y:{6.11f,9.89f})m.box(V{0,y,.31},V{17.2,.12,.17},gold,2);
        // Amber dot-matrix entrance sign for the exhibition.
        const int rows[][7]={
            {7,2,2,2,2,18,12},{14,17,17,31,17,17,17},{17,25,25,21,19,19,17},{},
            {30,17,17,30,16,16,16},{14,17,17,31,17,17,17},{17,17,17,21,21,21,10},
            {31,16,16,30,16,16,31},{16,16,20,24,16,16,31},{},{14,4,4,4,4,4,14},{14,4,4,4,4,4,14},
            {},{14,17,1,2,4,8,31},{4,12,4,4,4,4,14},{0,4,4,0,4,4,0},{30,1,1,14,1,1,30},{31,1,2,4,8,8,8}};
        for(int i=0;i<18;i++)for(int j=0;j<7;j++)for(int k=0;k<5;k++)if(rows[i][j]&(16>>k))
            m.box(V{(i*6+k-53)*.15f,8.05f+(3-j)*.29f,.33},V{.133,.26,.12},i>12?gold:0xfff9ea,2);
    }else if(id==Bridge){
        for(float side:{-1.f,1.f}){
            m.box(V{side*8.6f,12,0},V{1.15,27,1.3},0x408fa1,3);
            m.box(V{side*8.6f,25.5,0},V{1.24,.52,1.4},red,2);
            for(float q:{-1.f,1.f})for(int i=1;i<=5;i++)
                m.pole(V{side*8.62f,23,0},V{side*10,0,q*i*5.2f},.074,cyan,2);
        }
        m.box(V{0,17,0},V{17.2,1.28,1.5},steel,3);
        m.box(V{0,16.3,0},V{17.2,.19,1.6},cyan,2);
    }else if(id==Bank){
        m.box(V{0,4,-4},V{29,24,10},0x6d6594,7);
        for(int i=-3;i<=3;i++){
            V p={i*4.f,0,2};
            m.pole(p,p+up*12,.79,0xdbbc8b,0,12);
            for(float h:{1.f,11.f})m.box(p+up*h,V{2.27,.64,2.27},gold,2);
        }
        m.box(V{0,12,2},V{30,1,4},0xe7d6bf);
        m.tri(V{-15,12,4},V{15,12,4},V{0,18,4},0x532c5b);
        for(float d:{-1.f,1.f})m.pole(V{d*15,12,4},V{0,18,4},.2,gold,2);
        ring(m,V{0,14.4,4.2},1.38,.22,gold,2);
    }
    return m;
}
void Scene::chaseScene(const Game& g){
    auto& track=g.road;
    auto upright=[&](float s,float x,float h){
        Station a=track.at(s);
        return basis(a.right,up,cross3(a.right,up),a.p+a.right*x+up*h);
    };
    bool intro=g.mode==Brief||g.count>1.3f;
    if(intro){
        auto a=track.at(g.s);
        eye=a.p+a.dir*13.8f+a.right*2.9f+up*4.4f;
        aim=a.p-a.dir*6+a.right*5+up*8.6f;lens=65;
    }
    float step=sinf(g.t*5.f);
    float side=g.strikes%2?-1:1;
    float leap=g.warning>0?1:g.blast>0?smooth(g.blast/.84f):smooth((1.45f-g.attack)/1.45f);
    if(g.blast>0)side=-side;
    float behind=g.pursuer;
    float at=intro?-23:behind+(g.s+36-behind)*leap;
    float offset=intro?-9:side*(9.6f+4*sinf(leap*PiF));
    M torso=mul(upright(at,offset,13.8f+abs(step)*.95f+12*sinf(leap*PiF)),turn(intro?PiF-.42f:side*(PiF-2.85f*leap)));
    if(!intro)torso=mul(torso,scale(V{.86,.86,.86}));
    list.push_back({Mech,torso});
    if(g.warning>0){
        float f=1-smooth(g.warning/.52f);
        V core=point(torso,V{0,1.47,5});
        V target=point(track.at(g.s).pose(g.lane),V{0,.4,0});
        for(int j=0;j<7;j++){
            float u=max(0.f,f-.022f*j),rad=(1.03f-.11f*j)*(1+.14f*sinf(g.t*30));
            V orb=core+(target-core)*u+up*(6*u*(1-u));
            list.push_back({Fire,mul(trans(orb),scale(V{rad,rad,rad}))});
        }
    }
    if(g.s>track.length-220)for(float d:{-73.f,-15.f})list.push_back({Bridge,track.at(track.length+d).pose()});
    for(float d:{-1.f,1.f}){
        float swing=d*step*.58f;
        float slam=leap>.91f&&side*d<0?1.64f*smooth(g.warning/.6f):0;
        M arm=mul(trans(V{6.42f*d,3,0}),mul(turn(.22f*d,V{0,0,1}),turn(swing-slam,V{1,0,0})));
        list.push_back({Arm,mul(torso,arm)});
        list.push_back({Leg,mul(torso,mul(trans(V{2.25f*d,-3,0}),turn(-swing,V{1,0,0})))});
    }
    if(g.warning>0){
        for(int i=-1;i<17;i++){
            auto a=track.at(g.s+i*3);
            float pulse=.5f+.5f*sinf(g.t*21.f);
            list.push_back({Shard,mul(a.pose(g.lane,.09f),scale(V{6.3,.049,1.44f+pulse})),i%2?0xb5173a:0xff2e33});
        }
    }
    auto explode=[&](V origin,float age){
        if(age<0||age>1.62f)return;
        for(int i=0;i<24;i++){
            float a=i*2.4f,life=age*(.65f+.03f*(i%9));
            float r=(1+2.55f*sinf(min(life*3,1.6f)))*max(0.f,1-life);
            if(r<=0)continue;
            V p=origin+V{cosf(a)*life*10,life*(i%7+1)*3,sinf(a)*life*13};
            list.push_back({Fire,mul(trans(p),scale(V{r,r,r}))});
        }
    };
    if(g.blast>0){
        V p=track.at(g.blastS).p+track.at(g.blastS).right*g.lane;
        explode(p,1.38f-g.blast);
        explode(p+track.at(g.blastS).dir*21+track.at(g.blastS).right*(side*12-g.lane),1.38f-g.blast);
    }
    M bank=mul(upright(-9,21,-g.time*4),turn(-PiF*.5f));
    if(g.s<90)list.push_back({Bank,bank});
    if(g.count<=0)explode(point(bank,V{0,9,6}),g.time);
    // Street blocks collapse in a wave following the pursuit.
    for(int i=0;i<50;i++){
        float f=i*track.length/50.f;
        if(f>track.length-100||f-g.s< -65||f-g.s>222)continue;
        float d=i%2?-1:1;
        float age=(g.s+29-f)/36.f;
        float fall=smooth(age/1.94f);
        if(fall>=1)continue;
        M base=upright(f,d*18,-fall*22);
        list.push_back({Block,mul(base,turn(-d*fall*.83f,V{0,0,1}))});
        if(g.time>0&&i%3==0)explode(point(base,V{-d*4,7,0}),age);
    }
}
