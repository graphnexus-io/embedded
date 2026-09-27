#include <stddef.h>

#include "uart0.h"

/*
 * Newlib calls _write() for stdout and stderr.  File descriptors 1 and 2
 * are routed to UART0; this project has no filesystem for other descriptors.
 */
int _write(int file, char *data, int length)
{
    int index;

    if ((file != 1) && (file != 2)) {
        return -1;
    }

    if ((data == NULL) || (length < 0)) {
        return -1;
    }

    for (index = 0; index < length; ++index) {
        /* Most serial terminals need CR-LF to return to column zero. */
        if (data[index] == '\n') {
            uart0_putc('\r');
        }
        uart0_putc(data[index]);
    }

    return length;
}
