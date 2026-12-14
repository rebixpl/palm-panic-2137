#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#define UNICODE
#define _UNICODE
#define _WIN32_WINNT 0x0A00
#include <windows.h>
#include <windowsx.h>
#include <shlobj.h>
#include <chrono>
#include "../src/frame_pacer.hpp"
#include <iomanip>
#include "renderer.hpp"
#include "sound.hpp"
#include "../src/checks.hpp"

static int inputKey(WPARAM key){
    switch(key){
        case 'A':return 0; case 'S':return 1; case 'D':return 2; case 'F':return 3;
        case 'H':return 4; case 'G':return 5; case 'C':return 8; case 'V':return 9;
        case 'B':return 11;case 'Q':return 12;case 'W':return 13;case 'E':return 14;
        case 'R':return 15;case 'T':return 17;case '1':return 18;case '2':return 19;
        case '3':return 20;case '7':return 26;
        case 'O':return 31;case 'P':return 35;case 'L':return 37;case 'J':return 38;
        case 'K':return 40;case 'M':return 46;
        case VK_RETURN:return 36;case VK_TAB:return 48;case VK_SPACE:return 49;
        case VK_ESCAPE:return 53;case VK_F11:return 103;
        case VK_LEFT:return 123;case VK_RIGHT:return 124;case VK_DOWN:return 125;case VK_UP:return 126;
        default:return -1;
    }
}
static LRESULT CALLBACK eventsProc(HWND window,UINT msg,WPARAM key,LPARAM data){
    auto game=reinterpret_cast<Game*>(GetWindowLongPtrW(window,GWLP_USERDATA));
    if(!game)return DefWindowProcW(window,msg,key,data);
    auto& g=*game;
    switch(msg){
        case WM_CLOSE:g.exit=true;return 0;
        case WM_ERASEBKGND:return 1;
        case WM_KILLFOCUS:g.pause();return 0;
        case WM_GETMINMAXINFO:reinterpret_cast<MINMAXINFO*>(data)->ptMinTrackSize={800,450};return 0;
        case WM_SYSKEYDOWN:
            if(key==VK_RETURN){if(!(data&(1L<<30)))g.full=true;return 0;}
            break;
        case WM_KEYDOWN:case WM_KEYUP:case WM_SYSKEYUP:{
            int code=inputKey(key);
            if(code<0)break;
            if(msg!=WM_KEYDOWN)g.held[code]=false;
            else if(!(data&(1L<<30))){g.held[code]=true;g.key(code);}
            return 0;
        }
        case WM_MOUSEMOVE:{
            static POINT last{};
            POINT point={GET_X_LPARAM(data),GET_Y_LPARAM(data)};
            if(g.onFoot()&&GetCapture()==window&&(key&MK_LBUTTON))
                g.lookFoot((point.x-last.x)*.006f,(point.y-last.y)*.005f);
            last=point;
            return 0;
        }
        case WM_LBUTTONUP:
            if(GetCapture()==window)ReleaseCapture();
            return 0;
        case WM_LBUTTONDOWN:
            if(g.onFoot()){SetCapture(window);return 0;}
            if(g.mode==Garage||g.mode==Paused){
                RECT rect;GetClientRect(window,&rect);
                if(rect.right>0&&rect.bottom>0)
                    MenuLayout(rect.right,rect.bottom).click(g,GET_X_LPARAM(data),GET_Y_LPARAM(data));
            }
            return 0;
    }
    return DefWindowProcW(window,msg,key,data);
}
static void fullscreen(HWND window){
    static WINDOWPLACEMENT saved={sizeof(WINDOWPLACEMENT)};
    if(GetWindowLongW(window,GWL_STYLE)&WS_OVERLAPPEDWINDOW){
        MONITORINFO m{sizeof(MONITORINFO)};
        GetWindowPlacement(window,&saved);
        GetMonitorInfoW(MonitorFromWindow(window,MONITOR_DEFAULTTONEAREST),&m);
        RECT r=m.rcMonitor;
        SetWindowLongW(window,GWL_STYLE,WS_VISIBLE|WS_POPUP);
        SetWindowPos(window,HWND_TOP,r.left,r.top,r.right-r.left,r.bottom-r.top,SWP_FRAMECHANGED);
    }else{
        SetWindowLongW(window,GWL_STYLE,WS_VISIBLE|WS_OVERLAPPEDWINDOW);
        SetWindowPlacement(window,&saved);
        SetWindowPos(window,nullptr,0,0,0,0,SWP_FRAMECHANGED|SWP_NOMOVE|SWP_NOSIZE|SWP_NOZORDER);
    }
}
static fs::path saveFile(){
    PWSTR dir=nullptr;
    check(SHGetKnownFolderPath(FOLDERID_LocalAppData,0,nullptr,&dir),"Profil użytkownika");
    fs::path home=dir;CoTaskMemFree(dir);
    return home/L"Palm Panic 2137"/L"profil.txt";
}
static void profile(Game& g,const fs::path& file,bool save){
    if(save){
        fs::create_directories(file.parent_path());
        auto tmp=file;tmp+=L".tmp";
        ofstream f(tmp);
        auto& p=g.profile;
        f<<p.stage<<' '<<p.car<<' '<<p.paint<<' '<<p.rim<<' '<<p.map<<' '<<setprecision(9);
        for(float t:p.best)f<<t<<' ';
        f<<g.level<<' '<<g.sensitivity<<' '<<g.station<<' '<<g.done<<' '<<g.rubber<<' '
         <<g.stats<<' '<<g.sync<<' '<<g.mute<<' '<<g.captions<<' '<<g.eco<<'\n';
        f.close();
        if(!f||!MoveFileExW(tmp.c_str(),file.c_str(),MOVEFILE_REPLACE_EXISTING))
            throw runtime_error("Nie udało się zapisać profilu.");
        g.dirty=false;
    }else{
        Profile p;Settings s;ifstream f(file);
        f>>p.stage>>p.car>>p.paint>>p.rim>>p.map;
        for(float& t:p.best){f>>t;if(!(t>=0&&t<1e6f))return;}
        f>>s.level>>s.sensitivity>>s.station>>s.done>>s.rubber>>s.stats>>s.sync>>s.mute>>s.captions;
        if(f&&unsigned(p.stage)<3&&unsigned(p.car)<4&&unsigned(p.paint)<7&&unsigned(p.rim)<3&&
           unsigned(p.map)<3&&unsigned(s.level)<3&&unsigned(s.sensitivity)<3&&unsigned(s.station)<3&&unsigned(s.done)<(1u<<size(jobs))){
            bool eco=false;
            g.eco=(f>>eco)&&eco; // Older profiles end after captions.
            g.profile=p;static_cast<Settings&>(g)=s;
        }
    }
}
static HWND createWindow(HINSTANCE app,Game& g){
    WNDCLASSW cls{};cls.hInstance=app;cls.lpszClassName=L"PalmPanic2137";cls.lpfnWndProc=eventsProc;
    cls.hCursor=LoadCursorW(nullptr,IDC_ARROW);cls.hIcon=LoadIconW(nullptr,IDI_APPLICATION);
    if(!RegisterClassW(&cls))throw runtime_error("Rejestracja okna");
    RECT desktop{};SystemParametersInfoW(SPI_GETWORKAREA,0,&desktop,0);
    int w=min({1440L,(desktop.right-desktop.left)*9/10,(desktop.bottom-desktop.top)*8/5});
    RECT rect{0,0,w,w*9/16};AdjustWindowRect(&rect,WS_OVERLAPPEDWINDOW,FALSE);
    int width=rect.right-rect.left,height=rect.bottom-rect.top;
    HWND hwnd=CreateWindowExW(0,cls.lpszClassName,L"Palm Panic 2137  /  Ostatni kurs",WS_OVERLAPPEDWINDOW,
        (desktop.left+desktop.right-width)/2,(desktop.top+desktop.bottom-height)/2,width,height,nullptr,nullptr,app,nullptr);
    if(!hwnd)throw runtime_error("Tworzenie okna");
    SetWindowLongPtrW(hwnd,GWLP_USERDATA,reinterpret_cast<LONG_PTR>(&g));
    return hwnd;
}
static void play(HINSTANCE app,Sound& sound){
    Game g;auto path=saveFile();profile(g,path,false);g.rng.seed(random_device{}());
    HWND window=createWindow(app,g);Renderer r(window);ShowWindow(window,SW_SHOW);
    using Clock=chrono::steady_clock;
    auto prev=Clock::now(),stamp=prev;
    FramePacer pacer;
    int frames=0;double acc=0;
    while(!g.exit){
        MSG e;
        while(PeekMessageW(&e,nullptr,0,0,PM_REMOVE)){
            if(e.message==WM_QUIT){g.exit=true;break;}
            TranslateMessage(&e);DispatchMessageW(&e);
        }
        if(g.exit)break;
        if(g.full){g.full=false;fullscreen(window);}
        RECT rect;GetClientRect(window,&rect);
        if(GetForegroundWindow()!=window||IsIconic(window)||rect.right<2||rect.bottom<2){
            sound.update(g,false);
            MsgWaitForMultipleObjects(0,nullptr,FALSE,60,QS_ALLINPUT);
            prev=stamp=Clock::now();frames=0;continue;
        }
        pacer.wait(g.eco);
        auto now=Clock::now();acc+=min(.1,chrono::duration<double>(now-prev).count());prev=now;
        while(acc>=1./120){g.tick(1.f/120);acc-=1./120;}
        double elapsed=chrono::duration<double>(now-stamp).count();
        if(elapsed>.5&&frames){
            g.fps=float(frames/elapsed);g.ms=float(elapsed*1000/frames);frames=0;stamp=now;
        }
        if(g.dirty)profile(g,path,true);
        sound.update(g,true);
        r.draw(g,rect.right,rect.bottom);frames++;
    }
    if(g.dirty)profile(g,path,true);
    DestroyWindow(window);
}
static void windowsTests(HINSTANCE app,Sound& sound){
    Game g;
    HWND window=createWindow(app,g);
    SendMessageW(window,WM_KEYDOWN,'K',0);assert(g.page==Jobs);
    SendMessageW(window,WM_KEYUP,'K',0);assert(!g.held[40]);
    SendMessageW(window,WM_KEYDOWN,VK_ESCAPE,0);assert(g.page==Home);
    assert(inputKey('3')==20&&inputKey('7')==26);
    g.profile.car=1;g.done=133;g.eco=true;g.sensitivity=2;
    profile(g,L"build/test-profile.txt",true);
    Game loaded;profile(loaded,L"build/test-profile.txt",false);
    assert(loaded.eco&&loaded.done==133&&loaded.profile.car==1&&loaded.sensitivity==2);
    printf("Audio decoded. Output device: %s\n",sound.output?"yes":"none");
    sound.update(g,true);g.start(true);sound.update(g,true);
    {
        Renderer swap(window);
        swap.draw(g,800,450);g.sync=false;swap.draw(g,960,540);
        swap.draw(g,800,450);g.sync=true;swap.draw(g,800,450);
        puts("PASS: Win32 window, keyboard, save and DXGI presentation");
    }
    DestroyWindow(window);
    Renderer r(nullptr);tests(r);
}
int WINAPI wWinMain(HINSTANCE app,HINSTANCE,LPWSTR cmd,int){
    bool test=wcscmp(cmd,L"--test")==0;
    try{
        wchar_t exe[32768];DWORD n=GetModuleFileNameW(nullptr,exe,32768);
        if(!n||n==32768)throw runtime_error("Ścieżka aplikacji");
        fs::current_path(fs::path(exe).parent_path());
        if(test){
            fs::create_directories("build");
            freopen("build/test.log","w",stdout);freopen("build/errors.log","w",stderr);
            setvbuf(stdout,nullptr,_IONBF,0);
            SetErrorMode(SEM_NOGPFAULTERRORBOX|SEM_FAILCRITICALERRORS);
        }
        SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
        check(CoInitializeEx(nullptr,COINIT_MULTITHREADED),"COM");
        {
            Sound sound;
            if(test)windowsTests(app,sound);else play(app,sound);
        }
        CoUninitialize();return 0;
    }catch(const exception& e){
        if(test)fprintf(stderr,"%s\n",e.what());
        else{
            wchar_t message[4096]={};
            MultiByteToWideChar(CP_UTF8,0,e.what(),-1,message,4096);
            MessageBoxW(nullptr,message,L"Palm Panic 2137",MB_ICONERROR);
        }
        return 1;
    }
}
