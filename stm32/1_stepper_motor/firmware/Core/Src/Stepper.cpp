#include "Stepper.hpp"



Motor::Motor(
		TIM_HandleTypeDef *tim, uint32_t channel,
		GPIO_TypeDef *dir_port, uint16_t dir_pin,
		uint32_t pulses_per_rev
) {
	this->tim_ = tim;
	this->channel_ = channel;
	this->dir_port_ = dir_port;
	this->dir_pin_ = dir_pin;

	this->pulses_per_rev_ = pulses_per_rev;
	this->speed_ = 0;

	this->step_target_ = 0;
	this->step_count_ = 0;
	this->stepper_busy_ = false;
	this->move_completed_ = false;
}

bool Motor::step(uint32_t steps, bool direction) {

    if (this->stepper_busy_ || steps == 0 || this->speed_ == 0) {
        return false;
    }

    this->step_target_ = steps;
    this->step_count_ = 0;
    this->stepper_busy_ = true;
	this->move_completed_ = false;

	if(direction) {
		HAL_GPIO_WritePin(this->dir_port_, this->dir_pin_, GPIO_PIN_SET);
	} else {
		HAL_GPIO_WritePin(this->dir_port_, this->dir_pin_, GPIO_PIN_RESET);
	}
    HAL_Delay(1);

    __HAL_TIM_SET_COUNTER(this->tim_, 0);
    __HAL_TIM_CLEAR_FLAG(this->tim_, TIM_FLAG_UPDATE);
    if (HAL_TIM_PWM_Start_IT(this->tim_, this->channel_) != HAL_OK) {
        this->stepper_busy_ = false;
        return false;
    }

    return true;
}


void Motor::onTimerPeriodElapsed(TIM_HandleTypeDef* htim)
{
    if (htim->Instance != tim_->Instance) {
        return;
    }

    if (!this->stepper_busy_) {
        return;
    }

    this->step_count_++;

    if (this->step_count_ >= this->step_target_) {
    	HAL_TIM_PWM_Stop_IT(this->tim_, this->channel_);
        this->stepper_busy_ = false;
        this->move_completed_ = true;
    }
}

bool Motor::isBusy() const {
	return this->stepper_busy_;
}

bool Motor::takeMoveCompleted() {
	if (!this->move_completed_) {
		return false;
	}

	this->move_completed_ = false;
	return true;
}

void Motor::setSpeed(uint32_t rpm) {
	if(rpm == 0) return;
	// derived from this formula:  RPM = freq / pulses_per_rev * 60
	this->speed_ = rpm;
	uint32_t freq = (rpm * this->pulses_per_rev_) / 60;
	 this->setFreq(freq);
}

void Motor::setFreq(uint32_t freq) {
	if(freq == 0) return;

    uint32_t timer_tick_hz = 1000000; // 1 MHz timer tick TODO: get this value from settings
    uint32_t arr = (timer_tick_hz / freq) - 1;

    if(arr < 10) arr = 10;
    __HAL_TIM_SET_AUTORELOAD(this->tim_, arr);

    uint32_t ccr = ((arr + 1) / 5);
    __HAL_TIM_SET_COMPARE(this->tim_, this->channel_, ccr);

    // Force timer to load new ARR value
    HAL_TIM_GenerateEvent(this->tim_, TIM_EVENTSOURCE_UPDATE);
}
