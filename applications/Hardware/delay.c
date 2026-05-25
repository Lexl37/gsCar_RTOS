/*
 * Copyright (c) 2006-2021, RT-Thread Development Team
 *
 * SPDX-License-Identifier: Apache-2.0
 *
 * Change Logs:
 * Date           Author       Notes
 * 2024-04-07     lzh28       the first version
 */
#include <rtthread.h>
#include "delay.h"

static void thread_delay_until_handle(void *param)
{
    d_until_t _obj = param;

    rt_sem_release(&_obj->sem);
}

d_until_t delay_until_create(const char *name)
{
    d_until_t _obj;

    _obj = rt_calloc(1, sizeof(struct d_until));
    if (_obj == RT_NULL)
    {
        return RT_NULL;
    }
    rt_timer_init(&_obj->time, name, thread_delay_until_handle, _obj, 0, RT_TIMER_FLAG_PERIODIC);
    rt_sem_init(&_obj->sem, name, 0, RT_IPC_FLAG_FIFO);
    return _obj;
}

rt_err_t delay_until_run(d_until_t obj, rt_tick_t tick)
{
    if (obj->tick != tick)
    {
        rt_timer_control(&obj->time, RT_TIMER_CTRL_SET_TIME, &tick);
        obj->tick = tick;
        rt_timer_start(&obj->time);
    }
    return rt_sem_take(&obj->sem, RT_WAITING_FOREVER);
}

void delay_until_stop(d_until_t obj)
{
    rt_timer_stop(&obj->time);
    while (rt_sem_take(&obj->sem, 0) == RT_EOK)
        ;
    obj->tick = 0;
}

void delay_until_delete(d_until_t obj)
{
    delay_until_stop(obj);
    rt_timer_detach(&obj->time);
    rt_sem_detach(&obj->sem);
}

/*

 //d_until_t delay_until_create(const char *name) 创建相对延时
 //rt_err_t delay_until_run(d_until_t obj, rt_tick_t tick) 相对延时``````void delay_until_stop(d_until_t obj) 停止延时``````void delay_until_delete(d_until_t obj) 删除相对延时
 //
 //使用示例 :
 //```int main(void)
 //{*/
//    void *delay;
//    rt_bool_t isrun = RT_TRUE;
//
//    delay = delay_until_create("delay");  // 创建相对延时
//    while (isrun)
//    {
//        printf("delay...<br>");
//        delay_until_run(delay, 500);     // 延时 500 个 tick
//    }
//    delay_until_delete(delay);          // 删除相对延时
//   /* return 0;
//}*/
