#include "ui.hpp"
void UI::draw(const Game& g,int width,int height){
    verts.clear();float factor=min(width/1440.f,height/810.f);sx=2*factor/width;sy=2*factor/height;
    if(g.mode==Garage){
        auto &p=g.profile;auto& spec=cars[p.car];int map=g.story?p.stage:p.map;
        panel(62,46,74,6,mint,1,2);panel(144,46,29,6,pink,1,2);
        text(186,36,19,mint,"OSTATNI KURS   /   21:37");
        bold(64,65,112,0x331341,"PALM");bold(56,58,112,white,"PALM");
        bold(56,157,127,0x351438,"PANIC");bold(49,147,127,gold,"PANIC");
        panel(56,306,416,2,white,.43);
        text(58,325,17,mint,"GARAŻ     /     0"+to_string(p.car+1)+"   Z   04");
        bold(56,352,46,white,spec.name,440);
        text(60,409,20,white,spec.tag);
        for(int i=0;i<3;i++){
            int y=458+32*i;float extent=i==0?spec.top/62:i==1?spec.accel/24:spec.turn/1.36f;
            text(60,y-6,17,white,vector<string>{"Prędkość","Przyspieszenie","Skręt"}[i]);
            panel(213,y+2,231,8,white,.21,2);
            panel(213,y+2,231*extent,8,i==1?gold:mint,1,2);
        }
        for(int i=0;i<=6;i++){
            int x=65+42*i;
            if(p.paint==i)panel(x-4,568,36,31,white,1,5);
            panel(x,572,28,23,i?paints[i-1]:spec.color,1,5);
        }
        text(376,574,16,white,"C   Lakier");
        text(60,614,17,white,"A D   Auto       R   Felgi  "+to_string(p.rim+1)+"/3       J L   Obrót");
        panel(51,662,885,83,dark,.94,16);panel(51,662,6,83,mint,1,16);
        text(86,675,16,mint,g.story?"FABUŁA     /     AKT  0"+to_string(map+1):"SZYBKI WYŚCIG     /     TRASA  0"+to_string(map+1));
        bold(83,697,31,white,tracks[map]);
        text(492,678,18,white,g.story?goals[map]:"W / S    Zmień trasę");
        text(492,707,17,0x9baccd,p.best[map]?"Rekord   "+timer(p.best[map]):"Rekord   --:--.--");
        panel(975,662,398,83,gold,1,16);
        bold(1014,673,47,dark,"START");text(1256,695,19,dark,"ENTER  >");
        text(60,765,17,white,"TAB   Zmień tryb       W / S   Wybierz trasę       M   Dźwięk       F   FPS       V   VSync       Cmd + Enter   Pełny ekran       Q   Wyjdź",1310);
    }else if(g.mode==Race||g.mode==Paused){
        panel(32,32,211,88,dark,.92,15);
        bold(57,32,68,gold,to_string(g.position));bold(111,62,31,white,"/ 6");
        text(177,70,17,mint,"POZ.");
        panel(31,130,207,36,pink,1,9);bold(55,134,22,white,"OKR.   "+to_string(g.lap())+" / 2");
        panel(601,31,230,51,dark,.89,12);center(721,37,32,white,timer(g.time),201);
        auto map=[&](V a){return V2{1306,196}+V2{a.x,a.z}*.367f;};
        auto& road=g.road;
        for(int k=0;k<2;k++)for(int j=0;j<Track::N;j+=5){
            auto a=map(road.nodes[j].p),b=map(road.nodes[(j+5)%Track::N].p);
            line(a,b,k?3.5f:9.f,k?white:dark);
        }
        for(auto& b:g.bots){auto p=map(road.at(b.s).p);panel(p.x-4,p.y-4,8,8,pink);}
        V2 current=map(road.at(g.s).p);panel(current.x-8,current.y-8,16,16,dark);panel(current.x-5,current.y-5,10,10,mint);
        panel(1091,668,294,94,dark,.93,21);
        bold(1126,668,76,white,to_string(int(g.v*3.6f)));bold(1300,716,23,mint,"KM/H");
        panel(1093,758,290*min(g.v/77.f,1.f),5,g.boost?gold:mint);
        panel(44,685,303,76,dark,.94,16);
        if(g.item)bold(72,706,24,gold,string("E    ")+powers[g.item],252);
        else text(74,710,20,white,"?    Zbierz skrzynkę");
        panel(59,638,232,37,g.horn?dark:mint,1,7);
        bold(76,644,19,g.horn?white:dark,g.horn?"H   GĘŚ  /  "+to_string(int(ceil(g.horn)))+" s":"H   GĘŚ GOTOWA");
        if(g.shield)bold(1107,616,23,mint,"IMMUNITET   "+to_string(int(ceil(g.shield)))+" s");
        if(g.charge){panel(540,665,360,12,dark);panel(540,665,360*g.charge/1.7f,12,g.charge>.42?gold:mint);center(720,626,27,white,"DRIFT",240);}
        if(g.toast){panel(491,123,448,48,dark,.88,10);center(720,131,25,gold,g.notice,420);}
        if(g.call>0){
            panel(42,221,290,122,dark,.94,11);
            bold(69,234,20,mint,"RADIO    /    "+to_string(int(ceil(g.call)))+" s");
            text(67,272,18,white,"1     Kacper   /   Nitro");
            text(67,305,18,white,"2     Iga   /   Immunitet");
        }
        if(g.count>0){
            center(720,205,127,dark,to_string(int(ceil(g.count))),190);
            center(716,198,127,gold,to_string(int(ceil(g.count))),190);
            panel(351,580,735,58,dark,.9,11);
            center(720,595,22,white,"W   GAZ     S   HAMULEC     A D   SKRĘT     SPACJA   DRIFT",685);
        }
        if(g.mode==Paused){
            panel(-900,-900,3400,2900,dark,.72);
            center(720,262,93,white,"PAUZA",700);
            center(720,411,26,gold,"P   WZNÓW      R   RESTART      ESC   GARAŻ",800);
            center(720,468,20,mint,"SPACJA   DRIFT       E   BONUS       H   KLAKSON",790);
        }
    }else{
        bool brief=g.mode==Brief;
        panel(0,68,617,428,dark,.93,37);
        text(62,108,20,mint,g.story?"OSTATNI KURS    /    AKT  0"+to_string(g.map+1):"SZYBKI WYŚCIG");
        bold(56,154,62,white,brief?events[g.map]:g.won?(g.map==2&&g.story?"Słońce wraca!":"Cel osiągnięty!"):"Meta",512);
        bold(60,253,32,gold,tracks[g.map]);
        text(61,309,25,white,brief?goals[g.map]:"Miejsce  "+to_string(g.position)+"/6     "+timer(g.time));
        text(62,353,19,mint,brief?"2 okrążenia    /    5 rywali":g.newBest?"Nowy rekord trasy!":"Rekord   "+timer(g.profile.best[g.map]));
        panel(55,414,505,53,gold,1,10);
        bold(84,424,25,dark,brief?"ENTER     RUSZAJ":g.story&&!g.won?"ENTER     SPRÓBUJ ZNOWU":g.story&&g.map<2?"ENTER     NASTĘPNY AKT":"ENTER     GARAŻ");
    }
    if(g.radio>0&&g.talk>=0&&g.mode!=Paused){
        auto& l=speech[g.talk];
        panel(355,697,728,85,dark,.96,14);
        bold(390,705,17,mint,string("RADIO  /  ")+l.who);
        text(388,734,22,white,l.line,667);
    }
    if(g.stats){
        char b[100];snprintf(b,sizeof b,"%.0f FPS     %.1f ms     %s",g.fps,g.ms,g.sync?"SYNC":"FREE");
        panel(1144,27,251,35,dark,.93,8);text(1165,34,17,mint,b,218);
    }
    if(g.mute)text(1017,36,15,white,"WYCISZONO");
}
