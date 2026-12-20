#include "test_config.h"
#include "dac8568.h"
#include <cassert>
int main() {
    assert(test::valid_config());
    unsigned mask = 0;
    for (unsigned n = 1; n <= 24; ++n) {
        unsigned c = test::controller_dac(n);
        assert(c >= 1 && c <= 24);
        mask |= 1u << (c - 1);
    }
    assert(mask == 0xffffffu);
    assert(test::controller_dac(6) == (test::j17_pin_to_pin ? 7 : 6));
    assert(test::controller_dac(7) == (test::j17_pin_to_pin ? 8 : 7));
    assert(test::controller_dac(8) == (test::j17_pin_to_pin ? 6 : 8));
    assert(test::trigger_pin(test::Drum::FM) == 9);
    assert(test::trigger_pin(test::Drum::Snare) == 15);
    assert(test::trigger_pin(test::Drum::HiHat) == 14);
    for(unsigned h = 0; h < 24; ++h) {
        assert(test::drum_for_hit(h) == (test::cycle_all_drums ? test::sequence[(h / test::hits_per_drum) % 3] : test::selected_drum));
    }
    assert(dac8568::voltage_code(0.33f) == 4325);
}
