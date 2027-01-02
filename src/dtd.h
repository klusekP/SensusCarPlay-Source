#pragma once
#include "dshow.h"
#include "scan.h"
// A single render thread owns all calls, including shutdown. Only enter
// from a confirmed, stationary full view or tile. Never stop another player.
namespace hw { namespace dtd {
struct Region { void *base,*allocation; U first,size,state,protect,kind; };
static U (*queryPage)(const void*,Region*,U);
static bool readable(const void *p,U bytes) {
    Region r={};
    if(!p || ((size_t)p&3) || !queryPage || !queryPage(p,&r,sizeof r)) return false;
    return r.state==0x1000 && r.protect && !(r.protect&0x101) && r.size>=bytes &&
        (size_t)p-(size_t)r.base<=r.size-bytes;
}
static void (*show)(void*,int,int,int,int,int,int,int,int);
static void (*hide)(void*,int);
static int (*mode)(void*);
static int (*setMode)(void*,int);
static constexpr int VideoMode=12;
static bool requested,entered;
alignas(64) static U surface[128],monitor[128],library[128];
static volatile U *area;
static int original;
static bool up,opened,abandoned;
static U nextPoll,accepted,shownAt;
static bool permitted() {
    return layer::want.get() && !layer::failed.get() && motion.takes.get() &&
        GetTickCount()-layer::heartbeat.get()<500 && !!tile.get()==smallPlane && !willAt.get() && !blockTouch.get();
}
// A request in GraphicsLib is not a DU layer. Observe both outputs and
// the layer-4 buffer bit until stable before opening the graph.
// Never reset a pending request or force a Hide after a takeover.
struct Snapshot {
    int monitorMode;
    U enabled,plane,state,x,y,w,h,ds1,ds2,bit;
    bool candidate() const {
        if(monitorMode!=2 || enabled!=1 || plane!=4 || !scan::contains(ds1,5) ||
           scan::contains(ds1,4) || scan::contains(ds2,4)) return false;
        // Only the specific inactive full-panel layout seen on IHU 3.2.
        return state==0 || state==2 ||
            (state==3 && !x && !y && w==768 && h==1024 && ds1==0x50001);
    }
    bool sample() {
        U status=0;
        monitorMode=mode(monitor);
        enabled=area[0x315c/4]; plane=area[0x3164/4]; state=area[0x31a0/4];
        x=area[0x3180/4]; y=area[0x3184/4]; w=area[0x3188/4]; h=area[0x318c/4];
        if(!scan::ready.get() || !scan::read(0x27c,ds1) || !scan::read(0x27d,ds2) ||
           !scan::read(0x172,status)) return false;
        bit=(status>>19)&1;
        return true;
    }
};
static Snapshot initial;
static U observedAt,lastCheck,checks,beginCheck;
static bool waitingQt;
// On the home screen the compositor may temporarily remove plane 5.
// Only wait while both displays are free of video and the monitor is idle.
static bool betweenLayouts(const Snapshot &s) {
    return smallPlane && s.monitorMode==2 && s.enabled==1 && s.plane==4 &&
        (s.state==0 || s.state==2) && s.ds1==1 && !scan::contains(s.ds2,4);
}
static bool qualified;
static bool unchanged() {
    Snapshot s={};
    if(!s.sample() || memcmp(&s,&initial,sizeof s)) { return false; }
    return true;
}
static bool ours() {
    return area[0x315c/4]==1 && area[0x3164/4]==4 && area[0x31a0/4]==3 && area[0x3180/4]==left() &&
        area[0x3184/4]==top() && area[0x3188/4]==748 && area[0x318c/4]==high();
}
static bool initialize() {
    HANDLE g=LoadLibraryW(L"GraphicsLib.dll"),d=LoadLibraryW(L"NDeviceLib.dll");
    if(!g || !d) return error(L"libraries");
    auto lib=(void*(*)(void*))GetProcAddressW(d,L"??0NDeviceLibInitializer@@QAA@XZ");
    auto init=(void(*)(void*))GetProcAddressW(d,L"?Initialize@NDeviceLibInitializer@@QAAXXZ");
    auto mon=(void*(*)(void*))GetProcAddressW(d,L"??0NMonitorSystem@@QAA@XZ");
    auto make=(void*(*)(void*))GetProcAddressW(g,L"??0NVideoSurface@@QAA@XZ");
    show=(decltype(show))GetProcAddressW(g,L"?Show@NVideoSurface@@QAAXHHHHHHHH@Z");
    hide=(decltype(hide))GetProcAddressW(g,L"?Hide@NVideoSurface@@QAAXH@Z");
    mode=(decltype(mode))GetProcAddressW(d,L"?GetMonitorMode@NMonitorSystem@@QAAHXZ");
    setMode=(decltype(setMode))GetProcAddressW(d,L"?SetMonitorMode@NMonitorSystem@@QAAHH@Z");
    queryPage=(decltype(queryPage))GetProcAddressW(LoadLibraryW(L"coredll.dll"),L"VirtualQuery");
    if(!queryPage || !show || !hide || !lib || !init || !mon || !make || !mode || !setMode) return error(L"exports");
    // Only the IHU 3.2 layouts are known. Check the relative export
    // positions before constructing objects or reading surface offsets.
    if((size_t)show-(size_t)make!=0x3e4 || (size_t)hide-(size_t)make!=0xc6c ||
       (size_t)mode-(size_t)mon!=0x9c) return error(L"unsupported graphics ABI");
    lib(library); init(library); mon(monitor);
    make(surface);
    auto p=(U*)(size_t)surface[2];
    if(!p || !readable(p+0x315c/4,0x48)) return error(L"surface info");
    area=p;
    return true;
}
static bool load() {
    if(!area) {
        static const bool supported=initialize();
        if(!supported) return false;
    }
    if(!readable((const void*)(area+0x315c/4),0x48)) return error(L"surface info");
    bool ok=initial.sample();
    waitingQt=ok && betweenLayouts(initial);
    if(!ok || (!initial.candidate() && !waitingQt)) return error(L"busy or unreadable");
    beginCheck=GetTickCount();
    original=initial.monitorMode;
    observedAt=lastCheck=GetTickCount(); checks=1; qualified=false;
    return true;
}
static U outstanding,fullSince;
static U heldCount() {
    U n=0;
    for(auto &p:packets) if(p.refs.get()>1) ++n;
    return n;
}
// A camera or another player shares this surface. Once the layout or mode
// changes, never touch it again, even if a later read matches our window.
static bool releasePlane() {
    if(!up) return false;
    up=false;
    int current=mode(monitor),rc=-1;
    const int before=current;
    const U start=GetTickCount();
    if(requested && current==VideoMode && ours()) {
        rc=setMode(monitor,original);
        current=mode(monitor);
        while(current==VideoMode && ours() && GetTickCount()-start<250) {
            Sleep(5);
            current=mode(monitor);
        }
    }
    const bool own=(!entered || before==VideoMode) && current==original && ours() && mode(monitor)==original;
    if(own) hide(surface,1);
    if(rc==0 || !own) ihu_log(L"[video] released layer, monitor mode %d",current);
    return own;
}
static bool stop() {
    if(!opened) return !abandoned;
    opened=false;
    scan::watching.put(0);
    layer::want.put(0);
    layer::active.put(0);
    // The surface destructor calls Hide(0) too. Never destroy the system's
    // display state after a takeover. Objects have process lifetime.
    const bool hidden=releasePlane();
    requested=entered=false;
    disconnect();
    // Give asynchronous COM releases a bounded grace period only at shutdown.
    for(U i=0;i<100 && heldCount();++i) Sleep(1);
    const U held=heldCount();
    if(held) abandoned=true;
    if(abandoned || (accepted && !hidden)) layer::failed.put(1);
    return !abandoned;
}
static bool abortRender(const wchar_t *reason,int rc=-1) {
    layer::failed.put(1);
    stop();
    return error(reason,rc);
}
// End of the OMX session. Session::close frees the slots instead of
// resubmitting them. Never free any of them if COM still owns one.
static bool finish() {
    if(!stop() || abandoned || heldCount()) return false;
    for(auto &p:packets) p.buffer=nullptr;
    outstanding=fullSince=0;
    return true;
}
template<class Return> static U recycle(U slots,Return giveBack) {
    if(abandoned) return 114;
    if(!outstanding) return 0;
    for(auto &p:packets) {
        if(!p.buffer || p.refs.get()!=1) continue;
        Buffer *b=p.buffer;
        p.buffer=nullptr;
        --outstanding;
        U err=giveBack(b);
        if(err) return err;
    }
    if(outstanding<slots) fullSince=0;
    else if(!fullSince) fullSince=GetTickCount();
    else if(GetTickCount()-fullSince>=500) {
        // No slot can make progress. Disconnect before returning any held
        // buffer. If the filter keeps one, abandon the decoder safely.
        abortRender(L"all OMX outputs retained");
        fullSince=0;
        if(abandoned) return 114;
    }
    return 0;
}
static bool healthy() {
    if(!up || mode(monitor)!=VideoMode || !ours()) {
        // Once ownership was lost it must never be inferred again from a
        // later matching sample, even during teardown.
        up=false;
        ihu_log(L"[video] M12 takeover mode=%d",mode(monitor));
        return false;
    }
    return true;
}
static U firstStarted,firstBit;
static bool flipProbeDone;
// Show only requests the plane. The renderer gives up after 32 reads of
// the old index. Hold this one startup frame until the DU has actually
// enabled plane 4.
static bool waitPlane() {
    Snapshot s={};
    U seenAt=0,polls=0;
    bool seen=false;
    for(;;) {
        if(!layer::want.get()) { stop(); return false; }
        if(!healthy() || !permitted()) return abortRender(L"startup guard");
        if(!s.sample() || s.monitorMode!=VideoMode || !s.enabled || s.plane!=4 ||
           !scan::contains(s.ds1,5) || scan::contains(s.ds2,4)) {
            if(s.monitorMode!=VideoMode || !s.enabled || s.plane!=4 || scan::contains(s.ds2,4)) up=false;
            return abortRender(L"DU startup");
        }
        const U now=GetTickCount();
        ++polls;
        if(!scan::contains(s.ds1,4)) {
            if(seen) return abortRender(L"DU layer lost at startup");
        } else if(!seen) {
            seen=true; seenAt=now;
        } else if(now-seenAt>=40) {
            U mr=~0u;
            if(!scan::read(0x1df,mr) || (mr&0xb0)) return abortRender(L"P4 not manual or busy",mr);
            firstBit=s.bit; flipProbeDone=false;
            return true;
        }
        if(now-shownAt>=450 || polls>=91) {
            return abortRender(L"DU layer not enabled");
        }
        Sleep(5);
    }
}
// SetMonitorMode reports the request result. Wait for both the public
// mode and the actual manual, idle P4 before handing over a sample.
static bool enterVideo() {
    if(!ours() || mode(monitor)!=original) {
        up=false;
        return abortRender(L"takeover before M12");
    }
    if(!permitted()) return abortRender(L"cancel before M12");
    const U start=GetTickCount();
    const int rc=setMode(monitor,VideoMode);
    requested=rc>0;
    U mr=~0u;
    int current;
    for(;;) {
        current=mode(monitor);
        if(!ours() || (current!=VideoMode && (current!=original || entered))) {
            up=false;
            return abortRender(L"M12 takeover",current);
        }
        entered=current==VideoMode;
        if(!requested || !scan::read(0x1df,mr)) break;
        if(entered && !permitted()) break;
        if(entered && !(mr&0xb0)) {
            return true;
        }
        if(GetTickCount()-start>=400) break;
        Sleep(5);
    }
    ihu_log(L"[video] M12 failed rc=%d mode=%d mr=%x ms=%u",rc,current,mr,GetTickCount()-start);
    return abortRender(L"SetMonitorMode",rc);
}
static void checkFirstFlip(U now) {
    if(!accepted || flipProbeDone) return;
    U status=0;
    if(!scan::read(0x172,status)) {
        if(layer::target.get() && now-firstStarted>=500) abortRender(L"startup DU unavailable");
        return;
    }
    const U bit=(status>>19)&1;
    const bool seen=bit!=firstBit || scan::firstChange.get();
    if(!seen && now-firstStarted<500) return;
    flipProbeDone=true; // close the startup probe, including on timeout
    if(seen) layer::flipped.put(1);
    else if(layer::target.get()) abortRender(L"no startup DU flip");
}
static void poll() {
    if(!opened && layer::want.get() && !layer::failed.get()) {
        smallPlane=layer::target.get()==shared::Tile;
        accepted=shownAt=nextPoll=fullSince=0;
        if(!permitted()) { abortRender(L"visibility"); return; }
        opened=true;
        if(!load()) abortRender(L"preflight");
        return;
    }
    if(!opened) return;
    if(!permitted()) { if(layer::want.get()) abortRender(L"visibility"); else stop(); return; }
    U now=GetTickCount();
    if(!up) {
        if(now-lastCheck<20) return;
        Snapshot s={};
        if(now-lastCheck>120 || !s.sample()) { abortRender(L"preflight unreadable or stalled"); return; }
        lastCheck=now;
        if(!qualified && betweenLayouts(s)) {
            waitingQt=true;
            if(now-beginCheck>=6500) abortRender(L"tile Qt layer timeout");
            return;
        }
        if(waitingQt && s.candidate()) {
            waitingQt=false; initial=s; observedAt=now; checks=1;
            return;
        }
        if(memcmp(&s,&initial,sizeof s)) { abortRender(L"preflight changed"); return; }
        ++checks;
        if(!qualified && now-observedAt>=100 && checks>=5) {
            qualified=true;
            layer::keyFrame.put(1);
        }
        return;
    }
    if((int)(now-nextPoll)>=0) {
        nextPoll=now+20;
        if(!scan::ready.get() || !healthy()) { abortRender(L"takeover"); return; }
        checkFirstFlip(now);
        if(!opened) return;
        if(shownAt && now-shownAt>=500) {
            U order=0;
            if(!scan::read(0x27c,order) || !scan::contains(order,5) || !scan::contains(order,4)) {
                ihu_log(L"[video] DU missing layer order=%x",order);
                abortRender(L"DU layers");
            }
        }
    }
}
static bool layout(Buffer *b,U stride,U rows) {
    return (motion.vw==912 || motion.vw==748) && motion.vh==856 &&
        stride==((motion.vw+31)&~31u) && rows==864 && b->data && !b->offset &&
        b->capacity>=stride*rows*3/2 && b->length>=stride*(rows+428) && b->length<=b->capacity;
}
// Fingerprint the current OMX slots from their own output-private data.
// Never pass a CPU pointer, copied buffer or address supplied by the UI.
static U address(Buffer *b) {
    auto privateData=(U*)b->reserved[3];
    if(!readable(privateData,8)) return 0;
    U addr=privateData[1];
    if(addr<65536 || (addr&31) || addr==U((size_t)b->data) || addr+b->capacity<addr) return 0;
    return addr;
}
static bool push(Buffer *b,U stride,U rows,U tag) {
    if(!layer::want.get() || !opened || !qualified) return false;
    if(!permitted() || !layout(b,stride,rows) ||
       (smallPlane ? motion.vw!=912 || (tag&3)!=shared::Tile : tag && (tag&3)!=shared::Whole)) return abortRender(L"layout");
    if(!up) {
        if(abandoned || outstanding || heldCount()) return abortRender(L"old sample held");
        accepted=shownAt=nextPoll=fullSince=0;
        if(!unchanged()) return abortRender(L"changed before graph");
        if(!address(b)) return abortRender(L"OMX address");
        if(!connect(stride,rows)) return abortRender(L"graph");
        U mr=~0u;
        if(!permitted() || !unchanged() || !scan::read(0x1df,mr) || (mr&0xb0)!=0x30)
            return abortRender(L"changed or P4 not idle",mr);
        scan::firstChange.put(0);
        // Request display through GraphicsLib first, then the monitor.
        show(surface,left(),top(),748,high(),1,0,0,0);
        up=true; shownAt=GetTickCount();
        if(!enterVideo()) return false;
        if(!waitPlane()) return false;
    }
    const U addr=address(b);
    if(!addr || !healthy() || !permitted()) return abortRender(L"guard");
    Packet *freeSlot=nullptr;
    for(auto &p:packets) {
        if(p.buffer && (p.buffer==b || p.address==addr)) return abortRender(L"duplicate output");
        if(!freeSlot && !p.buffer && p.refs.get()==1) freeSlot=&p;
    }
    if(!freeSlot) return abortRender(L"sample pool full");
    Packet &packet=*freeSlot;
    packet.address=addr;
    packet.serial=accepted;
    if(!accepted) {
        firstStarted=GetTickCount();
        scan::watching.put(1);
    }
    int rc=call(memory,6,&packet);
    const U refs=packet.refs.get();
    if(!healthy()) return abortRender(L"takeover during Receive",rc);
    if(!layer::want.get()) { stop(); return false; }
    if(rc) return abortRender(L"Receive",rc);
    if(!permitted()) return abortRender(L"visibility after Receive");
    if(!refs) return abortRender(L"invalid sample reference");
    packet.buffer=b;
    ++outstanding;
    ++accepted;
    layer::nativeCount.put(layer::nativeCount.get()+1);
    layer::active.put(1);
    return true;
}
} }
