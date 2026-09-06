#include "gpio.h"
#include "systick.h"
#include "tm4c123_registers.h"

#define PIN (1U<<1)

void gpio_init(void) {
    // 1 Enable sysclock
    // 2 wait until available
    // 3 direction 
    // 4 DIN
    // 5 write initial data

    R_RCGCGPIO |= (1U<<5);
    while((R_PRGPIO & (1U<<5)) == 0U) {}

    R_GPIOAFSELF &= ~PIN;
    R_GPIOAMSELF &= ~PIN;
    R_GPIODIRF |= PIN;
    R_GPIODENF |= PIN;
    // R_GPIODATAF |= PIN;
}
