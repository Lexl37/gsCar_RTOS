/*
 * Copyright (c) 2006-2021, RT-Thread Development Team
 *
 * SPDX-License-Identifier: Apache-2.0
 *
 * Change Logs:
 * Date           Author       Notes
 * 2024-04-09     lzh28       the first version
 */
#ifndef APPLICATIONS_HARDWARE_INFRARED_H_
#define APPLICATIONS_HARDWARE_INFRARED_H_

void Infrared_Init();
void Infrared_Send(uint8_t *s, int n);
#endif /* APPLICATIONS_HARDWARE_INFRARED_H_ */
