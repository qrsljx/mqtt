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
#include "gy302.h"
#include "mq2.h"
#include "oled.h"
#include "stdio.h"
#include "usart.h"
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* 传感器数据结构体，包含MQ2和GY302的数据 */
typedef struct {
  MQ2_Data_t mq2_data;    /* MQ2烟雾传感器数据 */
  uint16_t gy302_value;    /* GY302光照传感器数据 */
} SensorData_t;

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
/* Definitions for dataTask */
osThreadId_t dataTaskHandle;
const osThreadAttr_t dataTask_attributes = {
  .name = "dataTask",
  .stack_size = 128 * 4,
  .priority = (osPriority_t) osPriorityNormal,
};
/* Definitions for OLEDShowTask */
osThreadId_t OLEDShowTaskHandle;
const osThreadAttr_t OLEDShowTask_attributes = {
  .name = "OLEDShowTask",
  .stack_size = 128 * 4,
  .priority = (osPriority_t) osPriorityLow,
};
/* Definitions for datasendTask */
osThreadId_t datasendTaskHandle;
const osThreadAttr_t datasendTask_attributes = {
  .name = "datasendTask",
  .stack_size = 128 * 4,
  .priority = (osPriority_t) osPriorityLow,
};
/* Definitions for lightQueue */
osMessageQueueId_t lightQueueHandle;
const osMessageQueueAttr_t lightQueue_attributes = {
  .name = "lightQueue"
};
/* Definitions for esp8266Task */
osMessageQueueId_t esp8266TaskHandle;
const osMessageQueueAttr_t esp8266Task_attributes = {
  .name = "esp8266Task"
};

/* Private function prototypes -----------------------------------------------*/
/* USER CODE BEGIN FunctionPrototypes */

/* USER CODE END FunctionPrototypes */

void StartdataTask(void *argument);
void StartOLEDShowTask02(void *argument);
void StartdatasendTask(void *argument);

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
  /* creation of lightQueue */
  lightQueueHandle = osMessageQueueNew (16, sizeof(SensorData_t), &lightQueue_attributes);

  /* creation of esp8266Task */
  esp8266TaskHandle = osMessageQueueNew (16, sizeof(SensorData_t), &esp8266Task_attributes);

  /* USER CODE BEGIN RTOS_QUEUES */
  /* add queues, ... */
  /* USER CODE END RTOS_QUEUES */

  /* Create the thread(s) */
  /* creation of dataTask */
  dataTaskHandle = osThreadNew(StartdataTask, NULL, &dataTask_attributes);

  /* creation of OLEDShowTask */
  OLEDShowTaskHandle = osThreadNew(StartOLEDShowTask02, NULL, &OLEDShowTask_attributes);

  /* creation of datasendTask */
  datasendTaskHandle = osThreadNew(StartdatasendTask, NULL, &datasendTask_attributes);

  /* USER CODE BEGIN RTOS_THREADS */
  /* add threads, ... */
  /* USER CODE END RTOS_THREADS */

  /* USER CODE BEGIN RTOS_EVENTS */
  /* add events, ... */
  /* USER CODE END RTOS_EVENTS */

}

/* USER CODE BEGIN Header_StartdataTask */
/**
  * @brief  Function implementing the dataTask thread.
  * @param  argument: Not used
  * @retval None
  */
/* USER CODE END Header_StartdataTask */
void StartdataTask(void *argument)
{
  /* USER CODE BEGIN StartdataTask */
  /* 初始化传感器 */
  MQ2_Init();
  gy302_init();
  
  /* 传感器数据结构体 */
  SensorData_t sensor_data;
  
  /* Infinite loop */
  for(;;)
  {
    /* 读取MQ2数据 */
    MQ2_ReadData(&sensor_data.mq2_data);
    
    /* 读取GY302数据 */
    sensor_data.gy302_value = gy302_read_light();
    
    /* 发送数据到lightQueueHandle队列，用于OLED显示 */
    osMessageQueuePut(lightQueueHandle, &sensor_data, 0, osWaitForever);
    
    /* 发送数据到esp8266TaskHandle队列，用于ESP8266发送 */
    osMessageQueuePut(esp8266TaskHandle, &sensor_data, 0, osWaitForever);
    
    /* 延迟一段时间，控制数据采集频率 */
    osDelay(1000);
  }
  /* USER CODE END StartdataTask */
}

/* USER CODE BEGIN Header_StartOLEDShowTask02 */
/**
* @brief Function implementing the OLEDShowTask thread.
* @param argument: Not used
* @retval None
*/
/* USER CODE END Header_StartOLEDShowTask02 */
void StartOLEDShowTask02(void *argument)
{
  /* USER CODE BEGIN StartOLEDShowTask02 */
  /* 从消息队列中接收传感器数据 */
  SensorData_t sensor_data;
  /* Infinite loop */
  for(;;)
  {
    if (osMessageQueueGet(lightQueueHandle, &sensor_data, NULL, osWaitForever) == osOK)
    {
      OLED_Clear();
      /* 第 1 行显示洁净空气基线值 */
      OLED_ShowString(1, 1, "BASE:");
      OLED_ShowNum(1, 6, sensor_data.mq2_data.baseline_adc, 4);
      /* 第 2 行显示相对基线的气体增量 */
      OLED_ShowString(2, 1, "GAS:");
      OLED_ShowNum(2, 5, sensor_data.mq2_data.relative_adc, 4);
      /* 第 3 行显示光照强度 */
      OLED_ShowString(3, 1, "LIGHT:");
      OLED_ShowNum(3, 7, sensor_data.gy302_value, 4);
    }
  }
  /* USER CODE END StartOLEDShowTask02 */
}

/* USER CODE BEGIN Header_StartdatasendTask */
/**
* @brief Function implementing the datasendTask thread.
* @param argument: Not used
* @retval None
*/
/* USER CODE END Header_StartdatasendTask */
void StartdatasendTask(void *argument)
{
  /* USER CODE BEGIN StartdatasendTask */
  /* 从消息队列中接收传感器数据 */
  SensorData_t sensor_data;
  /* 发送缓冲区 */
  uint8_t send_buffer[64];
  /* 发送长度 */
  uint16_t send_length;
  
  /* Infinite loop */
  for(;;)
  {
    if (osMessageQueueGet(esp8266TaskHandle, &sensor_data, NULL, osWaitForever) == osOK)
    {
      /* 格式化数据为JSON格式，方便ESP8266解析 */
      send_length = sprintf((char*)send_buffer, "{\"mq2\":{\"baseline\":%d,\"relative\":%d},\"gy302\":%d}\r\n", 
                           sensor_data.mq2_data.baseline_adc, 
                           sensor_data.mq2_data.relative_adc, 
                           sensor_data.gy302_value);
      
      /* 通过USART1发送数据给ESP8266 */
      HAL_UART_Transmit(&huart1, send_buffer, send_length, HAL_MAX_DELAY);
    }
  }
  /* USER CODE END StartdatasendTask */
}

/* Private application code --------------------------------------------------*/
/* USER CODE BEGIN Application */

/* USER CODE END Application */

