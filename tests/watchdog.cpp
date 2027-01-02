#include <cassert>
#include <cstdio>
#include <initializer_list>
#include "../src/watchdog.h"
using namespace watchdog;
int main() {
    for(unsigned base:{0u,0xfffffff0u}) {
        Policy p;
        assert(p.observe(base,1)==None);
        assert(p.observe(base+Policy::Stall-1,1)==None);
        assert(p.observe(base+Policy::Stall,1)==Recover);
        assert(p.observe(base+Policy::Stall+1,1)==None);
        assert(p.observe(base+Policy::Stall+2,2)==None);
        assert(p.observe(base+2*Policy::Stall+2,2)==Recover);
        assert(p.observe(base+2*Policy::Stall+3,3)==None);
        assert(p.observe(base+3*Policy::Stall+3,3)==Stop);
        assert(p.observe(base+4*Policy::Stall,4)==None);

        Policy hard;
        assert(hard.observe(base,0)==None);
        assert(hard.observe(base+Policy::Stall,0)==Recover);
        assert(hard.observe(base+Policy::Hard,0)==Stop);

        Policy stable;
        assert(stable.observe(base,0)==None);
        assert(stable.observe(base+Policy::Stall,0)==Recover);
        unsigned beat=1;
        for(unsigned t=Policy::Stall+1;t<=Policy::Stall+Policy::Healthy+1000;t+=100)
            assert(stable.observe(base+t,beat++)==None);
        assert(stable.attempts==0);
    }
    Monitor m;
    m.poll(0); m.poll(Policy::Stall);
    m.poll(Policy::Hard);
    assert(m.take()==Stop && m.take()==None);
    m.finish(); assert(m.done());
    puts("OK");
}
