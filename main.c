#include <windows.h>
#include <windowsx.h>
#include <shellapi.h>
#include <tlhelp32.h>
#include <commdlg.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <stdio.h>
#include <wchar.h>
#include <dwmapi.h>
#define COUNT(a) (sizeof(a)/sizeof((a)[0]))
#include "language.h"
#include "apps.h"
#include "device.h"

#ifdef TEST_BUILD
#define TRAYCLASS L"MayaSwitch.Test.Tray"
#define PANELCLASS L"MayaSwitch.Test.Settings"
#else
#define TRAYCLASS L"MayaSwitch.Tray.2"
#define PANELCLASS L"MayaSwitch.Settings.2"
#endif
#define TITLE L"Maya Switch"
enum { TRAY_ICON=WM_APP+10, OPEN, RELOAD, CHANGED, QUERY_STATE, CHECK_NOW, TOGGLE, STARTUP, EXIT_APP };
static HINSTANCE instance;
static HWND tray, panel;
static UINT taskbar;
static PCWSTR runKey=L"Software\\Microsoft\\Windows\\CurrentVersion\\Run";
static int state=CHECKING;
static bool paused,configOK,hasApps;
static int currentHz=DESKTOP_HZ;
static BYTE profile;
static WCHAR active[256]=UI_DESKTOP;
static NOTIFYICONDATAW nid={.cbSize=sizeof(nid)};
static HICON icons[4];
static bool startupExists(bool change){
    WCHAR cmd[2100],stored[2100]={0},installed[1200];
    swprintf(cmd,COUNT(cmd),L"\"%ls\" --tray",currentExe);
    WCHAR local[1024]={0};
    GetEnvironmentVariableW(L"LOCALAPPDATA",local,COUNT(local));
    swprintf(installed,COUNT(installed),L"\"%ls\\Programs\\MayaSwitch\\MayaSwitch.exe\" --tray",local);
    DWORD size=sizeof(stored)-2;
    LONG err=RegGetValueW(HKEY_CURRENT_USER,runKey,L"MayaSwitch",RRF_RT_REG_SZ,NULL,stored,&size);
    bool set=err==ERROR_SUCCESS&&(same(stored,cmd)||same(stored,installed));
    if(!change)return set;
    if(set)return RegDeleteKeyValueW(HKEY_CURRENT_USER,runKey,L"MayaSwitch")==ERROR_SUCCESS;
    if(err!=ERROR_FILE_NOT_FOUND&&err!=ERROR_PATH_NOT_FOUND)return false;
    return RegSetKeyValueW(HKEY_CURRENT_USER,runKey,L"MayaSwitch",REG_SZ,cmd,(DWORD)(wcslen(cmd)+1)*2)==ERROR_SUCCESS;
}
static void openPanel(bool test){
    HWND w=FindWindowW(PANELCLASS,NULL);
    if(w){ShowWindowAsync(w,SW_RESTORE);SetForegroundWindow(w);if(test)PostMessageW(w,CHECK_NOW,0,0);return;}
    WCHAR cmd[2140];swprintf(cmd,COUNT(cmd),L"\"%ls\" %ls",currentExe,test?L"--test":L"--panel");
    PROCESS_INFORMATION process={0};STARTUPINFOW si={.cb=sizeof(si)};
    if(CreateProcessW(currentExe,cmd,NULL,NULL,FALSE,0,NULL,NULL,&si,&process)){
        CloseHandle(process.hThread);CloseHandle(process.hProcess);
    }
}
static void writeStatus(void){
    WCHAR file[1060],line[600],note[120];
    swprintf(file,COUNT(file),L"%ls\\status.txt",configDir);
    SYSTEMTIME t;GetLocalTime(&t);
    if(state==OK_RATE)swprintf(note,COUNT(note),UI_STATUS,currentHz,(int)profile,messages[state]);
    else swprintf(note,COUNT(note),L"— | %ls",messages[state]);
    swprintf(line,COUNT(line),L"%04u-%02u-%02uT%02u:%02u:%02u | %ls | %ls",
        t.wYear,t.wMonth,t.wDay,t.wHour,t.wMinute,t.wSecond,paused?UI_PAUSE:active,note);
    char bytes[2400];
    int n=WideCharToMultiByte(CP_UTF8,0,line,-1,bytes,sizeof(bytes),NULL,NULL);
    if(n<=1)return;
    CreateDirectoryW(configDir,NULL);
    HANDLE h=CreateFileW(file,GENERIC_WRITE,FILE_SHARE_READ,NULL,CREATE_ALWAYS,FILE_ATTRIBUTE_NORMAL,NULL);
    if(h!=INVALID_HANDLE_VALUE){DWORD wrote;WriteFile(h,bytes,n-1,&wrote,NULL);CloseHandle(h);}
}
static void publish(bool add){
    SetWindowTextW(tray,active);
    nid.hWnd=tray;nid.uID=1;nid.uCallbackMessage=TRAY_ICON;
    nid.uFlags=NIF_ICON|NIF_TIP|NIF_MESSAGE;
    nid.hIcon=icons[paused?3:state!=OK_RATE?2:hasApps?1:0];
    if(state==OK_RATE)swprintf(nid.szTip,COUNT(nid.szTip),UI_TIP,active,currentHz);
    else swprintf(nid.szTip,COUNT(nid.szTip),L"Maya Switch · %ls",messages[state]);
    if(!Shell_NotifyIconW(add?NIM_ADD:NIM_MODIFY,&nid)&&!add)Shell_NotifyIconW(NIM_ADD,&nid);
    HWND w=FindWindowW(PANELCLASS,NULL);
    if(w)PostMessageW(w,CHANGED,0,0);
    if(!add)writeStatus();
}
static void tick(bool force){
    static ULONGLONG next=0;
    static unsigned failures=0;
    static bool grace=false;
    static DWORD interval=0;
    LASTINPUTINFO input={.cbSize=sizeof(input)};
    DWORD idle=GetLastInputInfo(&input)?(DWORD)(GetTickCount()-input.dwTime):0;
    ULONGLONG now=GetTickCount64();
    int previous=state;BYTE prevProfile=profile;
    bool changed=false;
    DWORD period=1600;
    if(paused){state=STOPPED;period=0;grace=false;}
    else if(!configOK){state=CONFIG_ERROR;period=0;}
    else{
        Match match;
        if(!scan(&match)){state=SCAN_ERROR;next=0;}
        else if(hasApps&&!match.total&&!force&&!grace){
            grace=true;period=480;
        }else{
            grace=false;
            int requested=targetHz(&match);
            bool switching=currentHz!=requested;
            changed=switching||hasApps!=(match.total>0)||wcscmp(active,match.description)!=0;
            hasApps=match.total>0;
            currentHz=requested;
            if(changed)wcscpy(active,match.description);
            if(!hasApps&&idle>60000)period=4000;
            if(basicDisabled)period=max(period,2400);
            if(force||switching||(now>=next&&(idle<10000||state==SCAN_ERROR))){
#ifdef TEST_BUILD
                state=OK_RATE;profile=1;
#else
                state=applyRate(currentHz,&profile);
#endif
                if(state==OK_RATE){next=now+60000;failures=0;}
                else{
                    if(force||switching)failures=0;
                    if(failures<5)failures++;
                    next=now+(failures<3?1400:failures==3?4000:10000);
                }
            }
        }
    }
    if(period!=interval){
        if(interval)KillTimer(tray,1);
        if(period)SetTimer(tray,1,period,NULL);
        interval=period;
    }
    if(force||previous!=state||changed||prevProfile!=profile)publish(false);
}
static void trayMenu(void){
    HMENU menu=CreatePopupMenu();
    AppendMenuW(menu,MF_STRING,OPEN,UI_SETTINGS);
    AppendMenuW(menu,MF_STRING,CHECK_NOW,UI_CHECK_RATE);
    AppendMenuW(menu,MF_SEPARATOR,0,NULL);
    AppendMenuW(menu,MF_STRING|(!paused?MF_CHECKED:0),TOGGLE,UI_AUTOMATIC);
    AppendMenuW(menu,MF_STRING|(startupExists(false)?MF_CHECKED:0),STARTUP,UI_STARTUP);
    AppendMenuW(menu,MF_SEPARATOR,0,NULL);
    AppendMenuW(menu,MF_STRING,EXIT_APP,UI_EXIT);
    SetMenuDefaultItem(menu,OPEN,FALSE);
    POINT p;GetCursorPos(&p);SetForegroundWindow(tray);
    int id=TrackPopupMenu(menu,TPM_RETURNCMD|TPM_RIGHTBUTTON,p.x,p.y,0,tray,NULL);
    DestroyMenu(menu);
    if(id)PostMessageW(tray,id,0,0);
    PostMessageW(tray,WM_NULL,0,0);
}
static LRESULT CALLBACK trayProc(HWND w,UINT msg,WPARAM wp,LPARAM lp){
    if(taskbar&&msg==taskbar){publish(true);return 0;}
    switch(msg){
    case TRAY_ICON:
        if(lp==WM_LBUTTONUP)openPanel(false);
        if(lp==WM_RBUTTONUP)trayMenu();
        return 0;
    case WM_TIMER:
        if(wp==2){KillTimer(w,2);if(!paused)tick(true);}
        else tick(false);
        return 0;
    case WM_DEVICECHANGE:
        if(wp==7&&!paused)SetTimer(w,2,900,NULL);
        return TRUE;
    case WM_POWERBROADCAST:
        if(wp==PBT_APMRESUMEAUTOMATIC&&!paused)SetTimer(w,2,1200,NULL);
        return TRUE;
    case OPEN:openPanel(false);return 0;
    case RELOAD:configOK=loadList(&apps);tick(true);return 0;
    case TOGGLE:paused=!paused;tick(true);return 0;
    case CHECK_NOW:openPanel(true);return 0;
    case STARTUP:
        if(!startupExists(true))MessageBoxW(FindWindowW(PANELCLASS,NULL),UI_STARTUP_ERROR,TITLE,MB_ICONWARNING);
        if(FindWindowW(PANELCLASS,NULL))PostMessageW(FindWindowW(PANELCLASS,NULL),CHANGED,0,0);
        return 0;
    // Keep the entire cross-process reply within 32 bits.
    case QUERY_STATE:return state|(hasApps<<8)|(paused<<9)|(currentHz<<10)|(profile<<24);
    case EXIT_APP:case WM_CLOSE:DestroyWindow(w);return 0;
    case WM_DESTROY:{
        KillTimer(w,1);KillTimer(w,2);
        HWND ui=FindWindowW(PANELCLASS,NULL);
        if(ui)PostMessageW(ui,WM_CLOSE,0,0);
        Shell_NotifyIconW(NIM_DELETE,&nid);PostQuitMessage(0);return 0;
    }
    }
    return DefWindowProcW(w,msg,wp,lp);
}

#include "panel.h"

int WINAPI wWinMain(HINSTANCE h,HINSTANCE prev,PWSTR args,int show){
    instance=h;
    if(!paths())return 1;
    bool test=same(args,L"--test");
    bool settings=test||same(args,L"--panel"), silent=same(args,L"--tray");
    PCWSTR cls=settings?PANELCLASS:TRAYCLASS;
    HANDLE lock=CreateMutexW(NULL,FALSE,cls);
    if(!lock)return 1;
    if(GetLastError()==ERROR_ALREADY_EXISTS){
        HWND found=NULL;
        for(int i=0;i<20&&!found;i++){found=FindWindowW(cls,NULL);if(!found)Sleep(30);}
        if(found&&!silent){
            if(settings){ShowWindowAsync(found,SW_RESTORE);SetForegroundWindow(found);if(test)PostMessageW(found,CHECK_NOW,0,0);}
            else PostMessageW(found,OPEN,0,0);
        }
        CloseHandle(lock);return 0;
    }
    WNDCLASSW wc={.hInstance=h,.lpszClassName=cls,.lpfnWndProc=settings?panelProc:trayProc,
                  .hIcon=LoadIconW(h,MAKEINTRESOURCEW(1)),.hCursor=LoadCursorW(NULL,IDC_ARROW)};
    if(!RegisterClassW(&wc))return 2;
    if(settings){
        tray=FindWindowW(TRAYCLASS,NULL);
        if(!tray||!createPanel())return 3;
        if(test)meterPage(true);
    }else{
        taskbar=RegisterWindowMessageW(L"TaskbarCreated");
        tray=CreateWindowExW(WS_EX_TOOLWINDOW,cls,TITLE,WS_POPUP,0,0,0,0,NULL,NULL,h,NULL);
        if(!tray)return 4;
        for(int i=0;i<4;i++)icons[i]=LoadImageW(instance,MAKEINTRESOURCEW(i+1),IMAGE_ICON,
            GetSystemMetrics(SM_CXSMICON),GetSystemMetrics(SM_CYSMICON),LR_DEFAULTCOLOR|LR_SHARED);
        configOK=loadList(&apps);
        publish(true);
        if(!silent)openPanel(false);
        tick(true);
    }
    MSG m;
    while(GetMessageW(&m,NULL,0,0)>0){
        if(settings&&m.message==WM_KEYDOWN){
            if(m.wParam==VK_ESCAPE){if(testing)meterPage(false);else SendMessageW(panel,WM_CLOSE,0,0);continue;}
            if(m.wParam==VK_DELETE&&GetFocus()==appList){removeApp();continue;}
        }
        if(settings&&m.message!=WM_INPUT&&IsDialogMessageW(panel,&m))continue;
        TranslateMessage(&m);DispatchMessageW(&m);
    }
    CloseHandle(lock);return 0;
}
