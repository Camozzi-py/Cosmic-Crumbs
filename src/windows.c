#define WIN32_LEAN_AND_MEAN
#define UNICODE
#define _UNICODE
#include <windows.h>
#include <commdlg.h>
#include <shlobj.h>
#include <mmsystem.h>
#include <stdio.h>
#include <string.h>
#include <wchar.h>
#include "screen.h"

static HWND window;
static HANDLE instance_lock;
static Game game;
static Screen ui={.quantity=1,.auto_ok=1};
static wchar_t save_dir[MAX_PATH],save_path[MAX_PATH+32];
static const wchar_t title[]=L"Cosmic Crumbs";
static double last_save,last_frame;
static int ready,dirty=1,pressed,save_enabled;
static BITMAPINFO bitmap;
static int view_x,view_y,view_w=WIDTH,view_h=HEIGHT;
enum { SAVE_NOW=101, EXPORT_SAVE, IMPORT_SAVE };
static double clock_ms(void){
    FILETIME ft;GetSystemTimeAsFileTime(&ft);
    unsigned long long t=((unsigned long long)ft.dwHighDateTime<<32)|ft.dwLowDateTime;
    return (double)((t-116444736000000000ULL)/10000ULL);
}
static void notice(const char *s){
    size_t n=strlen(s);if(n>=sizeof(ui.notice))n=sizeof(ui.notice)-1;
    memcpy(ui.notice,s,n);ui.notice[n]=0;ui.notice_until=clock_ms()+3500;dirty=1;
}
static int read_game(const wchar_t *path,Game *out){
    static char json[20001];DWORD read;
    HANDLE f=CreateFileW(path,GENERIC_READ,FILE_SHARE_READ,NULL,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,NULL);
    if(f==INVALID_HANDLE_VALUE)return 0;
    DWORD size=GetFileSize(f,NULL);
    int ok=size<sizeof(json) && ReadFile(f,json,size,&read,NULL) && read==size;
    CloseHandle(f);if(!ok || memchr(json,0,size))return 0;json[size]=0;
    return decode_save(json,clock_ms(),out);
}
/* Write a complete file alongside its destination, then replace the old one.
   A crash before the rename leaves the previous save intact. */
static int write_game(const wchar_t *path){
    static wchar_t dir[MAX_PATH+1],tmp[MAX_PATH+1];
    const wchar_t *slash=wcsrchr(path,L'\\');if(!slash || slash-path>=MAX_PATH-1)return 0;
    size_t n=(size_t)(slash-path+1);memcpy(dir,path,n*sizeof(wchar_t));dir[n]=0;
    if(!GetTempFileNameW(dir,L"ccs",0,tmp))return 0;
    HANDLE f=CreateFileW(tmp,GENERIC_WRITE,0,NULL,TRUNCATE_EXISTING,FILE_ATTRIBUTE_NORMAL,NULL);
    if(f==INVALID_HANDLE_VALUE){DeleteFileW(tmp);return 0;}
    char data[SAVE_CAPACITY];DWORD written=0;DWORD len=(DWORD)encode_save(&game,data);
    int ok=WriteFile(f,data,len,&written,NULL) && written==len && FlushFileBuffers(f);
    CloseHandle(f);
    if(ok)ok=MoveFileExW(tmp,path,MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH);
    if(!ok)DeleteFileW(tmp);
    return ok;
}
static int save_now(void){
    double now=clock_ms();settle(&game,now);last_save=now;
    ui.auto_ok=save_enabled && write_game(save_path);
    if(!ui.auto_ok)notice("Autosave unavailable. Use Save game / Export save.");
    return ui.auto_ok;
}
static void start_game(void){
    double now=clock_ms();game.at=now;last_save=now;
    DWORD custom=GetEnvironmentVariableW(L"COSMIC_CRUMBS_SAVEDIR",save_dir,MAX_PATH);
    if(!custom){
        if(SHGetFolderPathW(NULL,CSIDL_LOCAL_APPDATA|CSIDL_FLAG_CREATE,NULL,0,save_dir)!=0 ||
           wcslen(save_dir)>MAX_PATH-33){ui.auto_ok=0;notice("Use Export save to keep this session.");return;}
        wcscat(save_dir,L"\\CosmicCrumbs");
    }else if(custom>MAX_PATH-20){ui.auto_ok=0;notice("Save folder path is too long. Use Export save.");return;}
    if(!CreateDirectoryW(save_dir,NULL) && GetLastError()!=ERROR_ALREADY_EXISTS){ui.auto_ok=0;notice("Use Export save to keep this session.");return;}
    wcscpy(save_path,save_dir);wcscat(save_path,L"\\save.json");save_enabled=1;
    if(GetFileAttributesW(save_path)==INVALID_FILE_ATTRIBUTES){
        DWORD error=GetLastError();
        if(error!=ERROR_FILE_NOT_FOUND && error!=ERROR_PATH_NOT_FOUND){save_enabled=0;ui.auto_ok=0;notice("Cannot access the save file. Use Export save.");}
        return;
    }
    if(!read_game(save_path,&game)){
        save_enabled=0;ui.auto_ok=0;
        MessageBoxW(window,L"The existing save could not be read. It has been kept. You can import a valid save or export your current session from Save game.",title,MB_OK|MB_ICONWARNING);
        return;
    }
    double away=now-game.at,earned=settle(&game,now);
    if(away>60000 && earned>=1){char a[48],s[100];format_amount(a,earned);sprintf(s,"Welcome back! Your bakery made %s cookies.",a);notice(s);}
}
static void transfer_file(int importing){
    static wchar_t selected[MAX_PATH+1];selected[0]=0;
    if(!importing)wcscpy(selected,L"cosmic-crumbs-save.json");
    OPENFILENAMEW dialog={0};
    dialog.lStructSize=sizeof(dialog);dialog.hwndOwner=window;dialog.lpstrFile=selected;dialog.nMaxFile=MAX_PATH;
    dialog.lpstrFilter=L"Cosmic Crumbs saves (*.json)\0*.json\0All files\0*.*\0";dialog.lpstrDefExt=L"json";
    dialog.lpstrTitle=importing?L"Import a Cosmic Crumbs save":L"Export your bakery";
    dialog.Flags=OFN_EXPLORER|OFN_NOCHANGEDIR|OFN_PATHMUSTEXIST|(importing?OFN_FILEMUSTEXIST:OFN_OVERWRITEPROMPT);
    if(!(importing?GetOpenFileNameW(&dialog):GetSaveFileNameW(&dialog)))return;
    if(importing){
        Game next;
        if(!read_game(selected,&next)){MessageBoxW(window,L"This file is not a valid Cosmic Crumbs version 1 save.",title,MB_OK|MB_ICONWARNING);return;}
        if(MessageBoxW(window,L"Replace the current bakery with this save? To keep a separate copy of your current progress, cancel and choose Export save first.",title,MB_YESNO|MB_DEFBUTTON2|MB_ICONQUESTION)!=IDYES)return;
        game=next;
        if(save_path[0])save_enabled=1;
        if(save_now())notice("Bakery imported.");
    }else{
        settle(&game,clock_ms());
        if(write_game(selected))notice("Save file exported.");
        else MessageBoxW(window,L"The export could not be written. Choose a writable folder and try again.",title,MB_OK|MB_ICONWARNING);
    }
}
static void show_stats(void){
    char text[600],a[48],b[48],c[48],d[48],name[64];int producers=0,upgrades=0;double goal;
    for(int i=0;i<PRODUCERS;i++){producers+=game.owned[i];upgrades+=game.upgrades[i];}
    format_amount(a,game.baked);format_amount(b,game.cookies);format_amount(c,game.clicks);format_amount(d,production(&game));
    int level=milestone(game.baked,name,&goal);
    sprintf(text,"Lifetime cookies     %s\nCookies on hand     %s\nManual clicks     %s\nCookies per second     %s\n\nProducers owned     %d\nUpgrades purchased     %d\nBakery level     %d\nNext milestone     %s",a,b,c,d,producers,upgrades,level,name);
    MessageBoxA(window,text,"Bakery stats",MB_OK);
}
static void save_menu(void){
    HMENU menu=CreatePopupMenu();if(!menu)return;
    AppendMenuW(menu,MF_STRING,SAVE_NOW,L"Save now\tCtrl+S");
    AppendMenuW(menu,MF_STRING,EXPORT_SAVE,L"Export save...");
    AppendMenuW(menu,MF_STRING,IMPORT_SAVE,L"Import save...");
    POINT p={view_x+934*view_w/WIDTH,view_y+57*view_h/HEIGHT};ClientToScreen(window,&p);
    int chosen=TrackPopupMenu(menu,TPM_RETURNCMD|TPM_NONOTIFY|TPM_RIGHTBUTTON,p.x,p.y,0,window,NULL);DestroyMenu(menu);
    if(chosen==SAVE_NOW){if(save_now())notice("Game saved.");}
    else if(chosen==IMPORT_SAVE || chosen==EXPORT_SAVE)transfer_file(chosen==IMPORT_SAVE);
}
static void effect(int purchase_sound){
    if(game.sound)PlaySoundA((const char*)sound_data(purchase_sound),NULL,SND_MEMORY|SND_ASYNC|SND_NODEFAULT);
}
static void activate(int id){
    double now=clock_ms();settle(&game,now);int changed=0;
    if(id==BAKE){bake(&game);ui.pulse_until=now+95;effect(0);changed=1;}
    else if(id==SOUND){game.sound=!game.sound;effect(1);changed=1;}
    else if(id==SAVE)save_menu();
    else if(id==STATS)show_stats();
    else if(id==PRODUCER_TAB || id==UPGRADE_TAB)ui.upgrades=(id==UPGRADE_TAB);
    else if(id>=Q_ONE && id<=Q_MAX)ui.quantity=id==Q_ONE?1:id==Q_TEN?10:0;
    else if(id>=ROW_0 && id<=ROW_LAST){
        int i=id-ROW_0,need=threshold(game.upgrades[i]),before=game.owned[i];
        int bought=purchase(&game,i,ui.quantity,ui.upgrades);
        if(bought){char s[130];
            if(ui.upgrades)sprintf(s,"%s installed!",shop[i].upgrade);
            else if(before<need && game.owned[i]>=need)sprintf(s,"Upgrade unlocked: %s",shop[i].upgrade);
            else sprintf(s,"Bought %d x %s",bought,shop[i].name);
            notice(s);effect(1);changed=1;
        }else if(ui.upgrades && before<need){char s[120];sprintf(s,"Own %d x %s to unlock this tier.",need,shop[i].name);notice(s);}
        else notice("Bake more cookies to afford this purchase.");
    }
    if(changed)save_now();
    dirty=1;InvalidateRect(window,NULL,FALSE);
}
static void focus_step(int direction){
    static const int order[]={BAKE,PRODUCER_TAB,UPGRADE_TAB,Q_ONE,Q_TEN,Q_MAX,ROW_0,ROW_0+1,ROW_0+2,ROW_0+3,ROW_LAST,SOUND,SAVE,STATS};
    int n=(int)(sizeof(order)/sizeof(*order)),i;
    for(i=0;i<n;i++)if(order[i]==ui.focus)break;
    if(i==n)i=direction>0?-1:0;
    do{i=(i+direction+n)%n;}while(ui.upgrades && order[i]>=Q_ONE && order[i]<=Q_MAX);
    ui.focus=order[i];dirty=1;
}
static int target_at(LPARAM pos){
    int x=(short)(pos&0xffff),y=(short)((pos>>16)&0xffff);
    if(!view_w || !view_h || x<view_x || y<view_y || x>=view_x+view_w || y>=view_y+view_h)return 0;
    return hit_test(&ui,(x-view_x)*WIDTH/view_w,(y-view_y)*HEIGHT/view_h);
}
static LRESULT CALLBACK window_proc(HWND hwnd,UINT msg,WPARAM w,LPARAM l){
    switch(msg){
    case WM_GETMINMAXINFO:{MINMAXINFO *m=(MINMAXINFO*)l;m->ptMinTrackSize.x=740;m->ptMinTrackSize.y=490;return 0;}
    case WM_SIZE:{
        int cw=(int)(l&0xffff),ch=(int)((l>>16)&0xffff);if(!cw||!ch)return 0;
        view_w=cw;view_h=cw*HEIGHT/WIDTH;if(view_h>ch){view_h=ch;view_w=ch*WIDTH/HEIGHT;}
        view_x=(cw-view_w)/2;view_y=(ch-view_h)/2;dirty=1;return 0;}
    case WM_ERASEBKGND:return 1;
    case WM_PAINT:{
        PAINTSTRUCT paint;HDC dc=BeginPaint(hwnd,&paint);RECT client;GetClientRect(hwnd,&client);
        FillRect(dc,&client,(HBRUSH)GetStockObject(BLACK_BRUSH));
        if(ready){double now=clock_ms();settle(&game,now);draw_screen(&game,&ui,now);last_frame=now;dirty=0;
            SetStretchBltMode(dc,COLORONCOLOR);
            StretchDIBits(dc,view_x,view_y,view_w,view_h,0,0,WIDTH,HEIGHT,pixels,&bitmap,DIB_RGB_COLORS,SRCCOPY);}
        EndPaint(hwnd,&paint);return 0;}
    case WM_TIMER:{
        if(!ready)return 0;double now=clock_ms();
        if(now-last_save>=15000 && save_enabled)save_now();
        if(!IsIconic(hwnd) && (dirty || now-last_frame>=250 || now<ui.pulse_until+500))InvalidateRect(hwnd,NULL,FALSE);
        return 0;}
    case WM_MOUSEMOVE:{int new_hover=target_at(l);if(new_hover!=ui.hover){ui.hover=new_hover;dirty=1;}return 0;}
    case WM_LBUTTONDOWN:pressed=target_at(l);SetCapture(hwnd);ui.focus=0;return 0;
    case WM_LBUTTONUP:{int id=pressed;pressed=0;ReleaseCapture();if(id && target_at(l)==id)activate(id);return 0;}
    case WM_CAPTURECHANGED:pressed=0;return 0;
    case WM_KEYDOWN:
        if(l&((LPARAM)1<<30))return 0;
        if(w==VK_TAB){focus_step((GetKeyState(VK_SHIFT)&0x8000)?-1:1);InvalidateRect(hwnd,NULL,FALSE);return 0;}
        if(w==VK_SPACE){activate(BAKE);return 0;}
        if(w==VK_RETURN){activate(ui.focus?ui.focus:BAKE);return 0;}
        if(w=='S' && (GetKeyState(VK_CONTROL)&0x8000)){if(save_now())notice("Game saved.");return 0;}
        break;
    case WM_QUERYENDSESSION:if(ready && save_enabled)save_now();return TRUE;
    case WM_CLOSE:if(ready && save_enabled && !save_now()){
        if(MessageBoxW(hwnd,L"Autosave failed. Close the game anyway? Choose No to return and export a save.",title,MB_YESNO|MB_DEFBUTTON2|MB_ICONWARNING)!=IDYES)return 0;}
        DestroyWindow(hwnd);return 0;
    case WM_DESTROY:PostQuitMessage(0);return 0;
    }
    return DefWindowProcW(hwnd,msg,w,l);
}
int WINAPI wWinMain(HINSTANCE instance,HINSTANCE previous,wchar_t *args,int show){
    (void)previous;(void)args;
    SetProcessDPIAware();
    instance_lock=CreateMutexW(NULL,FALSE,L"Local\\CosmicCrumbsDesktopSaveV1");
    if(!instance_lock || GetLastError()==ERROR_ALREADY_EXISTS){
        MessageBoxW(NULL,L"Only one bakery can use this save at a time. Return to the open Cosmic Crumbs window.",title,MB_OK);return 0;
    }
    WNDCLASSEXW cls={0};cls.cbSize=sizeof(cls);cls.lpfnWndProc=window_proc;cls.hInstance=instance;
    cls.hIcon=LoadIconW(instance,MAKEINTRESOURCEW(1));cls.hIconSm=cls.hIcon;cls.hCursor=LoadCursorW(NULL,IDC_ARROW);
    cls.lpszClassName=L"CosmicCrumbsDesktop";
    if(!RegisterClassExW(&cls))return 1;
    RECT work={0};SystemParametersInfoW(SPI_GETWORKAREA,0,&work,0);
    int w=WIDTH,h=HEIGHT,aw=work.right-work.left-70,ah=work.bottom-work.top-85;
    if(aw>0 && w>aw){w=aw;h=w*HEIGHT/WIDTH;}if(ah>0 && h>ah){h=ah;w=h*WIDTH/HEIGHT;}
    RECT outer={0,0,w,h};AdjustWindowRect(&outer,WS_OVERLAPPEDWINDOW,FALSE);
    window=CreateWindowExW(0,cls.lpszClassName,title,WS_OVERLAPPEDWINDOW,
        work.left+(work.right-work.left-(outer.right-outer.left))/2,work.top+(work.bottom-work.top-(outer.bottom-outer.top))/2,
        outer.right-outer.left,outer.bottom-outer.top,NULL,NULL,instance,NULL);
    if(!window)return 1;
    bitmap.bmiHeader.biSize=sizeof(BITMAPINFOHEADER);bitmap.bmiHeader.biWidth=WIDTH;bitmap.bmiHeader.biHeight=-HEIGHT;
    bitmap.bmiHeader.biPlanes=1;bitmap.bmiHeader.biBitCount=32;bitmap.bmiHeader.biCompression=BI_RGB;
    start_game();ready=1;ShowWindow(window,show);UpdateWindow(window);SetTimer(window,1,50,NULL);
    MSG m;int status;while((status=GetMessageW(&m,NULL,0,0))>0){TranslateMessage(&m);DispatchMessageW(&m);}
    CloseHandle(instance_lock);return status<0?1:0;
}
