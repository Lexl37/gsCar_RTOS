/*
 * Copyright (c) 2006-2021, RT-Thread Development Team
 *
 * SPDX-License-Identifier: Apache-2.0
 *
 * Change Logs:
 * Date           Author       Notes
 * 2024-04-08     lzh28       the first version
 */
#ifndef APPLICATIONS_HARDWARE_DELAY_H_
#define APPLICATIONS_HARDWARE_DELAY_H_

struct d_until
{
    struct rt_timer time;
    struct rt_semaphore sem;
    rt_tick_t tick;
};
typedef struct d_until * d_until_t;
rt_err_t delay_until_run(d_until_t obj, rt_tick_t tick);
d_until_t delay_until_create(const char *name);
void delay_until_delete(d_until_t obj);
#endif /* APPLICATIONS_HARDWARE_DELAY_H_ */
