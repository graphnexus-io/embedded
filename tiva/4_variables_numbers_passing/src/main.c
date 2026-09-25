#include <stdint.h>

#include "gpio.h"
#include "uart0.h"


int main(void)
{
    gpio_init();
    uart0_init();

    for (;;) {
    }
}
