#include <SPI.h>
#include <RF24.h>

namespace {

constexpr uint8_t CE_PIN = 7;
constexpr uint8_t CSN_PIN = 8;
constexpr uint8_t RF_CHANNEL = 40;
constexpr uint8_t RADIO_FRAME_SIZE = 32;
constexpr uint8_t FRAME_HEADER_SIZE = 4;
constexpr uint8_t FRAME_DATA_SIZE = RADIO_FRAME_SIZE - FRAME_HEADER_SIZE;
constexpr uint8_t FRAME_MAGIC = 0xA5;
constexpr uint8_t MESSAGE_SIZE = 100;

const uint8_t RADIO_ADDRESS[5] = {
    0xD2, 0xF0, 0xF0, 0xF0, 0xF0
};

RF24 radio(CE_PIN, CSN_PIN);
uint8_t outgoing[MESSAGE_SIZE] = {0};
uint8_t outgoingLength = 0;
uint8_t incoming[MESSAGE_SIZE + 1] = {0};
uint8_t incomingLength = 0;
uint8_t expectedChunk = 0;
uint8_t expectedChunks = 0;


bool sendMessage(const uint8_t *message, uint8_t length)
{
    const uint8_t chunkCount =
        (length + FRAME_DATA_SIZE - 1) / FRAME_DATA_SIZE;

    radio.stopListening();
    for (uint8_t chunk = 0; chunk < chunkCount; ++chunk) {
        uint8_t frame[RADIO_FRAME_SIZE] = {0};
        const uint8_t offset = chunk * FRAME_DATA_SIZE;
        const uint8_t remaining = length - offset;
        const uint8_t dataLength = remaining < FRAME_DATA_SIZE
                                     ? remaining
                                     : FRAME_DATA_SIZE;

        frame[0] = FRAME_MAGIC;
        frame[1] = chunk;
        frame[2] = chunkCount;
        frame[3] = dataLength;
        memcpy(&frame[FRAME_HEADER_SIZE], &message[offset], dataLength);

        if (!radio.write(frame, RADIO_FRAME_SIZE)) {
            radio.startListening();
            return false;
        }
        delay(2);
    }
    radio.startListening();
    return true;
}


void receiveFrame()
{
    uint8_t frame[RADIO_FRAME_SIZE];
    radio.read(frame, RADIO_FRAME_SIZE);

    const uint8_t chunk = frame[1];
    const uint8_t chunkCount = frame[2];
    const uint8_t dataLength = frame[3];

    if (frame[0] != FRAME_MAGIC || chunkCount == 0 ||
        dataLength > FRAME_DATA_SIZE) {
        return;
    }

    if (chunk == 0) {
        incomingLength = 0;
        expectedChunk = 0;
        expectedChunks = chunkCount;
    }

    if (chunk != expectedChunk || chunkCount != expectedChunks ||
        static_cast<uint16_t>(incomingLength) + dataLength > MESSAGE_SIZE) {
        incomingLength = 0;
        expectedChunk = 0;
        expectedChunks = 0;
        return;
    }

    memcpy(&incoming[incomingLength], &frame[FRAME_HEADER_SIZE], dataLength);
    incomingLength += dataLength;
    ++expectedChunk;

    if (expectedChunk == expectedChunks) {
        incoming[incomingLength] = 0;
        Serial.print(F("\r\nReceived: "));
        Serial.println(reinterpret_cast<const char *>(incoming));
        Serial.print(F("> "));
        incomingLength = 0;
        expectedChunk = 0;
        expectedChunks = 0;
    }
}

}  // namespace


void setup()
{
    Serial.begin(115200);
    Serial.println();
    Serial.println(F("nRF24 two-way radio initialization"));

    if (!radio.begin()) {
        Serial.println(F("ERROR: nRF24L01+ was not detected."));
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
    radio.setRetries(5, 15);
    radio.disableDynamicPayloads();
    radio.setPayloadSize(RADIO_FRAME_SIZE);
    radio.openWritingPipe(RADIO_ADDRESS);
    radio.openReadingPipe(0, RADIO_ADDRESS);

    if (!radio.isChipConnected()) {
        Serial.println(F("ERROR: Communication with the nRF24L01+ failed."));
        while (true) {
            delay(1000);
        }
    }

    radio.startListening();
    Serial.println(F("Two-way radio ready. Type up to 100 characters:"));
    Serial.print(F("> "));
}


void loop()
{
    while (radio.available()) {
        receiveFrame();
    }

    if (Serial.available() == 0) {
        return;
    }

    const int input = Serial.read();
    if (input == '\r' || input == '\n') {
        if (outgoingLength == 0) {
            return;
        }

        Serial.println();
        const bool sent = sendMessage(outgoing, outgoingLength);
        Serial.println(sent ? F("Sent") : F("Send failed"));
        memset(outgoing, 0, sizeof(outgoing));
        outgoingLength = 0;
        Serial.print(F("> "));
    } else if (input == '\b' || input == 0x7F) {
        if (outgoingLength != 0) {
            outgoing[--outgoingLength] = 0;
            Serial.print(F("\b \b"));
        }
    } else if (outgoingLength < MESSAGE_SIZE) {
        outgoing[outgoingLength++] = static_cast<uint8_t>(input);
        Serial.write(input);
    }
}
