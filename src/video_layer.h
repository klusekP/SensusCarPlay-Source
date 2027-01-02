#pragma once
// The GUI owns Route. Only the render worker talks to the video surface.
// Qt covers it until a real change of the hardware buffer is observed.
namespace layer {
static Counter enabled,config,duReady,keyFrame,heartbeat,target,want,active,failed;
static Counter workerBusy,transparent,freezeAt,freezeTag,flipped,nativeCount,duChange;
struct Route {
    U area,tag,epoch,entered,attempt,observed,checkAt,countAt;
    bool tried,blocked;
    void cancel() {
        if(active.get() && want.get()) { freezeTag.put(tag); freezeAt.put(GetTickCount()); }
        want.put(0);
        if(area) keyFrame.put(1);
        area=0; tried=blocked=false;
    }
    void fallback() {
        want.put(0); blocked=true; keyFrame.put(1);
    }
    void tick(U now,U place,U stamp,bool eligible) {
        const U c=config.get();
        if(area!=place || tag!=stamp || epoch!=c) {
            cancel(); area=place; tag=stamp; epoch=c; entered=now;
            if(area) keyFrame.put(1);
        }
        if(!area || !c) return;
        heartbeat.put(now);
        if(!eligible) { if(tried) cancel(); return; }
        if(!tried && !workerBusy.get() && !active.get() && duReady.get() && now-entered>=40) {
            target.put(area); failed.put(0); flipped.put(0); freezeAt.put(0);
            tried=true; attempt=now; checkAt=0; want.put(1);
        }
        if(!tried || blocked) return;
        if(failed.get() || !want.get() || !duReady.get() || (!flipped.get() && now-attempt>=10000))
            return fallback();
        if(!flipped.get()) return;
        // A still picture is fine. New samples without a flip are not.
        const U change=duChange.get();
        if(!checkAt || observed!=change) {
            observed=change; checkAt=now; countAt=nativeCount.get();
        } else if(now-checkAt>=750 && nativeCount.get()-countAt>=8) fallback();
    }
};
}
