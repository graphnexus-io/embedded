#ifndef UART0_H
#define UART0_H

#include <stdint.h>


void uart0_init(void);
void uart0_put_int32(int32_t x);
void uart0_putc(char c);
void uart0_puts(const char *text);
char uart0_getc(void);
int uart0_getc_nonblocking(void);
#endif
