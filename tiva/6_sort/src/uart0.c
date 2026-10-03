#include "uart0.h"
#include "tm4c123_registers.h"


void uart0_init(void) {
    // UART Module 0 Run Mode Clock Gating Control
    R_RCGCUART |= (1U << 0); // enable uart0 module
    while((R_PRUART & (1U<<0)) == 0U) {}  // wait until ready

    R_RCGCGPIO |= (1U << 0); // enable GPIO port a
    while((R_PRGPIO & (1U<<0)) == 0U) {}  // wait until ready

    // pin 0, 1
    R_GPIOAFSELA |= 0x3U; // enable alternate function for a0 and a1
    
    R_GPIOPCTL &= ~0xFFU; // clear PMC0 and PMC1
    R_GPIOPCTL |= (0x1U << 4) | (0x1U << 0);

    R_GPIODENA |= ((1U<<1) | (1U<<0));
    R_GPIOAMSELA &= ~((1U<<1) | (1U<<0));

    R_UARTCTL &= ~(1U << 0); // Temporary disable UART
    
    // BRD = 16e6 / (16 * 115200) = 8.6805555
    R_UARTIBRD = 8U; // integer part goes here
    // int(0.680555*64 + 0.5) = 44 float part of baud rate
    R_UARTFBRD = 44U;

    R_UARTLCRH |= (0x3U << 5); // uart parameters 
    R_UARTCC = 0U; // system clock

    R_UARTCTL = (1U << 0) |  // UARTEN
                (1U << 8) |  // TXE
                (1U << 9);   // RXE
}


void uart0_put_int32(int32_t x)
{
    char digits[10];
    char *next = &digits[10];
    uint32_t magnitude = (uint32_t)x;

    if (x < 0) {
        uart0_putc('-');
        magnitude = 0U - magnitude;
    }

    do {
        *--next = (char)('0' + (magnitude % 10U));
        magnitude /= 10U;
    } while (magnitude != 0U);

    while (next != &digits[10]) {
        uart0_putc(*next++);
    }
}

void uart0_putc(char c) {
        while((R_UARTFR & (1U << 5)) != 0) {}
        R_UARTDR = (uint32_t)c;
}

void uart0_puts(const char *text) {
    while(*text != '\0') {
        uart0_putc(*text++);
    }
}


char uart0_getc(void)
{
    while ((R_UARTFR & (1U << 4)) != 0U) {
        // RX FIFO is empty, wait
    }

    return (char)(R_UARTDR & 0xFFU);
}


int uart0_getc_nonblocking(void)
{
    if ((R_UARTFR & (1U << 4)) != 0U) {
        return -1;  // RX FIFO empty
    }

    return (int)(R_UARTDR & 0xFFU);
}
