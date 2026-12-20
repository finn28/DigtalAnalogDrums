#include "pico/stdlib.h"
#include "hardware/uart.h"
#include "hardware/irq.h"
#include "pico/stdio_usb.h"
#include <cstdio>
#include "dac8568.h"
#include "live_control.h"

namespace {
constexpr unsigned tx_pin=0, rx_pin=1;
constexpr unsigned baud=115200;
enum class Port { USB, UART };
// IRQ receives bytes even during a trigger pulse or a USB reply.
constexpr unsigned rx_capacity=512;
volatile unsigned rx_head=0,rx_tail=0;
volatile bool rx_lost=false;
uint8_t rx_queue[rx_capacity];
void uart_rx_irq() {
    while(uart_is_readable(uart0)) {
        uint8_t c=static_cast<uint8_t>(uart_getc(uart0));
        unsigned h=rx_head, next=(h+1)%rx_capacity;
        if(next==rx_tail)rx_lost=true;
        else {rx_queue[h]=c;rx_head=next;}
    }
}
void output(unsigned pin,bool level) {
    gpio_init(pin);gpio_put(pin,level);gpio_set_dir(pin,GPIO_OUT);
}
struct Hardware {
    Port source=Port::USB;
    void write_dac(unsigned logical,float volts) {dac8568::set_voltage(test::controller_dac(logical),volts);}
    void switch_pin(unsigned pin,bool level) {gpio_put(pin,level);}
    void pulse(test::Drum d,unsigned ms) {
        // Bounded blocking pulse. No USB/serial writes while trigger is high.
        sleep_ms(test::settle_ms);
        gpio_put(PICO_DEFAULT_LED_PIN,true);
        gpio_put(test::trigger_pin(d),true);sleep_ms(ms);
        gpio_put(test::trigger_pin(d),false);
        gpio_put(PICO_DEFAULT_LED_PIN,false);
    }
    void reply(const char* text) {
        if(source==Port::UART) {uart_puts(uart0,text);uart_puts(uart0,"\r\n");}
        else {std::printf("%s\n",text);std::fflush(stdout);}
    }
};
uint64_t now_ms() {return time_us_64()/1000;}
}
int main() {
    // ESP32/other active drivers must be disconnected from trigger/switch lines.
    for(auto d:test::sequence)output(test::trigger_pin(d),false);
    output(test::gpio_fm_switch,test::fm_switch);
    output(test::gpio_mode_switch,test::mode_switch);
    output(PICO_DEFAULT_LED_PIN,false);
    dac8568::init();
    Hardware hw;
    live::Control<Hardware> control(hw);
    control.init(now_ms());
    // USB CDC only via stdio; UART0 is independent, answers to originating port.
    stdio_usb_init();
    uart_init(uart0,baud);
    gpio_set_function(tx_pin,GPIO_FUNC_UART);
    gpio_set_function(rx_pin,GPIO_FUNC_UART);
    gpio_pull_up(rx_pin);
    uart_set_format(uart0,8,1,UART_PARITY_NONE);
    uart_set_hw_flow(uart0,false,false);
    irq_set_exclusive_handler(UART0_IRQ,uart_rx_irq);
    irq_set_enabled(UART0_IRQ,true);
    uart_set_irq_enables(uart0,true,false);
    hw.source=Port::UART;hw.reply("READY DrumMachine Live; help");
    live::Line usb,uart;
    auto receive=[&](Port port,live::Line& buffer,int c){
        buffer.feed(c,[&](char* line){
            hw.source=port;
            if(line)control.command(line,now_ms());
            else {hw.reply("ERR line too long or invalid");hw.reply("END");}
        });
    };
    while(true) {
        control.tick(now_ms());
        // Limit bytes per pass so sustained serial traffic cannot starve the trigger loop.
        if(rx_lost) {
            irq_set_enabled(UART0_IRQ,false);
            rx_tail=rx_head;rx_lost=false;uart.used=0;uart.overflow=true;
            irq_set_enabled(UART0_IRQ,true);
        }
        for(unsigned i=0;i<32&&rx_tail!=rx_head;++i) {
            unsigned t=rx_tail;int c=rx_queue[t];rx_tail=(t+1)%rx_capacity;
            receive(Port::UART,uart,c);
        }
        for(unsigned i=0;i<32;++i) {
            int c=getchar_timeout_us(0);
            if(c<0)break;
            receive(Port::USB,usb,c);
        }
        sleep_us(100);
    }
}
