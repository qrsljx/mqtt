#ifndef __MQ2_H
#define __MQ2_H

#include "stm32f1xx_hal.h"
#include "stm32f1xx_hal_adc.h"

#define MQ2_ADC_BUFFER_SIZE 10  // 缓冲区大小
#define MQ2_REF_VOLTAGE 3.3f    // 参考电压

typedef struct
{
    /* 洁净空气基线 ADC 值 */
    uint16_t baseline_adc;
    /* 当前 ADC 值相对基线的增量 */
    uint16_t relative_adc;
} MQ2_Data_t;
#define LIGHT_QUEUE_ITEM_SIZE  sizeof(MQ2_Data_t)

extern ADC_HandleTypeDef hadc1;
extern uint32_t mq2_adc_buffer[MQ2_ADC_BUFFER_SIZE];

void MQ2_Init(void);
uint16_t MQ2_Read_ADC(void);
/* 读取一组完整的 MQ2 数据，便于任务或显示模块直接使用 */
void MQ2_ReadData(MQ2_Data_t *data);
/* 获取洁净空气基线 ADC 值 */
uint16_t MQ2_GetBaselineADC(void);
/* 获取相对基线的 ADC 增量 */
uint16_t MQ2_GetRelativeADC(void);

#endif
