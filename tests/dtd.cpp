// Local host regression check for the hand-off. No hardware addresses mapped.
#include <ihu/ihu.h>
#include "../src/shared.h"
#include "../src/decoder.h"
namespace hw { static Counter tile,willAt,blockTouch; }
#include "../src/dtd.h"
using namespace hw;
static U tick=100;
DWORD GetTickCount() { return tick; }
void Sleep(DWORD n) { tick+=n; }
void ihu_log(const wchar_t*,...) {}
int wsprintfW(wchar_t*,const wchar_t*,...) { return 0; }
HANDLE LoadLibraryW(const wchar_t*) { return (HANDLE)1; }
static int modeNow=2,hidden=0,deliveries=0;
static dtd::Packet *previous;
static Buffer *lastReturned;
static U given;
static U refill(Component*,Buffer *b) {
    ++given;
    lastReturned=b;
    return 0;
}
static int endStream(void*) {
    if(previous) assert(dtd::call(previous,2)==1);
    previous=nullptr;
    return 0;
}
static U area[4096],privateData[2]={0,0x50000000};
static U workerData[6][2];
static int getMode(void*) { return modeNow; }
static void hide(void*,int on) { assert(modeNow==2 && on==1); ++hidden; area[0x31a0/4]=0; }
static U queryPage(const void *p,dtd::Region *r,U) {
    if(p==area+0x315c/4) { r->base=area; r->state=0x1000; r->protect=4; r->size=sizeof area; return 1; }
    for(auto &data:workerData) if(p==data) {
        r->base=data; r->state=0x1000; r->protect=4; r->size=8; return 1;
    }
    if(p!=privateData) return 0;
    r->base=privateData; r->state=0x1000; r->protect=4; r->size=8; return 1;
}
static int receive(void*,dtd::Packet *s) {
    assert(modeNow==12);
    U *p=nullptr;
    assert(dtd::call(s,1)==2);
    assert(dtd::call(s,3,&p)==0 && *p==privateData[1]);
    assert(dtd::call(s,11)==4);
    assert(dtd::call(s,2)==1);
    ++deliveries;
    return 0;
}
// Substitute the shared graphics record and the display registers.
// Run the real connect / disconnect routines against a simulated COM graph.
namespace mock {
using namespace dtd;
struct Object {
    Obj *vt;
    Obj methods[33];
    Object():vt(methods) { for(auto &m:methods) m=(Obj)zero; }
};
static Object graphObj,filterObj,pins,pinObj,mem,basicObj,windowObj;
static int joins,leaves;
static int init(Obj,U) { ++joins; return 0; }
static void uninitMock() { ++leaves; }
static int create(const Id *cls,Obj,U,const Id*,Obj *out) {
    *out=equal(*cls,graphClass)?&graphObj:&filterObj;
    return 0;
}
static int enumerate(Obj,Obj *out) { *out=&pins; return 0; }
static int firstPin(Obj,U,Obj *out,U *n) { *out=&pinObj; *n=1; return 0; }
static int inputDirection(Obj,U *out) { *out=0; return 0; }
static int get(Obj,const Id *iid,Obj *out) {
    *out=equal(*iid,ds(0x9d))?&mem:equal(*iid,ds(0xb5))?&basicObj:&windowObj;
    return 0;
}
static int attach(Obj,Pin *p,const Type *t) {
    assert(p==&pin && t->info->w==928 && t->info->h==864);
    assert(t->sub.a==0x5832564e && t->info->target[2]==(smallPlane?912u:748u) && t->info->target[3]==(smallPlane?484u:856u));
    return 0;
}
static U primary=0x50001,secondary=0,flags=0;
static U p4mr=0x1030;
static int enters,restores;
static int setModeMock(void*,int target) {
    assert(ours());
    if(target==12) {
        assert(modeNow==2 && (p4mr&0xb0)==0x30);
        ++enters;
        modeNow=12;
        p4mr&=~0x30u;
    } else {
        assert(target==2 && modeNow==12);
        ++restores;
        modeNow=2;
        p4mr|=0x30;
    }
    return 1;
}
static int readDU(HANDLE,DWORD op,void *reg,DWORD,void *out,DWORD,DWORD *got,void*) {
    U n=*(U*)reg;
    if(n==0x1df) {
        assert(op==0x8000000c);
        *(U*)out=p4mr; *got=4; return 1;
    }
    assert(op==0x8000000c && (n==0x27c || n==0x27d || n==0x172));
    *(U*)out=n==0x27c?primary:n==0x27d?secondary:flags; *got=4; return 1;
}
static void showMock(void*,int x,int y,int w,int h,int on,int,int,int) {
    assert(on && unchanged() && qualified && modeNow==2);
    primary=0x54001;
    ::area[0x3180/4]=x; ::area[0x3184/4]=y; ::area[0x3188/4]=w; ::area[0x318c/4]=h;
    ::area[0x31a0/4]=3;
}
static void install() {
    filterObj.methods[4]=(Obj)endStream; filterObj.methods[10]=(Obj)enumerate; filterObj.methods[0]=(Obj)get;
    pins.methods[3]=(Obj)firstPin;
    pinObj.methods[9]=(Obj)inputDirection; pinObj.methods[0]=(Obj)get; pinObj.methods[4]=(Obj)attach;
    mem.methods[6]=(Obj)receive;
    dtd::mode=getMode; dtd::setMode=setModeMock; dtd::hide=::hide; dtd::queryPage=::queryPage; dtd::show=showMock;
    dtd::area=::area;
    ::area[0x315c/4]=1; ::area[0x3164/4]=4; ::area[0x31a0/4]=2;
    scan::control=readDU; scan::driver=(HANDLE)1; scan::ready.put(1);
}
}
void *GetProcAddressW(HANDLE,const wchar_t *s) {
    if(!wcscmp(s,L"CoInitializeEx")) return (void*)mock::init;
    if(!wcscmp(s,L"CoUninitialize")) return (void*)mock::uninitMock;
    if(!wcscmp(s,L"CoTaskMemAlloc")) return (void*)malloc;
    if(!wcscmp(s,L"CoCreateInstance")) return (void*)mock::create;
    return nullptr;
}
// Exercise the real mailbox with two threads and a deliberately stalled
// Receive. Only the worker advances the synthetic CE clock while running.
#include <condition_variable>
static std::mutex lockEvent;
static std::condition_variable signalEvent;
static std::thread render;
static bool signalled;
static const auto decoderId=std::this_thread::get_id();
HANDLE CreateEventW(void*,BOOL manual,BOOL initial,const wchar_t*) {
    assert(!manual && !initial);
    return &signalled;
}
BOOL SetEvent(HANDLE h) {
    assert(h==&signalled);
    std::lock_guard<std::mutex> lock(lockEvent);
    signalled=true; signalEvent.notify_one(); return 1;
}
HANDLE CreateThread(void*,DWORD,DWORD(*f)(void*),void*,DWORD,DWORD*) {
    render=std::thread(f,nullptr); return &render;
}
BOOL CloseHandle(HANDLE) { return 1; }
DWORD WaitForSingleObject(HANDLE h,DWORD ms) {
    if(h==&render) { render.join(); return 0; }
    assert(h==&signalled && std::this_thread::get_id()!=decoderId);
    std::unique_lock<std::mutex> lock(lockEvent);
    if(!signalEvent.wait_for(lock,std::chrono::milliseconds(1),[]{ return signalled; })) {
        tick+=ms; layer::heartbeat.put(tick); return 258;
    }
    signalled=false; return 0;
}
#include "../src/dtd_worker.h"
static std::atomic<bool> inside,proceed;
static bool lose,stuck;
static void until(std::function<bool()> ok) {
    for(int i=0;i<2000 && !ok();++i) std::this_thread::sleep_for(std::chrono::milliseconds(1));
    assert(ok());
}
static int delayed(void*,dtd::Packet *p) {
    assert(std::this_thread::get_id()!=decoderId && modeNow==12);
    assert(dtd::call(p,1)==2);
    if(!deliveries++) {
        assert(p->address==workerData[0][1]);
        inside=true;
        until([]{ return proceed.load(); });
        if(lose) modeNow=6;
    } else {
        assert(p->address==workerData[5][1]);
        assert(previous && previous->address==workerData[0][1]);
        assert(dtd::call(previous,2)==1);
    }
    if(!stuck) previous=p;
    return stuck?(int)0x80004005:0;
}
static int testWorker(const std::string &kind) {
    lose=kind=="camera"; stuck=kind=="stuck";
    mock::install(); mock::mem.methods[6]=(dtd::Obj)delayed;
    motion.vw=912; motion.vh=856; motion.takes.put(1);
    Component c={};
    c.receive=[](Component *c,Buffer *b) {
        assert(std::this_thread::get_id()==decoderId);
        return refill(c,b);
    };
    Buffer b[6]={};
    for(U i=0;i<6;i++) {
        motion.slots[1][i]=b+i;
        workerData[i][1]=0x50000000+(i<<24);
        b[i].data=(Byte*)(b+i); b[i].reserved[3]=workerData[i]; b[i].length=b[i].capacity=1202688;
    }
    layer::heartbeat.put(tick); layer::want.put(1);
    assert(!worker::recycle(&c,6));
    until([]{ return worker::ready.get(); });
    for(U i=0;i<6;i++) {
        assert(worker::submit(b+i,928,864));
        if(!i) until([]{ return inside.load(); });
    }
    assert(!worker::recycle(&c,6) && given==4 && lastReturned==b+4);
    assert(worker::pending.get()==6);
    if(kind=="cancel") layer::want.put(0);
    proceed=true;
    if(kind=="normal") {
        until([]{ return worker::returned.get()&1; });
        assert(!worker::recycle(&c,6) && given==5 && lastReturned==b);
        layer::want.put(0);
    }
    until([]{ return worker::done.get(); });
    if(stuck) {
        assert(worker::recycle(&c,6)==114 && !worker::finish() && given==4);
    } else {
        assert(!worker::recycle(&c,6) && given==6 && worker::finish());
        assert(!previous && !dtd::heldCount() && !worker::returned.get());
    }
    assert(!worker::thread && !worker::pending.get());
    assert(deliveries==(kind=="normal"?2:1));
    assert(lose?(modeNow==6 && !hidden):(modeNow==2 && hidden==1));
    assert(mock::joins==1 && mock::leaves==1);
    printf("OK threaded DTD %s, latest-only, decoder owns OMX, teardown\n",kind.c_str());
    return 0;
}

// Port negotiation, allocation and queue accounting, with no OMX hardware.
namespace poolTest {
static U actual,allocated[2],returnedSlots,writes,scenario;
static Buffer buffers[2][7];
static U read(Component*,U key,void *raw) {
    U *p=(U*)raw;
    if(key==0x01000004) { p[2]=2; p[3]=0; }
    else if(key==0x02000001) {
        assert(p[2]<=1 && p[0]==96);
        p[4]=p[2]?actual:2;
        p[5]=p[2]?(scenario==4?4:3):2;
        p[6]=p[2]?1202688:5000;
        if(p[2]) p[20]=0x15;
    } else if(key==0x7f004000) p[3]=0;
    return 0;
}
static U write(Component*,U key,void *raw) {
    U *p=(U*)raw;
    if(key==0x02000001 && !p[2]) assert(p[4]==2);
    if(key==0x02000001 && p[2] && p[4]!=3) {
        assert(p[4]==(scenario==4?7:6) && p[14]==928 && p[15]==864 && p[20]==0x15);
        ++writes;
        if(scenario==2) return 0x80001005;
        if(scenario!=3) actual=p[4];
    }
    return 0;
}
static void check(U which) {
    scenario=which; actual=3; writes=returnedSlots=allocated[0]=allocated[1]=0;
    Component c={};
    c.get=read; c.set=write;
    c.command=[](Component*,U,U target,void*)->U { state.put(target); return 0; };
    c.alloc=[](Component*,Buffer **p,U port,void*,U)->U {
        assert(allocated[port]<7);
        *p=&buffers[port][allocated[port]++]; return 0;
    };
    c.receive=[](Component*,Buffer*)->U { ++returnedSlots; return 0; };
    c.release=[](Component*,U port,Buffer*)->U { --allocated[port]; return 0; };
    source.over=[] { return true; };
    display={};
    if(which) { display.push=worker::submit; source.clearImages=[]{}; }
    Session s={}; s.c=&c;
    state.put(1);
    const U rc=s.decode(912,856);
    assert(writes==!!which);
    assert(!!display.push==(which==1 || which==4));
    assert(!rc && allocated[0]==2 && allocated[1]==(which==4?7:which==1?6:3) && returnedSlots==allocated[1]);
    assert(s.close() && !allocated[0] && !allocated[1]);
    motion.active.put(0);
}
}
static int testOutputs() {
    for(U i=0;i<5;i++) poolTest::check(i);
    return 0;
}
// Simulated display, including the first observed change after each new graph.
static int checkCrop(void*,int x,int y,int w,int h) {
    assert(!x && !y && w==(tile.get()?912:748) && h==(tile.get()?484:856)); return 0;
}
static int checkRect(void*,int x,int y,int w,int h) {
    assert(!x && !y && w==748 && h==(tile.get()?396:856)); return 0;
}
static int testRoutes() {
    using namespace layer;
    static shared::Area mapping;
    shared::area=&mapping;
    shared::clear();
    using Q=projection::Queue;
    static Byte copy[Q::Capacity];
    for(unsigned start:{0u,Q::Capacity-4u,Q::Capacity-20u}) {
        mapping.queue[1]=start;
        Q fast,slow;
        fast.attach(&mapping); slow.attach(&mapping);
        alignas(4) Byte nal[]={0,0,0,4,0x65,7,8,9};
        shared::configuration(shared::Whole);
        unsigned size=0;
        assert(shared::put(nal,sizeof nal));
        const U written=mapping.queue[1];
        mapping.queue[1]=start; fast.poll(1,true);
        assert(fast.next(copy,size)==Q::Wait);
        mapping.queue[1]=written; fast.poll(2,true); slow.poll(2);
        assert(fast.next(copy,size)==Q::Ready && size==8 && copy[3]==1 && copy[7]==9);
        assert(slow.next(copy,size)==Q::Wait);
        slow.poll(3); assert(slow.next(copy,size)==Q::Ready);
    }
    static Byte storage[928*864*3/2];
    Buffer cover={}; cover.data=storage; cover.length=cover.capacity=sizeof storage;
    motion.vw=912; motion.vh=856;
    storage[928]=25; storage[928*864]=99;
    assert(motion.publish(&cover,928,864,false,true));
    storage[928]=0; storage[928*864]=0;
    assert(motion.cover && !motion.frame.y && motion.pixels[912]==25 && motion.pixels[912*856]==99);
    assert(motion.ready.take()==Motion::Fresh);
    puts("OK independent freeze frame survives OMX slot reuse, Y and UV stride");
    puts("OK committed frame in first poll, unpublished, conservative reader and ring wrap");
    mock::install();
    mock::basicObj.methods[28]=(dtd::Obj)checkCrop;
    mock::basicObj.methods[31]=(dtd::Obj)checkRect;
    config.put(37);
    motion.vw=912; motion.vh=856; motion.takes.put(1);
    Route route={};
    for(U round=0;round<13;round++) {
        const bool small=(round&1)!=0;
        const U place=small?shared::Tile:shared::Whole;
        shared::configuration(place);
        const U tag=shared::tag();
        mock::primary=0x50001; mock::flags=0; tile.put(small);
        auto step=[&] { tick+=20; route.tick(tick,place,tag,true); dtd::poll(); };
        workerBusy.put(1);
        for(int i=0;i<10;i++) step();
        assert(!want.get());
        workerBusy.put(0);
        if(small) {
            mock::primary=1;
            for(int i=0;i<125;i++) step();
            assert(want.get() && !failed.get() && !dtd::qualified && !active.get() && modeNow==2);
            mock::primary=0x50001;
        }
        for(int i=0;i<5;i++) { step(); assert(!dtd::qualified); }
        step();
        assert(want.get() && dtd::qualified && !active.get() && !flipped.get());
        Buffer b={};
        b.data=(Byte*)&b; b.reserved[3]=privateData; b.length=b.capacity=1202688;
        assert(dtd::push(&b,928,864,tag));
        assert(dtd::ours() && area[0x3180/4]==(small?8:10) && area[0x3184/4]==(small?500:56));
        assert(!dtd::recycle(6,[](Buffer*)->U { return 0; }));
        if(round==12) {
            for(int i=0;i<40;i++) step();
            assert(failed.get() && route.blocked && !want.get() && !active.get());
        } else {
            mock::flags=1u<<19;
            step(); step();
            assert(flipped.get() && active.get());
            for(int i=0;i<50;i++) step();
            if(round==11) {
                nativeCount.put(nativeCount.get()+8); step();
                assert(route.blocked && !want.get());
            }
        }
        route.cancel(); dtd::poll();
        assert(!want.get() && !active.get() && !dtd::opened && modeNow==2 && !dtd::heldCount());
    }
    assert(hidden==13 && mock::enters==13 && mock::restores==13 && mock::leaves==13);
    puts("OK tile transitions, flip timeout and stalled renderer");
    return 0;
}
int main(int argc,char **argv) {
    if(argc>1 && !strcmp(argv[1],"omx6")) return testOutputs();
    if(argc>1 && !strcmp(argv[1],"routes")) return testRoutes();
    if(argc>1) return testWorker(argv[1]);
    dtd::Packet sample={};
    sample.serial=30000; // over seven minutes at 60 fps
    U start[2],end[2];
    assert(!dtd::time(&sample,start,end) && start[1]==1 && end[1]==1 && end[0]-start[0]==166667);
    mock::install();
    motion.vw=912; motion.vh=856; motion.takes.put(1);
    using namespace layer;
    auto reject=[] {
        failed.put(0); want.put(1); heartbeat.put(tick);
        dtd::poll();
        assert(failed.get() && !dtd::opened && !mock::enters);
    };
    modeNow=6; reject();
    modeNow=2; mock::secondary=4; reject();
    mock::secondary=0; mock::primary=0x54001; reject();
    mock::primary=0x50001; want.put(1); failed.put(0);
    dtd::poll(); tick+=25; mock::flags=1<<19; dtd::poll();
    assert(failed.get() && !dtd::opened && !mock::enters);
    puts("OK camera, busy outputs and unstable buffer rejected");
}
