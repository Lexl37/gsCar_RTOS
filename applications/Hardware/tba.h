/*
 * Copyright (c) 2006-2021, RT-Thread Development Team
 *
 * SPDX-License-Identifier: Apache-2.0
 *
 * Change Logs:
 * Date           Author       Notes
 * 2024-04-09     lzh28       the first version
 */
#ifndef APPLICATIONS_HARDWARE_TBA_H_
#define APPLICATIONS_HARDWARE_TBA_H_

#define L_LED  0x01
#define R_LED  0x02
void Set_tba_Beep(rt_bool_t swch);
void tba_init(void);
void Set_tba_WheelLED(uint8_t LorR, uint8_t swch);
#endif /* APPLICATIONS_HARDWARE_TBA_H_ */
