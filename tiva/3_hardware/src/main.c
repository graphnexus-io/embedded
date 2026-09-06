#include <stdint.h>

#include "gpio.h"
#include "systick.h"
#include "tm4c123_registers.h"
#include "uart0.h"
#include "math.h"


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
    uart0_puts("tm4c123gxl\r\n");
    systick_wait_ms(1000U);
    R_GPIODATAF |= (1U<<1);
    systick_wait_ms(1000U);
    R_GPIODATAF &= ~(1U<<1);
    print_sin_table();
    

    pwm_pb1_init();
    for (;;) {
        int c = uart0_getc_nonblocking();
        if (c != -1) {
            uart0_putc((char)c);
        }
    }
}
