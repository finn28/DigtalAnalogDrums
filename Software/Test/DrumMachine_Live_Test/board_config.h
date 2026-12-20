#pragma once
#include <cstdint>

namespace board {
// Controller(5).zip, U3 Pico 2: numbers are GPIO, NOT physical pins.
constexpr unsigned oe = 26;    // U5/U10, active LOW
constexpr unsigned ldac = 4;  // common, active LOW
constexpr unsigned clr = 5;   // common, active LOW
constexpr unsigned spi0_sck = 18, spi0_mosi = 19, spi0_sync = 21; // U2
constexpr unsigned spi1_sck = 10, spi1_mosi = 11, spi1_sync = 13; // U1
constexpr unsigned pio_sck = 6, pio_mosi = 7, pio_sync = 8; // U9
constexpr unsigned spi_hz = 1'000'000;
#ifndef DAC3_SHARED_SPI1
#define DAC3_SHARED_SPI1 0
#endif
constexpr bool dac3_shared_spi1 = DAC3_SHARED_SPI1 != 0;
constexpr unsigned startup_wait_ms = 250;
constexpr unsigned reference_wait_ms = 20;
constexpr float full_scale_v = 5.0f; // DAC8568C, internal 2.5 V x 2
constexpr float test_voltage_v = 0.5f;

// PCB net dac1 through dac24 -> DAC channel address A=0 ... H=7.
constexpr uint8_t channel_address[24] = {
    1,3,5,7,0,2,4,6, // U2
    1,3,5,7,6,4,2,0, // U1
    1,3,5,7,6,4,2,0  // U9
};
}
