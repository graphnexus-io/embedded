#include <stdint.h>

#include "gpio.h"
#include "systick.h"
#include "uart0.h"
#include "radio.h"

#define MESSAGE_SIZE (5U)

int main(void)
{
    static const uint8_t address[5] = {
        0xD2U, 0xF0U, 0xF0U, 0xF0U, 0xF0U
    };
    uint8_t message[MESSAGE_SIZE] = {0U};
    uint8_t length = 0U;

    gpio_init();
    systick_init();
    uart0_init();
    radio_init();

    /* Match the Arduino receiver explicitly. */
    radio_write_register(0x01U, 0x01U); /* EN_AA: pipe 0 */
    radio_write_register(0x02U, 0x01U); /* EN_RXADDR: pipe 0 */
    radio_write_register(0x03U, 0x03U); /* SETUP_AW: 5 bytes */
    radio_write_register(0x05U, 40U);   /* RF_CH */
    radio_write_register(0x06U, 0x0EU); /* RF_SETUP: 2 Mbps, 0 dBm */
    radio_write_register_multi(RF_TX_ADDR, address, 5U);
    radio_write_register_multi(RF_RX_ADDR_P0, address, 5U);
    radio_power_up();
    systick_wait_ms(5U);

    uart0_puts("Type up to 5 characters, then press Enter:\r\n> ");

    for (;;) {
        int c = uart0_getc_nonblocking();
        if (c == -1) {
            continue;
        }

        if ((c == '\r') || (c == '\n')) {
            if (length == 0U) {
                continue;
            }

            uart0_puts("\r\n");
            bool sent = radio_send_data(message, MESSAGE_SIZE);
            uart0_puts(sent ? "Sent\r\n> " : "Send failed\r\n> ");

            for (uint8_t i = 0U; i < MESSAGE_SIZE; ++i) {
                message[i] = 0U;
            }
            length = 0U;
        } else if ((c == '\b') || (c == 0x7F)) {
            if (length != 0U) {
                message[--length] = 0U;
                uart0_puts("\b \b");
            }
        } else if (length < MESSAGE_SIZE) {
            message[length++] = (uint8_t)c;
            uart0_putc((char)c);
        }
    }
}
