#include "systick.h"
#include "tm4c123_registers.h"

void systick_init(void) {
    R_STCTRL &= ~(1U<<0); // temporary disable counter
    R_STCTRL |= (1U<<2); // use system clock source
    R_STCTRL &= ~(1U << 1); // disable interrupt mode
    R_STRELOAD = 0x3e80U - 1U; // 16000 corresponds to 1ms
    R_STCURRENT = 0U; // 
    R_STCTRL |= (1U<<0); // enable counter
}

void systick_wait_ms(uint32_t milliseconds) {
    R_STCURRENT = 0U; // clear value and it clears STCTRL_COUNT_BIT bit
    while((milliseconds--) > 0) {
        while((R_STCTRL & R_STCTRL_COUNT_BIT) == 0U) {}
    }
}
