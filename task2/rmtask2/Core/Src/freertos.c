/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * File Name          : freertos.c
  * Description        : Code for freertos applications
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2026 STMicroelectronics.
  * All rights reserved.
  *
  * This software is licensed under terms that can be found in the LICENSE file
  * in the root directory of this software component.
  * If no LICENSE file comes with this software, it is provided AS-IS.
  *
  ******************************************************************************
  */
/* USER CODE END Header */

/* Includes ------------------------------------------------------------------*/
#include "FreeRTOS.h"
#include "task.h"
#include "main.h"
#include "cmsis_os.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include <stdio.h>
#include "app_uart.h"      // 应用层：串口接收（DMA + 队列）
#include "app_proto.h"     // 业务层：协议解析
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/
/* USER CODE BEGIN Variables */

/* USER CODE END Variables */

/* Definitions for defaultTask */
osThreadId_t defaultTaskHandle;
const osThreadAttr_t defaultTask_attributes = {
  .name = "defaultTask",
  .stack_size = 128 * 4,
  .priority = (osPriority_t) osPriorityNormal,
};

/* Definitions for ledtask */
osThreadId_t ledtaskHandle;
const osThreadAttr_t ledtask_attributes = {
  .name = "ledtask",
  .stack_size = 256 * 4,          // 1 KB：任务里要跑 printf
  .priority = (osPriority_t) osPriorityLow,
};

/* Definitions for uarttask */
osThreadId_t uarttaskHandle;
const osThreadAttr_t uarttask_attributes = {
  .name = "uarttask",
  .stack_size = 512 * 4,
  .priority = (osPriority_t) osPriorityNormal,
};

/* Definitions for uartQueue */
osMessageQueueId_t uartQueueHandle;
const osMessageQueueAttr_t uartQueue_attributes = {
  .name = "uartQueue"
};

/* Private function prototypes -----------------------------------------------*/
/* USER CODE BEGIN FunctionPrototypes */

/* USER CODE END FunctionPrototypes */

void StartDefaultTask(void *argument);
void StartTask02(void *argument);
void StartTask03(void *argument);

void MX_FREERTOS_Init(void); /* (MISRA C 2004 rule 8.1) */

/**
  * @brief  FreeRTOS initialization
  * @param  None
  * @retval None
  */
void MX_FREERTOS_Init(void) {

  /* USER CODE BEGIN Init */

  /* USER CODE END Init */

  /* USER CODE BEGIN RTOS_MUTEX */
  /* add mutexes, ... */
  /* USER CODE END RTOS_MUTEX */

  /* USER CODE BEGIN RTOS_SEMAPHORES */
  /* add semaphores, ... */
  /* USER CODE END RTOS_SEMAPHORES */

  /* USER CODE BEGIN RTOS_TIMERS */
  /* start timers, add new ones, ... */
  /* USER CODE END RTOS_TIMERS */

  /* Create the queue(s) */
  /* creation of uartQueue */
  uartQueueHandle = osMessageQueueNew (16, 66, &uartQueue_attributes);

  /* USER CODE BEGIN RTOS_QUEUES */
  /* add queues, ... */
  /* USER CODE END RTOS_QUEUES */

  /* Create the thread(s) */
  /* creation of defaultTask */
  defaultTaskHandle = osThreadNew(StartDefaultTask, NULL, &defaultTask_attributes);

  /* creation of ledtask */
  ledtaskHandle = osThreadNew(StartTask02, NULL, &ledtask_attributes);

  /* creation of uarttask */
  uarttaskHandle = osThreadNew(StartTask03, NULL, &uarttask_attributes);

  /* USER CODE BEGIN RTOS_THREADS */
  // 队列和任务都建好了，现在启动串口接收（必须放在队列创建之后）
  app_uart_start();
  /* USER CODE END RTOS_THREADS */

  /* USER CODE BEGIN RTOS_EVENTS */
  /* add events, ... */
  /* USER CODE END RTOS_EVENTS */

}

/* USER CODE BEGIN Header_StartDefaultTask */
/**
  * @brief  Function implementing the defaultTask thread.
  * @param  argument: Not used
  * @retval None
  */
/* USER CODE END Header_StartDefaultTask */
void StartDefaultTask(void *argument)
{
  /* USER CODE BEGIN StartDefaultTask */
  (void)argument;

  // 占位任务，本工程用不到
  for(;;)
  {
    osDelay(1);
  }
  /* USER CODE END StartDefaultTask */
}

/* USER CODE BEGIN Header_StartTask02 */
/**
* @brief Function implementing the ledtask thread.
* @param argument: Not used
* @retval None
*/
/* USER CODE END Header_StartTask02 */
void StartTask02(void *argument)
{
  /* USER CODE BEGIN StartTask02 */
  uint32_t n = 0;

  (void)argument;

  for(;;)
  {
    HAL_GPIO_TogglePin(RED_GPIO_Port, RED_Pin);   // PB0 翻转，间隔 500 ms
    n++;

    // 每 20 次翻转 = 10 秒，打印一次统计
    if ((n % 20u) == 0u)
    {
      motor_feedback fb = g_motor;                // 先取快照，避免打印期间被刷新
      printf("[stat] ev=%lu task=%lu drop=%lu | ok=%lu crc=%lu fmt=%lu | spd*100=%ld pos*100=%ld cur*100=%ld\r\n",
             (unsigned long)uart_event,
             (unsigned long)uart_task,
             (unsigned long)uart_drop,
             (unsigned long)proto_ok,
             (unsigned long)proto_crc_err,
             (unsigned long)proto_fmt_err,
             (long)(fb.speed * 100.0f),
             (long)(fb.position * 100.0f),
             (long)(fb.current * 100.0f));
    }

    osDelay(500);
  }
  /* USER CODE END StartTask02 */
}

/* USER CODE BEGIN Header_StartTask03 */
/**
* @brief Function implementing the uarttask thread.
* @param argument: Not used
* @retval None
*/
/* USER CODE END Header_StartTask03 */
void StartTask03(void *argument)
{
  /* USER CODE BEGIN StartTask03 */
  uart_message message;

  (void)argument;

  for(;;)
  {
    // 队列空 → 阻塞在这里，CPU 让给别的任务（这就是"不轮询"）
    if (app_uart_fetch(&message, osWaitForever) == 0)
    {
      // 解析放在任务里，不在中断里做
      app_proto_feed(message.data, message.len);
    }
  }
  /* USER CODE END StartTask03 */
}

/* Private application code --------------------------------------------------*/
/* USER CODE BEGIN Application */

/* USER CODE END Application */
