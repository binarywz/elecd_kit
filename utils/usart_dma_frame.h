/**
 * @file    uart_dma_frame.h
 * @brief   UART DMA+IDLE 帧接收框架 — 可移植核心模块
 *
 * 零硬件依赖, 只需 stdint.h。用于任何支持 UART IDLE 中断 + DMA 的单片机。
 * 使用方法见文件末尾注释。
 */

#ifndef UART_DMA_FRAME_H
#define UART_DMA_FRAME_H

#include <stdio.h>
#include <stdint.h>

// ============================================================
// 用户可覆盖的配置宏 (在包含此头文件前 #define 即可)
// ============================================================
#ifndef UDF_RING_DEPTH
#define UDF_RING_DEPTH  10      // 帧描述符环形队列深度
#endif

// ============================================================
// 数据结构
// ============================================================

/** 帧描述符 — 记录一帧在接收缓冲区中的起止位置 */
typedef struct {
    uint8_t *start;             // 帧起始字节地址
    uint8_t *end;               // 帧结束字节地址
} UDF_FrameDesc;

/** 控制块 — 管理一个串口的帧接收状态 (支持多实例) */
typedef struct {
    uint16_t       rx_cnt;                      // 累计接收字节数
    UDF_FrameDesc  ring[UDF_RING_DEPTH];        // 帧描述符环形队列
    UDF_FrameDesc *in;                          // 生产者写指针 (ISR 使用)
    UDF_FrameDesc *out;                         // 消费者读指针 (main 使用)
    UDF_FrameDesc *end;                         // 队列尾哨兵
    uint8_t       *buf;                         // 用户提供的接收缓冲区
    uint16_t       buf_size;                    // 缓冲区总大小 (如 2048)
    uint16_t       dma_size;                    // DMA 单次传输字节数 (如 256)
} UDF_CB;

// ============================================================
// API
// ============================================================

/**
 * @brief  初始化帧接收控制块
 * @param  cb       控制块指针
 * @param  buf      用户提供的接收缓冲区
 * @param  buf_size 缓冲区大小 (字节)
 * @param  dma_size DMA 单次传输字节数 (不含 +1), 典型值 256
 */
void UDF_Init(UDF_CB *cb, uint8_t *buf, uint16_t buf_size, uint16_t dma_size);

/**
 * @brief  重置控制块 (清空所有帧, 从头开始)
 */
void UDF_Reset(UDF_CB *cb);

/**
 * @brief  记录一帧完成 (在 IDLE ISR 中调用)
 * @param  cb              控制块指针
 * @param  bytes_received  本帧收到的字节数 (= DMA总传输数 - DMA剩余计数)
 * @return 下一段 DMA 传输的目标内存地址, 调用者写入 DMA 寄存器
 *
 * 注意: 此函数本身不操作任何硬件, 返回的地址由调用者负责写入 DMA。
 */
uint8_t *UDF_FramePush(UDF_CB *cb, uint16_t bytes_received);

/**
 * @brief  取出一帧 (在 main 循环中调用)
 * @param  cb  控制块指针
 * @return 帧描述符指针, 无新帧返回 NULL
 *
 * 取出后通过 frame->start 和 frame->end 访问帧数据.
 * 帧长度 = frame->end - frame->start + 1.
 */
UDF_FrameDesc *UDF_FramePop(UDF_CB *cb);

#endif /* UART_DMA_FRAME_H */

/*
 * ============================================================
 * 移植到新 MCU 的步骤
 * ============================================================
 *
 * 1. 将 uart_dma_frame.h 和 uart_dma_frame.c 复制到项目
 *
 * 2. 定义缓冲区和控制块:
 *       static uint8_t rx_buf[2048];
 *       static UDF_CB   rx_cb;
 *
 * 3. 初始化:
 *       UDF_Init(&rx_cb, rx_buf, 2048, 256);
 *       // 然后配置 UART + DMA (开启 IDLE 中断, DMA 非循环模式),
 *       // DMA 的起始地址设为 rx_buf, 传输数设为 257 (dma_size + 1)
 *
 * 4. 在 UART ISR 中:
 *       void UARTx_IRQHandler(void) {
 *           if (idle_flag_set) {
 *               clear_idle_flag();                    // 读 SR + DR
 *               uint16_t n = dma_total - dma_remain;  // 读取 DMA 剩余计数
 *               uint8_t *next = UDF_FramePush(&rx_cb, n);
 *               dma_stop();
 *               dma_set_addr(next);
 *               dma_set_count(dma_size + 1);
 *               dma_start();
 *           }
 *       }
 *
 * 5. 在 main 循环中:
 *       UDF_FrameDesc *f = UDF_FramePop(&rx_cb);
 *       if (f) {
 *           uint16_t len = f->end - f->start + 1;
 *           // 处理 f->start[0..len-1]
 *       }
 */
