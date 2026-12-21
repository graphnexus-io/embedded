#ifndef GPIO_H
#define GPIO_H

#include <stdint.h>

#define PF_RED_LED   (1U << 1)
#define PF_DEBUG_PIN (1U << 1)
#define PF_BLUE_LED  (1U << 2)
#define PF_GREEN_LED (1U << 3)
#define PF_LEDS      (PF_RED_LED | PF_BLUE_LED | PF_GREEN_LED)

void gpio_init(void);
void gpio_leds_write(uint32_t leds);

#endif
