#pragma once
// IHU 3.2. A local DirectShow output pin, a bounded sample pool and the stock renderer.
// Source of the format and the method order: DecoderFilterH264, NEventWatcher
// and DTDVideoRenderer. See also the independent 3.0 graph in CarPlay-Core.
namespace hw { namespace dtd {
struct Id { U a,b,c,d; };
static constexpr Id ds(U low) { return {0x56a86800+low,0x11ce0ad4,0x20003ab0,0x70a70baf}; }
static constexpr Id video(U code) { return {code,0x100000,0xaa000080,0x719b3800}; }
static constexpr Id unknown={0,0,0xc0,0x46000000},renderer={0xff979ef3,0x41b6921d,0xb1468bb0,0x7cc398bb},
    graphClass={0xe436ebb3,0x11ce524f,0x2000539f,0x70a70baf},baseFilter=ds(0x95),graphInterface=ds(0xa9),
    videoInfo2={0xf72a76a0,0x11d0eb0a,0xe4ac,0xba16ccc0};
static bool equal(Id x,Id y) { return x.a==y.a && x.b==y.b && x.c==y.c && x.d==y.d; }
struct Info {
    U source[4],target[4],rate,error,duration[2],interlace,protect,aspect[2],control,unused;
    U size,w,h,format,compression,bytes,reserved[4];
};
struct Type { Id major,sub; U fixed,temporal,bytes; Id format; void *owner; U count; Info *info; };
static_assert(sizeof(Info)==112 && (sizeof(void*)!=4 || sizeof(Type)==72),"CE media layout");
static Type type;
static Info info;
// Immutable on the worker from preflight to Hide. One top row is
// reserved because the video scaler requires an even output height.
static bool smallPlane;
static U left() { return smallPlane?8:10; }
static U top() { return smallPlane?500:56; }
static U high() { return smallPlane?396:856; }
static void format(U pitch,U rows) {
    info={};
    info.size=40; info.format=1|(12<<16); info.compression=0x3158324e;
    info.source[2]=info.w=pitch; info.source[3]=info.h=rows;
    info.target[2]=smallPlane?912:748; info.target[3]=smallPlane?484:856;
    info.duration[0]=166667; info.bytes=pitch*rows*3/2;
    type={video(0x73646976),video(0x5832564e),0,1,info.bytes,videoInfo2,nullptr,112,&info};
}
using Obj=void*;
template<class... A> static int call(Obj self,U index,A... args) {
    auto fn=(int(*)(Obj,A...))(*(Obj**)self)[index];
    return fn(self,args...);
}
static void release(Obj &p) { if(p) { call(p,2); p=nullptr; } }
static int query(Obj obj,Id iid,Obj &out) { return call(obj,0,&iid,&out); }
static Obj graph,filter,input,memory,basic,window;
static void *(*alloc)(U);
static void (*uninit)();
static bool initialized,running,connected;
static Obj pinTable[18],sampleTable[19];
static struct Pin { Obj *vt; } pin;
// Only the DTD thread writes the sample descriptor.
// After Receive, the renderer may still use the descriptor AND the pixels.
// The original reference belongs to this pool for the entire graph lifetime.
struct Packet { Obj *vt; Counter refs; U address,serial; Buffer *buffer; };
static Packet packets[32]; // at most one sample per OMX output buffer
static int add(Packet *s) { return __atomic_add_fetch(&s->refs.value,1u,__ATOMIC_ACQ_REL); }
static int drop(Packet *s) { return __atomic_sub_fetch(&s->refs.value,1u,__ATOMIC_ACQ_REL); }
static int identify(Obj self,const Id *iid,Obj *result) {
    if(!iid || !result) return 0x80004003;
    *result=nullptr;
    if(!equal(*iid,unknown) && !equal(*iid,ds(self==&pin?0x91:0x9a))) return 0x80004002;
    if(self!=&pin) add((Packet*)self);
    *result=self;
    return 0;
}
static int one(Obj) { return 1; }
static int zero(Obj) { return 0; }
static int no(Obj) { return 0x80004001; }
static int direction(Obj,U *out) { *out=1; return 0; }
static int peer(Obj,Obj *out) {
    *out=input;
    if(!input) return 0x80040209;
    call(input,1); return 0;
}
static int media(Obj,Type *out) {
    *out=type;
    out->info=(Info*)alloc(sizeof info);
    if(!out->info) return 0x8007000e;
    *out->info=info; return 0;
}
static int pinInfo(Obj,U *p) { memset(p,0,264); p[1]=1; p[2]='Y'; return 0; }
static int pinId(Obj,U **p) { *p=(U*)alloc(4); if(!*p) return 0x8007000e; **p='Y'; return 0; }
static int accept(Obj,Type *t) { return !t || !equal(type.sub,t->sub) || !equal(type.major,t->major); }
static int pointer(Packet *p,U **out) { *out=&p->address; return 0; }
static int bytes(Obj) { return 4; }
static int time(Packet *p,U *start,U *end) {
    // 100 ns units. At 60 fps a 32-bit timestamp wraps after seven minutes.
    const unsigned long long t=(unsigned long long)p->serial*166667;
    if(start) { start[0]=(U)t; start[1]=(U)(t>>32); }
    if(end) { end[0]=(U)(t+166667); end[1]=(U)((t+166667)>>32); }
    return 0;
}
static int sameType(Obj,Obj *out) { if(out) *out=nullptr; return 1; }
static int first(Packet *s) { return s->serial!=0; }
static void tables() {
    Obj output[]={ (Obj)identify,(Obj)one,(Obj)one,(Obj)no,(Obj)no,(Obj)zero,(Obj)peer,(Obj)media,
        (Obj)pinInfo,(Obj)direction,(Obj)pinId,(Obj)accept,(Obj)no,(Obj)no,(Obj)zero,(Obj)zero,(Obj)zero,(Obj)zero };
    Obj sample[]={ (Obj)identify,(Obj)add,(Obj)drop,(Obj)pointer,(Obj)bytes,(Obj)time,(Obj)zero,
        (Obj)zero,(Obj)zero,(Obj)one,(Obj)zero,(Obj)bytes,(Obj)zero,(Obj)sameType,(Obj)zero,
        (Obj)first,(Obj)zero,(Obj)time,(Obj)zero };
    memcpy(pinTable,output,sizeof output); pin.vt=pinTable;
    memcpy(sampleTable,sample,sizeof sample);
    for(auto &p:packets) { p.vt=sampleTable; p.refs.put(1); p.buffer=nullptr; }
}
static bool error(const wchar_t *stage,int rc=-1) {
    ihu_log(L"[video] DTD failed stage=%s hr=%x",stage,(U)rc); return false;
}
static bool connect(U pitch,U rows) {
    static HANDLE ole=LoadLibraryW(L"ole32.dll");
    if(!ole) return error(L"ole32");
    auto init=(int(*)(void*,U))GetProcAddressW(ole,L"CoInitializeEx");
    auto create=(int(*)(const Id*,void*,U,const Id*,Obj*))GetProcAddressW(ole,L"CoCreateInstance");
    alloc=(void*(*)(U))GetProcAddressW(ole,L"CoTaskMemAlloc");
    uninit=(void(*)())GetProcAddressW(ole,L"CoUninitialize");
    if(!init || !create || !alloc || !uninit) return error(L"COM");
    int rc=init(nullptr,0);
    if(rc<0) return error(L"initialize",rc);
    initialized=true;
    tables(); format(pitch,rows);
#define CHECK_DTD(label,x) do { rc=(x); if(rc<0) return error(L##label,rc); } while(0)
    CHECK_DTD("graph",create(&graphClass,nullptr,1,&graphInterface,&graph));
    if(!graph) return error(L"null graph");
    rc=create(&renderer,nullptr,1,&baseFilter,&filter);
    if(rc<0 || !filter) {
        static HANDLE lib=LoadLibraryW(L"\\Windows\\DTDVideoRenderer.dll");
        auto get=lib?(int(*)(const Id*,const Id*,Obj*))GetProcAddressW(lib,L"DllGetClassObject"):nullptr;
        if(!get) return error(L"renderer",rc);
        const Id factoryId={1,0,0xc0,0x46000000};
        Obj factory=nullptr;
        CHECK_DTD("factory",get(&renderer,&factoryId,&factory));
        if(!factory) return error(L"empty factory");
        rc=call(factory,3,(Obj)nullptr,&baseFilter,&filter);
        release(factory);
        if(rc<0 || !filter) return error(L"create renderer",rc);
    }
    CHECK_DTD("add",call(graph,3,filter,L"Sensus DTD"));
    Obj pins=nullptr;
    CHECK_DTD("pins",call(filter,10,&pins));
    if(!pins) return error(L"empty pins");
    U count=0,way=9;
    rc=call(pins,3,1u,&input,&count);
    release(pins);
    if(rc || !input || call(input,9,&way) || way) return error(L"input",rc);
    CHECK_DTD("mem",query(input,ds(0x9d),memory));
    if(!memory) return error(L"empty mem");
    CHECK_DTD("NV2X",call(input,4,&pin,&type));
    connected=true;
    CHECK_DTD("video",query(filter,ds(0xb5),basic));
    CHECK_DTD("window",query(filter,ds(0xb4),window));
    if(!basic || !window) return error(L"interfaces");
    CHECK_DTD("crop",call(basic,28,0,0,smallPlane?912:748,smallPlane?484:856));
    CHECK_DTD("rect",call(basic,31,0,0,748,high()));
    CHECK_DTD("reset",call(window,9,0));
    CHECK_DTD("enable",call(window,9,5));
    running=true;
    CHECK_DTD("pause",call(filter,5));
    CHECK_DTD("run",call(filter,6,0u,0u,0u));
#undef CHECK_DTD
    return true;
}
static void disconnect() {
    if(running) { call(window,9,4); call(filter,4); running=false; }
    if(connected) { call(input,5); connected=false; }
    release(basic); release(window); release(memory); release(input);
    if(graph && filter) call(graph,4,filter);
    release(filter); release(graph);
    if(initialized) { uninit(); initialized=false; }
}
} }
