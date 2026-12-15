#pragma once
#include <utility>
int px(F x){return int(std::lround(x*scale));}
struct Box {
    int id;F x,y,w,h;
    bool contains(F a,F b)const{return x<=a && a<x+w && y<=b && b<y+h;}
};
vector<Box> controls(){
    vector<Box> a={{Min,476,8,38,38},{Close,516,8,38,38}};
    if(editing){
        a.push_back({Back,23,66,40,40});
        for(int i=0;i<4;i++)a.push_back({Pick+i,45.f,201.f+F(i/2)*209+(i%2)*64,474.f,54.f});
        a.push_back({Save,386,573,154,46});
    }else{
        if(engine.ready)a.push_back({Power,462,73,68,46});
        a.push_back({Edit,426,217,114,36});
        a.push_back({Start,24,474,516,54});a.push_back({Bell,24,528,516,54});
        if(!engine.ready)a.push_back({Confirm,362,592,178,40});
        else if(!engine.paused&&engine.index()>=0&&!offline &&
             (!eq(mic,engine.bindings[engine.index()].in.id)||!eq(comm,engine.bindings[engine.index()].in.id)))
             a.push_back({Sync,414,594,126,36});
    }
    return a;
}
int hit(LPARAM l){
    for(auto b:controls())if(b.contains(GET_X_LPARAM(l)/scale,GET_Y_LPARAM(l)/scale))return b.id;
    return 0;
}
int tween=0;ULONGLONG tick=0;
struct Palette {
    C bg,text,sub,muted,card,border,accent,tint,hover,off,green,greenBg;
};
Palette colors(){
    if(dark)return {0x151621,0xf2f2fc,0xb5b6cb,0x999bb3,0x222331,0x343548,0xaaa1ff,0x363254,0x313246,0x60637c,0x60e2be,0x153d39};
    return {0xf5f6fb,0x191c33,0x606680,0x72788e,0xffffff,0xe4e6f0,0x5444df,0xeeebff,0xe9eaf4,0xb8bdd1,0x047964,0xdbf8ef};
}
enum Icon { Phones,Buds,Mic,PenIcon,Launch,BellIcon,Check,Chevron,Left,Arrow,Minus,Times,Info };
void glyph(Graphics& g,Icon k,F x,F y,F sz,C color,F stroke=1.8f){
    auto ss=g.Save();g.TranslateTransform(x,y);g.ScaleTransform(sz/24,sz/24);
    Pen p(col(color),stroke);lineStyle(p);
    auto line=[&](F a,F b,F c,F d){g.DrawLine(&p,a,b,c,d);};
    auto arc=[&](F a,F b,F c,F d,F s,F e){g.DrawArc(&p,a,b,c,d,s,e);};
    auto rect=[&](F a,F b,F c,F d,F r){GraphicsPath path;rr(path,a,b,c,d,r);g.DrawPath(&p,&path);};
    switch(k){
    case Minus:line(5,12,19,12);break;
    case Times:line(5,5,19,19);line(19,5,5,19);break;
    case Phones:
        arc(3,3,18,18,180,180);line(3,12,3,16);line(21,12,21,16);
        rect(3,12,5,8,2);rect(16,12,5,8,2);break;
    case Buds:
        for(int j=0;j<2;j++){
            auto t=g.Save();if(j){g.TranslateTransform(24.f,0.f);g.ScaleTransform(-1.f,1.f);}
            GraphicsPath q;q.AddBezier(3.f,7.f,3.f,4.f,6.f,3.f,8.f,3.f);
            q.AddBezier(8.f,3.f,11.f,3.f,11.f,9.f,8.f,9.f);
            q.AddLine(8.f,9.f,6.5f,9.f);q.AddLine(6.5f,9.f,6.5f,19.f);
            q.AddArc(3.f,17.25f,3.5f,3.5f,0.f,180.f);q.CloseFigure();g.DrawPath(&p,&q);
            line(7,5.9f,7,6.5f);g.Restore(t);
        }break;
    case Mic:rect(8.5f,2,7,13,3.5f);arc(5,11,14,14,0,180);line(12,18,12,22);line(9,22,15,22);break;
    case PenIcon:line(4,15,16,3);line(16,3,21,8);line(21,8,9,20);line(9,20,3,21);line(3,21,4,15);line(13,6,18,11);break;
    case Launch:arc(3,3,18,18,-48,276);line(12,2,12,11);break;
    case BellIcon:arc(6,3,12,12,180,180);line(6,9,6,13);line(18,9,18,13);line(6,13,3.8f,17);line(18,13,20.2f,17);line(3.8f,17,20.2f,17);arc(10,17,4,4,20,140);break;
    case Check:line(4,12,10,18);line(10,18,20,6);break;
    case Chevron:line(6,9,12,15);line(12,15,18,9);break;
    case Left:line(4,12,20,12);line(4,12,11,5);line(4,12,11,19);break;
    case Arrow:line(3,12,21,12);line(15,6,21,12);line(15,18,21,12);break;
    case Info:g.DrawEllipse(&p,3.f,3.f,18.f,18.f);line(12,11,12,16);line(12,7.5f,12,7.8f);break;
    }
    g.Restore(ss);
}
void banner(Graphics& g,bool muted){
    GraphicsPath clip;rr(clip,24,60,516,146,19);
    LinearGradientBrush grad(PointF(24,60),PointF(540,193),col(muted?0x48506c:0x4335cd),col(muted?0x707892:0x785bf6));
    g.FillPath(&grad,&clip);auto s=g.Save();g.SetClip(&clip);
    // An airy ribbon of sound waves, clipped to the card.
    for(int i=0;i<30;i++){
        F t=F(i)/29;
        C ink=i<13?0x9efdf8:0xf8e6ff;
        LinearGradientBrush fade(PointF(224,160),PointF(546,160),col(ink,0),col(ink,60+int(75*std::abs(2*t-1))));
        Pen p(&fade,1.f);
        PointF pts[]={{226,211+t*46},{302,173+t*44},{326,83+t*108},{387,140+t*41},
            {460,222-t*59},{470,38+t*135},{568,138+t*58}};
        g.DrawBeziers(&p,pts,7);
    }
    g.Restore(s);
}
struct Caption {S txt; F x,y,w,h;int size,weight;C color;UINT align;};
void paint(HWND h,HDC dc){
    RECT r;GetClientRect(h,&r);if(!r.right||!r.bottom)return;
    auto mem=CreateCompatibleDC(dc);auto bmp=CreateCompatibleBitmap(dc,r.right,r.bottom);auto old=SelectObject(mem,bmp);
    auto p=colors();vector<Caption> labels;
    auto label=[&](S txt,F x,F y,F w,F ht,int size,C c,int weight=400,UINT align=DT_LEFT){
        labels.push_back({std::move(txt),x,y,w,ht,size,weight,c,align});
    };
    {
        Graphics g(mem);g.SetSmoothingMode(SmoothingModeAntiAlias);g.SetPixelOffsetMode(PixelOffsetModeHalf);
        g.ScaleTransform(scale,scale);g.Clear(col(p.bg));
        auto outline=[&](F x,F y,F w,F ht,F rad,C c,F thickness=1.f){
            GraphicsPath path;rr(path,x,y,w,ht,rad);Pen pen(col(c),thickness);g.DrawPath(&pen,&path);
        };
        auto card=[&](F y,F ht,bool active=false){
            rounded(g,24,y+2,516,ht,16,0x121440,dark?25:6);
            rounded(g,24,y,516,ht,16,p.card);outline(24.5f,y+.5f,515,ht-1,15.5f,active?(dark?0x776cd1:0xbdb7fc):p.border);
        };
        auto toggle=[&](int id,F x,F y,bool on,bool inv=false){
            F t=on?1.f:0.f;
            if(tween==id){F f=std::min(1.f,(GetTickCount64()-tick)/140.f);t=on?1-(1-f)*(1-f):(1-f)*(1-f);}
            if(hot==id)rounded(g,x-4,y-4,52,32,16,inv?0xffffff:p.accent,35);
            rounded(g,x,y,44,24,12,inv?(on?0xffffff:0x353a54):(on?0x6250ee:p.off));
            rounded(g,x+3+20*t,y+3,18,18,9,inv&&on?0x5543df:0xffffff);
        };
        auto button=[&](int id,F x,F y,F w,F ht,S text){
            rounded(g,x,y,w,ht,11,held==id?0x4033bf:hot==id?0x7162fb:0x5947eb);
            label(text,x,y,w,ht,15,0xffffff,600,DT_CENTER);
        };
        mark(g,25,15,30);label(L"AudioSync",65,9,230,40,20,p.text,600);
        if(hot==Close)rounded(g,516,8,38,38,10,0xe64651);
        if(hot==Min)rounded(g,476,8,38,38,10,p.hover);
        glyph(g,Minus,486,18,18,p.sub);glyph(g,Times,526,18,18,hot==Close?0xffffff:p.sub);
        if(editing){
            if(hot==Back)rounded(g,23,66,40,40,10,p.hover);
            glyph(g,Left,32,75,22,p.text);
            label(L"编辑设备配对",71,64,360,42,22,p.text,600);
            label(L"为每个声音输出选择一个麦克风，保存后从下次切换起生效。",27,107,516,27,14,p.sub);
            for(int i=0;i<2;i++){
                F y=149.f+209*i;card(y,193);
                glyph(g,eq(shortName(edits[i].out.name),L"EarPods")?Buds:Phones,47,y+16,21,p.accent);
                label(S(L"配对 ")+(i?L"02":L"01"),78,y+10,205,32,15,p.text,600);
                for(int j=0;j<2;j++){
                    int id=Pick+2*i+j;F by=y+52+j*64;
                    Device& d=j?edits[i].in:edits[i].out;
                    bool missing=!d.id.empty()&&findId(j?ins:outs,d.id).id.empty();
                    rounded(g,45,by,474,54,11,hot==id?p.tint:p.bg);
                    label(j?L"麦克风":L"声音输出",60,by,92,54,14,p.sub);
                    label(d.id.empty()?L"请选择设备":(missing?L"已离线 · "+d.name:d.name),160,by,314,54,15,missing?p.muted:p.text,500);
                    glyph(g,Chevron,484,by+18,18,p.sub);
                }
            }
            label(L"两个配对需使用不同的声音输出。",26,573,348,46,14,p.sub);
            button(Save,386,573,154,46,engine.ready?L"保存配对":L"完成编辑");
        }else{
            bool ready=engine.ready;
            banner(g,ready&&(engine.paused||offline));
            if(ready){
                rounded(g,46,91,10,10,5,engine.paused||offline?0xcfd3e7:failed?0xffc483:0x7df7cc);
                label(state(),65,80,367,32,14,0xffffff,500);
                toggle(Power,474,84,!engine.paused,true);
                label(display(outs,engine.output),45,113,324,43,29,0xffffff,600);
                glyph(g,Mic,45,165,18,0xf0efff);
                label(L"麦克风   "+currentMic(),71,158,300,32,15,0xffffff);
            }else{
                label(L"首次设置",47,80,320,26,14,0xe0ddff);
                label(L"确认你的设备配对",45,106,420,45,27,0xffffff,600);
                label(L"下次切换耳机时，麦克风会自动跟随。",47,155,395,30,14,0xf6f4ff);
            }
            label(L"设备配对",26,215,210,40,17,p.text,600);
            if(hot==Edit)rounded(g,426,217,114,36,9,p.tint);
            glyph(g,PenIcon,444,227,16,p.accent);
            label(L"编辑配对",468,217,70,36,14,p.accent,500);
            for(int i=0;i<2;i++){
                auto& pair=engine.bindings[i];
                F y=261.f+86*i;bool active=engine.index()==i;
                bool buds=eq(shortName(pair.out.name),L"EarPods");
                card(y,76,active);
                rounded(g,42,y+15,46,46,13,buds?p.tint:(dark?0x193b42:0xdff7f7));
                glyph(g,buds?Buds:Phones,52,y+25,26,buds?p.accent:(dark?0x56d9d2:0x008783));
                for(int j=0;j<2;j++){
                    auto& d=j?pair.in:pair.out;
                    bool missing=!d.id.empty()&&findId(j?ins:outs,d.id).id.empty();
                    F x=j?319.f:103.f;
                    label(j?L"麦克风":L"声音输出",x,y+12,140,21,13,p.sub);
                    label(d.id.empty()?L"请选择":shortName(d.name),x,y+33,j?124.f:143.f,30,17,missing?p.muted:p.text,600);
                }
                glyph(g,Arrow,250,y+27,22,p.muted);
                glyph(g,Mic,291,y+28,20,p.sub);
                bool missing=findId(outs,pair.out.id).id.empty()||findId(ins,pair.in.id).id.empty();
                if(active||missing){
                    rounded(g,449,y+25,74,26,13,missing?p.hover:p.greenBg);
                    label(missing?L"待检查":L"当前输出",449,y+25,74,26,12,missing?p.sub:p.green,500,DT_CENTER);
                }
            }
            label(L"偏好设置",26,431,270,40,17,p.text,600);
            card(474,108);
            for(int i=0;i<2;i++){
                F y=474.f+54*i;int id=i?Bell:Start;
                glyph(g,i?BellIcon:Launch,47,y+17,20,p.sub);
                if(i)label(L"切换失败时提醒",81,y,345,54,15,p.text,500);
                else{
                    label(L"登录 Windows 时自动启动",81,y+4,365,25,15,p.text,500);
                    label(logonNote(),81,y+28,370,21,12,p.sub);
                }
                toggle(id,474,y+15,i?alerts:startOn);
            }
            rounded(g,81,527.5f,437,1,.5f,p.border);
            if(!ready){
                label(L"启用时保留当前麦克风",27,592,320,40,13,p.sub);
                button(Confirm,362,592,178,40,L"确认配对并启用");
            }else{
                glyph(g,Info,26,604,16,p.muted);
                label(engine.paused?L"联动已暂停，下次登录时自动恢复":L"关闭窗口后，AudioSync 仍在托盘运行",50,594,361,36,13,p.sub);
                if(controls().back().id==Sync){
                    if(hot==Sync)rounded(g,414,594,126,36,9,p.tint);
                    label(L"立即同步一次",414,594,126,36,14,p.accent,500,DT_CENTER);
                }else label(L"v1.0.1",447,594,90,36,13,p.muted,400,DT_RIGHT);
            }
        }
        if(focusItem)for(auto& b:controls())if(b.id==focusItem)
            outline(b.x+1,b.y+1,b.w-2,b.h-2,10,b.id==Power?0xffffff:p.accent,2);
    }
    SetBkMode(mem,TRANSPARENT);
    for(auto& a:labels){
        bool cn=a.txt.find_first_not_of(L"0123456789 .-+_ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz()")!=S::npos;
        HFONT font=CreateFont(-px(F(a.size)),0,0,0,a.weight,0,0,0,DEFAULT_CHARSET,OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,CLEARTYPE_QUALITY,DEFAULT_PITCH,cn?L"Microsoft YaHei UI":a.weight>=600?L"Segoe UI Semibold":L"Segoe UI");
        auto prev=SelectObject(mem,font);
        SetTextColor(mem,RGB(a.color>>16,(a.color>>8)&255,a.color&255));
        RECT box{px(a.x),px(a.y),px(a.x+a.w),px(a.y+a.h)};
        DrawText(mem,a.txt.c_str(),-1,&box,DT_VCENTER|DT_SINGLELINE|DT_END_ELLIPSIS|DT_NOPREFIX|a.align);
        SelectObject(mem,prev);DeleteObject(font);
    }
    BitBlt(dc,0,0,r.right,r.bottom,mem,0,0,SRCCOPY);
    SelectObject(mem,old);DeleteObject(bmp);DeleteDC(mem);
}
