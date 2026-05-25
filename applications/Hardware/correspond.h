/*
 * Copyright (c) 2006-2021, RT-Thread Development Team
 *
 * SPDX-License-Identifier: Apache-2.0
 *
 * Change Logs:
 * Date           Author       Notes
 * 2024-04-06     lzh28       the first version
 */
#ifndef APPLICATIONS_HARDWARE_CORRESPOND_H_
#define APPLICATIONS_HARDWARE_CORRESPOND_H_
#include <rtthread.h>
#define CAN_DEV_NAME       "can1"      /* CAN 设备名称 */

#define CAN_MOTR_ID 0X020
#define CAN_MOTR_ANGLE_ID 0X1E0
#define CAN_TRACK_ID 0X0E7
#define CAN_ZIGBEE_ID 0X2A0
#define CAN_WIFI_ID 0X280
#define CAN_DEBUG_ID 0X3C0
#define CAN_POWER_ID 0X1E0

#define TRACK_Q7 7  // 前7位寻迹数据
#define TRACK_H8 8  // 后8位寻迹数据
#define TRACK_ALL 0 // 所有寻迹数据
#define TRACK_L 1  // 左边寻迹灯亮的个数
#define TRACK_R 2  // 右边寻迹灯亮的个数

struct marker {
    volatile char gate,trafficlight,special_terrain,garageA,garageB,garageA_infrared,garageB_infrared,alarm,busstop ,
    busstop_year,busstop_month,busstop_day,busstop_hour,busstop_minutes,busstop_seconds,busstop_climatic,busstop_temp
    ,mk_car_rx_flag;
    rt_tick_t  TimEtc;
};
extern uint8_t ZigBeeRxBuf[4];
extern  rt_mq_t  mq;
extern struct marker MarkerData;
int16_t Get_MotrAngle();
void InfoData_TX(char *p);
void correspond_init(void);
uint8_t CanDrv_TxData(uint8_t *tbuf, uint8_t len, uint32_t sid);
void Can_WifiRx_Check(void);
void ClearWifiFofo(void);
#endif /* APPLICATIONS_HARDWARE_CORRESPOND_H_ */
