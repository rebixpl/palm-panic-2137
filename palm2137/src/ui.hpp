#pragma once
#include "game.hpp"
struct Glyph {V2 point,uv;V4 color;};
// Keep the 16:9 content at uniform scale, docking the menu bars to the viewport.
struct MenuLayout {
    float scale,extraX,extraY;
    MenuLayout(float w,float h):scale(min(w/1440.f,h/810.f)),
        extraX(max(0.f,w/(2*scale)-720)),extraY(max(0.f,h/(2*scale)-405)){}
    void click(Game& g,float x,float y)const{
        x=x/scale-extraX;
        y=y/scale-extraY;
        if(x<0||x>=1440)return;
        if(y+extraY<102)y+=extraY;
        else if(y<102)return;
        else if(g.mode==Garage&&g.page==Home&&y>=650){
            y-=extraY;
            if(y<650)return;
        }
        if(y>=0&&y<810)g.click(x,y);
    }
};
struct UI {
    static constexpr int W=2048,H=4096,cell=96,columns=21;
    static constexpr int white=0xfff8ea, gold=0xffcd39, mint=0x5dffe0, dark=0x101329, pink=0xfe366c;
    vector<Glyph> verts;
    float advances[704]{},sx=1,sy=1,shiftY=0,extraY=0,extraX=0;
    V2 xy(float x,float y){return V2{(x-720)*sx,(405-y-shiftY)*sy};}
    void quad(V2 a,V2 b,V2 c,V2 d,V4 col,V2 uv=V2{-2,-2},V2 size=V2{}){
        Glyph p{a,uv,col},q{b,uv+V2{size.x,0},col},r{c,uv+size,col},s{d,uv+V2{0,size.y},col};
        verts.insert(verts.end(),{p,q,r,r,s,p});
    }
    void panel(float x,float y,float w,float h,int c,float opacity=1,float italic=0){
        quad(xy(x+italic,y),xy(x+w+italic,y),xy(x+w,y+h),xy(x,y+h),vec(rgb(c),opacity));
    }
    void line(V2 a,V2 b,float w,int c){
        V2 d=simd_normalize(b-a);V2 p=V2{-d.y,d.x}*w*.5f;
        quad(xy(a.x+p.x,a.y+p.y),xy(b.x+p.x,b.y+p.y),xy(b.x-p.x,b.y-p.y),xy(a.x-p.x,a.y-p.y),vec(rgb(c),1));
    }
    void gradient(float x,float y,float w,float h,int color,float top,float bottom){
        panel(x,y,w,h,color,top);
        for(int i:{2,3,4})verts[verts.size()-6+i].color.w=bottom;
    }
    void arc(V2 p,float radius,float start,float sweep,float weight,int color){
        int n=max(1,int(abs(sweep)*radius/4));
        auto at=[&](float a){return p+V2{cosf(a),sinf(a)}*radius;};
        if(abs(sweep)<.001f)return;
        for(int i=0;i<n;i++)line(at(start+sweep*i/n),at(start+sweep*(i+1)/n),weight,color);
    }
    void card(float x,float y,float w,float h,int color,float alpha=.92f,float r=12){
        panel(x+r,y,w-2*r,h,color,alpha);
        for(float side:{-1.f,1.f}){
            float cx=side<0?x+r:x+w-r;
            panel(cx+(side<0?-r:0),y+r,r,h-2*r,color,alpha);
            for(float end:{-1.f,1.f}){
                float cy=end<0?y+r:y+h-r;
                auto edge=[&](float a){return xy(cx+side*r*cosf(a),cy+end*r*sinf(a));};
                for(int i=0;i<8;i++)quad(xy(cx,cy),edge(i*PiF/16),edge((i+1)*PiF/16),xy(cx,cy),vec(rgb(color),alpha));
            }
        }
    }
    float label(float x,float y,float size,int color,string_view s,bool title=false,float maxw=1500,bool measure=false){
        float width=0;
        if(!measure&&maxw<1500){float w=label(x,y,size,color,s,title,1500,true);if(w>maxw)size*=maxw/w;}
        float k=size/64;
        for(size_t i=0;i<s.size();i++){
            int u=(unsigned char)s[i];
            if(u>127&&i+1<s.size())u=((u&31)<<6)|(s[++i]&63);
            if(u<32||u>383)continue;
            int id=u-32+(title?352:0);
            float a=x+width-k*9,b=y-k*10,h=cell*k;
            if(!measure)quad(xy(a,b),xy(a+h,b),xy(a+h,b+h),xy(a,b+h),vec(rgb(color),1),
                V2{float((id%columns)*cell)/W,float((id/columns)*cell)/H},V2{float(cell)/W,float(cell)/H});
            width+=advances[id]*k;
        }
        return width;
    }
    void text(float x,float y,float size,int c,const string& s,float w=1500){label(x,y,size,c,s,false,w);}
    void bold(float x,float y,float size,int c,const string& s,float w=1500){label(x,y,size,c,s,true,w);}
    void center(float x,float y,float size,int c,const string& s,float w){
        float width=min(w,label(x,y,size,c,s,true,1500,true));bold(x-width/2,y,size,c,s,w);
    }
    string timer(float t){
        char b[64];snprintf(b,64,"%02d:%02d.%02d",int(t)/60,int(t)%60,int(t*100)%100);return b;
    }
    void chapter(const Game&);
    void draw(const Game&,int,int);
};
