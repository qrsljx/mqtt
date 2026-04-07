#include "mq2.h"

uint32_t mq2_adc_buffer[MQ2_ADC_BUFFER_SIZE];

/* DMA 采样完成标志，在 ADC 完成回调中置位 */
static volatile uint8_t mq2_adc_ready = 0;
/* DMA 采样错误标志，在 ADC 错误回调中置位 */
static volatile uint8_t mq2_adc_error = 0;
/* 洁净空气环境下记录的 ADC 基线值 */
static uint16_t mq2_baseline_adc = 0;
//初始化状态缓存，并获取基准线
void MQ2_Init(void)
{
    uint32_t adc_sum = 0;

    /* 初始化运行时状态和缓存 */
    mq2_adc_ready = 0;
    mq2_adc_error = 0;
    mq2_baseline_adc = 0;
    for (uint8_t i = 0; i < MQ2_ADC_BUFFER_SIZE; i++) {
        mq2_adc_buffer[i] = 0;
    }

    /* 给传感器和模拟电路一个简单稳定时间 */
    HAL_Delay(200);

    /* 在当前环境下采样多次，作为洁净空气基线 */
    for (uint8_t i = 0; i < MQ2_ADC_BUFFER_SIZE; i++) {
        uint16_t adc_value = MQ2_Read_ADC();

        adc_sum += adc_value;
        HAL_Delay(20);
    }

    mq2_baseline_adc = (uint16_t)(adc_sum / MQ2_ADC_BUFFER_SIZE);
}
/* 一次读取一次 ADC 值 */
uint16_t MQ2_Read_ADC(void)
{
    uint32_t start_tick = HAL_GetTick();

    /* 每次启动新采样前清除状态位 */
    mq2_adc_ready = 0;
    mq2_adc_error = 0;

    /* 启动 ADC + DMA，当前只采 1 个值到缓冲区第 0 项 */
    if (HAL_ADC_Start_DMA(&hadc1, mq2_adc_buffer, 1) != HAL_OK) {
        return 0;
    }

    /* 等待回调置位完成标志，超时则停止 DMA 返回 0 */
    while ((mq2_adc_ready == 0U) && (mq2_adc_error == 0U)) {
        if ((HAL_GetTick() - start_tick) >= 50U) {
            HAL_ADC_Stop_DMA(&hadc1);
            return 0;
        }
    }

    HAL_ADC_Stop_DMA(&hadc1);

    if (mq2_adc_error != 0U) {
        return 0;
    }

    return (uint16_t)mq2_adc_buffer[0];
}

/* 将当前基线值和相对增量打包成一组数据 */
void MQ2_ReadData(MQ2_Data_t *data)
{
    if (data == NULL) {
        return;
    }

    MQ2_Read_ADC();

    data->baseline_adc = mq2_baseline_adc;
    // 计算相对增量 
    if ((uint16_t)mq2_adc_buffer[0] <= mq2_baseline_adc) {
        data->relative_adc = 0;
    } else {
        data->relative_adc = (uint16_t)mq2_adc_buffer[0] - mq2_baseline_adc;
    }
}

/* ADC DMA 采样完成后通知主流程读取完成 */
void HAL_ADC_ConvCpltCallback(ADC_HandleTypeDef *hadc)
{
    if (hadc->Instance == ADC1) {
        mq2_adc_ready = 1;
    }
}

/* ADC 异常时置位错误标志，主流程会返回 0 */
void HAL_ADC_ErrorCallback(ADC_HandleTypeDef *hadc)
{
    if (hadc->Instance == ADC1) {
        mq2_adc_error = 1;
    }
}


