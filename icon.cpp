#include <windows.h>
#include <objidl.h>
#include <initializer_list>
#include <cstdio>
#include "art.h"
#pragma pack(push,2)
struct Entry {BYTE w,h,c,r;WORD planes,bpp;DWORD len,off;};
#pragma pack(pop)
int main(){
    GdiplusStartupInput in;ULONG_PTR t;GdiplusStartup(&t,&in,nullptr);
    FILE* f; if(fopen_s(&f,"app.ico","wb"))return 1;
    int ns[]={16,20,24,32,40,48,64,128};Entry items[8]{};
    WORD head[]={0,1,8};fwrite(head,6,1,f);fwrite(items,sizeof items,1,f);
    int i=0;
    for(int n:ns){
        Bitmap b(n,n,PixelFormat32bppARGB);
        {Graphics g(&b);g.SetSmoothingMode(SmoothingModeAntiAlias);g.SetPixelOffsetMode(PixelOffsetModeHalf);mark(g,0,0,F(n));}
        auto& e=items[i++];e.w=e.h=BYTE(n);e.bpp=32;e.planes=1;e.off=ftell(f);
        BITMAPINFOHEADER h={40,n,n*2,1,32,BI_RGB};fwrite(&h,40,1,f);
        for(int y=n-1;y>=0;y--)for(int x=0;x<n;x++){Color c;b.GetPixel(x,y,&c);auto v=c.GetValue();fwrite(&v,4,1,f);}
        for(int j=0;j<((n+31)/32)*4*n;j++)putc(0,f);
        e.len=ftell(f)-e.off;
    }
    fseek(f,6,SEEK_SET);fwrite(items,sizeof items,1,f);fclose(f);GdiplusShutdown(t);
}
