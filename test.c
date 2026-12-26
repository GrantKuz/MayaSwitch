#define TEST_BUILD
#define wWinMain AppMain
#include "main.c"
#undef wWinMain
#define VERIFY(cond) do { if(!(cond)){fprintf(f,"FAIL %d %s\n",__LINE__,#cond);fclose(f);return 1;} fprintf(f,"OK %s\n",#cond); }while(0)
static void image(PCWSTR path){
    int w=px(WIDTH),h=px(HEIGHT);
    BITMAPINFO bi={0};
    bi.bmiHeader=(BITMAPINFOHEADER){sizeof(BITMAPINFOHEADER),w,-h,1,32,BI_RGB};
    HDC dc=CreateCompatibleDC(NULL);
    BYTE *data;HBITMAP b=CreateDIBSection(dc,&bi,DIB_RGB_COLORS,(void**)&data,NULL,0);HBITMAP old=SelectObject(dc,b);
    paintPanel(dc);
    for(HWND c=GetWindow(panel,GW_CHILD);c;c=GetWindow(c,GW_HWNDNEXT)){
        if(!(GetWindowLongW(c,GWL_STYLE)&WS_VISIBLE))continue;
        int id=GetDlgCtrlID(c);RECT r;
        GetWindowRect(c,&r);MapWindowPoints(NULL,panel,(POINT*)&r,2);SetViewportOrgEx(dc,r.left,r.top,NULL);
        DRAWITEMSTRUCT d={.hwndItem=c,.CtlID=id,.hDC=dc};
        GetClientRect(c,&d.rcItem);
        if(id==LIST_ID){
            for(int i=0;i<apps.count&&i<3;i++){d.itemID=i;d.itemState=SendMessageW(appList,LB_GETCURSEL,0,0)==i?ODS_SELECTED:0;
                d.rcItem.top=i*px(38);d.rcItem.bottom=(i+1)*px(38);drawRow(&d);}
        }else drawButton(&d);
    }
    GdiFlush();
    BITMAPFILEHEADER bh={0x4d42,sizeof(bh)+40+4*w*h,0,0,sizeof(bh)+40};
    FILE *f=_wfopen(path,L"wb");
    fwrite(&bh,sizeof(bh),1,f);fwrite(&bi.bmiHeader,40,1,f);fwrite(data,4*w*h,1,f);fclose(f);
    SelectObject(dc,old);DeleteObject(b);DeleteDC(dc);
}
int WINAPI wWinMain(HINSTANCE h,HINSTANCE prev,PWSTR args,int show){
    FILE *f=fopen("tests.log","w");instance=h;
    VERIFY(paths());
    GetCurrentDirectoryW(COUNT(configDir),configDir);
    swprintf(configFile,COUNT(configFile),L"%ls\\test-%lu.txt",configDir,GetCurrentProcessId());
    WNDCLASSW tc={.hInstance=h,.lpszClassName=TRAYCLASS,.lpfnWndProc=trayProc},pc={.hInstance=h,.lpszClassName=PANELCLASS,.lpfnWndProc=panelProc};
    VERIFY(RegisterClassW(&tc)&&RegisterClassW(&pc));
    tray=CreateWindowExW(0,TRAYCLASS,TITLE,WS_POPUP,0,0,0,0,NULL,NULL,h,NULL);
    VERIFY(tray!=NULL);
    VERIFY((configOK=loadList(&apps))&&apps.count==2);
    VERIFY(insertName(&apps,L"CS2.exe")==0&&insertName(&apps,L"VALORANT-Win64-Shipping.exe")==0);
    VERIFY(insertName(&apps,L"x.cmd")==-1&&insertName(&apps,L"MayaSwitch.exe")==-1);
    Match m={0};checkName(&m,L"VALORANT-Win64-Shipping.exe",27);checkName(&m,L"cs2.EXE",7);
    VERIFY(m.total==2);
    VERIFY(scan(&m));fprintf(f,"basic scan supported: %s\n",basicDisabled?"no":"yes");
    state=OK_RATE;profile=1;VERIFY(createPanel());
    VERIFY(SendMessageW(appList,LB_GETCOUNT,0,0)==2);
    image(L"initial.bmp");
    addName(L"C:\\Programs\\Пример игры.exe");
    VERIFY(SendMessageW(appList,LB_GETCOUNT,0,0)==3);
    VERIFY(apps.count==3&&loadList(&apps)&&indexOf(&apps,L"Пример игры.exe")==2);
    VERIFY(insertName(&apps,L"ПРИМЕР ИГРЫ.exe")==0);
    SendMessageW(panel,WM_COMMAND,REMOVE,0);
    VERIFY(apps.count==2&&loadList(&apps)&&apps.count==2);
    addName(L"C:\\Programs\\powershell.exe");
    if(indexOf(&apps,L"pwsh.exe")<0)addName(L"pwsh.exe");
    VERIFY(scan(&m));fprintf(f,"active shells: %d\n",m.total);
    state=OK_RATE;profile=1;fast=true;wcscpy(active,L"Пример игры");
    fillList(2);image(L"list.bmp");
    while(apps.count>0){SendMessageW(appList,LB_SETCURSEL,0,0);removeApp();}
    VERIFY(loadList(&apps)&&apps.count==0);
    addName(L"cs2.exe");addName(L"VALORANT.exe");addName(L"my-app.exe");
    VERIFY(saveList(&apps)&&loadList(&apps)&&apps.count==3);
    checkName(&m,L"my-app.exe",10);
    VERIFY(m.active[2]);
    DeleteFileW(configFile);
    DestroyWindow(panel);fclose(f);
    return 0;
}
