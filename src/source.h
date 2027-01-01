#pragma once
// The source of the car's internet: its own SIM, or the radio's side for the length of the wireless test (lever.h). Alone the switch
// does not help: the radio loses its default route and reaches the hotspot no more (logi47). A file is the mark that it is switched;
// a start that finds it puts the SIM back.
// Through IPI_Unknown::RequestTelematicsCommand, command 0x30f (CurrentInternetSource), as WLAN.exe does it.
#include "status.h"
namespace source {
using u8=unsigned char; using U=unsigned;
enum : U { Command=0x30f, Bluetooth=0x67, Off=1, SIM=2, Phone=3 };         // Phone: internet over Bluetooth, as chosen on the car's screen. Off: the driver has switched the car's internet off (logi79)
static U home=SIM;                                        // what it was before, and is to be again
static struct {
    void *(*instance)(); void (*make)(void*);
    int (*request)(const void*,int,U,U,U,U,const u8*),(*notify)(const void*,int,U,U,U,U,const u8*); const void *telematics;
} api;
// The car, set to Bluetooth, asks the phone for its internet within a second. A phone that gives it leaves the hotspot for that (logi60). This takes
// the asking back; it is the radio's own function, which CommManager.exe has too.
static int (*cancel)();
static unsigned cancels; static int cancelled;
static void noPhone() { if(!cancel) return; const int e=cancel(); if(!cancels++ || e!=cancelled) ihu_log(L"[source] the car's asking for the phone's internet is taken back: %d",e); cancelled=e; }
alignas(8) static U face[512];
static bool tried,able;
static bool load() {
    if(tried) return able;
    tried=true;
    HANDLE i=LoadLibraryW(L"IPILib.dll");
    const struct { void *to; const wchar_t *name; } all[]={
        {&api.instance,L"?GetInstance@IPI_ExternalInterface@@KAPAV1@XZ"},{&api.make,L"??_FIPI_ExternalInterface@@QAAXXZ"},
        {&api.request,L"?RequestTelematicsCommand@IPI_Unknown@@SA?AW4IPI_RESULT@@ABVNString@@HKKKKPAE@Z"},{&api.notify,L"?NotifyTelematicsCommand@IPI_Unknown@@SA?AW4IPI_RESULT@@ABVNString@@HKKKKPAE@Z"},{&api.telematics,L"?IPI_APLNAME_TELEMATICS@@3VNString@@B"}};
    for(auto &a:all) { void *p=i ? (void*)GetProcAddressW(i,a.name) : 0; if(!p) { ihu_log(L"[source] the radio has no %s",a.name); return false; } memcpy(a.to,&p,sizeof p); }
    if(!api.instance()) api.make(face);                   // a singleton: made once, by whoever is first
    able=api.instance()!=0;
    { void *p=(void*)GetProcAddressW(i,L"?RequestCancelDataProfileConnect@IPI_BT@@SA?AW4IPI_RESULT@@XZ"); memcpy(&cancel,&p,sizeof p); if(!p) ihu_log(L"[source] the radio cannot take that back"); }
    return able;
}
static int set(U value) { const u8 v[4]={(u8)value,0,0,0}; return load() ? api.request(api.telematics,(int)Command,0,0,2,4,v) : -1; }
// What CommManager.exe tells the module, through Telematics.exe, when internet over the phone's Bluetooth begins (1) and ends (0). To the module
// it is 0x310. After that the module sent a guest of the hotspot to the radio (log22).
static int tellBluetooth(U on) { const u8 v[4]={(u8)on,0,0,0}; return load() ? api.notify(api.telematics,(int)Bluetooth,0,0,5,4,v) : -1; }
static wchar_t *mark(const wchar_t *base) { static wchar_t file[320]; check::path(file,base,L"internet-source"); return file; }
// For the length of the test (lever.h). The mark comes first, so that a test cut short is seen.
static int take(const wchar_t *base,bool again=false) {     // again: it is switched already, and the mark stays whatever is answered
    HANDLE f=CreateFileW(mark(base),GENERIC_WRITE,0,0,CREATE_ALWAYS,FILE_ATTRIBUTE_NORMAL,0);
    if(f==INVALID_HANDLE_VALUE) return -2;
    if(home==Off) { DWORD n; WriteFile(f,"1",1,&n,0); }
    CloseHandle(f);
    const int e=set(Phone);
    if(e && !again) DeleteFileW(mark(base));
    return e;
}
static int giveBack(const wchar_t *base,bool sure=true) { const int e=set(home); if(!e && sure) DeleteFileW(mark(base)); return e; }      // sure: the mark can go
static void repair(const wchar_t *base) {
    HANDLE f=CreateFileW(mark(base),GENERIC_READ,FILE_SHARE_READ|FILE_SHARE_WRITE,0,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,0);
    if(f==INVALID_HANDLE_VALUE) return;
    char was=0; DWORD n=0; home=ReadFile(f,&was,1,&n,0) && n==1 && was=='1' ? Off : SIM;
    CloseHandle(f);
    ihu_log(L"[source] an earlier test had told of internet over Bluetooth; taken back: %d (0 is good)",tellBluetooth(0));
    ihu_log(L"[source] an earlier test had switched the car's internet; put back to %u (1: off, 2: the SIM): %d (0 is good)",home,giveBack(base));
    home=SIM;
}
}
