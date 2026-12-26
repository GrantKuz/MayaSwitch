#pragma once
#define LIMIT 256
#define DESKTOP_HZ 500
#define DEFAULT_HZ 8000
// Maya X 8K receiver codes, ordered as in the frequency menu.
static const struct { int hz; BYTE code; } rates[]={
    {500,2},{1000,1},{2000,32},{4000,64},{8000,128}
};
static int rateIndex(int hz){
    for(int i=0;i<(int)COUNT(rates);i++)if(rates[i].hz==hz)return i;
    return -1;
}
typedef struct { WCHAR name[MAX_PATH]; int hz; } Rule;
typedef struct { int count,sharedHz; bool perApp; Rule rows[LIMIT]; } List;
static List apps;
static WCHAR configDir[1024], configFile[1060], legacyFile[1060], currentExe[2048];
static int ruleHz(const List *list,int i){
    return list->perApp&&list->rows[i].hz?list->rows[i].hz:list->sharedHz;
}
static void setPerApp(List *list,bool enabled){
    list->perApp=enabled;
    if(enabled)for(int i=0;i<list->count;i++)
        if(!list->rows[i].hz)list->rows[i].hz=list->sharedHz;
}
static bool same(PCWSTR a,PCWSTR b) { return CompareStringOrdinal(a,-1,b,-1,TRUE)==CSTR_EQUAL; }
static PCWSTR fileName(PCWSTR path){
    PCWSTR b=wcsrchr(path,L'\\');
    return b?b+1:path;
}
static bool paths(void){
    DWORD n=GetModuleFileNameW(NULL,currentExe,COUNT(currentExe));
    DWORD d=GetEnvironmentVariableW(L"LOCALAPPDATA",configDir,COUNT(configDir));
    if(!n||n>=COUNT(currentExe)||!d||d+24>=COUNT(configDir))return false;
#ifdef TEST_BUILD
    wcscat(configDir,L"\\MayaSwitchTest");
#else
    wcscat(configDir,L"\\MayaSwitch");
#endif
    swprintf(configFile,COUNT(configFile),L"%ls\\rules.tsv",configDir);
    swprintf(legacyFile,COUNT(legacyFile),L"%ls\\apps.txt",configDir);
    return true;
}
static int indexOf(const List *list,PCWSTR name){
    for(int i=0;i<list->count;i++) if(same(list->rows[i].name,name))return i;
    return -1;
}
static PCWSTR canonical(PCWSTR name){
    return same(name,L"VALORANT-Win64-Shipping.exe")?L"VALORANT.exe":name;
}
static bool validName(PCWSTR name){
    size_t n=wcslen(name);
    if(n<=4||n>=MAX_PATH||!same(name+n-4,L".exe")||wcspbrk(name,L"\\/:*?\"<>|\r\n\t"))return false;
    return !same(name,L"MayaSwitch.exe")&&!same(name,fileName(currentExe));
}
static int insertName(List *list,PCWSTR name){
    name=canonical(name);
    if(!validName(name))return -1;
    if(indexOf(list,name)>=0)return 0;
    if(list->count>=LIMIT)return -2;
    Rule *row=&list->rows[list->count++];
    wcscpy(row->name,name);
    row->hz=list->perApp?list->sharedHz:0;
    return 1;
}
static int parseHz(PCWSTR text){
    if(!*text||wcsspn(text,L"0123456789")!=wcslen(text))return -1;
    long hz=wcstol(text,NULL,10);
    return hz==0||rateIndex(hz)>=0?(int)hz:-1;
}
// Read the v2.0 name list until the first edit. Its original file remains
// usable by v2.0. All new settings are committed in one atomic replacement.
static bool loadList(List *dest){
    HANDLE h=CreateFileW(configFile,GENERIC_READ,FILE_SHARE_READ|FILE_SHARE_DELETE,NULL,OPEN_EXISTING,0,NULL);
    bool legacy=false;
    if(h==INVALID_HANDLE_VALUE&&(GetLastError()==ERROR_FILE_NOT_FOUND||GetLastError()==ERROR_PATH_NOT_FOUND)){
        legacy=true;
        h=CreateFileW(legacyFile,GENERIC_READ,FILE_SHARE_READ|FILE_SHARE_DELETE,NULL,OPEN_EXISTING,0,NULL);
    }
    if(h==INVALID_HANDLE_VALUE){
        if(GetLastError()!=ERROR_FILE_NOT_FOUND&&GetLastError()!=ERROR_PATH_NOT_FOUND)return false;
        dest->count=0;dest->sharedHz=DEFAULT_HZ;dest->perApp=false;
        insertName(dest,L"cs2.exe");insertName(dest,L"VALORANT.exe");
        return true;
    }
    DWORD size=GetFileSize(h,NULL),got=0;
    bool ok=false;
    char *bytes=NULL;
    WCHAR *data=NULL;
    List *tmp=NULL;
    if(size>4*LIMIT*(MAX_PATH+12))goto end;
    bytes=malloc(size+1);data=malloc((size+1)*sizeof(WCHAR));tmp=malloc(sizeof(List));
    if(!bytes||!data||!tmp||!ReadFile(h,bytes,size,&got,NULL)||got!=size||memchr(bytes,0,size))goto end;
    int len=MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,bytes,size,data,size);
    if(size&&!len)goto end;
    data[len]=0;tmp->count=0;tmp->sharedHz=DEFAULT_HZ;tmp->perApp=false;
    WCHAR *p=data+(*data==0xfeff);
    if(!legacy){
        WCHAR *next=wcspbrk(p,L"\r\n");
        if(!next)goto end;
        *next++=0;
        if(wcsncmp(p,L"MayaSwitch/1\t",13)||wcslen(p)<16||
           (p[13]!=L'0'&&p[13]!=L'1')||p[14]!=L'\t')goto end;
        tmp->perApp=p[13]==L'1';
        tmp->sharedHz=parseHz(p+15);
        if(tmp->sharedHz<=0)goto end;
        p=next;
    }
    while(*p){
        WCHAR *next=wcspbrk(p,L"\r\n");
        if(next)*next++=0;
        if(*p){
            int hz=0;
            if(!legacy){
                WCHAR *value=wcschr(p,L'\t');
                if(!value)goto end;
                *value++=0;
                hz=parseHz(value);
                if(hz<0)goto end;
            }
            int inserted=insertName(tmp,p);
            if(inserted<0)goto end;
            if(inserted&&hz)tmp->rows[tmp->count-1].hz=hz;
        }
        if(!next)break;
        p=next;
    }
    memcpy(dest,tmp,offsetof(List,rows)+tmp->count*sizeof(tmp->rows[0]));
    ok=true;
end:
    free(bytes);free(data);free(tmp);CloseHandle(h);
    return ok;
}
static bool saveList(const List *list){
    CreateDirectoryW(configDir,NULL);
    WCHAR path[1100];
    swprintf(path,COUNT(path),L"%ls.%lu.tmp",configFile,GetCurrentProcessId());
    HANDLE h=CreateFileW(path,GENERIC_WRITE,0,NULL,CREATE_ALWAYS,FILE_ATTRIBUTE_NORMAL,NULL);
    if(h==INVALID_HANDLE_VALUE)return false;
    char header[64];
    int size=snprintf(header,sizeof(header),"MayaSwitch/1\t%d\t%d\r\n",list->perApp,list->sharedHz);
    DWORD wrote=0;
    bool ok=WriteFile(h,header,size,&wrote,NULL)&&wrote==(DWORD)size;
    for(int i=0;ok&&i<list->count;i++){
        char bytes[MAX_PATH*4+16];
        int n=WideCharToMultiByte(CP_UTF8,WC_ERR_INVALID_CHARS,list->rows[i].name,-1,bytes,sizeof(bytes)-16,NULL,NULL);
        if(n<2){ok=false;break;}
        n--;
        n+=snprintf(bytes+n,sizeof(bytes)-n,"\t%d\r\n",list->rows[i].hz);
        ok=WriteFile(h,bytes,n,&wrote,NULL)&&wrote==(DWORD)n;
    }
    CloseHandle(h);
    if(ok)ok=MoveFileExW(path,configFile,MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH);
    if(!ok)DeleteFileW(path);
    return ok;
}

// Newer Windows supports the basic snapshot without collecting thread timings.
// Retain one small buffer between scans. No game handles are requested.
typedef struct {
    ULONG next;
    HANDLE pid,parent;
    ULONGLONG serial;
    struct { USHORT bytes,capacity; PWSTR text; } image;
} BasicEntry;
typedef LONG (NTAPI *QueryFn)(ULONG,void*,ULONG,ULONG*);
typedef struct {
    int total,maxHz,frontHz;
    DWORD foreground;
    bool active[LIMIT];
    WCHAR description[256];
} Match;
static int targetHz(const Match *m){
    if(!m->total)return DESKTOP_HZ;
    return m->frontHz?m->frontHz:m->maxHz;
}
static void beginScan(Match *m){
    memset(m,0,sizeof(*m));
    if(apps.perApp&&apps.count>1)GetWindowThreadProcessId(GetForegroundWindow(),&m->foreground);
}
static bool basicDisabled=false;
static void checkName(Match *m,PCWSTR name,int len,DWORD pid){
    if(len<5||len>=MAX_PATH)return;
    const WCHAR *alias=L"VALORANT-Win64-Shipping.exe";
    if(len==(int)wcslen(alias)&&CompareStringOrdinal(name,len,alias,-1,TRUE)==CSTR_EQUAL){
        name=L"VALORANT.exe";len=12;
    }
    for(int i=0;i<apps.count;i++){
        PCWSTR want=apps.rows[i].name;
        if(len==(int)wcslen(want)&&CompareStringOrdinal(name,len,want,len,TRUE)==CSTR_EQUAL){
            int hz=ruleHz(&apps,i);
            if(pid&&pid==m->foreground)m->frontHz=hz;
            if(!m->active[i]){
                m->active[i]=true;m->total++;
                if(hz>m->maxHz)m->maxHz=hz;
            }
            return;
        }
    }
}
static bool basicScan(Match *m){
    static QueryFn query;
    static BYTE *buffer;
    static ULONG capacity;
    if(!query)query=(QueryFn)GetProcAddress(GetModuleHandleW(L"ntdll.dll"),"NtQuerySystemInformation");
    if(!query)return false;
    ULONG used=0;
    for(int i=0;i<4;i++){
        LONG status=query(252,buffer,capacity,&used);
        if(status==(LONG)0xc0000004){
            if(used>16*1024*1024)return false;
            ULONG needed=used+16384;
            BYTE *b=realloc(buffer,needed);
            if(!b)return false;
            buffer=b;capacity=needed;continue;
        }
        if(status<0||used<sizeof(BasicEntry)||used>capacity)return false;
        bool foundSelf=false;
        for(ULONG off=0;;){
            if(off>used-sizeof(BasicEntry))return false;
            const BasicEntry *entry=(const BasicEntry*)(buffer+off);
            uintptr_t pos=(uintptr_t)entry->image.text-(uintptr_t)buffer;
            ULONG len=entry->image.bytes;
            if(len){
                if(pos>=used||len>used-pos||(len&1))return false;
                if((ULONG_PTR)entry->pid==GetCurrentProcessId())foundSelf=true;
                checkName(m,entry->image.text,len/2,(DWORD)(ULONG_PTR)entry->pid);
            }
            if(!entry->next)break;
            if(entry->next<sizeof(BasicEntry)||entry->next>used-off)return false;
            off+=entry->next;
        }
        return foundSelf;
    }
    return false;
}
static bool scan(Match *m){
    beginScan(m);
    if(apps.count && (basicDisabled||!basicScan(m))){
        basicDisabled=true;
        beginScan(m);
        HANDLE h=CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS,0);
        if(h==INVALID_HANDLE_VALUE)return false;
        PROCESSENTRY32W e={.dwSize=sizeof(e)};
        bool ok=Process32FirstW(h,&e)!=FALSE;
        if(ok)do{checkName(m,e.szExeFile,(int)wcslen(e.szExeFile),e.th32ProcessID);}while(Process32NextW(h,&e));
        ok=ok&&GetLastError()==ERROR_NO_MORE_FILES;
        CloseHandle(h);
        if(!ok)return false;
    }
    if(!m->total)wcscpy(m->description,L"Рабочий стол");
    for(int i=0;i<apps.count;i++){
        if(!m->active[i])continue;
        WCHAR name[260];wcscpy(name,apps.rows[i].name);
        name[wcslen(name)-4]=0;
        if(same(name,L"cs2"))wcscpy(name,L"CS2");
        if(wcslen(name)>60){name[59]=0x2026;name[60]=0;}
        if(*m->description)wcscat(m->description,L" + ");
        wcscat(m->description,name);
        if(m->total>3){
            swprintf(m->description+wcslen(m->description),80,L" + ещё %d",m->total-1);break;
        }
    }
    return true;
}
