#include "UserBtn.hpp"


UserBtn::UserBtn(GPIO_TypeDef *port, uint16_t pin): port_(port), pin_(pin) {
	this->prevState = false;
};


bool UserBtn::wasPressedAndReleased() {
	bool isPressed = (HAL_GPIO_ReadPin(port_, pin_) == GPIO_PIN_SET);
	if(isPressed == true && !this->prevState) {
		this->prevState = true;
		return  false;
	}
	else if(isPressed && this->prevState) {
		return false;
	}
	else if(!isPressed && !this->prevState) {
		return false;
	}
	else if(!isPressed && this->prevState) {
		this->prevState = false;
		return  true;
	}
	return false;
};
