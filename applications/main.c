/*
 * Copyright (c) 2006-2024, RT-Thread Development Team
 *
 * SPDX-License-Identifier: Apache-2.0
 *
 * Change Logs:
 * Date           Author       Notes
 * 2024-04-05     RT-Thread    first version
 */

#include "USER.h"
#include "car_lan_client.h"

static rt_thread_t thread_ptr = RT_NULL,thread1_ptr = RT_NULL;
int main(void)
{
    /* ---- 第一阶段: 硬件初始化 ---- */
    Cba_Init();
    correspond_init();
    Infrared_Init();
    tba_init();
    Readcard_daivce_Init();
    MotrReset();

    /* ---- 第二阶段: 等待HLK-RM08K路由器启动完成(约2秒) ---- */
    rt_thread_mdelay(2000);

    /* ---- 第三阶段: 初始化W5500网卡(由RT-Thread的WIZnet驱动自动完成) ---- */
    rt_hw_wiznet_init();
    rt_kprintf("[main] W5500网卡初始化完成\n");

    /* ---- 第四阶段: 初始化LAN广播通信 ---- */
    if (!car_lan_init())
    {
        rt_kprintf("[main] LAN通信初始化失败! 检查网线和W5500连接\n");
    }

    /* ---- 第五阶段: 创建业务线程 ---- */
    thread_ptr = rt_thread_create("thread1", thread_usrt_entry, RT_NULL, 1024 * 20, 11, 10);
    thread1_ptr = rt_thread_create("MV1268D", uart_thread_entry, RT_NULL, 1024 * 10, 11, 10);
#if 0
    uint8_t cr_buf_tx[3] = { '1', '2', '3' };
    uint8_t cr_buf_rx[10] = { 0 };

    while (1)
    {
        if(mk_car_tx(cr_buf_tx, 3)==1)
            break;
    }
    while (1)
    {
        mk_car_rx(cr_buf_rx,10,10000);
        if (cr_buf_rx[0] == '1' && cr_buf_rx[1] == '2' && cr_buf_rx[2] == '3')
            break;
    }
//    LED1_ON();
//    while(!mk_garage_to_response_for_floor('A'));
//    LED2_ON();
//    while(!mk_garage_to_response_for_floor('B'));
//    LED3_ON();
#endif
    /* �����߳� */
    if (thread_ptr != RT_NULL){
        rt_thread_startup(thread1_ptr);
        rt_thread_startup(thread_ptr);
    }

    else
        while (1)
            BEEP_bibi();
    return RT_EOK;
}
