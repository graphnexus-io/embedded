#include "Fan.hpp"



Fan::Fan(TIM_HandleTypeDef *tim, uint32_t channel) {
	this->tim_ = tim;
	this->channel_ = channel;
}


void Fan::start() {
	HAL_TIM_PWM_Start(tim_, channel_);
}

void Fan::stop() {
	HAL_TIM_PWM_Stop(tim_, channel_);
}

void Fan::setDutyCyclePercentage(uint32_t percentage) {
	__HAL_TIM_SET_COMPARE(this->tim_, this->channel_, convertPercentageToCCR(percentage));
}

uint32_t Fan::convertPercentageToCCR(uint32_t percentage) {
	return this->tim_->Init.Period * percentage / 100;
}
