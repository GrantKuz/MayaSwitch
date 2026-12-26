#pragma once
#include <cfgmgr32.h>
#include <hidsdi.h>

enum Result { CHECKING, OK_RATE, SLEEPING, UNPLUGGED, INVALID_RX, DENIED, RETRY,
              BAD_PROFILE, BAD_RATE, STOPPED, SCAN_ERROR, CONFIG_ERROR };
static const WCHAR *messages[]={
    L"Проверка частоты…", L"Частота подтверждена", L"Подвигайте мышью для пробуждения",
    L"Подключите приёмник Maya X 8K", L"Проверьте приёмник Maya X 8K",
    L"Нет доступа к приёмнику Maya X", L"Смена частоты не подтверждена",
    L"Не удалось прочитать профиль", L"Неизвестный ответ о частоте",
    L"Автопереключение приостановлено", L"Не удалось проверить список процессов",
    L"Не удалось прочитать список приложений"
};
static int connectReceiver(HANDLE *out){
    GUID hid;HidD_GetHidGuid(&hid);
    ULONG n=0;
    if(CM_Get_Device_Interface_List_SizeW(&n,&hid,NULL,0)!=CR_SUCCESS||!n||n>4194304)return UNPLUGGED;
    WCHAR *list=calloc(n+2,sizeof(WCHAR));
    if(!list)return RETRY;
    int result=UNPLUGGED;
    PCWSTR prefix=L"\\\\?\\HID#VID_373E&PID_001E&MI_02#";
    WCHAR *path=NULL;
    if(CM_Get_Device_Interface_ListW(&hid,NULL,list,n,0)!=CR_SUCCESS)goto done;
    for(WCHAR *p=list;*p;p+=wcslen(p)+1){
        if(_wcsnicmp(p,prefix,wcslen(prefix)))continue;
        if(path){result=INVALID_RX;goto done;}
        path=p;
    }
    if(!path)goto done;
    HANDLE h=CreateFileW(path,GENERIC_READ|GENERIC_WRITE,FILE_SHARE_READ|FILE_SHARE_WRITE,
                          NULL,OPEN_EXISTING,0,NULL);
    if(h==INVALID_HANDLE_VALUE){result=DENIED;goto done;}
    WCHAR product[120]={0};
    PHIDP_PREPARSED_DATA prep=NULL;
    HIDP_CAPS caps;
    result=INVALID_RX;
    if(HidD_GetProductString(h,product,sizeof(product)-2)&&same(product,L"LAMZU Maya X 8K Dongle")&&
       HidD_GetPreparsedData(h,&prep)){
        if(HidP_GetCaps(prep,&caps)==HIDP_STATUS_SUCCESS&&caps.UsagePage==0xffff&&caps.FeatureReportByteLength==65){
            *out=h;result=OK_RATE;
        }
        HidD_FreePreparsedData(prep);
    }
    if(result!=OK_RATE)CloseHandle(h);
done:
    free(list);
    return result;
}
// Byte zero is the report ID. Commands below affect only the polling rate.
static bool exchange(HANDLE h,BYTE group,BYTE command,BYTE profile,BYTE rate,BYTE *reply){
    BYTE request[65]={0,0,0,2,(BYTE)(group+1),group,command,profile,rate};
    if(!HidD_SetFeature(h,request,sizeof(request)))return false;
    for(int i=0;i<12;i++){
        Sleep(i?25:20);memset(reply,0,65);
        if(!HidD_GetFeature(h,reply,65))break;
        if(reply[0]==0&&reply[1]==0xa1&&!memcmp(request+3,reply+3,4)&&(!group||reply[7]==profile))return true;
        if(reply[1]!=0xa0&&reply[1])break;
    }
    return false;
}
static int decodeHz(BYTE code){
    if(code==16)return 1000;
    for(size_t i=0;i<COUNT(rates);i++)if(rates[i].code==code)return rates[i].hz;
    return 0;
}
static int readRate(HANDLE h,BYTE *profile,int *rate){
    BYTE r[65];
    if(!exchange(h,0,0x85,0,0,r))return SLEEPING;
    BYTE p=r[7];
    if(p<1||p>3)return BAD_PROFILE;
    if(!exchange(h,1,0x80,p,0,r))return SLEEPING;
    *rate=decodeHz(r[8]);
    if(!*rate)return BAD_RATE;
    *profile=p;
    return OK_RATE;
}
static int applyRate(int target,BYTE *profile){
    static ULONGLONG retryAfter;
    static int attempted;
    int index=rateIndex(target);
    if(index<0)return BAD_RATE;
    HANDLE h=INVALID_HANDLE_VALUE;
    int state=connectReceiver(&h);
    if(state!=OK_RATE)return state;
    int hz=0;
    state=readRate(h,profile,&hz);
    if(state==OK_RATE&&hz!=target){
        Match check;
        if(!scan(&check)||targetHz(&check)!=target||
          (target==attempted&&GetTickCount64()<retryAfter))state=RETRY;
        else{
            BYTE old=*profile,answer[65];
            attempted=target;retryAfter=GetTickCount64()+15000;
            exchange(h,1,0,old,rates[index].code,answer);
            Sleep(210);
            state=readRate(h,profile,&hz);
            if(state==OK_RATE&&(*profile!=old||hz!=target))state=RETRY;
        }
    }
    if(state==OK_RATE)attempted=0;
    CloseHandle(h);return state;
}
