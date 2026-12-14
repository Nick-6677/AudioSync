#pragma once
#include <gdiplus.h>
#include <cmath>
using namespace Gdiplus;
using F=float;
using C=unsigned;
Color col(C c,int a=255){return Color(a,(c>>16)&255,(c>>8)&255,c&255);}
void rr(GraphicsPath& p,F x,F y,F w,F h,F r){
    F d=2*r;
    p.AddArc(x,y,d,d,180,90);p.AddArc(x+w-d,y,d,d,270,90);
    p.AddArc(x+w-d,y+h-d,d,d,0,90);p.AddArc(x,y+h-d,d,d,90,90);p.CloseFigure();
}
void rounded(Graphics& g,F x,F y,F w,F h,F r,C c,int a=255){
    SolidBrush b(col(c,a));GraphicsPath p;rr(p,x,y,w,h,r);g.FillPath(&b,&p);
}
void lineStyle(Pen& p){p.SetLineCap(LineCapRound,LineCapRound,DashCapRound);p.SetLineJoin(LineJoinRound);}
void mark(Graphics& g,F x,F y,F size){
    auto s=g.Save();g.TranslateTransform(x,y);g.ScaleTransform(size/64,size/64);
    GraphicsPath bg;rr(bg,0,0,64,64,17);
    LinearGradientBrush fill(PointF(10,0),PointF(49,64),col(0x8470ff),col(0x4131db));
    g.FillPath(&fill,&bg);
    Pen p(col(0xffffff),5.2f);lineStyle(p);
    g.DrawArc(&p,12.f,12.f,40.f,40.f,180.f,180.f);
    for(F x0:{9.4f,44.6f}) rounded(g,x0,29,10,20,5,0xffffff);
    rounded(g,29.6f,24,4.8f,30,2.4f,0x95ffe9);
    for(F x0:{22.2f,37.f})rounded(g,x0,32,4.8f,14,2.4f,0xffffff);
    g.Restore(s);
}
