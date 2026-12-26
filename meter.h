#pragma once
// Only the settings process subscribes, and only while this page is open.
#define TEST_RATE_TITLE MAYA_TEXT(L"Polling rate test",L"Тест частоты опроса")
#define TEST_BACK MAYA_TEXT(L"Back",L"Назад")
#define TEST_RESET MAYA_TEXT(L"Reset",L"Сбросить")
#define TEST_ERROR MAYA_TEXT(L"Could not start Raw Input.",L"Не удалось запустить Raw Input.")
enum { SAMPLE_TIMER=11, HISTORY=80, WINDOW=5 };
typedef struct { LONGLONG time; ULONGLONG count; } Sample;
typedef struct {
    Sample start[WINDOW+1];
    ULONGLONG count;
    LONGLONG freq;
    unsigned ticks;
    int live, peak, history[HISTORY];
    HANDLE mouse;
} Meter;
static Meter meter;
static bool testing;

static void resetMeter(void){
    LARGE_INTEGER t,f;
    QueryPerformanceFrequency(&f);QueryPerformanceCounter(&t);
    meter=(Meter){.freq=f.QuadPart};
    meter.start[0].time=t.QuadPart;
}
static void sampleMeter(Meter *m,LONGLONG now){
    unsigned firstIndex=m->ticks<WINDOW?0:(m->ticks+1-WINDOW)%COUNT(m->start);
    Sample first=m->start[firstIndex];
    LONGLONG dt=now-first.time;
    if(dt<=0)return;
    m->live=(int)(((m->count-first.count)*m->freq+dt/2)/dt);
    m->history[m->ticks%HISTORY]=m->live;
    m->ticks++;
    m->start[m->ticks%COUNT(m->start)]=(Sample){now,m->count};
    if(m->ticks>=WINDOW&&m->live>m->peak)m->peak=m->live;
}
static bool isMayaMouse(HANDLE device){
    WCHAR path[512]={0};UINT size=COUNT(path);
    PCWSTR prefix=L"\\\\?\\HID#VID_373E&PID_001E&MI_00";
    return device&&GetRawInputDeviceInfoW(device,RIDI_DEVICENAME,path,&size)!=(UINT)-1&&
        !_wcsnicmp(path,prefix,wcslen(prefix));
}
static void recordMouse(const RAWINPUT *raw){
    if(raw->header.dwType!=RIM_TYPEMOUSE||!raw->header.hDevice)return;
    const RAWMOUSE *m=&raw->data.mouse;
    if((m->usFlags&MOUSE_MOVE_ABSOLUTE)||(!m->lLastX&&!m->lLastY))return;
    if(!meter.mouse&&isMayaMouse(raw->header.hDevice))meter.mouse=raw->header.hDevice;
    if(meter.mouse==raw->header.hDevice)meter.count++;
}
static void receiveMotion(HRAWINPUT input){
    RAWINPUT raw;UINT bytes=sizeof(raw);
    if(GetRawInputData(input,RID_INPUT,&raw,&bytes,sizeof(RAWINPUTHEADER))==(UINT)-1)return;
    recordMouse(&raw);
    // Drain queued packets in batches at high rates, without counting the
    // already dequeued WM_INPUT twice. The process is x64.
    if(!(GetQueueStatus(QS_RAWINPUT)&(QS_RAWINPUT<<16)))return;
    RAWINPUT batch[128];
    bytes=sizeof(batch);
    UINT n=GetRawInputBuffer(batch,&bytes,sizeof(RAWINPUTHEADER));
    if(n==(UINT)-1)return;
    typedef DWORD64 QWORD; // Required by MinGW's NEXTRAWINPUTBLOCK macro.
    PRAWINPUT p=batch;
    for(UINT i=0;i<n;i++){recordMouse(p);p=NEXTRAWINPUTBLOCK(p);}
}
static void stopMeter(void){
    if(!testing)return;
    KillTimer(panel,SAMPLE_TIMER);
    RAWINPUTDEVICE dev={1,2,RIDEV_REMOVE,NULL};
    RegisterRawInputDevices(&dev,1,sizeof(dev));
    testing=false;
}
static void paintMeter(HDC dc){
    RECT all;GetClientRect(panel,&all);FillRect(dc,&all,backBrush);
    DrawIconEx(dc,px(24),px(20),LoadIconW(instance,MAKEINTRESOURCEW(1)),px(32),px(32),0,NULL,DI_NORMAL);
    label(dc,TEST_RATE_TITLE,box(68,17,260,38),3,FORE,0);
    label(dc,L"MAYA X 8K",box(322,17,118,38),1,SUB,DT_RIGHT);
    rounded(dc,box(24,70,416,140),16,CARD);
    label(dc,MAYA_TEXT(L"Measured rate",L"Измеренная частота"),box(42,83,374,24),1,SUB,0);
    WCHAR value[64];
    swprintf(value,COUNT(value),UI_RATE_FMT,meter.live);
    label(dc,value,box(40,105,380,58),5,meter.live?MINT:FORE,0);
    label(dc,MAYA_TEXT(L"Windows Raw Input   ·   0.5 s window",L"Windows Raw Input   ·   интервал 0,5 с"),box(42,168,378,26),0,SUB,0);
    for(int i=0;i<2;i++){
        int x=24+i*214;
        rounded(dc,box(x,222,202,79),12,CARD);
        label(dc,i?MAYA_TEXT(L"Peak",L"Максимум"):MAYA_TEXT(L"Configured rate",L"Настройка мыши"),box(x+16,230,174,24),1,SUB,0);
        if(i?meter.peak!=0:state==OK_RATE)swprintf(value,COUNT(value),UI_RATE_FMT,i?meter.peak:currentHz);
        else wcscpy(value,L"—");
        label(dc,value,box(x+16,255,170,34),4,i?MINT:BLUE,0);
    }
    label(dc,MAYA_TEXT(L"Movement reports",L"Отчёты о движении"),box(24,315,285,30),2,FORE,0);
    label(dc,MAYA_TEXT(L"Last 8 s",L"За 8 секунд"),box(310,315,130,30),1,SUB,DT_RIGHT);
    rounded(dc,box(24,354,416,154),12,CARD);
    for(int i=0;i<=2;i++){
        int y=374+i*57;
        rounded(dc,box(86,y,336,1),0,LINE);
        swprintf(value,COUNT(value),L"%d",8000-4000*i);
        label(dc,value,box(30,y-12,46,24),0,SUB,DT_RIGHT);
    }
    POINT pts[HISTORY];
    for(int i=0;i<HISTORY;i++){
        int hz=meter.history[(meter.ticks+i)%HISTORY];
        pts[i]=(POINT){px(86+i*336/(HISTORY-1)),px(488-MulDiv(min(hz,8800),114,8000))};
    }
    HPEN pen=CreatePen(PS_SOLID,max(px(2),1),MINT),oldPen=SelectObject(dc,pen);
    Polyline(dc,pts,HISTORY);SelectObject(dc,oldPen);DeleteObject(pen);
    label(dc,MAYA_TEXT(L"Move the mouse quickly in wide circles.",L"Быстро двигайте мышью по кругу."),box(24,518,416,26),2,FORE,0);
    label(dc,MAYA_TEXT(L"Keep this window active. At rest the rate drops to zero.",L"Оставьте окно активным. В покое счётчик падает до нуля."),box(24,546,416,24),0,SUB,0);
}
static void meterPage(bool open){
    if(open==testing)return;
    if(open){
        resetMeter();
        RAWINPUTDEVICE dev={1,2,RIDEV_DEVNOTIFY,panel};
        if(!RegisterRawInputDevices(&dev,1,sizeof(dev))){
            MessageBoxW(panel,TEST_ERROR,TITLE,MB_ICONWARNING);return;
        }
        testing=true;
        if(!SetTimer(panel,SAMPLE_TIMER,100,NULL)){
            stopMeter();MessageBoxW(panel,TEST_ERROR,TITLE,MB_ICONWARNING);return;
        }
    }else stopMeter();
    for(HWND c=GetWindow(panel,GW_CHILD);c;c=GetWindow(c,GW_HWNDNEXT)){
        int id=GetDlgCtrlID(c);
        if(id!=CHECK_NOW&&id!=HIDE)ShowWindow(c,open||(id==LIST_ID&&!apps.count)?SW_HIDE:SW_SHOW);
    }
    SetWindowTextW(checkBtn,open?TEST_BACK:UI_CHECK);
    SetWindowTextW(GetDlgItem(panel,HIDE),open?TEST_RESET:UI_HIDE);
    DragAcceptFiles(panel,!open);
    SetFocus(checkBtn);
    RedrawWindow(panel,NULL,NULL,RDW_INVALIDATE|RDW_ALLCHILDREN);
}
