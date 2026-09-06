#include <stdbool.h>
#include <stdint.h>

#include "gpio.h"
#include "radio.h"
#include "systick.h"
#include "uart0.h"

#define MESSAGE_SIZE     (100U)
#define RADIO_FRAME_SIZE (32U)
#define FRAME_HEADER_SIZE (4U)
#define FRAME_DATA_SIZE  (RADIO_FRAME_SIZE - FRAME_HEADER_SIZE)
#define FRAME_MAGIC      (0xA5U)

static uint8_t received_message[MESSAGE_SIZE + 1U];
static uint8_t received_length;
static uint8_t expected_chunk;
static uint8_t expected_chunks;


static void clear_buffer(uint8_t *buffer, uint8_t size)
{
    for (uint8_t i = 0U; i < size; ++i) {
        buffer[i] = 0U;
    }
}


static bool send_message(const uint8_t *message, uint8_t length)
{
    uint8_t chunk_count =
        (uint8_t)((length + FRAME_DATA_SIZE - 1U) / FRAME_DATA_SIZE);

    for (uint8_t chunk = 0U; chunk < chunk_count; ++chunk) {
        uint8_t frame[RADIO_FRAME_SIZE];
        uint8_t offset = (uint8_t)(chunk * FRAME_DATA_SIZE);
        uint8_t remaining = (uint8_t)(length - offset);
        uint8_t data_length = remaining < FRAME_DATA_SIZE
                                ? remaining
                                : FRAME_DATA_SIZE;

        clear_buffer(frame, RADIO_FRAME_SIZE);
        frame[0] = FRAME_MAGIC;
        frame[1] = chunk;
        frame[2] = chunk_count;
        frame[3] = data_length;
        for (uint8_t i = 0U; i < data_length; ++i) {
            frame[FRAME_HEADER_SIZE + i] = message[offset + i];
        }

        if (!radio_send_data(frame, RADIO_FRAME_SIZE)) {
            return false;
        }
        systick_wait_ms(2U);
    }

    return true;
}


static void receive_frame(void)
{
    uint8_t frame[RADIO_FRAME_SIZE];
    radio_read_payload(frame, RADIO_FRAME_SIZE);

    uint8_t chunk = frame[1];
    uint8_t chunk_count = frame[2];
    uint8_t data_length = frame[3];

    if ((frame[0] != FRAME_MAGIC) ||
        (chunk_count == 0U) ||
        (data_length > FRAME_DATA_SIZE)) {
        return;
    }

    if (chunk == 0U) {
        received_length = 0U;
        expected_chunk = 0U;
        expected_chunks = chunk_count;
    }

    if ((chunk != expected_chunk) ||
        (chunk_count != expected_chunks) ||
        ((uint16_t)received_length + data_length > MESSAGE_SIZE)) {
        received_length = 0U;
        expected_chunk = 0U;
        expected_chunks = 0U;
        return;
    }

    for (uint8_t i = 0U; i < data_length; ++i) {
        received_message[received_length++] = frame[FRAME_HEADER_SIZE + i];
    }
    ++expected_chunk;

    if (expected_chunk == expected_chunks) {
        received_message[received_length] = 0U;
        uart0_puts("\r\nReceived: ");
        uart0_puts((const char *)received_message);
        uart0_puts("\r\n> ");
        received_length = 0U;
        expected_chunk = 0U;
        expected_chunks = 0U;
    }
}


int main(void)
{
    static const uint8_t address[5] = {
        0xD2U, 0xF0U, 0xF0U, 0xF0U, 0xF0U
    };
    uint8_t message[MESSAGE_SIZE];
    uint8_t length = 0U;

    clear_buffer(message, MESSAGE_SIZE);
    gpio_init();
    systick_init();
    uart0_init();
    radio_init();

    radio_write_register(0x01U, 0x01U); /* EN_AA: pipe 0 */
    radio_write_register(0x02U, 0x01U); /* EN_RXADDR: pipe 0 */
    radio_write_register(0x03U, 0x03U); /* SETUP_AW: 5 bytes */
    radio_write_register(0x04U, 0x5FU); /* 1.5 ms, 15 retries */
    radio_write_register(0x05U, 40U);   /* RF_CH */
    radio_write_register(0x06U, 0x0EU); /* RF_SETUP: 2 Mbps, 0 dBm */
    radio_write_register(0x11U, RADIO_FRAME_SIZE); /* RX_PW_P0 */
    radio_write_register_multi(RF_TX_ADDR, address, 5U);
    radio_write_register_multi(RF_RX_ADDR_P0, address, 5U);
    radio_power_up();
    systick_wait_ms(5U);
    radio_start_listening();

    uart0_puts("Two-way radio ready. Type up to 100 characters:\r\n> ");

    for (;;) {
        if (radio_data_available()) {
            receive_frame();
        }

        int c = uart0_getc_nonblocking();
        if (c == -1) {
            continue;
        }

        if ((c == '\r') || (c == '\n')) {
            if (length == 0U) {
                continue;
            }

            uart0_puts("\r\n");
            bool sent = send_message(message, length);
            uart0_puts(sent ? "Sent\r\n> " : "Send failed\r\n> ");
            clear_buffer(message, MESSAGE_SIZE);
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
