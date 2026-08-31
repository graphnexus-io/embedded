#pragma once

#include "main.h"


class Motor {
public:
	Motor(
			TIM_HandleTypeDef *tim, uint32_t channel,
			GPIO_TypeDef *dir_port, uint16_t dir_pin,
			uint32_t pulses_per_rev_
	);

	bool step(uint32_t, bool);
	void setSpeed(uint32_t);
	void onTimerPeriodElapsed(TIM_HandleTypeDef* htim);
	bool isBusy() const;
	bool takeMoveCompleted();


private:
	TIM_HandleTypeDef *tim_;
	uint32_t channel_;
	GPIO_TypeDef *dir_port_;
	uint16_t dir_pin_;

	uint32_t pulses_per_rev_;
	uint32_t speed_;

	volatile uint32_t step_target_;
	volatile uint32_t step_count_;
	volatile bool stepper_busy_;
	volatile bool move_completed_;

	void setFreq(uint32_t freq);
};
