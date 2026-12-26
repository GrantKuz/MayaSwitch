#define TEST_BUILD
#define wWinMain AppMain
#include "main.c"
#undef wWinMain
#define VERIFY(cond) do { if(!(cond)){fprintf(f,"FAIL %d %s\n",__LINE__,#cond);fclose(f);return 1;} fprintf(f,"OK %s\n",#cond); }while(0)
static void image(PCWSTR path){
    int w=px(WIDTH),h=px(HEIGHT);
    BITMAPINFO bi={0};
    bi.bmiHeader=(BITMAPINFOHEADER){.biSize=sizeof(BITMAPINFOHEADER),.biWidth=w,.biHeight=-h,
                                    .biPlanes=1,.biBitCount=32,.biCompression=BI_RGB};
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
static void selectRule(int i){
    SendMessageW(appList,LB_SETCURSEL,i,0);
    SendMessageW(panel,WM_COMMAND,MAKEWPARAM(LIST_ID,LBN_SELCHANGE),(LPARAM)appList);
}
static bool menuMatches(int hz){
    WCHAR title[24],expected[24];GetWindowTextW(rateBtn,title,COUNT(title));
    swprintf(expected,COUNT(expected),UI_RATE_FMT,hz);
    HMENU menu=rateMenu();
    bool ok=menu&&GetMenuItemCount(menu)==5&&same(title,expected);
    for(int i=0;ok&&i<5;i++){
        UINT flags=GetMenuState(menu,i,MF_BYPOSITION);
        ok=((flags&MF_CHECKED)!=0)==(rates[i].hz==hz);
    }
    if(menu)DestroyMenu(menu);
    return ok;
}
int WINAPI wWinMain(HINSTANCE h,HINSTANCE prev,PWSTR args,int show){
    FILE *f=fopen("tests.log","w");instance=h;
    VERIFY(paths());
    GetCurrentDirectoryW(COUNT(configDir),configDir);
    swprintf(configFile,COUNT(configFile),L"%ls\\test-%lu.tsv",configDir,GetCurrentProcessId());
    swprintf(legacyFile,COUNT(legacyFile),L"%ls\\test-%lu.txt",configDir,GetCurrentProcessId());
    WNDCLASSW tc={.hInstance=h,.lpszClassName=TRAYCLASS,.lpfnWndProc=trayProc},pc={.hInstance=h,.lpszClassName=PANELCLASS,.lpfnWndProc=panelProc};
    VERIFY(RegisterClassW(&tc)&&RegisterClassW(&pc));
    tray=CreateWindowExW(0,TRAYCLASS,UI_DESKTOP,WS_POPUP,0,0,0,0,NULL,NULL,h,NULL);
    VERIFY(tray!=NULL);
    VERIFY((configOK=loadList(&apps))&&apps.count==2);
    VERIFY(insertName(&apps,L"CS2.exe")==0&&insertName(&apps,L"VALORANT-Win64-Shipping.exe")==0);
    VERIFY(insertName(&apps,L"x.cmd")==-1&&insertName(&apps,L"MayaSwitch.exe")==-1);
    const BYTE codes[]={2,1,32,64,128};
    const int hz[]={500,1000,2000,4000,8000};
    for(int i=0;i<5;i++)VERIFY(rateIndex(hz[i])==i&&rates[i].code==codes[i]&&decodeHz(codes[i])==hz[i]);
    VERIFY(decodeHz(16)==1000&&decodeHz(99)==0&&rateIndex(3000)<0);
    VERIFY(applyRate(3000,&profile)==BAD_RATE); // rejected before opening the receiver
    FILE *old=_wfopen(legacyFile,L"wb");VERIFY(old!=NULL);
    fputs("cs2.exe\r\nVALORANT.exe\r\nOther.exe\r\n",old);fclose(old);
    VERIFY(loadList(&apps)&&apps.count==3&&!apps.perApp&&apps.sharedHz==8000);
    VERIFY(DeleteFileW(legacyFile)&&loadList(&apps)&&apps.count==2);
    Match m={0};checkName(&m,L"VALORANT-Win64-Shipping.exe",27,100);checkName(&m,L"cs2.EXE",7,200);
    VERIFY(m.total==2&&targetHz(&m)==8000);
    VERIFY(scan(&m));fprintf(f,"basic scan supported: %s\n",basicDisabled?"no":"yes");
    state=OK_RATE;profile=1;VERIFY(createPanel());
    VERIFY(SendMessageW(appList,LB_GETCOUNT,0,0)==2&&menuMatches(8000));
    WCHAR mode[100],rateLabel[24];
    GetWindowTextW(modeBtn,mode,COUNT(mode));GetWindowTextW(rateBtn,rateLabel,COUNT(rateLabel));
#ifdef MAYA_RU
    VERIFY(same(mode,L"Частота по приложениям")&&same(rateLabel,L"8000 Гц"));
    VERIFY(same(messages[OK_RATE],L"Частота подтверждена")&&same(UI_EXIT,L"Выход"));
#else
    VERIFY(same(mode,L"Per-app rates")&&same(rateLabel,L"8000 Hz"));
    VERIFY(same(messages[OK_RATE],L"Polling rate confirmed")&&same(UI_EXIT,L"Exit"));
#endif
    image(L"initial.bmp");
    Meter simulated={.freq=1000000};
    for(int i=1;i<=5;i++){
        simulated.count+=800;
        sampleMeter(&simulated,i*100000);
        VERIFY(simulated.live==8000);
    }
    VERIFY(simulated.peak==8000);
    for(int i=6;i<=10;i++)sampleMeter(&simulated,i*100000);
    VERIFY(simulated.live==0&&simulated.peak==8000);
    simulated.count+=253;
    sampleMeter(&simulated,1100000);
    VERIFY(simulated.live==506);
    SendMessageW(panel,WM_COMMAND,CHECK_NOW,0);
    VERIFY(testing);
    meter=simulated;
    image(L"meter.bmp");
    SendMessageW(panel,WM_COMMAND,HIDE,0);
    VERIFY(testing&&meter.count==0&&meter.peak==0);
    SendMessageW(panel,WM_COMMAND,CHECK_NOW,0);
    VERIFY(!testing);
    chooseHz(2000);selectRule(1);
    VERIFY(menuMatches(2000)&&ruleHz(&apps,0)==2000&&ruleHz(&apps,1)==2000);
    SendMessageW(panel,WM_COMMAND,PER_APP,0);
    VERIFY(apps.perApp&&selectedRow()==1&&menuMatches(2000));
    chooseHz(4000);selectRule(0);chooseHz(8000);
    VERIFY(menuMatches(8000)&&ruleHz(&apps,1)==4000);
    selectRule(1);VERIFY(menuMatches(4000));
    chooseHz(125);VERIFY(menuMatches(4000));
    image(L"individual.bmp");
    VERIFY(loadList(&apps)&&apps.perApp&&apps.sharedHz==2000&&ruleHz(&apps,0)==8000&&ruleHz(&apps,1)==4000);
    Match overlap={.foreground=301};
    VERIFY(targetHz(&overlap)==500);
    checkName(&overlap,L"VALORANT.exe",12,300);
    VERIFY(targetHz(&overlap)==4000);
    checkName(&overlap,L"CS2.exe",7,400);
    VERIFY(targetHz(&overlap)==8000);
    checkName(&overlap,L"VALORANT-Win64-Shipping.exe",27,301);
    VERIFY(overlap.total==2&&targetHz(&overlap)==4000);
    SendMessageW(panel,WM_COMMAND,PER_APP,0);
    VERIFY(!apps.perApp&&menuMatches(2000));
    chooseHz(1000);
    VERIFY(loadList(&apps)&&!apps.perApp&&ruleHz(&apps,0)==1000&&ruleHz(&apps,1)==1000);
    SendMessageW(panel,WM_COMMAND,PER_APP,0);
    VERIFY(menuMatches(4000)&&ruleHz(&apps,0)==8000);
    addName(L"C:\\Programs\\Пример игры.exe");
    VERIFY(SendMessageW(appList,LB_GETCOUNT,0,0)==3);
    VERIFY(apps.count==3&&loadList(&apps)&&indexOf(&apps,L"Пример игры.exe")==2);
    VERIFY(menuMatches(1000));
    VERIFY(insertName(&apps,L"ПРИМЕР ИГРЫ.exe")==0);
    SendMessageW(panel,WM_COMMAND,REMOVE,0);
    VERIFY(apps.count==2&&loadList(&apps)&&apps.count==2);
    addName(L"C:\\Programs\\powershell.exe");
    if(indexOf(&apps,L"pwsh.exe")<0)addName(L"pwsh.exe");
    VERIFY(scan(&m));fprintf(f,"active shells: %d\n",m.total);
    state=OK_RATE;profile=1;hasApps=true;currentHz=1000;wcscpy(active,L"Пример игры");
    fillList(2);image(L"list.bmp");
    while(apps.count>0){SendMessageW(appList,LB_SETCURSEL,0,0);removeApp();}
    VERIFY(loadList(&apps)&&apps.count==0&&!IsWindowEnabled(rateBtn));
    SendMessageW(panel,WM_COMMAND,PER_APP,0);
    VERIFY(IsWindowEnabled(rateBtn)&&menuMatches(1000));
    chooseHz(500);
    addName(L"cs2.exe");addName(L"VALORANT.exe");addName(L"my-app.exe");
    VERIFY(saveList(&apps)&&loadList(&apps)&&apps.count==3);
    m=(Match){0};checkName(&m,L"my-app.exe",10,500);
    VERIFY(m.active[2]&&targetHz(&m)==500);
    SendMessageW(panel,WM_COMMAND,PER_APP,0);
    chooseHz(2000);selectRule(1);removeApp();
    VERIFY(apps.count==2&&same(apps.rows[1].name,L"my-app.exe")&&ruleHz(&apps,1)==2000);
    FILE *bad=_wfopen(configFile,L"wb");VERIFY(bad!=NULL);
    fputs("MayaSwitch/1\t1\t8000\r\ncs2.exe\t777\r\n",bad);fclose(bad);
    VERIFY(!loadList(&apps)&&apps.count==2&&ruleHz(&apps,1)==2000);
    DeleteFileW(configFile);
    DestroyWindow(panel);fclose(f);
    return 0;
}
