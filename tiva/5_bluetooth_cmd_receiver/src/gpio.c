#include "gpio.h"
#include "tm4c123_registers.h"


void gpio_init(void) {
    // 1 Enable sysclock
    // 2 wait until available
    // 3 direction 
    // 4 DIN
    // 5 write initial data

    R_RCGCGPIO |= (1U<<5);
    while((R_PRGPIO & (1U<<5)) == 0U) {}

    R_GPIOAFSELF &= ~PF_LEDS;
    R_GPIOAMSELF &= ~PF_LEDS;
    R_GPIODIRF |= PF_LEDS;
    R_GPIODENF |= PF_LEDS;
    R_GPIODATAF &= ~PF_LEDS;
}


void gpio_leds_write(uint32_t leds) {
    R_GPIODATAF = (R_GPIODATAF & ~PF_LEDS) | (leds & PF_LEDS);
}
