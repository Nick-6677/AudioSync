#include "engine.h"
#include "config.h"
#include "startup.h"
#include <shellapi.h>
#include <windowsx.h>
#include <dwmapi.h>
#include <delayimp.h>
#include <objidl.h>
#include "art.h"
constexpr UINT TRAY=WM_APP+2,SHOWAPP=WM_APP+3;
constexpr int RESCAN=1,RETRY=2,RECONNECT=3,RESTORETRAY=4,ANIMATE=5;
constexpr auto HIDDEN=L"AudioSync.Listener.1";
constexpr auto PANEL=L"AudioSync.Settings.1";
HINSTANCE instance;
HWND host,win;
HICON smallIcon,bigIcon;
UINT taskbar;
ULONG_PTR gdip;
Audio audio;
Listener* listener;
Engine engine;
Devices outs,ins;
Pairs edits{};
S mic,comm;
bool startOn=true,alerts=true,editing=false,dark=false,trayAdded=false;
bool failed=false,offline=false,startedAtLogon=false;
Logon::Mode logonMode=Logon::Mode::Off;
void refreshLogon(){
    logonMode=Logon::read();
    startOn=(logonMode==Logon::Mode::Enabled || logonMode==Logon::Mode::Legacy);
}
S logonNote(){
    if(!engine.ready)return L"登录后延迟 10 秒启动";
    switch(logonMode){
    case Logon::Mode::Enabled:return startedAtLogon?L"本次已自动启动":L"登录后延迟 10 秒启动";
    case Logon::Mode::Legacy:return L"旧版启动项，可关闭后重新开启";
    case Logon::Mode::NeedsRepair:return L"启动任务已停用或路径有变，点击重新设置";
    case Logon::Mode::Unavailable:return L"无法读取 Windows 任务计划程序";
    default:return L"已关闭";
    }
}
int hot=0,held=0,focusItem=0;
F scale=1.f;
constexpr int W=564,H=644;
enum Command { Min=1,Close,Power,Edit,Start,Bell,Confirm,Back,Pick=10,Save=20,Sync,Show,Quit };
void show();
void hide();
void paint(HWND,HDC);
void action(int);
void theme();
void redraw(){if(win)InvalidateRect(win,nullptr,FALSE);}
void error(PCWSTR msg){MessageBox(win?win:host,msg,L"AudioSync",MB_ICONWARNING|MB_OK|MB_SETFOREGROUND);}
void cancel(){
    engine.cancel();KillTimer(host,RETRY);
}
void refresh(){
    outs=audio.list(eRender);ins=audio.list(eCapture);
    if(!engine.ready && !editing){
        int k=0;
        for(auto n:{L"EarPods",L"AULA-G7"}){
            Pair& p=engine.bindings[k++];
            if(p.out.id.empty())p.out=model(outs,n);
            if(p.in.id.empty())p.in=model(ins,n);
        }
    }
    for(auto& p:engine.bindings){
        auto o=findId(outs,p.out.id),i=findId(ins,p.in.id);
        if(!o.id.empty())p.out.name=o.name;
        if(!i.id.empty())p.in.name=i.name;
    }
}
S display(const Devices& list,const S& id){
    auto d=findId(list,id);
    return d.name.empty()?L"无可用设备":shortName(d.name);
}
S currentMic(){return display(ins,mic);}
S state(){
    if(offline)return L"音频服务不可用";
    if(engine.paused)return L"联动已暂停";
    if(failed)return L"未能切换麦克风";
    if(!engine.pending.empty())return L"正在同步";
    if(engine.index()<0)return L"未配对的输出";
    return L"自动联动已开启";
}
bool tray(DWORD op,const S& warn={}){
    NOTIFYICONDATA n{sizeof n};
    n.hWnd=host;n.uID=1;n.hIcon=smallIcon;n.uCallbackMessage=TRAY;
    n.uFlags=NIF_ICON|NIF_MESSAGE|NIF_TIP|NIF_SHOWTIP;
    S tip=L"AudioSync · "+state()+L"\n麦克风："+currentMic();
    if(!eq(mic,comm))tip+=L"\n通信："+display(ins,comm);
    wcsncpy_s(n.szTip,tip.c_str(),_TRUNCATE);
    if(!warn.empty()){
        n.uFlags|=NIF_INFO;n.dwInfoFlags=NIIF_WARNING|NIIF_NOSOUND;
        wcscpy_s(n.szInfoTitle,L"AudioSync · 切换未完成");
        wcsncpy_s(n.szInfo,warn.c_str(),_TRUNCATE);
    }
    bool ok=Shell_NotifyIcon(op,&n)!=FALSE;
    if(op==NIM_ADD && ok){n.uVersion=NOTIFYICON_VERSION_4;Shell_NotifyIcon(NIM_SETVERSION,&n);}
    return ok;
}
void update(const S& msg={}){
    if(engine.ready){
        trayAdded=tray(trayAdded?NIM_MODIFY:NIM_ADD,msg);
        if(!trayAdded)SetTimer(host,RESTORETRAY,3000,nullptr);
        else KillTimer(host,RESTORETRAY);
    }
    redraw();
}
void scan(bool force=false,bool inventory=false){
    if(inventory)refresh();
    auto out=audio.current(eRender);auto now=audio.inputs();
    bool changed=!eq(engine.output,out);
    if(changed || force)failed=false;
    mic=now[0];comm=now[2];
    if(!inventory && ((changed && findId(outs,out).id.empty()) || findId(ins,mic).id.empty()))refresh();
    if(engine.observe(out,now,force))SetTimer(host,RETRY,100,nullptr);
    if(engine.pending.empty())KillTimer(host,RETRY);
    if(engine.index()>=0 && Audio::matches(now,engine.bindings[engine.index()].in.id))failed=false;
    update();
}
void trySync(){
    KillTimer(host,RETRY);
    auto result=engine.run(audio);
    if(result==Engine::Retry){
        const UINT delays[]={300,650,1250};SetTimer(host,RETRY,delays[engine.attempt-1],nullptr);
    }else if(result==Engine::Failed){
        if(!eq(audio.current(eRender),engine.output)){scan();return;}
        failed=true;mic=audio.current(eCapture);comm=audio.current(eCapture,eCommunications);
        update(alerts?L"请检查配对的麦克风是否已连接。当前麦克风："+currentMic():L"");
    }else scan();
}
bool connect(){
    cancel();
    if(listener){
        audio.api->UnregisterEndpointNotificationCallback(listener);listener->Release();listener=nullptr;
    }
    offline=true;
    if(SUCCEEDED(audio.init())){
        auto p=new Listener(host);
        if(SUCCEEDED(audio.api->RegisterEndpointNotificationCallback(p))){listener=p;offline=false;}
        else p->Release();
    }
    if(offline)SetTimer(host,RECONNECT,5000,nullptr);
    else KillTimer(host,RECONNECT);
    engine.output=audio.current(eRender);
    scan(false,true);return !offline;
}
void pauseLink(){
    engine.paused=!engine.paused;cancel();failed=false;
    putReg(CFG,L"PausedLogin",engine.paused?loginId():S{});
    engine.output=audio.current(eRender);scan();
}
void trayMenu(POINT pt){
    auto menu=CreatePopupMenu();
    AppendMenu(menu,MF_STRING,Show,L"打开 AudioSync");
    SetMenuDefaultItem(menu,Show,FALSE);
    AppendMenu(menu,MF_STRING,Edit,L"编辑设备配对");
    AppendMenu(menu,MF_SEPARATOR,0,nullptr);
    AppendMenu(menu,MF_STRING|((engine.index()<0||engine.paused||offline)?MF_GRAYED:0),Sync,L"立即同步一次");
    AppendMenu(menu,MF_STRING,Power,engine.paused?L"恢复联动":L"暂停联动");
    AppendMenu(menu,MF_SEPARATOR,0,nullptr);
    AppendMenu(menu,MF_STRING,Quit,L"退出");
    SetForegroundWindow(host);
    int result=TrackPopupMenu(menu,TPM_RETURNCMD|TPM_NONOTIFY|TPM_RIGHTBUTTON|TPM_BOTTOMALIGN,pt.x,pt.y,0,host,nullptr);
    DestroyMenu(menu);PostMessage(host,WM_NULL,0,0);
    if(result)action(result);
}
LRESULT CALLBACK hiddenProc(HWND h,UINT msg,WPARAM w,LPARAM l){
    if(msg==taskbar && taskbar){trayAdded=false;update();return 0;}
    switch(msg){
    case AUDIO_EVENT:
        if(w==DevicesChanged)SetTimer(h,RESCAN,180,nullptr);
        else scan();
        return 0;
    case WM_TIMER:
        if(w==RESCAN){KillTimer(h,RESCAN);scan(false,true);}
        else if(w==RETRY)trySync();
        else if(w==RECONNECT)connect();
        else if(w==RESTORETRAY)update();
        return 0;
    case WM_POWERBROADCAST:
        if(w==PBT_APMRESUMEAUTOMATIC)connect();return TRUE;
    case SHOWAPP:show();return 0;
    case TRAY:
        if(LOWORD(l)==WM_CONTEXTMENU){
            POINT pt{GET_X_LPARAM(w),GET_Y_LPARAM(w)};if(pt.x==-1)GetCursorPos(&pt);trayMenu(pt);
        }else if(LOWORD(l)==NIN_SELECT || LOWORD(l)==NIN_KEYSELECT || LOWORD(l)==NIN_BALLOONUSERCLICK)show();
        return 0;
    case WM_ENDSESSION:if(w)PostQuitMessage(0);return 0;
    case WM_CLOSE:PostQuitMessage(0);return 0;
    }
    return DefWindowProc(h,msg,w,l);
}
#include "view.h"
#include "panel.h"
int WINAPI wWinMain(HINSTANCE hi,HINSTANCE,PWSTR args,int){
    bool boot=eq(args,L"--startup");
    HANDLE unique=CreateMutex(nullptr,FALSE,L"Local\\AudioSync.51D1ADDB.1");
    if(GetLastError()==ERROR_ALREADY_EXISTS){
        if(!boot){
            HWND prev=nullptr;
            for(int i=0;i<25&&!prev;i++){prev=FindWindow(HIDDEN,nullptr);if(!prev)Sleep(50);}
            if(prev){DWORD pid;GetWindowThreadProcessId(prev,&pid);AllowSetForegroundWindow(pid);PostMessage(prev,SHOWAPP,0,0);}
        }
        if(unique)CloseHandle(unique);return 0;
    }
    if(FAILED(CoInitializeEx(nullptr,COINIT_MULTITHREADED)))return 2;
    instance=hi;taskbar=RegisterWindowMessage(L"TaskbarCreated");
    smallIcon=(HICON)LoadImage(hi,MAKEINTRESOURCE(1),IMAGE_ICON,GetSystemMetrics(SM_CXSMICON),GetSystemMetrics(SM_CYSMICON),0);
    bigIcon=(HICON)LoadImage(hi,MAKEINTRESOURCE(1),IMAGE_ICON,48,48,0);
    WNDCLASS wc{};wc.hInstance=hi;wc.hCursor=LoadCursor(nullptr,IDC_ARROW);
    wc.lpszClassName=HIDDEN;wc.lpfnWndProc=hiddenProc;RegisterClass(&wc);
    host=CreateWindowEx(WS_EX_TOOLWINDOW,HIDDEN,L"",WS_POPUP,0,0,0,0,nullptr,nullptr,hi,nullptr);
    if(!host)return 3;
    wc.lpszClassName=PANEL;wc.lpfnWndProc=panelProc;wc.hIcon=bigIcon;wc.style=CS_DROPSHADOW;
    RegisterClass(&wc);
    engine.ready=loadPairs(engine.bindings);
    if(!engine.ready)engine.bindings={};
    auto pause=getReg(CFG,L"PausedLogin");
    engine.paused=engine.ready&&!pause.empty()&&pause==loginId();
    alerts=getReg(CFG,L"Alerts")!=L"0";
    startedAtLogon=boot;
    connect();
    if(boot && engine.ready && listener && trayAdded)Logon::finishMigration();
    if(!boot || !engine.ready)show();
    MSG m{};
    while(GetMessage(&m,nullptr,0,0)>0){TranslateMessage(&m);DispatchMessage(&m);}
    if(win)hide();
    if(trayAdded)tray(NIM_DELETE);
    if(listener){audio.api->UnregisterEndpointNotificationCallback(listener);listener->Release();}
    audio.api.Reset();DestroyWindow(host);CoUninitialize();CloseHandle(unique);
    return 0;
}
