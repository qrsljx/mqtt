#include "gy302.h"
#include <stdint.h>

#define IIC_DELAY() do { for (volatile int i = 0; i < 30; i++) { __NOP(); } } while (0)

void gy302_start(void)
{
    SDA_H;
    SCL_H;
    SDA_L;
    SCL_L;
}

void gy302_stop(void)
{
    SDA_L;
    SCL_H;
    SDA_H;
}

void gy302_write_byte(uint8_t data)
{
    for (int i = 0; i < 8; i++)
    {
        if (data & 0x80) //发送最高位
            SDA_H;
        else
            SDA_L;
        IIC_DELAY();
        SCL_H; //时钟拉高，数据被GY-302读取
        IIC_DELAY();
        SCL_L; //时钟拉低，准备发送下一位
        IIC_DELAY();
        data <<= 1; //左移一位，准备发送下一位
    }
}

uint8_t gy302_read_byte(void)
{
    uint8_t data = 0;
    SDA_H; //释放SDA线，准备接收数据
    for (int i = 0; i < 8; i++)
    {
        SCL_H; //时钟拉高，GY-302准备发送数据
        IIC_DELAY();
        data <<= 1; //左移一位，为接收下一位数据做准备
        if (HAL_GPIO_ReadPin(GPIOB, GPIO_PIN_13) == GPIO_PIN_SET) //读取SDA线状态
            data |= 0x01; //如果SDA为高电平，设置data的最低位为1
        SCL_L; //时钟拉低，准备接收下一位数据
        IIC_DELAY();
    }
    return data;
}

void gy302_sendack(uint8_t ack)
{
    if (ack)
        SDA_L; // ACK：拉低SDA
    else
        SDA_H; // NACK：释放SDA
    IIC_DELAY();
    SCL_H; //时钟拉高，GY-302读取ACK/NACK
    IIC_DELAY();
    SCL_L; //时钟拉低，准备下一次传输
    IIC_DELAY();
}

uint8_t gy302_receiveack(void)
{
    SDA_H; //释放SDA线，准备接收ACK/NACK
    IIC_DELAY();
    SCL_H; //时钟拉高，GY-302发送ACK/NACK
    IIC_DELAY();
    uint8_t ack = (HAL_GPIO_ReadPin(GPIOB, GPIO_PIN_13) == GPIO_PIN_RESET) ? 1 : 0;
    SCL_L; //时钟拉低，准备下一次传输
    IIC_DELAY();
    return ack; // 1 = ACK, 0 = NACK
}

uint16_t gy302_read_light(void)
{
    uint16_t value = 0;

    gy302_start();
    gy302_write_byte(GY302_READ_ADDR);
    if (!gy302_receiveack())
    {
        gy302_stop();
        return 0;
    }

    value = gy302_read_byte();
    gy302_sendack(1);
    value = (value << 8) | gy302_read_byte();
    gy302_sendack(0);
    gy302_stop();

    return value;
}

void gy302_init(void)
{
    SCL_H;
    SDA_H;
    IIC_DELAY();

    gy302_start();
    gy302_write_byte(GY302_WRITE_ADDR);
    gy302_receiveack();
    gy302_write_byte(GY302_CMD_CONT_HIGH_RES);
    gy302_receiveack();
    gy302_stop();
}


