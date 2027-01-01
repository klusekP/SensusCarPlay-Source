// src/watch.h: the messages between the radio and the module are found in the radio's programs, each once; and what changes in its links.
// Two copies of the programs (Telematics, CommManager, from 0x10000 on) as arguments: only shows what is found in them.
#include <ihu/ihu.h>
#include "../src/watch.h"
#include <functional>
#include <fstream>
#include <iterator>
static std::string said; static std::vector<unsigned> shown; static std::vector<unsigned char> memory[2]; static std::function<void()> tick; static bool absent;
void ihu_log(const wchar_t *f,...) { va_list v; va_start(v,f); for(;*f;f++) { if(*f!='%') { said+=(char)*f; continue; } switch(*++f) { case 's': for(auto s=va_arg(v,const wchar_t*);*s;s++) said+=(char)*s; break; case 'u': said+=std::to_string(va_arg(v,unsigned)); break; case 'x': { char b[16]; snprintf(b,16,"%x",va_arg(v,unsigned)); said+=b; break; } default: abort(); } } va_end(v); said+='\n'; }
DWORD GetTickCount() { return 0; } void Sleep(DWORD) { if(tick) tick(); } DWORD GetLastError() { return 5; } HANDLE LoadLibraryW(const wchar_t*) { return (HANDLE)1; } BOOL CloseHandle(HANDLE) { return 1; }
static BOOL n_read(HANDLE h,const void *from,void *to,DWORD n,DWORD *got) { auto &m=memory[(size_t)h-1]; const size_t at=(size_t)from-0x10000; if(at+n>m.size()) return 0; memcpy(to,&m[at],n); *got=n; return 1; }
static HANDLE n_open(DWORD,BOOL,DWORD id) { return (HANDLE)(size_t)(id-6); } static HANDLE n_list(DWORD,DWORD) { return (HANDLE)9; } static BOOL n_shut(HANDLE) { return 1; }
struct Entry { DWORD size,usage,id,heap,module,threads,parent; int priority; DWORD flags; wchar_t exe[260]; }; static int row;
static BOOL n_entry(void *p) { static const wchar_t *const n[]={L"nk.exe",L"telematics.exe",L"CommManager.exe"}; if(absent || row>2) return 0; auto e=(Entry*)p; e->id=6+row; wcscpy(e->exe,n[row++]); return 1; }
static BOOL n_first(HANDLE,void *p) { row=0; return n_entry(p); } static BOOL n_next(HANDLE,void *p) { return n_entry(p); }
void *GetProcAddressW(HANDLE,const wchar_t *n) { const std::map<std::wstring,void*> f={{L"ReadProcessMemory",(void*)n_read},{L"OpenProcess",(void*)n_open},{L"CreateToolhelp32Snapshot",(void*)n_list},{L"CloseToolhelp32Snapshot",(void*)n_shut},{L"Process32First",(void*)n_first},{L"Process32Next",(void*)n_next}}; auto i=f.find(n); assert(i!=f.end()); return i->second; }
static void put(unsigned at,std::initializer_list<unsigned char> b) { std::copy(b.begin(),b.end(),memory[0].begin()+(at-0x10000)); }
static void word(unsigned at,unsigned v) { memcpy(&memory[1][at-0x10000],&v,4); }
int main(int c,char **v) {
    watch::say=[](unsigned what,unsigned more) { shown.push_back(what<<24|more); };
    int turn=0;
    if(c==3) {
        for(int i=0;i<2;i++) { std::ifstream f(v[1+i],std::ios::binary); memory[i].assign(std::istreambuf_iterator<char>(f),{}); }
        tick=[&]{ if(++turn>8) watch::over=1; }; watch::run(0); fputs(said.c_str(),stdout); return 0;
    }
    for(auto &m:memory) m.resize(0xa00000);
    put(0x900010,{0,0xa3,3,8,0,0,0,9,0xa3,8,2,0x51,2,4,0,0,0xc0});                                 // from before: not for the screen
    word(0x872630,0xe3bb4); word(0x872634,0x872480); const unsigned kinds[]={0xe45ac,0xe5064,0xe56cc,0xe59fc}; for(unsigned i=0;i<4;i++) { word(0x872640+4*i,0x872970+i*0x400); word(0x872970+i*0x400,kinds[i]); }
    word(0x872500,3); word(0x872504,0x872000); word(0x8725c0,3);
    tick=[&]{ switch(++turn) {
        case 5: put(0x901ff8,{0,0xa3,3,8,0,0,0,9,0xa3,8,2,0x52,2,2,0,0,0x40}); break;               // over the edge of a page
        case 10: put(0x903008,{0,0xa3,3,8,0,0,0,9,0xa3,8,0,0x52,2,4,0,0,0}); put(0x903040,{0,0xa4,4,0,0,0,0,9,0xa4,0,2,1,2,2,0,0,1}); put(0x903085,{0,0xa3,3,8,0,0,0,9,0xa3,8,2,0x59,2,2,0,0,1}); break;
        case 15: put(0x905000,{0,0xa3,3,0x10,0,0,0,9,0xa3,0x10,2,0x53,2,0xe0,0,0,8}); word(0x872500,1); word(0x872504,0x873000); word(0x8725c0,1); break;
        case 20: word(0x8725c0,0); break;
        case 30: watch::over=1; } };
    watch::run(0);
    assert((shown==std::vector<unsigned>{24u<<24,20u<<24|0x801,21u<<24|0x800,26u<<24,22u<<24|0x1008,27u<<24}));
    assert(said.find("radio +80: 3, now 1\n")!=said.npos && said.find("+84")==said.npos && said.find("message 308 number 251, kind 4, data c0 (from before)")!=said.npos && said.find("end, 4 messages")!=said.npos);
    shown.clear(); watch::over=0; absent=true; watch::program[0]=watch::program[1]=0; watch::run(0); assert(shown==std::vector<unsigned>{23u<<24});
    puts("OK");
}
