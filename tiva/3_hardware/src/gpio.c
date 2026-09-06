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



void pwm_pb1_init(void)
{
    /*
     * Enable:
     * GPIO Port B -> bit 1
     * Timer 2     -> bit 2
     */
    SYSCTL_RCGCGPIO_R  |= (1U << 1);
    SYSCTL_RCGCTIMER_R |= (1U << 2);

    while ((SYSCTL_PRGPIO_R & (1U << 1)) == 0U) {
    }

    while ((SYSCTL_PRTIMER_R & (1U << 2)) == 0U) {
    }

    /*
     * Disable Timer 2B before configuring it.
     *
     * GPTMCTL.TBEN = bit 8
     */
    TIMER2_CTL_R &= ~(1U << 8);

    /*
     * PB1 -> alternate function.
     */
    GPIO_PORTB_AFSEL_R |= (1U << 1);

    /*
     * PB1 uses PMC1 = bits [7:4].
     *
     * PMC1 = 7 -> T2CCP1
     */
    GPIO_PORTB_PCTL_R =
        (GPIO_PORTB_PCTL_R & ~(0xFU << 4))
        | (0x7U << 4);

    /*
     * PB1 is digital, not analog.
     */
    GPIO_PORTB_AMSEL_R &= ~(1U << 1);
    GPIO_PORTB_DEN_R   |=  (1U << 1);

    /*
     * Split Timer 2 into:
     *
     * Timer 2A = 16 bit
     * Timer 2B = 16 bit
     */
    TIMER2_CFG_R = 0x4U;

    /*
     * Timer 2B PWM mode.
     *
     * TBMR   = 10b -> periodic
     * TBCMR  = 0
     * TBAMS  = 1  -> PWM
     * TBMRSU = 1  -> update match at next timeout
     *
     * bit 10 = TBMRSU
     * bit 3  = TBAMS
     * bits 1:0 = 10
     */
    TIMER2_TBMR_R =
        (1U << 10) |
        (1U << 3)  |
        0x2U;

    /*
     * No prescaler.
     */
    TIMER2_TBPR_R  = 0U;
    TIMER2_TBPMR_R = 0U;

    /*
     * PWM period = 256 timer clocks:
     *
     * 255 -> 254 -> ... -> 1 -> 0
     */
    TIMER2_TBILR_R = 255U;

    /*
     * 50% duty cycle.
     *
     * Starts HIGH at 255.
     * Goes LOW when counter reaches 127.
     *
     * HIGH time = 255 - 127 = 128 clocks.
     */
    TIMER2_TBMATCHR_R = 127U;

    /*
     * TBPWML = 0 -> normal polarity.
     */
    TIMER2_CTL_R &= ~(1U << 14);

    /*
     * Enable Timer 2B.
     */
    TIMER2_CTL_R |= (1U << 8);
}