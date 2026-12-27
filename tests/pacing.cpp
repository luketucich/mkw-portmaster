#include <gcrt/rgsp_pacing.hpp>
#include <cassert>
#include <cstdio>
#include <initializer_list>
int main() {
    rgsp::Pacing p;
    unsigned long long t = 1;
    auto draw = [&](unsigned delta) { return p.next(t += delta); };
    for (unsigned rate : {60u,55u,49u,45u,39u,33u,30u,28u,24u,19u,15u}) {
        for (int i=0; i<600; ++i) assert(draw(1000000000u/rate));
    }
    for (int i=0; i<90; ++i) {
        assert(draw(33500000));
        assert(draw(16500000));
        assert(draw(14500000));
    }
    assert(draw(80000000));
    assert(!draw(7000000));
    assert(draw(7000000));
    assert(draw(16683333));
    assert(draw(50000000));
    assert(draw(10000000));
    assert(draw(40000000));
    assert(draw(1000000000));
    assert(draw(6000000));
    assert(p.next(1));
    assert(p.next(1));
    std::puts("Pacing OK: steady 15–60, jitter, catch-up, suspend and clock reset");
}
