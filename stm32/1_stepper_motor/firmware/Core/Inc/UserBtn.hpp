#pragma once


#include "main.h"


class UserBtn {
public:
	UserBtn(GPIO_TypeDef *port, uint16_t pin);
	bool wasPressedAndReleased();

private:
	GPIO_TypeDef *port_;
	uint16_t pin_;

	bool prevState; // True when it was pressed, false when it was release
};
