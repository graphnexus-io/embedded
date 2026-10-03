#include <stdint.h>
#include <stdio.h>

#include "gpio.h"
#include "uart0.h"
#include "uart1.h"
#include "systick.h"
#include "exercise.h"


#define BLED_ON '1'
#define BLED_OFF '0'

int main(void)
{
    enable_fpu();
    gpio_init();
    uart0_init();
    uart1_init();
    systick_init();

    printf("Initialization complete.\n\r");
    for (;;) {
        int ch = uart1_getc_nonblocking();
        if(ch != -1) {
            uart0_putc((char)ch);
            if(ch == BLED_OFF) {
                gpio_leds_write(PF_RED_LED); 
                uart1_putc((char)BLED_OFF);
            } else if(ch == BLED_ON) {
                gpio_leds_write(PF_GREEN_LED); 
                uart1_putc((char)BLED_ON);
            }
        }
    }
}
