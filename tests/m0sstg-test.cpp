#include "m0sstg.h"
#include <cassert>
#include <climits>
#include <cstdio>

int main()
{
    using namespace M0SSTG;
    const unsigned expected[6][3] = {{1,0,0}, {1,1,0}, {1,1,1},
                                    {1,2,1}, {1,2,2}, {2,2,2}};
    for (unsigned count = 1; count <= MaxParts; ++count) {
        unsigned allocation[3] = {};
        for (unsigned i = 0; i < count; ++i) {
            const unsigned core = CoreFor(i, count);
            assert(core >= 1 && core <= 3);
            ++allocation[core-1];
            assert(Next(i, count) == (i + 1) % count);
        }
        for (unsigned i = 0; i < 3; ++i) assert(allocation[i] == expected[count-1][i]);
        for (unsigned mask = 0; mask < Bit(count); ++mask) {
            for (unsigned i = 0; i < MaxParts; ++i) {
                for (unsigned selected = 0; selected < count; ++selected) {
                    if (i >= count) assert(Led(i,count,selected,mask) == Color::Dark);
                    else if (i == selected)
                        assert(Led(i,count,selected,mask) == ((mask & Bit(i)) ? Color::SelectedEnabled : Color::SelectedDisabled));
                    else
                        assert(Led(i,count,selected,mask) == ((mask & Bit(i)) ? Color::Enabled : Color::Disabled));
                }
            }
        }
    }
    Gesture g;
    assert(g.Release(0) == Action::None);
    g.Press(100);
    assert(g.Pending());
    assert(g.Update(100 + HoldUs - 1) == Action::None);
    assert(g.Release(100 + HoldUs - 1) == Action::Next && !g.Pending());
    g.Press(300);
    assert(g.Update(300 + HoldUs) == Action::Toggle);
    assert(g.Update(400 + HoldUs) == Action::None);
    assert(g.Release(500 + HoldUs) == Action::None && !g.Pending());
    g.Press(UINT_MAX - 50);
    assert(g.Update(100) == Action::None);
    assert(g.Release(HoldUs + 20) == Action::Toggle);
    std::puts("TG allocations, wraparound, LED states and one-shot tap/hold passed");
}
