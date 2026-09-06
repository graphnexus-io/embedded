#ifndef RADIO_H
#define RADIO_H

#include <stdbool.h>
#include <stdint.h>


#define RF_CONFIG_ADDR (0x0U)
#define RF_NOOP_COMMAND (0xFFU)
#define RF_READ_REG_COMMAND (0x0U)
#define RF_WRITE_REG_COMMAND (0x20U)
#define RF_POWER_UP_COMMAND (0x0AU)
#define RF_STATUS_ADDR (0x07U)
#define RF_RX_ADDR_P0 (0x0AU)
#define RF_TX_ADDR (0x10U)


void radio_init(void);
uint8_t radio_transfer(uint8_t data);
void csn_low(void);     // PB0 = 0
void csn_high(void);    // PB0 = 1
uint8_t radio_noop(void); 
uint8_t radio_read_config(void);
uint8_t radio_write_register(uint8_t reg, uint8_t value);
uint8_t radio_read_register(uint8_t reg);
uint8_t radio_power_up(void);
void radio_write_register_multi(uint8_t reg,
                                const uint8_t *data,
                                uint8_t length);
void radio_read_register_multi(uint8_t reg,
                               uint8_t *data,
                               uint8_t length);

void radio_write_payload(const uint8_t *data, uint8_t length);
void ce_high(void);
void ce_low(void);
bool radio_send_data(const uint8_t *data, uint8_t length);
void radio_start_listening(void);
void radio_stop_listening(void);
bool radio_data_available(void);
void radio_read_payload(uint8_t *data, uint8_t length);
#endif
