#include <stdint.h>
#include <stdio.h>

#include "gpio.h"
#include "uart0.h"
#include "systick.h"
#include "exercise.h"

int main(void)
{
    enable_fpu();
    gpio_init();
    uart0_init();
    systick_init();
    uint32_t p = local_sum();
    float f = 3.1415f * 5.1f * 5.1f;
    printf("sum = %lu\n", (unsigned long)p);
    printf("area = %.4f\n", (double)f);
    for (;;) {
        uart0_puts("R\r\n");
        gpio_leds_write(PF_RED_LED); 
        systick_wait_ms(500U);
        uart0_puts("B\r\n");
        gpio_leds_write(PF_BLUE_LED); 
        systick_wait_ms(500U);
        uart0_puts("G\r\n");
        gpio_leds_write(PF_GREEN_LED); 
        systick_wait_ms(500U);
    }
}
