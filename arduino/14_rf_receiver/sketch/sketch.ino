#include <SPI.h>
#include <RF24.h>

namespace {

constexpr uint8_t CE_PIN = 7;
constexpr uint8_t CSN_PIN = 8;
constexpr uint8_t RF_CHANNEL = 40;
constexpr uint8_t PAYLOAD_SIZE = 5;

// Byte order matches the sequence written to TX_ADDR by the TM4C firmware.
const uint8_t RADIO_ADDRESS[5] = {
    0xD2, 0xF0, 0xF0, 0xF0, 0xF0
};

RF24 radio(CE_PIN, CSN_PIN);

void printPayloadHex(const uint8_t *payload)
{
    Serial.print(F("HEX:"));
    for (uint8_t i = 0; i < PAYLOAD_SIZE; ++i) {
        Serial.print(' ');
        if (payload[i] < 0x10) {
            Serial.print('0');
        }
        Serial.print(payload[i], HEX);
    }
    Serial.println();
}

}  // namespace


void setup()
{
    Serial.begin(115200);
    Serial.println();
    Serial.println(F("nRF24 receiver initialization"));

    if (!radio.begin()) {
        Serial.println(F("ERROR: nRF24L01+ was not detected. Check power and wiring."));
        while (true) {
            delay(1000);
        }
    }

    radio.stopListening();
    radio.setChannel(RF_CHANNEL);
    radio.setAddressWidth(5);
    radio.setDataRate(RF24_2MBPS);
    radio.setCRCLength(RF24_CRC_8);
    radio.setAutoAck(true);
    radio.disableDynamicPayloads();
    radio.setPayloadSize(PAYLOAD_SIZE);
    radio.openReadingPipe(0, RADIO_ADDRESS);

    if (!radio.isChipConnected()) {
        Serial.println(F("ERROR: Communication with the nRF24L01+ failed."));
        while (true) {
            delay(1000);
        }
    }

    radio.startListening();

    Serial.println(F("nRF24 receiver initialized"));
    Serial.println(F("Channel: 40"));
    Serial.println(F("Address: D2 F0 F0 F0 F0"));
    Serial.println(F("Data rate: 2 Mbps"));
    Serial.println(F("CRC: 1 byte"));
    Serial.println(F("Auto acknowledgement: enabled"));
    Serial.println(F("Payload size: 5"));
    Serial.println(F("Listening..."));
}


void loop()
{
    if (!radio.available()) {
        return;
    }

    uint8_t payload[PAYLOAD_SIZE + 1] = {0};
    radio.read(payload, PAYLOAD_SIZE);

    Serial.print(F("Received: "));
    Serial.println(reinterpret_cast<const char *>(payload));
    printPayloadHex(payload);
}
