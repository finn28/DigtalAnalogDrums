#include "dac8568.h"
#include "hardware/spi.h"
#include "pico/stdlib.h"

namespace {
struct Device { spi_inst_t* spi; unsigned sync; };
const Device devices[] = {
    {spi0, board::spi0_sync},  // U2, dac1..8
    {spi1, board::spi1_sync},  // U1, dac9..16
    {board::dac3_shared_spi1 ? spi1 : nullptr, board::pio_sync} // U9
};

void output(unsigned pin, bool level) {
    gpio_init(pin);
    gpio_put(pin, level); // preload latch before switching direction
    gpio_set_dir(pin, GPIO_OUT);
}

void init_spi(spi_inst_t* spi, unsigned sck, unsigned mosi) {
    spi_init(spi, board::spi_hz);
    // Mode 1: clock idle LOW; data sampled on falling edge, MSB first.
    spi_set_format(spi, 8, SPI_CPOL_0, SPI_CPHA_1, SPI_MSB_FIRST);
    gpio_set_function(sck, GPIO_FUNC_SPI);
    gpio_set_function(mosi, GPIO_FUNC_SPI);
}

void software_spi(uint32_t word) {
    // Slow and intentionally conservative for initial board bring-up.
    for (int bit = 31; bit >= 0; --bit) {
        gpio_put(board::pio_mosi, (word >> bit) & 1u);
        gpio_put(board::pio_sck, true);
        busy_wait_us_32(1);
        gpio_put(board::pio_sck, false); // DAC samples here
        busy_wait_us_32(1);
    }
}

void write_word(const Device& device, uint32_t word) {
    gpio_put(device.sync, false);
    busy_wait_us_32(1);
    if (device.spi) {
        const uint8_t data[] = {
            static_cast<uint8_t>(word >> 24), static_cast<uint8_t>(word >> 16),
            static_cast<uint8_t>(word >> 8), static_cast<uint8_t>(word)
        };
        spi_write_blocking(device.spi, data, sizeof(data));
        while (spi_is_busy(device.spi)) tight_loop_contents();
    } else {
        software_spi(word);
    }
    busy_wait_us_32(1);
    gpio_put(device.sync, true);
    busy_wait_us_32(1);
}
}

namespace dac8568 {
void init() {
    // Keep level shifters disabled while configuring their inputs.
    output(board::oe, true);
    output(board::spi0_sync, true);
    output(board::spi1_sync, true);
    output(board::pio_sync, true);
    output(board::ldac, true);
    output(board::clr, true);
    output(board::pio_sck, false);
    output(board::pio_mosi, false);
    init_spi(spi0, board::spi0_sck, board::spi0_mosi);
    init_spi(spi1, board::spi1_sck, board::spi1_mosi);
    sleep_ms(board::startup_wait_ms);
    gpio_put(board::oe, false);
    busy_wait_us_32(10);
    // Clear to power-on state even when only the RP2350 was reset.
    for (const auto& device : devices) write_word(device, reset_word);
    sleep_ms(1);
    for (const auto& device : devices) write_word(device, internal_ref_on);
    sleep_ms(board::reference_wait_ms);
    // Command 0x3 writes and updates directly; LDAC may stay HIGH.
}

void set_all_raw(uint16_t code) {
    for (const auto& device : devices) write_word(device, write_update(broadcast, code));
}
void set_all_voltage(float volts) { set_all_raw(voltage_code(volts)); }
bool set_raw(unsigned output, uint16_t code) {
    if (output < 1 || output > 24) return false;
    const auto index = output - 1;
    write_word(devices[index / 8], write_update(board::channel_address[index], code));
    return true;
}
bool set_voltage(unsigned output, float volts) { return set_raw(output, voltage_code(volts)); }
}
