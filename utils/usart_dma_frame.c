/**
 * @file    uart_dma_frame.c
 * @brief   UART DMA+IDLE 帧接收框架 — 可移植核心实现
 *
 * 纯 C 逻辑, 无任何 MCU 硬件依赖。
 */

#include "usart_dma_frame.h"

// ============================================================
// UDF_Init
// ============================================================
void UDF_Init(UDF_CB *cb, uint8_t *buf, uint16_t buf_size, uint16_t dma_size)
{
    cb->buf      = buf;
    cb->buf_size = buf_size;
    cb->dma_size = dma_size;
    UDF_Reset(cb);
}

// ============================================================
// UDF_Reset
// ============================================================
void UDF_Reset(UDF_CB *cb)
{
    cb->in      = &cb->ring[0];
    cb->out     = &cb->ring[0];
    cb->end     = &cb->ring[UDF_RING_DEPTH - 1];
    cb->in->start = cb->buf;
    cb->rx_cnt  = 0;
}

// ============================================================
// UDF_FramePush  (ISR 中调用)
// ============================================================
uint8_t *UDF_FramePush(UDF_CB *cb, uint16_t bytes_received)
{
    // 更新累计字节数
    cb->rx_cnt += bytes_received;

    // 记录本帧结束位置
    cb->in->end = &cb->buf[cb->rx_cnt - 1];

    // 生产者指针后移 (放入帧队列)
    cb->in++;
    if (cb->in == cb->end) {
        cb->in = &cb->ring[0];          // 遇到哨兵 → 回绕
    }

    // 为下一帧确定 DMA 起始地址
    if (cb->buf_size - cb->rx_cnt >= cb->dma_size) {
        // 剩余空间充足 → 紧接上一帧末尾
        cb->in->start = &cb->buf[cb->rx_cnt];
    } else {
        // 剩余空间不足 → 回绕到缓冲区头部
        cb->in->start = cb->buf;
        cb->rx_cnt = 0;
    }

    return cb->in->start;   // 返回给调用者写入 DMA 寄存器
}

// ============================================================
// UDF_FramePop  (main 循环中调用)
// ============================================================
UDF_FrameDesc *UDF_FramePop(UDF_CB *cb)
{
    if (cb->out != cb->in) {
        UDF_FrameDesc *frame = cb->out;
        cb->out++;
        if (cb->out == cb->end) {
            cb->out = &cb->ring[0];     // 遇到哨兵 → 回绕
        }
        return frame;
    }
    return NULL;
}
