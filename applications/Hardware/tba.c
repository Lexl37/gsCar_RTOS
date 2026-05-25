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

static rt_base_t pin_tba_beep = RT_NULL;
static rt_base_t pin_tba_LED_L = RT_NULL;
static rt_base_t pin_tba_LED_R = RT_NULL;
/**
 函数功能：任务板蜂鸣器配置
 参    数：无
 返 回 值：无
 */
void Tba_Beep_Config(void)
{
    pin_tba_beep = rt_pin_get("PC.13");
    rt_pin_mode(pin_tba_beep, PIN_MODE_OUTPUT);
    rt_pin_write(pin_tba_beep, PIN_HIGH);
}
/**
 函数功能：任务板转向灯配置
 参    数: 无
 返 回 值：无
 */
void Tba_WheelLED_Config(void)
{
    // LED_L -- PH10  LED_R --PH11
    pin_tba_LED_L = rt_pin_get("PH.10");
    rt_pin_mode(pin_tba_LED_L, PIN_MODE_OUTPUT);
    rt_pin_write(pin_tba_LED_L, PIN_HIGH);

    pin_tba_LED_R = rt_pin_get("PH.11");
    rt_pin_mode(pin_tba_LED_R, PIN_MODE_OUTPUT);
    rt_pin_write(pin_tba_LED_R, PIN_HIGH);
}
/**
 函数功能: 任务板转向灯控制
 参    数：LorR  L_LED--左侧   R_LED--右侧
 swch  SET -- 开     RESET--关
 返 回 值: 无
 */
void Set_tba_WheelLED(uint8_t LorR, uint8_t swch)
{
    switch (LorR)
    {
    case L_LED:
        if (swch)

            rt_pin_write(pin_tba_LED_L, PIN_LOW);
        else
            rt_pin_write(pin_tba_LED_L, PIN_HIGH);

        break;
    case R_LED:
        if (swch)
            rt_pin_write(pin_tba_LED_R, PIN_LOW);
        else
            rt_pin_write(pin_tba_LED_R, PIN_HIGH);
        break;
    }
}

/**
 函数功能：设置任务板蜂鸣器状态
 参    数：swch RT_TRUE 开启 RT_FALSE 关闭
 返 回 值：无
 */
void Set_tba_Beep(rt_bool_t swch)
{
    if (swch == RT_TRUE)
    {
        rt_pin_write(pin_tba_beep, PIN_LOW);
    }
    else if (swch == RT_FALSE)
    {
        rt_pin_write(pin_tba_beep, PIN_HIGH);
    }
}
void tba_init(void)
{
    Tba_Beep_Config();                  // 任务板蜂鸣器配置
    Tba_WheelLED_Config();              // 任务板转向灯配置
}
