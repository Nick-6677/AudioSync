#pragma once
void theme(){
    DWORD mode=1,sz=sizeof mode;
    RegGetValue(HKEY_CURRENT_USER,L"Software\\Microsoft\\Windows\\CurrentVersion\\Themes\\Personalize",L"AppsUseLightTheme",RRF_RT_REG_DWORD,nullptr,&mode,&sz);
    dark=!mode;
    BOOL use=dark;
    DwmSetWindowAttribute(win,20,&use,sizeof use);
    int round=2;DwmSetWindowAttribute(win,33,&round,sizeof round);
    redraw();
}
F fitScale(UINT dpi,const RECT& r){
    return std::min({dpi/96.f,(r.right-r.left-12.f)/W,(r.bottom-r.top-12.f)/H});
}
void show(){
    if(!win){
        GdiplusStartupInput in;
        if(GdiplusStartup(&gdip,&in,nullptr)!=Ok){error(L"无法加载 Windows 图形组件。");return;}
        POINT pt;GetCursorPos(&pt);
        MONITORINFO mi{sizeof mi};GetMonitorInfo(MonitorFromPoint(pt,MONITOR_DEFAULTTONEAREST),&mi);
        auto r=mi.rcWork;
        win=CreateWindowEx(WS_EX_APPWINDOW,PANEL,L"AudioSync · 音频联动助手",WS_POPUP|WS_SYSMENU|WS_MINIMIZEBOX,
            r.left,r.top,100,100,nullptr,nullptr,instance,nullptr);
        if(!win){GdiplusShutdown(gdip);gdip=0;error(L"无法创建设置窗口。");if(!engine.ready)PostQuitMessage(1);return;}
        scale=fitScale(GetDpiForWindow(win),r);
        SetWindowPos(win,nullptr,(r.left+r.right-px(W))/2,(r.top+r.bottom-px(H))/2,px(W),px(H),SWP_NOZORDER|SWP_NOACTIVATE);
        SendMessage(win,WM_SETICON,ICON_SMALL,(LPARAM)smallIcon);
        if(engine.ready)refreshLogon();
        scan(false,true);theme();
    }
    ShowWindow(win,IsIconic(win)?SW_RESTORE:SW_SHOW);
    SetForegroundWindow(win);
}
void hide(){
    if(!win)return;
    DestroyWindow(win);win=nullptr;
    hot=held=focusItem=tween=0;editing=false;
    if(gdip){GdiplusShutdown(gdip);gdip=0;__FUnloadDelayLoadedDLL2("gdiplus.dll");}
}
void pick(int id){
    int k=id-Pick;bool input=k%2;
    auto ds=input?ins:outs;
    auto& selected=input?edits[k/2].in:edits[k/2].out;
    auto menu=CreatePopupMenu();
    int j=0;
    for(auto& d:ds){
        S label=d.name;
        if(std::count_if(ds.begin(),ds.end(),[&](const Device& a){return eq(a.name,d.name);})>1 && d.id.size()>8)
            label+=L" · "+d.id.substr(d.id.size()-7,6);
        for(size_t pos=0;(pos=label.find(L'&',pos))!=S::npos;pos+=2)label.insert(pos,L"&");
        AppendMenu(menu,MF_STRING|(eq(selected.id,d.id)?MF_CHECKED:0),++j,label.c_str());
    }
    if(!j)AppendMenu(menu,MF_GRAYED,0,L"暂无可用设备");
    POINT pt{px(45),px(256.f+(k/2)*209+(k%2)*64)};ClientToScreen(win,&pt);
    int chosen=TrackPopupMenu(menu,TPM_RETURNCMD|TPM_NONOTIFY|TPM_LEFTALIGN,pt.x,pt.y,0,win,nullptr);
    if(chosen>0&&chosen<=j)selected=ds[chosen-1];
    DestroyMenu(menu);hot=0;
}
void animate(int id){
    BOOL enabled=TRUE;SystemParametersInfo(SPI_GETCLIENTAREAANIMATION,0,&enabled,0);
    if(enabled&&win){tick=GetTickCount64();tween=id;SetTimer(win,ANIMATE,16,nullptr);}
}
void action(int id){
    switch(id){
    case Show:show();break;
    case Min:if(engine.ready && trayAdded){hide();return;}ShowWindow(win,SW_MINIMIZE);break;
    case Close:
        if(!engine.ready)PostQuitMessage(0);else if(trayAdded)hide();else if(MessageBox(win,L"托盘图标暂时不可用。要退出 AudioSync 吗？",L"AudioSync",MB_YESNO|MB_ICONQUESTION)==IDYES)PostQuitMessage(0);return;
    case Quit:PostQuitMessage(0);return;
    case Edit:
        show();
        if(!editing){refresh();edits=engine.bindings;editing=true;focusItem=hot=0;}
        break;
    case Back:editing=false;hot=focusItem=0;break;
    case Save:
        if(!complete(edits)){error(L"请选齐两组设备，并为每组选择不同的声音输出。");break;}
        if(engine.ready && !savePairs(edits)){error(L"配对未能保存，请检查当前用户的写入权限。");break;}
        cancel();engine.bindings=edits;editing=false;hot=focusItem=0;failed=false;
        engine.output=audio.current(eRender);scan(false,true);break;
    case Confirm:
        if(!complete(engine.bindings)){error(L"请先在「编辑配对」中选齐两组设备。");action(Edit);break;}
        if(!savePairs(engine.bindings)){error(L"无法保存配对，请检查当前用户的写入权限。");break;}
        engine.ready=true;engine.output=audio.current(eRender);hot=focusItem=0;
        if(startOn && !Logon::change(true))error(L"自启任务未能通过验证。请检查 Windows 任务计划程序。");refreshLogon();
        putReg(CFG,L"Alerts",alerts?L"1":L"0");putReg(CFG,L"PausedLogin",L"");scan(false,true);
        break;
    case Power:pauseLink();animate(id);break;
    case Sync:scan(true,true);break;
    case Start:
        if(engine.ready){bool ok=Logon::change(!startOn);refreshLogon();if(!ok)error(L"未能更改自启任务。请检查 Windows 任务计划程序。");else animate(id);break;}
        startOn=!startOn;animate(id);break;
    case Bell:
        if(engine.ready && !putReg(CFG,L"Alerts",alerts?L"0":L"1")){error(L"未能保存提醒设置。");break;}
        alerts=!alerts;animate(id);break;
    default:if(id>=Pick&&id<Pick+4)pick(id);
    }
    redraw();
}
LRESULT CALLBACK panelProc(HWND h,UINT msg,WPARAM w,LPARAM l){
    switch(msg){
    case WM_PAINT:{PAINTSTRUCT ps;HDC dc=BeginPaint(h,&ps);paint(h,dc);EndPaint(h,&ps);return 0;}
    case WM_ERASEBKGND:return 1;
    case WM_CLOSE:action(Close);return 0;
    case WM_DPICHANGED:{
        auto r=(RECT*)l;MONITORINFO mi{sizeof mi};
        GetMonitorInfo(MonitorFromRect(r,MONITOR_DEFAULTTONEAREST),&mi);
        scale=fitScale(HIWORD(w),mi.rcWork);
        SetWindowPos(h,nullptr,r->left,r->top,px(W),px(H),SWP_NOZORDER|SWP_NOACTIVATE);redraw();return 0;
    }
    case WM_ACTIVATE:if(LOWORD(w)!=WA_INACTIVE && win && engine.ready){refreshLogon();redraw();}break;
    case WM_SETTINGCHANGE:case WM_THEMECHANGED:if(win)theme();break;
    case WM_SETCURSOR:
        if(LOWORD(l)==HTCLIENT && hot){SetCursor(LoadCursor(nullptr,IDC_HAND));return TRUE;}break;
    case WM_TIMER:
        if(w==ANIMATE){if(GetTickCount64()-tick>=145){KillTimer(h,ANIMATE);tween=0;}redraw();}return 0;
    case WM_MOUSEMOVE:{
        int i=hit(l);if(i!=hot){hot=i;SetCursor(LoadCursor(nullptr,hot?IDC_HAND:IDC_ARROW));redraw();}
        TRACKMOUSEEVENT e{sizeof e,TME_LEAVE,h,0};TrackMouseEvent(&e);return 0;
    }
    case WM_MOUSELEAVE:hot=0;redraw();return 0;
    case WM_LBUTTONDOWN:
        focusItem=0;held=hit(l);
        if(!held && GET_Y_LPARAM(l)<px(55)){
            ReleaseCapture();SendMessage(h,WM_NCLBUTTONDOWN,HTCAPTION,GetMessagePos());return 0;
        }
        if(held)SetCapture(h);redraw();return 0;
    case WM_CAPTURECHANGED:held=0;redraw();return 0;
    case WM_LBUTTONUP:{
        int id=held;held=0;if(GetCapture()==h)ReleaseCapture();
        if(id && hit(l)==id)action(id);return 0;
    }
    case WM_KEYDOWN:
        if(w==VK_ESCAPE){action(editing?Back:Close);return 0;}
        if(w==VK_TAB||w==VK_UP||w==VK_DOWN){
            auto items=controls();
            std::rotate(items.begin(),items.begin()+2,items.end());
            int n=(int)items.size(),k=0;
            bool rev=w==VK_UP||(w==VK_TAB&&GetKeyState(VK_SHIFT)<0);
            for(;k<n;k++)if(items[k].id==focusItem)break;
            focusItem=items[k==n?(rev?n-1:0):(k+(rev?-1:1)+n)%n].id;redraw();return 0;
        }
        if((w==VK_SPACE||w==VK_RETURN) && focusItem && !(l&(1<<30))){
            for(auto& b:controls())if(b.id==focusItem){action(focusItem);break;}
            return 0;
        }break;
    }
    return DefWindowProc(h,msg,w,l);
}
