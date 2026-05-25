/*
 * Copyright (c) 2006-2021, RT-Thread Development Team
 *
 * SPDX-License-Identifier: Apache-2.0
 *
 * Change Logs:
 * Date           Author       Notes
 * 2024-04-07     lzh28       the first version
 */
#include "correspond.h"
#include "motr.h"

int Roadway_Angle;

/**
 * @brief  角度同步
 * @param  None
 * @retval None
 */
void Roadway_Angle_syn(void)
{
    Roadway_Angle = Get_MotrAngle();
}

/**
 * @brief  获取角度差
 * @param  None
 * @retval 同步后的角度与当前角度的差
 */
uint16_t Roadway_Angle_Get(void)
{
    uint16_t ct;
    if (Get_MotrAngle() > Roadway_Angle)
        ct = Get_MotrAngle() - Roadway_Angle;
    else
        ct = Roadway_Angle - Get_MotrAngle();

    if (ct > 0x8000)
        ct = (uint16_t)0xffff - ct;


    return ct;
}
/**
 函数功能：发送电机转速（闭环控制）
 参    数：x1 左侧电机速度  x2 右侧电机转速
 返 回 值：无
 */
void Send_Motor(int x1, int x2)
{
    uint8_t txbuf[3];
    txbuf[0] = 0x66;
    txbuf[1] = x1;    //L
    txbuf[2] = x2;    //R

    CanDrv_TxData(txbuf, 3, CAN_MOTR_ID);
}
/**
 函数功能：发送电机转速与角度（闭环控制）
 参    数：x1 左侧电机角度  x2 右侧电机角度 x3电机转速
 返 回 值：无
 */
void Location_Motor(int short x1, int short x2, int x3)
{
    uint8_t txbuf[6];
    txbuf[0] = 0x77;
    txbuf[1] = x1 >> 8 & 0xff;    //L
    txbuf[2] = x1 & 0xff;        //L
    txbuf[3] = x2 >> 8 & 0xff;    //R
    txbuf[4] = x2 & 0xff;        //R
    txbuf[5] = x3 & 0xff;        //

    CanDrv_TxData(txbuf, 6, CAN_MOTR_ID);
}
/**
 函数功能：发送电机转速（开环控制）
 参    数：x1 左侧电机速度  x2 右侧电机转速
 返 回 值：无
 */

void Send_UpMotor(int x1, int x2)
{
    uint8_t txbuf[4];
    txbuf[0] = x1;    //L
    txbuf[1] = x1;    //L
    txbuf[2] = x2;    //R
    txbuf[3] = x2;    //R

    CanDrv_TxData(txbuf, 4, CAN_MOTR_ID);
}

/**
 * @brief  电机数度控制函数(开环)
 * @param  L_Spend：电机左轮速度
 * @param  R_Spend：电机右轮速度
 * @retval None
 */
void Control(int L_Spend, int R_Spend)
{
    if (L_Spend != 0)
    {
        if (L_Spend >= 0)
        {
            if (L_Spend > 100)
                L_Spend = 100;
            if (L_Spend < 10)
                L_Spend = 10; // 限制速度参数
        }
        else
        {
            if (L_Spend < -100)
                L_Spend = -100;
            if (L_Spend > -10)
                L_Spend = -10; // 限制速度参数
        }
    }

    if (R_Spend != 0)
    {
        if (R_Spend >= 0)
        {
            if (R_Spend > 100)
                R_Spend = 100;
            if (R_Spend < 10)
                R_Spend = 10; // 限制速度参数
        }
        else
        {
            if (R_Spend < -100)
                R_Spend = -100;
            if (R_Spend > -10)
                R_Spend = -10; // 限制速度参数
        }
    }
    Send_UpMotor(L_Spend, R_Spend);
}

/**
 * @brief  电机速度控制函数(闭环)
 * @param  L_Spend：电机左轮速度
 * @param  R_Spend：电机右轮速度
 * @retval None
 */
void Control_Send(int L_Spend, int R_Spend)
{
    if (L_Spend > 0)
    {
        if (L_Spend > 100)
            L_Spend = 100;
        if (L_Spend < 10)
            L_Spend = 10; // 限制速度参数
    }
    else if (L_Spend < 0)
    {
        if (L_Spend < -100)
            L_Spend = -100;
        if (L_Spend > -10)
            L_Spend = -10; // 限制速度参数
    }

    if (R_Spend > 0)
    {
        if (R_Spend > 100)
            R_Spend = 100;
        if (R_Spend < 10)
            R_Spend = 10; // 限制速度参数
    }
    else if (R_Spend < 0)
    {
        if (R_Spend < -100)
            R_Spend = -100;
        if (R_Spend > -10)
            R_Spend = -10; // 限制速度参数
    }
    Send_Motor(L_Spend, R_Spend);
}

/**
 * @brief  电机角度控制函数(闭环)
 * @param  L_Location： 电机左轮角度
 * @param  R_Location：电机右轮角度
 * @retval None
 */
void Control_Location(int short L_Location, int short R_Location, int Spend)
{

    if (Spend > 100)
        Spend = 100;
    if (Spend < 10)
        Spend = 10; // 限制速度参数

    Location_Motor(L_Location, R_Location, Spend);
}
void MotrReset(void)
{
    uint8_t buf[2] = { 0x88, 0x02 };
    CanDrv_TxData(buf, 2, CAN_MOTR_ID);
}
