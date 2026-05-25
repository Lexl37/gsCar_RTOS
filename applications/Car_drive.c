/*
 * Copyright (c) 2006-2021, RT-Thread Development Team
 *
 * SPDX-License-Identifier: Apache-2.0
 *
 * Change Logs:
 * Date           Author       Notes
 * 2024-04-07     lzh28       the first version
 */

#include "USER.h"
static rt_thread_t ReadCardThread_ptr = RT_NULL;
#include "Apath.h"
//int Roadway_Angle = 0;
/*    功能：   把路线功能整合
 *    k_turnX：left（左转），right（右转），back(倒车)，hf_left(左转一半湾)，hf_right(右转一半湾)，go（前进），no什么都不选
 *    MP：     循迹或者倒车的马盘值
 *    go_MP：  前进的马盘值
 *    track：  往前循几个格子
 */

void car_operator(enum operator k_turnX, uint8_t track, uint16_t MP, uint16_t go_MP)
{
    switch (k_turnX)
    {
    case left_MP:
        rt_thread_delay(500);
        Cross(left_90);
        rt_thread_delay(500);
        break;
    case right_MP:
        rt_thread_delay(500);
        Cross(right_90);
        rt_thread_delay(500);
        break;
    case left:
        rt_thread_delay(500);
        Car_left(left_Speed);
        rt_thread_delay(500);
        break;
    case right:
        rt_thread_delay(500);
        Car_Right(Right_Speed);
        rt_thread_delay(500);
        break;
    case back:
        rt_thread_delay(500);
        Car_Go(go_Speed, -go_MP);
        rt_thread_delay(500);
        break;
    case hf_left:
        // 1左转，0右转
        rt_thread_delay(500);
        Cross(left_45);
        rt_thread_delay(500);
        break;
    case hf_right:
        rt_thread_delay(500);
        Cross(right_45);
        rt_thread_delay(500);
        break;
    case go:
        //Car_Go(go_Speed, go_MP);
        Car_Go_RFID(go_Speed, go_MP);
        break;
    default: /*empty*/
        ;
    }
    while (track--)
    {
        Car_Track_RFID(Track_Speed, MP);
        Car_Go_RFID(go_Speed, go_MP);
//        Car_Track(Track_Speed, MP);
//        Car_Go(go_Speed, go_MP);
    }
}

/**
 * @brief  主车前进
 * @param  speed 前进或后退的速度
 * @param  temp  前进或后退的角度
 * @retval None
 */
void Car_Go(int speed, int short angle)
{
    MotrReset();
    rt_thread_mdelay(50);
    Roadway_Angle_syn();   //角度同步
    Control_Location(angle, angle, speed);
    //Control_Send(speed, speed);
    while (Roadway_Angle_Get() < (abs(angle) - 50))
    {
        rt_thread_mdelay(100);
    }
}

/**
 * @brief  主车角度转弯
 * @param  speed 转弯速度
 * @param  Angle  转弯角度
 * @param  direction 转弯方向                1左转，0右转
 * @retval None
 */
void Car_Turning(uint8_t speed, int short Angle, uint8_t direction)
{
    MotrReset();
    rt_thread_mdelay(50);
    Roadway_Angle_syn();   //角度同步
    if (direction)
        Control_Location(-Angle, Angle, speed); // 电机驱动函数
    else
        Control_Location(Angle, -Angle, speed); // 电机驱动函数
    while (Roadway_Angle_Get() < (Angle - 50))
    {
        rt_thread_mdelay(100);
    }
}

/**
 * @brief  主车角度转弯
 * @param  speed 转弯速度
 * @param  Angle  转弯角度
 * @param  direction 转弯方向                1左转，0右转
 * @retval None
 */
void Car_angle(uint8_t speed, int short Angle, uint8_t direction)
{
    MotrReset();
    rt_thread_mdelay(50);

    if (direction)
    {
        SetTargetValue(-Angle);
        Control_Send(-speed, speed); // 电机驱动函数
    }

    else
    {
        SetTargetValue(Angle);
        Control_Send(speed, -speed); // 电机驱动函数
    }

    while (GetYawErrorNoDirection() > 7)
    {
        rt_thread_mdelay(5);
    }
    Control_Send(0, 0); // 电机驱动函数
}

/**
 * @brief  主车转弯至指定角度
 * @param  direct  转弯角度(可选：left_45，right_45，left_90，right_90)
 * @retval None
 */
void Cross(uint8_t direct)
{
    switch (direct)
    {
    case left_45:
        Car_Turning(left_Speed, 260, 1); // 左转45度
        break;
    case right_45:
        Car_Turning(Right_Speed, 260, 0); // 右转45度
        break;
    case left_90:
        Car_Turning(left_Speed, 520, 1); // 左转90度
        break;
    case right_90:
        Car_Turning(Right_Speed, 520, 0); // 右转90度
        break;
    default:
        break;
    }
}

/**
 * @brief  主车循迹左转
 * @param  speed  转弯速度
 * @retval None
 */
void Car_left(int speed)
{
    uint16_t Track_Value = 0;
    uint32_t Wheel_flag = 0;
    Control_Send(-speed, speed);
    while (1)
    {
        rt_thread_mdelay(1);
        Track_Value = Get_Host_UpTrack(TRACK_H8);
        if (!(Track_Value & 0X10)) // 找到循迹线，停止
        {
            if (Wheel_flag > 50)
            {
                Control_Send(0, 0);
                break;
            }
        }
        else if (Track_Value == 0Xff) // 循迹灯全亮
        {
            Wheel_flag++;
        }
    }
}
/**
 * @brief  主车循迹右转
 * @param  speed  转弯速度
 * @retval None
 */
void Car_Right(int speed)
{
    uint16_t Track_Value = 0;
    uint32_t Wheel_flag = 0;
    Control_Send(speed, -speed);
    while (1)
    {
        rt_thread_mdelay(1);
        Track_Value = Get_Host_UpTrack(TRACK_H8);
        if (!(Track_Value & 0X08)) // 找到循迹线，停止
        {
            if (Wheel_flag > 50)
            {
                Control_Send(0, 0);
                break;
            }
        }
        else if (Track_Value == 0Xff) // 循迹灯全亮
        {
            Wheel_flag++;
        }
    }
}
PIDCS PID = { 55, 0, 10, 0, 0, 0 };
/**
 * @brief  通过循迹板传回来的误差计算控制电机的值
 * @param  L  左边误差
 * @param  R  右边误差
 * @param  Speed  循迹速度
 * @param  LSpeed  计算结果（把这个值直接给左边的电机就行）
 * @param  RSpeed  计算结果（把这个值直接给右边的电机就行）
 * @retval None
 */
void Car_Track_PID(uint8_t L, uint8_t R, uint8_t Speed, int *LSpeed, int *RSpeed)
{
    float kp, ki, kd;
    float PID_P = L - R;
    kp = PID.kp * (float) ((float) Speed / 70.0f);
    ki = PID.ki * (float) ((float) Speed / 70.0f);
    kd = PID.kd * (float) ((float) Speed / 70.0f);
    PID.integral += PID_P;
    PID.output = (kp * PID_P) + (PID.integral * ki) + (kd * (PID_P - PID.Last_error));
    PID.Last_error = PID_P;
    *LSpeed = Speed + PID.output;
    *RSpeed = Speed - PID.output;
}

PIDCS PID_angle = { 5, 0, 0, 0, 0, 0 };
/**
 * @brief  主车前进
 * @param  speed 前进或后退的速度
 * @param  temp  前进或后退的角度
 * @retval None
 */
void Car_Go_angle(int speed, int short angle)
{
    float PID_P;
    int LSpeed, RSpeed;
    MotrReset();
    rt_thread_mdelay(50);
    Roadway_Angle_syn();   //角度同步
    Control(speed, speed);
    while (Roadway_Angle_Get() < (abs(angle) - 50))
    {
        PID_P = Yaw_error(TargetValue, __dvp_data);
        PID_angle.integral += PID_P;
        PID_angle.output = (PID_angle.kp * PID_P) + (PID_angle.integral * PID_angle.ki)
                + (PID_angle.kd * (PID_P - PID_angle.Last_error));
        PID_angle.Last_error = PID_P;
        LSpeed = speed + PID_angle.output;
        RSpeed = speed - PID_angle.output;
        Control(LSpeed, RSpeed);
        rt_thread_mdelay(5);
    }
    Control(0, 0);
}

/**
 * @brief  主车循迹前进（寻十字路口,不能出现白卡否则会跑飞）
 * @param  speed  循迹前进速度
 * @param  Angle  循迹前进角度
 * @retval None
 */
void Car_Track(uint16_t speed, uint16_t Angle)
{
    int Track_Q = 0, Track_H = 0, LSpeed = 0, RSpeed = 0;
    void *delay;
    delay = delay_until_create("TrackDelay");  // 创建相对延时
    Roadway_Angle_syn();   //角度同步
    while (1)
    {

        Track_Q = Get_Host_UpTrack(TRACK_Q7);
        Track_H = Get_Host_UpTrack(TRACK_H8);

        if (Roadway_Angle_Get() > Angle)  //已行驶至指定角度
        {
            Control(0, 0);
            break;
        }
        else if (Track_Q == 0 || Track_H == 0) //寻到十字路口了
        {
            Control(0, 0);
            break;
        }
        Car_Track_PID(Get_Host_UpTrack(TRACK_L), Get_Host_UpTrack(TRACK_R), speed, &LSpeed, &RSpeed);
        Control(LSpeed, RSpeed);
        delay_until_run(delay, 5);     // 延时 5 个 tick
    }
    delay_until_delete(delay);          // 删除相对延时
}

static char ReadCardFlag = 0;
/**
 * @brief  寻卡线程执行函数
 * @param  None
 * @retval None
 */
void ReadCard_entry(void* parameter)
{
    while (1)
    {
        //ReadCardFlag == 0（开始寻卡），== 1（寻到卡了或者停止寻卡）
        if (ReadCardFlag == 0)
            if (Track_RFID(1))
            {
                ReadCardFlag = 1;
            }
        rt_thread_mdelay(1);
    }
}
/**
 * @brief  寻卡线程创建
 * @param  None
 * @retval None
 */
void CreateThread_ReadCard(void)
{
    ReadCardThread_ptr = rt_thread_create("ReadCard", ReadCard_entry, NULL, 1024 * 10, 13, 10);

    if (ReadCardThread_ptr != RT_NULL)
    {
        rt_thread_startup(ReadCardThread_ptr);  //启动线程
    }
    else
    {
        rt_kprintf("寻卡线程创建失败\r\n");
        while (1)
            BEEP_bibi();
        return;
    }
}

char DetectionCrossing(void)
{
    uint8_t Track_Q = 0, Track_H = 0;
    Track_Q = Get_Host_UpTrack(TRACK_Q7);
    Track_H = Get_Host_UpTrack(TRACK_H8);
    if (Track_Q == 0 || Track_H == 0) //寻到十字路口了
    {
        Control_Send(0, 0);
        return 1;
    }
    else if (((Track_H & 0x18) == 0x18) && (((Track_H & 0x80) == 0x00) || ((Track_H & 0x01) == 0x00))) //十字路口有白卡
    {
        Control_Send(0, 0);
        return 1;
    }
    else if (((Track_Q & 0x18) == 0x18) && (((Track_Q & 0x40) == 0x00) || ((Track_Q & 0x01) == 0x00))) //十字路口有白卡
    {
        Control_Send(0, 0);
        return 1;
    }
    return 0;
}

/**
 * @brief  读白卡
 * @param  speed  循迹前进速度
 * @retval 1:离开白卡范围过程中寻到了十字路口
 */
char ReadCard(uint16_t speed)
{

    for (int i = 0; i < 5; i++)
    {
        Control_Location(-10, -10, 50);
        rt_thread_delay(500);
        char flag = Track_RFID(2);      //读卡
        if (flag == 6 || flag == 10 || flag == 11)
        {
            break;
        }
    }
    Control(speed, speed);
    while (WaitCardOff())   //离开读卡范围（要防止离开白卡范围过程中跳过十字路口导致跑飞）
    {
        rt_thread_delay(2);
        if (DetectionCrossing())
        {
            Control(0, 0);                  //停车
            return 1;
        }

    }
    ReadCardFlag = 0;
    return 0;
}
/**
 * @brief  主车循迹前进+读白卡
 * @param  speed  循迹前进速度
 * @param  Angle  循迹前进角度
 * @retval None
 */
void Car_Track_RFID(uint16_t speed, uint16_t Angle)
{
    if (ReadCardThread_ptr == NULL)    //创建线程
        CreateThread_ReadCard();
    int LSpeed = 0, RSpeed = 0;
    void *delay;
    delay = delay_until_create("TrackDelay");  // 创建相对延时
    ReadCardFlag = 0;   //寻白卡标志位
    Roadway_Angle_syn();   //角度同步

    while (1)
    {
        if (Roadway_Angle_Get() > Angle)  //已行驶至指定角度
        {
            Control(0, 0);
            break;
        }
        else if (ReadCardFlag == 1)   //寻到了白卡
        {
            Control(0, 0);                  //停车
            if (ReadCard(speed))
                break;   //读卡过程中寻到了白卡
        }
        else if (DetectionCrossing()) //寻到十字路口了
        {
            Control(0, 0);
            break;
        }
        Car_Track_PID(Get_Host_UpTrack(TRACK_L), Get_Host_UpTrack(TRACK_R), speed, &LSpeed, &RSpeed);
        Control(LSpeed, RSpeed);
        delay_until_run(delay, 5);     // 延时 5 个 tick
    }
    delay_until_delete(delay);          // 删除相对延时
    ReadCardFlag = 1;

}

void Car_Go_RFID(uint16_t speed, uint16_t Angle)
{
    MotrReset();
    rt_thread_mdelay(50);
    if (ReadCardThread_ptr == NULL)    //创建线程
        CreateThread_ReadCard();

    ReadCardFlag = 0;   //寻白卡标志位
    Roadway_Angle_syn();   //角度同步
    Control_Location(Angle, Angle, speed);
    while (Roadway_Angle_Get() < Angle - 50)
    {
        rt_thread_delay(5);
        if (ReadCardFlag == 1)
        {
            ReadCardFlag = 2;
            Control_Location(0, 0, 0);
            for (int i = 0; i < 5; i++)
            {
                char flag = Track_RFID(2);      //读卡
                if (flag == 6 || flag == 10 || flag == 11)
                {

                    break;
                }
            }
            Control_Location(Angle - Roadway_Angle_Get(), Angle - Roadway_Angle_Get(), speed);
        }
    }
    ReadCardFlag = 1;
    rt_thread_mdelay(100);
    if (Track_RFID(1))
    {
        for (int i = 0; i < 5; i++)
        {
            char flag = Track_RFID(2);      //读卡
            if (flag == 6 || flag == 10 || flag == 11)
            {

                break;
            }
        }
    }
}
/**
 * @brief  主车循迹前进（寻十字路口,适用于路口可能会出现白卡，路口不会出现白卡最好别用这个函数）
 * @param  speed  循迹前进速度
 * @param  Angle  循迹前进角度
 * @retval    0:十字路口没有白卡或没有寻到十字路口，1:十字路口有白卡
 */
char Car_TrackCrossingRFID(uint16_t speed, uint16_t Angle)
{
    char ESC = 0;
    int Track_Q = 0, Track_H = 0, LSpeed = 0, RSpeed = 0;
    void *delay;
    delay = delay_until_create("TrackDelay");  // 创建相对延时
    Roadway_Angle_syn();   //角度同步
    while (1)
    {

        Track_Q = Get_Host_UpTrack(TRACK_Q7);
        Track_H = Get_Host_UpTrack(TRACK_H8);

        Car_Track_PID(Get_Host_UpTrack(TRACK_L), Get_Host_UpTrack(TRACK_R), speed, &LSpeed, &RSpeed);
        if (Roadway_Angle_Get() > Angle)  //已行驶至指定角度
        {
            Control(0, 0);
            break;
        }
        else if (Track_Q == 0 || Track_H == 0) //寻到十字路口了
        {
            Control(0, 0);
            break;
        }
        else if (((Track_H & 0x18) == 0x18) && (((Track_H & 0x80) == 0x00) || ((Track_H & 0x01) == 0x00))) //十字路口有白卡
        {
            ESC = 1;
            Control(0, 0);
            break;
        }
        else if (((Track_Q & 0x18) == 0x18) && (((Track_Q & 0x40) == 0x00) || ((Track_Q & 0x01) == 0x00))) //十字路口有白卡
        {
            ESC = 1;
            Control(0, 0);
            break;
        }
        Control(LSpeed, RSpeed);
        delay_until_run(delay, 5);     // 延时 5 个 tick

    }
    delay_until_delete(delay);          // 删除相对延时
    return ESC;
}

/**
 * @brief  主车循迹前进（无视十字路口，循迹到指定角度才停）
 * @param  speed  循迹前进速度
 * @param  Angle  循迹前进角度
 * @retval None
 */
void Car_TrackIgnoreCrossing(uint16_t speed, uint16_t Angle)
{

    int LSpeed = 0, RSpeed = 0;
    void *delay;
    delay = delay_until_create("TrackDelay");  // 创建相对延时
    Roadway_Angle_syn();   //角度同步
    while (1)
    {

        Car_Track_PID(Get_Host_UpTrack(TRACK_L), Get_Host_UpTrack(TRACK_R), speed, &LSpeed, &RSpeed);
        if (Roadway_Angle_Get() > Angle)  //已行驶至指定角度
        {
            Control_Send(0, 0);
            break;
        }

        Control_Send(LSpeed, RSpeed);
        delay_until_run(delay, 5);     // 延时 5 个 tick

    }
    delay_until_delete(delay);          // 删除相对延时

}

/**
 * @brief  遇到全白后退(如果转完弯后遇到循迹板全白说明跑飞了，后退一般能退回循迹线）
 * @param  speed  循迹前进速度
 * @param  Angle  循迹前进角度
 * @retval None
 */
void Car_WllWhiteRetreat(void)
{
    uint8_t Track_H = Get_Host_UpTrack(TRACK_H8);
    uint8_t tracking = 0;
    for (uint16_t i = 0x01; i < 0x100; i <<= 1)
    {
        if (i & Track_H)
        {
            tracking++;
        }
    }
    if (tracking == 8)
    {
        Car_Go(20, -100);

    }
}
/**
 * @brief  主车循t型路口
 * @param  speed  循迹前进速度
 * @param  Angle  循迹前进角度
 * @retval None
 */
void Car_Track_T_Crossing(uint16_t speed, uint16_t Angle)
{

    int Track_Q = 0, Track_H = 0, LSpeed = 0, RSpeed = 0;
    void *delay;
    delay = delay_until_create("TrackDelay");  // 创建相对延时
    Roadway_Angle_syn();   //角度同步
    while (1)
    {
        Track_Q = Get_Host_UpTrack(TRACK_Q7);
        Track_H = Get_Host_UpTrack(TRACK_H8);
        Car_Track_PID(Get_Host_UpTrack(TRACK_L), Get_Host_UpTrack(TRACK_R), speed, &LSpeed, &RSpeed);
        if (Roadway_Angle_Get() > Angle)  //已行驶至指定角度
        {
            Control_Send(0, 0);
            break;
        }
        else if (Track_Q == 0 || Track_H == 0) //寻到十字路口了
        {
            Control_Send(0, 0);
            break;
        }
        else if (!((Track_H & 0X80) || (Track_H & 0X40))) //寻到T型路口了
        {
            if (!((Track_H & 0X02) || (Track_H & 0X01)))
            {
                Control_Send(0, 0);
                break;
            }

        }
        Control_Send(LSpeed, RSpeed);
        delay_until_run(delay, 5);     // 延时 5 个 tick

    }
    delay_until_delete(delay);          // 删除相对延时

}

/**
 * @brief  主车倒车找十字路口
 * @param  speed  循迹前进速度
 * @param  Angle  循迹前进角度
 * @retval None
 */
void Car_Track_retreat(uint16_t speed, uint16_t Angle) // 倒车找路口
{
    uint8_t Track_Q = 0, Track_H = 0, tracking = 0;
    MotrReset();
    rt_thread_mdelay(50);
    Roadway_Angle_syn();   //角度同步
    Control_Location(-Angle, -Angle, speed);
    while (Roadway_Angle_Get() < (Angle - 10))
    {
        Track_Q = Get_Host_UpTrack(TRACK_Q7);
        Track_H = Get_Host_UpTrack(TRACK_H8);
        tracking = 0;
        for (uint16_t i = 0x01; i < 0x100; i <<= 1)
        {
            if (i & Track_H)
            {
                tracking++;
            }
        }
        if (tracking < 3)          //退到十字路口
        {
            Control_Location(0, 0, 0);
            break;
        }
        else if (((Track_H & 0x18) == 0x18) && (((Track_H & 0x80) == 0x00) || ((Track_H & 0x01) == 0x00))) //退到十字路口，有白卡
        {

            Control_Location(0, 0, 0);
            break;
        }
        else if (((Track_Q & 0x18) == 0x18) && (((Track_Q & 0x40) == 0x00) || ((Track_Q & 0x01) == 0x00))) //退到十字路口，有白卡
        {

            Control_Location(0, 0, 0);
            break;
        }
        rt_thread_mdelay(5);
    }
}
/**
 * @brief  主车离开十字路口
 * @param  None
 * @retval None
 */
void LeaveCrossing(void)
{
    MotrReset();
    rt_thread_mdelay(50);
    uint8_t Track_Q = 0, Track_H = 0, tracking = 0;
    Roadway_Angle_syn();   //角度同步
    Control_Location(500, 500, 20);
    while (Roadway_Angle_Get() < (500 - 10))
    {
        Track_Q = Get_Host_UpTrack(TRACK_Q7);
        Track_H = Get_Host_UpTrack(TRACK_H8);
        tracking = 0;
        for (uint16_t i = 0x01; i < 0x100; i <<= 1)
        {
            if (i & Track_H)
            {
                tracking++;
            }
        }
        if (tracking > 6)          //离开十字路口
        {
            if (!(((Track_H & 0x18) == 0x18) && (((Track_H & 0x80) == 0x00) || ((Track_H & 0x01) == 0x00)))) //确保没有白卡
            {
                if (!(((Track_Q & 0x18) == 0x18) && (((Track_Q & 0x40) == 0x00) || ((Track_Q & 0x01) == 0x00)))) //确保没有白卡
                {
                    Control_Location(0, 0, 0);
                    break;
                }
            }

        }
        rt_thread_mdelay(5);
    }
}
// 倒车入库
// Device选择车库‘A’OR'B'
void Reverse_into_the_garage(char Device)
{
    MarkerData.garageA_infrared = 0;
    MarkerData.garageB_infrared = 0;
    rt_tick_t TIM = rt_tick_get() + 10000;
    rt_tick_t TIMA = 0;
    MotrReset();
    rt_thread_mdelay(100);
    Roadway_Angle_syn();   //角度同步
    Control_Location(-2000, -2000, 30);
    while (1)
    {
        rt_thread_mdelay(10);
        if (Roadway_Angle_Get() > 1950)
        {
            //rt_kprintf("马盘到了\n");
            break;
        }

        if (TIM < rt_tick_get())
        {
            // rt_kprintf("时间到了\n");
            break;
        }

        if (rt_tick_get() > TIMA)
        {       //每100ms(请求一次红外数据)
            mk_garage_to_query(Device, 2);
            TIMA = rt_tick_get() + 100;
        }

        if (Device == 'A')
        {
            if (MarkerData.garageA_infrared == 2 || MarkerData.garageA_infrared == 3)
            {
                // rt_kprintf("MarkerData.garageA_infrared = %d\n", MarkerData.garageA_infrared);
                break;
            }
        }
        else if (Device == 'B')
        {
            if (MarkerData.garageB_infrared == 2 || MarkerData.garageB_infrared == 3)
            {
                //rt_kprintf("MarkerData.garageB_infrared = %d\n", MarkerData.garageB_infrared);
                break;
            }
        }
    }
    //rt_kprintf("结束\n");
    Car_Go(50, 100);
}

// 为简单，干脆把下面数组转为链表结构的数组
// 约定：0是可走的，1表示障碍物不可走，2表示起点，3表示终点，4表示路径
int array[MAP_MAX_X][MAP_MAX_X] = { { 1, 0, 1, 0, 1, 0, 1 }, { 0, 0, 0, 0, 0, 0, 0 }, { 1, 0, 1, 0, 1, 0, 1 }, { 0, 0,
        0, 0, 0, 0, 0 }, { 1, 0, 1, 0, 1, 0, 1 }, { 0, 0, 0, 0, 0, 0, 0 }, { 1, 0, 1, 0, 1, 0, 1 } };

//====================导航方向及坐标=======================
unsigned char Direction = 0;
unsigned char origin_x = 0, origin_y = 0; // 当前位置

/*********************************************************
 #函数名称：Car_Home(unsigned char x,unsigned char y,unsigned char z)
 #参    数：x 为x轴坐标(数字) y 为y轴坐标（字母） z 为车头朝向,
 #功    能：设置小车原点位置
 #返回  值：无
 #备    注：无
 **********************************************************/
void Car_Home(unsigned char x, unsigned char y, unsigned char z)
{
    if ((x < '1' || x > '7') || (y < 'A' || y > 'G') || (z != 'S' && z != 'X' && z != 'Z' && z != 'Y'))
        return;
    origin_x = x;  // 当前位置
    origin_y = y;  // 当前位置
    Direction = z; // 车头朝向
}

void Forward_num(void)
{
    if ((Direction == 'Z') || (Direction == 'Y'))
        Car_Track_RFID(Track_Speed, 400); // 循迹
    else
        Car_Track_RFID(Track_Speed, 500); // 循迹
    if (DetectionCrossing())
        Car_Go_RFID(go_Speed, Go);
}
void Forward(void)
{
    Car_Track_RFID(Track_Speed, 2000); // 循迹
    Car_Go_RFID(go_Speed, Go);
}
void SegCarDirection(char FX)
{
    switch (FX)
    {
    case 'S':
        switch (Direction)
        {
        case 'S':
            break;
        case 'X':
            rt_thread_mdelay(500);
            Cross(right_90);
            Cross(right_90);
            rt_thread_mdelay(500);
            break;
        case 'Z':
            rt_thread_mdelay(500);
            Cross(right_90);
            rt_thread_mdelay(500);
            break;
        case 'Y':
            rt_thread_mdelay(500);
            Cross(left_90);
            rt_thread_mdelay(500);
            break;
        }
        break;
    case 'X':
        switch (Direction)
        {
        case 'S':
            rt_thread_mdelay(500);
            Cross(right_90);
            Cross(right_90);
            rt_thread_mdelay(500);
            break;
        case 'X':
            break;
        case 'Z':
            rt_thread_mdelay(500);
            Cross(left_90);
            rt_thread_mdelay(500);
            break;
        case 'Y':
            rt_thread_mdelay(500);
            Cross(right_90);
            rt_thread_mdelay(500);
            break;
        }
        break;
    case 'Z':
        switch (Direction)
        {
        case 'S':
            rt_thread_mdelay(500);
            Cross(left_90);
            rt_thread_mdelay(500);
            break;
        case 'X':
            rt_thread_mdelay(500);
            Cross(right_90);
            rt_thread_mdelay(500);
            break;
        case 'Z':
            break;
        case 'Y':
            rt_thread_mdelay(500);
            Cross(right_90);
            Cross(right_90);
            rt_thread_mdelay(500);
            break;
        }
        break;
    case 'Y':
        switch (Direction)
        {
        case 'S':
            rt_thread_mdelay(500);
            Cross(right_90);
            rt_thread_mdelay(500);
            break;
        case 'X':
            rt_thread_mdelay(500);
            Cross(left_90);
            rt_thread_mdelay(500);
            break;
        case 'Z':
            rt_thread_mdelay(500);
            Cross(right_90);
            Cross(right_90);
            rt_thread_mdelay(500);
            break;
        case 'Y':
            break;
        }
        break;
    }
    Direction = FX;
}

// 提取路径寻找和输出逻辑到独立函数中
void FindAndPrintRoute(LNode **map, char Target_x, char Target_y, int *len, char ***array1)
{
    int row = MAP_MAX_X, col = MAP_MAX_Y;
    LinkList open_List = InitList(); // 定义并初始化一个开放列表
    LinkList close_List = InitList(); // 一个封闭列表

    LNode *startLNode = find_start_LNode(map, row, col);
    if (startLNode == NULL)
    {
        rt_kprintf("未找到起点\n");
        return;
    }

    LNode *endLNode = find_end_LNode(map, row, col);
    if (endLNode == NULL)
    {
        rt_kprintf("未找到终点\n");
        return;
    }

    LNode *curLNode = startLNode; // 当前节点=开始节点
    count_LNode_H(curLNode, endLNode);
    count_LNode_F(curLNode);
    push_OpenList_Node(open_List, curLNode); // 先将开始节点插入开放列表

    while (curLNode->data != 3)
    {
        curLNode = pop_OpenList_minNode(open_List);
        insert_Into_CloseList(curLNode, close_List);
        check_around_curNode(curLNode, endLNode, open_List, map);
    }

    // 计算路径长度
    *len = 0;
    LNode *p = endLNode->path_next;
    while (p)
    {
        (*len)++;
        p = p->path_next;
    }
    (*len)++;

    // 为路径缓冲区分配空间
    *array1 = (char **) malloc((*len) * sizeof(char *));
    if (*array1 == NULL)
        return;
    for (int i = 0; i < *len; i++)
    {
        (*array1)[i] = (char *) malloc(2 * sizeof(char));
        if ((*array1)[i] == NULL)
        {
            for (int j = 0; j < i; j++)
                rt_free((*array1)[j]);
            rt_free(*array1);
            return;
        }
    }
    //  rt_kprintf("路径长度 = %d\n", *len);

    int i = *len - 2;
    (*array1)[*len - 1][0] = Target_x;
    (*array1)[*len - 1][1] = Target_y;
    while (endLNode->path_next)
    {
        (*array1)[i][0] = endLNode->path_next->x + '1';
        (*array1)[i--][1] = endLNode->path_next->y + 'A';
        endLNode->path_next = endLNode->path_next->path_next;
    }
//    for (int i = 0; i < *len; i++) {
//        rt_kprintf("x:%c--y:%c\n", (*array1)[i][0], (*array1)[i][1]);
//    }

    free_List(open_List);
    free_List(close_List);
    free_array2D(map);
}

void ExecuteMovement(char **array1, int len)
{
    for (int i = 0; i < len;)
    {
        if (array1[i][0] != origin_x || array1[i][1] != origin_y)
        {
            // 检查移动方向
            char direction = 0;
            if ((array1[i][0] == origin_x + 1) && array1[i][1] == origin_y)
            {          // 下
                direction = 'X';
            }
            else if ((array1[i][0] == origin_x - 1) && array1[i][1] == origin_y)
            {   // 上
                direction = 'S';
            }
            else if ((array1[i][0] == origin_x) && array1[i][1] == origin_y + 1)
            {   // 右
                direction = 'Y';
            }
            else if ((array1[i][0] == origin_x) && array1[i][1] == origin_y - 1)
            {   // 左
                direction = 'Z';
            }

            if (direction)
            {
                SegCarDirection(direction);
                if (i + 1 < len
                        && ((array1[i][0] + (direction == 'X' ? 1 : direction == 'S' ? -1 : 0)) == array1[i + 1][0])
                        && (array1[i][1] + (direction == 'Y' ? 1 : direction == 'Z' ? -1 : 0)) == array1[i + 1][1])
                {
                    if (((direction == 'X' || direction == 'S') && (array1[i + 1][0] - '0') % 2 == 0)
                            || ((direction == 'Y' || direction == 'Z') && (array1[i + 1][1] - ('A' - 1)) % 2 == 0))
                    {
                        Forward();
                        origin_x = array1[i + 1][0];
                        origin_y = array1[i + 1][1];
                        i += 2;
                    }
                    else
                    {
                        if (((direction == 'X' || direction == 'S')
                                && (array1[i][1] == '1' || array1[i][1] == '7' || (array1[i][0] - '0') % 2 == 0))
                                || ((direction == 'Z' || direction == 'Y') && (array1[i][1] - ('A' - 1)) % 2 == 0))
                            Forward();
                        else
                            Forward_num();

                        origin_x = array1[i][0];
                        origin_y = array1[i][1];
                        i++;
                    }
                }
                else
                {
                    origin_x = array1[i][0];
                    origin_y = array1[i][1];
                    if (((direction == 'X' || direction == 'S')
                            && (array1[i][1] == '1' || array1[i][1] == '7' || (array1[i][0] - '0') % 2 == 0))
                            || ((direction == 'Z' || direction == 'Y') && (array1[i][1] - ('A' - 1)) % 2 == 0))
                        Forward();
                    else
                        Forward_num();
                    i++;
                }
            }
            else
            {
                i++;
            }
        }
        else
        {
            i++;
        }
    }
}

//没3kb堆内存别用，堆会爆
void Route(char Target_x, char Target_y, char FX)
{
    if ((Target_x < '1' || Target_x > '7') || (Target_y < 'A' || Target_y > 'G')
            || (FX != 'S' && FX != 'X' && FX != 'Z' && FX != 'Y'))
        return;
    int row = MAP_MAX_X, col = MAP_MAX_Y;
    LNode **map = Translate_array(array, row, col); // 将数组的地图转为节点map的地图

    (map[origin_x - '1'] + origin_y - 'A')->data = 2;   // 设置起点
    (map[Target_x - '1'] + Target_y - 'A')->data = 3;   // 设置终点

    //output(map, row, col);

    int len = 0;
    char **array1 = NULL;
    FindAndPrintRoute(map, Target_x, Target_y, &len, &array1);

    // 执行移动
    ExecuteMovement(array1, len);

    // 更新当前位置和方向
    SegCarDirection(FX);

    // 释放内存
    for (int i = 0; i < len; i++)
    {
        rt_free(array1[i]);
    }
    rt_free(array1);
}
