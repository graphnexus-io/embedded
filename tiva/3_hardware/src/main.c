#include <stdint.h>

#include "gpio.h"
#include "systick.h"
#include "tm4c123_registers.h"
#include "uart0.h"
#include "math.h"
#include "radio.h"

static void print_sin_table(void) {
    for(int32_t x = 0; x<=256; x++) {
        int32_t y = sin(x);
        uart0_put_int32(x);
        uart0_puts("=");
        uart0_put_int32(y);
        uart0_puts("\r\n");
    }
}

int main(void)
{
    gpio_init();
    systick_init();
    uart0_init();
    radio_init();
    uart0_puts("tm4c123gxl\r\n");

    systick_wait_ms(500U);
    R_GPIODATAF |= (1U<<1);
    systick_wait_ms(500U);
    R_GPIODATAF &= ~(1U<<1);
    // print_sin_table();
    uint8_t status = radio_noop();
    uart0_put_int32((int32_t) status);
    uart0_puts("=radio status\r\n");

    uint8_t config = radio_read_config();
    uart0_put_int32((int32_t) config);
    uart0_puts("=radio config\r\n");

    radio_write_register(0x05U, 40U);
    uint8_t channel = radio_read_register(0x05U);

    uart0_put_int32((int32_t)channel);
    uart0_puts("=RF_CH\r\n");
    
    config = radio_power_up();
    uart0_put_int32((int32_t) config);
    uart0_puts("=radio config\r\n");


    uint8_t address[5] = {
        0xD2U,
        0xF0U,
        0xF0U,
        0xF0U,
        0xF0U
    };

    radio_write_register_multi(0x10U, address, 5U);

    uint8_t read_address[5];

    radio_read_register_multi(0x10U, read_address, 5U);
    for (uint8_t i = 0; i < 5U; i++) {
        uart0_put_int32((int32_t)read_address[i]);
        uart0_putc(' ');
    }

    uart0_puts("\r\n");

    uint8_t message[] = "HELLO";
    // radio_write_payload(message, 5U);

    radio_send_data(message, 5U);

    for (;;) {
        int c = uart0_getc_nonblocking();
        if (c != -1) {
            radio_send_data(message, 5U);

            uart0_putc((char)c);
        }
    }
}
