#include "app_motor.h"
#include "delay.h"

void pwm_test(void) {
	app_motor_init();
	app_motor_set(30);
	
	Delay(2000);
	
	app_motor_set(50);
	
	while(1) {}
}
