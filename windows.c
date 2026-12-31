// Win32 presentation only. The Blood DLL owns the entire physics step.
#define UNICODE
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <windowsx.h>
#include <stdint.h>
#include <stdlib.h>
#include "night.h"
#define W 1280
#define H 720
#define N 5600
#define LEN (592+5*N)
static float a[LEN], mx, my, pull;
static uint32_t pixels[H][W], seed=451;
static int paused, preset, hidden, full, fps;
static RECT saved;
typedef void (*Step)(float*, size_t, float, float, float);
static Step step,show_step;
static int show_mode=1,automatic=1,effect=1,command;
static void advance_show(void){
    show_step(sky,SKYLEN,mx,my,(float)(command?command:automatic?0:7));
    command=0;
    paint_night(pixels);
}
static void restart_show(void){
    ZeroMemory(sky,sizeof sky);
    command=0;
    advance_show();
}
static const float rules[][16]={
 { .64,-.52,.38,-.3, .61,.46,-.45,.18, -.4,.66,.55,-.25, .48,-.4,.51,.28 },
 { .92,-.9,-.6,-.7, -.8,.85,-.5,-.4, -.65,-.4,.88,-.8, -.4,-.9,-.65,.8 },
 { .15,.94,0,-.8, -.8,.15,.94,0, 0,-.8,.15,.94, .94,0,-.8,.15 }
};
static float rnd(void){seed=1664525u*seed+1013904223u;return (seed>>8)/16777216.f;}
static void reset(void){
    for(int i=592;i<LEN;i+=5){
        a[i]=rnd()*W; a[i+1]=rnd()*H;
        a[i+2]=a[i+3]=0;
    }
    ZeroMemory(pixels,sizeof pixels);
}
static void select_mode(int m){
    preset=m;
    for(int i=0;i<16;++i) a[i]=m==3?rnd()*2-1:rules[m][i];
}
static void render(void){
    static const int rgb[4][3]={{39,226,217},{252,107,65},{155,107,252},{255,210,90}};
    for(int y=0;y<H;y++) for(int x=0;x<W;x++){
        uint32_t c=pixels[y][x];
        pixels[y][x]=fade_rgb(c);
    }
    for(int i=0;i<N;i++){
        int x=(int)a[592+i*5],y=(int)a[593+i*5];
        const int *c=rgb[i%4];
        for(int v=-4;v<=4;v++)for(int u=-4;u<=4;u++){
            if((unsigned)(x+u)>=W||(unsigned)(y+v)>=H)continue;
            int d=u*u+v*v;
            if(d>16)continue;
            int k=d==0?225:d<=2?67:38/d;
            uint32_t *p=&pixels[y+v][x+u];
            int r=(*p>>16)+c[0]*k/256,g=((*p>>8)&255)+c[1]*k/256,b=(*p&255)+c[2]*k/256;
            *p=(min(r,255)<<16)|(min(g,255)<<8)|min(b,255);
        }
    }
}
// Only the final BitBlt touches the visible surface. Letterbox bars are
// zeroed once when the client size changes and stay outside the text clip.
static struct {
    HDC dc;
    HBITMAP image, original;
    uint32_t *bits;
    Tap *axis;
    int w,h;
} back;
static void release_frame(void){
    if(back.dc && back.original)SelectObject(back.dc,back.original);
    if(back.image)DeleteObject(back.image);
    if(back.dc)DeleteDC(back.dc);
    free(back.axis);
    ZeroMemory(&back,sizeof back);
}
static int prepare_frame(HDC target,int w,int h,int width,int height){
    if(back.w==w && back.h==h)return 1;
    release_frame();
    BITMAPINFO b={0};
    b.bmiHeader=(BITMAPINFOHEADER){sizeof(BITMAPINFOHEADER),w,-h,1,32,BI_RGB};
    back.dc=CreateCompatibleDC(target);
    void *bits=NULL;
    back.image=CreateDIBSection(target,&b,DIB_RGB_COLORS,&bits,NULL,0);
    back.axis=malloc(sizeof(Tap)*(width+height));
    if(!back.dc || !back.image || !bits || !back.axis){release_frame();return 0;}
    back.original=(HBITMAP)SelectObject(back.dc,back.image);
    if(!back.original){release_frame();return 0;}
    back.bits=bits;
    ZeroMemory(bits,(size_t)w*h*4);
    make_axis(back.axis,width,W);
    make_axis(back.axis+width,height,H);
    back.w=w;back.h=h;
    return 1;
}
static void compose(int x,int y,int width,int height){
    GdiFlush(); // Complete previous GDI reads before writing DIB memory.
    for(int row=0;row<height;row++){
        Tap t=back.axis[width+row];
        uint32_t *dst=back.bits+(size_t)(y+row)*back.w+x;
        if(width==W && height==H)CopyMemory(dst,pixels[row],sizeof pixels[0]);
        else scale_row(dst,pixels[t.lo],pixels[t.hi],back.axis,width,t.weight);
    }
}
static ULONGLONG prev,stamp;
static int frames;
static LRESULT CALLBACK window(HWND h,UINT msg,WPARAM w,LPARAM l){
    RECT r; GetClientRect(h,&r);
    int width=min(r.right,r.bottom*16/9), height=width*9/16;
    int x=(r.right-width)/2,y=(r.bottom-height)/2;
    switch(msg){
    case WM_TIMER:{
        if(paused || IsIconic(h))return 0;
        ULONGLONG now=GetTickCount64();
        if(!prev){prev=stamp=now;frames=0;}
        if(now-prev<16)return 0;
        // Drop overdue ticks instead of rendering a backlog on the UI thread.
        prev += ((now-prev)/16)*16;
        if(show_mode)advance_show();
        else {step(a,LEN,mx,my,pull);render();}
        frames++;
        if(now-stamp>=1000){fps=frames*1000/(int)(now-stamp);frames=0;stamp=now;}
        InvalidateRect(h,NULL,FALSE);return 0;
    }
    case WM_LBUTTONDOWN:case WM_RBUTTONDOWN:case WM_MOUSEMOVE:
        if(msg!=WM_MOUSEMOVE){SetCapture(h);pull=msg==WM_LBUTTONDOWN?1:-1;}
        mx=(GET_X_LPARAM(l)-x)*1280.f/max(1,width);
        my=(GET_Y_LPARAM(l)-y)*720.f/max(1,height);
        if(show_mode && msg!=WM_MOUSEMOVE && mx>=0 && mx<W && my>=0 && my<H)
            command=msg==WM_RBUTTONDOWN?6:effect;
        return 0;
    case WM_LBUTTONUP:case WM_RBUTTONUP:case WM_CAPTURECHANGED:pull=0;if(GetCapture()==h)ReleaseCapture();return 0;
    case WM_KEYDOWN:
        if(l&(1L<<30))return 0;
        if(w==VK_ESCAPE){DestroyWindow(h);return 0;}
        if(w==VK_SPACE){
            paused=!paused;
            if(paused){KillTimer(h,1);fps=0;}
            else {prev=0;SetTimer(h,1,12,NULL);}
        }
        if(w=='H')hidden=!hidden;
        if(w=='L'){
            show_mode=!show_mode;
            pull=0;
            if(show_mode)restart_show();else {reset();render();}
        }
        if(w=='R'){if(show_mode)restart_show();else {reset();render();}}
        if(show_mode){
            if(w=='A')automatic=!automatic;
            if(w=='F')command=6;
            if(w>='1' && w<='5'){
                effect=(int)w-'0';
                mx=640;my=220;command=effect;
            }
        }else if(w>='1'&&w<='4')select_mode((int)w-'1');
        if(w==VK_F11){
            if(!full)GetWindowRect(h,&saved);
            full=!full;
            SetWindowLongPtr(h,GWL_STYLE,full?WS_POPUP|WS_VISIBLE:WS_OVERLAPPEDWINDOW|WS_VISIBLE);
            MONITORINFO mi={sizeof mi}; GetMonitorInfo(MonitorFromWindow(h,MONITOR_DEFAULTTONEAREST),&mi);
            RECT t=full?mi.rcMonitor:saved;
            SetWindowPos(h,NULL,t.left,t.top,t.right-t.left,t.bottom-t.top,SWP_FRAMECHANGED|SWP_NOZORDER);
        }
        InvalidateRect(h,NULL,FALSE);
        return 0;
    case WM_ERASEBKGND:return 1;
    case WM_SIZE:
        prev=0;
        InvalidateRect(h,NULL,FALSE);return 0;
    case WM_PAINT:{
        PAINTSTRUCT ps; HDC target=BeginPaint(h,&ps);
        if(width<=0 || height<=0 || !prepare_frame(target,r.right,r.bottom,width,height)){
            EndPaint(h,&ps);return 0;
        }
        compose(x,y,width,height);
        HDC dc=back.dc;
        if(!hidden){
            int state=SaveDC(dc);
            IntersectClipRect(dc,x,y,x+width,y+height);
            WCHAR line[200]; const WCHAR *modes[]={L"Orbit",L"Zellen",L"Jagd",L"Zufall"};
            int n=wsprintf(line,L"  G E N E S I S    /    %s    /    %d Partikel    /    %d FPS   %s  ",modes[preset],N,fps,paused?L"PAUSE":L"");
            const WCHAR *effects[]={L"Chrysantheme",L"Goldregen",L"Doppelring",L"Kaskade",L"Feuerspirale"};
            if(show_mode)n=wsprintf(line,L"  G E N E S I S    /    2027    /    %s    /    %s    /    %d FPS    %s  ",effects[effect-1],automatic?L"Auto":L"Manuell",fps,paused?L"PAUSE":L"");
            SetBkColor(dc,RGB(7,15,26));SetTextColor(dc,RGB(129,241,221));
            TextOut(dc,x+16,y+16,line,n);
            const WCHAR *help;
            if(show_mode)help=L"  Klick Rakete   1-5 Effekt   F Finale   A Auto   L Particle Life   Leertaste Pause   H Info   F11 Vollbild   Esc Ende  ";
            else help=L"  L Feuerwerk   1-4 Modus   Maus L/R Kraft   Leertaste Pause   R Neustart   F11 Vollbild   H Info   Esc Ende  ";
            TextOut(dc,x+16,y+height-32,help,lstrlen(help));
            RestoreDC(dc,state);
        }
        BitBlt(target,0,0,r.right,r.bottom,dc,0,0,SRCCOPY);
        EndPaint(h,&ps);return 0;
    }
    case WM_DESTROY:release_frame();PostQuitMessage(0);return 0;
    }
    return DefWindowProc(h,msg,w,l);
}
int WINAPI WinMain(HINSTANCE inst,HINSTANCE old,LPSTR args,int show){
    HMODULE dll=LoadLibraryEx(L"genesis_core.dll",NULL,LOAD_LIBRARY_SEARCH_APPLICATION_DIR|LOAD_LIBRARY_SEARCH_SYSTEM32);
    if(!dll||!(show_step=(Step)GetProcAddress(dll,"gen_show"))||!(step=(Step)GetProcAddress(dll,"gen_step"))){
        MessageBox(NULL,L"genesis_core.dll fehlt oder ist inkompatibel.",L"Genesis",MB_ICONERROR);return 1;
    }
    if(!lstrcmpA(args,"--smoke")){select_mode(0);reset();float x=a[592];for(int i=0;i<60;i++)step(a,LEN,640,360,1);render();restart_show();command=6;advance_show();return a[592]==x||sky[5]<1||sky[3]<1?3:0;}
    SetProcessDPIAware();
    WNDCLASS wc={0};wc.lpfnWndProc=window;wc.hInstance=inst;wc.lpszClassName=L"Genesis";wc.hCursor=LoadCursor(NULL,IDC_CROSS);
    RegisterClass(&wc);select_mode(0);restart_show();
    HWND h=CreateWindow(wc.lpszClassName,L"GENESIS   /   Silvester 2027",WS_OVERLAPPEDWINDOW,CW_USEDEFAULT,CW_USEDEFAULT,W,H,NULL,NULL,inst,NULL);
    if(!h)return 2;
    ShowWindow(h,show);SetTimer(h,1,12,NULL);
    MSG msg;while(GetMessage(&msg,NULL,0,0)>0){TranslateMessage(&msg);DispatchMessage(&msg);}
    return 0;
}
