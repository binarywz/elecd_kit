#include "app_usart.h"

// ===== 全局变量 =====
uint8_t u1_rx_buff[U1_RX_SIZE];          // DMA 接收缓冲区
uint8_t u1_tx_buff[U1_TX_SIZE];          // 发送缓冲区
UDF_CB  u1_udf_cb;                       // 帧控制块

// 私有函数
static void u1_dma_init(void);

void app_usart1_init(void) {
	// 时钟使能
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_USART1, ENABLE);
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA, ENABLE);

	// PA9 = TX (复用推挽), PA10 = RX (浮空输入)
	GPIO_InitTypeDef GPIO_InitStructure;
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF_PP;
	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_9;
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
	GPIO_Init(GPIOA, &GPIO_InitStructure);

	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IPU;
	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_10;
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
	GPIO_Init(GPIOA, &GPIO_InitStructure);

	// USART 配置: 9600 / 8N1
	USART_InitTypeDef USART_InitStructure;
	USART_InitStructure.USART_BaudRate = 9600;
	USART_InitStructure.USART_HardwareFlowControl = USART_HardwareFlowControl_None;
	USART_InitStructure.USART_Mode = USART_Mode_Tx | USART_Mode_Rx;
	USART_InitStructure.USART_Parity = USART_Parity_No;
	USART_InitStructure.USART_StopBits = USART_StopBits_1;
	USART_InitStructure.USART_WordLength = USART_WordLength_8b;
	USART_Init(USART1, &USART_InitStructure);

	// 使能 USART DMA 接收
	USART_DMACmd(USART1, USART_DMAReq_Rx, ENABLE);

	// 只开启 IDLE 中断 (RXNE 由 DMA 处理，不需要 CPU 介入)
	NVIC_PriorityGroupConfig(NVIC_PriorityGroup_2);
	NVIC_InitTypeDef NVIC_InitStructure;
	NVIC_InitStructure.NVIC_IRQChannel = USART1_IRQn;
	NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;
	NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 1;
	NVIC_InitStructure.NVIC_IRQChannelSubPriority = 1;
	NVIC_Init(&NVIC_InitStructure);
	USART_ITConfig(USART1, USART_IT_IDLE, ENABLE);

	// 初始化帧管理
	UDF_Init(&u1_udf_cb, u1_rx_buff, U1_RX_SIZE, U1_RX_MAX);

	// 初始化 DMA
	u1_dma_init();

	USART_Cmd(USART1, ENABLE);
}

// DMA 初始化 (USART1_RX → DMA1_Channel5)
static void u1_dma_init(void)
{
	DMA_InitTypeDef dma_init;

	RCC_AHBPeriphClockCmd(RCC_AHBPeriph_DMA1, ENABLE);

	DMA_DeInit(DMA1_Channel5);

	dma_init.DMA_PeripheralBaseAddr = (uint32_t)(&USART1->DR);
	dma_init.DMA_PeripheralInc = DMA_PeripheralInc_Disable;
	dma_init.DMA_PeripheralDataSize = DMA_PeripheralDataSize_Byte;

	dma_init.DMA_MemoryBaseAddr = (uint32_t)u1_rx_buff;
	dma_init.DMA_MemoryInc = DMA_MemoryInc_Enable;
	dma_init.DMA_MemoryDataSize = DMA_MemoryDataSize_Byte;

	dma_init.DMA_DIR = DMA_DIR_PeripheralSRC;          // 外设→内存
	dma_init.DMA_BufferSize = U1_RX_MAX + 1;           // 257 (比最大帧多1)
	dma_init.DMA_Mode = DMA_Mode_Normal;               // 非循环模式
	dma_init.DMA_Priority = DMA_Priority_High;
	dma_init.DMA_M2M = DMA_M2M_Disable;

	DMA_Init(DMA1_Channel5, &dma_init);

	DMA_Cmd(DMA1_Channel5, ENABLE);
}

// USART1 中断服务函数 (仅 IDLE 中断)
void USART1_IRQHandler(void)
{
	if (USART_GetITStatus(USART1, USART_IT_IDLE) == SET)
	{
		// 步骤1: 清除 IDLE 标志 (读 SR + 读 DR)
		volatile uint8_t tmp = USART1->SR;
		tmp = USART1->DR;
		(void)tmp;

		// 步骤2: 计算本帧收到的字节数
		uint16_t n = (U1_RX_MAX + 1) - DMA_GetCurrDataCounter(DMA1_Channel5);

		// 步骤3: 调用可移植模块记录帧, 获取 DMA 新目标地址
		uint8_t *next_dma_addr = UDF_FramePush(&u1_udf_cb, n);

		// 步骤4: 重设 DMA 并重启
		DMA_Cmd(DMA1_Channel5, DISABLE);
		DMA_SetCurrDataCounter(DMA1_Channel5, U1_RX_MAX + 1);
		DMA1_Channel5->CMAR = (uint32_t)next_dma_addr;
		DMA_Cmd(DMA1_Channel5, ENABLE);
	}
}
