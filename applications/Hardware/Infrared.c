/*
 * Copyright (c) 2006-2021, RT-Thread Development Team
 *
 * SPDX-License-Identifier: Apache-2.0
 *
 * Change Logs:
 * Date           Author       Notes
 * 2024-04-09     lzh28       the first version
 */
#include "USER.h"

rt_base_t RI_TXD = RT_NULL;
void rt_hw_us_delay(rt_uint32_t us);


/***************************************************************
 ** 功能：      红外发射硬件初始化
 ** 参数：      无
 ** 返回值：    无
 ****************************************************************/
void Infrared_Init()
{
    RI_TXD = rt_pin_get("PF.11");
    rt_pin_mode(RI_TXD, PIN_MODE_OUTPUT);
    rt_pin_write(RI_TXD, PIN_HIGH);
}
/***************************************************************
 ** 功能：     红外发射子程序
 ** 参数：    *s：指向要发送的数据
 **             n：数据长度
 ** 返回值：    无
 ****************************************************************/
void Infrared_Send(uint8_t *s, int n)
{
    uint8_t i, j, temp;

    rt_pin_write(RI_TXD, PIN_LOW);
    rt_hw_us_delay(9000);  //延时9ms(高精度)
    rt_pin_write(RI_TXD, PIN_HIGH);
    rt_hw_us_delay(4500);  //延时4.5ms(高精度)
    for (i = 0; i < n; i++)
    {
        for (j = 0; j < 8; j++)
        {
            temp = (s[i] >> j) & 0x01;
            if (temp == 0)             //发射0
            {
                rt_pin_write(RI_TXD, PIN_LOW);
                rt_hw_us_delay(560);  //延时500us(高精度)
                rt_pin_write(RI_TXD, PIN_HIGH);
                rt_hw_us_delay(560);  //延时500us(高精度)
            }
            if (temp == 1)             //发射1
            {
                rt_pin_write(RI_TXD, PIN_LOW);
                rt_hw_us_delay(560);  //延时500us(高精度)
                rt_pin_write(RI_TXD, PIN_HIGH);
                rt_hw_us_delay(1690);  //延时800us(高精度)
            }
        }
    }
    rt_pin_write(RI_TXD, PIN_LOW);                        //结束
    rt_hw_us_delay(560);  //延时560us(高精度)
    rt_pin_write(RI_TXD, PIN_HIGH);                       //关闭红外发射
}
