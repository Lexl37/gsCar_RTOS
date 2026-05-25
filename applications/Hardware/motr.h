/*
 * Copyright (c) 2006-2021, RT-Thread Development Team
 *
 * SPDX-License-Identifier: Apache-2.0
 *
 * Change Logs:
 * Date           Author       Notes
 * 2024-04-07     lzh28       the first version
 */
#ifndef APPLICATIONS_HARDWARE_MOTR_H_
#define APPLICATIONS_HARDWARE_MOTR_H_
#include "correspond.h"

void Control_Location(int short L_Location, int short R_Location, int Spend);
void Control_Send(int L_Spend, int R_Spend);
void Control(int L_Spend, int R_Spend);
uint16_t Roadway_Angle_Get(void);
uint16_t Get_Host_UpTrack(uint8_t mode);
void Roadway_Angle_syn(void);
void MotrReset(void);
#endif /* APPLICATIONS_HARDWARE_MOTR_H_ */
