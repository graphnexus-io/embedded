#include <cstdio>
#include <cstring>
#include <cstdlib>

#include "App.hpp"
#include "main.h"
#include "Led.hpp"
#include "Fan.hpp"
#include "UserBtn.hpp"
#include "Stepper.hpp"


static const uint32_t DEFAULT_PULSES_PER_REVOLUTION = 800;
static const uint32_t MAX_MOVE_PULSES = 1000000;
static const uint32_t MIN_RPM = 1;
static const uint32_t MAX_RPM = 300;

extern TIM_HandleTypeDef htim2;
extern UART_HandleTypeDef hlpuart1;
static Motor motor(&htim2, TIM_CHANNEL_1, DIR_GPIO_Port, DIR_Pin, DEFAULT_PULSES_PER_REVOLUTION);
static uint32_t activeMovePulses = 0;


static bool uartReadLine(char* buffer, size_t maxLen)
{
    static size_t index = 0;
    uint8_t ch = 0;

    // Non-blocking-ish receive: waits only 1 ms
    if (HAL_UART_Receive(&hlpuart1, &ch, 1, 1) != HAL_OK) {
        return false;
    }

    if (ch == '\r') {
        return false;
    }

    if (ch == '\n') {
        buffer[index] = '\0';
        index = 0;
        return true;
    }

    if (index < maxLen - 1) {
        buffer[index++] = static_cast<char>(ch);
    } else {
        // overflow protection
        index = 0;
        buffer[0] = '\0';
    }

    return false;
}

static void handleCommand(const char* line)
{
    char command[16] = {0};
    char directionText[16] = {0};
    uint32_t pulses = 0;
    uint32_t rpm = 0;

    char extra[2] = {0};
    int parsed = sscanf(line, "%15s %lu %15s %lu %1s",
                        command,
                        &pulses,
                        directionText,
                        &rpm,
                        extra);

    if (parsed != 4) {
        printf("ERR Invalid command. Use: MOVE <pulses> <CW|CCW> <rpm>\r\n");
        return;
    }

    if (strcmp(command, "MOVE") != 0) {
        printf("ERR Unknown command\r\n");
        return;
    }

    bool direction = false;

    if (strcmp(directionText, "CW") == 0) {
        direction = false;
    } else if (strcmp(directionText, "CCW") == 0) {
        direction = true;
    } else {
        printf("ERR Invalid direction\r\n");
        return;
    }

    if (pulses == 0 || pulses > MAX_MOVE_PULSES) {
        printf("ERR Pulses must be 1..1000000\r\n");
        return;
    }

    if (rpm < MIN_RPM || rpm > MAX_RPM) {
        printf("ERR RPM must be 1..300\r\n");
        return;
    }

    if (motor.isBusy()) {
        printf("ERR Motor is busy\r\n");
        return;
    }

    motor.setSpeed(rpm);
    if (!motor.step(pulses, direction)) {
        printf("ERR Unable to start motor\r\n");
        return;
    }

    activeMovePulses = pulses;
    printf("OK MOVE pulses=%lu dir=%s rpm=%lu\r\n",
           pulses,
           directionText,
           rpm);
}


void App_Init(void)
{
	motor.setSpeed(60);
}

void App_TimerPeriodElapsedCallback(TIM_HandleTypeDef* htim) {
	motor.onTimerPeriodElapsed(htim);
};


void App_Loop(void)
{
    static char line[64];

    if (motor.takeMoveCompleted()) {
        printf("DONE pulses=%lu\r\n", activeMovePulses);
        activeMovePulses = 0;
    }

    if (uartReadLine(line, sizeof(line))) {
        handleCommand(line);
    }
}
