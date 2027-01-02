#pragma once
// DS1PR controls the centre display. DSSR bit (plane + 15) selects the buffer.
namespace hw { namespace scan {
static HANDLE driver;
static BOOL (*control)(HANDLE,DWORD,void*,DWORD,void*,DWORD,DWORD*,void*);
static Counter end;
static Counter &ready=layer::duReady;
static bool read(U number,U &value) {
    DWORD got=0;
    return driver && control(driver,0x8000000c,&number,4,&value,4,&got,nullptr) && got==4;
}
static bool contains(U order,U plane) {
    for(;order;order>>=4) if((order&15)==plane) return true;
    return false;
}
// Poll independently: Receive can block across several display updates.
static Counter watching,firstChange;
static DWORD observe(void*) {
    if(!control) control=(decltype(control))GetProcAddressW(LoadLibraryW(L"coredll.dll"),L"DeviceIoControl");
    if(!control) { ihu_log(L"[video] no DU query"); return 0; }
    HANDLE h=CreateFileW(L"DTD1:",GENERIC_READ|GENERIC_WRITE,0,0,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,0);
    wchar_t version[]=L"11.103"; DWORD got=0;
    if(h==INVALID_HANDLE_VALUE || !control(h,0x12090003,version,sizeof version,0,0,&got,0)) {
        if(h!=INVALID_HANDLE_VALUE) CloseHandle(h);
        ihu_log(L"[video] DU unavailable");
        return 0;
    }
    driver=h;
    U order=0,status=0;
    if(!read(0x27c,order) || !read(0x172,status)) {
        ihu_log(L"[video] DU order/status unavailable");
        CloseHandle(h); driver=nullptr;
        return 0;
    }
    ready.put(1);
    U previous=0;
    while(!end.get()) {
        if(!watching.get()) { previous=0; Sleep(20); continue; }
        if(!read(0x172,status)) break;
        const U bit=1+((status>>19)&1);
        if(previous && previous!=bit) {
            firstChange.put(1);
            layer::duChange.put(GetTickCount());
        }
        previous=bit;
        Sleep(3);
    }
    ready.put(0);
    return 0;
}
static HANDLE observer;
static void start(U now) {
    static U last;
    if(ready.get() || (last && now-last<2000) || layer::workerBusy.get()) return;
    if(observer) {
        if(WaitForSingleObject(observer,0)!=0) return;
        CloseHandle(observer);
        // No worker holds the failed handle. Retry with a fresh driver.
        if(driver) { CloseHandle(driver); driver=nullptr; }
    }
    last=now;
    observer=CreateThread(nullptr,0,observe,nullptr,0,nullptr);
    if(!observer) ihu_log(L"[video] DU thread unavailable");
}
static void finish(bool joined) {
    if(!observer) return;
    const bool stopped=WaitForSingleObject(observer,500)==0;
    CloseHandle(observer);
    if(stopped && joined && !layer::workerBusy.get() && driver) {
        ready.put(0);
        CloseHandle(driver); driver=nullptr;
    }
}
} }
