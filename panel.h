#pragma once
// The entire settings UI runs only while visible, in a short-lived second
// invocation of this same executable. The tray owner keeps no UI allocations.
#define BG RGB(16,21,29)
#define CARD RGB(27,35,47)
#define FORE RGB(238,244,249)
#define SUB RGB(169,182,199)
#define LINE RGB(47,60,78)
#define MINT RGB(91,230,196)
#define BLUE RGB(104,188,255)
#define GOLD RGB(254,196,104)
#define SELECTED RGB(36,60,77)
#define RED RGB(255,157,150)
#define WIDTH 464
#define HEIGHT 646
enum { ADD=100, RUNNING, REMOVE, HIDE, LIST_ID, PER_APP, PICK_HZ };
static HWND appList,removeBtn,checkBtn,rateBtn,modeBtn;
static HFONT fonts[6];
static HBRUSH cardBrush,backBrush;
static int dpi=96;
static bool startup;
static List opened;
static Match current;
static int px(int v){return MulDiv(v,dpi,96);}
static RECT box(int x,int y,int w,int h){return (RECT){px(x),px(y),px(x+w),px(y+h)};}
static COLORREF accent(void){return paused?SUB:state!=OK_RATE?GOLD:hasApps?BLUE:MINT;}
static void rounded(HDC dc,RECT r,int radius,COLORREF color){
    HBRUSH b=CreateSolidBrush(color);HGDIOBJ ob=SelectObject(dc,b),op=SelectObject(dc,GetStockObject(NULL_PEN));
    RoundRect(dc,r.left,r.top,r.right+1,r.bottom+1,px(radius*2),px(radius*2));
    SelectObject(dc,op);SelectObject(dc,ob);DeleteObject(b);
}
static void label(HDC dc,PCWSTR text,RECT area,int font,COLORREF color,UINT align){
    HFONT old=SelectObject(dc,fonts[font]);
    SetBkMode(dc,TRANSPARENT);SetTextColor(dc,color);
    DrawTextW(dc,text,-1,&area,DT_NOPREFIX|DT_SINGLELINE|DT_VCENTER|DT_END_ELLIPSIS|align);
    SelectObject(dc,old);
}
#include "meter.h"
static void paintPanel(HDC dc){
    if(testing){paintMeter(dc);return;}
    RECT all;GetClientRect(panel,&all);FillRect(dc,&all,backBrush);
    DrawIconEx(dc,px(24),px(20),LoadIconW(instance,MAKEINTRESOURCEW(1)),px(32),px(32),0,NULL,DI_NORMAL);
    label(dc,L"LAMZU Maya X 8K",box(68,17,245,38),3,FORE,0);
    COLORREF tint=accent();
    PCWSTR chip=paused?UI_PAUSE:state==OK_RATE?UI_AUTO:UI_WAIT;
    int cw=state==OK_RATE||paused?82:108;
    rounded(dc,box(440-cw,22,cw,28),14,CARD);
    rounded(dc,box(453-cw,33,6,6),3,tint);
    label(dc,chip,box(459-cw,21,cw-24,29),1,tint,DT_CENTER);
    rounded(dc,box(24,70,416,116),16,CARD);
    label(dc,UI_RATE,box(42,80,150,22),1,SUB,0);
    label(dc,paused?L"":active,box(194,80,226,22),1,tint,DT_RIGHT);
    WCHAR rate[16]=L"—";
    if(state==OK_RATE)swprintf(rate,COUNT(rate),L"%d",currentHz);
    RECT rr=box(40,96,157,57);
    label(dc,rate,rr,5,FORE,0);
    SIZE ext;HFONT old=SelectObject(dc,fonts[5]);GetTextExtentPoint32W(dc,rate,(int)wcslen(rate),&ext);SelectObject(dc,old);
    RECT units=box(0,109,225,39);units.left=rr.left+ext.cx+px(8);label(dc,UI_HZ,units,4,tint,0);
    WCHAR info[128];
    if(state==OK_RATE)swprintf(info,COUNT(info),UI_PROFILE,(int)profile,messages[state]);
    else wcscpy(info,messages[state]);
    label(dc,info,box(42,149,378,26),0,state==OK_RATE?SUB:tint,0);
    HPEN pen=CreatePen(PS_SOLID,max(px(2),1),tint);HPEN oldPen=SelectObject(dc,pen);
    if(state==OK_RATE){
        int step=48-8*max(0,rateIndex(currentHz));
        MoveToEx(dc,px(306),px(138),NULL);
        for(int x=314;x+step/2<=418;x+=step){
            LineTo(dc,px(x),px(138));LineTo(dc,px(x),px(115));
            LineTo(dc,px(x+step/2),px(115));LineTo(dc,px(x+step/2),px(138));
        }
        LineTo(dc,px(418),px(138));
    }else{
        for(int x=311;x<417;x+=8){MoveToEx(dc,px(x),px(126),NULL);LineTo(dc,px(x+3),px(126));}
    }
    SelectObject(dc,oldPen);DeleteObject(pen);
    label(dc,UI_APPS,box(24,198,256,32),2,FORE,0);
    rounded(dc,box(24,238,416,126),12,CARD);
    if(!apps.count)label(dc,UI_DROP_HERE,box(32,240,400,120),1,SUB,DT_CENTER);
    label(dc,UI_WHEN_CLOSED,box(24,413,322,35),1,SUB,0);
    label(dc,UI_DEFAULT_RATE,box(342,413,98,35),2,MINT,DT_RIGHT);
    rounded(dc,box(24,453,416,1),0,LINE);
}
static void drawButton(DRAWITEMSTRUCT *d){
    HDC dc=d->hDC;RECT r=d->rcItem;
    int id=d->CtlID;
    WCHAR title[100];GetWindowTextW(d->hwndItem,title,COUNT(title));
    bool down=(d->itemState&ODS_SELECTED)!=0,enabled=IsWindowEnabled(d->hwndItem);
    FillRect(dc,&r,backBrush);
    if(id==PICK_HZ){
        COLORREF color=enabled?BLUE:SUB;
        rounded(dc,r,9,down?SELECTED:CARD);
        HPEN pen=CreatePen(PS_SOLID,max(1,px(2)),color),oldPen=SelectObject(dc,pen);
        MoveToEx(dc,px(13),px(14),NULL);LineTo(dc,px(18),px(19));LineTo(dc,px(24),px(13));
        SelectObject(dc,oldPen);DeleteObject(pen);
        label(dc,title,box(28,0,74,34),2,color,DT_RIGHT);
    }else if(id==TOGGLE||id==STARTUP||id==PER_APP){
        bool on=id==PER_APP?apps.perApp:id==TOGGLE?!paused:startup;
        label(dc,title,r,1,down?MINT:FORE,0);
        int x=416-39;
        rounded(dc,box(x,10,39,22),11,on?MINT:LINE);
        rounded(dc,box(x+(on?20:3),13,16,16),8,on?BG:FORE);
    }else{
        COLORREF bg=id==HIDE?(down?RGB(73,186,159):MINT):down?LINE:CARD;
        COLORREF fg=!enabled?RGB(103,121,143):id==HIDE?BG:id==ADD?MINT:id==REMOVE?RED:FORE;
        rounded(dc,r,10,bg);label(dc,title,r,1,fg,DT_CENTER);
    }
    if((d->itemState&ODS_FOCUS)&&!(d->itemState&ODS_NOFOCUSRECT)){
        InflateRect(&r,-px(3),-px(3));DrawFocusRect(dc,&r);
    }
}
static void drawRow(DRAWITEMSTRUCT *d){
    if(d->itemID>=(unsigned)apps.count)return;
    HDC dc=d->hDC;RECT r=d->rcItem;
    int i=(int)d->itemID;
    bool sel=(d->itemState&ODS_SELECTED)!=0, running=current.active[i];
    FillRect(dc,&r,cardBrush);
    if(sel){InflateRect(&r,0,-1);rounded(dc,r,7,SELECTED);}
    RECT dot={px(11),r.top+(r.bottom-r.top-px(7))/2,px(18),0};
    dot.bottom=dot.top+px(7);rounded(dc,dot,4,running?BLUE:RGB(99,119,145));
    RECT text=r;text.left+=px(29);text.right-=px(11);
    if(apps.perApp){
        WCHAR hz[16];swprintf(hz,COUNT(hz),UI_RATE_FMT,ruleHz(&apps,i));
        RECT value=text;value.left=value.right-px(74);
        label(dc,hz,value,1,sel||running?BLUE:SUB,DT_RIGHT);
        text.right-=px(82);
    }
    if(running){
        RECT status=text;status.left=status.right-px(82);
        label(dc,UI_RUNNING,status,0,BLUE,DT_RIGHT);text.right-=px(90);
    }
    label(dc,apps.rows[i].name,text,1,sel||running?FORE:SUB,0);
}
static int selectedRow(void){return (int)SendMessageW(appList,LB_GETCURSEL,0,0);}
static int selectedHz(void){
    if(!apps.perApp)return apps.sharedHz;
    int i=selectedRow();
    return i>=0&&i<apps.count?ruleHz(&apps,i):0;
}
static void optionButtons(void){
    EnableWindow(removeBtn,selectedRow()!=LB_ERR);
    int hz=selectedHz();
    WCHAR text[24]=UI_NO_RATE;
    if(hz)swprintf(text,COUNT(text),UI_RATE_FMT,hz);
    SetWindowTextW(rateBtn,text);
    EnableWindow(rateBtn,hz!=0);
    InvalidateRect(rateBtn,NULL,FALSE);InvalidateRect(modeBtn,NULL,FALSE);
}
static void fillList(int sel){
    SendMessageW(appList,WM_SETREDRAW,FALSE,0);
    SendMessageW(appList,LB_RESETCONTENT,0,0);
    for(int i=0;i<apps.count;i++)SendMessageW(appList,LB_ADDSTRING,0,(LPARAM)apps.rows[i].name);
    if(apps.perApp&&sel<0)sel=0;
    if(sel>=0&&apps.count)SendMessageW(appList,LB_SETCURSEL,min(sel,apps.count-1),0);
    SendMessageW(appList,WM_SETREDRAW,TRUE,0);
    ShowWindow(appList,apps.count?SW_SHOW:SW_HIDE);optionButtons();
    InvalidateRect(panel,NULL,FALSE);InvalidateRect(appList,NULL,TRUE);
}
static void syncPanel(void){
    if(!IsWindow(tray)){PostMessageW(panel,WM_CLOSE,0,0);return;}
    DWORD_PTR v;
    if(!SendMessageTimeoutW(tray,QUERY_STATE,0,0,SMTO_ABORTIFHUNG,2000,&v))return;
    state=v&255;if(state>CONFIG_ERROR)state=CHECKING;
    hasApps=(v&256)!=0;paused=(v&512)!=0;profile=(BYTE)(v>>24);
    currentHz=(int)((v>>10)&0x3fff);
    if(state==OK_RATE&&rateIndex(currentHz)<0)state=CHECKING;
    GetWindowTextW(tray,active,COUNT(active));
    startup=startupExists(false);
    scan(&current);optionButtons();
    RedrawWindow(panel,NULL,NULL,RDW_INVALIDATE|RDW_ALLCHILDREN);
}
static void warn(PCWSTR msg){MessageBoxW(panel,msg,TITLE,MB_OK|MB_ICONINFORMATION);}
static void commit(int select){
    if(!saveList(&apps)){
        loadList(&apps);warn(UI_SAVE_ERROR);select=-1;
    }else PostMessageW(tray,RELOAD,0,0);
    scan(&current);
    fillList(select);
}
static void chooseHz(int hz){
    int row=selectedRow();
    if(rateIndex(hz)<0||!selectedHz()||selectedHz()==hz)return;
    if(apps.perApp)apps.rows[row].hz=hz;
    else apps.sharedHz=hz;
    commit(row);
}
static HMENU rateMenu(void){
    HMENU menu=CreatePopupMenu();
    if(!menu)return NULL;
    for(int i=0;i<(int)COUNT(rates);i++){
        WCHAR text[24];
        swprintf(text,COUNT(text),UI_RATE_FMT,rates[i].hz);
        AppendMenuW(menu,MF_STRING,i+1,text);
    }
    int index=rateIndex(selectedHz());
    if(index>=0)CheckMenuRadioItem(menu,1,COUNT(rates),index+1,MF_BYCOMMAND);
    return menu;
}
static void pickHz(void){
    if(!selectedHz())return;
    HMENU menu=rateMenu();
    if(!menu)return;
    RECT r;GetWindowRect(rateBtn,&r);
    int id=TrackPopupMenu(menu,TPM_RETURNCMD|TPM_RIGHTALIGN,r.right,r.bottom+px(3),0,panel,NULL);
    DestroyMenu(menu);
    if(id>0&&id<=(int)COUNT(rates))chooseHz(rates[id-1].hz);
}
static void removeApp(void){
    int i=(int)SendMessageW(appList,LB_GETCURSEL,0,0);
    if(i<0||i>=apps.count)return;
    apps.count--;
    if(i<apps.count)memmove(apps.rows+i,apps.rows+i+1,(apps.count-i)*sizeof(apps.rows[0]));
    commit(i);
}
static void addName(PCWSTR name){
    int r=insertName(&apps,fileName(name));
    if(r==1)commit(apps.count-1);
    else if(r==0){fillList(indexOf(&apps,canonical(fileName(name))));warn(UI_DUPLICATE);}
    else warn(r==-2?UI_LIMIT:UI_OTHER_EXE);
}
static void addFile(void){
    WCHAR path[8192]={0};
    OPENFILENAMEW dialog={.lStructSize=sizeof(dialog),.hwndOwner=panel,.lpstrFile=path,.nMaxFile=COUNT(path),
        .lpstrTitle=UI_ADD_APP,.lpstrFilter=UI_FILTER,
        .Flags=OFN_EXPLORER|OFN_NOCHANGEDIR|OFN_FILEMUSTEXIST|OFN_PATHMUSTEXIST|OFN_HIDEREADONLY};
    HMODULE dll=LoadLibraryExW(L"comdlg32.dll",NULL,LOAD_LIBRARY_SEARCH_SYSTEM32);
    typedef BOOL (WINAPI *PickFn)(LPOPENFILENAMEW);
    PickFn pick=dll?(PickFn)GetProcAddress(dll,"GetOpenFileNameW"):NULL;
    if(!pick)warn(UI_DROP_HINT);
    else if(pick(&dialog))addName(path);
    if(dll)FreeLibrary(dll);
}
static void dropFiles(HDROP files){
    UINT n=DragQueryFileW(files,0xffffffff,NULL,0);int before=apps.count;
    WCHAR path[8192];
    for(UINT i=0;i<n;i++){
        if(DragQueryFileW(files,i,NULL,0)>=COUNT(path))continue;
        if(!DragQueryFileW(files,i,path,COUNT(path)))continue;
        DWORD attr=GetFileAttributesW(path);
        if(attr!=INVALID_FILE_ATTRIBUTES&&!(attr&FILE_ATTRIBUTE_DIRECTORY))insertName(&apps,fileName(path));
    }
    DragFinish(files);
    if(apps.count!=before)commit(apps.count-1);
    else warn(UI_NO_NEW_FILES);
}
static DWORD visiblePids[1024];
static int pidCount;
static BOOL CALLBACK visibleWindow(HWND w,LPARAM lp){
    if(!IsWindowVisible(w)||!GetWindowTextLengthW(w)||GetWindow(w,GW_OWNER))return TRUE;
    DWORD pid=0;GetWindowThreadProcessId(w,&pid);
    if(pid&&pid!=GetCurrentProcessId())visiblePids[pidCount++]=pid;
    return pidCount<(int)COUNT(visiblePids);
}
static int compareNames(const void *a,const void *b){return _wcsicmp(((const Rule*)a)->name,((const Rule*)b)->name);}
static void runningApps(void){
    pidCount=0;opened.count=0;EnumWindows(visibleWindow,0);
    HANDLE snapshot=CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS,0);
    if(snapshot==INVALID_HANDLE_VALUE){warn(messages[SCAN_ERROR]);return;}
    PROCESSENTRY32W e={.dwSize=sizeof(e)};
    if(Process32FirstW(snapshot,&e))do{
        for(int i=0;i<pidCount;i++)if(e.th32ProcessID==visiblePids[i]){
            if(indexOf(&apps,canonical(e.szExeFile))<0)insertName(&opened,e.szExeFile);
            break;
        }
    }while(Process32NextW(snapshot,&e));
    CloseHandle(snapshot);
    if(!opened.count){warn(UI_NO_WINDOWS);return;}
    qsort(opened.rows,opened.count,sizeof(opened.rows[0]),compareNames);
    HMENU menu=CreatePopupMenu();
    for(int i=0;i<opened.count;i++){
        WCHAR shown[530];int j=0;
        for(PCWSTR p=opened.rows[i].name;*p;p++){shown[j++]=*p;if(*p=='&')shown[j++]='&';}
        shown[j]=0;AppendMenuW(menu,MF_STRING,i+1,shown);
    }
    RECT r;GetWindowRect(GetDlgItem(panel,RUNNING),&r);
    int id=TrackPopupMenu(menu,TPM_RETURNCMD,r.left,r.bottom,0,panel,NULL);
    DestroyMenu(menu);if(id>0&&id<=opened.count)addName(opened.rows[id-1].name);
}
static HWND button(int id,PCWSTR name,int x,int y,int w,int h){
    HWND b=CreateWindowExW(0,L"BUTTON",name,WS_CHILD|WS_TABSTOP|WS_VISIBLE|BS_OWNERDRAW,
        px(x),px(y),px(w),px(h),panel,(HMENU)(INT_PTR)id,instance,NULL);
    SendMessageW(b,WM_SETFONT,(WPARAM)fonts[1],0);return b;
}
static LRESULT CALLBACK panelProc(HWND w,UINT msg,WPARAM wp,LPARAM lp){
    switch(msg){
    case WM_ERASEBKGND:return TRUE;
    case CHECK_NOW:meterPage(true);return 0;
    case WM_INPUT:
        if(testing)receiveMotion((HRAWINPUT)lp);
        break;
    case WM_INPUT_DEVICE_CHANGE:
        if(testing&&wp==GIDC_REMOVAL&&(HANDLE)lp==meter.mouse)resetMeter();
        return 0;
    case WM_TIMER:
        if(testing&&wp==SAMPLE_TIMER){
            LARGE_INTEGER now;QueryPerformanceCounter(&now);
            sampleMeter(&meter,now.QuadPart);
            RECT area=box(24,70,416,438);InvalidateRect(w,&area,FALSE);
        }
        return 0;
    case WM_PAINT:{
        if(testing){
            PAINTSTRUCT ps;HDC dc=BeginPaint(w,&ps);
            HDC mem=CreateCompatibleDC(dc);
            HBITMAP buf=CreateCompatibleBitmap(dc,px(WIDTH),px(HEIGHT));
            HBITMAP prev=SelectObject(mem,buf);
            paintMeter(mem);
            BitBlt(dc,0,0,px(WIDTH),px(HEIGHT),mem,0,0,SRCCOPY);
            SelectObject(mem,prev);DeleteObject(buf);DeleteDC(mem);
            EndPaint(w,&ps);return 0;
        }
        PAINTSTRUCT ps;HDC dc=BeginPaint(w,&ps);paintPanel(dc);EndPaint(w,&ps);return 0;
    }
    case WM_DRAWITEM:{
        DRAWITEMSTRUCT *d=(DRAWITEMSTRUCT*)lp;
        if(d->CtlType==ODT_LISTBOX)drawRow(d);else drawButton(d);
        return TRUE;
    }
    case WM_CTLCOLORLISTBOX:return (LRESULT)cardBrush;
    case WM_MEASUREITEM:((MEASUREITEMSTRUCT*)lp)->itemHeight=px(38);return TRUE;
    case WM_DROPFILES:dropFiles((HDROP)wp);return 0;
    case CHANGED:syncPanel();return 0;
    case WM_COMMAND:
        switch(LOWORD(wp)){
        case ADD:addFile();break;
        case RUNNING:runningApps();break;
        case REMOVE:removeApp();break;
        case PER_APP:setPerApp(&apps,!apps.perApp);commit(selectedRow());break;
        case PICK_HZ:pickHz();break;
        case HIDE:if(testing){resetMeter();InvalidateRect(w,NULL,FALSE);}else DestroyWindow(w);break;
        case IDCANCEL:if(testing)meterPage(false);else DestroyWindow(w);break;
        case CHECK_NOW:meterPage(!testing);break;
        case TOGGLE:case STARTUP:PostMessageW(tray,LOWORD(wp),0,0);break;
        case LIST_ID:optionButtons();break;
        }
        return 0;
    case WM_SYSCOMMAND:if((wp&0xfff0)==SC_MINIMIZE){DestroyWindow(w);return 0;}break;
    case WM_DESTROY:stopMeter();PostQuitMessage(0);return 0;
    }
    return DefWindowProcW(w,msg,wp,lp);
}
static bool createPanel(void){
    RECT work;SystemParametersInfoW(SPI_GETWORKAREA,0,&work,0);
    HDC dc=GetDC(NULL);dpi=GetDeviceCaps(dc,LOGPIXELSY);ReleaseDC(NULL,dc);
    dpi=min(dpi,max(72,(work.bottom-work.top-65)*96/HEIGHT));
    DWORD style=WS_CAPTION|WS_SYSMENU|WS_MINIMIZEBOX|WS_CLIPCHILDREN;
    RECT outer=box(0,0,WIDTH,HEIGHT);AdjustWindowRectEx(&outer,style,FALSE,0);
    int w=outer.right-outer.left,h=outer.bottom-outer.top;
    int fontSize[]={13,14,16,18,21,44};
    for(int i=0;i<6;i++)fonts[i]=CreateFontW(-px(fontSize[i]),0,0,0,i?600:400,0,0,0,DEFAULT_CHARSET,
        OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,CLEARTYPE_QUALITY,DEFAULT_PITCH,L"Segoe UI");
    cardBrush=CreateSolidBrush(CARD);backBrush=CreateSolidBrush(BG);
    panel=CreateWindowExW(0,PANELCLASS,TITLE,style,(work.left+work.right-w)/2,(work.top+work.bottom-h)/2,
                          w,h,NULL,NULL,instance,NULL);
    if(!panel)return false;
    int dark=1;DwmSetWindowAttribute(panel,20,&dark,sizeof(dark));
    appList=CreateWindowExW(0,L"LISTBOX",UI_APPS,WS_VISIBLE|WS_CHILD|WS_VSCROLL|WS_TABSTOP|
        LBS_HASSTRINGS|LBS_NOTIFY|LBS_NOINTEGRALHEIGHT|LBS_OWNERDRAWFIXED,
        px(30),px(244),px(404),3*px(38),panel,(HMENU)(INT_PTR)LIST_ID,instance,NULL);
    button(ADD,UI_ADD,24,374,143,36);
    button(RUNNING,UI_OPEN_APPS,175,374,151,36);
    removeBtn=button(REMOVE,UI_REMOVE,334,374,106,36);
    rateBtn=button(PICK_HZ,L"",326,197,114,34);
    modeBtn=button(PER_APP,UI_PER_APP,24,461,416,42);
    button(TOGGLE,UI_AUTOMATIC,24,503,416,42);
    button(STARTUP,UI_STARTUP,24,545,416,42);
    checkBtn=button(CHECK_NOW,UI_CHECK,24,587,174,40);
    button(HIDE,UI_HIDE,210,587,230,40);
    DragAcceptFiles(panel,TRUE);
    loadList(&apps);fillList(-1);syncPanel();
#ifndef TEST_BUILD
    ShowWindow(panel,SW_SHOWNORMAL);UpdateWindow(panel);
#endif
    return true;
}
