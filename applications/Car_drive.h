/*
 * Copyright (c) 2006-2021, RT-Thread Development Team
 *
 * SPDX-License-Identifier: Apache-2.0
 *
 * Change Logs:
 * Date           Author       Notes
 * 2024-04-07     lzh28       the first version
 */
#ifndef APPLICATIONS_HARDWARE_CAR_DRIVE_H_
#define APPLICATIONS_HARDWARE_CAR_DRIVE_H_
#include "motr.h"
#include "delay.h"

#define left_45 0
#define right_45 1
#define left_90 2
#define right_90 3

#define   Go            240   //全局前进至十字路口距离
#define   left_Speed    100    //全局左转速度
#define   Right_Speed   100    //全局右转速度
#define   go_Speed      50    //全局直线前进速度
#define   Track_Speed   50    //全局循迹前进速度



typedef struct PIDCS_
{
    float kp, ki, kd;           //integral积分累加项
    long integral, Last_error;
    int output;
} PIDCS;
enum operator{
left = 1,left_MP,right,right_MP,back,hf_left,hf_right,go,no
};
void LeaveCrossing(void);
void Car_Track_retreat(uint16_t speed, uint16_t Angle);
void car_operator( enum operator k_turnX, uint8_t track, uint16_t MP, uint16_t go_MP);
void Cross(uint8_t direct);
void Car_Track(uint16_t speed, uint16_t Angle);
void Car_Turning(uint8_t speed, int short Angle, uint8_t direction);
void Car_Go(int speed, int short angle);
void Car_left(int speed);
void Car_Right(int speed);
void Car_Track_RFID(uint16_t speed, uint16_t Angle);
void Car_Go_RFID(uint16_t speed, uint16_t Angle);
char Car_TrackCrossingRFID(uint16_t speed, uint16_t Angle);
void Reverse_into_the_garage(char Device);
void Car_angle(uint8_t speed, int short Angle, uint8_t direction);
void Route(char Target_x, char Target_y, char FX);
void Car_Home(unsigned char x, unsigned char y, unsigned char z);
#endif /* APPLICATIONS_HARDWARE_CAR_DRIVE_H_ */
