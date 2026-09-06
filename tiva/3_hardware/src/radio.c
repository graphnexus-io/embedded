#include "radio.h"
#include "tm4c123_registers.h"
#include "systick.h"


#define PORTA_BIT (1U<<0)
#define PORTB_BIT (2U<<0)
#define SSI_MODULE0_BIT (1U << 0)
#define PIN0 (1U << 0)
#define PIN1 (1U << 1)
#define PIN2 (1U << 2)
#define PIN4 (1U << 4)
#define PIN5 (1U << 5)
#define SSI_ENCODING_CODE (0x2U)

#define SSE_BIT (1U<<1) // SSI Synchronous Serial Port Enable
#define SSE_MS (1U<<2) // master slave bit

#define RF_FLUSH_TX_COMMAND (0xE1U)
#define RF_READ_PAYLOAD_COMMAND (0x61U)
#define RF_STATUS_TX_DS     (1U << 5)
#define RF_STATUS_MAX_RT    (1U << 4)
#define RF_STATUS_RX_DR     (1U << 6)
#define RF_FIFO_STATUS_ADDR (0x17U)
#define RF_FIFO_RX_EMPTY    (1U << 0)
#define RF_CONFIG_PRIM_RX   (1U << 0)
#define RF_TX_POLL_LIMIT    (5000U)

void radio_init(void) {
    // enable clock for port a and b
    R_RCGCGPIO |= (PORTA_BIT | PORTB_BIT);
    while((R_PRGPIO & PORTA_BIT) == 0) {}
    while((R_PRGPIO & PORTB_BIT) == 0) {}

    // enable SSI Module 0 Run Mode Clock Gating Control
    R_RCGCSSI |= SSI_MODULE0_BIT;

    // TODO: wait until enabled
    while ((R_PRSSI & SSI_MODULE0_BIT) == 0U) {
    }
    // Enable
    R_GPIODENA |= (PIN2 | PIN4 | PIN5);
    
    // enable alternate functions for a2, a4, a5
    R_GPIOAFSELA |= (PIN2 | PIN4 | PIN5);
    R_GPIOAMSELA &= ~(PIN2 | PIN4 | PIN5);

    // configure pb0, pb1 as gpio outputs

    R_GPIOAFSELB &= ~PIN0;
    R_GPIOAFSELB &= ~PIN1;
    R_GPIOAMSELB &= ~PIN0;
    R_GPIOAMSELB &= ~PIN1;


    R_GPIOPCTLA &=
        ~((0xFU << 8) |
          (0xFU << 16) |
          (0xFU << 20));

    R_GPIOPCTLA |=
        (SSI_ENCODING_CODE << 8)  |
        (SSI_ENCODING_CODE << 16) |
        (SSI_ENCODING_CODE << 20);

    /* Initial radio control states */
    R_GPIODATAB |= PIN0;    /* CSN = 1 */
    R_GPIODATAB &= ~PIN1;   /* CE  = 0 */

    R_GPIODIRB |= (PIN0 | PIN1);
    R_GPIODENB |= (PIN0 | PIN1);

    // Disable SSI Synchronous Serial Port
    R_SSICR1 &= ~(SSE_BIT);
    R_SSICR1 &= ~(SSE_MS);



    // SSI Clock Configuration
    R_SSI0CC &= ~0xFU; // use system clock
    
    // f = sysclk / (CPSDVSR * (1 + scr))
    R_SSI0CPSR = 16U;
    R_SSI0CR0 &= ~(0xFF << 8);
    R_SSI0CR0 |=  (0U << 8);
    // 8 bit data [3:0] DSS
    R_SSI0CR0 &= ~0xFU;
    R_SSI0CR0 |=  0x7U;

    // FRF = 00 → Motorola SPI
    R_SSI0CR0 &= ~(0x3U << 4);

    //SPO — Serial Clock Polarity SPO = 0 → clock is LOW when idle
    R_SSI0CR0 &= ~(1U << 6);
    // SPH — Serial Clock Phase SPH = 0 → first clock edge
    R_SSI0CR0 &= ~(1U << 7);


    // Enable SSI Synchronous Serial Port
    R_SSICR1 |= SSE_BIT;
}

uint8_t radio_transfer(uint8_t data)
{
    // Wait until TX FIFO is not full
    while ((R_SSI0SR & (1U << 1)) == 0U) {
    }

    R_SSI0DR = data;

    // Wait until RX FIFO is not empty
    while ((R_SSI0SR & (1U << 2)) == 0U) {
    }

    return (uint8_t)(R_SSI0DR & 0xFFU);
}

// PB0 = 0
void csn_low(void) {
    R_GPIODATAB &= ~PIN0;
}

// PB0 = 1
void csn_high(void) {
    R_GPIODATAB |= PIN0;
}


uint8_t radio_noop(void) {
    // begin transaction
    csn_low();

    uint8_t status = radio_transfer(RF_NOOP_COMMAND);

    // end transaction
    csn_high();

    // return status
    return status;
} 


uint8_t radio_read_config(void) {
        // begin transaction
    csn_low();

    radio_transfer(RF_CONFIG_ADDR);
    uint8_t config = radio_transfer(RF_NOOP_COMMAND);

    // end transaction
    csn_high();

    // return status
    return config;
}

uint8_t radio_read_register(uint8_t reg) {
    csn_low();
    radio_transfer(RF_READ_REG_COMMAND | (reg & 0x1FU));
    uint8_t data = radio_transfer(0xFFU);
    csn_high();
    return data;
}


uint8_t radio_write_register(uint8_t reg, uint8_t value) {
    csn_low();

    uint8_t  status = radio_transfer(RF_WRITE_REG_COMMAND | (reg & 0x1FU));
    radio_transfer(value);

    csn_high();

    return status;
}


uint8_t radio_power_up(void) {
    uint8_t config;
    radio_write_register(RF_CONFIG_ADDR, RF_POWER_UP_COMMAND);
    while(
        (config = radio_read_register(RF_CONFIG_ADDR)) != RF_POWER_UP_COMMAND) {}
    return config;
}


void radio_write_register_multi(uint8_t reg,
                                const uint8_t *data,
                                uint8_t length)
{
    csn_low();

    radio_transfer(0x20U | (reg & 0x1FU));

    for (uint8_t i = 0; i < length; i++) {
        radio_transfer(data[i]);
    }

    csn_high();
}


void radio_read_register_multi(uint8_t reg,
                               uint8_t *data,
                               uint8_t length)
{
    csn_low();

    /* R_REGISTER */
    radio_transfer(reg & 0x1FU);

    for (uint8_t i = 0; i < length; i++) {
        data[i] = radio_transfer(0xFFU);
    }

    csn_high();
}


void radio_write_payload(const uint8_t *data, uint8_t length)
{
    csn_low();

    radio_transfer(0xA0U);

    for (uint8_t i = 0; i < length; i++) {
        radio_transfer(data[i]);
    }

    csn_high();
}

void ce_high(void)
{
    R_GPIODATAB |= PIN1;
}

void ce_low(void)
{
    R_GPIODATAB &= ~PIN1;
}


static void radio_command(uint8_t command)
{
    csn_low();
    radio_transfer(command);
    csn_high();
}


void radio_stop_listening(void)
{
    ce_low();
    radio_write_register(RF_CONFIG_ADDR,
                         radio_read_register(RF_CONFIG_ADDR) &
                         (uint8_t)~RF_CONFIG_PRIM_RX);
}


void radio_start_listening(void)
{
    ce_low();
    radio_write_register(RF_STATUS_ADDR, RF_STATUS_RX_DR);
    radio_write_register(RF_CONFIG_ADDR,
                         radio_read_register(RF_CONFIG_ADDR) |
                         RF_CONFIG_PRIM_RX);
    ce_high();
    systick_wait_ms(1U);
}


bool radio_data_available(void)
{
    uint8_t status = radio_noop();
    uint8_t fifo_status = radio_read_register(RF_FIFO_STATUS_ADDR);

    return ((status & RF_STATUS_RX_DR) != 0U) ||
           ((fifo_status & RF_FIFO_RX_EMPTY) == 0U);
}


void radio_read_payload(uint8_t *data, uint8_t length)
{
    csn_low();
    radio_transfer(RF_READ_PAYLOAD_COMMAND);
    for (uint8_t i = 0U; i < length; ++i) {
        data[i] = radio_transfer(RF_NOOP_COMMAND);
    }
    csn_high();

    radio_write_register(RF_STATUS_ADDR, RF_STATUS_RX_DR);
}


bool radio_send_data(const uint8_t *data, uint8_t length)
{
    radio_stop_listening();

    /* Remove a payload retained after MAX_RT and clear old TX flags. */
    radio_command(RF_FLUSH_TX_COMMAND);
    radio_write_register(RF_STATUS_ADDR,
                         RF_STATUS_TX_DS | RF_STATUS_MAX_RT);

    radio_write_payload(data, length);
    ce_high();
    systick_wait_ms(1U);     // anything safely > 10 µs
    ce_low();

    for (uint32_t attempt = 0U; attempt < RF_TX_POLL_LIMIT; ++attempt) {
        uint8_t status = radio_noop();

        if ((status & RF_STATUS_TX_DS) != 0U) {
            radio_write_register(RF_STATUS_ADDR, RF_STATUS_TX_DS);
            radio_start_listening();
            return true;
        }

        if ((status & RF_STATUS_MAX_RT) != 0U) {
            radio_write_register(RF_STATUS_ADDR, RF_STATUS_MAX_RT);
            radio_command(RF_FLUSH_TX_COMMAND);
            radio_start_listening();
            return false;
        }
    }

    radio_command(RF_FLUSH_TX_COMMAND);
    radio_start_listening();
    return false;
}
