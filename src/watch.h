#pragma once
// What the car's connectivity module and the radio say to each other about the internet, while the wireless test runs. Only read,
// nothing is written into the radio's programs. Read out of Telematics.exe and CommManager.exe of one car, so what does not look
// like them is left alone.
//   Telematics.exe speaks with the module. Its messages stay in its memory for a while:
//     00 a3 03 <command> 00 00 00 <length> a3 <command> <number, 2 bytes> 02 <kind> 00 00 <data>      all of service a3, command 03xx
//     kind 0 a question, 2 a change, 4 the answer, 5 and 6 told, 70 received, e0 refused
//     08 the way for the internet (2 bits: 0 none, 1 the radio's, 2 the module's Wi-Fi, 3 the SIM), 0f its source, 10 and 11 the radio's Bluetooth and USB for it
//   CommManager.exe answers. DM_InetLinkControl has its four links at +10: Bluetooth, USB, SIM, Wi-Fi. What changes there is told.
namespace watch {
using u8=unsigned char; using U=unsigned;
enum : U { From=0x850000, To=0xb00000, Page=4096, Links=0xe3bb4, Space=0x1800, Lines=400 };
static BOOL (*readOf)(HANDLE,const void*,void*,DWORD,DWORD*);
static void (*say)(U,U);                                  // for the screen: a number for what it is, and one more
static volatile U over,able,gate;                         // able: gate can be read. gate: whom the module has told the radio to take for the internet, 0 to 3 as below; 1: the radio itself
static volatile U refusedAt;                              // when the module said no to a source for the internet (30f)
static volatile U baseline;                          // baseline: what was there before the test is known
static HANDLE program[2];                                 // Telematics, CommManager
static U lines;
static U word(const u8 *p) { return p[0]|p[1]<<8|p[2]<<16|(U)p[3]<<24; }
static bool get(int who,U from,void *to,U n) { DWORD got=0; return program[who] && readOf(program[who],(const void*)(size_t)from,to,n,&got) && got==n; }
static bool open() {
    static struct { DWORD size,usage,id,heap,module,threads,parent; int priority; DWORD flags; wchar_t exe[260]; DWORD base,key; } p;
    static const wchar_t *const names[]={L"Telematics.exe",L"CommManager.exe"};
    HANDLE core=LoadLibraryW(L"coredll.dll"),lib=LoadLibraryW(L"toolhelp.dll");
    HANDLE (*openOf)(DWORD,BOOL,DWORD); HANDLE (*snapshot)(DWORD,DWORD); BOOL (*shut)(HANDLE),(*first)(HANDLE,void*),(*next)(HANDLE,void*);
    const struct { void *to; HANDLE from; const wchar_t *name; } all[]={{&readOf,core,L"ReadProcessMemory"},{&openOf,core,L"OpenProcess"},{&snapshot,lib,L"CreateToolhelp32Snapshot"},{&shut,lib,L"CloseToolhelp32Snapshot"},
        {&first,lib,L"Process32First"},{&next,lib,L"Process32Next"}};
    for(auto &a:all) { void *f=a.from ? (void*)GetProcAddressW(a.from,a.name) : 0; if(!f) { ihu_log(L"[watch] the radio has no %s",a.name); return false; } memcpy(a.to,&f,sizeof f); }
    HANDLE h=snapshot(0x40000002,0);
    if(!h || h==INVALID_HANDLE_VALUE) { ihu_log(L"[watch] the programs are not told, error %u",GetLastError()); return false; }
    U id[2]={};
    p.size=sizeof p;
    if(first(h,&p)) do { for(int k=0;k<2;k++) { const wchar_t *a=p.exe,*b=names[k]; while(*a && (*a|32)==(*b|32)) ++a,++b; if(!*a && !*b) id[k]=p.id; } p.size=sizeof p; } while(next(h,&p));
    shut(h);
    for(int k=0;k<2;k++) {
        if(id[k] && !(program[k]=openOf(0,0,id[k]))) program[k]=openOf(0x1f0fff,0,id[k]);
        if(!program[k]) ihu_log(L"[watch] %s cannot be read, error %u",names[k],GetLastError());
    }
    return program[0] || program[1];
}
// ---- the messages
static U seen[128][2],seenCount;
static void message(const u8 *m) {
    const U command=m[3],number=m[10]<<8|m[11],kind=m[13],data=m[7]>8 ? m[16] : 0,key=number<<16|kind<<8|data;
    if((m[7]!=8 && m[7]!=9) || !(kind<=6 || kind==0x70 || kind==0xe0)) return;
    for(U i=0;i<seenCount && i<128;i++) if(seen[i][0]==command && seen[i][1]==key) return;
    seen[seenCount%128][0]=command; seen[seenCount++%128][1]=key;
    if(baseline && command==15 && kind==0xe0) refusedAt=GetTickCount()|1;
    if(lines++<Lines) ihu_log(L"[watch] %s3%s%x number %x, kind %x, data %x%s",L"message ",command<16 ? L"0" : L"",command,number,kind,data,baseline ? L"" : L" (from before)");
    if(say && baseline && (command==8 || command==15 || command==16 || command==17) && (kind==2 || (kind>=4 && kind<=6) || kind==0xe0)) say(kind==2 ? 20 : kind==4 ? 21 : kind==0xe0 ? 22 : 25,command<<8|(command==8 ? data>>6 : data));
}
static void messages() {
    static u8 b[Page+32]; static u8 there[(To-From)/Page]; static U rounds;
    const bool all=rounds++%100==0;                       // which pages there are changes seldom
    U kept=0;
    for(U i=0;i<(To-From)/Page && !over;i++) {
        if(!all && !there[i]) { kept=0; continue; }
        there[i]=get(0,From+i*Page,b+32,Page);
        if(!there[i]) { kept=0; continue; }
        // They begin at a multiple of 8
        for(U a=kept ? 8 : 32;a+24<=Page+32;a+=8) { const u8 *m=b+a; if(!m[0] && m[1]==0xa3 && m[2]==3 && m[8]==0xa3 && m[9]==m[3] && m[12]==2 && !m[4] && !m[5] && !m[6]) message(m); }
        memcpy(b,b+Page,32); kept=1;
    }
}
// ---- who answers
static U object,start; static U before[Space/4]; static u8 often[Space/4];
static bool find() {
    static U b[Page/4];
    for(U at=From;at<To && !over;at+=Page) {
        if(!get(1,at,b,Page)) continue;
        for(U i=0;i+8<=Page/4;i++) if(b[i]==Links) {
            static const U kinds[]={0xe45ac,0xe5064,0xe56cc,0xe59fc};
            bool good=true;
            for(U k=0;k<4 && good;k++) { U v=0; good=get(1,b[i+4+k],&v,4) && v==kinds[k]; }
            if(good) { object=at+i*4; start=b[i+1]; return true; }
        }
    }
    return false;
}
static bool small(U v) { return v<0x20000 || v==~0u; }   // no pointers and no text
static void links() {
    static U now[Space/4];
    if(!object || !get(1,start,now,sizeof now)) return;
    static bool any;
    const U way=now[0x140/4];
    if(way<4 && (!able || way!=gate)) { ihu_log(L"[watch] the way for the internet: %u (1: the radio)",way); if(say) { if(way==1) say(26,0); else if(able && gate==1) say(27,0); } gate=way; able=1; }
    for(U i=0;i<Space/4;i++) if(any && now[i]!=before[i] && small(now[i]) && small(before[i]) && often[i]<8) { ++often[i]; if(lines++<Lines) ihu_log(L"[watch] radio +%x: %x, now %x",i*4,before[i],now[i]); }
    any=true; memcpy(before,now,sizeof now);
}
static DWORD run(void*) {
    if(!open()) { if(say) say(23,0); return 0; }
    if(program[1]) { const bool good=find(); ihu_log(L"[watch] the radio's links to the internet: %s",good ? L"found" : L"not found, another program than the one that is known"); }
    if(program[0]) messages();
    links();
    ihu_log(L"[watch] watching, %u messages from before",seenCount);
    if(say) say(program[0] ? 24 : 23,0);
    baseline=1;
    while(!over) { for(int i=0;i<4 && !over;i++) { links(); Sleep(10); } messages(); }
    ihu_log(L"[watch] end, %u messages",seenCount);
    return 0;
}
}
