/*
 * Copyright (c) 2006-2021, RT-Thread Development Team
 *
 * SPDX-License-Identifier: Apache-2.0
 *
 * Change Logs:
 * Date           Author       Notes
 * 2024-04-10     lzh28       the first version
 */
#include "USER.h"

static uint8_t start_voice_dis[5] = { 0xFA, 0xFA, 0xFA, 0xFA, 0xA1 };

static uint8_t uart6_flag = 0;         // USART6 接收数据时序
static uint8_t UART6_RxData[8];        // USART6 接收数据缓存
static uint8_t voice_falg = 0;     // 语音模块返回状态
static rt_device_t serial = RT_NULL;
/*******************************************************
 功　能：串口中断函数
 参　数：无
 返回值：无
 ********************************************************/
static rt_err_t USART6_READ(rt_device_t dev, rt_size_t size)
{
    uint8_t uart6_data = 0;
    rt_device_read(dev, -1, &uart6_data, 1); // 读取 USART6 数据
    if (uart6_flag == 0x00)
    {
        if (uart6_data == 0x55)             // 自定义数据帧头
        {
            uart6_flag = 0x01;
            UART6_RxData[0] = uart6_data;   // 帧头
            UART6_RxData[1] = 0x00;
            UART6_RxData[2] = 0x00;
            UART6_RxData[3] = 0x00;
        }
    }
    else if (uart6_flag == 0x01)
    {
        uart6_flag = 0x02;
        UART6_RxData[1] = uart6_data;       // 数据类型
    }
    else if (uart6_flag == 0x02)
    {
        uart6_flag = 0x03;
        UART6_RxData[2] = uart6_data;       // 状态标志
    }
    else if (uart6_flag == 0x03)
    {
        uart6_flag = 0x00;
        UART6_RxData[3] = uart6_data;       // 数据位
        voice_falg = 0x01;                  // 自定义数据帧接收完毕
    }
    else
    {
        uart6_flag = 0x00;
        voice_falg = 0x00;
        UART6_RxData[0] = 0x00;
    }
    return RT_EOK;
}
/**************************************************
 功  能：语音识别回传命令解析函数
 参  数：   无
 返回值：    语音词条ID /小创语音识别模块状态
 **************************************************/
uint8_t Voice_Drive(void)
{
    uint8_t status = 0;
    if ((voice_falg == 0x01) && (UART6_RxData[0] == 0x55))          // 自定义数据帧接收完毕
    {
        if (UART6_RxData[1] == 0x01)
        {
            status = 0x00;
            switch (UART6_RxData[2])
            {
            case 0x01:
            {

                status |= 0x80;
                break;
            }
            case 0x02:
            {
                status |= 0x40;
                break;
            }
            case 0x03:
            {
                status &= 0xB0;
                break;
            }
            case 0x04:
            {
                status = 0x00;
                break;
            }
            default:
                break;
            }
        }

        else if (UART6_RxData[1] == 0x02)
        {
            status &= 0xF0;
            switch (UART6_RxData[2])
            {
            case 0x01:
            {
                InfoData_TX("ID: 2\n");
                status |= 0x02;
                break;
            }
            case 0x02:
            {
                InfoData_TX("ID: 3\n");
                status |= 0x03;
                break;
            }
            case 0x03:
            {
                InfoData_TX("ID: 4\n");
                status |= 0x04;
                break;
            }
            case 0x04:
            {
                InfoData_TX("ID: 5\n");
                status |= 0x05;
                break;
            }
            case 0x05:
            {
                InfoData_TX("ID: 6\n");
                status |= 0x06;
                break;
            }
            case 0x06:
            {
                InfoData_TX("ID: 7\n");
                status |= 0x07;
                break;
            }
            case 0x07:
            {
                InfoData_TX("ID: 8\n");
                status |= 0x08;
                break;
            }
            default:
                break;
            }
        }
        else if (UART6_RxData[1] == 0x03)
        {
            switch (UART6_RxData[2])
            {
            case 0x01:

                break;
            case 0x02:

                break;
            case 0x03:

                break;
            case 0x04:

                break;
            case 0x05:

                break;
            case 0x10:

                break;
            case 0x11:

                break;
            case 0x12:

                break;
            default:
                break;
            }
        }
        voice_falg = 0x00;
    }
    return status;
}

void BKRC_Voice_broadcast(uint8_t yy_mode)      // 语音识别
{
    /* step1：查找串口设备 */
    if (serial == RT_NULL)
    {
        serial = rt_device_find(VOICE_USART);
        if (!serial)
        {
            rt_kprintf("语音播报串口设备没找到\n");
            return;
        }

        /* step2：打开串口设备。以中断接收及轮询发送模式打开串口设备 */
        if (rt_device_open(serial, RT_DEVICE_OFLAG_RDWR | RT_DEVICE_FLAG_INT_TX | RT_DEVICE_FLAG_INT_RX) != RT_EOK)
        {
            serial = RT_NULL;
            rt_kprintf("语音播报串口设备打开失败\n");
            return;
        }
        /* 设置接收回调函数 */
        rt_device_set_rx_indicate(serial, USART6_READ);
    }
    for (int i = 0; i < 5; i++)
    {
        rt_device_write(serial, 0, start_voice_dis, 5); //发送开启语音识别指令
        rt_thread_delay(500);
    }
    rt_device_write(serial, 0, &yy_mode, 1);

}
/**************************************************
 功  能：语音识别函数
 参  数：   0控制语音播报随即播报指令语音识别测试，2-6播报指定命令进行语音识别测试
 返回值：    语音词条ID    词条内容
 0x02 -> 富强路站
 0x03 -> 民主路站
 0x04 -> 文明路站
 0x05 -> 和谐路站
 0x06 -> 爱国路站
 0x07 -> 敬业路站
 0x08 -> 友善路站

 **************************************************/
uint8_t BKRC_Voice_Extern(uint8_t yy_mode)      // 语音识别
{

    if (serial == RT_NULL)
    {
        serial = rt_device_find(VOICE_USART);
        if (!serial)
        {
            rt_kprintf("语音播报串口设备没找到\n");
            return 0;
        }

        /* step2：打开串口设备。以中断接收及轮询发送模式打开串口设备 */
        if (rt_device_open(serial, RT_DEVICE_OFLAG_RDWR | RT_DEVICE_FLAG_INT_TX | RT_DEVICE_FLAG_INT_RX) != RT_EOK)
        {
            serial = RT_NULL;
            rt_kprintf("语音播报串口设备打开失败\n");
            return 0;
        }
        /* 设置接收回调函数 */
        rt_device_set_rx_indicate(serial, USART6_READ);
    }
    uint8_t bkrc_voice_Flag = 0;           // SYN7318语音识别命令ID编号
    uint16_t timers = 0, i = 0;               // 计数值2
    uart6_flag = 0;
    voice_falg = 0;
    for (int i = 0; i < 10; i++)
    {
        rt_device_write(serial, 0, start_voice_dis, 5); //发送开启语音识别指令
        rt_thread_delay(500);
    }

    bkrc_voice_Flag = Voice_Drive();               //接收返回状态

    rt_thread_delay(500);
    rt_thread_delay(500);
    rt_thread_delay(500);
    if (yy_mode == 0)
    {
        mk_busstop_to_voice_random();          //语音播报随机语音命令
    }
    else
    {
        mk_busstop_to_voice_assign(yy_mode);   //语音播报指定播报
    }

    bkrc_voice_Flag = 0;
    while (1)
    {
        rt_thread_delay(1);
        timers++;
        bkrc_voice_Flag = Voice_Drive();           //接收返回状态

        if (bkrc_voice_Flag != 0x00 || timers > 6000)           //判断超时退出
        {
            timers = 0;
            i++;
            if (bkrc_voice_Flag != 0 || i >= 7)
                break;
            if (yy_mode == 0)
            {
                mk_busstop_to_voice_random();          //语音播报随机语音命令
            }
            else
            {
                mk_busstop_to_voice_assign(yy_mode);   //语音播报指定播报
            }
        }
    }
    return bkrc_voice_Flag;
}


