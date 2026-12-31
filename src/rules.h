#pragma once
// The radio's firewall (Windows Filtering Platform), read for the report of the wireless test: every rule it has, the radio's own and ours.
// Only read. Nothing is added, changed or taken away, and the engine is opened without a session of our own.
// It is to tell who keeps a guest of the hotspot from the radio's inner address (places.h: "the inner one never does"): a rule of the
// radio's, which shows here, or the connectivity module, whose rules cannot be read from the radio.
// How the list is asked for: after `list` of CeFirewallManager by sls13n (https://github.com/sls13n/sensus-ihu), written for this radio's
// Windows CE 7. Not tried in a car yet. So a mark is written before the list and taken away after it, and a start that finds the mark
// of two lists that did not end leaves the firewall alone from then on.
// Addresses are told as a kind and their last number, as in traces.h. The names of rules are told: they are the programs' own words.
#include "traces.h"
#include "boot.h"
namespace rules {
using U=unsigned; using u8=unsigned char;
enum : U { Most=300, Page=16, Tries=2, Let=0x1002, Stop=0x1001 };
struct Guid { U a; unsigned short b,c; u8 d[8]; };
struct Value { U type; union { U u; const void *p; }; };          // 1 to 3: a number of 8, 16, 32 bits. 4: where 64 bits are. 0x100: where an address and its mask are. 0x102: where two values are, from and to
struct Condition { Guid field; U match; Value value; };          // match 0: equal
struct Filter { Guid key; const wchar_t *name,*text; U flags; const void *provider; U blobSize; const void *blob; Guid layer,sublayer; Value weight; U count; const Condition *conditions;
    U action; Guid callout; alignas(8) u8 context[16]; const void *reserved; unsigned long long id; Value effective; };
struct Sublayer { Guid key; const wchar_t *name,*text; U flags; const void *provider; U blobSize; const void *blob; unsigned short weight; };
#if __SIZEOF_POINTER__==4
static_assert(sizeof(Condition)==28 && sizeof(Filter)==152 && sizeof(Sublayer)==44,"as in fwpmtypes.h");
static_assert(__builtin_offsetof(Filter,layer)==40 && __builtin_offsetof(Filter,count)==80 && __builtin_offsetof(Filter,action)==88 && __builtin_offsetof(Filter,id)==136 && __builtin_offsetof(Sublayer,weight)==40,"as in fwpmtypes.h");
#endif
// The first number of what a rule is about. The layers and the first three fields are those of wall.h, which the radio takes. The last three
// fields are written from memory of fwpmu.h and were not seen on a radio, so the number is told beside every name.
enum : U { OwnAddress=0xd9ee00de, FarAddress=0xb235ae9a };
struct Known { U a; const wchar_t *name; };
static const Known layers[]={{0xe1cd9fe7,L"in"},{0xc38d57d1,L"out"},{0xa3b42c97,L"in, IPv6"},{0x4a72393b,L"out, IPv6"}};
static const Known fields[]={{0x3971ef2b,L"protocol"},{0x0c1ba1af,L"own port"},{0xc35a604d,L"far port"},{OwnAddress,L"own address"},{FarAddress,L"far address"},{0x667fd755,L"card"}};
static struct {
    DWORD (*open)(const wchar_t*,U,void*,const void*,HANDLE*),(*close)(HANDLE);
    DWORD (*begin)(HANDLE,const void*,HANDLE*),(*next)(HANDLE,HANDLE,U,const Filter *const**,U*),(*end)(HANDLE,HANDLE);
    void (*free)(void**);
    // Not needed for the list of rules
    DWORD (*beginLayers)(HANDLE,const void*,HANDLE*),(*nextLayers)(HANDLE,HANDLE,U,const Sublayer *const**,U*),(*endLayers)(HANDLE,HANDLE);
} api;
struct Text {
    wchar_t b[400]; U n;
    void add(const wchar_t *s) { while(*s && n<sizeof b/sizeof *b-1) b[n++]=*s++; b[n]=0; }
    void number(const wchar_t *how,U a,U c=0) { wchar_t t[64]; wsprintfW(t,how,a,c); add(t); }
    // What a program has called its rule: plain letters only, and not all of a long one
    void name(const wchar_t *s) { add(L"\""); for(U i=0;s && s[i] && i<48;i++) { const wchar_t one[2]={s[i]>=32 && s[i]<127 && s[i]!='%' ? s[i] : (wchar_t)'?',0}; add(one); } add(L"\""); }
    void known(const Known *all,U count,U a) { for(U i=0;i<count;i++) if(all[i].a==a) { add(all[i].name); add(L" "); } number(L"(%x)",a); }
};
static void address(Text &t,U a,U mask) { t.add(traces::kind(a)); if(a) t.number(L" .%u",a&255); if(mask!=~0u) t.number(L"/%u",traces::bits(mask)); }
static void value(Text &t,U field,const Value &v,bool inner=false) {
    const bool place=field==OwnAddress || field==FarAddress;
    if(!v.type) t.add(L"anything");
    else if(v.type<=3) { const U x=v.type==1 ? v.u&255 : v.type==2 ? v.u&0xffff : v.u; if(place) address(t,x,~0u); else t.number(L"%u",x); }
    else if(v.type==4 && v.p) { U w[2]; memcpy(w,v.p,8); t.number(L"%x:%x",w[1],w[0]); }
    else if(v.type==12 && v.p) { U size; memcpy(&size,v.p,4); t.number(L"%u bytes",size); }
    else if(v.type==0x100 && v.p) { U a[2]; memcpy(a,v.p,8); address(t,a[0],a[1]); }
    else if(v.type==0x102 && v.p && !inner) { Value r[2]; memcpy(r,v.p,sizeof r); value(t,field,r[0],true); t.add(L" to "); value(t,field,r[1],true); }
    else t.number(L"a value of kind %x",v.type);
}
static void filter(U number,const Filter &f) {
    static Text t; t.n=0;
    t.number(L"%u: ",number);
    if(f.action==Let) t.add(L"let"); else if(f.action==Stop) t.add(L"stop"); else t.number(L"other %x",f.action);
    t.add(L", layer "); t.known(layers,sizeof layers/sizeof *layers,f.layer.a);
    t.number(L", sublayer %x, flags %x, weight ",f.sublayer.a,f.flags); value(t,0,f.effective);
    t.add(L", "); t.name(f.name);
    const U count=f.conditions ? f.count : 0;
    for(U i=0;i<count && i<12;i++) {
        const Condition &c=f.conditions[i];
        t.add(L" | "); t.known(fields,sizeof fields/sizeof *fields,c.field.a);
        if(c.match) t.number(L" match %u",c.match);
        t.add(L" "); value(t,c.field.a,c.value);
    }
    if(count>12) t.number(L" | and %u more",count-12);
    ihu_log(L"[rules] %s",t.b);
}
static bool library() {
    HANDLE d=LoadLibraryW(L"fwpuclnt.dll");
    const struct { void *to; const wchar_t *name; } all[]={{&api.open,L"FwpmEngineOpen0"},{&api.close,L"FwpmEngineClose0"},{&api.begin,L"FwpmFilterCreateEnumHandle0"},{&api.next,L"FwpmFilterEnum0"},
        {&api.end,L"FwpmFilterDestroyEnumHandle0"},{&api.free,L"FwpmFreeMemory0"}};
    for(auto &a:all) { void *p=d ? (void*)GetProcAddressW(d,a.name) : 0; if(!p) { ihu_log(L"[rules] the radio has no %s: its firewall is not listed",a.name); return false; } memcpy(a.to,&p,sizeof p); }
    const struct { void *to; const wchar_t *name; } more[]={{&api.beginLayers,L"FwpmSubLayerCreateEnumHandle0"},{&api.nextLayers,L"FwpmSubLayerEnum0"},{&api.endLayers,L"FwpmSubLayerDestroyEnumHandle0"}};
    for(auto &a:more) { void *p=(void*)GetProcAddressW(d,a.name); memcpy(a.to,&p,sizeof p); if(!p) { api.beginLayers=0; break; } }
    return true;
}
// Which sublayer goes first: the one with the higher weight
static void sublayers(HANDLE engine) {
    HANDLE h=0; U total=0;
    if(!api.beginLayers || api.beginLayers(engine,0,&h)) { ihu_log(L"[rules] the sublayers are not told"); return; }
    for(;total<Most;) {
        const Sublayer *const *page=0; U got=0;
        if(api.nextLayers(engine,h,Page,&page,&got) || !got || !page) { if(page) api.free((void**)&page); break; }
        for(U i=0;i<got && total<Most;i++) if(page[i]) { static Text t; t.n=0; t.name(page[i]->name); ihu_log(L"[rules] sublayer %x: weight %u, flags %x, %s",page[i]->key.a,(U)page[i]->weight,page[i]->flags,t.b); ++total; }
        api.free((void**)&page);
    }
    api.endLayers(engine,h);
}
// How many rules were told; the radio's error, if it does not tell
static U list(U &error) {
    HANDLE engine=0,h=0; U total=0;
    error=0;
    if(!library()) { error=127; return 0; }
    error=api.open(0,10,0,0,&engine);
    if(error || !engine) { ihu_log(L"[rules] the firewall cannot be spoken to: %x",error); if(!error) error=1; return 0; }
    ihu_log(L"[rules] flags: 1 kept over a restart, 2 from the start of the radio, 8 a permit that no other rule takes back, 20 switched off");
    sublayers(engine);
    error=api.begin(engine,0,&h);
    if(error) ihu_log(L"[rules] the rules are not told: %x",error);
    else {
        for(;total<Most;) {
            const Filter *const *page=0; U got=0;
            error=api.next(engine,h,Page,&page,&got);
            if(error || !got || !page) { if(page) api.free((void**)&page); break; }
            for(U i=0;i<got && total<Most;i++) if(page[i]) filter(++total,*page[i]);
            api.free((void**)&page);
        }
        api.end(engine,h);
    }
    api.close(engine);
    ihu_log(L"[rules] %u rules, error %x (0 is good)%s",total,error,total>=Most ? L", and more that are not told" : L"");
    return total;
}
// On a thread of its own, once the receiver has its doors open: its rules are to be in the list. base: the app's folder
static DWORD run(void *base) {
    static wchar_t mark[340];
    wsprintfW(mark,L"%sdata\\firewall-list",(const wchar_t*)base);
    U before=0,error=0;
    if(!boot::there(mark,&before)) before=0;
    if(before>=Tries) { ihu_log(L"[rules] two lists of the firewall did not end: it is left alone"); return 0; }
    if(!boot::put(mark,before+1)) { ihu_log(L"[rules] no mark can be written: the firewall is not listed"); return 0; }
    list(error);
    DeleteFileW(mark);
    return 0;
}
}
