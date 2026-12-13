/**
 * @file    app_uart.h
 * @brief   应用层 · 串口接收（DMA + IDLE + 队列投递）
 *
 * 分层位置：
 *   硬件层  USART2 + DMA1_Ch6          （CubeMX 配置，不用管）
 *   驱动层  HAL_UARTEx_ReceiveToIdle_DMA（HAL 提供）
 *   应用层  本文件：启动接收、中断回调、取消息
 *   业务层  app_proto.c：组帧 / CRC / 解析
 *   任务层  freertos.c：只调用 app_* 接口
 */
#ifndef APP_UART_H
#define APP_UART_H

#include <stdint.h>
#include "cmsis_os.h"

/* 单批 DMA 缓冲大小；队里每条消息也是这个大小 + 2 字节长度 = 66 */
#define APP_UART_CHUNK   64u

/* 队列消息：本批长度 + 数据副本（sizeof = 66，必须和 CubeMX 里 Item Size 一致） */
typedef struct
{
    uint16_t len;
    uint8_t  data[APP_UART_CHUNK];
} uart_message;

/* 统计计数器：调试时在 Live Expressions 里看 */
extern volatile uint32_t uart_event;   /* 回调次数 */
extern volatile uint32_t uart_drop;    /* 队列满、丢弃次数 */
extern volatile uint32_t uart_task;    /* 任务成功取到消息的次数 */

/**
 * @brief 启动接收。必须在队列创建之后调用（MX_FREERTOS_Init 的 RTOS_THREADS 区）。
 */
void app_uart_start(void);

/**
 * @brief 任务里取一条消息（阻塞等待）。
 * @param out     输出
 * @param timeout tick 数，osWaitForever = 永久阻塞
 * @return 0 成功；-1 超时/失败
 */
int app_uart_fetch(uart_message *out, uint32_t timeout);

#endif /* APP_UART_H */
