/*
 * Copyright (c) 2006-2021, RT-Thread Development Team
 *
 * SPDX-License-Identifier: Apache-2.0
 *
 * Change Logs:
 * Date           Author       Notes
 * 2024-04-05     lzh28       the first version
 */
#include "string.h"
#include <rtdbg.h>
#include <rtthread.h>
#include <rtdevice.h>
#include <stm32f4xx.h>
#define SAMPLE_UART_NAME       "uart4"    /* 串口设备名称 */
static rt_device_t serial; /* 串口设备句柄 */

// 0有线 ，1蓝牙
void usart_tx_dbg_init(char mode)
{

    rt_base_t pin_number = rt_pin_get("PI.8");
    rt_pin_mode(pin_number, PIN_MODE_OUTPUT);
    if (mode)
        rt_pin_write(pin_number, PIN_HIGH);  //有线调试
    else
        rt_pin_write(pin_number, PIN_LOW);       //无线调试（蓝牙）

    /* step1：查找串口设备 */
    serial = rt_device_find(SAMPLE_UART_NAME);
    if (!serial)
    {
        return;
    }
    /* step2：修改串口配置参数 */
    struct serial_configure config = RT_SERIAL_CONFIG_DEFAULT; /* 初始化配置参数 */
    /* step2：修改串口配置参数 */
    config.baud_rate = BAUD_RATE_115200;        //修改波特率为115200
    config.data_bits = DATA_BITS_8;             //数据位 8
    config.stop_bits = STOP_BITS_1;             //停止位 1
    config.bufsz = 512;                           //修改缓冲区 buff size 为 128
    config.parity = PARITY_NONE;                //无奇偶校验位

    /* step3：控制串口设备。通过控制接口传入命令控制字，与控制参数 */
    if (rt_device_control(serial, RT_DEVICE_CTRL_CONFIG, &config) != RT_EOK)
    {
        serial = NULL;
        return;
    }

    /* step4：打开串口设备。以中断接收及轮询发送模式打开串口设备 */

    if (rt_device_open(serial, RT_DEVICE_OFLAG_WRONLY | RT_DEVICE_FLAG_INT_TX | RT_DEVICE_FLAG_STREAM) != RT_EOK)
    {
        serial = NULL;
        return;
    }
    GPIO_InitTypeDef GPIO_InitStruct = { 0 };
    /* 配置PD6引脚为复用模式，RX引脚 */
    GPIO_InitStruct.Pin = GPIO_PIN_6;
    GPIO_InitStruct.Mode = GPIO_MODE_AF_OD;     // 复用开漏输入
    GPIO_InitStruct.Pull = GPIO_PULLUP;         // 上拉
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH; // 高速
    GPIO_InitStruct.Alternate = GPIO_AF7_USART2; // 设置复用功能为USART2
    HAL_GPIO_Init(GPIOD, &GPIO_InitStruct);
}

void rt_hw_console_output(const char *str)
{
    if (serial != NULL)
        rt_device_write(serial, 0, str, (rt_size_t) strlen(str));

    else
    {
        usart_tx_dbg_init(0);
        if (serial != NULL)
            /* 发送字符串 */
            rt_device_write(serial, 0, str, (rt_size_t) strlen(str));
    }

}
