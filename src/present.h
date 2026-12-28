#pragma once
#include "tiles.h"
#include "release.h"
// The radio's own CarPlay tells the radio's HMI when it runs and when the phone has gone: only then is "Apple CarPlay"
// to be found among the sources. We tell the same while a phone is with us, through the radio's own library, and take
// it back at the end. The way was found by looking at how that program behaves; the code is our own.
namespace present {
enum : unsigned { App=12 };                               // CarPlay's number among the radio's programs
static void *(*instance)(),*(*make)(void*),*(*text)(void*,const wchar_t*); static int (*notify)(unsigned,const void*,int);
alignas(8) static unsigned face[512],name[16];            // objects of the radio's, with more room than they take
static volatile unsigned wanted,over,source,music;          // source: the car's is CarPlay; music: the phone plays (for tiles.h)
static unsigned on;                                       // what the radio was told last
static unsigned (*fourthTile)(bool seen);                 // fourth.h
static bool library() {
    HANDLE i=LoadLibraryW(L"IPILib.dll"),s=LoadLibraryW(L"NStandardLib.dll");
    const struct { HANDLE from; void *to; const wchar_t *name; } all[]={
        {i,&instance,L"?GetInstance@IPI_ExternalInterface@@KAPAV1@XZ"},{i,&make,L"??_FIPI_ExternalInterface@@QAAXXZ"},{s,&text,L"??0NString@@QAA@PB_W@Z"},
        {i,&notify,L"?NotifyApplicationStateEvent@IPI_HMIManager@@SA?AW4IPI_RESULT@@W4IPI_HMI_APL_ID@@ABVNString@@H@Z"}};
    for(auto &a:all) { void *p=a.from ? (void*)GetProcAddressW(a.from,a.name) : 0; if(!p) { ihu_log(L"[present] the radio has no %s",a.name); return false; } memcpy(a.to,&p,sizeof p); }
    if(!instance()) make(face);
    if(!instance()) { ihu_log(L"[present] there is no way to tell"); return false; }
    text(name,L"CarPlay");
    return true;
}
static void tell(unsigned now) {
    const unsigned t=GetTickCount();
    const int e=notify(App,name,(int)now);
    ihu_log(L"[present] the radio is told that CarPlay %s: %d (0 is good), %u ms",now ? L"runs" : L"has ended",e,GetTickCount()-t);
    on=now;                                               // also after an error: once is enough
}
// On a thread of its own: nobody knows how long the radio takes.
static DWORD run(void*) {
    unsigned gone=0;
    bool ready=false;
    release::back();                                      // only if it was not given back the last time
    while(!over) {
        Sleep(100);
        if(wanted) {
            gone=0;
            if(!ready && !(ready=library())) return 1;
            if(!on) tell(1);
            if(reopen::step(shared::area->window,shared::area->seen!=0)) tiles::media=tiles::Unknown;      // the HMI was busy with its tiles
            shared::area->wantFull=reopen::full;
            const unsigned tile=fourthTile ? fourthTile(shared::area->seen!=0) : 0;
            if(tile==2) { tiles::post(L"NotifyUpdateHomeScreenWidgetAll",0,tiles::Nothing,0,L"FavouriteKey"); shared::area->reloaded=GetTickCount()|1; }
            else if(tile) tiles::post(L"NotifyUpdateHomeScreenWidgetOne",3,tiles::Number,0,L"FavouriteKey");
            tiles::step(true,source!=0,music!=0);
            release::step(true);
        } else if(on) {
            // A short break in the connection is not news.
            if(!gone) gone=GetTickCount()|1;
            else if(GetTickCount()-gone>3000) { tiles::step(false,false,false); release::back(); tell(0); gone=0; reopen::arrived=0; }
        }
    }
    release::back();
    if(on) { tiles::step(false,false,false); tell(0); }
    return 0;
}
}
