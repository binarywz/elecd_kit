#include "stm32f10x.h"
#include "app_motor.h"
#include "pwm_test.h"
#include "udf_frame_test.h"

int main(void) {
	
	pwm_test();
	udf_frame_test();
	
	while(1) {
	}
}
