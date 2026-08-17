#include "usart_dma_frame.h"
#include "udf_frame_test.h"
#include "app_motor.h"
#include "app_usart.h"
#include "usart.h"
#include "cmd_handler.h"

void udf_frame_test(void) {
	app_usart1_init();
	while(1) {
		UDF_FrameDesc *frame = UDF_FramePop(&u1_udf_cb);
		if (frame != NULL)
		{
			uint16_t len = frame->end - frame->start + 1;

			// 仅处理长度在合理范围内的帧 (1~128字节)
			if (len <= U1_RX_MAX)
			{
				// 复制到局部缓冲区并添加字符串终止符
				char buf[U1_RX_MAX];
				uint8_t i;
				for (i = 0; i < len; i++) {
					buf[i] = frame->start[i];
				}
				buf[len] = '\0';
				
				handle_cmd(buf);
				
				/**
				// 尝试命令解析
				float val;
				if (sscanf(buf, "duty=%f",  &val) == 1) { 
					app_motor_set(val);
					My_USART_Printf(USART1, "duty set to %.2f\r\n", val);
				} else {
					// 非命令 → 回显
					My_USART_Printf(USART1, "RX[%d]: ", len);
					// My_USART_Printf(frame->start, len);
					My_USART_Printf(USART1, "\r\n");
				}**/
			} else {
				// 长帧仅回显长度
				My_USART_Printf(USART1, "RX[%d]: ", len);
				// My_USART_Printf(frame->start, len);
				My_USART_Printf(USART1, "\r\n");
			}
		}
	}
}
