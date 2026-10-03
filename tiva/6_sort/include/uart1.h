#ifndef UART1_H
#define UART1_H

#include <stdint.h>


void uart1_init(void);
void uart1_putc(char c);
int uart1_getc_nonblocking();
#endif
