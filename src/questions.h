#pragma once
// Which questions of the hotspot's guests get as far as the radio while the way is open (lever.h). iOS asks for the internet when it joins a network, and
// the module hands that on to where the car's internet is taken from: to us. In logi74 the radio got packets that were for somebody else from the moment the
// way was open, and none before. If the question for the name of Apple's test page is among them, the radio can answer it itself, and a phone that has never
// been here would need no SIM in the car either. Only listened to, for a short time; nothing is sent. The report gets ports and the kind of an address, no names.
#include "places.h"
#include "traces.h"
namespace questions {
using u8=unsigned char; using U=unsigned;
enum : U { Most=12, Long=20000 };
struct Seen { U to; WORD port; u8 kind; bool apple; };
static Seen seen[Most]; static U n,packets,names;
static bool holds(const u8 *p,U k,const char *what,U size) { for(U i=0;i+size<=k;i++) if(!memcmp(p+i,what,size)) return true; return false; }
// One packet, from its IP head on. True: something new for the report
static bool take(const u8 *p,U k) {
    if(k<20 || p[0]>>4!=4) return false;
    const U head=(p[0]&15)*4u,to=(U)p[16]<<24|p[17]<<16|p[18]<<8|p[19];
    if(head<20 || k<head+8 || places::inner(to) || to>>28>=14 || to>>24==127 || to>>24==10) return false;       // for the radio itself, or for all. 10: the address of lever.h
    Seen s={to,0,p[9],false};
    if(s.kind==6 || s.kind==17) s.port=(WORD)(p[head+2]<<8|p[head+3]);
    ++packets;
    // As it stands in a question: each part of the name with its length before it
    if(s.kind==17 && s.port==53) { ++names; s.apple=holds(p+head+8,k-head-8,"\7captive\5apple\3com",18); }
    for(U i=0;i<n;i++) if(seen[i].to==to && seen[i].port==s.port && seen[i].kind==s.kind && (seen[i].apple || !s.apple)) return false;
    if(n>=Most) return false;
    seen[n++]=s;
    return true;
}
#ifndef TEST
static volatile bool over;
static DWORD run(void*) {
    static u8 data[1024],b[2048];
    HANDLE w=LoadLibraryW(L"ws2.dll");
    struct { int (*startup)(WORD,void*); unsigned (*open)(int,int,int); int (*bind)(unsigned,const void*,int),(*recv)(unsigned,void*,int,int),(*close)(unsigned),(*control)(unsigned,long,unsigned*),(*error)();
             int (*io)(unsigned,DWORD,const void*,DWORD,void*,DWORD,DWORD*,void*,void*); } api;
    const struct { void *to; const wchar_t *name; } all[]={{&api.startup,L"WSAStartup"},{&api.open,L"socket"},{&api.bind,L"bind"},{&api.recv,L"recv"},{&api.close,L"closesocket"},{&api.control,L"ioctlsocket"},{&api.error,L"WSAGetLastError"},{&api.io,L"WSAIoctl"}};
    for(auto &a:all) { void *p=w ? (void*)GetProcAddressW(w,a.name) : 0; if(!p) { ihu_log(L"[questions] the radio has no %s",a.name); return 0; } memcpy(a.to,&p,sizeof p); }
    U own=0;
    for(U i=0;i<places::count && !own;i++) { U a=0; if(places::parse(places::ours[i],a) && places::inner(a)) own=a; }
    if(!own && places::count) places::parse(places::ours[0],own);       // the one of lever.h, on the same card: then it is the only one that is told
    if(!own || api.startup(0x0202,data)) { ihu_log(L"[questions] cannot be listened to: no address"); return 0; }
    const unsigned s=api.open(2,3,0);
    if(s==~0u) { ihu_log(L"[questions] cannot be listened to: no socket, error %d",api.error()); return 0; }
    u8 at[16]={2,0,0,0,(u8)(own>>24),(u8)(own>>16),(u8)(own>>8),(u8)own};
    const DWORD on=1; DWORD got=0; unsigned yes=1;
    int e=api.bind(s,at,16) ? api.error() : 0; const bool bound=!e;
    if(!e && api.io(s,0x98000001u,&on,4,0,0,&got,0,0)) e=api.error();
    if(e) ihu_log(L"[questions] cannot be listened to: %s, error %d",bound ? L"all packets" : L"bind",e);
    else {
        api.control(s,(long)0x8004667e,&yes);
        ihu_log(L"[questions] listening");
        for(const U t=GetTickCount();!over && GetTickCount()-t<Long;) {
            const int k=api.recv(s,b,sizeof b,0);
            if(k<=0) { Sleep(20); continue; }
            if(take(b,(U)k)) { const Seen &q=seen[n-1]; ihu_log(L"[questions] after %u ms: kind %u (6 TCP, 17 UDP), port %u, to %s .%u%s",GetTickCount()-t,(U)q.kind,(U)q.port,traces::kind(q.to),q.to&255,q.apple ? L": Apple's test of the internet" : L""); }
        }
        ihu_log(L"[questions] %u packets for somebody else, %u of them ask for a name",packets,names);
    }
    api.close(s);
    return 0;
}
#endif
}
