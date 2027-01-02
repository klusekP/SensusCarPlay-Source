#pragma once
#include "dtd.h"

// Decoder -> DTD: exchange one slot index, never copy pixels. A published
// slot belongs to the worker until superseded before pickup, or released
// after the final COM reference. Only the decoder calls OMX_FillThisBuffer.
namespace hw { namespace worker {
struct Frame {
    U stride,rows,tag;
};
static Frame frames[32];
static Counter pending,returned,ready,done,lastShown;
static HANDLE thread,wake;
static U slots;
static bool sent;
static bool safe=true;

static U index(Buffer *b) {
    for(U i=0;i<slots;i++) if(motion.slots[1][i]==b) return i;
    return slots;
}
static U release(Buffer *b) {
    const U i=index(b);
    if(i==slots) return 114;
    const U bit=1u<<i;
    return (__atomic_fetch_or(&returned.value,bit,__ATOMIC_RELEASE)&bit)?114:0;
}
static DWORD run(void*) {
    bool valid=true;
    while(layer::want.get() && !layer::failed.get()) {
        dtd::poll();
        if(!dtd::opened) break;
        if(dtd::qualified && !ready.get()) ready.put(1);
        const U slot=pending.take();
        if(slot) {
            const U i=slot-1;
            const Frame f=frames[i];
            Buffer *b=motion.slots[1][i];
            if(!dtd::push(b,f.stride,f.rows,f.tag)) {
                // A failed Receive can still hold a sample. Disconnect before
                // publishing its slot, even on cancellation during Receive.
                if(!dtd::stop() || dtd::heldCount() || release(b)) valid=false;
                break;
            }
            lastShown.put(slot);
        }
        if(dtd::recycle(slots,release)) { valid=false; break; }
        // Check for releases even on a static screen. The event wakes a
        // sleeping worker immediately and coalesces multiple publications.
        if(!pending.get() && WaitForSingleObject(wake,dtd::outstanding?2:10)==~0u) {
            dtd::abortRender(L"worker wait"); break;
        }
    }
    ready.put(0);
    if(!dtd::stop() || dtd::recycle(slots,release) || !dtd::finish()) valid=false;
    if(!valid) layer::failed.put(1);
    safe=valid;
    done.put(1);
    return 0;
}

// Everything below runs on the OMX thread. No worker handle is closed until
// the thread has exited. On a timeout leave the OMX allocation intact.
static bool join() {
    if(!thread) return true;
    SetEvent(wake);
    if(WaitForSingleObject(thread,2000)!=0) {
        layer::failed.put(1);
        return dtd::error(L"worker still running");
    }
    CloseHandle(thread); CloseHandle(wake);
    thread=wake=nullptr;
    U last=pending.take();
    if(last && release(motion.slots[1][last-1])) safe=false;
    if(safe) layer::workerBusy.put(0);
    return safe;
}
static bool finish() {
    if(!thread) return safe;
    layer::want.put(0);
    const bool ok=join();
    if(ok) returned.put(0); // OMX Session::close now frees all the slots.
    return ok;
}
static U recycle(Component *c,U count) {
    if(!thread && layer::want.get() && !layer::failed.get()) {
        layer::workerBusy.put(1);
        lastShown.put(0); slots=count; sent=false;
        done.put(0); safe=false;
        wake=CreateEventW(nullptr,0,0,nullptr);
        if(wake) thread=CreateThread(nullptr,0,run,nullptr,0,nullptr);
        if(!thread) {
            if(wake) CloseHandle(wake);
            wake=nullptr;
            safe=true;
            layer::workerBusy.put(0);
            layer::failed.put(1);
            dtd::error(L"worker start");
            return 0;
        }
    }
    if(!thread) return 0;
    if(done.get() && !join()) return 114;
    U mask=returned.take();
    for(U i=0;mask;i++,mask>>=1) if(mask&1) {
        // The last DTD sample belongs to the decoder again. Save it before
        // refilling, only on departure and only if Qt has no newer picture.
        const U leave=layer::freezeAt.get();
        if(leave && lastShown.get()==i+1 && !layer::want.get() && motion.takes.get() &&
           !motion.ready.get() && frames[i].tag==layer::freezeTag.get() && GetTickCount()-leave<250) {
            layer::freezeAt.put(0);
            motion.outputTag=frames[i].tag;
            motion.publish(motion.slots[1][i],frames[i].stride,frames[i].rows,false,true);
        }
        U err=give(c,motion.slots[1][i]);
        if(err) return err;
    }
    return 0;
}
static bool submit(Buffer *b,U stride,U rows) {
    if(!thread || !ready.get() || !layer::want.get() || layer::failed.get()) return false;
    // A previous VideoConfig can still be in the decoder on a resize.
    if(layer::target.get() && (motion.outputTag!=shared::tag() ||
       (motion.outputTag && (motion.outputTag&3)!=layer::target.get()))) return false;
    const U i=index(b);
    if(i==slots) { layer::failed.put(1); return false; }
    frames[i]={stride,rows,motion.outputTag};
    // One ordinary Qt texture survives opening the video plane. Pack it
    // before lending this same picture to DTD, never import a DTD loan.
    if(!sent && layer::target.get()) {
        const bool ok=motion.publish(b,stride,rows,false,true);
        if(!ok) { layer::failed.put(1); return false; }
    }
    const U old=__atomic_exchange_n(&pending.value,i+1,__ATOMIC_ACQ_REL);
    sent=true;
    if(old) {
        if(release(motion.slots[1][old-1])) layer::failed.put(1);
    }
    if(!SetEvent(wake)) layer::failed.put(1);
    return true;
}
} }
