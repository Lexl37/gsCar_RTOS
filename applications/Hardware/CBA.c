/*
 * Copyright (c) 2006-2021, RT-Thread Development Team
 *
 * SPDX-License-Identifier: Apache-2.0
 *
 * Change Logs:
 * Date           Author       Notes
 * 2024-04-07     lzh28       the first version
 */
#include "USER.h"

#define ADC_DEV_NAME        "adc1"      /* ADC 设备名称 */
#define ADC_DEV_CHANNEL     6           /* ADC 通道 */

rt_base_t pin_KEY1 = RT_NULL;
rt_base_t pin_KEY2 = RT_NULL;
rt_base_t pin_KEY3 = RT_NULL;
rt_base_t pin_KEY4 = RT_NULL;

rt_base_t pin_LED1 = RT_NULL;
rt_base_t pin_LED2 = RT_NULL;
rt_base_t pin_LED3 = RT_NULL;
rt_base_t pin_LED4 = RT_NULL;

rt_base_t pin_BEEP = RT_NULL;

static rt_thread_t thread_power = RT_NULL;

rt_adc_device_t adc_dev = RT_NULL;

static char can_power_tx_buf[3] = { 0 };
static float vol;
static int ADC_value;

static void electric_quantity(void* parameter)
{
    while (1)
    {
        int value[10] = { 0 };
        for (int i = 0; i < 10; i++)
        {
            value[i] = rt_adc_read(adc_dev, ADC_DEV_CHANNEL);
        }
        /* 读取采样值 */
        ADC_value = average(value);       //去最大与最小，8个中位数取平均值
        //rt_kprintf("the value is :%d \n", ADC_value);
        /* 转换为对应电压值 */
        vol = ((ADC_value / 1.2412) / 100);
        vol = (vol - 8.4) / 0.042;
        if (vol > 100)
            vol = 100;
        else if (vol <= 0)
            vol = 0;
        can_power_tx_buf[2] = vol;
        CanDrv_TxData((uint8_t *) can_power_tx_buf, 3, CAN_POWER_ID);
        //rt_kprintf("%d\n", (int) vol);
        rt_thread_mdelay(1000);
    }

}
void Cba_Init()     // 核心板硬件初始化
{

    pin_KEY1 = rt_pin_get("PI.4");
    pin_KEY2 = rt_pin_get("PI.5");
    pin_KEY3 = rt_pin_get("PI.6");
    pin_KEY4 = rt_pin_get("PI.7");

    pin_LED1 = rt_pin_get("PH.12");
    pin_LED2 = rt_pin_get("PH.13");
    pin_LED3 = rt_pin_get("PH.14");
    pin_LED4 = rt_pin_get("PH.15");

    pin_BEEP = rt_pin_get("PH.5");

    rt_pin_mode(pin_KEY1, PIN_MODE_INPUT_PULLUP);
    rt_pin_mode(pin_KEY2, PIN_MODE_INPUT_PULLUP);
    rt_pin_mode(pin_KEY3, PIN_MODE_INPUT_PULLUP);
    rt_pin_mode(pin_KEY4, PIN_MODE_INPUT_PULLUP);

    rt_pin_mode(pin_LED1, PIN_MODE_OUTPUT);
    rt_pin_mode(pin_LED2, PIN_MODE_OUTPUT);
    rt_pin_mode(pin_LED3, PIN_MODE_OUTPUT);
    rt_pin_mode(pin_LED4, PIN_MODE_OUTPUT);

    rt_pin_mode(pin_BEEP, PIN_MODE_OUTPUT);

    rt_pin_write(pin_LED1, PIN_LOW);
    rt_pin_write(pin_LED2, PIN_LOW);
    rt_pin_write(pin_LED3, PIN_LOW);
    rt_pin_write(pin_LED4, PIN_LOW);
    rt_pin_write(pin_BEEP, PIN_LOW);

    rt_err_t ret = RT_ERROR;

    /* 查找设备 */
    adc_dev = (rt_adc_device_t) rt_device_find(ADC_DEV_NAME);

    if (adc_dev == RT_NULL)
    {
        rt_kprintf("adc sample run failed! can't find %s device!\n", ADC_DEV_NAME);
        return;
    }
    /* 使能设备 */
    ret = rt_adc_enable(adc_dev, ADC_DEV_CHANNEL);
    if (ret == RT_EOK)
    {
        rt_kprintf("adc sample run success!  find %s device!\n", ADC_DEV_NAME);
//        return;
    }
    can_power_tx_buf[0] = 0X03;
    can_power_tx_buf[1] = 1;

    /* 线程的入口是 thread1_entry，参数是 RT_NULL
     * 线程栈是 thread1_stack
     * 优先级是 200，时间片是 10 个 OS Tick
     */
    thread_power = rt_thread_create("power_thread", electric_quantity, RT_NULL, 1024*5, 30, 1);

    /* 启动线程 */
    if (thread_power != RT_NULL)
        rt_thread_startup(thread_power);
    else {
        rt_kprintf("thread_power is game over");
    }
}

char KEY_READ()
{
    char i = 0;

    if (KEY1() == PIN_LOW)
    {
        rt_thread_delay(40);
        if (KEY1() == PIN_LOW)
        {
            while (KEY1() == PIN_LOW)
                ;
            i = 1;
        }

    }
    else if (KEY2() == PIN_LOW)
    {
        rt_thread_delay(40);
        if (KEY2() == PIN_LOW)
        {
            while (KEY2() == PIN_LOW)
                ;
            i = 2;
        }
    }
    else if (KEY3() == PIN_LOW)
    {
        rt_thread_delay(40);
        if (KEY3() == PIN_LOW)
        {
            while (KEY3() == PIN_LOW)
                ;
            i = 3;
        }
    }
    else if (KEY4() == PIN_LOW)
    {
        rt_thread_delay(40);
        if (KEY4() == PIN_LOW)
        {
            while (KEY4() == PIN_LOW)
                ;
            i = 4;
        }
    }
    return i;
}
