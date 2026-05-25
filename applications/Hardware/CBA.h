/*
 * Copyright (c) 2006-2021, RT-Thread Development Team
 *
 * SPDX-License-Identifier: Apache-2.0
 *
 * Change Logs:
 * Date           Author       Notes
 * 2024-04-07     lzh28       the first version
 */
#ifndef APPLICATIONS_HARDWARE_CBA_H_
#define APPLICATIONS_HARDWARE_CBA_H_
#include <rtthread.h>
#include <rtdevice.h>

extern rt_base_t pin_KEY1;
extern rt_base_t pin_KEY2;
extern rt_base_t pin_KEY3;
extern rt_base_t pin_KEY4;

extern rt_base_t pin_LED1;
extern rt_base_t pin_LED2;
extern rt_base_t pin_LED3;
extern rt_base_t pin_LED4;

extern rt_base_t pin_BEEP;

#define LED1_OFF() rt_pin_write(pin_LED1, PIN_LOW);
#define LED1_ON()  rt_pin_write(pin_LED1, PIN_HIGH);
#define LED1_NOT() rt_pin_write(pin_LED1, !rt_pin_read(pin_LED1));

#define LED2_OFF() rt_pin_write(pin_LED2, PIN_LOW);
#define LED2_ON()  rt_pin_write(pin_LED2, PIN_HIGH);
#define LED2_NOT() rt_pin_write(pin_LED2, !rt_pin_read(pin_LED2));

#define LED3_OFF() rt_pin_write(pin_LED3, PIN_LOW);
#define LED3_ON()  rt_pin_write(pin_LED3, PIN_HIGH);
#define LED3_NOT() rt_pin_write(pin_LED3, !rt_pin_read(pin_LED3));

#define LED4_OFF() rt_pin_write(pin_LED4, PIN_LOW);
#define LED4_ON()  rt_pin_write(pin_LED4, PIN_HIGH);
#define LED4_NOT() rt_pin_write(pin_LED4, !rt_pin_read(pin_LED4));

#define MP_SPK_ON  rt_pin_write(pin_BEEP, PIN_HIGH);     //·äÃùÆ÷¿ª
#define MP_SPK_OFF rt_pin_write(pin_BEEP, PIN_LOW);     //·äÃùÆ÷¹Ø

#define KEY1() rt_pin_read(pin_KEY1)
#define KEY2() rt_pin_read(pin_KEY2)
#define KEY3() rt_pin_read(pin_KEY3)
#define KEY4() rt_pin_read(pin_KEY4)

void Cba_Init();
char KEY_READ();
#endif /* APPLICATIONS_HARDWARE_CBA_H_ */
