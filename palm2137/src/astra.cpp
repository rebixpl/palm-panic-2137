#include "geometry.hpp"
#include "ui.hpp"

void Game::chapter(int id){
    map=id;mode=Race;phase=progress=0;
    s=v=x=air=pitch=input=sceneTime=toast=count=0;
    viewHeading=id==9?atan2f(9.2f,4.f):0;
    viewTilt=gait=0;
    talk=-1;stride=0;walkAngle=PiF-viewHeading;foot=id==9?V{-13,0,-8}:V{0,0,7};
    ovens=1;stock=coins=0;bake=0;
    if(id==9){sound(99);dub=-1;radio=0;}
    sound(id==9?Click:Reactor);
    playChapterLines(id==9?0:id==10?8:11);
}
V Game::chapterGoal()const{
    if(map==9)return phase?rings[min(progress,3)]:V{-3.8,0,-12};
    if(map==10)return phase==2?V{6,0,-4}:V{0,0,-2};
    return phase==0?seals[min(progress,2)]:phase==1?V{0,0,-5}:V{6,0,4};
}
void Game::chapterKey(int k){
    if(map==9&&phase==3&&(k==36||k==76)){
        phase=1;sceneTime=0;sound(Jet);dub=2;radio=0;playChapterLines(6);return;
    }
    if(map==10&&phase==1){
        int n=k==18?1:k==19?2:k==20?3:k==26?7:0;
        if(!n)return;
        if(n!=code[progress]){progress=0;sound(Click);note("BŁĘDNY IMPULS   /   SPRÓBUJ OD NOWA");return;}
        sound(Loot);toast=0;
        if(++progress==4){phase=2;sceneTime=0;sound(Reactor);playChapterLines(10);}
        return;
    }
    if(map==11&&phase==2){
        if(k==49&&ovens<3){
            if(coins<ovens*4){note("BRAKUJE MONET NA PIEC");return;}
            coins-=ovens*4;ovens++;sound(Loot);
        }
        if(k==14&&stock){
            coins+=stock*2;stock=0;sound(Files);
            if(ovens==3&&coins>=21){finish(true);}
        }
        return;
    }
    if(k!=14||phase==2||(map==9&&phase))return;
    if(simd_distance(foot,chapterGoal())>1.95f){note("PODEJDŹ DO ZŁOTEGO OKRĘGU");return;}
    toast=0;sceneTime=0;sound(Loot);
    if(map==9){phase=3;air=7.15f;playChapterLines(2);}
    else if(map==10){phase=1;sound(Files);playChapterLines(9);}
    else if(phase==0){if(++progress==3){phase=1;playChapterLines(12);}}
    else {phase=2;sound(Win);playChapterLines(14);}
}
void Game::chapterTick(float dt){
    sceneTime+=dt;time+=dt;
    playChapterLines(dubEnd);
    if(map==9&&phase==3){if(!radio)chapterKey(36);return;}
    if(map==9&&phase==2){if(sceneTime>=5.2f)chapter(10);return;}
    if(map==10&&phase==1)return;
    if(map==11&&phase==2){
        bake+=dt*ovens;
        if(bake>=1){bake-=1;stock=min(stock+1,12);}
        return;
    }
    float dx=float(held[2]||held[124])-float(held[0]||held[123]);
    float dz=float(held[1]||held[125])-float(held[13]||held[126]);
    if(map==9&&phase==1){
        v=approach(v,held[49]?76.f:49.f,dt*16);
        s+=dt*v;
        input=approach(input,dx,dt*3.4f);
        pitch=approach(pitch,s>100?-dz:0.f,dt*3.8f);
        x=clamp(x+input*dt*30.f,s<185?-9.f:-85.f,s<185?9.f:85.f);
        air=clamp(air+pitch*dt*22.f,7.15f+smooth((s-100)/175)*18,128.f);
        V gate=rings[progress];
        if(s>=-gate.z){
            if(hypotf(x-gate.x,air-gate.y)>26){
                V prev=progress?rings[progress-1]:V{0,7.15,0};
                s=-prev.z;air=prev.y;x=prev.x;input=pitch=0;v=progress?49:0;
                note("POZA BRAMKĄ   /   POWTÓRKA ODCINKA");sound(Click);
            }else{
                sound(Loot);
                if(++progress==4){phase=2;sceneTime=0;sound(Boom);playChapterLines(7);}
            }
        }
        return;
    }
    V previous=foot,move=walkInput(dt);
    if(dx||dz){

        float step=dt*(held[49]?8:5);
        foot+=norm(move)*step;
        foot.x=clamp(foot.x,map==9?-16.f:-8.f,map==9?-3.3f:8.f);
        foot.z=clamp(foot.z,map==9?-17.f:map==10?-5.f:-6.f,9.f);
        if(map==10&&abs(foot.x)<2.1f)foot.z=max(foot.z,-2.52f);
    }
    animateFoot(previous,dt);
    if(map==10&&phase==2&&simd_distance(foot,chapterGoal())<1.6f)chapter(11);
}

void UI::chapter(const Game& g){
    constexpr int ink=0x091426;
    bool flight=g.map==9,lab=g.map==10;
    if(g.mode==Results){
        float t=g.finale()?g.sceneTime:0;
        panel(-extraX,-extraY,1440+2*extraX,64+extraY,ink);panel(-extraX,766,1440+2*extraX,44+extraY,ink);
        bold(48,20,19,mint,g.finale()?"VICE CITY    /    21:37":"WADOWICE    /    OSTATNIA DOSTAWA");
        bold(1180,20,18,white,t<9.8f?"ENTER    POMIŃ":"ENTER    GARAŻ");
        if(t>=9.8f){
            float x=72-730*(1-smooth((t-9.8f)/.65f));
            panel(x,168,594,410,ink,.94);panel(x,168,7,410,pink);
            bold(x+36,201,21,mint,"PALM PANIC 2137    /    EPILOG");
            bold(x+33,241,51,white,"Ostatni kurs",511);
            text(x+36,327,22,white,"Wadowice  >  Vice City     /     111 lat");
            text(x+36,368,22,white,"Utarg z cukierni                            "+to_string(g.coins)+" monet",510);
            panel(x+36,423,513,2,mint,.55);
            bold(x+36,446,26,gold,"DO ZAPŁATY     2 137 000 monet",510);
            bold(x+36,517,20,mint,"KONIEC    /    Dzięki za grę!");
        }
        return;
    }
    string goal=flight?"E    Ukradnij samolot przy drzwiach":lab?"E    Podłącz się do superkomputera":"E    Zdejmij pieczęć   "+to_string(g.progress)+" / 3";
    string controls="WASD  Ruch   Spacja  Bieg   Mysz / J L  Kamera";
    if(flight&&g.phase==3){
        panel(-extraX,-extraY,1440+2*extraX,83+extraY,ink);panel(-extraX,766,1440+2*extraX,44+extraY,ink);
        bold(60,29,21,mint,"VICE AIR    /    RZĄD 9    /    ENTER POMIŃ");
        return;
    }
    if(flight&&g.phase==1){
        V mark=g.chapterGoal();
        float dx=mark.x-g.x,dy=mark.y-g.air;
        float range=max(0.f,-mark.z-g.s);
        float start=g.progress?-Game::rings[g.progress-1].z:0;
        float part=clamp((g.s-start)/(-mark.z-start),0.f,1.f);
        shiftY=-extraY;
        gradient(-extraX,0,1440+extraX*2,155,ink,.65,0);
        card(38,30,333,89,ink,.88);
        text(59,43,15,mint,"VICE AIR    /    LOT 2137");
        bold(58,68,25,white,"BRAMKA  0"+to_string(g.progress+1),174);
        text(263,73,18,white,to_string(int(ceil(range)))+" m",82);
        for(int i=0;i<4;i++){
            panel(59+i*74,106,67,3,white,.19);
            panel(59+i*74,106,67*(i<g.progress?1.f:i==g.progress?part:0.f),3,mint);
        }
        card(431,31,578,45,ink,.68);
        center(720,44,15,white,"A D   SKRĘT     W S   PUŁAP     C   KAMERA     B   PRZELOT     SPACJA   GAZ",536);
        shiftY=0;
        for(int i=0;i<2;i++){
            float x=i?1242:39;
            card(x,343,159,115,ink,.81);
            text(x+17,357,14,mint,i?"WYSOKOŚĆ":"PRĘDKOŚĆ");
            bold(x+15,377,37,white,to_string(int(i?g.air:g.v*3.6)),78);
            text(x+105,396,14,white,i?"m":"km/h");
            for(int j=0;j<16;j++)panel(x+17+j*8,436,5,j%4?6:11,(i?g.air/128:g.v/76)>j/16.f?mint:0x47566a);
        }
        if(!g.held[11]){
            // Screen-space flight director. The diamond is the desired correction.
            V2 centre={720,378},target=centre+V2{clamp(dx*2.7f,-125.f,125.f),clamp(-dy*2.7f,-75.f,75.f)};
            int cue=hypotf(dx,dy)<20?mint:gold;
            for(float side:{-1.f,1.f}){
                line(centre+V2{side*13,0},centre+V2{side*42,0},4,ink);
                line(centre+V2{side*13,0},centre+V2{side*42,0},2,white);
                for(float h:{-1.f,1.f})line(target+V2{side*10,0},target+V2{0,h*10},2.5,cue);
            }
            arc(centre,4,0,2*PiF,2,white);
        }
        return;
    }else if(flight&&g.phase==2)return;
    else if(lab&&g.phase==1){
        goal="Skopiuj GPT Astra 7";controls="Naciśnij cyfry w kolejności od lewej";
        panel(425,481,590,158,ink,.96);center(720,499,21,mint,"OPENAI   /   MAGISTRALA CZASU",530);
        for(int i=0;i<4;i++){
            int c=i<g.progress?mint:i==g.progress?gold:white;
            panel(469+130*i,544,110,73,c,.17);
            center(524+130*i,552,43,c,to_string(Game::code[i]),100);
        }
    }else if(lab&&g.phase==2){
        goal="Wejdź w portal po prawej";
    }else if(!flight&&!lab&&g.phase==1){
        goal="E    Przyjmij tiarę od Jana Pawła II";
    }else if(!flight&&!lab&&g.phase==2){
        goal="Papież   /   Uruchom 3 piece i uzbieraj 21 monet";
        controls="E    Sprzedaj partię     /     SPACJA    Dokup piec";
        panel(44,415,395,210,ink,.95);bold(65,433,24,gold,"KREMÓWKI    /    VICE CITY");
        text(66,482,23,white,"Piece   "+to_string(g.ovens)+" / 3      Monety   "+to_string(g.coins));
        text(66,520,21,mint,"Gotowe   "+to_string(g.stock)+" / 12      Sztuka   2 monety");
        panel(66,557,340,7,0x39435f);panel(66,557,340*g.stock/12,7,mint);
        text(66,578,20,white,g.ovens<3?"Następny piec   "+to_string(g.ovens*4)+" monet":"Pełna moc produkcji");
    }
    card(42,36,534,107,ink,.89,14);panel(66,75,484,1,white,.16);
    bold(66,49,20,mint,flight?"09   /   VICE CITY    +    LOT 2137":lab?"09   /   BAZA ALTMANA    - 37":"09   /   WADOWICE    +    2137");
    text(66,88,24,white,goal,485);
    card(602,39,488,52,ink,.79);text(618,53,18,white,controls,455);
    if(g.toast){panel(471,157,498,49,ink,.95);center(720,168,19,gold,g.notice,475);}
}

namespace {
constexpr int ivory=0xfff1cf,cyan=0x44efd7,rose=0xff3876,navy=0x152338,amber=0xffb420;
constexpr float avenue=-420;
}
void Mesh::district(int map){
    if(map==9){
        // Airport peninsula and separate waterfront blocks. The canal passes below the viaduct.
        // Break up the view past the runway with the far shore and a coastal district.
        for(int i=0;i<32;i++){
            float x=i*36-560,z=274+48*sinf(i*.27f);
            box(V{x,.32,z},V{37,1.3,133},0x577060);
            box(V{x,.35,z-69},V{37,.69,9},0xffdb91);
            tower(V{x,1,z-19},18+(i*29)%65,18+i%7,0x59768a,i);
            if(i%3) tower(V{x+12,1,z+24},14+(i*17)%94,23,0xba998b,i+1);
            palm(V{x,1,z-54},9,i);
        }
        box(V{0,.85,-110},V{720,2.1,445},0x577060);
        box(V{0,1.94,-112},V{58,.12,410},0x3e4253);
        box(V{-81,1.94,-45},V{108,.115,230},0x8c8f99);
        // Breakwater and moorings along the airport channel.
        for(int side:{-1,1}){
            float x=side*359.f;
            box(V{x,1.16,-110},V{3,2.1,445},0xb4a28d);
            for(int j=0;j<22;j++){
                float z=97-j*20.f;
                pole(V{x,2.2,z},V{x,5.4,z},.12,navy);
                box(V{x,5.44,z},V{.51,.27,.51},ivory,2);
                if(j%4==0){
                    box(V{x+side*11,1,z},V{24,.81,4},0x945d3d);
                    for(float k:{-1.f,1.f})for(float a:{8.f,16.f,22.f})
                        pole(V{x+side*a,0,z+k*1.9f},V{x+side*a,2,z+k*1.9f},.23,navy);
                }
            }
        }
        // Mobile stairs and baggage train on the service side of the apron.
        for(int j=0;j<4;j++){
            V trolley={-21,2.52f,-16-j*3.1f};
            box(trolley,V{1.72,.23,2.65},navy);
            for(float d:{-1.f,1.f}){
                for(float end:{-1.f,1.f}){
                    V wheel=trolley+V{d*.78f,-.2,end*.9f};
                    pole(wheel,wheel+V{d*.18f,0,0},.305,0x151721,0,12);
                    box(trolley+V{d*.8f,.74f,end*1.29f},V{.07,1.44,.07},0xa8b5bd,3);
                }
                for(int l=-1;l<=1;l++)box(trolley+V{d*.39f,.46,l*.79f},V{.72,.66,.72},(j+l)%2?0x4d6378:0xb76e38);
            }
            box(trolley+up*1.48f,V{1.76,.11,2.67},ivory);
            box(trolley+V{0,0,1.54},V{.17,.12,.65},0x9ca6a8,3);
        }
        for(int j=0;j<8;j++){
            V p={-6.2f-j*.34f,2.12f+j*.225f,-19.5};
            box(p,V{.36,.21,1.72},0x788897);
            box(p+V{-.156,.106,0},V{.058,.025,1.72},amber);
            for(float d:{-.82f,.82f}){
                pole(p+V{0,0,d},p+V{0,1,d},.028,navy);
                pole(p+V{0,1,d},p+V{-.34,1.225,d},.042,amber);
            }
        }
        // Apron expansion joints, lead-in lines, parking stops and inset guide lights.
        for(int i=-17;i<=8;i++){
            float z=i*12.f;
            box(V{-57,2.008f,z},V{114,.012f,.056f},0x383c42);
            for(float d:{-1.f,1.f})box(V{d*25,2.035f,z},V{.18,.04,.35},0xfff0cc,2);
        }
        for(int i=1;i<=9;i++)box(V{-i*12.f,2.008f,-84},V{.05,.012f,360},0x373a40);
        for(float d:{-1.f,1.f}){
            box(V{-17+d*.16f,2.023f,-31},V{.105,.018,149},0xe7ae46);
            box(V{d*22.2f,2.023f,-112},V{.22,.018,390},ivory);
        }
        for(int j=0;j<21;j++){
            float z=-298+j*18;
            for(float side:{-1.f,1.f}){
                box(V{side*31,2.1,z},V{.8,.4,.8},navy);
                box(V{side*31,2.4,z},V{.38,.26,.38},cyan,2);
                if(j%3==0)box(V{side*13,2.06,z},V{4,.04,.32},ivory);
            }
        }
        for(int i=-31;i<8;i++){
            float z=i*10.f;
            box(V{0,2.025,z},V{.55,.03,5},ivory);
            for(float d:{-1.f,1.f}){
                box(V{27*d,2.04,z},V{.25,.04,10},ivory);
                box(V{28*d,2.16,z},V{.47,.31,.47},i< -26?rose:cyan,2);
                if(i%6==0)for(int j=0;j<4;j++)box(V{d*(10+2.f*j),2.05,z},V{1.15,.04,6},ivory);
            }
        }
        for(int i=0;i<10;i++){
            float z=avenue-84*i;
            if(i==4)continue;
            for(float side:{-1.f,1.f}){
                box(V{side*39,2.14f,z-5},V{2.14,.36,65},0xb8b4ac);
                box(V{side*24,2.14f,z-5},V{.34,.38,65},0xbbbbb5);
                box(V{side*29,2.259f,z-5},V{.12,.025,65},0xf6c764);
                for(int k=0;k<8;k++)
                    box(V{side*(25.f+k*1.63f),2.271f,z+23},V{.79,.019,3.8},ivory);
                for(int k=0;k<4;k++){
                    float along=z-32+15*k;
                    box(V{side*43,2.24,along},V{4,.38,9},0x686f58);
                    box(V{side*43,2.51,along},V{3.5,.51,8.5},0x476039);
                    palm(V{side*43,2.5,along},7.5f+(k+i)%4,i*4+k);
                }
            }
            box(V{0,.77,z},V{864,2.4,84},0x577060);
            box(V{0,2,z+34},V{864,.17,14},0x3e4253);
            for(int j=-41;j<42;j++)box(V{j*10.f,2.1,z+34},V{5,.04,.22},ivory);
            for(int j=-5;j<=5;j++){
                if(!j)continue;
                float x=j*76.f;
                box(V{x,2,z-6},V{63,.31,62},0xb8a897);
                int n=(j+7)*37+i*51;
                if(abs(j)>1){
                    tower(V{x-12,2,z-9},24+n%79,26,0x354c73,n);
                    tower(V{x+15,2,z+3},21+n%47,22,n%2?0x684d76:0x43899a,n+1);
                }else if(i!=8){
                    for(int k=-1;k<=1;k++)tower(V{x+k*18.f,2,z},8+(n+3*k)%10,15,k?0xee9c95:0x7dc7ba,n+k);
                }
                box(V{x,2.07,z+23},V{72,.36,6},0xaba7a0);
                box(V{x,2.14,z+26},V{72,.42,.25},0xcac9c2);
                for(int k=0;k<7;k++){
                    float px=x-26+k*8;
                    box(V{px,2.19,z+14},V{.085,.06,7.4},ivory);
                    if((k+n)%3){
                        int paint=(k+n)%2?0x4c5961:0xdbd6cb;
                        box(V{px+3,2.67,z+14},V{2.1,1.04,4.7},paint);
                        box(V{px+3,3.31,z+14},V{1.86,.68,2.7},0x37434d);
                        box(V{px+3,3.67,z+14},V{1.84,.09,2.28},paint);
                    }
                }
                if(abs(j)<3)palm(V{x+19,2,z+20},10,n);
            }
        }
        for(float d:{-1.f,1.f}){
            box(V{d*31,2.13,-749},V{14,.22,840},0x3e4253);
            for(int j=0;j<84;j++)box(V{d*31,2.255,-335-j*10.f},V{.17,.03,5},ivory);
            for(int j=0;j<26;j++){
                float z=-344-j*32.f;
                box(V{d*31,1,z},V{7,2,2},0x997882);
                pole(V{d*23,2,z},V{d*23,8,z},.12f,navy);
                box(V{d*23,8,z},V{2,.32,.6},amber,2);
            }
            for(int j=0;j<8;j++)palm(V{d*41,2,-11-j*19.f},8+j%4,j);
        }
        box(V{0,1,-1110},V{230,2.25,122},0x484966);
        for(int i=0;i<12;i++){
            float a=tau*i/12;
            pole(V{38*cosf(a),2.4f,-1110+38*sinf(a)},V{38*cosf(a+.524f),2.4f,-1110+38*sinf(a+.524f)},.56f,cyan,2);
        }
    }else if(map==10){
        box(V{0,.5,0},V{24,1,25},navy);
        box(V{0,5,-8},V{24,10,1},0x1d2541);
        for(int i=-10;i<=10;i++){
            box(V{i*1.f,1.01,0},V{.018,.014,24},0x257788,2);
            box(V{0,1.01,i*1.f},V{22,.014,.018},0x257788,2);
        }
        for(int i=-5;i<=5;i++){
            if(i==3)continue;
            float x=i*1.94f;
            box(V{x,3.8,-6.8},V{1.78,5.6,1.1},0x13182d);
            for(int j=0;j<16;j++){
                box(V{x,1.26f+j*.33f,-6.21},V{1.55,.26,.1},0x344163);
                for(int l=0;l<4;l++)box(V{x-.61f+.17f*l,1.26f+j*.33f,-6.147},V{.087,.065,.035},(i+j+l)%5?cyan:rose,2);
            }
        }
        for(float d:{-1.f,1.f})for(int i=-2;i<5;i++){
            box(V{d*9.6f,3.7,i*2.f},V{1.25,5.4,1.8},0x1e2c4b);
            box(V{d*8.94f,3.7,i*2.f},V{.08,5.29,.041},rose,2);
        }
        for(float d:{-1.f,1.f}){
            for(int j=0;j<3;j++){
                float x=d*(3.25f+j*.35f);
                pole(V{x,6.42,-7},V{x,6.42,11},.112,0x627085,3);
                for(int k=-3;k<=5;k++)pole(V{x,6.42,k*2.f},V{x,6.42,k*2.f+.14f},.142,navy);
            }
            for(int j=-2;j<5;j++){
                float z=j*2.f;
                for(int k=0;k<8;k++)box(V{d*8.94f,1.47f+k*.64f,z+.37f},V{.085,.08,1.03},0x43556c);
                box(V{d*8.83f,1.19,z},V{.12,.11,1.93},cyan,2);
                box(V{d*8.83f,6.24,z},V{.12,.09,1.93},ivory,2);
            }
            V monitor={d*1.35f,2.42,-3.55};
            box(monitor-up*.32f,V{.09,.54,.11},0x738a98,3);
            box(monitor,V{1.05,.64,.08},navy);
            box(monitor+V{0,0,.045},V{.96,.55,.013},0x081828);
            for(int k=0;k<14;k++){
                float h=.09f+.29f*abs(sinf(k*2.8f+d));
                box(monitor+V{-.42f+k*.064f,-.21f+h*.5f,.055},V{.034,h,.01},k%4?cyan:rose,2);
            }
        }
        box(V{0,1.48,-3.6},V{3.8,.96,1.08},0x182338);
        box(V{0,1.89,-3.04},V{3.73,.038,.06},cyan,2);
        for(int j=0;j<5;j++)box(V{.19f*j-.4f,1.98,-3.28},V{.16,.045,.24},j%2?rose:cyan,2);
    }else{
        // Terraces, checkerboard square, cubic cypresses and a stepped basilica.
        for(int i=-18;i<=18;i++)for(int j=-19;j<=12;j++){
            float h=abs(i)<=9&&j>=-8?1.f:1.f+floorf(1.7f+1.6f*sinf(i*.44f+j*.31f));
            int c=((abs(i)<2||abs(j-3)<2)&&(j>=-8))?((i+j)%2?ivory:0xe6bc79):((i+j)%3?0x79b954:0x9aca53);
            box(V{float(i),h*.5f,float(j)},V{1,h,1},c);
        }
        for(float d:{-1.f,1.f}){
            for(int j=-1;j<3;j++){
                box(V{d*9,2,j*4.f},V{.7,3,.7},0x905232);
                for(int k=0;k<3;k++)box(V{d*9,3.5f+k,j*4.f},V{2.6f-k*.68f,1,2.6f-k*.68f},k?0x4ea553:0x286547);
            }
            box(V{d*6,5,-10},V{3,10,4},ivory);
            for(int k=0;k<4;k++)box(V{d*6,10.4f+k,-10},V{3.5f-.85f*k,1,3.5f-.85f*k},amber);
            box(V{d*6,14.4,-10},V{.3,2,.3},amber,2);
            box(V{d*6,14.6,-10},V{1.42,.3,.3},amber,2);
        }
        box(V{0,4,-11},V{10,8,4},ivory);
        for(int i=-3;i<=3;i++)box(V{i*1.34f,4,-8.7},V{.49,8,.6},0xf7cd6a);
        for(int k=0;k<5;k++)box(V{0,8.35f+k,-11},V{10.f-2*k,1,5},k%2?0xffba24:0xe68925);
        box(V{0,3,-8.3},V{2.4,4,.28},0x95562e);
        for(float d:{-1.f,1.f}){
            for(int j=0;j<5;j++)box(V{d*(.13f+j*.24f),3,-8.14},V{.21,3.98,.08},j%2?0x874329:0xab6032);
            for(float y:{1.44f,2.86f,4.52f}){
                box(V{d*.62f,y,-8.04},V{1.14,.097,.14},0x553229);
                box(V{d*.24f,y,-7.95},V{.115,.115,.07},amber,3);
            }
            for(float x:{2.66f,5.94f}){
                V arch={d*x,3.39,-7.96};
                box(arch,V{1.62,4.78,.42},0xebb653);
                box(arch,V{1.29,4.49,.48},0x462e52);
                for(int j=-2;j<=2;j++)for(int k=-4;k<=4;k++){
                    bool cross=j==0||k==2;
                    box(arch+V{j*.241f,k*.478f,.25},V{.202,.434,.041},cross?0xffcd48:(j+k)%2?0x13769a:0x9f3157,cross?2:0);
                }
                for(int k=0;k<3;k++)box(arch+up*(2.42f+.24f*k),V{1.4f-.39f*k,.25,.5},amber);
            }
            for(int j=0;j<4;j++){
                V bed={d*8.83f,1.13,-5.f+4*j};
                box(bed,V{.84,.26,3.36},0x95562e);
                for(int k=-3;k<=3;k++){
                    V bud=bed+V{.18f*cosf(k*3),.47f+.12f*sinf(j+k),k*.43f};
                    box(bud-up*.18f,V{.085,.45,.085},0x306842);
                    box(bud,V{.24,.22,.24},k%2?0xffaa18:ivory);
                }
            }
        }
        for(int j=0;j<4;j++)box(V{0,5.16f+.28f*j,-8.16},V{2.91f-.62f*j,.31,.48},j%2?ivory:amber);
        for(int i=0;i<13;i++)box(V{float(i*5-30),float(15+i%3),-32},V{4,1.8,3},ivory);
    }
}

void Scene::chapter(const Game& g){
    auto put=[&](Model id,V p,float angle=0,float size=1){
        list.push_back({id,mul(trans(p),mul(turn(angle),scale(V{size,size,size})))});
    };
    auto block=[&](V p,V dims,int c,float angle=0.f){
        list.push_back({Shard,mul(trans(p),mul(turn(angle),scale(dims))),c});
    };
    auto ring=[&](V p,float r){
        list.push_back({Torus,mul(trans(p),mul(turn(PiF/2,V{1,0,0}),scale(V{r,1,r})))});
    };
    float t=g.sceneTime;
    if(g.finale()){
        // Track the cab down the seafront, then crane up for the final fare.
        float travel=16*min(t,9.f)+4*(1-expf(-4*max(0.f,t-9.f)));
        V cab={34,2.29f,-521-travel};
        list.push_back({Shade,trans(cab)});
        car(Taxi,0xffdc39,trans(cab),travel,0,0);
        for(int i=-1;i<=1;i++){
            V cake=cab+V{i*.44f,1.69f,.51f};
            block(cake,V{.42,.34,.44},0xbd7327);
            block(cake+up*.18f,V{.43,.04,.45},ivory);
            block(cake,V{.43,.17,.45},0xffd770);
        }
        float arc=smooth(t/9.f),lift=smooth((t-9)/4);
        float angle=-.78f-3.22f*arc;
        float radius=6.5f+lift*2.1f;
        eye=cab+V{radius*sinf(angle),1.32f+arc*.95f,radius*cosf(angle)};
        aim=cab+V{-cosf(angle)*lift*3.35f,1.14f,sinf(angle)*lift*3.35f};lens=48+lift*5;
        if(t<1.6f)for(int i=0;i<5;i++)ring(V{34,4,-519+i*.5f},3.6f+i*.12f);
        return;
    }
    V player=g.foot+up*(g.map==9?2.06f:1.04f);
    if(g.map==9){
        if(g.phase==3){
            list.clear();
            V origin={0,180,0};
            put(Cabin,origin);
            eye=origin+V{-.77f-.085f*t,1.52f,-2.14f};
            aim=origin+V{-1.18,1.31,0};lens=48;return;
        }
        for(float d:{-1.f,1.f})for(int j=0;j<6;j++)
            put(Marlin,V{d*374,.19f+.13f*sinf(t+j),91-80.f*j},PiF*.5f,1.25f);
        put(Control,V{-78,2,-86},0,1.5);
        for(int i=0;i<5;i++)put(Hangar,V{90,2,-i*57.f},-PiF/2,1.4);
        for(int i=0;i<3;i++){
            V stand={-62,5.62f,-18-i*51.f};
            put(Jumbo,stand,PiF*.5f,.7f);
            put(Gear,stand,PiF*.5f,.7f);
        }
        for(int j=0;j<16;j++){
            float side=j%2?1.f:-1.f;
            float z=-337-wrap(j*103.f+side*g.t*21,826);
            V p={side*28,2.27,z};
            if(abs(z+g.s)<290)car(j%4,paints[j%6],mul(trans(p),turn(side>0?0:PiF)),21*g.t,0,0);
        }
        for(int j=0;j<10;j++)if(j!=4){
            float z=avenue-84*j+34;
            if(abs(z+g.s)>275)continue;
            for(int i=0;i<5;i++){
                float d=i%2?1.f:-1.f;
                float x=wrap(i*73.f+j*55+d*18*g.t,360)-180;
                car((j+i)%4,paints[(i+j)%6],mul(trans(V{x,2.11f,z+3*d}),turn(-d*PiF/2)),18*g.t,0,0);
            }
        }
        for(int i=g.progress;i<4;i++)ring(Game::rings[i],26);
        float fall=g.phase==2?smooth((t-.35f)/3.45f):0;
        for(float d:{-1.f,1.f}){
            for(int j=0;j<17;j++){
                float h=7.6f*(1-.96f*fall);
                V p={d*(76+fall*8*sinf(j*3)),2.2f+(j+.5f)*h,-1110+fall*15*cosf(j)};
                block(p,V{32,h,32},j%2?0x203356:0x344770,fall*j*.25f);
                block(p+up*h*.43f,V{32.3f,.23,32.3f},d>0?rose:cyan,fall*j*.25f);
                if(!fall)for(int k=-2;k<=2;k++)block(p+V{k*6.f,0,16.1f},V{.27,h,.19},0x7ba9bc);
            }
            if(fall>0)for(int j=0;j<42;j++){
                float a=j*2.39f,spread=fall*(j%19+14);
                V p={76*d+spread*cosf(a),4+abs(sinf(j*5.7f))*(1-fall)*77,-1110+spread*sinf(a)};
                block(p,V{2.7,2.2,3.8},j%3?0x565073:amber,t+j);
                if(j%7==0)put(Fire,p,0,3.5f);
            }
        }
        if(g.phase==2){
            eye=V{126-36*t,92-12*t,-922-26*t};aim=V{0,61-10*t,-1110};lens=58;
            for(int j=0;j<6;j++)ring(V{0,15,-1110-j*3.f},8+fall*19-j);
            for(float d:{-1.f,1.f}){
                block(V{d*(12+fall*25),3.3,-1110},V{24,2,47},0x192644);
                block(V{d*25*fall,4.45,-1110},V{.75,.35,46},cyan);
            }
            if(fall>.45f)for(int j=0;j<28;j++){
                float a=j*2.39f,y=wrap(j*5.f+t*26,47);
                block(V{cosf(a)*17,y+3,-1110+sinf(a)*17},V{.32,2.7,.32},cyan);
            }
            put(Jumbo,V{0,76+t*12,-1110-t*75});return;
        }
        V pos={g.x,g.phase?g.air:7.15f,-g.s};
        M flight=mul(trans(pos),mul(turn(.19f*g.pitch,V{1,0,0}),turn(-g.input*.38f,V{0,0,1})));
        if(g.phase&&g.cockpit&&!g.held[11]){
            M cab=mul(trans(point(flight,V{0,1,-22})),mul(turn(.11f*g.pitch,V{1,0,0}),turn(-.16f*g.input,V{0,0,1})));
            list.push_back({Deck,cab});
            // The flight director is mounted on the glareshield in cockpit space.
            auto instrument=[&](V offset,V size,int color,float angle=0.f){
                list.push_back({Shard,mul(cab,mul(trans(offset),mul(turn(angle,V{0,0,1}),scale(size)))),color});
            };
            instrument(V{-.44,-.389,-.72},V{.36,.129,.028},0x081824);
            for(float side:{-1.f,1.f}){
                instrument(V{-.44f+side*.079f,-.389f+g.pitch*.026f-side*g.input*.014f,-.702},V{.099,.005,.006},cyan,-g.input*.18f);
                for(int j=0;j<7;j++){
                    float value=side<0?g.v/76:g.air/128;
                    instrument(V{-.44f+side*.155f,-.432f+j*.014f,-.701},V{.024,.008,.006},value>j/7.f?cyan:0x274152);
                }
            }
            instrument(V{-.44,-.389,-.695},V{.049,.005,.005},amber);
            eye=point(cab,V{-.44,.135,.105});aim=point(cab,V{-.44,.018,-1});lens=79;
        }else{
            list.push_back({Jumbo,flight});
            float retract=smooth((g.air-8)/12);
            if(retract<1){
                auto gear=mul(trans(up*(retract*4.85f)),scale(V{1-.55f*retract,1,1}));
                list.push_back({Gear,mul(flight,gear)});
            }
            if(g.phase){
                eye=pos+V{-g.input*5,19,57};aim=pos+V{g.input*4,-2+g.pitch*3,-25};lens=59;
                if(g.held[11]){
                    eye=pos+V{-42,17,-56};aim=pos+V{0,1,1};lens=46;
                }
            }
        }
        if(g.phase)return;
    }else if(g.map==10){
        put(Sam,V{0,1,-4.24});
        if(g.phase==2)for(int j=0;j<36;j++){
            float a=t*1.75f+j*2.4f,r=1.95f+.24f*sinf(3*t+j);
            block(V{6+r*cosf(a),3+r*sinf(a),-4.9f+.87f*cosf(a*3)},V{.059,.083,.15},j%4?cyan:rose,a);
        }
        if(g.phase==2)for(int j=0;j<8;j++)ring(V{6,3,-4-j*.22f},1.6f+.24f*sinf(4*t+j*.5f));
        if(g.phase==1){eye=V{.2f*sin(t),2.67,-2.4};aim=V{0,2.4,-4.24};lens=47;return;}

    }else{
        put(Papa,V{0,1,-6.8},0,1.34);
        for(int i=g.progress;i<3;i++){
            V p=Game::seals[i]+up*2.4f;
            block(p,V{.85,.85,.85},amber,t*1.7f);
            block(p+up*.72f,V{.18,.88,.18},ivory);
            block(p+up*.8f,V{.61,.17,.17},ivory);
        }
        if(g.phase==2||g.mode==Results){
            player=V{-1.36,1.04,-4};
            block(player+up*2.04f,V{.52,.38,.52},ivory);
            block(player+up*2.27f,V{.42,.15,.42},amber);
            block(player+up*2.48f,V{.065,.36,.065},amber);
            block(player+up*2.52f,V{.26,.06,.065},amber);
            for(int j=0;j<g.ovens;j++){
                V p={.75f+j*1.47f,1.66,-3.72};
                block(p,V{1.36,1.29,1.32},0x633f3a);
                block(p+V{0,0,.68},V{1.08,.72,.07},0x211323);
                block(p+V{0,.445,.69},V{1.27,.23,.09},0xb78855);
                for(float d:{-.48f,.48f})block(p+V{d,.445,.75},V{.118,.119,.078},ivory);
                block(p+V{0,.44,.75},V{.33,.092,.057},0xffbd36);
                block(p+V{0,.188,.77},V{.88,.059,.14},0xdfbd8b);
                block(p+V{0,-.19,.73},V{.76,.19f+.12f*sinf(t*8+j),.05},0xff6824);
            }
            for(int j=0;j<g.stock;j++){
                V p={.37f+(j%6)*.6f,2.43f+(j/6)*.38f,-3.58};
                block(p,V{.53,.29,.55},0xb86a23);block(p+up*.15f,V{.54,.035,.56},0xdcd1aa);
                block(p+V{0,0,.28},V{.51,.13,.02},0xe5bd69);
            }
            eye=V{.4,4.35,2.2};aim=V{.35,2.16,-4.8};lens=54;
        }else if(g.phase==1&&simd_distance(g.foot,g.chapterGoal())<2){
            eye=V{.36,3.47,-4.83};aim=V{0,3,-6.8};lens=46;return;
        }
    }
    if(!(g.map==11&&g.phase==2)){
        float angle=(g.map==9?.27f:.43f)+g.viewTilt;
        V back=-g.forwardFoot()*cosf(angle)+up*sinf(angle);
        aim=player+up*1.32f;
        float distance=g.map==9?5.7f:6.4f;
        if(g.map==9&&back.x>0)distance=min(distance,(-3.05f-player.x)/back.x);
        eye=aim+back*max(1.15f,distance);lens=64;
    }
    float swing=g.gait*sinf(g.stride);
    player.y+=.045f*swing*swing;
    list.push_back({Shade,mul(trans(player+up*(.018f-.045f*swing*swing)),scale(V{.44,.44,.24}))});
    M body=mul(trans(player),turn(g.map==11&&g.phase==2?0:g.walkAngle));
    list.push_back({Dancer,body});
    for(float side:{-1.f,1.f})list.push_back({Stride,mul(body,mul(trans(V{side*.124f,.83,0}),turn(side*.51f*swing,V{1,0,0})))});
    if(g.phase!=2||g.map==10){
        V goal=g.chapterGoal()+up*(g.map==9?2.12f:1.09f);
        for(int j=0;j<24;j++)block(goal+V{1.62f*cosf(j*tau/24),0,1.62f*sinf(j*tau/24)},V{.26,.077,.26},amber);
    }
}
