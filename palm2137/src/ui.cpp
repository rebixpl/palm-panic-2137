#include "ui.hpp"
namespace {
#ifdef _WIN32
constexpr const char* fullscreenKey="Alt";
#else
constexpr const char* fullscreenKey="Cmd";
#endif
constexpr int ink=0x091426,slate=0x14263d,muted=0xb3c7da,sea=0x49f6ce,lemon=0xffdb53,cream=0xfffbef,red=0xff4362;
constexpr int optionStep=52;
constexpr int navKeys[]={5,40,31};
const Track& preview(int id){
    static const auto circuits=[](){array<Track,4> a;for(int i=0;i<4;i++)a[i].make(i);return a;}();
    return circuits[id];
}
}
void Game::click(float x,float y){
    if(y>=26&&y<88&&x>=408&&x<1098){key(navKeys[int((x-408)/230)]);return;}
    if(page!=Home){
        if(y>686){key(x>880?36:53);return;}
        if(page==MapPage&&x>=105&&x<1335&&y>=205&&y<636){cursor=(x-105)/410;key(36);}
        if(page==Jobs&&x>115&&x<1325&&y>=210&&y<660){cursor=(y-210)/50;key(36);}
        if(page==Options&&x>244&&x<1196&&y>=202&&y<202+optionCount*optionStep){cursor=(y-202)/optionStep;setting(x<720?-1:1);}
        return;
    }
    if(mode==Paused){if(y>357&&y<463)key(35);return;}
    if(y>656&&y<749){if(x>1000)key(36);else if(x>50)key(48);}
    if(x>55&&x<460&&y>=205&&y<413){
        profile.car=(y-205)/52;dirty=true;sound(Click);
    }
    if(x>65&&x<415&&y>=542&&y<584){
        profile.paint=int((x-65)/50);dirty=true;sound(Click);
    }
    if(y>=594&&y<630&&x>65&&x<422)key(15);
}
void UI::draw(const Game& g,int width,int height){
    verts.clear();
    MenuLayout layout(width,height);
    sx=2*layout.scale/width;sy=2*layout.scale/height;
    extraX=layout.extraX;extraY=layout.extraY;shiftY=0;
    auto& p=g.profile;
    auto mapView=[&](const Track& track,V2 origin,float extent,int color,bool live=false){
        float minx=999,minz=999,maxx=-999,maxz=-999;
        for(auto& n:track.nodes){
            minx=min(minx,n.p.x);maxx=max(maxx,n.p.x);minz=min(minz,n.p.z);maxz=max(maxz,n.p.z);
        }
        float k=extent/max(maxx-minx,maxz-minz);
        auto at=[&](V a){return origin+V2{a.x-(minx+maxx)*.5f,a.z-(minz+maxz)*.5f}*k;};
        auto mark=[&](float s,int c,float r){
            auto a=at(track.at(s).p);panel(a.x-r-2,a.y-r-2,2*r+4,2*r+4,ink);panel(a.x-r,a.y-r,2*r,2*r,c);
        };
        for(int pass=0;pass<2;pass++)for(int j=0;j<Track::N;j+=5){
            auto a=at(track.nodes[j].p),b=at(track.nodes[(j+5)%Track::N].p);
            line(a,b,(pass?0:5)+(extent>208?7:3.6f),pass?color:ink);
        }
        if(extent>85)mark(0,lemon,5);
        if(!live)return;
        if(!g.chase()&&!g.sailing())for(auto& b:g.bots)mark(b.s,red,3);
        if(g.chase())mark(g.pursuer,red,6);
        if(g.job>=0&&g.job<3&&g.progress<targets[g.job])for(auto& a:track.gates)
            if((a.kind==Paper||a.kind==Stop||(a.kind==Ramp&&g.job==1))&&a.taken<0)mark(a.s,lemon,3.8);
        mark(g.s,sea,6);
    };
    auto checker=[&](int x,int y,int c){
        for(int i=0;i<4;i++)for(int j=0;j<3;j++)if((i+j)%2==0)panel(x+i*12-j*3,y+j*12,12,12,c,1,3);
    };
    auto nav=[&](){
        shiftY=-extraY;
        gradient(-extraX,0,1440+2*extraX,102,ink,.99,.87);
        panel(-extraX,101,1440+2*extraX,1,white,.16);checker(59,34,sea);
        bold(120,32,31,cream,"PALM PANIC");bold(329,32,31,sea,"2137",73);
        for(int i=0;i<3;i++){
            int x=408+i*230;bool active=g.page==i+1;
            card(x+14,28,201,49,active?sea:slate,active?1:.86,10);
            if(active)panel(x+65,98,99,4,sea);
            center(x+114,42,19,active?ink:cream,array<string,3>{"G    MAPY","K    DZIENNIK","O    USTAWIENIA"}[i],173);
        }
        shiftY=0;
    };
    if(g.page!=Home){
        panel(-1000,-1000,3700,2800,ink,.94);nav();
        bool frozen=g.mode==Paused;
        bold(113,124,48,cream,g.page==MapPage?"Wybór trasy":g.page==Jobs?"Dziennik misji":"Ustawienia");
        text(972,146,19,sea,frozen?"GRA WSTRZYMANA":"PALM LAGUNA     /     21:37");
        if(g.page==MapPage){
            for(int i=0;i<3;i++){
                int x=105+i*410;bool on=g.cursor==i;auto& route=preview(i);
                int c=i==0?sea:i==1?lemon:0xff7bad;
                panel(x,205,396,432,on?0x233d57:slate);panel(x,205,396,6,on?c:0x263e58);
                text(x+24,229,18,c,array<string,3>{"01    ZACHÓD SŁOŃCA","02    W SAMO POŁUDNIE","03    PO PÓŁNOCY"}[i]);
                for(int j=0;j<10;j++)panel(x+20+j*39,265,1,239,muted,.09);
                mapView(route,V2{x+198.f,385},213,c);
                bold(x+23,522,28,cream,tracks[i],348);
                text(x+24,565,18,muted,to_string(int(route.length))+" m    /    2 okrążenia");
                text(x+24,599,18,c,p.best[i]?"Rekord    "+timer(p.best[i]):"Brak rekordu");
            }
        }else if(g.page==Jobs){
            for(int i=0;i<=int(size(jobs));i++){
                bool on=i==g.cursor,done=i>0&&(g.done&(1<<(i-1)));int y=210+i*50;
                int c=i==4?red:i==1?lemon:sea;
                panel(115,y,1210,47,on?0x253e59:slate);panel(115,y,on?9:3,47,c);
                bold(145,y+10,26,c,"0"+to_string(i+1));
                bold(219,y+1,23,cream,i?jobs[i-1]:events[p.stage],345);
                text(220,y+29,15,muted,i?details[i-1]:"Fabuła   /   Akt "+to_string(p.stage+1));
                text(592,y+4,19,cream,i?tasks[i-1]:goals[p.stage],468);
                text(593,y+29,15,c,i==8?"VICE CITY    /    WADOWICE 2137":tracks[i>=5?3:i?min(i-1,2):p.stage]);
                center(1191,y+16,17,on?cream:muted,done?"ZALICZONO":g.job==i-1&&(i||g.story)?"AKTYWNA":i==8?"LOT":i>=6?"PIESZO":i==5?"AMFIBIA":i==4?"POŚCIG":"WYBIERZ",175);
            }
        }else{
            const char* labels[]={"Poziom rywali","Wyrównywanie tempa rywali","Czułość kierownicy","Radio","Napisy","Wyciszenie","Licznik FPS","Synchronizacja pionowa","Oszczędzanie energii (30 FPS)"};
            auto state=[](bool yes){return yes?"Wł.":"Wył.";};
            const char* values[]={g.level==0?"Spokojny":g.level==1?"Sportowy":"Ekspert",state(g.rubber),
                g.sensitivity==0?"Niska":g.sensitivity==1?"Średnia":"Wysoka",stations[g.station],state(g.captions),state(g.mute),state(g.stats),state(g.sync),state(g.eco)};
            for(int i=0;i<optionCount;i++){
                int y=202+i*optionStep;bool on=i==g.cursor;
                panel(244,y,952,optionStep-5,on?sea:slate);
                text(274,y+13,22,on?ink:cream,labels[i]);
                center(995,y+13,21,on?ink:sea,string("<     ")+values[i]+"     >",350);
            }
        }
        text(119,707,19,muted,"ESC    Wróć       W S    Wybierz       A D    Zmień");
        panel(909,690,407,58,sea,1,10);
        center(1114,705,23,ink,g.page==Options?"ENTER    ZMIEŃ":frozen?"ENTER    WRÓĆ":"ENTER    WYBIERZ",380);
    }else if(g.mode==Garage){
        nav();auto& spec=cars[p.car];int map=g.route();
        card(44,131,422,503,ink,.91,19);
        panel(72,190,363,1,white,.15);
        bold(71,147,25,cream,"GARAŻ");text(211,155,15,muted,"A D   Wybór       J L   Obrót");
        for(int i=0;i<4;i++){
            int y=205+52*i;bool on=i==p.car;
            card(65,y,380,46,on?sea:slate,on?1:.51,8);
            if(on){
                line({411.f,y+18.f},{418.f,y+25.f},3,ink);
                line({418.f,y+25.f},{430.f,y+13.f},3,ink);
            }
            text(89,y+13,18,on?ink:muted,"0"+to_string(i+1));
            bold(140,y+8,26,on?ink:cream,cars[i].name,258);
        }
        text(73,429,18,cream,spec.tag);text(298,429,18,sea,to_string(int(spec.top*3.6f))+" km/h");
        for(int i=0;i<3;i++){
            float extent=i==0?spec.top/62:i==1?spec.accel/24:spec.turn/1.36f;
            int x=73+i*123;
            text(x,470,16,muted,array<string,3>{"Prędkość","Przysp.","Skręt"}[i]);
            for(int j=0;j<12;j++)panel(x+j*9,500,7,8,j<extent*12?(i==2?lemon:sea):slate);
            panel(x,526,123,1,white,.12);
        }
        for(int i=0;i<=6;i++){
            int x=72+50*i;
            if(p.paint==i)arc(V2{x+18.f,562},20,0,tau,2.4,cream);
            card(x+3,547,30,30,i?paints[i-1]:spec.color,1,14.9f);
        }
        text(73,598,17,cream,"C    Lakier           R    Felgi    "+to_string(p.rim+1)+" / 3");
        shiftY=extraY;
        card(45,655,934,92,ink,.95,15);panel(527,675,1,52,white,.18);mapView(preview(map),V2{108,701},65,sea);
        text(183,668,17,sea,g.job>=0?"MISJA   /   "+string(jobs[g.job]):g.story?"FABUŁA   /   AKT 0"+to_string(map+1):"SZYBKI WYŚCIG");
        bold(182,695,29,cream,tracks[map],345);
        text(555,674,19,cream,g.job>=0?tasks[g.job]:g.story?goals[map]:"W / S    Zmień trasę",400);
        text(555,709,17,muted,g.job>=5?"WASD    Ruch    /    E    Akcja":map==3?"Marina   /   615 m przeprawy   /   1 okrążenie":p.best[map]?"Rekord    "+timer(p.best[map]):"Rekord    --:--.--");
        card(1000,655,396,92,lemon,1,15);bold(1030,669,48,ink,"START");
        card(1244,681,80,40,ink,.12,7);text(1256,691,16,ink,"ENTER");
        float arrow=1343+3*sinf(g.t*3);
        for(float d:{-1.f,1.f})line({arrow,701+12*d},{arrow+12,701},4,ink);
        panel(-extraX,759,1440+2*extraX,51,ink,.91);
        text(55,773,17,cream,"TAB    Zmień tryb       K    Misje       T    Radio   /   "+string(stations[g.station])+"       M    Dźwięk       F    FPS       "+fullscreenKey+" + Enter    Pełny ekran       Q    Wyjdź",1332);
        shiftY=0;
    }
    else if(g.astra()&&g.mode!=Paused)chapter(g);
    else if(g.walking()||g.astra()){
        if(g.mode==Paused){
            panel(-900,-900,3400,2900,ink,.8);nav();
            center(720,277,64,cream,"PAUZA",700);
            center(720,393,24,sea,"P   Wznów     /     R   Od nowa     /     ESC   Garaż",810);
        }else if(g.mode==Results){
            panel(68,122,590,272,ink,.96);
            text(104,155,20,sea,"PALM PANIC    /    FIKCJA SATYRYCZNA");
            bold(101,194,44,cream,g.job==5?"Jeffrey uratowany!":"Akta w taksówce!",510);
            text(104,263,21,lemon,g.job==5?"DJ Hawking znalazł przejście pod sceną.":"Vice City. Janek doliczył bagaż.",505);
            bold(104,322,25,sea,g.job==5?"ENTER    ZEJDŹ DO LOCHÓW":"ENTER    LOT 2137");
        }else if(g.intro()){
            panel(-500,-600,2440,665,ink);panel(-500,748,2440,700,ink);
            text(60,22,18,sea,"LITTLE SAINT JAMES    /    FIKCJA SATYRYCZNA");
            text(1190,22,18,cream,"ENTER    POMIŃ");
        }else{
            panel(40,38,478,116,ink,.94);panel(40,38,6,116,sea);
            string title=g.map==8?"VICE CITY   /   PORT":g.map==6?"EPSTEIN FILES   /   LOCHY":g.phase?"02   /   ESKORTA":"01   /   DIDDY OIL PARTY";
            string goal=g.map==8?(g.hidden>=Game::hideTime?"Dotrzyj do białej taksówki":g.covered()?"Zostań na polu, aż pasek się zapełni":"Stań na zielonym polu na 2 sekundy"):
                g.phase==2?"Wejdź do różowej bramy":g.phase==1?"Podejdź do Jeffreya":
                string(g.map==6?"E    Zabierz teczki    ":"E    Polej parkiety    ")+to_string(g.progress)+" / 3";
            bold(64,53,24,sea,title,423);text(64,97,23,cream,goal,430);
            if(g.map==8){
                panel(64,134,424,8,0x354865);
                panel(64,134,424*g.hidden/Game::hideTime,8,sea);
            }
            panel(1001,38,399,85,ink,.91);
            text(1021,49,18,cream,"WASD   Spacja   Mysz / J L  Kamera");
            text(1021,81,18,lemon,g.map==5?(g.refill>0?"E    Olejek się uzupełnia":"E    Olejek / poślizg FBI"):g.map==6?"E    Weź akta":"Omijaj czerwone kręgi patrolu");
            if(g.map==5){
                panel(1021,109,352,5,0x354865);
                panel(1021,109,352*(1-g.refill/Game::oilDelay),5,sea);
                int pursuit=0;
                for(auto& a:g.agents)pursuit+=a.chasing;
                if(pursuit){
                    panel(591,93,258,37,ink,.94);
                    center(720,100,18,0xff5577,"POŚCIG FBI    /    "+to_string(pursuit),230);
                }
            }
            V to=g.objective()-g.foot;
            if(g.map==8&&g.covered()&&g.hidden<Game::hideTime){
                char countdown[48];
                snprintf(countdown,sizeof countdown,"UKRYCIE    %.1f s",Game::hideTime-g.hidden);
                center(720,57,22,sea,countdown,295);
            }else center(720,57,22,lemon,"CEL    "+to_string(int(ceil(simd_length(to))))+" m",295);
            if(g.toast){panel(500,162,440,45,ink,.9);center(720,171,20,lemon,g.notice,412);}
        }
    }
    else if(g.flyover()){
        panel(45,626,522,140,ink,.91);
        panel(45,626,6,140,sea);
        text(73,642,19,sea,"ETAP  02    /    WYSPA EPSTEINA");
        bold(71,673,40,cream,"LITTLE SAINT JAMES");
        text(73,724,20,lemon,"1 okrążenie    /    "+to_string(int(g.road.length))+" m    /    Wygraj wyścig");
    }
    else if(g.mode==Race||g.mode==Paused){
        card(37,34,294,89,ink,.88);
        if(g.sailing()){
            bold(58,45,22,sea,"AMFIBIA    /    ETAP 1");
            text(58,81,21,cream,string(g.map==7?"Do miasta    ":"Do wyspy    ")+to_string(int(ceil(g.road.length-g.s)))+" m");
        }else if(g.chase()){
            bold(60,46,22,cream,"GEORGE DROID");
            for(int i=0;i<3;i++)panel(61+i*84,90,75,12,g.hull>i?red:slate);
            panel(37,124,294,41,slate);text(58,133,19,cream,"Dystans do bossa    "+to_string(int(max(0.f,g.s-g.pursuer)))+" m",257);
        }else{
            bold(57,36,63,sea,to_string(g.position));bold(110,66,25,cream,"/ 6");
            panel(172,51,1,53,white,.22);
            text(199,49,15,sea,"OKRĄŻENIE");bold(202,71,29,cream,to_string(g.lap())+" / "+to_string(g.laps));
        }
        float clockX=g.chase()?48.f:g.inside()?511.f:559.f,clockY=g.chase()?264.f:27.f;
        card(clockX,clockY,322,67,ink,.84);center(clockX+161,clockY+10,35,cream,timer(g.time),235);
        float fraction=clamp(g.s/(g.laps*g.road.length),0.f,1.f);
        panel(clockX+18,clockY+57,286,3,slate);panel(clockX+18,clockY+57,286*fraction,3,sea);
        if(g.sailing()){
            float y=g.inside()?415:80;
            panel(1198,y,202,157,ink,.84);
            text(1214,y+12,16,sea,"TOR WODNY");
            for(auto& gate:g.road.gates){
                float ahead=gate.s-g.s;
                if(ahead<0||ahead>137)continue;
                float px=1299+gate.x*3.7f,py=y+128-ahead*.65f;
                for(float dx:{-20.f,20.f})panel(px+dx-3,py,6,10,lemon);
                panel(px-17,py+4,34,2,sea);
            }
            panel(1294+g.x*3.7f,y+127,10,13,cream);
        }else if(g.inside()){
            card(1238,414,163,162,ink,.71,20);
            mapView(g.road,V2{1319,495},121,cream,true);
        }else{
            card(1198,76,200,209,ink,.74,26);
            mapView(g.road,V2{1297,175},151,cream,true);
        }
        if(g.job>=0){
            int y=g.chase()?172:130;
            panel(37,y,318,82,ink,.91);
            text(58,y+10,18,lemon,g.chase()?"UCIECZKA Z BANKU":jobs[g.job]);
            string goal=g.chase()?"Do mostu    "+to_string(int(max(0.f,g.road.length-g.s)))+" m":to_string(g.progress)+" / "+to_string(targets[g.job]);
            if(g.job==4)goal=g.sailing()?"Bramki   "+to_string(g.buoys)+" / 5    /    3 dają nitro":"Etap 2    /    Zajmij 1. miejsce";
            if(g.map==7)goal="Wracaj z aktami do Vice City";
            if(g.job==0){
                int secs=min(59,int(g.time));
                goal+=g.progress==3?"    Do mety":string("    21:36:")+(secs<10?"0":"")+to_string(secs);
            }
            if(g.job==1)goal+="    Lądowania";
            if(g.job==2){
                bool near=false;
                for(auto& gate:g.road.gates)if(gate.kind==Stop&&gate.taken<0&&abs(remainderf(gate.s-g.s,g.road.length))<30)near=true;
                goal+=near?"    H   TERAZ!":"    Przystanki";
            }
            bold(58,y+38,23,cream,goal,278);
        }
        if(g.warning>0&&g.mode==Race){
            panel(544,36,352,48,red,.95,9);
            center(720,46,24,cream,abs(g.x-g.lane)<3.15f?"ZMIEŃ PAS!":"TRZYMAJ PAS",466);
            for(int i=0;i<3;i++)panel(572+i*102,92,92,11,g.lane==(i-1)*5?red:sea);
        }else if(g.toast){
            if(g.job==0){panel(37,218,318,43,ink,.94);center(196,228,19,lemon,g.notice,292);}
            else {float y=g.chase()?35:g.inside()?163:123;panel(491,y,448,48,ink,.9,10);center(720,y+8,25,lemon,g.notice,420);}
        }
        if(g.inside()){
            panel(1201,679,200,83,ink,.91);
            panel(1213,694,43,51,sea);
            center(1235,703,28,ink,to_string(g.gear),38);
            bold(1268,686,41,cream,to_string(int(g.v*3.6f)),105);
            text(1272,732,15,sea,"km/h");
            panel(1211,753,176*min(g.rpm/7300.f,1.f),4,g.shift?lemon:sea);
        }else{
            V2 dial={1274,692};
            float rpm=g.sailing()?clamp(g.v/55,0.f,1.f):clamp(g.rpm/7300.f,0.f,1.f);
            float start=PiF*.91f,span=PiF*1.18f;
            card(1154,579,240,191,ink,.85,31);
            arc(dial,94,start,span,7,0x35485d);
            arc(dial,94,start,span*rpm,7,g.boost?lemon:sea);
            arc(dial,94,start+span*.85f,span*.15f,7,red);
            for(int i=0;i<=32;i++){
                float angle=start+span*i/32;
                V2 r={cosf(angle),sinf(angle)};
                line(dial+r*85,dial+r*(i%4?81.f:74.f),i%4?1.3f:2.5f,i>=28?red:muted);
            }
            float needle=start+span*rpm;
            V2 d={cosf(needle),sinf(needle)};
            line(dial+d*73,dial+d*102,3,white);
            center(1274,640,65,cream,to_string(int(g.v*3.6f)),160);
            text(1235,718,17,muted,"km/h");
            card(1292,715,29,27,sea,1,6);
            center(1306,718,17,ink,g.sailing()?"A":to_string(g.gear),23);
        }
        card(38,656,279,113,ink,.88);
        if(g.item)bold(60,672,23,lemon,string("E    ")+powers[g.item],235);
        else text(60,674,19,muted,g.sailing()?"Płyń między bojami":g.chase()?"Łup na pokładzie":"?    Zbierz skrzynkę");
        panel(56,710,241,1,muted,.36);
        text(60,725,19,sea,g.chase()?"B    Spójrz w tył":g.horn?"H    Klakson za "+to_string(int(ceil(g.horn)))+" s":"H    Klakson gotowy");
        if(g.shield)bold(g.inside()?1210:1164,g.inside()?611:539,22,sea,"OSŁONA    "+to_string(int(ceil(g.shield)))+" s");
        if(g.charge){panel(540,611,360,10,ink);panel(540,611,360*g.charge/1.7f,10,g.charge>.42?lemon:sea);}
        if(g.call>0){
            panel(37,150,293,119,ink,.95);
            bold(58,162,20,sea,"CENTRALA   /   "+to_string(int(ceil(g.call)))+" s");
            text(58,198,18,cream,"1     Kacper   /   Nitro");
            text(58,229,18,cream,"2     Iga   /   Immunitet");
        }
        if(g.count>0&&g.count<=3){
            center(720,206,117,ink,to_string(int(ceil(g.count))),190);
            center(716,199,117,lemon,to_string(int(ceil(g.count))),190);
            panel(342,560,755,54,ink,.94,11);
            center(720,574,21,cream,g.sailing()?"W    GAZ      A D    STER      S    HAMULEC      C    KAMERA":"W S   GAZ / HAMULEC    A D   SKRĘT    SPACJA   POŚLIZG    C   KAMERA",708);
        }
        if(g.mode==Paused){
            panel(-900,-900,3400,2900,ink,.8);nav();
            center(720,226,86,cream,"PAUZA",700);
            panel(488,359,454,76,sea,1,13);center(720,379,31,ink,"P    WZNÓW",410);
            center(720,485,25,lemon,"R    OD NOWA      ESC    GARAŻ",800);
            center(720,554,19,cream,"SPACJA   POŚLIZG      E   BONUS      H   KLAKSON      T   RADIO      B   WIDOK W TYŁ      C   KAMERA",1110);
        }
    }else{
        bool brief=g.mode==Brief;
        panel(38,103,549,416,ink,.94);panel(38,103,7,416,g.chase()?red:sea);
        text(71,138,20,sea,g.job>=0?details[g.job]:g.story?"OSTATNI KURS    /    AKT  0"+to_string(g.map+1):"SZYBKI WYŚCIG");
        bold(68,184,54,cream,brief?(g.job>=0?jobs[g.job]:events[g.map]):g.won?(g.chase()?"Wielka ucieczka!":"Cel osiągnięty!"):(g.chase()?"Dopadł cię!":"Spróbuj ponownie"),490);
        bold(70,267,28,lemon,tracks[g.map]);
        text(71,316,22,cream,brief?(g.job>=0?tasks[g.job]:goals[g.map]):(g.chase()?"Wytrzymałość   "+to_string(g.hull)+"/3":"Miejsce  "+to_string(g.position)+"/6")+"     "+timer(g.time),483);
        string info=g.chase()?"E    8 sekund osłony     /     B    Widok w tył":g.job==2?"H    Klakson do 30 m od przystanku":g.job==0?"Start 21:36   /   Potem dowieź papier do mety":g.job>=0?"Zalicz cel i dojedź do mety":"2 okrążenia    /    5 rywali";
        if(!brief)info=g.job>=0?(g.won?"Misja zaliczona":g.job==0&&g.time>=60?"Minęła 21:37":"Cel niezrealizowany"):g.newBest?"Nowy rekord trasy!":"Rekord   "+timer(p.best[g.map]);
        if(g.job==4)info=brief?"Janek: Kurs na wyspę? A kto zapłaci za prom?":g.won?"Paragon zniknął. Na szczęście mamy kopię.":"Spróbuj od startu na wyspie.";
        text(71,358,19,sea,info,482);
        panel(67,425,467,57,lemon,1,10);
        bold(92,437,24,ink,brief?"ENTER     RUSZAJ":g.job==4&&g.won?"ENTER    IDŹ NA IMPREZĘ":(g.story||g.job>=0)&&!g.won?"ENTER     SPRÓBUJ ZNOWU":g.story&&g.map<2?"ENTER     NASTĘPNY AKT":"ENTER     GARAŻ",420);
    }
    if(g.job>=4&&g.job<=6&&g.mode!=Garage){
        text(42,781,14,cream,"© OpenStreetMap contributors  /  openstreetmap.org/copyright",480);
    }
    if(g.captions&&g.astra()&&(g.mode==Race||g.mode==Results)&&g.radio>0&&g.dub>=0){
        auto& line=chapterLines[g.dub];
        card(258,673,924,93,0x091426,.90,14);
        bold(283,684,18,sea,line.who);text(283,715,24,cream,line.line,865);
    }
    if(g.captions&&g.radio>0&&g.talk>=0&&g.mode!=Paused){
        auto& l=speech[g.talk];
        vector<string> rows;string line,words=l.line;
        for(size_t i=0;i<words.size();){
            size_t end=words.find(' ',i);string word=words.substr(i,end-i);
            string next=line.empty()?word:line+" "+word;
            if(label(0,0,20,cream,next,false,1500,true)>703&&!line.empty()){rows.push_back(line);line=word;}else line=next;
            if(end==string::npos)break;
            i=end+1;
        }
        rows.push_back(line);
        float h=49+26*rows.size(),y=g.inside()?802-h:769-h;
        card(337,y,757,h,ink,.92,14);
        bold(362,y+9,16,sea,l.who);
        for(int i=0;i<int(rows.size());i++)text(362,y+34+26*i,20,cream,rows[i],704);
    }
    if(g.mode==Garage||g.mode==Paused||g.page!=Home)shiftY=-extraY;
    if(g.stats){
        char b[100];snprintf(b,sizeof b,"%.0f FPS     %.1f ms     %s",g.fps,g.ms,g.eco?"ECO 30":g.sync?"SYNCH.":"VSYNC WYŁ.");
        float y=g.inside()?172.f:g.walking()&&g.mode==Race&&!g.intro()?130.f:33.f;
        card(1112,y,285,34,ink,.86,8);text(1124,y+7,17,sea,b,260);
    }
    if(g.mute)text(1130,10,14,cream,"WYCISZONO");
}
