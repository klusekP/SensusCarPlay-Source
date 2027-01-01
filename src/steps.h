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
// In logi80 the phone had been restarted. From then on it looked for the internet each time it joined, found none ("HostnameError"), kept the hotspot for CarPlay
// only and had no way to our address. One good look does not make it remember (logi81). And with the SIM online the module refused the switch in two of three runs there,
// while it took each one without. So nobody waits for the internet now, and the order is turned round (after): first the way to the radio is opened, then the hotspot goes
// off and on, and when the phone looks for the internet the radio answers itself (questions.h). Each second round goes the old way, if the car is online.
// Off and on only when it is needed: iOS looks once when it joins, and a phone that has found nothing does not look again before it joins anew. But one that still knows the
// hotspot as good, or that joins only now, comes without that. So in the first round it is told our address at once, and comes 0.2 s later or not at all (Try).
// In logi83 being told made two of four phones look for the internet once more, 2 s later, without joining anew. They got their page, but their knock was over by then, and
// nobody told them again. So a phone that has looked after it was told is told once more, here and later on. And nobody is told before the radio can answer.
// Another one came, proved itself, was quiet for 7 s and left before CarPlay began: that one is told again too, some times (Back).
enum : U { Ask=5000, Come=4000, Prepared=8000, Back=6000, Backs=3 };      // ms: from being told to looking; from having looked to coming; for the answers to be ready; between two times
enum : U { Joining=8000, Trial=20000, NoLine=10000 };   // ms: from joining to looking; for all of it; for the phone's line to open
enum : U { Look=15000, Stuck=30000 };                     // ms: from joining to go, when it is seen that it joined; for the module to take the switch
enum : U { Plain=0, Open=1, Turn=2, Look_=3, Told=4, Try=5 };    // late, once the switch is made first: the way is waited for, the hotspot goes off and on, the phone joins and looks, it may be told the address
static U now,since,saidAt,times,inAt,goAt,round,late,tryAt,turns,used,goneAt,backs; static bool came; static bool self,left,quick;      // quick: the phone has been here
static void begin() { now=Online; since=saidAt=times=inAt=goAt=late=tryAt=goneAt=backs=0; came=false; self=left=false; }
static void again() { ++round; begin(); quick=false; }          // from now on with more time to look
// and our address
static bool may() { return !late || late>=Told; }
// It was told our address at startedAt, and nobody has come to our door
static bool failed(U t,U startedAt,bool door) { return round+1<Rounds && now==Go && may() && late!=Try && startedAt && (int)(startedAt-goAt)>=0 && !door && (int)(t-startedAt)>(int)Late; }
// The phone may be told the hotspot's name
static bool open() { return now>=Wifi && late!=Turn; }
// The module does not take the switch: another round
static bool stuck(U t) { return round+1<Rounds && now==Go && late==Open && (int)(t-goAt)>(int)Stuck; }
// For the driver: 0 getting ready, 1 begins, 2 its hotspot goes off and on, 3 the phone's Wi-Fi by hand, 4 waits for the phone, 5 it is on its way.
// plain: the car needs none of the steps before the phone
static U stage(bool waiting,bool plain) { return now==Go ? (late==Turn ? 2 : late==Open || late==Look_ ? 4 : 5) : plain ? 4 : waiting ? now+1 : 0; }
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
        const bool first=!(round&1) || online!=1;
        ihu_log(L"[steps] the car is online: %d (-1: it does not tell), round %u, %s",online,round+1,first ? L"the way to the radio first" : L"the hotspot first");
        if(first) { now=Go; late=Open; goAt=t|1; return 0; }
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
// The rest of the other order, once the switch is made. way: the way to the radio is open and the module has taken the switch. looked: when the radio last
// answered a phone that looked for the internet, 0 never. startedAt: when the phone was last told our address, 0 never. up: it is at our door now. live: CarPlay has begun. ready: the radio can answer. Returns what is new for the screen
static U after(U t,bool way,volatile U &again,U devices,U looked,U startedAt,bool up,bool live,bool ready) {
    if(now!=Go) return 0;
    const bool door=up || live;
    if((late==Try || late==Told) && !door && startedAt && looked && looked!=used && (int)(looked-startedAt)>0 && (int)(t-looked)>500) {
        used=looked; ++turns; ihu_log(L"[steps] the phone has looked for the internet after it was told: it is told once more");
        return 0;
    }
    if(late==Told && !live) {
        if(up) { came=true; goneAt=0; }
        else if(came && !goneAt) goneAt=t|1;
        else if(came && backs<Backs && (int)(t-goneAt)>(int)(backs ? Back : 2000)) { ++backs; ++turns; goneAt=t|1; ihu_log(L"[steps] the phone has left before CarPlay began: it is told once more, %u",backs); }
        return 0;
    }
    if(late==Open) {
        if(!way || (!ready && (int)(t-goAt)<=(int)Prepared)) return 0;
        if(!round) { late=Try; tryAt=t|1; inAt=0; left=!devices; ihu_log(L"[steps] the way is open, the phone is tried without switching the hotspot, devices %u",devices); return 0; }
        late=Turn; left=false; again=1; return 50;
    }
    if(late==Try) {
        if(door) { late=Told; came=up; ihu_log(L"[steps] the phone has come after %u ms, the hotspot stays as it is",t-tryAt); return 0; }
        if(left && devices && !inAt) inAt=t|1;
        const bool told=startedAt && (int)(startedAt-tryAt)>=-1,found=looked && (int)(looked-tryAt)>=0;
        const bool waits=(told ? (int)(t-startedAt)<=(int)Ask : (int)(t-tryAt)<=(int)NoLine) || (found && (int)(t-looked)<=(int)Come) || (left && (inAt ? (int)(t-inAt)<=(int)Joining : true));
        if(waits && (int)(t-tryAt)<=(int)Trial) return 0;
        ihu_log(L"[steps] the phone does not come (told %u, has looked for the internet %u, devices %u): the hotspot goes off and on",(U)told,(U)found,devices);
        late=Turn; left=false; again=1; return 50;
    }
    if(late==Turn) {
        if(again>1 && again<4 && !devices) left=true;
        if(again<4) return 0;
        late=Look_; inAt=0; saidAt=t|1; ihu_log(L"[steps] the hotspot is on again (%u, 4 is good), devices %u, the way open: %u",again,devices,(U)way);
        return 51;
    }
    if(late!=Look_) return 0;
    if(!devices) { left=true; inAt=0; } else if(left && !inAt) { inAt=t|1; ihu_log(L"[steps] a device has joined, after %u ms",t-saidAt); }
    const bool found=looked && (int)(looked-saidAt)>=0 && (int)(t-looked)>500;
    if(!found && (inAt ? (int)(t-inAt)<=(int)Look : (int)(t-saidAt)<=(int)(left ? 2*Blind : Blind))) return 0;
    late=Told; goAt=t|1; ++turns; used=looked;                          // told before the hotspot went off: does not count, it is told once more
    ihu_log(L"[steps] the phone %s",found ? L"has looked for the internet, and the radio has answered" : L"had time to join, it has not asked the radio");
    return 0;
}
}
