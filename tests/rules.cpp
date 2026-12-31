// src/rules.h against a pretended firewall: what the report gets, that nothing but reading is asked of the radio, that all that was
// handed out is given back, and that a list which did not end twice is not asked for again.
#include <ihu/ihu.h>
#include "../src/rules.h"
static std::string said; static std::map<std::wstring,std::string> disk;
void ihu_log(const wchar_t *f,...) {
    va_list v; va_start(v,f);
    for(;*f;f++) {
        if(*f!='%') { said+=(char)*f; continue; }
        switch(*++f) {
            case 's': for(auto s=va_arg(v,const wchar_t*);*s;s++) said+=(char)*s; break;
            case 'u': said+=std::to_string(va_arg(v,unsigned)); break;
            case 'd': said+=std::to_string(va_arg(v,int)); break;
            case 'x': { char b[16]; snprintf(b,16,"%x",va_arg(v,unsigned)); said+=b; break; }
        }
    }
    va_end(v); said+='\n';
}
DWORD GetTickCount() { return 0; } void Sleep(DWORD) {} DWORD GetLastError() { return 0; } BOOL CloseHandle(HANDLE) { return 1; }
HANDLE LoadLibraryW(const wchar_t*) { return (HANDLE)1; }
static bool readOnly;                                     // the disk takes no file
HANDLE CreateFileW(const wchar_t *n,DWORD,DWORD,void*,DWORD how,DWORD,HANDLE) {
    static std::wstring names[8]; static size_t next;
    if(how==CREATE_ALWAYS) { if(readOnly) return INVALID_HANDLE_VALUE; disk[n]=""; } else if(!disk.count(n)) return INVALID_HANDLE_VALUE;
    names[next%8]=n; return (HANDLE)&names[next++%8];
}
BOOL WriteFile(HANDLE h,const void *p,DWORD n,DWORD *done,void*) { disk[*(std::wstring*)h].append((const char*)p,n); *done=n; return 1; }
BOOL ReadFile(HANDLE,void*,DWORD,DWORD*,void*) { return 0; } BOOL FlushFileBuffers(HANDLE) { return 1; }
DWORD GetFileSize(HANDLE h,DWORD*) { return (DWORD)disk[*(std::wstring*)h].size(); } BOOL DeleteFileW(const wchar_t *n) { return (BOOL)disk.erase(n); }
int wsprintfW(wchar_t *to,const wchar_t *f,...) { std::wstring s(f); for(size_t i=0;(i=s.find(L"%s",i))!=s.npos;i+=3) s.replace(i,2,L"%ls"); va_list v; va_start(v,f); const int n=vswprintf(to,300,s.c_str(),v); va_end(v); return n; }

// ---- the firewall: its rules and sublayers, handed out in pages that have to be given back
using rules::Filter; using rules::Condition; using rules::Sublayer; using rules::Value;
static std::vector<Filter> all; static std::vector<Sublayer> layers_; static size_t at,layerAt;
static int engines,lists,pages; static unsigned openError,listError,missing; static bool noLayers;
static const std::wstring mark=L"\\q\\data\\firewall-list"; static bool markSeen;
static unsigned f_open(const wchar_t *server,unsigned how,void *who,const void *session,HANDLE *engine) { assert(!server && how==10 && !who && !session); if(openError) return openError; ++engines; *engine=(HANDLE)7; return 0; }
static unsigned f_close(HANDLE e) { assert(e==(HANDLE)7 && !lists && !pages); --engines; return 0; }
static unsigned f_begin(HANDLE e,const void *like,HANDLE *h) { assert(e==(HANDLE)7 && !like); if(listError) return listError; ++lists; at=0; *h=(HANDLE)8; return 0; }
static unsigned f_next(HANDLE e,HANDLE h,unsigned most,const Filter *const **page,unsigned *got) {
    assert(e==(HANDLE)7 && h==(HANDLE)8 && most==16);
    markSeen|=disk.count(mark) && disk[mark]=="1";
    const size_t n=std::min<size_t>(most,all.size()-at);
    auto list=new const Filter*[n+1];
    for(size_t i=0;i<n;i++) list[i]=&all[at+i];
    at+=n; *page=list; *got=(unsigned)n; ++pages;
    return 0;
}
static unsigned f_end(HANDLE e,HANDLE h) { assert(e==(HANDLE)7 && (h==(HANDLE)8 || h==(HANDLE)9)); --lists; return 0; }
static void f_free(void **p) { assert(p && *p); delete[] (const void**)*p; *p=0; --pages; }
static unsigned l_begin(HANDLE e,const void *like,HANDLE *h) { assert(e==(HANDLE)7 && !like); ++lists; layerAt=0; *h=(HANDLE)9; return 0; }
static unsigned l_next(HANDLE,HANDLE h,unsigned most,const Sublayer *const **page,unsigned *got) {
    assert(h==(HANDLE)9);
    const size_t n=std::min<size_t>(most,layers_.size()-layerAt);
    auto list=new const Sublayer*[n+1];
    for(size_t i=0;i<n;i++) list[i]=&layers_[layerAt+i];
    layerAt+=n; *page=list; *got=(unsigned)n; ++pages;
    return 0;
}
void *GetProcAddressW(HANDLE,const wchar_t *n) {
    // Nothing that adds, changes or deletes is asked for
    const std::map<std::wstring,void*> f={{L"FwpmEngineOpen0",(void*)f_open},{L"FwpmEngineClose0",(void*)f_close},{L"FwpmFilterCreateEnumHandle0",(void*)f_begin},{L"FwpmFilterEnum0",(void*)f_next},
        {L"FwpmFilterDestroyEnumHandle0",(void*)f_end},{L"FwpmFreeMemory0",(void*)f_free},{L"FwpmSubLayerCreateEnumHandle0",(void*)l_begin},{L"FwpmSubLayerEnum0",(void*)l_next},{L"FwpmSubLayerDestroyEnumHandle0",(void*)f_end},
        {L"GetIpForwardTable",0},{L"GetIpStatistics",0},{L"GetTcpStatistics",0},{L"GetAdaptersInfo",0},{L"GetTcpTable",0}};
    const auto i=f.find(n);
    assert(i!=f.end());
    if(missing==1 && i->second==(void*)f_next) return 0;
    if(noLayers && (i->second==(void*)l_begin || i->second==(void*)l_next)) return 0;
    return i->second;
}
static bool has(const char *what) { return said.find(what)!=said.npos; }
static unsigned count(const char *what) { unsigned n=0; for(size_t i=0;(i=said.find(what,i))!=said.npos;i++) n++; return n; }
static wchar_t base[]=L"\\q\\";
static void go() { said.clear(); rules::run(base); assert(!engines && !lists && !pages); }
int main() {
    // A rule of the radio's: nobody but the module comes in by card 5. Ours: the door of the receiver, a permit that is not taken back
    static const unsigned box[2]={198u<<24|18u<<16|32u<<8|1,~0u},guests[2]={192u<<24|168u<<16|55u<<8,0xffffff00u},high[2]={~0u,~0u},blob[2]={44,0};
    static const Value range[2]={{3,{6}},{3,{17}}};
    static Condition stock[3],ours[2],odd[14];
    stock[0].field.a=0x667fd755; stock[0].value.type=3; stock[0].value.u=5;
    stock[1].field.a=0xb235ae9a; stock[1].match=10; stock[1].value.type=0x100; stock[1].value.p=box;
    stock[2].field.a=0xd9ee00de; stock[2].value.type=3; stock[2].value.u=198u<<24|18u<<16|48u<<8|17;
    ours[0].field.a=0x3971ef2b; ours[0].value.type=1; ours[0].value.u=0xffffff06;       // only the lowest byte counts
    ours[1].field.a=0x0c1ba1af; ours[1].value.type=2; ours[1].value.u=52100;
    odd[0].field.a=0x12345678; odd[0].value.type=12; odd[0].value.p=blob;
    odd[1].field.a=0x3971ef2b; odd[1].match=5; odd[1].value.type=0x102; odd[1].value.p=range;
    odd[2].field.a=0xb235ae9a; odd[2].value.type=0x100; odd[2].value.p=guests;
    odd[3].field.a=0xc35a604d; odd[3].value.type=13; odd[3].value.p=blob;
    Filter a={}; a.name=L"IHU inner"; a.flags=1; a.layer.a=0xe1cd9fe7; a.sublayer.a=0xaaaa0001; a.count=3; a.conditions=stock; a.action=0x1001; a.effective.type=4; a.effective.p=high;
    Filter b={}; b.name=L"SensusCarPlay"; b.flags=8; b.layer.a=0xe1cd9fe7; b.sublayer.a=0x3b0e8d52; b.count=2; b.conditions=ours; b.action=0x1002; b.effective.type=1; b.effective.u=15;
    Filter c={}; c.name=0; c.layer.a=0x0badf00d; c.sublayer.a=1; c.count=14; c.conditions=odd; c.action=0x5003;
    Filter d={}; d.name=L"100% \x4e2d and a name that goes on and on and on and on and on, longer than is told"; d.layer.a=0xc38d57d1; d.count=3; d.conditions=0; d.action=0x1002;
    all={a,b,c,d};
    Sublayer one={}; one.key.a=0xaaaa0001; one.name=L"Stock"; one.weight=0x8000; Sublayer two={}; two.key.a=0x3b0e8d52; two.name=L"SensusCarPlay"; two.weight=0xffff;
    layers_={one,two};

    go();
    assert(has("[rules] sublayer aaaa0001: weight 32768, flags 0, \"Stock\"\n") && has("[rules] sublayer 3b0e8d52: weight 65535, flags 0, \"SensusCarPlay\"\n"));
    assert(has("[rules] 1: stop, layer in (e1cd9fe7), sublayer aaaa0001, flags 1, weight ffffffff:ffffffff, \"IHU inner\" | card (667fd755) 5 | far address (b235ae9a) match 10 inside the car .1 | own address (d9ee00de) inside the car .17\n"));
    assert(has("[rules] 2: let, layer in (e1cd9fe7), sublayer 3b0e8d52, flags 8, weight 15, \"SensusCarPlay\" | protocol (3971ef2b) 6 | own port (c1ba1af) 52100\n"));
    // What is not known is told as it is: the number of a layer or a field, the kind of a value, how much there is of it
    assert(has("[rules] 3: other 5003, layer (badf00d), sublayer 1, flags 0, weight anything, \"\" | (12345678) 44 bytes | protocol (3971ef2b) match 5 6 to 17 | far address (b235ae9a) hotspot .0/24 | far port (c35a604d) a value of kind d | "));
    assert(has(" | and 2 more\n"));
    assert(has("[rules] 4: let, layer out (c38d57d1), sublayer 0, flags 0, weight anything, \"100? ? and a name that goes on and on and on and\"\n"));
    assert(has("[rules] 4 rules, error 0 (0 is good)\n") && !has("198.18") && !has("192.168") && disk.empty());
    for(size_t i=0;i<said.size();) { const size_t end=said.find('\n',i); assert(end-i<480); i=end+1; }      // a line of the report has room for 500

    // More rules than a page, and more than are told
    all.assign(37,b); go(); assert(count(": let, ")==37 && has("[rules] 37 rules, error 0 (0 is good)\n"));
    all.assign(rules::Most+5,b); go(); assert(count(": let, ")==rules::Most && has(", and more that are not told\n") && disk.empty());
    all.clear(); go(); assert(has("[rules] 0 rules, error 0 (0 is good)\n"));
    all={a,b};

    // A radio that does not tell: said, and nothing else is asked of it
    noLayers=true; go(); assert(has("the sublayers are not told") && has("[rules] 2 rules,")); noLayers=false;
    missing=1; go(); assert(has("the radio has no FwpmFilterEnum0: its firewall is not listed") && !has(": stop,") && disk.empty()); missing=0;
    openError=5; go(); assert(has("the firewall cannot be spoken to: 5") && !has(": stop,") && disk.empty()); openError=0;
    listError=0x80320001; go(); assert(has("the rules are not told: 80320001") && has("[rules] 0 rules, error 80320001") && disk.empty()); listError=0;

    // The mark: there while the list is made, gone after it. One list that did not end is tried again, two are not
    disk[mark]="1"; go(); assert(has("[rules] 2 rules,") && disk.empty());
    disk[mark]="11"; go(); assert(has("two lists of the firewall did not end: it is left alone") && !has("rules,") && disk[mark]=="11"); disk.clear();
    readOnly=true; go(); assert(has("no mark can be written: the firewall is not listed") && !has("rules,")); readOnly=false;
    all={a,b}; markSeen=false; go(); assert(markSeen && disk.empty());                   // it was there while the radio was asked
    puts("ok");
    return 0;
}
