#include "uart1.h"
#include "tm4c123_registers.h"



void uart1_init(void) {
    R_RCGCUART |= (1U<<1);
    while((R_PRUART & (1U<<1)) == 0U) {}
    
    R_RCGCGPIO |= (1U << 1);
    while((R_PRGPIO & ( 1U<<1 )) == 0U) {}

    // pb0, pb1
    R_GPIOAFSELB |= 0x3U;    
    R_GPIOAMSELB &= ~(0x3U);


    R_GPIOPCTLB &= ~0xFFU;
    // code 1 for rx/tx 0001 for both
    R_GPIOPCTLB |= 0x11;


    // 38400 baud rate.
    // 8-bits data.
    // 1 stop bit.
    // No parity.

    R_GPIODENB |= 0x3U;
    // temporary disable
    R_UARTCTLB &= ~(1U << 0);

    // Baudrate 38400
    // BRD = 16e6 / (16*38400) = 26.041666666666668
    // int(0.041666666666668*64 + 0.5) = 3 float part of baud rate
    R_UARTIBRDB = 26U;
    R_UARTFBRDB = 3U;
    // 8-bits data
    R_UARTLCRHB = (0x3U << 5); // uart parameters 
    R_UARTCCB = 0U;
    R_UARTCTLB = (1U << 0) | // UARTEN
                (1U << 8) | // TXE
                (1U << 9);  // RXE 
    
}


void uart1_putc(char c) {
    while((R_UARTFRB & (1U<<5)) != 0) {}
    R_UARTDRB = (uint32_t)c;
}



int uart1_getc_nonblocking(void)
{
    if((R_UARTFRB & (1U<<4)) != 0U) return -1;

    return (int)(R_UARTDRB & 0xFFU);
}
