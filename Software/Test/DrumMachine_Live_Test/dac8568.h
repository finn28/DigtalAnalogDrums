#pragma once
#include <cstdint>
#include "board_config.h"

namespace dac8568 {
constexpr uint32_t write_update(uint8_t address, uint16_t code) {
    return 0x03000000u | (uint32_t(address & 0x0f) << 20) | (uint32_t(code) << 4);
}
constexpr uint32_t reset_word = 0x07000000u;
constexpr uint32_t internal_ref_on = 0x08000001u;
constexpr uint8_t broadcast = 0x0f;
constexpr uint16_t voltage_code(float volts) {
    // Also rejects NaN; clip to the representable range.
    if (!(volts > 0.0f)) return 0;
    if (volts >= board::full_scale_v) return 65535;
    const auto code = static_cast<uint32_t>(volts * 65536.0f / board::full_scale_v + 0.5f);
    return static_cast<uint16_t>(code > 65535 ? 65535 : code);
}
static_assert(voltage_code(0.5f) == 6554);
static_assert(write_update(broadcast, 6554) == 0x03F199A0u);

// init() configures the GPIO and both hardware SPI buses, then initializes all DACs.
void init();
void set_all_raw(uint16_t code);
void set_all_voltage(float volts);
// Physical schematic net numbers dac1..dac24 (NOT zero-based).
// false for an invalid output number.
bool set_raw(unsigned output, uint16_t code);
bool set_voltage(unsigned output, float volts);
}
