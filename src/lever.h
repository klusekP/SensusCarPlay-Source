#pragma once
// A try at a way from the hotspot to the radio, for the length of the wireless test. In log22 a computer in the hotspot reached
// us while the car had its internet over Bluetooth. Three things were so then, and here they are made without that:
//   1. The source of the internet is the radio's side (source.h). The module may then send its guests' packets to the radio.
//   2. The radio has a route to the hotspot's network. CommManager.exe adds one only for its own Bluetooth and USB internet.
//   3. The radio has an address that is not of the car's inner network (198.18): those never answered a guest.
// To tell the module that internet over Bluetooth works was not enough (logi51). A guest came through seconds after the module had made the radio its way for the internet (watch.h, gate),
// which it did when the car was told to take its internet over Bluetooth, and still did when Bluetooth had gone. So the phone waits for that.
// A car that takes its internet over Bluetooth from the start (logi53, logi54) needs only 2 and 3. The address that the radio gets from the phone
// then is good for other guests, but not for the phone: that network is its own, it looks for us over Bluetooth there and not over Wi-Fi.
// The phone's own log (logi58) says why it did not come: it tried each time, and had no way to our address, because its first network was the
// cellular one. iOS leaves a Wi-Fi network without internet after some 38 s. So the phone first joins the hotspot while the car has its internet
// from the SIM. Only then (go) is the source switched to Bluetooth, which opens the way to the radio also when no phone gives any internet
// (logi57, logi58), and the phone is told the address at once.
// The module took the switch from us, and opened the way 6.6 s later, when the car had asked the phone for its internet over Bluetooth (logi60).
// But then the phone shares it, whatever its settings say, leaves the hotspot for that and comes back with the cellular network as its first. So the
// module is told at once that this internet works, as the radio does when it has it, and the phone is told the address without waiting.
// Route and address are in memory only and gone with a restart of the radio. All of it is undone when the test ends. What does
// not look like the car this was read from is left alone.
#include "places.h"
#include "source.h"
#include "traces.h"
namespace lever {
using u8=unsigned char; using U=unsigned;
enum : U { Net=192u<<24|168u<<16|55u<<8, NetMask=0xffffff00u, Box=198u<<24|18u<<16|32u<<8|1, Ours=10u<<24|77u<<16|55u<<8|1 };
enum : U { Idle=0, Working=1, Set=2, Not=3 };
struct Row { U to,mask,policy,by,card,type,from,age,as,cost[5]; };       // MIB_IPFORWARDROW
static volatile U confirmed;                                     // the module has told that the internet comes over Bluetooth now (hotspot.h)
static volatile bool anew;                                      // all is to be put back and made once more (steps.h, failed)
static volatile bool bySim;                                     // the car says that its internet is to come from its SIM (hotspot.h), also when there is none
static volatile bool off;                                       // the car says that its internet is switched off (hotspot.h). That is no source of the radio's own: the module is asked just the same, or it never opens the way (logi79), and it is switched off again at the end
static volatile bool alone;                                     // the car says that it is offline (hotspot.h)
static volatile U refusedAt;                                    // when the module last said no to a source (watch.h)
static volatile bool moved;                                     // the source was switched, and the hotspot goes off the air when it is put back
enum : U { Retry=8000, Soon=2500, Retries=3 };                              // ms: after which the module is told once more
static volatile U state,over,opened,go;                          // go: the phone is in the hotspot, the source may be switched
static struct {
    U (*add)(const Row*),(*drop)(const Row*),(*address)(U,U,U,U*,U*),(*unaddress)(U);
    HANDLE (*open)(); DWORD (*echo)(HANDLE,DWORD,const void*,WORD,const void*,void*,DWORD,DWORD); BOOL (*close)(HANDLE);
} api;
static void (*say)(U,U);                                  // for the screen
static void show(U what,U more=0) { if(say) say(what,more); }
static U context,card_,inner_; static volatile bool direct,waiting;       // card_: the car's inner network. inner_: our address there. direct: the car has its internet over Bluetooth, or is to get it there: its source is left alone
static bool settled;                                      // what the source was before is known, from the first round
static Row row; static bool routed,switched,claimed,had;            // had: there was a way to the internet before
static bool library() {
    HANDLE d=LoadLibraryW(L"iphlpapi.dll");
    const struct { void *to; const wchar_t *name; } all[]={{&api.add,L"CreateIpForwardEntry"},{&api.drop,L"DeleteIpForwardEntry"},{&api.address,L"AddIPAddress"},{&api.unaddress,L"DeleteIPAddress"},
        {&api.open,L"IcmpCreateFile"},{&api.echo,L"IcmpSendEcho"},{&api.close,L"IcmpCloseHandle"}};
    for(auto &a:all) { void *p=d ? (void*)GetProcAddressW(d,a.name) : 0; if(!p) { ihu_log(L"[lever] the radio has no %s",a.name); return false; } memcpy(a.to,&p,sizeof p); }
    traces::load();
    return traces::api.routes!=0;
}
// The default route; whether there is one to the hotspot already
static bool routes(Row &way,bool &there) {
    static U t[1+14*64]; U size=sizeof t; bool found=false;
    there=false;
    if(traces::api.routes(t,&size,1)) return false;
    for(U i=0;i<t[0] && i<64;i++) {
        Row r; memcpy(&r,t+1+14*i,sizeof r);
        if(!r.to && !r.mask) { if(!found) way=r; found=true; }
        else if((traces::turned(r.to)&NetMask)==Net) there=true;
    }
    return found;
}
// A card of the car's inner network, by its number; with leave: an address of ours that an earlier test has left is taken away
static bool inside(U card,bool leave) {
    static u8 b[16384]; U size=sizeof b; bool good=false; int left=24;
    places::look();                                       // finds the function
    if(!places::adapters || places::adapters(b,&size)) return false;
    const auto next=[](const u8 *p) -> const u8* { U v; memcpy(&v,p,4); return v ? b+(U)(v-(U)(size_t)b) : 0; };   // their pointers have 32 bits, all into b
    for(const u8 *a=b;a && left--;a=next(a)) {
        U number; memcpy(&number,a+0x19c,4);
        int most=8;
        for(const u8 *l=a+0x1ac;l && most--;l=next(l)) {
            U own=0,which; if(!places::parse((const char*)l+4,own)) continue;
            memcpy(&which,l+0x24,4);
            if(leave && own==Ours) ihu_log(L"[lever] an address left by an earlier test: taken away, %u (0 is good)",api.unaddress(which));
            if(places::inner(own)) { card_=number; inner_=own; if(number==card) good=true; }
        }
    }
    return good;
}
static bool answers() {
    static U reply[64]; static const u8 data[8]={};
    HANDLE h=api.open(); bool good=false;
    if(!h || h==INVALID_HANDLE_VALUE) return false;
    for(int i=0;i<3 && !good && !over;i++) { memset(reply,0,sizeof reply); good=api.echo(h,traces::turned(Net|1),data,sizeof data,0,reply,sizeof reply,400) && !reply[1]; }
    api.close(h);
    return good;
}
static void unroute() { if(routed) ihu_log(L"[lever] the route is taken away: %u (0 is good)",api.drop(&row)); routed=false; }
static bool route(const Row &way,U by) {
    unroute();
    row=Row{}; row.to=traces::turned(Net); row.mask=traces::turned(NetMask); row.by=by; row.card=way.card; row.type=4; row.from=3;
    for(U &c:row.cost) c=~0u;
    U e=0;
    const U costs[]={way.cost[0],300};                    // one that is lower than the card's own is refused
    for(U c:costs) { row.cost[0]=c; e=api.add(&row); if(!e) break; }
    routed=!e;
    ihu_log(L"[lever] a route to the hotspot by .%u.%u: %u (0 is good)",traces::turned(by)>>8&255,traces::turned(by)&255,e);
    return routed;
}
static void claim() {
    const int e=source::tellBluetooth(1);
    claimed=true;                                         // also after an error: it may have arrived
    ihu_log(L"[lever] the module is told that internet over Bluetooth works: %d (0 is good)",e);
    show(10,(U)!e);
}
// Quickly and again, for the time in which the car asks
static U switchedAt,askedAt;
static void noPhone() { const U t=GetTickCount(); if(switched && t-switchedAt<12000 && t-askedAt>=150) { askedAt=t; source::noPhone(); } }
static void undo(const wchar_t *base) {
    places::extra[0]=0;
    if(claimed) { claimed=false; const int e=source::tellBluetooth(0); ihu_log(L"[lever] the module is told that it is over: %d (0 is good)",e); show(11,(U)!e); Sleep(300); }
    if(context) { ihu_log(L"[lever] the address is taken away: %u (0 is good)",api.unaddress(context)); context=0; }
    unroute();
    if(!switched) return;
    // The radio says yes at once and does it later. It is back when the default route is there; until then the mark stays.
    show(13);
    if(!had && source::home==source::Off) {               // twice, the module may say no at first
        int e=0;
        for(int i=0;i<2;i++) { e=source::giveBack(base,i==1); ihu_log(L"[lever] the car's internet is to be off again: %d (0 is good)",e); Sleep(1500); }
        show(14,(U)!e); if(!e) switched=false;
        return;
    }
    if(!had) {                                            // no route will come back
        const int e=source::giveBack(base,true);
        ihu_log(L"[lever] the car's internet is to go back to the SIM, which had none: %d (0 is good)",e); show(14,(U)!e);
        if(!e) { switched=false; Sleep(1500); }
        return;
    }
    for(int i=0;i<3 && switched;i++) {
        const U t=GetTickCount(); Row r; bool there;
        ihu_log(L"[lever] the car's internet is to go back to the SIM: %d (0 is good)",source::giveBack(base,false));
        while(GetTickCount()-t<8000 && switched) { Sleep(200); if(routes(r,there)) { switched=false; DeleteFileW(source::mark(base)); ihu_log(L"[lever] the way to the internet is back after %u ms",GetTickCount()-t); show(14,1); } }
    }
    if(switched) { ihu_log(L"[lever] the way to the internet is NOT back"); show(14,0); }
}
static bool address(const Row &way) {
    U a=0;
    const U masks[]={0xffffffffu,0xfffffffcu};
    for(U mask:masks) { U one=0,two=0; a=api.address(traces::turned(Ours),traces::turned(mask),way.card,&one,&two); if(!a) { context=one; break; } }
    ihu_log(L"[lever] a second address for the radio: %u (0 is good)",a);
    show(30,(U)!a);
    return !a;
}
static bool make(const wchar_t *base,Row &way) {
    bool there,out=routes(way,there);
    for(int i=0;i<100 && !out && !over && !off && !(alone && bySim);i++) { Sleep(100); out=routes(way,there); }      // just after the start of the car the SIM is not there yet
    card_=0; inside(0,false); had=out;
    // No SIM, or no net for it: only the hotspot is needed, and the module is asked just the same
    // In a later round it is what it was in the first: the retries below switch it off for a moment
    if(!settled && (out || off || bySim)) { settled=true; source::home=!out && off ? source::Off : source::SIM; }
    if(card_ && !out && (bySim || source::home==source::Off)) { way=Row{}; way.card=card_; way.by=traces::turned(Box); way.cost[0]=21; out=true; }
    if(card_ && (!out || way.card!=card_)) {
        direct=true;
        ihu_log(L"[lever] the car does not use its SIM; a way to the internet: %u, a route to the hotspot of its own: %u",(U)out,(U)there);
        way=Row{}; way.card=card_; way.cost[0]=21;
        // The radio's own route goes when Bluetooth does. Ours is wider, so both can be there.
        return address(way) && (route(way,traces::turned(Box)) || there);
    }
    if(!out) { ihu_log(L"[lever] no default route: nothing is changed"); return false; }
    if(!places::inner(traces::turned(way.by)) || !inside(way.card,false)) { ihu_log(L"[lever] the way out is not by the car's inner network: nothing is changed"); return false; }
    if(there) { ihu_log(L"[lever] there is a route to the hotspot already: nothing is changed"); return false; }
    ihu_log(L"[lever] the car's internet is set to %s, a way to it: %u; the phone is waited for",source::home==source::Off ? L"off" : L"the SIM",(U)had);
    waiting=true;
    while(!over && !go) Sleep(100);
    waiting=false;
    if(over) return false;
    const int e=source::take(base);
    ihu_log(L"[lever] the car's internet is to come over Bluetooth: %d (0 is good)",e);
    show(5,(U)!e);
    if(e) return false;
    switched=moved=true; switchedAt=GetTickCount(); askedAt=switchedAt-1000;
    claim();
    noPhone();
    // The radio takes its default route away by itself. Ours come after that.
    Row now; const U t=GetTickCount();
    while(!over && GetTickCount()-t<2500 && routes(now,there)) { Sleep(50); noPhone(); }
    ihu_log(L"[lever] the radio has changed its routes after %u ms, one to the hotspot of its own: %u",GetTickCount()-t,(U)there);
    Sleep(200);
    return address(way) && (there || route(way,traces::turned(Box)) || route(way,way.by));      // by the hotspot's box first: so it was when a guest came through (logi51)
}
static void once(const wchar_t *base) {
    Row way={};
    state=Working;
    if(!library() || !make(base,way)) { if(!over) show(15); undo(base); state=Not; return; }
    show(6);
    memcpy(places::extra,"10.77.55.1",11);
    state=Set;
    bool yes=answers();
    ihu_log(L"[lever] the hotspot answers: %u",(U)yes);
    if(!yes && !direct && routed && row.by!=way.by) { if(!route(way,way.by)) route(way,traces::turned(Box)); yes=answers(); ihu_log(L"[lever] the hotspot answers the other way: %u",(U)yes); }
    show(7,(U)yes);
    traces::tell(L"with the lever");
    // Again, if that was too early for the module. When it says no, it takes it at the next asking (logi73: at once)
    // It opens the way and gives up half a minute later when it does not take the switch: no phone got through then (logi72). In logi69 it took it a little later
    U triedAt=GetTickCount(),tries=0; bool taken=false;             // once taken, the driver may choose another source
    for(U t=GetTickCount(),n=0;!over && !anew;) { Sleep(50); noPhone(); if(confirmed) taken=true;
        if(switched && !taken && tries<Retries && (GetTickCount()-triedAt>Retry || (GetTickCount()-triedAt>Soon && refusedAt && (int)(refusedAt-triedAt)>0))) { ++tries;
            // With its internet switched off the module took each switch, with the SIM online it refused again and again (logi79, logi81)
            if(tries==2 && source::home==source::SIM) { ihu_log(L"[lever] the car's internet is switched off for a moment: %d (0 is good)",source::set(source::Off)); for(int i=0;i<25 && !over && !anew;i++) Sleep(100); if(over || anew) break; }
            triedAt=switchedAt=GetTickCount(); ihu_log(L"[lever] the module has not taken the switch, told again (%u): %d (0 is good)",tries,source::take(base,true)); claim(); }
        if(switched && !opened && n<2 && GetTickCount()-t>(n ? 4000u : 1000u)) { ++n; claim(); } }
    undo(base);
}
static DWORD run(void *b) {
    for(;;) {
        once((const wchar_t*)b);
        if(over || !anew || state==Not) { anew=false; return 0; }
        ihu_log(L"[lever] all is put back, and made once more");
        go=0; confirmed=0; refusedAt=0; state=Working; anew=false;
    }
}
// At a start, before anything else: what a test cut short has left
static void repair() { if(library()) inside(0,true); }
}
