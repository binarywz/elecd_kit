#ifndef APP_USART_H
#define APP_USART_H

#include "stm32f10x.h"
#include <stdio.h>
#include <stdint.h>

// ===== 引用可移植帧接收框架 =====
#include "usart_dma_frame.h"

// ===== STM32 工程相关宏 =====
#define U1_RX_SIZE  2048   // 接收缓冲区总大小
#define U1_TX_SIZE  512	   // 发送缓冲区大小
#define U1_RX_MAX   256    // DMA 单次传输字节数

// ===== 全局变量声明 =====
extern UDF_CB  u1_udf_cb;
extern uint8_t u1_rx_buff[U1_RX_SIZE];

void app_usart1_init(void);

#endif
