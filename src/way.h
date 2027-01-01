#pragma once
// Without a cable: the way from the radio to the phone. The phone comes to us through the car's connectivity module, and all guests of the hotspot
// then have the module's address here. A line that the phone has opened works both ways, but what we send by ourselves to that address stays in the module: in logi77 and logi78
// the phone answered none of our questions for the time, and its own log had 0 packets from our microphone while 554 had gone out.
// So such packets go to the address that the phone has in the hotspot (lever.h has made a route there), and leave by the address the phone came to, because it listens only to that one.
// The phone names its address in its requests. If it does not, or does not answer there, all addresses of the hotspot are asked for the time at the phone's own port: only the phone answers.
#include "sock.h"
namespace way {
using u8=unsigned char; using U=unsigned; using Big=unsigned long long;
enum : U { Behind=0, Own=1, Plain=2 };                    // to the address we see; to the phone's own, from the address it came to; the same, from the one the radio picks
#ifdef HOST
enum : U { Net=127u<<24, First=1 };
static bool shut;                                         // the test's module: nothing gets through to the address we see
#else
enum : U { Net=192u<<24|168u<<16|55u<<8, First=2 };       // .1 is the hotspot itself
#endif
enum : U { Patience=3000, Rest=10000, Rounds=3, AtOnce=4 };
static sock::S line=sock::None;                           // bound to the address that the phone came to
static sock::Address behind; static volatile U phone;     // the phone's own address, 0: not known
static U port,kind,began,next,round,restAt; static bool on,answered; static int fault;
static U ip(const sock::Address &a) { return (U)a.b[4]<<24|(U)a.b[5]<<16|(U)a.b[6]<<8|a.b[7]; }
static sock::Address address(U v,U to) { sock::Address a=sock::any(); for(int i=0;i<4;i++) a.b[4+i]=(u8)(v>>(24-8*i)); sock::setPort(a,to); return a; }
static bool guest(U v) { return (v&0xffffff00u)==Net && (v&255)>=First && (v&255)<255; }
// rtsp://192.168.55.8/1234. 0: no such address in it
static U named(const char *s,U n) {
    U i=0;
    while(i+3<=n && memcmp(s+i,"://",3)) i++;
    if(i+3>n) return 0;
    i+=3;
    U v=0;
    for(U part=0;part<4;part++) {
        U one=0,digits=0;
        while(i<n && s[i]>='0' && s[i]<='9' && digits<3) { one=one*10+(U)(s[i++]-'0'); digits++; }
        if(!digits || one>255 || (part<3 && (i>=n || s[i++]!='.'))) return 0;
        v=v<<8|one;
    }
    return i==n || s[i]=='/' || s[i]==':' ? v : 0;
}
static void end() { if(line!=sock::None) sock::close(line); line=sock::None; on=answered=false; phone=0; }
// here: our end of the phone's line. time: where the phone answers for the clock. ownPort: one of ours that the firewall knows
static void begin(const char *path,U size,const sock::Address &from,sock::Address here,U time,U ownPort) {
    end();
    on=true; behind=from; port=time; kind=Own; began=GetTickCount(); next=First; round=restAt=0; fault=0;
    const U v=named(path,size);
    if(guest(v)) { phone=v; ihu_log(L"[way] the phone says it is .%u in the hotspot",v&255); }
    else ihu_log(L"[way] the phone does not say where it is: %s",!v ? L"no address" : v==ip(here) ? L"it names ours" : L"another network");
    sock::setPort(here,ownPort);
    line=ip(here) ? sock::raw(true) : sock::None;
    if(line!=sock::None && !sock::bind(line,here)) { fault=sock::fault(); sock::close(line); line=sock::None; }
    if(line==sock::None) { kind=Plain; ihu_log(L"[way] no socket of its own, error %d",fault); }
}
static bool send(U by,sock::S any,const void *p,U n,const sock::Address &to) {
#ifdef HOST
    if(by==Behind && shut) return true;
#endif
    if(by==Own && line==sock::None) return false;
    const bool good=sock::sendTo(by==Own ? line : any,p,n,to)==(int)n;
    if(!good && on) { const int e=sock::fault(); if(e!=fault) { fault=e; ihu_log(L"[way] way %u: not sent, error %d",by,e); } }
    return good;
}
// What we send by ourselves, the microphone: to the same port of the phone, by the way that works
static bool give(sock::S any,const void *p,U n,const sock::Address &to) {
    if(!on || !phone) return send(Behind,any,p,n,to);
    return send(kind,any,p,n,address(phone,(U)to.b[2]<<8|to.b[3]));
}
// A question for the time. Its own time says who was asked and how, and the answer brings that back.
static void ask(sock::S any,U host,U by,Big now) {
    u8 p[32]={0x80,210,0,7};
    now=(now&~0xffffull)|by<<8|(host&255);
    for(int i=0;i<8;i++) p[24+i]=(u8)(now>>(56-8*i));
    send(by,any,p,sizeof p,address(host,port));
}
static void second(sock::S any,Big now) {
    if(!on || !port || !phone) return;
    if(answered) { ask(any,phone,kind,now); return; }
    ask(any,phone,Own,now); ask(any,phone,Plain,now);
}
static void look(sock::S any,Big now) {
    const U t=GetTickCount();
    if(!on || !port || answered || round>=Rounds || t-began<Patience || (restAt && t-restAt<Rest)) return;
    if(next==First) ihu_log(L"[way] no answer: all of the hotspot is asked, round %u",round+1);
    for(U i=0;i<AtOnce && next<255;i++,next++) { ask(any,Net|next,Own,now); ask(any,Net|next,Plain,now); }
    if(next>=255) { next=First; ++round; restAt=t|1; }
}
// sent: what the answer brings back. False: that was not one of these questions
// (the mark in its last bits may put it ahead of the clock by a moment)
static bool heard(Big sent,Big now) {
    const U by=(U)(sent>>8)&255,host=(U)sent&255;
    if(!on || (by!=Own && by!=Plain) || !guest(Net|host) || (now+0x10000-sent)>>32>2) return false;
    if(!answered || (by==Own && kind!=Own)) { answered=true; phone=Net|host; kind=by; ihu_log(L"[way] the phone answers at .%u, %s, after %u ms",host,by==Own ? L"from the address it came to" : L"from the address the radio picks",GetTickCount()-began); }
    return by==kind && (phone&255)==host;
}
}
