#pragma once
// Where the car takes its internet from. The box that makes the Wi-Fi hotspot (hotspot.h) keeps the hotspot's
// guests apart from the radio while the car's internet comes from its own SIM; in one earlier test (log22) a
// guest reached the radio only when the internet came from another side. So, only during the wireless test and
// only once a phone is really there over Bluetooth, this asks the module to take the internet from the radio
// side for a while, in the hope that it then lets the phone through to the radio. It is put back to the SIM when
// the test ends. A file marks the switch, so a start that finds it, this program's or the receiver's, puts it
// back too, should a test be cut short.
//
// Through IPI_Unknown::RequestTelematicsCommand, command 0x30f (CurrentInternetSource), as WLAN.exe sets it with
// Set Wlan Current Internet Source. Read out of Telematics.exe, WLAN.exe and CommManager.exe. Nothing of the
// module is changed on disk, only this one setting, and only between the car's own SIM and the radio side.
#include "status.h"
namespace source {
using u8=unsigned char; using U=unsigned;
enum : U { Command=0x30f, SIM=2, Radio=1 };               // the module's values, read in the car: 2 is the car's own SIM; 1 is the side that let a guest through before
static struct {
    void *(*instance)(); void (*make)(void*);
    int (*request)(const void*,int,U,U,U,U,const u8*); const void *telematics;
} api;
alignas(8) static U face[512];
static bool tried,able;
static bool load() {
    if(tried) return able;
    tried=true;
    HANDLE i=LoadLibraryW(L"IPILib.dll");
    const struct { void *to; const wchar_t *name; } all[]={
        {&api.instance,L"?GetInstance@IPI_ExternalInterface@@KAPAV1@XZ"},{&api.make,L"??_FIPI_ExternalInterface@@QAAXXZ"},
        {&api.request,L"?RequestTelematicsCommand@IPI_Unknown@@SA?AW4IPI_RESULT@@ABVNString@@HKKKKPAE@Z"},{&api.telematics,L"?IPI_APLNAME_TELEMATICS@@3VNString@@B"}};
    for(auto &a:all) { void *p=i ? (void*)GetProcAddressW(i,a.name) : 0; if(!p) { ihu_log(L"[source] the radio has no %s",a.name); return false; } memcpy(a.to,&p,sizeof p); }
    if(!api.instance()) api.make(face);                   // a singleton: made once, by whoever is first
    able=api.instance()!=0;
    return able;
}
// Tells the module where to take the internet from. Returns the module's answer, 0 is good.
static int set(U value) {
    if(!load()) return -1;
    const u8 v[4]={(u8)value,0,0,0};
    return api.request(api.telematics,(int)Command,0,0,2,4,v);
}
static void path_(wchar_t *out,const wchar_t *base) { check::path(out,base,L"internet-source"); }
static void mark(const wchar_t *base,bool on) {
    wchar_t file[320]; path_(file,base);
    if(on) { HANDLE f=CreateFileW(file,GENERIC_WRITE,0,0,CREATE_ALWAYS,FILE_ATTRIBUTE_NORMAL,0); if(f!=INVALID_HANDLE_VALUE) CloseHandle(f); }
    else DeleteFileW(file);
}
static bool marked(const wchar_t *base) {
    wchar_t file[320]; path_(file,base);
    HANDLE f=CreateFileW(file,GENERIC_READ,FILE_SHARE_READ|FILE_SHARE_WRITE,0,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,0);
    if(f==INVALID_HANDLE_VALUE) return false;
    CloseHandle(f); return true;
}
// For the length of the test. e is the module's answer to the switch.
static bool take(const wchar_t *base,int &e) { mark(base,true); e=set(Radio); if(e) mark(base,false); return e==0; }
static int giveBack(const wchar_t *base) { const int e=set(SIM); if(!e) mark(base,false); return e; }
// At a start: only if a run left the source switched, put it back to the car's own SIM.
static void repair(const wchar_t *base) {
    if(!marked(base)) return;
    const int e=giveBack(base);
    ihu_log(L"[source] a test had switched the car's internet; put back to the SIM: %d (0 is good)",e);
}
}
