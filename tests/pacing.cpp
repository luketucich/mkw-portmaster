#include <gcrt/rgsp_pacing.hpp>
#include <cassert>
#include <cstdio>
int main() {
    rgsp::Pacing p;
    unsigned long long t = 1;
    bool last = true;
    auto run = [&](int n, unsigned delta) {
        int drawn = 0;
        for(int i = 0; i < n; ++i) {
            auto draw = p.next(t += delta);
            assert(last || draw);
            last = draw;
            drawn += draw;
        }
        return drawn;
    };
    assert(run(120,16683333) == 120);
    assert(run(1,100000000) == 1);
    assert(run(11,16683333) == 11);
    run(12,34000000);
    const int busy = run(120,34500000);
    assert(busy == 60);
    run(120,16683333);
    assert(run(120,16683333) == 120);
    run(24,50000000);
    assert(run(1,1000000000) == 1);
    assert(run(60,16683333) == 60);
    std::printf("Pacing test, 120 copies: 120 on time, %d under load, 120 on recovery\n", busy);
}
