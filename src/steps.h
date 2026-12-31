#pragma once
// The order in which the wireless test goes on. iOS looks for the internet in the car's hotspot when it joins it. If there is none yet, the network
// of a car that it knows is good for CarPlay only from then on, has no way to our address, and iOS does not look again before it joins anew
// (logi66: it had joined before the car's SIM was online, and each knock ended with "no route to host"; logi68: joined anew, and it came at once).
// So: first the car has to be online. Then the hotspot is switched off and on (hotspot.h), which makes the phone join anew. Should the car not do
// that, the driver switches the phone's Wi-Fi off and on and says so. The source of the internet is switched only when the phone has had time to
// join and to look. An empty hotspot is switched as well: it may be off the air though the car says that it is on (logi72). No pairing anew is needed for any of this: in logi66 a phone that was paired opened its line for CarPlay again and again.
// But nobody is kept waiting for that any more: only the hotspot is needed. A phone that has been here remembers for hours that the hotspot is good, does not
// look again when it joins, and takes the way to us also while the car is offline (all of logi69 to logi73). When it does not come, all is put back and
// done once more: failed(), again(), lever::anew. In logi74 one of three did not come, and the app then waited for an internet that never came. A phone that
// comes does so 0.2 s after it was told, so 12 s are enough to know. For a new phone the car's internet, if there is one, is up by the second or third time.
namespace steps {
using U=unsigned;
enum : U { Online=0, Again=1, Wifi=2, Phone=3, Go=4 };    // what is waited for
enum : U { Join=12000, Settle=5000, Short=2500, Late=12000, Blind=30000 };   // ms: from joining to go; the same when it is seen that it joined: the phone took the car's Wi-Fi as its first network a second later (logi71); without seeing it
enum : U { Rounds=5 };
// In a car with a slow SIM (3G) 2.0.11 did not connect once in three runs, each of two or three rounds: the source was switched 5 to 7 s after the phone
// had joined the hotspot, and from the second round on the car was still offline from the round before. The one session of that car, with 2.0.10, had the
// car online first and 26 s between joining and the switch. So here the car's own internet is waited for again, though not for ever, and a phone that
// is seen to join gets more time to look before the source is switched.
enum : U { Wait=25000, Look=15000 };                      // ms: for the car to be online; from joining to go, when it is seen that it joined
static U now,since,saidAt,times,inAt,goAt,round; static bool self,left,quick;      // quick: the phone has been here
static void begin() { now=Online; since=saidAt=times=inAt=goAt=0; self=left=false; }
static void again() { ++round; begin(); quick=false; }          // from now on with more time to look
// It was told our address at startedAt, and nobody has come to our door
static bool failed(U t,U startedAt,bool door) { return round+1<Rounds && now==Go && startedAt && (int)(startedAt-goAt)>=0 && !door && (int)(t-startedAt)>(int)Late; }
// The phone may be told the hotspot's name
static bool open() { return now>=Wifi; }
// For the driver: 0 getting ready, 1 begins, 2 its hotspot goes off and on, 3 the phone's Wi-Fi by hand, 4 waits for the phone, 5 it is on its way.
// plain: the car needs none of the steps before the phone
static U stage(bool waiting,bool plain) { return now==Go ? 5 : plain ? 4 : waiting ? now+1 : 0; }
// Nobody can ask the radio for its paired phones safely (2.0.2), so it is seen by this: the phone was waited for so long, and did not come
enum : U { Patient=45000 };
static bool pair(U t,U stage,bool line) {
    static U at;
    if(stage!=4 || line) { at=0; return false; }
    if(!at) at=t|1;
    return (int)(t-at)>(int)Patient;
}
// waiting: lever.h is ready and waits. online: 1, 0, -1 not known. again: hotspot.h, 1 to be switched off and on, 2 it is off, 3 told to go on, 4 on
// again, 5 it did not go off. devices: how many are in the hotspot, as the car says. line: the phone was told the hotspot over a line that is open,
// at toldAt. done: the driver's button. Returns what is new for the screen, 0: nothing
static U step(U t,bool waiting,int online,volatile U &again,U devices,bool line,U toldAt,volatile U &done) {
    if(!waiting || now==Go) return 0;
    if(!since) since=t|1;
    if(now==Online) {
        done=0;
        if(online!=1 && (int)(t-since)<(int)Wait) return 0;
        ihu_log(L"[steps] the car is online: %d (-1: it does not tell), waited for %u ms, round %u",online,t-since,round+1);
        ++times; now=Again; left=false; again=1; return 50;
    }
    if(now==Again) {
        if(again==5) { now=Wifi; done=0; return 48; }
        if(again>1 && !devices) left=true;
        if(again!=4) return 0;
        now=Phone; self=true; inAt=0; saidAt=t; ihu_log(L"[steps] the hotspot is on again, devices %u",devices);
        return 51;
    }
    if(now==Wifi) {
        if(!done) return 0;
        now=Phone; self=false; saidAt=t; ihu_log(L"[steps] the phone's Wi-Fi was switched off and on");
        return 49;
    }
    if(self) {                                             // counted from when it is seen to join, if the car tells
        if(!devices) { left=true; inAt=0; } else if(left && !inAt) { inAt=t|1; ihu_log(L"[steps] a device has joined, after %u ms",t-saidAt); }
    }
    const U settle=quick ? Short : Settle;                 // the switch itself takes three seconds more
    const bool in=!self ? (int)(t-saidAt)>(int)Join : inAt ? (int)(t-inAt)>(int)Look : (int)(t-saidAt)>(int)(left ? 2*Blind : Blind);      // seen to leave and not to come: twice as long
    if(line && in && (int)(t-toldAt)>(int)(self && devices ? settle : Join)) { now=Go; goAt=t|1; ihu_log(L"[steps] the phone had time to join"); }
    return 0;
}
}
