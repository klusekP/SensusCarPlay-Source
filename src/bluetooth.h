#pragma once
// CarPlay without a cable begins over Bluetooth. An iPhone looks for a service of a known number in
// the car's Bluetooth. This adds that service, and when a phone opens it, tells who we are, gives
// the proof of the car's chip, and then the car's hotspot (hotspot.h) and where our receiver
// listens (places.h). The rest is between the phone and the receiver. It is a test: how far it came is noted.
//
// The car's Bluetooth: after bt.c of SensusAndroidAutoPlus by aaayd (GPL-3.0), who read out of the
// radio's files how btapi4.dll is used. Every program has its own list of services, and all of it is
// taken away when the program ends. Nothing that switches or resets the car's Bluetooth is called.
// What is said: after LIVI, iap2-link, iap2-csm and livi-helper-stack (bt.rs, ident.rs, bringup.rs).
// The report gets kinds and sizes of messages. No names, addresses or proofs.
#include "chip.h"
namespace blue {
using U=unsigned; using u8=unsigned char;
enum : U { Ours=0x53435031, Frame=0x7db, Credits=7, Security=0x12, Uuid=0x12, Services=2, Limit=600000,
    Call=2, Lines=3, FirstCall=500, Patience=12000, NextCall=2000, RareCall=30000, ManyCalls=20 };      // Call: the line that we open ourselves
enum Kind { Asks=1, Open=2, Closed=4, Data=5 };           // of the library's events
enum Step { Starting=1, Waiting, Opened, Answers, Known, Trusted, Wanted, Told, Started };
static U best,code;                                       // how far a phone came; the car's error
static void reach(U s) { if(s>best) best=s; }
static struct {
    int (*startup)(),(*cleanup)(); int (*addUser)(int(*)(const u8*),U*),(*endUser)(U);
    int (*addChannel)(U,U,U,U,U*,U*,U,U),(*endService)(U,U);
    int (*addRecord)(U,U,U,const u8*,const wchar_t*,const wchar_t*,const wchar_t*,U,U*);
    // Not in every radio: without them only the phone can begin
    const u8 *(*device)(U); int (*know)(const u8*,U,U*);
    int (*connect)(U,U,U,const u8*,U,const wchar_t*,const wchar_t*,const wchar_t*,U,U,U,U,U*);
    int (*accept)(U),(*reject)(U),(*close)(U),(*send)(U,const u8*,U,U),(*credit)(U,U),(*byCredit)(U);
} api;
static bool library() {
    HANDLE d=LoadLibraryW(L"btapi4.dll");
    if(!d) { code=GetLastError(); ihu_log(L"[bluetooth] btapi4.dll cannot be loaded, error %u",code); return false; }
    const struct { void *to; const wchar_t *name; } all[]={{&api.startup,L"BT_Startup"},{&api.cleanup,L"BT_Cleanup"},{&api.addUser,L"BTRF_RegisterUser"},{&api.endUser,L"BTRF_DeregisterUser"},
        {&api.addChannel,L"BTRF_RegisterServerChannelEx"},{&api.endService,L"BTRF_DeregisterService"},{&api.addRecord,L"BTRF_AddServiceRecord"},{&api.accept,L"BTRF_AcceptChannel"},
        {&api.reject,L"BTRF_RejectChannel"},{&api.close,L"BTRF_CloseChannel"},{&api.send,L"BTRF_SendData"},{&api.credit,L"BTRF_AdvanceCredit"},{&api.byCredit,L"BTRF_CreditFlowEnabled"}};
    for(auto &a:all) { void *p=(void*)GetProcAddressW(d,a.name); if(!p) { ihu_log(L"[bluetooth] btapi4.dll has no %s",a.name); code=127; return false; } memcpy(a.to,&p,sizeof p); }
    const struct { void *to; const wchar_t *name; } more[]={{&api.device,L"BTRF_GetRemoteDevice"},{&api.know,L"BTDDB_AddDevice"},{&api.connect,L"BTRF_ConnectToProfile"}};
    for(auto &a:more) { void *p=(void*)GetProcAddressW(d,a.name); memcpy(a.to,&p,sizeof p); if(!p) { ihu_log(L"[bluetooth] btapi4.dll has no %s: the car cannot call the phone",a.name); api.connect=0; api.device=0; break; } }
    return true;
}

// ---- what the library's thread brings: only copied there
enum : U { Room=32 };
struct Event { U kind,which,n; int state; u8 d[Frame+1]; };
static Event ring[Room];
static U in,out,lost;
static int onEvent(const u8 *e) {
    U number,at=in; memcpy(&number,e+8,4);
    if(number-Ours>=Lines) return 0;
    if(at-__atomic_load_n(&out,__ATOMIC_ACQUIRE)>=Room) { __atomic_add_fetch(&lost,1,__ATOMIC_RELAXED); return 0; }
    Event &v=ring[at%Room];
    v.kind=e[0]; v.which=number-Ours; v.n=0; memcpy(&v.state,e+4,4);
    if(v.kind==Data) {
        const u8 *p; unsigned short n; memcpy(&p,e+0x14,sizeof p); memcpy(&n,e+0x10,2);
        if(p && n && n<=Frame) { memcpy(v.d,p,n); v.n=n; }
    }
    __atomic_store_n(&in,at+1,__ATOMIC_RELEASE);
    return 0;
}

// ---- the line to the phone: iAP2 packets
static U user,service[Services],channel[Lines],current;
static bool up,open_;                                     // the services are there; a phone holds one open
static struct { bool on,marked,up,synced,known,trusted,dead; U markAt,marks,synAt,syns,variant,most; u8 sent,seen; } link;
static u8 raw[65536],text[65536];
static U rawSize,textSize;
static U heardAt;                                         // when the phone last said something
// ---- what the phone is told, once it asks: filled in by the caller
struct Net { char name[34],key[66],id[40],mac[18]; u8 number[6]; U port; const char (*ip)[16]; U ips,all; };     // all: another number when the addresses are others
static Net net;
// The phone is to find the receiver by its name in the hotspot's network (Bonjour) and is not told an address: so CatPlay does it. A phone that
// has read of 4301 in our description waits for that message, and neither looks for a receiver there nor lets itself be asked to one (its own log, logi58).
static bool byName;
static bool asksWifi,offered,told_,lived;               // lived: a session has been, so the phone is not called back
static U toldAt,startedAt,tries_,toldAll,toldChannel;
// What is to be sent waits here. A frame may be as large as the phone allows on this line, which the
// library does not tell: in the car it took some hundred bytes and refused 928 with error 18. So a piece that is
// refused is halved, down to a size that has worked; if that is refused too, the line is full, and it waits.
static u8 store[16384];
static U storeSize,storeAt,piece,good,refusedAt,refusals;
static void pump() {
    while(open_ && storeAt<storeSize) {
        const U left=storeSize-storeAt,k=left<piece ? left : piece;
        const int e=api.send(channel[current],store+storeAt,k,0);     // 0 good, 2 under way
        if(e==0 || e==2) { if(k>good) good=k; if(refusedAt) ihu_log(L"[bluetooth] %u bytes are taken",k); refusedAt=0; storeAt+=k; continue; }
        const U t=GetTickCount();
        if(++refusals<=20) ihu_log(L"[bluetooth] %u bytes are refused: %d",k,e);
        if(!refusedAt) refusedAt=t|1;
        if(k>good && k>16) { piece=k/2>good ? k/2 : good>16 ? good : 16; continue; }
        if((int)(t-refusedAt)>1000 && k>16) { good=piece=k/2; refusedAt=t|1; }
        return;                                           // again at the next turn
    }
    // Emptied only here: the library may still read a piece that is under way.
    if(storeAt==storeSize && storeSize>sizeof store/2) storeAt=storeSize=0;
}
static void out_(const u8 *p,U n) {
    if(n>sizeof store-storeSize) { memmove(store,store+storeAt,storeSize-storeAt); storeSize-=storeAt; storeAt=0; }
    if(n>sizeof store-storeSize) { ihu_log(L"[bluetooth] no room for %u bytes",n); return; }
    memcpy(store+storeSize,p,n); storeSize+=n;
    pump();
}
static u8 sum(const u8 *p,U n) { u8 s=0; while(n--) s=(u8)(s-*p++); return s; }
static void packet(U control,U session,const u8 *p,U n) {
    static u8 b[2048];
    if(n+10>sizeof b) return;
    const U size=n ? n+10 : 9;
    b[0]=0xff; b[1]=0x5a; b[2]=(u8)(size>>8); b[3]=(u8)size; b[4]=(u8)control; b[5]=link.sent; b[6]=link.seen; b[7]=(u8)session; b[8]=sum(b,8);
    if(n) { memcpy(b+9,p,n); b[9+n]=sum(p,n); }
    out_(b,size);
}
static const u8 Marker[]={0xff,0x55,2,0,0xee,0x10};
static void marker() { link.markAt=GetTickCount(); ++link.marks; out_(Marker,sizeof Marker); }
static void syn() {
    // At most 4 packets under way, again after 1500 ms and up to 5 times, receipts after 100 ms or 2 packets;
    // then the sessions: messages, accessories, files
    static const u8 wish[]={1,4,255,255,1500>>8,1500&255,0,100,5,2, 10,0,2, 11,2,1, 12,1,2};
    link.synAt=GetTickCount(); ++link.syns;
    packet(0x80,0,wish,sizeof wish);
}
static void begin() { asksWifi=offered=told_=lived=false; startedAt=tries_=0; memset(&link,0,sizeof link); link.on=true; link.most=1500; rawSize=textSize=0; storeSize=storeAt=good=refusedAt=refusals=0; piece=480; heardAt=GetTickCount(); marker(); }
static void tick() {
    if(!link.on || link.up || link.dead) return;
    const U t=GetTickCount();
    if(!link.marked) { if(t-link.markAt>=1000 && link.marks<30) marker(); }
    else if(t-link.synAt>=500) { if(link.syns<20) syn(); else { link.dead=true; ihu_log(L"[bluetooth] the phone does not answer"); } }
}

// ---- messages
struct Message {
    u8 b[2200]; U n;
    void start(U id) { b[0]=b[1]=0x40; b[4]=(u8)(id>>8); b[5]=(u8)id; n=6; }
    U open(U id) { const U at=n; b[n+2]=(u8)(id>>8); b[n+3]=(u8)id; n+=4; return at; }
    void shut(U at) { b[at]=(u8)((n-at)>>8); b[at+1]=(u8)(n-at); }
    void bytes(U id,const void *p,U k) { if(n+4+k>sizeof b) return; const U at=open(id); if(k) memcpy(b+n,p,k); n+=k; shut(at); }
    void flag(U id) { bytes(id,0,0); }
    void one(U id,U v) { const u8 x=(u8)v; bytes(id,&x,1); }
    void two(U id,U v) { const u8 x[2]={(u8)(v>>8),(u8)v}; bytes(id,x,2); }
    void four(U id,U v) { const u8 x[4]={(u8)(v>>24),(u8)(v>>16),(u8)(v>>8),(u8)v}; bytes(id,x,4); }
    void word(U id,const char *s) { U k=0; while(s[k]) k++; bytes(id,s,k+1); }
    void send() {
        b[2]=(u8)(n>>8); b[3]=(u8)n;
        const U most=link.most<1500 ? link.most : 1500;
        for(U at=0;at<n;) { const U k=n-at<most ? n-at : most; ++link.sent; packet(0x40,10,b+at,k); at+=k; }
    }
};
static Message m;
static void identify() {
    // 0: an accessory for wireless CarPlay. 1: one with nothing but Bluetooth, to see whether the phone talks to us at all
    static const u8 sends[]={0x57,0x03,0x43,0x01},receives[]={0x4e,0x0d,0x4e,0x0e,0x57,0x02,0x43,0x00};
    // The number of our receiver: the library does not tell that of the car's Bluetooth
    const u8 *mac=net.number;
    const bool all=!link.variant;
    static const char Name[]="SensusCarPlay";
    m.start(0x1d01);
    m.word(0,Name); m.word(1,Name); m.word(2,Name); m.word(3,"0123456"); m.word(4,"1.0.0"); m.word(5,"1.0");
    m.bytes(6,sends,!all ? 0 : byName ? 2 : sizeof sends); m.bytes(7,receives,!all ? 0 : byName ? 6 : sizeof receives);
    m.one(8,0); m.two(9,0); m.word(12,"en"); m.word(13,"en");
    U at=m.open(17); m.two(0,0); m.word(1,"blue"); m.flag(2); m.bytes(3,mac,6); m.shut(at);
    if(all) { at=m.open(24); m.two(0,1); m.word(1,net.name[0] ? net.name : Name); m.flag(2); m.flag(4); m.shut(at); }
    ihu_log(L"[bluetooth] tells who we are, way %u",link.variant);
    m.send();
}
struct Parts {
    const u8 *p; U n,id,size; const u8 *at;
    bool next() {
        if(n<4) return false;
        const U k=p[0]<<8|p[1];
        if(k<4 || k>n) return false;
        id=p[2]<<8|p[3]; at=p+4; size=k-4; p+=k; n-=k;
        return true;
    }
};
// ---- whose phone it is. It says its Bluetooth address itself, as text. Which end the library begins with is seen in the library's own description of
// the phone (BTRF_GetRemoteDevice), of which nothing else is known for sure: at 0x1c there was no class of device (logi72). An address that is not
// in there is not used, so the car never calls a stranger.
static u8 whose[6]; static bool known;                    // the phone's address, as the library has it
static void (*keep)(const u8*);                           // to be kept for the next time
static u8 about[0x31c]; static bool described;
static void describe(U line) { const u8 *p=api.device ? api.device(line) : 0; described=p!=0; if(p) memcpy(about,p,sizeof about); else ihu_log(L"[bluetooth] the radio does not say which phone it is"); }
static void learn(const u8 *s,U n) {
    u8 a[6],any=0; U d=0;
    if(n && !s[n-1]) --n;
    if(n!=17) { ihu_log(L"[bluetooth] an address of %u letters",n); return; }
    for(U i=0;i<n;i++) {
        if(i%3==2) { if(s[i]!=':' && s[i]!='-') return; continue; }
        const U c=s[i]|32,v=c>='0' && c<='9' ? c-'0' : c>='a' && c<='f' ? c-'a'+10 : 16;
        if(v>15) return;
        if(i%3) any|=a[i/3]=(u8)(d<<4|v); else d=v;
    }
    if(!any || !described) return;
    for(U way=0;way<2;way++) {
        u8 b[6]; for(U i=0;i<6;i++) b[i]=way ? a[5-i] : a[i];
        for(U at=0;at+6<=sizeof about;at++) if(!memcmp(about+at,b,6)) {
            const bool same=known && !memcmp(b,whose,6);
            ihu_log(L"[bluetooth] this phone is remembered%s, its address at %x, from the %s",same ? L" already" : L"",at,way ? L"end" : L"front");
            memcpy(whose,b,6); known=true; if(keep && !same) keep(b);
            return;
        }
    }
    ihu_log(L"[bluetooth] the radio's description does not have the phone's address: it is not remembered");
}
static void message(const u8 *b,U n) {
    const U id=b[4]<<8|b[5];
    Parts p={b+6,n-6,0,0,0};
    ihu_log(L"[bluetooth] message %x, %u bytes",id,n);
    if(id==0x1d00) identify();
    else if(id==0x1d02) { link.known=true; reach(Known); }
    else if(id==0x1d03) {
        U bad=0;
        while(p.next()) if(p.id<32) bad|=1u<<p.id;
        ihu_log(L"[bluetooth] the phone refuses way %u, fields %x",link.variant,bad);
        if(link.variant++) link.dead=true; else identify();
    } else if(id==0xaa00) {
        const u8 *at=0; const U k=chip::certificate(at);
        if(!k) { link.dead=true; return; }
        m.start(0xaa01); m.bytes(0,at,k); m.send();
    } else if(id==0xaa02) {
        static u8 proof[512];
        bool there=false;
        while(!there && p.next()) there=!p.id;
        if(!there || p.size!=20) { link.dead=true; ihu_log(L"[bluetooth] a question of %u bytes, the chip signs 20",there ? p.size : 0); return; }
        const U k=chip::sign(p.at,proof,sizeof proof);
        ihu_log(L"[bluetooth] signed: %u bytes",k);
        if(!k) { link.dead=true; return; }
        m.start(0xaa03); m.bytes(0,proof,k); m.send();
    } else if(id==0xaa04) { link.dead=true; ihu_log(L"[bluetooth] the phone does not trust the proof"); }
    else if(id==0xaa05) { link.trusted=true; reach(Trusted); }
    else if(id==0x4e0d) { while(p.next()) if(p.size==1) ihu_log(L"[bluetooth]   CarPlay without a cable: %u (1: the phone can)",p.at[0]); }
    // The phone says by which addresses it is known, its Bluetooth one among them, as text. It did so in a car right after the proof, and never
    // came to offer CarPlay (4300) in that run, so it was not remembered and the car could not call it the next time. What is not an address of
    // 17 letters is left alone, and learn() takes only one that the radio itself has for this phone.
    else if(link.known && link.trusted && id==0x4e0e) { while(p.next()) if(p.size==17 || p.size==18) learn(p.at,p.size); }
    else if(link.known && link.trusted && id==0x5702) { asksWifi=true; reach(Wanted); }
    else if(link.known && link.trusted && id==0x4300) {
        while(p.next()) {
            Parts q={p.at,p.size,0,0,0};
            while(q.next()) if(!q.id && q.size) ihu_log(L"[bluetooth]   CarPlay %s: %u",p.id ? L"without a cable" : L"by cable",q.at[0]); else if(p.id==1 && q.id==1) learn(q.at,q.size);
        }
        if(startedAt && (int)(GetTickCount()-startedAt)>10000) startedAt=0;    // it offers it once more
        offered=true; reach(Wanted);
    }
}
// The car does not tell its hotspot's channel. A computer in the hotspot saw 6, so that is told most of the time.
static U channelOf(U n) { static const u8 list[]={6,6,6,1,6,11,6,36,6}; return list[n%sizeof list]; }
static void tellWifi() {
    m.start(0x5703); m.word(1,net.name); m.word(2,net.key); m.one(3,2); m.one(4,channelOf(tries_)); m.send();
    ihu_log(L"[bluetooth] the phone is told the hotspot, channel %u",channelOf(tries_));
    asksWifi=false; told_=true; toldAt=GetTickCount(); toldChannel=channelOf(tries_); reach(Told);
}
static void tellStart() {
    m.start(0x4301);
    U at=m.open(1); m.word(0,net.name); m.word(1,net.key); m.one(2,channelOf(tries_)); for(U i=0;i<net.ips;i++) m.word(3,net.ip[i]); m.one(4,2); m.shut(at);
    m.four(2,net.port); m.word(3,net.mac); m.word(4,net.id); m.word(5,"950.7.1");
    m.send();
    ihu_log(L"[bluetooth] the phone is told to begin: port %u, %u addresses, try %u",net.port,net.ips,tries_+1);
    for(U i=0;i<net.ips;i++) { U a=0,b=0,dots=0; for(const char *s=net.ip[i];*s;s++) { if(*s=='.') { ++dots; a=b; b=0; } else b=b*10+(U)(*s-'0'); } ihu_log(L"[bluetooth]   the address ends with .%u.%u",a,b); }
    startedAt=GetTickCount()|1; toldAll=net.all; reach(Started);
}
// ready: the hotspot is known and on the air. at: what run() calls there. Without an address
// of ours it is not told to begin. As soon as there is one, or another one, it is told.
static void lead(bool ready,int at) {
    if(at==2) lived=true;
    if(!open_ || !link.up || link.dead || !link.trusted || at==2) return;
    const U t=GetTickCount();
    if(asksWifi && ready) { tellWifi(); return; }
    if(!ready || !net.ips || byName) return;
    if(told_ && !startedAt && (offered || t-toldAt>12000)) { tellStart(); return; }
    if(startedAt && !lived && toldAll!=net.all) { ihu_log(L"[bluetooth] our addresses are others now"); tellStart(); return; }
    if(startedAt && !lived && (int)(t-startedAt)>(at ? 60000 : 30000) && tries_<8) { ++tries_; if(channelOf(tries_)!=toldChannel) tellWifi(); tellStart(); }
}
static void messages(const u8 *p,U n) {
    if(n>sizeof text-textSize) { textSize=0; if(n>sizeof text) return; }
    memcpy(text+textSize,p,n); textSize+=n;
    U at=0;
    while(textSize-at>=6) {
        const U k=text[at+2]<<8|text[at+3];
        if(text[at]!=0x40 || text[at+1]!=0x40 || k<6) { at++; continue; }
        if(textSize-at<k) break;
        message(text+at,k); at+=k;
    }
    memmove(text,text+at,textSize-at); textSize-=at;
}
static void take(const u8 *b,U size) {
    const U control=b[4],n=size>9 ? size-10 : 0;
    const u8 *p=b+9;
    if(control&0x10) { ihu_log(L"[bluetooth] the phone puts an end to it"); link.dead=true; return; }
    if(control&0x80) {
        if(n>=10 && p[0]==1 && !(link.synced && link.up)) { const U most=p[2]<<8|p[3]; link.synced=true; link.seen=b[5]; link.most=most>10 ? most-10 : 1; }
        if(link.synced) packet(0x40,0,0,0);
    }
    if(control&0x40 && !link.up && link.syns && b[6]==link.sent) { link.up=true; reach(Answers); ihu_log(L"[bluetooth] the phone answers, packets up to %u",link.most); }
    if(control&0xa0 || !n || !link.up) return;
    if(!link.synced) { link.synced=true; link.seen=(u8)(b[5]-1); }
    if((u8)(b[5]-link.seen)!=1) { packet(0x40,0,0,0); return; }    // had it already: its receipt was late
    link.seen=b[5];
    packet(0x40,0,0,0);
    if(b[7]==10) messages(p,n);
}
static void feed(const u8 *p,U n) {
    while(link.on && n) {
        const U k=n<sizeof raw-rawSize ? n : (U)sizeof raw-rawSize;
        memcpy(raw+rawSize,p,k); rawSize+=k; p+=k; n-=k;
        U at=0;
        while(at<rawSize) {
            const u8 *b=raw+at; const U left=rawSize-at;
            U same=0; while(same<sizeof Marker && same<left && b[same]==Marker[same]) same++;
            if(same==sizeof Marker) { at+=same; if(!link.marked) { link.marked=true; syn(); } continue; }
            if(same==left) break;                         // the rest of it is still to come
            if(b[0]!=0xff || b[1]!=0x5a) { at++; continue; }
            if(left<9) break;
            const U size=b[2]<<8|b[3];
            if(sum(b,9) || size<9) { at++; continue; }
            if(left<size) break;
            if(size==9 || !sum(b+9,size-9)) { link.marked=true; take(b,size); }
            at+=size;
        }
        memmove(raw,raw+at,rawSize-at); rawSize-=at;
    }
}

// ---- the services
static const u8 Numbers[Services][16]={{0,0,0,0,0xde,0xca,0xfa,0xde,0xde,0xca,0xde,0xaf,0xde,0xca,0xca,0xff},      // iAP2, which the phone opens
    {0xec,0x88,0x43,0x48,0xcd,0x41,0x40,0xa2,0x97,0x27,0x57,0x5d,0x50,0xbf,0x1f,0xd3}};                             // "CarPlay is to be had here"
// ---- the car calls the phone. A paired iPhone looks for our service only while it connects by itself, and the car does not answer it then: when
// the car itself came to the phone, it did not open our line (its own log, logi58 to logi71). But every iPhone has a service of its own for this,
// one number below ours, and the car may open that; LIVI does it like this. How it is done was read out of btapi4.dll and of NEventWatcher.exe, which
// calls phones in the same way (0x82510 to 0x825e8): the phone's address is made known, which gives a handle, 0x81 says that it was known already,
// and the handle is called, with the same size of parts and the same security as for our services, no names, and the answer comes as an event.
// Whose address: the phone tells its own when it offers CarPlay (0x4300). It is kept in the app's own folder (bluetooth.cpp) and is in no report. The radio is
// not asked for its list of phones: that brought none (logi65).
static const u8 Theirs[16]={0,0,0,0,0xde,0xca,0xfa,0xde,0xde,0xca,0xde,0xaf,0xde,0xca,0xca,0xfe};
static void (*risky)(bool);                               // a call goes out for the first time in this run; all went well
static U calls,callAt,calledAt; static bool calling;
static U later() { return (GetTickCount()+(calls<ManyCalls ? NextCall : RareCall))|1; }
static void call() {
    if(!known || !api.connect || !api.device || !up || open_ || lived) return;
    const U t=GetTickCount();
    if(!callAt) callAt=(t+FirstCall)|1;
    if(calling) {
        if((int)(t-calledAt)<(int)Patience) return;
        api.close(channel[Call]); calling=false; callAt=later();
        if(calls<=3) ihu_log(L"[bluetooth] the phone has not answered call %u",calls);
        return;
    }
    if((int)(t-callAt)<0) return;
    if(!calls && risky) risky(true);
    U handle=~0u; const int k=api.know(whose,0,&handle);
    ++calls; calledAt=t; callAt=later();
    if((k && k!=0x81) || handle==~0u) { if(calls<=3) ihu_log(L"[bluetooth] the radio does not take the phone's address: %d",k); return; }
    channel[Call]=0;
    const int e=api.connect(user,Uuid,0,Theirs,handle,L"",L"",L"",Frame,0,Security,Ours+Call,&channel[Call]);
    if(calls<=3 || !(calls%10)) ihu_log(L"[bluetooth] the car calls the phone, call %u: %d (2 is under way)",calls,e);
    calling=e==2 || !e;
}
static void down() {
    if(!up) return;
    if(calling) { api.close(channel[Call]); calling=false; }
    const int c=open_ ? api.close(channel[current]) : 0;
    int s=0; for(U i=Services;i--;) if(service[i]) s|=api.endService(user,service[i]);
    const int u=api.endUser(user),e=api.cleanup();
    up=open_=false; link.on=false;
    ihu_log(L"[bluetooth] the services are taken away: %d %d %d %d",c,s,u,e);
}
static bool bringUp() {
    U step=1,record=0;
    user=0; memset(service,0,sizeof service); memset(channel,0,sizeof channel);
    __atomic_store_n(&out,__atomic_load_n(&in,__ATOMIC_ACQUIRE),__ATOMIC_RELEASE);
    int e=api.startup();
    if(!e) {
        step=2; e=api.addUser(onEvent,&user);
        if(e) api.cleanup();
        else {
            up=true;
            for(U i=0;i<Services;i++) {
                step=3; int k=api.addChannel(user,Frame,0,Ours+i,&service[i],&channel[i],Security,Credits);
                if(!k) { step=4; k=api.addRecord(Uuid,0,service[i],Numbers[i],i ? L"CarPlay" : L"Wireless iAP",L"",L"",0,&record); }
                ihu_log(L"[bluetooth] service %u, step %u: %d",i,step,k);
                if(!i) e=k;                               // the second one only helps
                if(k && !i) break;
            }
            if(e) down();
        }
    }
    code=(U)e;
    ihu_log(L"[bluetooth] services: step %u of 4, %d (0 is good)",step,e);
    return !e;
}
static void handle(const Event &v) {
    if(v.kind!=Data) ihu_log(L"[bluetooth] service %u (2: our call): %s, state %d, kind %u",v.which,v.kind==Asks ? L"a phone asks" : v.kind==Open ? L"open" : v.kind==Closed ? L"closed" : L"something else",v.state,v.kind);
    if(v.kind==Asks) {
        const int e=open_ && v.which!=current ? api.reject(channel[v.which]) : api.accept(channel[v.which]);
        ihu_log(L"[bluetooth] answered: %d (0 is good, 2 under way)",e);
    } else if(v.kind==Open) {
        // The phone and the car at the same time: one line is enough
        if(open_ && v.which!=current) { if(v.which==Call) { api.close(channel[Call]); calling=false; } return; }
        if(v.which==Call) calling=false; else if(calling) { api.close(channel[Call]); calling=false; }
        open_=true; current=v.which; reach(Opened); begin();
        if(calls && risky) risky(false);
        if(v.which!=Call) describe(channel[v.which]);
    } else if(v.kind==Closed) { if(v.which==Call && !(open_ && current==Call)) { if(calling && calls<=3) ihu_log(L"[bluetooth] the phone does not take the call"); calling=false; callAt=later(); return; } if(v.which==current) { open_=false; link.on=false; } }
    else if(v.kind==Data && open_ && v.which==current) {
        heardAt=GetTickCount();
        feed(v.d,v.n);
        if(open_ && api.byCredit(channel[current])) api.credit(channel[current],1);
    }
}
// Until stop, or nobody has come to the receiver for so long. told: how it stands, twice a second at least.
// ready: see lead(). there: 0 the phone has not come to the receiver, 1 it has been there, 2 it is there now
template<class Stop,class Tell,class Ready,class There> static void run(Stop stop,Tell told,Ready ready,There there) {
    static Event v;
    U began=GetTickCount(); const U first=began; U closedAt=0,tries=0,lostSeen=0; bool was=false,fell=false;
    calls=callAt=calledAt=0; calling=lived=false;
    best=Starting; told();
    if(library()) {
        while(!stop() && GetTickCount()-began<Limit) {
            if(!up) { if(!bringUp()) { if(++tries==(GetTickCount()<180000 ? 30u : 5u)) break; told(); for(U i=0;i<20 && !stop();i++) Sleep(100); continue; } reach(Waiting); tries=0; closedAt=0; was=false; }
            while(__atomic_load_n(&in,__ATOMIC_ACQUIRE)!=out) { memcpy(&v,&ring[out%Room],sizeof v); __atomic_store_n(&out,out+1,__ATOMIC_RELEASE); handle(v); }
            const U l=__atomic_load_n(&lost,__ATOMIC_RELAXED); if(l!=lostSeen) { lostSeen=l; ihu_log(L"[bluetooth] %u events are lost",l); }
            const int at_=there();
            if(was && !open_) closedAt=GetTickCount()|1;
            if(open_) closedAt=0;
            // The car lets go of the phone while CarPlay is on (release.h). What was made here is made anew afterwards: it may be gone with that
            if(at_==2 && was && !open_) fell=true;
            if(at_!=2 && fell) { fell=false; if(!open_) closedAt=GetTickCount()|1; }
            was=open_;
            const int at=at_;
            pump(); tick(); lead(ready(),at); if(ready() && !at) call(); told();
            if(at==2) { began=GetTickCount()-Limit+90000; closedAt=0; }    // when it has left, it may come again for so long
            if(open_ && best>=Answers && best<Wanted && (int)(GetTickCount()-heardAt)>45000) { ihu_log(L"[bluetooth] the phone says nothing more"); break; }
            if(closedAt && at!=2 && (int)(GetTickCount()-closedAt)>10000) down();    // made anew: whether it goes on listening is not known
            Sleep(50);
        }
        down();
        if(calls && risky) risky(false);
    }
    ihu_log(L"[bluetooth] end after %u s: step %u of 9, error %u",(GetTickCount()-first)/1000,best,code);
}
}
