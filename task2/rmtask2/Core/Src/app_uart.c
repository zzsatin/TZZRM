// app_uart.c -- 串口接收：DMA + 空闲中断 + 队列
// 中断里只做 拷贝 / 入队 / 重启，解析在 app_proto.c

#include "app_uart.h"
#include "main.h"
#include "usart.h"

#include <string.h>

extern osMessageQueueId_t uartQueueHandle;

static uint8_t uart_buffer[APP_UART_CHUNK];

volatile uint32_t uart_event;
volatile uint32_t uart_drop;
volatile uint32_t uart_task;

void app_uart_start(void)
{
    (void)HAL_UARTEx_ReceiveToIdle_DMA(&huart2, uart_buffer, APP_UART_CHUNK);
    __HAL_DMA_DISABLE_IT(huart2.hdmarx, DMA_IT_HT);   // 关半传输中断，否则一批数据入队两次
}

int app_uart_fetch(uart_message *out, uint32_t timeout)
{
    if (osMessageQueueGet(uartQueueHandle, out, NULL, timeout) != osOK)
    {
        return -1;
    }
    uart_task++;
    return 0;
}

void HAL_UARTEx_RxEventCallback(UART_HandleTypeDef *huart, uint16_t Size)
{
    uart_message message;

    if ((huart->Instance != USART2) || (Size == 0u) || (Size > APP_UART_CHUNK))
    {
        return;
    }

    uart_event++;

    message.len = Size;
    memcpy(message.data, uart_buffer, Size);          // 先拷走，DMA 下一批会覆盖

    if (osMessageQueuePut(uartQueueHandle, &message, 0u, 0u) != osOK)
    {
        uart_drop++;
    }

    (void)HAL_UARTEx_ReceiveToIdle_DMA(&huart2, uart_buffer, APP_UART_CHUNK);
    __HAL_DMA_DISABLE_IT(huart2.hdmarx, DMA_IT_HT);
}

// printf 重定向到 USART2（syscalls.c 的 _write 会调用）
int __io_putchar(int ch)
{
    uint8_t c = (uint8_t)ch;
    (void)HAL_UART_Transmit(&huart2, &c, 1U, 10U);
    return ch;
}
