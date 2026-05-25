/*
 * Copyright (c) 2006-2021, RT-Thread Development Team
 *
 * SPDX-License-Identifier: Apache-2.0
 *
 * Change Logs:
 * Date           Author       Notes
 * 2024-04-30     lzh28       the first version
 */
#ifndef APPLICATIONS_HARDWARE_TY_901S_H_
#define APPLICATIONS_HARDWARE_TY_901S_H_
extern float TargetValue;
extern float __dvp_data;
void TY_901S_inti(void);
float GetYawErrorNoDirection();
float Yaw_error(float Target, float Now);
void SetTargetValue(float data);
#endif /* APPLICATIONS_HARDWARE_TY_901S_H_ */
