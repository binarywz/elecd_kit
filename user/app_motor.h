#ifndef APP_MOTOR_H
#define APP_MOTOR_H

#include "stm32f10x.h"

void app_motor_init(void);
void app_motor_set(float duty);

#endif
