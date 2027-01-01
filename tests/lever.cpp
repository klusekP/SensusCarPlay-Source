// src/lever.h against a pretended radio: what it changes, that all of it is put back, and that a car of another kind is left alone.
#include <ihu/ihu.h>
#include "../src/lever.h"
#include "../src/steps.h"
#define TEST
#include "../src/questions.h"
#undef TEST
#include <algorithm>
#include <functional>
static std::string said; static unsigned clock_; static std::function<void()> tick; static std::map<std::wstring,std::string> disk;
void ihu_log(const wchar_t *f,...) { va_list v; va_start(v,f); for(;*f;f++) { if(*f!='%') { said+=(char)*f; continue; } switch(*++f) { case 's': for(auto s=va_arg(v,const wchar_t*);*s;s++) said+=(char)*s; break; case 'u': said+=std::to_string(va_arg(v,unsigned)); break; case 'd': said+=std::to_string(va_arg(v,int)); break; case 'x': { char b[16]; snprintf(b,16,"%x",va_arg(v,unsigned)); said+=b; break; } default: abort(); } } va_end(v); said+='\n'; }
DWORD GetTickCount() { return clock_; } void Sleep(DWORD ms) { clock_+=ms; if(tick) tick(); } DWORD GetLastError() { return 0; }
HANDLE LoadLibraryW(const wchar_t*) { return (HANDLE)1; } BOOL CloseHandle(HANDLE) { return 1; }
HANDLE CreateFileW(const wchar_t *n,DWORD,DWORD,void*,DWORD how,DWORD,HANDLE) { if(how==CREATE_ALWAYS) disk[n]=""; else if(!disk.count(n)) return INVALID_HANDLE_VALUE; return (HANDLE)3; } BOOL DeleteFileW(const wchar_t *n) { return (BOOL)disk.erase(n); }
BOOL ReadFile(HANDLE,void *p,DWORD,DWORD *n,void*) { const std::string &s=disk[L"\\q\\data\\internet-source"]; *n=s.empty() ? 0 : 1; if(*n) *(char*)p=s[0]; return 1; } BOOL WriteFile(HANDLE,const void *p,DWORD n,DWORD*,void*) { disk[L"\\q\\data\\internet-source"]=std::string((const char*)p,n); return 1; } BOOL FlushFileBuffers(HANDLE) { return 1; } DWORD GetFileSize(HANDLE,DWORD*) { return 0; }
int wsprintfW(wchar_t *to,const wchar_t *f,...) { std::wstring s(f); for(size_t i=0;(i=s.find(L"%s",i))!=s.npos;i+=3) s.replace(i,2,L"%ls"); va_list v; va_start(v,f); const int n=vswprintf(to,300,s.c_str(),v); va_end(v); return n; }
// The radio: its routes, addresses and the source of the internet
using lever::Row; static std::vector<Row> table; static unsigned source_=2,refused,noAddress,wantCost=21; static std::vector<std::pair<unsigned,std::string>> addresses; static std::string first="198.18.34.1"; static unsigned good; static int asks; static unsigned toldOn; static int claims; static bool deaf; static std::vector<unsigned> shown;
static unsigned net(unsigned a,unsigned b,unsigned c,unsigned d) { return a|b<<8|c<<16|d<<24; }
static Row usual() { Row r={}; r.by=net(198,18,48,17); r.card=5; r.type=4; r.cost[0]=21; return r; }
static unsigned n_routes(void *to,unsigned *size,int) { assert(*size>=4+table.size()*56); unsigned n=(unsigned)table.size(); memcpy(to,&n,4); memcpy((char*)to+4,table.data(),n*56); return 0; }
static unsigned n_add(const Row *r) { if(r->cost[0]<wantCost) return 160; assert(r->card==5 && r->to==net(192,168,55,0) && r->mask==net(255,255,255,0) && r->type==4 && r->from==3); table.push_back(*r); return 0; }
static unsigned n_drop(const Row *r) { for(size_t i=0;i<table.size();i++) if(!memcmp(&table[i],r,sizeof *r)) { table.erase(table.begin()+(long)i); return 0; } return 87; }
static unsigned n_address(unsigned ip,unsigned mask,unsigned card,unsigned *one,unsigned*) { assert(ip==net(10,77,55,1) && card==5); if(noAddress) return 50; if(mask==~0u && refused) return 87; *one=77; addresses.push_back({77,"10.77.55.1"}); return 0; }
static unsigned n_unaddress(unsigned c) { for(size_t i=0;i<addresses.size();i++) if(addresses[i].first==c) { addresses.erase(addresses.begin()+(long)i); return 0; } return 87; }
static unsigned n_cards(void *to,unsigned*) { auto *b=(unsigned char*)to; memset(b,0,0x600); unsigned card=5; memcpy(b+0x19c,&card,4); strcpy((char*)b+0x1b0,first.c_str()); unsigned char *more=b+0x400; if(addresses.size()) { memcpy(b+0x1ac,&more,4); } if(addresses.size()) { strcpy((char*)more+4,addresses[0].second.c_str()); memcpy(more+0x24,&addresses[0].first,4); } return 0; }
static unsigned n_links(void *to,unsigned*,int) { memset(to,0,4); return 0; } static unsigned n_none(void*) { return 1; }
static HANDLE e_open() { return (HANDLE)8; } static BOOL e_close(HANDLE) { return 1; } static DWORD e_echo(HANDLE,DWORD to,const void*,WORD,const void*,void*,DWORD,DWORD) { assert(to==net(192,168,55,1)); for(auto &r:table) if(r.to==net(192,168,55,0) && r.by==good) return 1; return 0; }
static void *i_get() { return (void*)1; } static void i_make(void*) {} static int i_ask(const void*,int c,unsigned,unsigned,unsigned kind,unsigned n,const unsigned char *d) { assert(c==0x30f && kind==2 && n==4); ++asks; source_=d[0]; if(source_==3) table.erase(std::remove_if(table.begin(),table.end(),[](const Row &r){ return !r.to; }),table.end()); else if(!deaf && source_==2) table.push_back(usual()); return 0; }
static int cancels_; static int i_cancel() { assert(source_==3); ++cancels_; return 0; }
static int i_tell(const void*,int c,unsigned a,unsigned b,unsigned kind,unsigned n,const unsigned char *d) { assert(c==0x67 && !a && !b && kind==5 && n==4 && d[0]<2 && !d[1] && !d[2] && !d[3]); if(d[0]) assert(source_==3); ++claims; toldOn=d[0]; return 0; }
void *GetProcAddressW(HANDLE,const wchar_t *n) { const std::map<std::wstring,void*> f={{L"CreateIpForwardEntry",(void*)n_add},{L"DeleteIpForwardEntry",(void*)n_drop},{L"AddIPAddress",(void*)n_address},{L"DeleteIPAddress",(void*)n_unaddress},{L"IcmpCreateFile",(void*)e_open},{L"IcmpSendEcho",(void*)e_echo},{L"IcmpCloseHandle",(void*)e_close},
    {L"GetIpForwardTable",(void*)n_routes},{L"GetIpStatistics",(void*)n_none},{L"GetTcpStatistics",(void*)n_none},{L"GetAdaptersInfo",(void*)n_cards},{L"GetTcpTable",(void*)n_links},{L"?GetInstance@IPI_ExternalInterface@@KAPAV1@XZ",(void*)i_get},{L"??_FIPI_ExternalInterface@@QAAXXZ",(void*)i_make},{L"?RequestTelematicsCommand@IPI_Unknown@@SA?AW4IPI_RESULT@@ABVNString@@HKKKKPAE@Z",(void*)i_ask},{L"?RequestCancelDataProfileConnect@IPI_BT@@SA?AW4IPI_RESULT@@XZ",(void*)i_cancel},{L"?NotifyTelematicsCommand@IPI_Unknown@@SA?AW4IPI_RESULT@@ABVNString@@HKKKKPAE@Z",(void*)i_tell},{L"?IPI_APLNAME_TELEMATICS@@3VNString@@B",(void*)2}}; auto i=f.find(n); assert(i!=f.end()); return i->second; }
static wchar_t base[]=L"\\q\\"; static bool blueToo;
static void fresh() { using namespace lever; settled=alone=false; state=over=0; context=0; routed=switched=direct=false; said.clear(); disk.clear(); addresses.clear(); table={usual()}; source_=2; asks=0; claims=0; toldOn=0; lever::go=1; lever::waiting=false; lever::claimed=false; lever::opened=0; lever::confirmed=1; lever::moved=lever::anew=false; lever::refusedAt=0; first="198.18.34.1"; refused=noAddress=0; wantCost=21; good=net(198,18,32,1); places::extra[0]=0; }
static void clean() { assert(!toldOn); assert(source_==2 && addresses.empty() && table.size()==1 && !table[0].to && disk.empty() && !places::extra[0]); }
int main() {
    const unsigned box=net(198,18,32,1),out=net(198,18,48,17); static std::vector<unsigned> by; unsigned began=0;
    auto go=[&](unsigned ms) { began=clock_; by.clear(); tick=[&,ms]{ for(auto &r:table) if(r.to && (by.empty() || by.back()!=r.by)) by.push_back(r.by); if(lever::state==lever::Set && !lever::over) { assert(blueToo ? source_==2 && disk.empty() : (source_==3 || (source_==1 && !lever::confirmed)) && disk.size()==1); assert(addresses.size()==1); places::look(); assert(places::way==1 && !strcmp(places::ours[0],"10.77.55.1") && places::count==2); const std::string was=first; first="10.77.55.1"; places::look(); assert(places::way==1 && places::count==1); first=was; } if(clock_-began>ms) lever::over=1; }; lever::run(base); tick=nullptr; };
    fresh(); go(200000); clean(); assert(by==std::vector<unsigned>{box} && asks==2 && claims==4);                 // somebody has come: it stays
    fresh(); good=out; go(9000); clean(); assert(by==std::vector<unsigned>{out});      // the hotspot answers the other way only
    fresh(); refused=1; wantCost=277; go(9000); clean(); assert(by.size()==1);                                        // a narrower mask, a higher cost
    fresh(); noAddress=1; go(9000); clean(); assert(lever::state==lever::Not && by.empty() && asks==2 && claims==2 && !toldOn);
    fresh(); table[0].by=net(192,168,1,1); go(9000); clean(); assert(lever::state==lever::Not && !asks);               // another kind of car
    fresh(); first="10.0.0.5"; go(9000); clean(); assert(lever::state==lever::Not && !asks);
    fresh(); { Row r=usual(); r.to=net(192,168,55,0); r.mask=net(255,255,255,240); table.push_back(r); } go(9000); assert(lever::state==lever::Not && !asks && table.size()==2);
    // No SIM and no way to the internet, but the car's source is the SIM: only the hotspot is needed. At the end no route comes back
    fresh(); table.clear(); lever::bySim=true; go(20000); clean(); assert(asks==2 && !lever::direct && by==std::vector<unsigned>{box}); lever::bySim=false;
    // The driver has switched the car's internet off: the source is switched all the same, in each round, and it is off again at the end. Also after a test cut short
    { auto none=[]{ assert(source_==1 && !toldOn && addresses.empty() && table.empty() && disk.empty() && !places::extra[0]); };
      fresh(); table.clear(); source_=1; lever::off=true; go(20000); none(); assert(asks==3 && !lever::direct && by==std::vector<unsigned>{box});
      fresh(); table.clear(); source_=1; lever::off=true; { const unsigned b=clock_; bool twice=false; tick=[&]{ const unsigned t=clock_-b; lever::off=false; if(t>20000 && !twice) { twice=true; assert(source_==3); lever::anew=true; } if(lever::waiting) lever::go=lever::confirmed=1; if(t>50000 && !lever::over) { assert(source_==3 && !lever::direct && lever::state==lever::Set); lever::over=1; } }; lever::run(base); tick=nullptr; none(); assert(twice && asks==6); }
      fresh(); table.clear(); disk[L"\\q\\data\\internet-source"]="1"; source_=3; source::repair(base); none(); assert(source::home==source::SIM); lever::off=false; }
    // The car has its internet over Bluetooth already, or none yet: its source is not touched and the module is told nothing
    blueToo=true;
    { Row pan=usual(); pan.by=net(172,20,10,1); pan.card=7; Row own=usual(); own.to=net(192,168,55,0); own.mask=net(255,255,255,240);
      fresh(); table={pan,own}; go(9000); assert(!asks && !claims && lever::direct && by.back()==box && table.size()==2 && addresses.empty() && !places::extra[0] && disk.empty());
      fresh(); table.clear(); go(15000); assert(!asks && !claims && by==std::vector<unsigned>{box} && table.empty() && addresses.empty()); 
      fresh(); table={pan}; first="10.0.0.5"; go(9000); assert(lever::state==lever::Not && !asks && table.size()==1); }
    blueToo=false;
    fresh(); lever::opened=1; go(9000); clean(); assert(claims==2);                                                    // the way is open: told once, and taken back
    cancels_=0; fresh(); go(30000); clean(); assert(cancels_>40 && cancels_<=81);                                     // the car does not get to ask the phone: twelve seconds, not longer
    // The module does not take the switch: told again, three times at most, and not once it has taken it
    fresh(); lever::confirmed=0; go(60000); clean(); assert(asks==6 && lever::moved); fresh(); { const unsigned b=clock_; tick=[&]{ lever::confirmed=clock_-b<5000; if(clock_-b>60000) lever::over=1; }; lever::run(base); tick=nullptr; clean(); assert(asks==2); } fresh(); lever::confirmed=0; go(12000); clean(); assert(asks==3);
    // It says no: told again soon, and not each time it is seen
    fresh(); lever::confirmed=0; { const unsigned b=clock_; tick=[&]{ if(clock_-b>4000 && !lever::refusedAt) lever::refusedAt=clock_; if(asks==2 && !lever::confirmed) { assert(clock_-b<7500); lever::confirmed=1; } if(clock_-b>40000) lever::over=1; }; lever::run(base); tick=nullptr; clean(); assert(asks==3); }
    // The phone has not come: all is put back, made once more when it is told so, and put back at the end
    fresh(); { const unsigned b=clock_; bool again=false,waits=false; tick=[&]{ const unsigned t=clock_-b; if(t>20000 && !again) { again=true; assert(lever::state==lever::Set && source_==3); lever::anew=true; } if(again && lever::waiting && !lever::go) { clean(); if(t>60000) { waits=true; lever::confirmed=1; lever::go=1; } } if(t>90000 && !lever::over) { assert(lever::state==lever::Set && source_==3 && addresses.size()==1); lever::over=1; } }; lever::run(base); tick=nullptr; assert(waits && !lever::anew); clean(); assert(asks==4); }
    // It waits for the phone, and nothing is changed until then
    fresh(); lever::go=0; { const unsigned b=clock_; tick=[&]{ if(!lever::go) assert(source_==2 && !asks && !claims && addresses.empty() && table.size()==1); if(clock_-b>20000) { assert(lever::waiting || lever::go); lever::go=1; } if(clock_-b>30000) lever::over=1; }; lever::run(base); tick=nullptr; assert(asks==2); clean(); }
    fresh(); lever::go=0; { tick=[&]{ lever::over=1; }; lever::run(base); tick=nullptr; assert(!asks); clean(); }
    fresh(); go(0); clean();                                                                                          // stopped at once
    fresh(); addresses.push_back({9,"10.77.55.1"}); disk[L"\\q\\data\\internet-source"]=""; toldOn=1; source_=3; table.clear(); lever::repair(); source::repair(base); clean();        // cut short last time
    lever::say=[](unsigned what,unsigned more) { shown.push_back(what<<8|more); };
    fresh(); go(9000); clean(); assert((shown==std::vector<unsigned>{5<<8|1,10<<8|1,30<<8|1,6<<8,7<<8|1,10<<8|1,10<<8|1,11<<8|1,13<<8,14<<8|1}));     // the lines of the screen
    // The radio says yes and does nothing: asked three times, and the mark stays for the next start
    fresh(); shown.clear(); deaf=true; go(9000); assert(!toldOn && asks==4 && disk.size()==1 && shown.back()==14<<8 && addresses.empty() && table.empty()); deaf=false;
    // The order of the wireless test (src/steps.h)
    { unsigned t=5000; volatile unsigned done=1,again=0; std::vector<unsigned> news; bool line=false; unsigned toldAt=0,devices=1; int online=0; bool waiting=false;
      auto on=[&](unsigned ms) { for(unsigned i=0;i<ms;i+=250) { t+=250; if(unsigned n=steps::step(t,waiting,online,again,devices,line,toldAt,done)) news.push_back(n); } };
      auto fresh=[&](int o) { steps::begin(); done=again=0; news.clear(); line=false; devices=1; online=o; waiting=true; };
      using V=std::vector<unsigned>;
      // The car switches its hotspot, and tells who is in it
      steps::round=1; online=1; steps::begin(); on(30000); assert(news.empty() && !steps::open()); waiting=true; on(500); assert(again==1 && news==V{50} && !steps::open());      // each second round, when the car is online
      devices=0; again=2; on(9000); assert(steps::now==steps::Again && again==2);
      again=4; on(500); assert(news.back()==51 && steps::open()); line=true; toldAt=t; on(40000); assert(steps::now==steps::Phone); devices=1; on(14000); assert(steps::now==steps::Phone); on(2000); assert(steps::now==steps::Go);      // seen to join: 15 s from then
      online=0; on(9000); assert(steps::now==steps::Go && news==(V{50,51}));                          // the switch itself takes the car offline
      // It always says one device: half a minute. The phone connects only later: 5 s from then
      fresh(1); on(500); again=4; on(500); line=true; toldAt=t; on(29000); assert(steps::now==steps::Phone); on(2000); assert(steps::now==steps::Go);
      fresh(1); on(500); again=4; on(60000); assert(steps::now==steps::Phone); line=true; toldAt=t; on(4000); assert(steps::now==steps::Phone); on(2000); assert(steps::now==steps::Go);
      fresh(1); on(500); devices=0; again=4; line=true; toldAt=t; on(59000); assert(steps::now==steps::Phone); on(3000); assert(steps::now==steps::Go);
      // It left and came again while the hotspot went off and on (logi71): 5 s after it was told
      fresh(1); on(500); again=2; devices=0; on(1000); again=3; devices=1; on(1000); again=4; on(60000); line=true; toldAt=t; on(4500); assert(steps::now==steps::Phone); on(1000); assert(steps::now==steps::Go);
      // The way to the radio first: in the first round, and in each one of a car that is offline or does not tell. Nobody waits for the internet
      { unsigned looked=0,started=0; bool way=false,door=false,live=false,ready=true; auto late=[&](unsigned ms) { for(unsigned i=0;i<ms;i+=250) { t+=250; assert(!steps::step(t,false,online,again,devices,line,toldAt,done)); if(unsigned n=steps::after(t,way,again,devices,looked,started,door,live,ready)) news.push_back(n); } };
        auto first=[&](unsigned round,int o) { steps::round=round; looked=started=0; way=door=live=false; ready=true; fresh(o); on(250); return steps::now==steps::Go && steps::late==steps::Open && !again && news.empty() && steps::open() && !steps::may() && steps::stage(false,false)==4; };
        for(int o:{0,1,-1}) assert(first(0,o)); assert(first(1,0) && first(1,-1) && first(2,1)); assert(!first(1,1));
        // First without switching the hotspot. It comes: that stays as it is
        auto turned=[&]{ return again==1 && news==V{50} && steps::late==steps::Turn; }; auto tried=[&](unsigned d) { const bool ok=first(0,0); devices=d; way=true; late(250); return ok && !again && steps::late==steps::Try && steps::may() && steps::open() && steps::stage(false,false)==5; };
        assert(tried(1)); late(3000); started=t; late(250); door=true; late(60000); assert(!again && news.empty() && steps::late==steps::Told && steps::may());
        { assert(first(0,0)); way=true; ready=false; late(6000); assert(steps::late==steps::Open); ready=true; late(250); assert(steps::late==steps::Try); assert(first(0,0)); way=true; ready=false; late(8500); assert(steps::late==steps::Try); }      // the radio can answer first, though not for ever
        assert(tried(1)); late(3000); started=t; late(4500); assert(!again && !steps::failed(t+13000,t,false)); late(1000); assert(turned()); { const unsigned n=steps::turns; again=4; late(500); assert(!steps::failed(t+20000,started,false)); looked=t; late(1000); assert(steps::may() && steps::turns==n+1 && !steps::failed(t+20000,started,false) && steps::failed(t+20000,t+10,false));       // it does not
          started=t; late(5000); assert(steps::turns==n+1); looked=t; late(3000); assert(steps::turns==n+2); }                    // it has looked only after it was told: once more, once
        { assert(tried(1)); const unsigned n=steps::turns; started=t; late(2500); looked=t; late(1000); assert(!again && steps::turns==n+1); started=t; late(500); door=true; late(3000); assert(!again && news.empty() && steps::late==steps::Told && steps::turns==n+1);       // logi83: it looks, is told again, and comes
          door=false; late(1500); assert(steps::turns==n+1); late(1500); assert(steps::turns==n+2); late(5000); assert(steps::turns==n+2); late(1500); assert(steps::turns==n+3); late(60000); assert(steps::turns==n+4);      // it leaves before CarPlay begins
          assert(tried(1)); const unsigned k=steps::turns; door=live=true; late(1000); door=false; late(30000); assert(steps::turns==k); }      // and after it has begun: nothing
        assert(tried(1)); late(9500); assert(!again); late(1000); assert(turned());                      // its line does not open
        assert(tried(1)); started=t; late(2500); looked=t; late(1000); started=t; late(4000); assert(!again); late(1500); assert(turned());      // it has looked, and does not come even so
        assert(tried(0)); started=t; late(6000); assert(!again); devices=1; late(7500); assert(!again); late(1000); assert(turned()); assert(tried(0)); late(19000); assert(!again); late(1500); assert(turned());      // it joins only now; nobody does
        assert(first(2,0)); late(20000); assert(!again && !steps::stuck(t)); way=true; late(250); assert(again==1 && news==V{50} && !steps::open() && steps::stage(false,false)==2); again=2; devices=0; late(4000); again=3; late(1000); assert(!steps::open());
        again=4; late(250); assert(news==(V{50,51}) && steps::open() && !steps::may() && steps::stage(false,false)==4); late(1000); devices=1; late(2000); assert(!steps::may()); looked=t; late(500); assert(!steps::may()); late(500); assert(steps::may() && steps::stage(false,false)==5 && !steps::stuck(t+90000));       // it has looked: it is told at once
        assert(!steps::failed(t+13000,steps::goAt-10,false) && steps::failed(t+13000,t,false));
        assert(first(2,0)); way=true; looked=t; late(250); again=2; devices=0; late(4000); again=4; late(500); devices=1; late(14000); assert(!steps::may()); late(2000); assert(steps::may());       // it does not ask the radio, or did so before: 15 s
        assert(first(2,0)); way=true; late(250); again=4; late(29000); assert(!steps::may()); late(2000); assert(steps::may()); assert(first(2,0)); way=true; late(250); again=5; late(250); assert(steps::open());        // it stays one device all the time; it does not go off
        assert(first(2,0)); late(29000); assert(!steps::stuck(t)); late(2000); assert(steps::stuck(t)); steps::round=4; assert(!steps::stuck(t)); steps::begin(); assert(steps::may()); steps::round=1; }      // the module does not take the switch
      // An empty hotspot goes off and on too: it may be off the air (logi72)
      fresh(1); devices=0; on(500); assert(again==1);
      // The car goes offline after it, or never says: no matter
      for(int o:{0,-1}) { fresh(1); on(500); again=4; on(500); online=o; line=true; toldAt=t; on(32000); assert(steps::now==steps::Go && news==(V{50,51})); }
      // It does not go off: the driver, however long that takes. A button pressed too early does not count
      fresh(1); done=1; on(500); again=5; done=1; on(60000); assert(steps::now==steps::Wifi && steps::open() && news==(V{50,48})); done=1; line=true; toldAt=t; on(11000); assert(news.back()==49 && steps::now==steps::Phone); on(2000); assert(steps::now==steps::Go);
      // For the driver, and when pairing anew is advised: only while the phone is waited for and has not come
      steps::begin(); assert(!steps::stage(false,false) && steps::stage(true,false)==1 && steps::stage(false,true)==4);
      steps::now=steps::Phone; assert(steps::stage(true,false)==4); steps::now=steps::Go; assert(steps::stage(false,false)==5);
      assert(!steps::pair(1000,4,false) && !steps::pair(45000,4,false) && steps::pair(47000,4,false) && !steps::pair(48000,4,true) && !steps::pair(49000,4,false) && !steps::pair(93000,4,false) && steps::pair(95000,4,false) && !steps::pair(96000,5,false));
      // The old order. When the phone does not come, that is seen. Five times in all
      fresh(1); steps::quick=true; on(500); assert(again==1 && news==V{50}); devices=0; again=2; on(4000); again=4; on(500); assert(steps::open()); on(1000); devices=1; on(500); line=true; toldAt=t; on(2000); assert(steps::now==steps::Phone); on(12000); assert(steps::now==steps::Phone); on(1500); assert(steps::now==steps::Go && news==(V{50,51}));
      steps::round=0;
      assert(!steps::failed(t,0,false) && !steps::failed(t+13000,t-9000,false) && !steps::failed(t+11000,t,false) && steps::failed(t+13000,t,false) && !steps::failed(t+13000,t,true));      // told in the round before: that does not count
      for(unsigned k=1;k<5;k++) { assert(steps::failed(t+13000,t,false)); steps::again(); assert(steps::round==k && !steps::quick && steps::now==steps::Online && !steps::failed(t+90000,t,false)); again=0; line=true; devices=1; on(500); assert((k&1) ? again==1 : steps::late==steps::Open); steps::late=0; steps::now=steps::Go; steps::goAt=t; }
      assert(!steps::failed(t+90000,t,false)); steps::round=0; }
    for(const char *s:{"10.77","192.168"}) assert(said.find(s)==said.npos);
    // src/questions.h: what is for somebody else, each once, and Apple's test page
    { auto ask=[](unsigned a,unsigned b,unsigned c,unsigned d,int kind,int port,const char *more="",unsigned size=0) { std::string p(28,'\0'); p[0]=0x45; p[9]=(char)kind; p[16]=(char)a; p[17]=(char)b; p[18]=(char)c; p[19]=(char)d; p[22]=(char)(port>>8); p[23]=(char)port; p.append(more,size); return questions::take((const unsigned char*)p.data(),(unsigned)p.size()); };
      const char name[]="1234567890ab\7captive\5apple\3com\0";
      assert(ask(9,9,9,9,17,53) && !ask(9,9,9,9,17,53) && ask(9,9,9,9,17,53,name,31) && questions::seen[questions::n-1].apple && !ask(9,9,9,9,17,53,name,31) && ask(17,1,1,1,6,443) && questions::n==3 && questions::names==4 && questions::packets==5);
      assert(!ask(198,18,48,3,17,53) && !ask(10,77,55,1,6,52100) && !ask(224,0,0,251,17,5353) && !ask(255,255,255,255,17,67) && questions::packets==5 && !questions::take((const unsigned char*)"E",1));
      for(int i=0;i<60;i++) ask(17,1,1,2,6,1000+i); assert(questions::n==questions::Most);
      // The answer: only for the test page, however it is written; another kind of address there is not
      unsigned char out[512]; auto q=[&](std::string name,int kind,int count=1,int flags=1) { std::string p{'\x12','\x34',(char)flags,0,0,(char)count,0,0,0,0,0,0}; p+=name; p.push_back(0); p+={0,(char)kind,0,1}; return questions::answer((const unsigned char*)p.data(),(unsigned)p.size(),out,lever::Ours); };
      const std::string apple("\7captive\5apple\3com",18); assert(q(apple,1)==12+19+4+16 && out[0]==0x12 && out[1]==0x34 && out[2]==0x81 && out[3]==0x80 && out[5]==1 && out[7]==1 && !memcmp(out+12+19+4+12,"\12\115\67\1",4) && !memcmp(out+12,apple.data(),18));
      assert(q(std::string("\7CapTive\5Apple\3COM",18),1)==51 && q(apple,28)==35 && out[7]==0 && q(apple,65)==35); assert(!q(std::string("\3www\5apple\3com",14),1) && !q(apple,1,2) && !q(apple,1,1,0x81) && !questions::answer((const unsigned char*)"abc",3,out,1));
      const std::string page=questions::Success; const size_t body=page.find("\r\n\r\n")+4; assert(page.find("Content-Length: "+std::to_string(page.size()-body)+"\r\n")!=page.npos); }
    puts("OK");
}
