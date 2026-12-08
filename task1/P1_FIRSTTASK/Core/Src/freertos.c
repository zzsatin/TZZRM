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
volatile uint32_t ledtogglecount; // Counter for LED toggles
volatile uint32_t ledinterval; // Interval between the last two toggles, in MICROseconds (DWT)
volatile uint32_t ledintervalmin; // Minimum toggle interval so far, in MICROseconds (DWT)
volatile uint32_t ledintervalmax; // Maximum toggle interval so far, in MICROseconds (DWT)
volatile uint8_t ledhassample; // 1 = at least one valid interval has been measured
/* USER CODE END Variables */
/* Definitions for defaultTask */
osThreadId_t defaultTaskHandle;
const osThreadAttr_t defaultTask_attributes = {
  .name = "defaultTask",
  .stack_size = 128 * 4,
  .priority = (osPriority_t) osPriorityNormal,
};

/* Private function prototypes -----------------------------------------------*/
/* USER CODE BEGIN FunctionPrototypes */

/* USER CODE END FunctionPrototypes */

void StartDefaultTask(void *argument);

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

  /* USER CODE BEGIN RTOS_QUEUES */
  /* add queues, ... */
  /* USER CODE END RTOS_QUEUES */

  /* Create the thread(s) */
  /* creation of defaultTask */
  defaultTaskHandle = osThreadNew(StartDefaultTask, NULL, &defaultTask_attributes);

  /* USER CODE BEGIN RTOS_THREADS */
  /* add threads, ... */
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

  /* Enable the DWT cycle counter: microsecond resolution instead of 1 ms ticks.
     CYCCNT counts HCLK cycles (72 MHz here) and wraps around every ~59.6 s. */
  CoreDebug->DEMCR |= CoreDebug_DEMCR_TRCENA_Msk;
  DWT->CYCCNT = 0U;
  DWT->CTRL |= DWT_CTRL_CYCCNTENA_Msk;

  const uint32_t cyclesPerUs = SystemCoreClock / 1000000U; // 72 when running at 72 MHz
  uint32_t lastCycle = 0U;        // CYCCNT value at the previous toggle
  uint8_t  havePrevCycle = 0U;    // 1 = lastCycle holds a real previous toggle

  /* Infinite loop */
  for(;;)
  {
    /* Take the timestamp at the very instant of the toggle */
    uint32_t nowCycle = DWT->CYCCNT;

    HAL_GPIO_TogglePin(RED_GPIO_Port, RED_Pin);
    ledtogglecount++;              // Increment the LED toggle count

    if(havePrevCycle)              // Two toggles known, so an interval can be computed
    {
      /* 32-bit unsigned subtraction stays correct across one CYCCNT wrap-around */
      uint32_t elapsedCycles = nowCycle - lastCycle;
      uint32_t elapsedUs = (elapsedCycles + cyclesPerUs / 2U) / cyclesPerUs; // rounded

      ledinterval = elapsedUs;     // Interval between the last two toggles, in us

      if(!ledhassample)            // The first valid interval seeds min and max
      {
        ledintervalmin = elapsedUs;
        ledintervalmax = elapsedUs;
        ledhassample = 1;
      }
      else                         // Then min/max are tracked normally
      {
        if(elapsedUs < ledintervalmin) ledintervalmin = elapsedUs;
        if(elapsedUs > ledintervalmax) ledintervalmax = elapsedUs;
      }
    }

    lastCycle = nowCycle;
    havePrevCycle = 1U;

    osDelay(500); // Delay for 500 milliseconds
  }
  /* USER CODE END StartDefaultTask */
}

/* Private application code --------------------------------------------------*/
/* USER CODE BEGIN Application */

/* USER CODE END Application */

