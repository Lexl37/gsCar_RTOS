/*
 * Copyright (c) 2006-2021, RT-Thread Development Team
 *
 * SPDX-License-Identifier: Apache-2.0
 *
 * Change Logs:
 * Date           Author       Notes
 * 2024-04-10     lzh28       the first version
 */
#ifndef APPLICATIONS_HARDWARE_VOICE_H_
#define APPLICATIONS_HARDWARE_VOICE_H_

#define VOICE_USART "uart6"    /* 串口设备名称 */
uint8_t BKRC_Voice_Extern(uint8_t yy_mode);
void BKRC_Voice_broadcast(uint8_t yy_mode);

#endif /* APPLICATIONS_HARDWARE_VOICE_H_ */
