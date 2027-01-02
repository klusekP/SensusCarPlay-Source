#pragma once
// One observer on a separate thread, one owner of the receiver's session. Never
// close a socket or call the radio from the observer: the owner may be in a
// native call. Time is unsigned milliseconds and may wrap.
namespace watchdog {
enum Action : unsigned { None, Recover, Stop };
struct Policy {
    enum : unsigned { Stall=10000, Hard=30000, Healthy=60000, Attempts=2 };
    unsigned last=0, changed=0, healthyAt=0, attempts=0;
    bool started=false, reported=false, stopped=false;

    Action observe(unsigned now,unsigned beat) {
        if(stopped) return None;
        if(!started) {
            started=true; last=beat; changed=healthyAt=now;
            return None;
        }
        if(beat!=last) {
            if(reported || now-changed>=Stall) healthyAt=now;
            last=beat; changed=now; reported=false;
            if(now-healthyAt>=Healthy) attempts=0;
            return None;
        }
        if(now-changed>=Hard || (!reported && now-changed>=Stall && attempts>=Attempts)) {
            stopped=true;
            return Stop;
        }
        if(!reported && now-changed>=Stall) {
            reported=true; ++attempts; healthyAt=now;
            return Recover;
        }
        return None;
    }
};

// All fields exchanged with the worker are atomic, but the policy itself
// belongs to the observer alone. Stop may replace a pending recovery, never
// the reverse. A heartbeat is a sequence number, not a media packet count:
// silence, a still picture, and an unplugged phone are all healthy.
struct Monitor {
    unsigned beat=0, request=0, ending=0;
    Policy policy;
    void pulse() { __atomic_add_fetch(&beat,1u,__ATOMIC_RELEASE); }
    void poll(unsigned now) {
        const Action a=policy.observe(now,__atomic_load_n(&beat,__ATOMIC_ACQUIRE));
        if(a==Stop) __atomic_store_n(&request,(unsigned)Stop,__ATOMIC_RELEASE);
        else if(a==Recover) {
            unsigned expected=None;
            __atomic_compare_exchange_n(&request,&expected,(unsigned)Recover,false,__ATOMIC_RELEASE,__ATOMIC_RELAXED);
        }
    }
    Action take() { return (Action)__atomic_exchange_n(&request,(unsigned)None,__ATOMIC_ACQ_REL); }
    void finish() { __atomic_store_n(&ending,1u,__ATOMIC_RELEASE); }
    bool done() const { return __atomic_load_n(&ending,__ATOMIC_ACQUIRE)!=0; }
};
}
