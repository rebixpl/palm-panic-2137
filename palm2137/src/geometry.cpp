#include "geometry.hpp"
#include <fstream>
#include <stdexcept>
constexpr int pink=0xff347e,ice=0x5fffea,gold=0xffc040,navy=0x22263b;
void Mesh::box(V center,V size,int color,int mat,M m){
    V p[8];for(int i=0;i<8;i++)p[i]=point(m,center+size*V{i&1?.5f:-.5f,i&2?.5f:-.5f,i&4?.5f:-.5f});
    for(auto f:{0x0132,0x4675,0x0264,0x1573,0x0451,0x2376})
        quad(p[f>>12],p[(f>>8)&15],p[(f>>4)&15],p[f&15],color,mat);
}
void Mesh::pole(V a,V b,float r,int c,int k,int sides){
    V ax=norm(b-a),u=norm(cross3(ax,abs(ax.y)>.9f?V{1,0,0}:up))*r,v=cross3(ax,u);
    V old=u;
    for(int i=1;i<=sides;i++){
        float f=tau*i/sides;V d=cosf(f)*u+sinf(f)*v;
        quad(a+old,a+d,b+d,b+old,c,k);old=d;
    }
}
void Mesh::palm(V p,float h,float t){
    V top=p+V{cosf(t)*.12f,1,sinf(t)*.12f}*h;
    for(int k=0;k<8;k++){
        float f=k*.125f;
        V a=p+(top-p)*f,b=p+(top-p)*(f+.125f);
        pole(a,b,h*(.021f-.008f*f),k%2?0x765844:0x896e53);
    }
    for(int i=0;i<15;i++){
        float a=t+2.4f*i;
        V d=V{cosf(a),0,sinf(a)}*(h*(.32f+.043f*(i%3)));
        V side=cross3(d,up)*.148f;
        auto spine=[&](float f){
            return top+d*f+up*h*(f*(.36f+.084f*(i%5))-.59f*f*f);
        };
        for(int j=0;j<20;j++){
            float f=j*.05f;
            V root=spine(f),end=spine(f+.05f);
            V width=side*(.13f+.9f*sinf(PiF*(f+.025f)));
            for(float q:{1.f,-1.f}){
                float v=sinf(i*13+j*7+q);
                V tip=root+(width*q+d*(.05f+.13f*f)-up*h*(.024f+.034f*f))*(.93f+.13f*v);
                int green=i%5<2?0x306842:v>.45f?0x63833b:0x259c60;
                quad(root,end,tip+d*.019f,tip,green);
            }
        }
    }
}
void Mesh::tower(V pos,float h,float w,int c,int seed){
    box(pos+up*h*.5f,V{w,h,w*.82f},c,7);
    box(pos+up*(h+1),V{w*.73f,2,w*.68f},navy);
    // Parapets, maintenance sheds, rooftop chillers and recessed service floors.
    int neon=seed%3?0x4fe8ff:0xff377b;
    int stone=seed%2?0xa9a6a0:0xc2bdb2;
    box(pos+up*h,V{w+.26f,.39f,w*.82f+.26f},stone);
    for(int i=0;i<3;i++){
        V hvac=pos+V{(i-1)*w*.19f,h+2.42f,w*.11f};
        box(hvac,V{w*.14f,.87f,w*.18f},0x9a9b97);
        box(hvac+up*.45f,V{w*.11f,.05f,w*.14f},0x364044);
    }
    for(float level=11.2f;level<h-3;level+=13.2f)
        box(pos+up*level,V{w+.28f,.22f,w*.82f+.28f},stone);
    for(float d:{-1.f,1.f}){
        for(float end:{-1.f,1.f})
            box(pos+V{d*(w*.5f-.12f),h*.5f,end*w*.41f},V{.32f,h,.36f},stone);
        if(h>30&&seed%3==0)
            box(pos+V{0,h*.5f,d*w*.411f},V{w*.12f,h,.57f},0x65727b);
    }
    box(pos+up*(h-.78f),V{w+.16f,.31f,w*.82f+.15f},neon,2);
    if(seed%4==0){
        pole(pos+up*h,pos+up*(h+8),.13f,0x263552);
        box(pos+up*(h+8),V{.44,.52,.44},pink,2);
    }
    if(seed%3==1)for(float side:{-1.f,1.f})
        box(pos+V{side*(w*.5f-.5f),h*.5f,w*.414f},V{.18f,h,.17f},neon,2);
}
void Mesh::scenery(const Game& g,int map){
    data.clear(); bool garage=map<0;
    mt19937 gen(2137+map);
    auto rand=[&](){return float(gen()%10000)/10000;};
    quad(V{-1300,0,-1300},V{-1300,0,1300},V{1300,0,1300},V{1300,0,-1300},0x165876,6);
    if(map>=9){district(map);return;}
    if(map>=5&&map!=7){
        if(map==5){
            V stage={-311,6,194};
            for(float y:{6.75f,7.23f})pole(stage+V{-10,y,-8.7},stage+V{10,y,-8.7},.075,navy);
            for(int j=-10;j<10;j++)
                pole(stage+V{float(j),j%2?6.75f:7.23f,-8.7},stage+V{j+1.f,j%2?7.23f:6.75f,-8.7},.043,0x8995ac,3);
            for(float d:{-1.f,1.f}){
                pole(stage+V{10*d,0,-8.7},stage+V{10*d,7.25,-8.7},.12,navy);
                for(float x:{3.f,7.f}){
                    V p=stage+V{d*x,6.4,-8.7};
                    box(p+up*.21f,V{.62,.49,.59},navy);
                    box(p,V{.51,.18,.55},(d<0)==(x==7)?ice:pink,2);
                }
                for(int j=-4;j<=4;j++){
                    V p=stage+V{d*11.62f,.05,j*2.f};
                    box(p,V{.17,.08,1.84},j%2?pink:ice,2);
                    for(int k=0;k<6;k++)
                        box(p+V{d*.35f,.2f+k*.32f,0},V{.11,.15,1.65f-.22f*k},k%2?navy:0x394776);
                }
            }
            return;
        }
        box(V{0,.65,0},V{28,.7,24},map==8?0x344362:0x493847,8);
        if(map==6){
            box(V{0,.32,0},V{85,.79,78},0x141221);
            box(V{0,4,-11},V{72,10,1.5},0x20172e);
            for(float d:{-1.f,1.f}){
                box(V{d*15,2,0},V{5,4,36},0x24172e);
                for(float x:{3.5f,8.f})for(int j=0;j<17;j++){
                    float a=PiF*j/16,b=PiF*(j+1)/16;
                    pole(V{d*x+1.94f*cosf(a),3+1.94f*sinf(a),-9.17},
                         V{d*x+1.94f*cosf(b),3+1.94f*sinf(b),-9.17},.22,0x9d7157);
                }
            }
            for(int i=-11;i<12;i++){
                box(V{float(i),1.004,0},V{.028,.01,21},navy);
                box(V{0,1.004,float(i)},V{25,.01,.028},navy);
            }
            for(int i=-13;i<=13;i+=2){
                for(int j=0;j<7;j++)box(V{float(i)+.35f*(j%2),1.4f+j*.78f,-10},V{1.96,.736,.64},j%2?0x675770:0x584961);
                if(i%4==1){
                    pole(V{float(i),1,-9},V{float(i),7,-9},.36,navy);
                    box(V{float(i),4,-8.56},V{.18,1,.18},gold,2);
                }
            }
            for(float d:{-12.f,12.f})for(int j=-9;j<11;j++){
                box(V{d,2.1f,float(j)},V{.46,2.2,.96},0x513854);
                pole(V{d,3,float(j)},V{d,5,float(j)},.051,navy);
            }
            for(float d:{-1.f,1.f}){
                for(float x:{3.5f,8.f}){
                    for(float side:{-1.f,1.f}){
                        V foot={d*x+side*1.94f,1,-9.17};
                        pole(foot,foot+up*2,.22,0x9d7157);
                        box(foot+up*.21f,V{.7,.42,.71},0x73524a);
                    }
                    for(int j=-4;j<=4;j++){
                        float offset=j*.39f;
                        V base={d*x+offset,1,-9.31};
                        pole(base,base+up*(2+sqrtf(3.76f-offset*offset)),.048,navy);
                    }
                    box(V{d*x,1.06,-9},V{3.8,.1,.22},0xff842d,2);
                }
                for(int j=0;j<4;j++){
                    V sconce={d*11.73f,3.8f,-7+4.f*j};
                    for(float y:{-.47f,.47f})box(sconce+up*y,V{.45,.13,.46},0x95623c);
                    for(float z:{-.17f,.17f})pole(sconce+V{-.17,-.46,z},sconce+V{-.17,.46,z},.026,navy);
                }
            }
            for(int i=-4;i<=4;i++)box(V{i*.25f,3.2,-9.41},V{.14,4.4,.15},navy);
        }else{
            for(int i=0;i<80;i++){
                V p={rand()*320-160,0,-80-rand()*95};
                tower(p,16+rand()*74,7+rand()*11,0x453262,i);
            }
            box(V{0,6,-46},V{220,1,7},0x473864);
            box(V{0,6.6,-42.5},V{220,.17,.22},pink,2);
            for(int i=-9;i<=9;i++){
                box(V{i*10.f,3,-46},V{1,6,2},navy);
                pole(V{i*10.f,6,-43},V{i*10.f,9,-43},.11,navy);
                box(V{i*10.f,9,-43},V{.46,.22,.46},gold,2);
            }
            for(float d:{-1.f,1.f}){
                for(int j=-9;j<11;j+=6)palm(V{d*13.4f,1,float(j)},7,j);
                for(int j=-6;j<=6;j+=6){
                    V lamp={d*11.73f,5.7f,float(j)};
                    pole(lamp+V{d*1.1f,-4.7,0},lamp+V{d*1.1f,0,0},.081,navy);
                    pole(lamp,lamp+V{d*1.1f,0,0},.071,navy);
                    box(lamp,V{1.08,.22,.59},navy);
                    box(lamp-up*.12f,V{.91,.067,.48},d<0?ice:gold,2);
                }
                for(int j=-11;j<=11;j++){
                    V p={d*11.38f,1.016f,float(j)};
                    box(p,V{.16,.024,.82},0xffb534);
                    box(p+V{d*.99f,0,0},V{.52,.025,.75},j%2?0x171b28:0xd9a03b);
                    if(j%3==0)pole(p+V{d*2.4f,0,0},p+V{d*2.4f,.91,0},.122,0x677284);
                }
                for(int j=0;j<3;j++){
                    V p={d*(17+3.1f*j),1.35,-14.f-4*j};
                    box(p-up*.93f,V{7,1,16},0x433d48);
                    for(int k=0;k<=j;k++){
                        V q=p+up*(.96f+k*2.52f);
                        int c=(j+k)%2?0xbc4836:0x27758a;
                        box(q,V{2.8,2.46,7},c);
                        for(int l=-10;l<=10;l++)box(q+V{-d*1.41f,0,l*.32f},V{.12,2.32,.097},c);
                        for(float side:{-1.f,1.f})box(q+V{side*.63f,0,3.54},V{.058,2.41,.05},0xa2b4ba,3);
                    }
                }
            }
        }
        for(auto p:Game::crates){
            box(p+up*1.76f,V{2.8,1.52,1.36},map==6?0x82412e:0x945d3d);
            for(float side:{-1.f,1.f}){
                for(int j=-2;j<=2;j++)box(p+V{0,1.76f+.24f*j,.685f*side},V{2.52,.022,.02},0x461e19);
                for(float x:{-1.f,1.f}){
                    pole(p+V{x*1.08f,1.22f,side*.702f},p+V{-x*1.08f,2.32f,side*.702f},.057,0xb98953,0,5);
                    for(float y:{1.15f,2.39f})box(p+V{x*1.24f,y,side*.74f},V{.1,.09,.04},0xaebbca,3);
                }
            }
            for(float x:{-1.24f,1.24f})box(p+V{x,1.76,0},V{.18,1.59,1.42},navy);
            for(float y:{1.15f,2.39f})box(p+up*y,V{2.85,.13,1.45},0xb48852);
        }
        return;
    }
    if(map==4||map==7){
        Track channel;channel.make(4);
        for(int i=0;i<74;i++){
            V p={-342+(i%2?1:-1)*(26+rand()*152),0,843+rand()*161};
            box(p,V{26,2,26},navy);
            tower(p,14+rand()*75,10+rand()*12,i%3?0x635581:0x3381a5,i);
        }
        for(int i=-24;i<70;i++){
            auto a=channel.at(i),b=channel.at(i+1);
            quad(a.p-a.right*8,a.p+a.right*8,b.p+b.right*8,b.p-b.right*8,0x443949,5);
            for(float d:{-7.9f,7.9f}){
                V p=a.p+a.right*d;
                box(p,V{.22,.21,1.1},i%6<3?gold:0xfff9ee,2);
                if(i%12==0)palm(p,7,i);
            }
        }
        for(int i=77;i<575;i+=24)for(float d:{-23.f,23.f}){
            V p=channel.at(i).p+V{d,0,0};
            pole(p,p+up*.62f,.34f,0xff653b);
            pole(p+up*.62f,p+up*.82f,.29f,0xffedb5,2);
        }
        for(auto& gate:g.road.gates)for(float d:{-5.5f,5.5f}){
            V p=point(g.road.at(gate.s).pose(),V{gate.x+d,0,0});
            pole(p,p+up*.95f,.79f,navy);
            pole(p+up*.95f,p+up*4,.32f,ice,2);
            pole(p+up*4,p+up*4.5f,.5f,gold,2);
            for(float y:{-1.f,1.f})pole(p+up*2.7f,p+V{d*.29f,2.7f+y,0},.14f,gold,2);
        }
        for(int j=0;j<28;j++)palm(V{-415+j*4.f,2,216+10*sinf(j)},9+j%5,j);
        for(int i=576;i<633;i++){
            auto a=channel.at(i).p,b=channel.at(i+1).p;
            V w={8,0,0};
            quad(a-w,a+w,b+w,b-w,i%2?0xb88153:0xc79568);
            for(float d:{-7.9f,7.9f}){
                V p=a+V{d,0,0};
                box(p,V{.23,.23,1.1},i%4?navy:ice,2);
                if(i%5==0)pole(p-up*4,p+up*.54f,.16,navy);
            }
        }
        for(float d:{-7.8f,7.8f})pole(V{-342+d,0,285},V{-342+d,9,285},.32f,gold,2);
        box(V{-342,9,285},V{16,.47,1},ice,2);
        return;
    }
    for(int j=0;map!=3&&j<(garage?54:126);j++){
        float a=rand()*tau,d=garage?80+rand()*125:322+rand()*104;
        V p=V{cosf(a),0,sinf(a)}*d;
        if(garage&&p.z<0&&abs(p.x/d-.35f)<.19f)continue;
        box(p,V{32,1.9f,31},0x48475c);
        box(p+up*.84f,V{32.1f,.14f,31.1f},j%2?0x7adce9:0xffbf79,2);
        tower(p,garage?8+rand()*31:18+rand()*95,7+rand()*18,(j%2?0x224365:0x664268),j);
    }
    if(garage){
        box(V{0,.74,2},V{35,.52,16},0x242743,8);
        for(int i=-20;i<=20;i++){
            box(V{i*1.35f,1.008f,2},V{.011f,.006f,16},0x576680);
            box(V{0,1.008f,float(i)},V{34,.006f,.01f},0x576680);
        }
        for(int i=0;i<100;i++){
            float a=tau*i/100,b=tau*(i+1)/100;
            for(float r:{3.28f,3.39f}){
                V p=V{cosf(a),0,sinf(a)},q=V{cosf(b),0,sinf(b)},o={0,1.016,0};
                float w=r>3.3?.019f:.048f;
                quad(o+p*r,o+q*r,o+q*(r+w),o+p*(r+w),r>3.3?pink:ice,2);
            }
        }
        for(int s:{-1,1}){
            palm(V{float(6*s),0,-5},6.6f,s);
            palm(V{float(8*s),0,-8},8.7f,s+.4f);
        }
        for(int i=-14;i<=14;i++){
            box(V{float(i),1.38,-5.95},V{.052,.83,.052},navy);
            box(V{float(i),1.73,-5.95},V{1,.027,.039},i>1?pink:ice,2);
        }
        return;
    }
    auto& track=g.road;float w=track.width;
    for(auto& gate:track.gates)if(gate.kind==Ramp){
        auto at=[&](float lane,float u,float dy=0.f){
            auto a=track.at(gate.s+rampLength*(u-.5f));
            return a.p+a.right*(lane+gate.x)+up*(rampY(u)+.045f+dy);
        };
        for(int j=0;j<28;j++){
            float u=j/28.f,v=(j+1)/28.f;
            quad(at(-rampWidth,u),at(rampWidth,u),at(rampWidth,v),at(-rampWidth,v),j%4?0x49385b:0x5d4167);
            for(float q:{-1.f,1.f}){
                float x=q*rampWidth;
                quad(at(x,u),at(x,v),at(x,v,-rampY(v)),at(x,u,-rampY(u)),j%4<2?pink:navy);
                quad(at(x,u,.022),at(x,v,.022),at(x-q*.18f,v,.022),at(x-q*.18f,u,.022),pink,2);
            }
        }
        for(float u:{.08f,.30f,.52f,.74f})for(float q:{-1.f,1.f}){
            for(int j=0;j<5;j++){
                float a=j*.2f,b=a+.2f;
                auto stripe=[&](float t,float shift){
                    return at(q*2.35f*(1-t),u+t*.112f+shift,.036f);
                };
                quad(stripe(a,0),stripe(b,0),stripe(b,.052f),stripe(a,.052f),0xffbd3f,2);
            }
        }
        quad(at(-rampWidth,1),at(rampWidth,1),at(rampWidth,1,-rampHeight),at(-rampWidth,1,-rampHeight),navy);
    }
    for(int i=0;i<Track::N;i++){
        auto &a=track.nodes[i],&b=track.nodes[(i+1)%Track::N];
        auto band=[&](float l,float r,float y,int c,int k=0){
            quad(a.p+a.right*l+up*y,a.p+a.right*r+up*y,b.p+b.right*r+up*y,b.p+b.right*l+up*y,c,k);
        };
        // Pack side and station above the asphalt material byte. Interpolating
        // these across each quad keeps tyre wear and lamp pools on the bend.
        band(-w,w,0,map==3?0x645858:0x404052,5);
        size_t first=data.size()-6;
        for(unsigned corner:{0u,1u,3u,3u,2u,0u})
            data[first++].kind|=((i+1)*2+corner)<<8;
        if(map==2||map==0){
            // A separate street below the closed circuit. Leave water under the marina.
            band(w,35,-1.7f,0x577060);
            band(13,21,-1.65f,0x3e4253);
            band(21,24,-1.52f,0xb7afac);
            band(w,13,-1.56f,0xb7afac);
            if(i%4<2)band(16.91f,17.09f,-1.62f,0xffd260);
            if(i%38<3)for(int j=0;j<7;j++)band(13.45f+j,13.89f+j,-1.6f,0xffefd7);
            V q=a.p+a.right*35,r=b.p+b.right*35;
            quad(q-up*1.7f,r-up*1.7f,r-up*19,q-up*19,0xa27b63);
            if(map==2)band(-36,-w,-1.71f,0x626371);
        }
        if(map==3){
            for(float d:{-1.f,1.f}){
                V p=a.p+a.right*(d*w),q=b.p+b.right*(d*w);
                quad(p,q,q-up*7,p-up*7,0xba845b);
                if(i%9==0)palm(p+a.right*d*(5+rand()*9)-up*4,9+rand()*6,i);
            }
        }
        for(float s:{-1.f,1.f}){
            band((w-.67f)*s,w*s,.026f,i%4<2?0xf23a59:0xfff3d9);
            band((w-.98f)*s,(w-.86f)*s,.032f,0xffedc4);
            if(i%5<2)band((w*.31f-.064f)*s,(w*.31f+.064f)*s,.034f,0xc0c1bb);
            V p=a.p+a.right*(s*w),q=b.p+b.right*(s*w);
            quad(p-up*1.04f,q-up*1.04f,q+up*.7f,p+up*.7f,0x343753);
            quad(p+up*.69f,q+up*.69f,q+up*.77f,p+up*.77f,map==2?(s>0?pink:ice):0x9ca5a9,map==2?2:0);
            band(w*s,(w+.42f)*s,.77f,0x596687);
            if(i%4==0){
                box(V{0,.32,0},V{.16,.83,.16},0x77818a,0,a.pose(s*w));
                box(V{0,.63,0},V{.19,.115,.18},s<0?0xffad48:0xf7edd7,2,a.pose(s*w));
            }
            if(i%16==0){
                V f=p+a.right*(s*.15f);
                pole(f,f+up*6,.085f,navy);
                pole(f,f+up*1.22f,.154f,0x444859);
                pole(f+up*4.85f,f+up*6-a.right*(s*1.32f),.044f,0x657283);
                box(V{-s*1.4f,6,0},V{1.38,.16,.41},navy,0,a.pose(s*(w+.15f)));
                box(V{-s*1.4f,5.9,0},V{1.24,.05,.33},map==2?0xb5eaff:0xffe6c6,2,a.pose(s*(w+.15f)));
                pole(f+up*6,f+up*6-a.right*(s*1.96f),.084f,navy);
                pole(f+up*5.91f-a.right*(s*.29f),f+up*5.91f-a.right*(s*1.96f),.071f,map==1?gold:0xffe6c6,2);
            }
            if(i%6==0&&a.bend*s<-.009f){
                M m=a.pose(w*s,1.39f);
                box(V{},V{1.46,1.01,.102},navy,0,m);
                for(float h:{-1.f,1.f})pole(point(m,V{-.32f*s,0,.079}),point(m,V{.29f*s,h*.38f,.079}),.074f,gold,2);
            }
        }
        if(map==0&&i%8==0){
            // Festoon lights above the seaward sidewalk, outside both lanes.
            V base=a.p+a.right*22.4f-up*1.52f;
            V tip=base+up*5.7f;
            auto& end=track.nodes[(i+8)%Track::N];
            V other=end.p+end.right*22.4f+up*4.18f;
            pole(base,tip,.078f,navy);
            pole(base,base+up*.86f,.16f,0x557483);
            V last=tip;
            for(int j=1;j<=10;j++){
                float u=j*.1f;
                V v=tip+(other-tip)*u-up*(4.4f*u*(1-u));
                pole(last,v,.024f,navy,0,4);
                box(v-up*.105f,V{.14,.21,.14},j%3?0xffba57:0xff6381,2);
                last=v;
            }
            if(i%32==0){
                M m=a.pose(25,-1.52f);
                box(V{0,.32,0},V{2.8,.64,3.8},0x9a6d55,0,m);
                box(V{0,.61,0},V{2.87,.08,3.87},0xffb257,2,m);
                palm(point(m,V{0,.62,0}),7.9f+1.52f*sinf(i),i*.62f);
            }
        }
        if(map==1&&i%24==8){
            float d=i%48==8?1.f:-1.f;
            V p=a.p+a.right*(d*14.f);p.y=.94f;
            palm(p,7.f+1.6f*sinf(i),i);
            palm(p+a.dir*3.7f+a.right*(2*d),5.4f,i+2);
        }
        if(i%9==0)box(a.p-up*10,V{3,19.38f,3},0x5a566a);
        if(i<2&&!g.chase())for(int j=0;j<20;j++)band(w*(j/10.f-1),w*((j+1)/10.f-1),.061f,(j+i)%2?0x121726:0xfff8ea);
        if(map==0&&i>=120&&i<300&&i%18==0){
            M m=a.pose(-25,-1);
            box(V{0,-7,0},V{25,14,39},0x746779,0,m);
            for(int j=0;j<6;j++)box(V{float((j%3)*4-4),float(1.6+(j/3)*3.2),0},V{3.88f,3.16f,13},j%2?0xb34345:0x247677,0,m);
            pole(point(m,V{}),point(m,V{0,21,0}),.61,gold);
            pole(point(m,V{0,21,0}),point(m,V{17,21,0}),.53f,gold);
            pole(point(m,V{17,21,0}),point(m,V{17,13,0}),.066f,navy);
        }
        if(map==2&&i%13==0){
            for(float d:{-1.f,1.f}){
                V p=a.p+a.right*(d*(33+rand()*19));p.y=0;
                tower(p,23+rand()*61,12+rand()*9,0x312c5d,i);
            }
        }
        if((i==0&&!g.chase())||(map==2&&i>255&&i<330&&!(i%5))){
            M m=a.pose();
            for(float q:{-w,w})box(V{q,3.91,0},V{.43,8,.52},0x222341,0,m);
            box(V{0,7.83,0},V{2*w+.42f,i?.37f:1.55f,.52f},navy,0,m);
            box(V{0,i?7.62f:7.01f,0},V{2*w,.102f,.68f},i%2?ice:pink,2,m);
            if(!i)for(int j=0;j<24;j++)for(int k=0;k<2;k++)
                box(V{(j-11.5f)*w/12,7.5f+k*.64f,.282f},V{w/12,.64,.04},(j+k)%2?0xfff3e8:0x121530,0,m);
        }
    }
    if(map==0){
        auto pier=track.at(127).pose(32,18);
        for(float d:{-1.f,1.f})pole(point(pier,V{d*8,-25,0}),point(pier,V{}),.58,navy);
        box(V{0,-21,0},V{23,4,11},0xc07758,0,pier);
    }
    if(map==1){
        for(int i=0;i<Track::N;i+=24){
            auto& a=track.nodes[i];M m=a.pose(16);
            box(V{0,-4,0},V{.18,19,.18},navy,0,m);
            for(int j=0;j<6;j++){
                float h=.62f-j*.062f;
                box(V{.5f+j*.72f,5.2f-j*.11f,0},V{.73,h,h},j%2?0xff393c:0xfffaff,0,m);
            }
            for(float q:{-15.f,15.f}){
                V p=a.p+a.right*q;
                for(int j=0;j<4;j++)box(V{p.x,1.3f,p.z}+a.dir*(j*4.f),V{.55,.61,.55},j%2?ice:gold,2);
            }
        }
        box(V{0,.5,0},V{580,1,650},0x577060);
        box(V{99,1.08,0},V{56,.14,560},0x3e4253);
        for(int i=-24;i<=24;i++)for(float s:{-1.f,1.f}){
            box(V{99+s*26,1.36f,i*11.f},V{.8,.34,1},ice,2);
            box(V{99,1.19f,i*11.f},V{1,.05,6},0xffffff);
        }
        for(int j=0;j<5;j++)box(V{-13,7,float(-60+j*24)},V{75,12,23},0x487091,7);
    }
}


Mesh prop(Model which,const string& assetRoot){
    if(which>=Hotel){
        constexpr const char* names[]={"riviera","marlin","flamingo","control","hangar","cinema","spire","coconut","island","pontoon","dancer","host","agent","fox","mc","patrol","stride","oil","club","sam","papa","jumbo","flightdeck","cabin","undercarriage",
            "dash0","dash1","dash2","dash3","steer0","steer1","steer2","steer3"};
        static_assert(size(names)==Count-Hotel);
        auto path=assetRoot+"/"+names[which-Hotel]+".mesh";
        ifstream file(path,ios::binary);unsigned n[2]={};
        file.read((char*)n,8);Mesh m;
        if(!file||n[0]>1000000||n[1]!=0||!n[0])throw runtime_error(path);
        m.data.resize(n[0]);file.read((char*)m.data.data(),m.data.size()*sizeof(Vertex));
        if(!file)throw runtime_error(path);
        return m;
    }
    if(which>=Needle)return extraProp(which);
    Mesh m;
    if(which==Crate){
        m.box(V{},V{1.31,1.31,1.31},0x9e2f92,3);
        for(int i=0;i<4;i++){
            M r=turn(i*PiF/2);
            for(float q:{-.623f,.623f}){
                m.box(V{q,0,.662},V{.065,1.31,.064},gold,2,r);
                m.box(V{0,q,.662},V{1.31,.065,.064},gold,2,r);
            }
            for(V p:{V{0,.364,.673},V{.18,.216,.673},V{0,.07,.673},V{0,-.074,.673},V{0,-.346,.673}})
                m.box(p,V{p.y==.364f||p.y==.07f?.455f:.148f,.16,.052},0xffebad,2,r);
        }
    }else if(which==Jetliner){
        m.pole(V{0,0,-13},V{0,0,13},1.82f,0xf8f2ec,0,22);
        for(int i=0;i<24;i++){
            float a=tau*i/24,b=tau*(i+1)/24;
            for(float d:{1.f,-1.f})
                m.tri(V{cosf(a)*1.83f,sinf(a)*1.83f,13*d},V{cosf(b)*1.83f,sinf(b)*1.83f,13*d},V{0,0,d*17},0xe7dada);
        }
        m.tri(V{0,0,12},V{0,7,15},V{0,0,5},pink);
        for(float d:{1.f,-1.f}){
            m.quad(V{0,0,-5},V{d*18,0,4},V{d*18,0,6},V{0,0,3},0xbcc4d0);
            m.tri(V{0,0,9},V{d*6,0,14},V{0,0,14},pink);
            m.pole(V{d*6,-1,-4},V{d*6,-1,1},1.1,0x446274,0,14);
            m.box(V{d*18,0,5},V{.3,.24,.71},d>0?ice:pink,2);
        }
    }else if(which==Shard)m.box(V{},V{1,1,1},0xffffff,10);
    else if(which==Shade){
        for(int i=0;i<36;i++){
            float a=tau*i/36,b=tau*(i+1)/36;
            m.tri(V{},V{cosf(a)*1.36f,0,sinf(a)*2.71f},V{cosf(b)*1.36f,0,sinf(b)*2.71f},0x100e23,9);
        }
    }else if(which==Torus){
        for(int i=0;i<48;i++){
            float a=tau*i/48,b=tau*(i+1)/48;
            m.pole(V{cosf(a),0,sinf(a)},V{cosf(b),0,sinf(b)},.022f,ice,2,5);
        }
    }
    return m;
}
void Scene::car(int id,int color,M m,float dist,float steer,int rim){
    list.push_back({Model(id),m,color});
    for(float side:{-1.f,1.f})for(float z:{-1.424f,1.424f}){
        M axle=mul(trans(V{side*(id==0?.912f:id==1?.857f:.984f),.397f,z}),mul(turn(z<0?-steer*.37f:0),turn(-dist/.39f,V{1,0,0})));
        list.push_back({Wheel,mul(m,axle),0,rim});
    }
}
void Scene::compose(const Game& g){
    list.clear();list.push_back({World,matrix_identity_float4x4});
    auto add=[&](Model id,M m,V p,V dims,int c){list.push_back({id,mul(m,mul(trans(p),scale(dims))),c});};
    if(g.mode==Garage){
        eye=V{0,2.67f,8.35f};aim=V{0,1.86f,0};lens=34;
        M p=mul(trans(V{1.43f,1.03f,0}),turn(2.15f+.17f*sinf(g.t*.5f)+g.orbit));
        list.push_back({Shade,p});
        car(g.profile.car,g.color(),p,0,-.24f,g.profile.rim);return;
    }
    if(g.astra()){chapter(g);return;}
    if(g.walking()){party(g);return;}
    city(g);
    auto& track=g.road;auto a=track.at(g.s);
    V p=a.p+a.right*g.x;float k=g.v/60;
    V forward=a.dir*cosf(g.cameraYaw)+a.right*sinf(g.cameraYaw);
    eye=p-forward*(8.1f+1.35f*k)+up*(3.46f+.66f*k+g.cameraY)+a.right*(g.shake*.297f*sinf(g.t*97));
    aim=p+forward*11+up*(.28f+g.cameraY*.64f);
    lens=54+5*k+smooth(g.boost*3)*5+(g.chase()?6:0);
    if(g.held[11]){eye=p+forward*7+up*2.35f;aim=p-forward*11+up*3.2f;lens=68;}
    if(g.mode==Brief||g.mode==Results){
        eye=p+a.dir*7.42f+a.right*(4.68f+1.4f*sinf(g.t*.6f))+up*2.35f;
        aim=p+up*.98f+a.right*2.11f;lens=39;
    }
    if(g.flyover()){
        float u=smooth((5.6f-g.count)/2.6f);
        eye=V{-44-34*u,613-52*u,145+30*u};
        aim=V{-44-34*u,0,-32+20*u};lens=80;
    }
    if(g.chase()){
        if(!g.held[11]&&g.mode!=Results){
            eye-=forward*1.1f;
            aim+=up*2.7f;
            lens+=5;
        }
        chaseScene(g);
    }
    if(g.map==0){
        auto boardwalk=track.at(127);
        M m=boardwalk.pose(32,18);
        list.push_back({Ferris,mul(m,turn(g.t*.14f,V{0,0,1}))});
    }
    if(g.job==0){
        float dist=track.length-wrap(g.s,track.length);
        if(dist<245||dist>track.length-32)list.push_back({Exhibit,track.at(track.length-14).pose()});
    }
    if(!g.sailing())for(auto& gate:track.gates){
        float ds=remainderf(gate.s-g.s,track.length);
        if(ds< -35||ds>305)continue;
        if(gate.taken==int(g.s/track.length)&&(gate.kind==Box||gate.kind==Cone)&&abs(ds)<44)continue;
        M m=track.at(gate.s).pose(gate.x,.075f);
        if(gate.kind==Ramp)continue;
        if(gate.kind==Paper||gate.kind==Stop){
            if(gate.taken>=0||g.progress==3)continue;
            if(gate.kind==Paper)list.push_back({Roll,mul(mul(m,trans(V{0,1.54f+.18f*sinf(g.t*4),0})),turn(.56f*sinf(g.t*3)))});
            else {
                add(Shard,m,V{0,1.4,0},V{.11,2.8,.11},gold);
                add(Shard,m,V{0,3.2,0},V{2.1,1.54,.18},gold);
                for(float d:{-.46f,.46f})add(Shard,m,V{d,3.2,.11},V{.27,1,.1},navy);
                add(Shard,m,V{0,3.2,.11},V{1,.23,.1},navy);
            }
            continue;
        }
        if(gate.kind==Box)list.push_back({Crate,mul(mul(m,trans(V{0,1.3f+.23f*sinf(g.t*4+gate.x),0})),mul(turn(g.t*1.8f),turn(.18f,V{0,0,1})))});
        else if(gate.kind==Cone){
            for(int j=0;j<7;j++){
                float h=1.06f-.139f*j;
                add(Shard,m,V{0,j*.199f,0},V{h,.2,h},(j==2||j==4)?0xffedde:0xf3421f);
            }
        }else{

            add(Shard,m,V{},V{4,.1,6},0x078f87);
            for(float z:{-1.7f,0.f,1.7f})for(float d:{-1.f,1.f})
                add(Shard,mul(m,mul(trans(V{d*.82f,.092f,z}),turn(-d*.49f))),V{},V{1.96,.07,.38},0xffeb63);
        }
    }
    if(!g.chase()&&!g.sailing())for(auto& b:g.bots){
        auto n=track.at(b.s);M pose=n.pose(b.x,.065f);
        list.push_back({Shade,pose});
        pose=mul(n.pose(b.x,.065f+b.air),turn(b.pitch,V{1,0,0}));
        car(b.car,b.car==1?cars[1].color:paints[b.color],mul(pose,turn(sinf(b.stun*15)*min(b.stun,.23f)-b.lean*.027f)),b.s,b.lean*.05f,0);
    }
    if(!g.sailing()||g.s<70)list.push_back({Shade,a.pose(g.x,.079f)});
    M m=mul(a.pose(g.x,.061f+g.air),mul(turn(-g.yaw),mul(turn(g.pitch,V{1,0,0}),turn(.039f*g.input,V{0,0,1}))));
    if(g.sailing()){
        float u=g.road.reverse?g.road.length-g.s:g.s;
        float deploy=smooth((u-30)/41)*(1-smooth((u-576)/30));
        for(float d:{-1.f,1.f}){
            float offset=d*(1.28f+.14f*deploy);
            list.push_back({Pontoon,mul(m,trans(V{offset,.34f-.31f*deploy,0}))});
            for(float z:{-1.f,1.f})add(Shard,m,V{d*.99f,.29,z},V{.8,.11,.14},navy);
            if(deploy>.8f&&g.v>1)for(int j=0;j<24;j++){
                float seed=sinf(j*83.1f+d*23.4f);
                float f=wrap(j*.61803f+g.t*(1.22f+.24f*seed),1.f);
                V spray={d*(1.4f+f*2+.31f*seed),.065f+.59f*sinf(f*PiF)*abs(cosf(j)),1.6f+f*9};
                add(Shard,mul(m,mul(trans(spray),turn(seed))),V{},
                    V{.043,.038,.102}*(1-f)*min(1.f,g.v/22),j%3?0xc6faff:0x47d5e5);
            }
        }
    }
    if(g.inside())interior(g,m);
    else {
        car(g.profile.car,g.color(),m,g.s,g.input,g.profile.rim);
        if(g.suspension!=0){
            auto& body=list[list.size()-5];body.pose=mul(body.pose,trans(up*g.suspension));
        }
        if(g.held[1]||g.held[125])for(float d:{-.69f,.69f})
            add(Shard,m,V{d,.693f,array<float,4>{2.48f,2.38f,2.31f,2.22f}[g.profile.car]},V{.27,.064,.061},0xff1a21);
        if(float pulse=g.exhaustPulse();pulse>0)for(float side:{-.715f,.715f}){
            float z=array<float,4>{2.42f,2.32f,2.26f,2.15f}[g.profile.car];
            float length=pulse*(1.25f+.23f*sinf(g.t*133+side));
            for(int j=0;j<7;j++){
                float f=j/7.f,w=pulse*(.24f-.16f*f);
                add(Shard,m,V{side+.038f*sinf(j*13+g.t*99),.32f+.065f*f,z+f*length},
                    V{w,w*.79f,.24f*length},j<2?0x77edff:j<4?0xfff5ac:0xff601c);
                add(Shard,m,V{side+.21f*sinf(9*j),.34f+.12f*cosf(4*j),z+length+.12f*j},
                    V{.019f,.019f,.13f}*pulse,0xffac41);
            }
        }
        if(g.boost)for(float d:{-.715f,.715f})
            add(Shard,m,V{d,.355,2.87},V{.12f,.098f,1.45f+.43f*sinf(g.t*81)},0x5dfdff);
        if(g.shield)add(Torus,m,V{0,.57f+.26f*sinf(6*g.t),0},V{1.52,1,2.65},ice);
    }
    for(auto& q:g.sparks)add(Shard,trans(q.p),V{},V{.094f,.071f,.28f}*min(1.f,q.life*5),q.color);
    if(g.map==1){
        for(int j=0;j<3;j++)list.push_back({Jetliner,mul(trans(V{48,4.14f,-46.f-49*j}),turn(PiF*.5f))});
        float d=remainderf(g.s/track.length-.232f,1);
        V at=track.at(track.length*.232f).p+V{d*3300,18+fabsf(d)*120,0};
        list.push_back({Jetliner,mul(trans(at),turn(-PiF/2))});
    }
}
