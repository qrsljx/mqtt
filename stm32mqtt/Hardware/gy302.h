#ifndef __GY302_H
#define __GY302_H

#include "gpio.h"
#include "stm32f1xx_hal.h"


#define SCL_H HAL_GPIO_WritePin(GPIOB, GPIO_PIN_12, GPIO_PIN_SET)
#define SCL_L HAL_GPIO_WritePin(GPIOB, GPIO_PIN_12, GPIO_PIN_RESET)
#define SDA_H HAL_GPIO_WritePin(GPIOB, GPIO_PIN_13, GPIO_PIN_SET)
#define SDA_L HAL_GPIO_WritePin(GPIOB, GPIO_PIN_13, GPIO_PIN_RESET)

/* GY302 I2C 地址和命令 */
#define GY302_I2C_ADDR          0x23                   /* 7-bit 设备地址 */
#define GY302_WRITE_ADDR        ((GY302_I2C_ADDR << 1) | 0) /* 写地址 */
#define GY302_READ_ADDR         ((GY302_I2C_ADDR << 1) | 1) /* 读地址 */
#define GY302_CMD_CONT_HIGH_RES 0x10                   /* 连续高分辨率测量模式 */

/* GY302 模块初始化 */
void gy302_init(void);

/* 读取光照数据 */
uint16_t gy302_read_light(void);   /* 从 GY302 读取 16 位测量结果 */


/* ACK/NACK 处理 */
void gy302_sendack(uint8_t ack);   /* 发送 ACK (1) 或 NACK (0) */
uint8_t gy302_receiveack(void);    /* 接收从机 ACK */

#endif
