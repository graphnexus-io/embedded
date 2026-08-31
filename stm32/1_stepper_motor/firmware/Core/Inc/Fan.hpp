#pragma once

#include "main.h"


class Fan {
	public:
		Fan(TIM_HandleTypeDef *tim, uint32_t channel);
	
	void start();
	void stop();
	void setDutyCyclePercentage(uint32_t);

	private:
		void setFreq(uint32_t freq);

		uint32_t convertPercentageToCCR(uint32_t percentage);
		TIM_HandleTypeDef *tim_;
		uint32_t channel_;
};
