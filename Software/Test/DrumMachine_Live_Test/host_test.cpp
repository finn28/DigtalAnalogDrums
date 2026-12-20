// Optional test without Pico SDK: g++ -std=c++17 host_test.cpp -o host_test && ./host_test
#include "dac8568.h"
#include <cassert>
int main() {
    using namespace dac8568;
    assert(voltage_code(-1.0f) == 0);
    assert(voltage_code(0.0f) == 0);
    assert(voltage_code(0.5f) == 6554);
    assert(voltage_code(2.5f) == 32768);
    assert(voltage_code(4.99999f) == 65535);
    assert(voltage_code(5.0f) == 65535);
    assert(write_update(broadcast, voltage_code(0.5f)) == 0x03F199A0u);
    assert(write_update(board::channel_address[11], 6554) == 0x037199A0u);
    for (unsigned d=0; d<3; ++d) {
        unsigned mask=0;
        for (unsigned n=0; n<8; ++n) {
            assert(board::channel_address[d*8+n] < 8);
            mask |= 1u << board::channel_address[d*8+n];
        }
        assert(mask == 255);
    }
}
