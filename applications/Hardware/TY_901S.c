/*
 * Copyright (c) 2006-2021, RT-Thread Development Team
 *
 * SPDX-License-Identifier: Apache-2.0
 *
 * Change Logs:
 * Date           Author       Notes
 * 2024-04-30     lzh28       the first version
 */
#include "USER.h"

static rt_thread_t thread_901_ptr = RT_NULL;
static rt_device_t usrt6_ = RT_NULL;
static rt_sem_t rx_sem = RT_NULL;


uint8_t __dvp_data_buff[12];
uint8_t __dvp_data_index = 0;
float __dvp_data = 0.0f;
int DVP_RCR_Check(void)
{
    if (__dvp_data_buff[10]
            == ((uint8_t) (__dvp_data_buff[0] +\
 __dvp_data_buff[1] +\
 __dvp_data_buff[2] +\
 __dvp_data_buff[3]
                    +\
 __dvp_data_buff[4] +\
 __dvp_data_buff[5] +\
 __dvp_data_buff[6] +\
 __dvp_data_buff[7]
                    +\
 __dvp_data_buff[8] +\
 __dvp_data_buff[9])))
    {
        return 1;
    }
    else
    {
        return 0;
    }
}

static rt_err_t USART6_READ(rt_device_t dev, rt_size_t size)
{

    rt_sem_release(rx_sem);
    return RT_EOK;
}
void thread_901s_entry(void* parameter)
{
    while (1)
    {
        rt_sem_take(rx_sem, RT_WAITING_FOREVER);

        rt_device_read(usrt6_, -1, &__dvp_data_buff[__dvp_data_index], 1); // 读取 USART6 数据
        if (__dvp_data_buff[0] == 0x55)
        {
            __dvp_data_index++;
        }
        if (__dvp_data_index > 10)
        {
            __dvp_data_index = 0;
            if (DVP_RCR_Check())
            {
                int x = (((short) __dvp_data_buff[7] << 8) | (short) __dvp_data_buff[6]);
                __dvp_data = ((float) x) / 32768.0f * 180.0f;

            }
        }

    }
}

void TY_901S_inti(void)
{
    thread_901_ptr = rt_thread_create("thread_901s", thread_901s_entry, RT_NULL, 1024, 10, 1);

    /* 启动线程 */
    if (thread_901_ptr != RT_NULL)
        rt_thread_startup(thread_901_ptr);
    else
        while (1)
            BEEP_bibi();

    usrt6_ = rt_device_find(VOICE_USART);
    if (!usrt6_)
    {
        rt_kprintf("uart6设备没找到\n");
        return;
    }

    /* step2：打开串口设备。以中断接收及轮询发送模式打开串口设备 */
    if (rt_device_open(usrt6_, RT_DEVICE_OFLAG_RDWR | RT_DEVICE_FLAG_INT_TX | RT_DEVICE_FLAG_INT_RX) != RT_EOK)
    {

        rt_kprintf("uart6设备打开失败\n");
        return;
    }

    rx_sem = rt_sem_create("901s_rx_sem", 0, RT_IPC_FLAG_FIFO);
    if (rx_sem == RT_NULL)
    {
        rt_kprintf("901s_rx_sem信号量创建失败!\n");
        return;
    }

    /* 设置接收回调函数 */
    rt_device_set_rx_indicate(usrt6_, USART6_READ);
}

float TargetValue = 0;

void SetTargetValue(float data) {
    if (fabs(data) > 300)return;
    if (data >= 0) {
        if (TargetValue >= 0) {
            if (TargetValue + data <= 180) {
                TargetValue += data;
            } else if ((TargetValue + data) > 180 && (TargetValue + data) <= 360) {
                float buf = -180 + ((TargetValue + data) - 180);
                TargetValue = buf;
            } else if (TargetValue + data >= 360) {
                float buf = (TargetValue + data) - 360;
                TargetValue = buf;
            }
        } else if (TargetValue < 0) {
            if ((TargetValue + data) <= 0) {
                float buf = TargetValue + data;
                TargetValue = buf;
            } else if ((TargetValue + data) > 0 && (TargetValue + data) <= 180) {
                float buf = data + TargetValue;
                TargetValue = buf;
            } else if ((TargetValue + data) > 180) {
                float buf = -180 + ((TargetValue + data) - 180);
                TargetValue = buf;
            }
        }
    } else if (data < 0) {
        if (TargetValue >= 0) {
            if ((TargetValue + data) >= -180) {
                float buf = TargetValue + data;
                TargetValue = buf;
            }else if ((TargetValue + data) <-180) {
                float buf = 360 + (TargetValue + data);
                TargetValue = buf;
            }
        } else if (TargetValue < 0) {
            if (TargetValue + data >= -180) {
                TargetValue += data;
            } else if ((TargetValue + data) < -180 && (TargetValue + data) > -360) {
                float buf = 180 - (fabs( data)-(180- abs(TargetValue)));
                TargetValue = buf;
            } else if (TargetValue + data < 360) {
                float buf = (TargetValue + data) +360;
                TargetValue = buf;
            }
        }
    }
}


float Yaw_error(float Target, float Now) {
    static float error;
    if (Target >= 0) {
        if (Now <= 0) {
            if (fabs(Now) < (180 - Target)) {
                error = fabs(Now) + Target;
            } else {
                error = -(180 - Target) - (180 - fabs(Now));
            }
        } else {
            if (Now > 0) {
                error = Target - Now;
            }
        }
    } else if (Target < 0) {
        if (Now > 0) {
            if (Now > Target + 180) {
                error = (180 - Now) + (180 - fabs(Target));
            } else if (Now < Target + 180) {
                error = -(fabs(Target) + Now);
            }
        } else if (Now < 0) {
            error = -(fabs(Target) - fabs(Now));
        }
    }

    return error;
}

float GetYawErrorNoDirection(){
    return fabs(Yaw_error(TargetValue,__dvp_data));
}
