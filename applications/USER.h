/*
 * Copyright (c) 2006-2021, RT-Thread Development Team
 *
 * SPDX-License-Identifier: Apache-2.0
 *
 * Change Logs:
 * Date           Author       Notes
 * 2024-04-07     lzh28       the first version
 */
#ifndef APPLICATIONS_USER_H_
#define APPLICATIONS_USRT_H_
#include "CBA.h"
#include <rtdevice.h>
#include "motr.h"
#include "Car_drive.h"
#include <rtthread.h>
#include "ultrasonic.h"
#include "Task_Program.h"
#include "string.h"
#include "Infrared.h"
#include <sensor.h>
#include "tba.h"
#include "voice.h"
#include "RC522.h"
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include "TY_901S.h"
#include "CarRecognition.h"
#include "algorithm.h"
#include "ATK_MV1268D.h"
#include "car_lan_client.h"
void thread_usrt_entry(void* parameter);

extern uint8_t AoutTick ;
#endif /* APPLICATIONS_USER_H_ */
