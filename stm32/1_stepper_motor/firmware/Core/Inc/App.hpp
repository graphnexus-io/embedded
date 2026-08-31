#pragma once

#include "main.h"

#ifdef __cplusplus
extern "C" {
#endif

void App_Init(void);
void App_Loop(void);
void App_TimerPeriodElapsedCallback(TIM_HandleTypeDef* htim);

#ifdef __cplusplus
}
#endif
