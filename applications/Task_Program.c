/*
 * Copyright (c) 2006-2021, RT-Thread Development Team
 *
 * SPDX-License-Identifier: Apache-2.0
 *
 * Change Logs:
 * Date           Author       Notes
 * 2024-04-08     lzh28       the first version
 */
#include "USER.h"
#include <rthw.h>
/**
 ########################################################################################################################################|
 */
/**
 marker zigbee address defintion |----------------------------------------------------------------------------------------------|
 */

#define     MK_ADDR_CAR_M                                                           0x01 /*1. 移动终端与嵌入式智能车开发单元（A/B）*/
#define     MK_ADDR_CAR_S                                                           0x02
#define     MK_ADDR_GATE                                                            0x03 /*3. 智能道闸标志物*/
#define     MK_ADDR_DISPLAY                                                         0x04 /*4. 智能显示标志物*/
#define     MK_ADDR_GARAGE_A                                                        0x0D /*5. 智能立体车库标志物（A/B）*/
#define     MK_ADDR_GARAGE_B                                                        0x05
#define     MK_ADDR_BUSSTOP                                                         0x06 /*6. 智能公交站标志物（新）*/
#define     MK_ADDR_ALARM                                                           0x07 /*7. 智能报警台标志物*/
#define     MK_ADDR_MULTINFODISPLAY_A                                               0x0B /*8. 多功能信息显示标志物（A/B/C）*/
#define     MK_ADDR_MULTINFODISPLAY_B                                               0x08
#define     MK_ADDR_MULTINFODISPLAY_C                                               0x12
#define     MK_ADDR_WIRELESSCHARGER                                                 0x0A /*10.智能无线充电标志物*/
#define     MK_ADDR_ETC_SYSTEM                                                      0x0C /*11.智能ETC系统标志物*/
#define     MK_ADDR_TRAFFICLIGHT_A                                                  0x0E /*12.智能交通信号灯标志物（A/B/C/D）*/
#define     MK_ADDR_TRAFFICLIGHT_B                                                  0x0F
#define     MK_ADDR_TRAFFICLIGHT_C                                                  0x13
#define     MK_ADDR_TRAFFICLIGHT_D                                                  0x14
#define     MK_ADDR_SPECIAL_TERRAIN                                                 0x10 /*13.特殊地形标志物*/
// #define     MK_ADDR_STEAEO_DISPLAY                                                  0x11 /*14.智能立体显示标志物*/
/**
 ########################################################################################################################################|
 */

static uint8_t marker_global_buff[8] = { 0x55, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xBB }; /*zigbee data buffer*/
#define m_global_cmd(index, val)                                                    marker_global_buff[index] = (uint8_t)val
#define __mk_zigbee_buff_reset__(buf1,buf2,buf3,buf4,buf5,buf6,buf7,buf8)           m_global_cmd(0,buf1);\
                                                                                    m_global_cmd(1,buf2);\
                                                                                    m_global_cmd(2,buf3);\
                                                                                    m_global_cmd(3,buf4);\
                                                                                    m_global_cmd(4,buf5);\
                                                                                    m_global_cmd(5,buf6);\
                                                                                    m_global_cmd(6,buf7);\
                                                                                    m_global_cmd(7,buf8);

#define __mk_infrare_buff_reset__(buf1,buf2,buf3,buf4,buf5,buf6)                    m_global_cmd(0,buf1);\
                                                                                    m_global_cmd(1,buf2);\
                                                                                    m_global_cmd(2,buf3);\
                                                                                    m_global_cmd(3,buf4);\
                                                                                    m_global_cmd(4,buf5);\
                                                                                    m_global_cmd(5,buf6);
/*****************************************************************************************************************/
/**
 * @brief  zigbee数据发送
 * @param  *data 待发送数据的起始地址
 * @param  len 待发数据长度（注意不能大于8个字节）
 * @retval None
 */
void markerWriteByte(uint8_t *data, uint8_t len)
{
    if (len <= 8)
    {
        CanDrv_TxData(data, len, CAN_ZIGBEE_ID);
        //rt_kprintf("%#x,%#x,%#x,%#x\r\n", data[2], data[3], data[4], data[5]);
    }

    else
    {
        for (int i = 0; i < (len / 8) * 8; i += 8)
        {
            CanDrv_TxData(&data[i], 8, CAN_ZIGBEE_ID);
        }
        CanDrv_TxData(&data[len - (len % 8)], (len % 8), CAN_ZIGBEE_ID);
    }
}
/**********************************************************************
 * 函 数 名 ：  ZigBee通讯自定义发送函数
 * 参    数 ：  Head -> 包头
 Pri  -> 主指令
 Sec1,Sec2,Sec3  -> 副职令
 * 返 回 值 ：  无
 * 简    例 ：  Test_Zigbee(0x03,0x01,0x01,0x00,0x00);
 **********************************************************************/
void Test_Zigbee(uint8_t Head, uint8_t Pri, uint8_t Sec1, uint8_t Sec2, uint8_t Sec3)
{
    uint8_t Zigbee[8] = { 0 };
    Zigbee[0] = 0x55;
    Zigbee[1] = Head;
    Zigbee[2] = Pri;
    Zigbee[3] = Sec1;
    Zigbee[4] = Sec2;
    Zigbee[5] = Sec3;
    Zigbee[6] = (Zigbee[2] + Zigbee[3] + Zigbee[4] + Zigbee[5]) % 256;
    Zigbee[7] = 0xBB;
    markerWriteByte(Zigbee, 8);
}
/**
 * @brief  10进制转16进制（比如10进制数12转换成16进制0x12）
 * @param  dec :要转换的10进制数
 * @retval 转换结果
 */
int to_hex_code(int dec)
{
    int sum = 0, i;
    for (i = 0; dec > 0; i++)
    {
        sum |= ((dec % 10) << (4 * i));
        dec /= 10;
    }
    return sum;
}

void BEEP_bibi(void)
{
    for (int i = 0; i < 10; i++)
    {
        MP_SPK_ON
        rt_thread_delay(50);
        MP_SPK_OFF
        rt_thread_delay(50);
    }

}
/**
 * @brief  16进制转10进制（比如16进制数0x12转换成10进制12）
 * @param  dec :要转换的16进制数
 * @retval 转换结果
 */
int to_dec_code(int hex)
{
    int sum = 0, i, c = 1;
    for (i = 1; hex > 0; i++)
    {
        if (i >= 2)
        {
            c *= 10;
        }
        sum += (hex % 16) * c;
        hex /= 16;
    }
    return sum;
}
/**
 * @brief  发送校验（自动把校验值放在第6位）
 * @param  command：要校验的数组
 * @retval 转换结果
 */
void markerJudgment(uint8_t *command)
{
    uint16_t tp = command[2] + command[3] + command[4] + command[5];
    command[6] = (uint8_t) (tp % 256);
}

#define MK_CAR_CMD_A    0xAA
#define MK_CAR_CMD_B    0xBB
#define MK_CAR_CMD_C    0xCC

/**
 * @brief 向从车发送数据
 * @param tx_buf:数据数组,发送给从车的数据
 * @param buf_len:指定发送数据的长度
 * @retval None
 */
char mk_car_tx(uint8_t *tx_buf, int buf_len)
{
    rt_tick_t TIM = 0;
    uint8_t i, ESC = 0;
    MarkerData.mk_car_rx_flag = 0;
    for (i = 0; i < (buf_len / 3); i++)
    {    //发送数据
        TIM = rt_tick_get();
        ESC = 0;
        do
        {
            if (rt_tick_get() >= TIM)
            {
                if (ESC++ > 10)
                    return 0;
                Test_Zigbee(0x02, 0x0A + i, tx_buf[i * 3], tx_buf[i * 3 + 1], tx_buf[i * 3 + 2]); //发送一帧数据
                TIM = rt_tick_get() + 50;

            }

            rt_thread_delay(1);

            if (MarkerData.mk_car_rx_flag == 1) //判断Zigbee数据
            { //判断应答信息
                MarkerData.mk_car_rx_flag = 0;

                if (ZigBeeRxBuf[0]
                        == (0x0A + i)&& ZigBeeRxBuf[1] == MK_CAR_CMD_A && ZigBeeRxBuf[2] == MK_CAR_CMD_B && ZigBeeRxBuf[3] == MK_CAR_CMD_C)
                {   //判断应答信息
                    break;
                }

            }
        } while (1);
        /*-- -- --*/
    }
    //发送末尾数据
    TIM = rt_tick_get();
    ESC = 0;
    do
    {
        if (rt_tick_get() >= TIM)
        {
            if (ESC++ > 10)
                return 1;
            TIM = rt_tick_get() + 50;
            switch ((uint8_t) (buf_len % 3))
            {
            case 0:
            {
                if (buf_len == 3)
                    Test_Zigbee(0x02, 0xF2, tx_buf[i * 3], tx_buf[i * 3 + 1], tx_buf[i * 3 + 2]); //发送一帧数据
                else
                    Test_Zigbee(0x02, 0xF0, 0, 0, 0); //发送一帧数据
            }
                break;
            case 1:
            {
                Test_Zigbee(0x02, 0xF1, tx_buf[i * 3], 0, 0); //发送一帧数据
            }
                break;
            case 2:
            {
                Test_Zigbee(0x02, 0xF2, tx_buf[i * 3], tx_buf[i * 3 + 1], 0); //发送一帧数据
            }
                break;
            case 3:
            {
                Test_Zigbee(0x02, 0xF2, tx_buf[i * 3], tx_buf[i * 3 + 1], tx_buf[i * 3 + 2]); //发送一帧数据
            }
                break;
            }
        }
        rt_thread_delay(1);
        //获取应答
        if (MarkerData.mk_car_rx_flag == 1) //判断Zigbee数据
        { //判断应答信息
            MarkerData.mk_car_rx_flag = 0;

            if (ZigBeeRxBuf[0] == (buf_len % 3) + 0xF0&& ZigBeeRxBuf[1] == MK_CAR_CMD_A &&
            ZigBeeRxBuf[2]== MK_CAR_CMD_B && ZigBeeRxBuf[3] == MK_CAR_CMD_C)
            {   //判断应答信息
                break;
            }
        }

    } while (1);
    return 1;
}

/**
 * @brief 接收从车发送的数据
 * @param rx_buff:接收数据的数组,注意预计接收数据的数组长度
 * @retval 返回接收的数据长度
 */

int16_t mk_car_rx(uint8_t *rx_buff, uint8_t buff_len, rt_tick_t stetim)
{
    int16_t reciver_lenght = 0;
    uint8_t exit_flag = 0;
    int16_t reciver_index = 0x09;
    uint32_t TIM = rt_tick_get() + stetim;
    MarkerData.mk_car_rx_flag = 0;
    /* -- -- -- --*/
    //开始接收从车数据
    while (exit_flag == 0 && rt_tick_get() < TIM)
    {
        rt_thread_delay(5);
        if (MarkerData.mk_car_rx_flag == 1)
        {
            MarkerData.mk_car_rx_flag = 0;

            TIM = rt_tick_get() + 500;
            if (ZigBeeRxBuf[0] >= 0xF0)
            { //针对末尾数据
                reciver_lenght += (ZigBeeRxBuf[0] & 0x0F); //计算末尾数据数量
                if (reciver_lenght > buff_len)
                    return 0;
                switch ((ZigBeeRxBuf[0] & 0x0F))
                {
                case 0:
                {
                    rx_buff[3 * (reciver_index - 0x09)] = '\0';
                }
                    break;
                case 1:
                {
                    rx_buff[3 * (reciver_index - 0x09)] = ZigBeeRxBuf[1];
                    rx_buff[3 * (reciver_index - 0x09) + 1] = '\0';
                }
                    break;
                case 2:
                {
                    rx_buff[3 * (reciver_index - 0x09)] = ZigBeeRxBuf[1];
                    rx_buff[3 * (reciver_index - 0x09) + 1] = ZigBeeRxBuf[2];
                    rx_buff[3 * (reciver_index - 0x09) + 2] = '\0';
                }
                    break;
                case 3:
                {
                    rx_buff[3 * (reciver_index - 0x09)] = ZigBeeRxBuf[1];
                    rx_buff[3 * (reciver_index - 0x09) + 1] = ZigBeeRxBuf[2];
                    rx_buff[3 * (reciver_index - 0x09) + 2] = ZigBeeRxBuf[3];
                    rx_buff[3 * (reciver_index - 0x09) + 3] = '\0';
                }
                    break;
                }

                //exit_flag = 1; //exit flag
            }
            else
            { // Receiveing...      ----|
                reciver_index = ZigBeeRxBuf[0]; //获取索引
                reciver_lenght = (reciver_index - 0x09) * 3; //刷新接收数据长度
                if (reciver_lenght > buff_len)
                    return 0;
                rx_buff[3 * (reciver_index - 0x0A)] = ZigBeeRxBuf[1];
                rx_buff[3 * (reciver_index - 0x0A) + 1] = ZigBeeRxBuf[2];
                rx_buff[3 * (reciver_index - 0x0A) + 2] = ZigBeeRxBuf[3];
            }
            /*-- --发送应答-- --*/
            Test_Zigbee(0x02, ZigBeeRxBuf[0], MK_CAR_CMD_A, MK_CAR_CMD_B, MK_CAR_CMD_C);

        }
    }
    return reciver_lenght;
}

///**
// * @brief  定义用于存储车辆数据的结构体类型
// */
//typedef struct CarData_
//{
//    char* buffer;          // 指向存储数据的缓冲区指针
//    int buffer_length;     // 数据缓冲区的大小
//    int data_length;       // 实际存储的数据长度
//    rt_tick_t timestamp;   // 数据接收的时间戳
//} CarData, *CarDataPtr;
//
///**
// * @brief  初始化CarData结构体
// * @param  data: 指向CarDataPtr结构体指针的指针
// * @param  buffer_length: 数据缓冲区的大小
// * @retval 返回数据缓冲区长度，初始化失败则返回0
// */
//static int CarData_Init(CarDataPtr *data, int buffer_length)
//{
//    if (buffer_length == 0)             // 判断数据缓冲区长度是否为0
//        return 0;                       // 初始化失败返回0
//    if ((*data) != NULL)                // 如果结构体指针已存在
//    {
//        if ((*data)->buffer != NULL)    // 如果数据缓冲区已分配内存
//            rt_free((*data)->buffer);   // 释放数据缓冲区的内存
//        rt_free((*data));               // 释放结构体的内存
//    }
//
//    (*data) = (CarDataPtr) rt_malloc(sizeof(CarData));  // 分配结构体内存
//    if ((*data) != NULL)                 // 如果内存分配成功
//    {
//        (*data)->buffer = rt_malloc(buffer_length + 1); // 分配数据缓冲区内存
//        if ((*data)->buffer == NULL)     // 如果数据缓冲区内存分配失败
//        {
//            rt_free((*data));           // 释放结构体内存
//            return 0;                   // 初始化失败返回0
//        }
//        (*data)->buffer_length = buffer_length + 1; // 设置数据缓冲区大小
//        (*data)->data_length = 0;       // 初始化数据长度为0
//        (*data)->timestamp = 0;         // 初始化时间戳为0
//    }
//
//    return buffer_length;               // 初始化成功返回数据缓冲区长度
//}
//
///**
// * @brief  定义接收和发送数据的结构体指针数组，最多存储5个数据
// */
//static CarDataPtr rx_data[5] = { NULL }; // 用于存储接收到的数据的结构体指针数组
//static CarDataPtr tx_data[5] = { NULL }; // 用于存储发送出去的数据的结构体指针数组
//
///**
// * @brief  获取指定ID的CarData数据缓冲区指针
// * @param  id: 数据ID
// * @param  timeout: 超时时间
// * @retval 返回数据缓冲区的指针，超时或无数据返回NULL
// */
//char* GetCarData(int id, rt_tick_t timeout)
//{
//    rt_tick_t timeout_tick = rt_tick_get() + timeout; // 计算数据获取的超时时间
//    while (1)
//    {
//        if (rt_tick_get() > timeout_tick)        // 检查是否超过超时时间
//            break;                               // 超时则跳出循环
//        if (rx_data[id] != NULL)                 // 如果 rx_data 数组中指定ID的数据存在
//            if (rx_data[id]->buffer != NULL && rx_data[id]->timestamp != 0)
//                // 如果数据缓冲区不为空且有有效的时间戳
//                break;// 跳出循环
//        rt_thread_mdelay(10);                    // 等待10毫秒后继续检查
//    }
//    if (rx_data[id] == NULL)                     // 如果指定ID的数据不存在
//    {
//        return NULL;                             // 返回NULL表示没有数据
//    }
//    if (rx_data[id]->buffer == NULL || rx_data[id]->timestamp == 0)
//    {
//        return NULL;                             // 如果数据缓冲区为空或时间戳无效，返回NULL
//    }
//
//    return rx_data[id]->buffer;                  // 返回数据缓冲区的指针
//}
//
///**
// * @brief  获取指定ID的CarData数据长度
// * @param  id: 数据ID
// * @retval 返回实际接收到的数据长度，没有数据返回0
// */
//int GetCarDataLength(int id)
//{
//    if (rx_data[id] == NULL)                     // 如果指定ID的数据不存在
//    {
//        return 0;                                // 返回0表示没有数据长度
//    }
//    if (rx_data[id]->buffer == NULL || rx_data[id]->timestamp == 0)
//    {
//        return 0;                                // 如果数据缓冲区为空或时间戳无效，返回0
//    }
//
//    return rx_data[id]->data_length;             // 返回数据的实际长度
//}
//
///**
// * @brief  设置指定ID的CarData数据
// * @param  id: 数据ID
// * @param  data: 指向要设置的数据
// * @param  data_length: 数据长度
// * @retval 成功返回1，失败返回0
// */
//int SetCarData(int id, char *data, int data_length)
//{
//    if (id < 0 || id >= sizeof(tx_data) || data == NULL || data_length == 0)
//        return 0;                                // 检查参数有效性，若无效则返回0
//    /* 关闭中断 */
//    rt_base_t level = rt_hw_interrupt_disable();
//
//    CarData_Init(&tx_data[id], data_length);     // 初始化指定ID的数据结构
//    memcpy(tx_data[id]->buffer, data, data_length);  // 复制数据到缓冲区
//    tx_data[id]->data_length = data_length;      // 设置数据长度
//
//    /* 恢复中断 */
//    rt_hw_interrupt_enable(level);
//
//    return 1;                                    // 返回1表示设置成功
//}
//
///**
// * @brief  主从车通信线程入口函数，用于处理接收和发送的数据
// * @param  parameter: 线程参数
// * @retval None
// */
//void CarThreadEntry(void* parameter)
//{
//    uint8_t rx_buffer[3] = { 0 };               // 定义接收缓冲区
//    uint8_t tx_buffer[3] = { 0 };               // 定义发送缓冲区
//    for (;;)
//    {
//        rt_thread_delay(100);                   // 延迟100ms
//        if (mk_car_rx(rx_buffer, 3, 10000) == 3)
//        {
//            if (rx_buffer[0] == 1)              // 如果接收到读数据命令
//            {
//                if (rx_buffer[1] >= 0 && rx_buffer[1] < 5)
//                {
//                    if (tx_data[rx_buffer[1]] != NULL)
//                    {
//                        if (tx_data[rx_buffer[1]]->buffer != NULL)
//                        {
//                            tx_buffer[0] = 2;
//                            tx_buffer[1] = rx_buffer[1];
//                            tx_buffer[2] = tx_data[rx_buffer[1]]->data_length;
//                            rt_thread_mdelay(1000); // 如果发送失败，延迟200ms再试
//                            if (mk_car_tx(tx_buffer, 3) == 1)
//                            {
//                                rt_thread_mdelay(1000); // 如果发送失败，延迟200ms再试
//                                mk_car_tx((uint8_t *) tx_data[rx_buffer[1]]->buffer,
//                                        tx_data[rx_buffer[1]]->data_length);
//                            }
//
//                        }
//                    }
//                    else
//                    {
//                        tx_buffer[0] = 2;
//                        tx_buffer[1] = rx_buffer[1];
//                        tx_buffer[2] = 0;
//                        rt_thread_mdelay(1000); // 如果发送失败，延迟200ms再试
//                        mk_car_tx(tx_buffer, 3);
//
//                    }
//                }
//
//            }
//            else if (rx_buffer[0] == 2)         // 如果接收到写数据命令
//            {
//                if (rx_buffer[1] >= 0 && rx_buffer[1] < 5 && rx_buffer[2] < 150)
//                    if (CarData_Init(&rx_data[rx_buffer[1]], rx_buffer[2]) == rx_buffer[2])
//                        if (mk_car_rx((uint8_t *) rx_data[rx_buffer[1]]->buffer, rx_buffer[2], 3000) == rx_buffer[2])
//                        {
//                            rx_data[rx_buffer[1]]->data_length = rx_buffer[2];  // 设置接收数据长度
//                            rx_data[rx_buffer[1]]->timestamp = rt_tick_get();   // 记录当前时间戳
//                        }
//            }
//        }
//    }
//}

/*======================================================================================================================================*/
/*****************************************************1.智能道闸标志物控制指令数据结构******************************************************/
/*======================================================================================================================================*/

/**
 * @brief 智能道闸标志物控制
 *         开启闸道门
 * @param enable: 该参数为RT_TRUE时使能开启闸道门,为RT_FALSE时不使能开启闸道门
 * @retval None
 */
void mk_gate_to_enable(rt_bool_t enable)
{ /*通信方式：ZigBee 无线通信*/
    __mk_zigbee_buff_reset__(0x55, MK_ADDR_GATE, 0x01, (enable)?(0x01):(0x02), 0x00, 0x00, 0x00, 0xBB);
    markerJudgment(marker_global_buff);
    markerWriteByte(marker_global_buff, 8);
}

/**
 * @brief 智能道闸标志物控制
 *         道闸闸门初始角度调节
 * @param specify: 该参数指定闸门初始角度调节,为1角度上升,为2角度下降
 * @retval None
 */
void mk_gate_to_angle(uint8_t specify)
{ /*通信方式：ZigBee 无线通信*/
    __mk_zigbee_buff_reset__(0x55, MK_ADDR_GATE, 0x09, (specify == 1)?(0x01):(0x02), 0x00, 0x00, 0x00, 0xBB);
    markerJudgment(marker_global_buff);
    markerWriteByte(marker_global_buff, 8);
}

/**
 * @brief 智能道闸标志物控制
 *         显示车牌六位数据(ASCII格式)
 * @param ascX: 该参数为车牌一位数据,形式ASCII格式,例如显示A56B43, mk_gate_to_license_plate('A','5','6','B','4','3');
 * @retval None
 */
void mk_gate_to_license_plate(const char asc1, const char asc2, const char asc3, const char asc4, const char asc5,
        const char asc6)
{ /*通信方式：ZigBee 无线通信*/
    rt_kprintf("\n道闸车牌:%c,%c,%c,%c,%c,%c\n", asc1, asc2, asc3, asc4, asc5, asc6);
    MarkerData.gate = 0;
    mk_gate_to_query();
    rt_tick_t TIM = rt_tick_get() + 10000;
    while (!MarkerData.gate)
    {
        if (rt_tick_get() > TIM)
            return;
        __mk_zigbee_buff_reset__(0x55, MK_ADDR_GATE, 0x10, asc1, asc2, asc3, 0x00, 0xBB);
        markerJudgment(marker_global_buff);
        markerWriteByte(marker_global_buff, 8);
        rt_thread_mdelay(100);
        __mk_zigbee_buff_reset__(0x55, MK_ADDR_GATE, 0x11, asc4, asc5, asc6, 0x00, 0xBB);
        markerJudgment(marker_global_buff);
        markerWriteByte(marker_global_buff, 8);
        rt_thread_mdelay(500);
        mk_gate_to_query();
        rt_thread_mdelay(100);
    }

}
/**
 * @brief 智能道闸标志物控制
 *         显示车牌六位数据(ASCII格式)
 * @param plate: 该参数为车牌六位数据字符串数组,形式ASCII格式,例如显示A56B43, mk_gate_to_license_plate_string("A56B43");
 * @retval None
 */
void mk_gate_to_license_plate_string(const char* plate)
{ /*通信方式：ZigBee 无线通信*/
    rt_kprintf("\n道闸车牌:%c,%c,%c,%c,%c,%c\n", plate[0], plate[1], plate[2], plate[3], plate[4], plate[5]);
    MarkerData.gate = 0;
    rt_tick_t TIM = rt_tick_get() + 10000;
    while (!MarkerData.gate)
    {
        if (rt_tick_get() > TIM)
            return;
        __mk_zigbee_buff_reset__(0x55, MK_ADDR_GATE, 0x10, plate[0], plate[1], plate[2], 0x00, 0xBB);
        markerJudgment(marker_global_buff);
        markerWriteByte(marker_global_buff, 8);
        rt_thread_mdelay(100);
        __mk_zigbee_buff_reset__(0x55, MK_ADDR_GATE, 0x11, plate[3], plate[4], plate[5], 0x00, 0xBB);
        markerJudgment(marker_global_buff);
        markerWriteByte(marker_global_buff, 8);
        rt_thread_mdelay(500);
        mk_gate_to_query();
        rt_thread_mdelay(500);
    }
}

/**
 * @brief 智能道闸标志物控制
 *         请求回传道闸状态
 * @param  None
 * @retval None
 */
void mk_gate_to_query(void)
{ /*通信方式：ZigBee 无线通信*/
    __mk_zigbee_buff_reset__(0x55, MK_ADDR_GATE, 0x20, 0x01, 0x00, 0x00, 0x00, 0xBB);
    markerJudgment(marker_global_buff);
    markerWriteByte(marker_global_buff, 8);
}
/**
 * @brief 智能道闸标志物控制
 *         智能道闸标志物处于关闭状态时请求回传状态，不会回传任何指令
 *         获取智能道闸标志物开启状态
 * @retval bool:为RT_TRUE闸道门开启,为RT_FALSE闸道门关闭或者回传超时(道闸关闭一般都是不回传数据，普遍为超时，超时等待时间为5S)
 */
rt_bool_t mk_gate_to_get_state(void)
{ /*通信方式：ZigBee 无线通信*/
    MarkerData.gate = 0;
    mk_gate_to_query();
    rt_tick_t TIM = rt_tick_get() + 5000;
    rt_thread_mdelay(500);
    while (!MarkerData.gate)
    {
        if (rt_tick_get() > TIM)
            return RT_FALSE;
        mk_gate_to_query();
        rt_thread_mdelay(500);
    }
    return RT_TRUE;
}

/*======================================================================================================================================*/
/*****************************************************4.智能显示标志物控制指令数据结构[LED]******************************************************/
/*======================================================================================================================================*/

/**
 * @brief 智能显示标志物控制
 *         数码管显示指定三位值(十六进制格式显示)
 * @param  up_down: 该参数选择数码管显示第一排还是显示第二排,为RT_TRUE上排显示,为RT_FALSE下排显示
 * @param  numX: 该参数为数码管显示的一位数据(十六进制),范围[0~0xFF],每个值拥有两个数码管显示,显示为十六进制方式,例:1显示1,15显示F,55显示33,100显示64
 * @retval None
 */
void mk_display_to_nixie(rt_bool_t up_down, uint8_t num1, uint8_t num2, uint8_t num3)
{ /*通信方式：ZigBee 无线通信*/
    __mk_zigbee_buff_reset__(0x55, MK_ADDR_DISPLAY, ((up_down) ? (0x01) : (0x02)), num1, num2, num3, 0x00, 0xBB);
    markerJudgment(marker_global_buff);
    for (int i = 0; i < 3; i++)
    {
        markerWriteByte(marker_global_buff, 8);
        rt_thread_mdelay(50);
    }

}

/**
 * @brief 智能显示标志物控制
 *         数码管显示数字(十进制进制格式显示)
 * @param  up_down: 该参数选择数码管显示第一排还是显示第二排,为RT_TRUE上排显示,为RT_FALSE下排显示
 * @param  num: 该参数为数码管显示的值(十进制),范围[0~999999(六位)]
 * @retval None
 */
void mk_display_to_number(rt_bool_t up_down, uint32_t num)
{ /*通信方式：ZigBee 无线通信*/
    mk_display_to_nixie(up_down, (uint8_t) (to_hex_code((((num / 100000) * 10) + ((num / 10000) % 10)))),
            (uint8_t) (to_hex_code(((((num / 1000) % 10) * 10) + ((num / 100) % 10)))),
            (uint8_t) (to_hex_code(((((num / 10) % 10) * 10) + (num % 10)))));
}
/**
 * @brief 智能显示标志物控制
 *         数码管显示计时模式
 * @param  mode: 该参数为数码管计时模式，参数可为以下值:
 *   @arg 0: 计时关闭
 *   @arg 1: 计时开启
 *   @arg 2: 计时清零
 * @retval None
 */
void mk_display_to_mode_timer(uint8_t mode)
{ /*通信方式：ZigBee 无线通信*/
    __mk_zigbee_buff_reset__(0x55, MK_ADDR_DISPLAY, 0x03, mode, 0x00, 0x00, 0x00, 0xBB);
    markerJudgment(marker_global_buff);
    for (int i = 0; i < 3; i++)
    {
        markerWriteByte(marker_global_buff, 8);
        rt_thread_mdelay(100);
    }

}
/**
 * @brief 智能显示标志物控制
 *         数码管显示距离模式(单位:毫米)
 * @param  distance: 该参数为数码管显示的距离,范围[0~999],单位mm
 * @retval None
 */
void mk_display_to_mode_distance(uint16_t dist)
{ /*通信方式：ZigBee 无线通信*/
    __mk_zigbee_buff_reset__(0x55, MK_ADDR_DISPLAY, 0x04, 0x00, (uint8_t )to_hex_code((dist / 100)),
            (uint8_t )to_hex_code((dist % 100)), 0x00, 0xBB);
    markerJudgment(marker_global_buff);
    for (int i = 0; i < 3; i++)
    {
        markerWriteByte(marker_global_buff, 8);
        rt_thread_mdelay(100);
    }

}
/*======================================================================================================================================*/
/***********************************************5.智能立体车库标志物（A/B）控制指令数据结构**************************************************/
/*======================================================================================================================================*/

/**
 * @brief 智能立体车库标志物（A/B）控制
 *         指定立体车库当前层数
 * @param  select: 该参数指定智能立体车库标志物,值可为字符'A','B'
 * @param  floor: 该参数指定立体车库层数,参数可为以下值:
 *   @arg 1:立体车库复位
 *   @arg 2:立体车库到达第二层
 *   @arg 3:立体车库到达第三层
 *   @arg 4:立体车库到达第四层
 * @retval None
 */
void mk_garage_to_floor(char select, uint8_t floor)
{ /*通信方式：ZigBee 无线通信*/
    __mk_zigbee_buff_reset__(0x55, 0x00, 0x01, floor, 0x00, 0x00, 0x00, 0xBB);
    switch (select)
    {
    case 'A':
        m_global_cmd(1, MK_ADDR_GARAGE_A);
        break;
    case 'B':
        m_global_cmd(1, MK_ADDR_GARAGE_B);
        break;
    default:
        return;
    }
    markerJudgment(marker_global_buff);
    markerWriteByte(marker_global_buff, 8);
}

/**
 * @brief 智能立体车库标志物（A/B）控制
 *         请求立体车库回传
 * @param  select: 该参数指定智能立体车库标志物,值可为字符'A','B'
 * @param  type: 该参数指定立体车库请求类型,参数可为以下值:
 *   @arg 1: 请求返回立体车库当前层数
 *   @arg 2: 请求返回立体车库前/后侧红外状态
 * @retval None
 */
void mk_garage_to_query(char select, uint8_t type)
{ /*通信方式：ZigBee 无线通信*/
    __mk_zigbee_buff_reset__(0x55, 0x00, 0x02, (type == 1) ? (0x01) : (0x02), 0x00, 0x00, 0x00, 0xBB);
    switch (select)
    {
    case 'A':
        m_global_cmd(1, MK_ADDR_GARAGE_A);
        break;
    case 'B':
        m_global_cmd(1, MK_ADDR_GARAGE_B);
        break;
    default:
        return;
    }
    markerJudgment(marker_global_buff);
    markerWriteByte(marker_global_buff, 8);
}

/**
 * @brief 智能立体车库标志物（A/B）控制
 *         返回立体车库当前层数
 * @param  select: 该参数指定智能立体车库标志物,值可为字符'A','B'
 * @retval 返回立体车库当前层数，为0返回错误(注意:车库在运作时不回传数据，返回结果为超时值)
 */
uint8_t mk_garage_to_response_for_floor(char select)
{
    MarkerData.garageA = 0;
    MarkerData.garageB = 0;
    mk_garage_to_query(select, 1);
    rt_tick_t TIM = rt_tick_get() + 3000;
    rt_thread_mdelay(500);
    while (1)
    {
        if (select == 'A')
        {
            if (MarkerData.garageA != 0)
                return MarkerData.garageA;
        }
        else if (select == 'B')
        {
            if (MarkerData.garageB != 0)
                return MarkerData.garageB;
        }

        if (rt_tick_get() > TIM)
            return 0;
        mk_garage_to_query(select, 1);
        rt_thread_mdelay(500);
    }
}

/**
 * @brief 智能立体车库标志物（A/B）控制
 *         等待立体车库到达指定层数
 * @param  select: 该参数指定智能立体车库标志物,值可为字符'A','B'
 * @param  floor: 该参数为到达的指定层数,范围[1~4]
 * @retval None
 */
void mk_garage_to_wait_floor(char select, uint8_t floor)
{ /*通信方式：ZigBee 无线通信*/
    uint8_t current = 0;
    if(floor<1||floor>4)
        return;
    mk_garage_to_floor(select, floor);
    rt_thread_mdelay(2000);

    while (1)
    {
        current = mk_garage_to_response_for_floor(select);
        if (current == floor)
            break;
        mk_garage_to_floor(select, floor);
        rt_thread_mdelay(2000); //这里延时个2s
    }
    rt_thread_mdelay(1000); //这里延时个1s
}

/*======================================================================================================================================*/
/***********************************************6.智能公交站标志物（新）控制指令数据结构****************************************************/
/*======================================================================================================================================*/

/**
 * @brief 智能公交站标志物（新）控制
 *         播报指定语音命令
 * @param  specify: 该参数指定智能公交站标志物播报内容(实际播报内容参考公交站已刷词条),参数可为以下值:
 *   @arg 1: 播报“技能成才”
 *   @arg 2: 播报“匠心筑梦”
 *   @arg 3: 播报“逐梦扬威”
 *   @arg 4: 播报“技行天下”
 *   @arg 5: 播报“展行业百技”
 *   @arg 6: 播报“树人才新观”
 * @retval None
 */
void mk_busstop_to_voice_assign(uint8_t specify)
{ /*通信方式：ZigBee 无线通信*/
    __mk_zigbee_buff_reset__(0x55, MK_ADDR_BUSSTOP, 0x10, specify, 0x00, 0x00, 0x00, 0xBB);
    markerJudgment(marker_global_buff);
    markerWriteByte(marker_global_buff, 8);
}

/**
 * @brief 智能公交站标志物（新）控制
 *         播报随机语音命令(1~6)
 * @param  None:
 * @retval None
 */
void mk_busstop_to_voice_random(void)
{ /*通信方式：ZigBee 无线通信*/
    __mk_zigbee_buff_reset__(0x55, MK_ADDR_BUSSTOP, 0x20, 0x01, 0x00, 0x00, 0x00, 0xBB);
    markerJudgment(marker_global_buff);
    markerWriteByte(marker_global_buff, 8);
}

/**
 * @brief 智能公交站标志物（新）控制
 *         设置 RTC(实时时钟)起始日期
 * @param  year: 该参数指定起始日期年份,这里的年份从2000年开始,例:2023年输入23
 * @param  month: 该参数指定起始日期月份
 * @param  day: 该参数指定起始日期天
 * @retval None
 */
void mk_busstop_to_set_rtc_date(uint8_t year, uint8_t month, uint8_t day)
{ /*通信方式：ZigBee 无线通信*/
    __mk_zigbee_buff_reset__(0x55, MK_ADDR_BUSSTOP, 0x30, (uint8_t )to_hex_code(year), (uint8_t )to_hex_code(month),
            (uint8_t )to_hex_code(day), 0x00, 0xBB);
    markerJudgment(marker_global_buff);
    markerWriteByte(marker_global_buff, 8);
}

/**
 * @brief 智能公交站标志物（新）控制
 *         设置 RTC 起始时间
 * @param  hour: 该参数指定起始时间小时,[格式:24H]
 * @param  min: 该参数指定起始时间分钟
 * @param  sec: 该参数指定起始时间秒
 * @retval None
 */
void mk_busstop_to_set_rtc_time(uint8_t hour, uint8_t min, uint8_t sec)
{ /*通信方式：ZigBee 无线通信*/
    __mk_zigbee_buff_reset__(0x55, MK_ADDR_BUSSTOP, 0x40, (uint8_t )to_hex_code(hour % 24),
            (uint8_t )to_hex_code(min % 60), (uint8_t )to_hex_code(sec % 60), 0x00, 0xBB);
    markerJudgment(marker_global_buff);
    markerWriteByte(marker_global_buff, 8);
}

/**
 * @brief 智能公交站标志物（新）控制
 *         设置天气数据与温度数据(16 进制，单位℃)
 * @param  weather: 该参数指定当前天气,参数可为以下值:
 *   @arg 1: 大风
 *   @arg 2: 多云
 *   @arg 3: 晴
 *   @arg 4: 小雪
 *   @arg 5: 小雨
 *   @arg 6: 阴天
 * @param  temp: 该参数指定温度[单位:摄氏度],范围[0~255],不支持显示0以下值
 * @retval None
 */
void mk_busstop_to_set_weather_and_temp(uint8_t weather, uint8_t temp)
{ /*通信方式：ZigBee 无线通信*/
    __mk_zigbee_buff_reset__(0x55, MK_ADDR_BUSSTOP, 0x42, (weather - 1), (uint8_t )temp, 0x00, 0x00, 0xBB);
    markerJudgment(marker_global_buff);
    markerWriteByte(marker_global_buff, 8);
}
/**
 * @brief 智能公交站标志物（新）控制
 *         请求查询 RTC 当前日期
 * @param None:
 * @retval None
 */
void mk_busstop_to_query_for_rtc_date(void)
{ /*通信方式：ZigBee 无线通信*/
    __mk_zigbee_buff_reset__(0x55, MK_ADDR_BUSSTOP, 0x31, 0x01, 0x00, 0x00, 0x00, 0xBB);
    markerJudgment(marker_global_buff);
    markerWriteByte(marker_global_buff, 8);
}

/**
 * @brief 智能公交站标志物（新）控制
 *         请求查询 RTC 当前时间
 * @param None:
 * @retval None
 */
void mk_busstop_to_query_for_rtc_time(void)
{ /*通信方式：ZigBee 无线通信*/
    __mk_zigbee_buff_reset__(0x55, MK_ADDR_BUSSTOP, 0x41, 0x01, 0x00, 0x00, 0x00, 0xBB);
    markerJudgment(marker_global_buff);
    markerWriteByte(marker_global_buff, 8);
}

/**
 * @brief 智能公交站标志物（新）控制
 *         请求回传天气数据与温度数据(16 进制，单位℃)
 * @param None:
 * @retval None
 */
void mk_busstop_to_query_for_weather_and_temp(void)
{ /*通信方式：ZigBee 无线通信*/
    __mk_zigbee_buff_reset__(0x55, MK_ADDR_BUSSTOP, 0x43, 0x00, 0x00, 0x00, 0x00, 0xBB);
    markerJudgment(marker_global_buff);
    markerWriteByte(marker_global_buff, 8);
}
/**
 * @brief 智能公交站标志物（新）控制
 *               语音合成控制
 * @param specify:该参数指定文本文本合成控制状态,参数可为以下值:
 *   @arg 1: 停止合成语音
 *   @arg 2: 暂停合成语音
 *   @arg 3: 恢复合成语音
 * @retval None
 */
void mk_busstop_to_synthesis_contrl(uint8_t specify)
{ /*通信方式：ZigBee 无线通信*/
    uint8_t cmd[4] = { 0xFD, 0x00, 0x01, (specify + 1) };
    markerWriteByte(cmd, 4);
}
/*
 返回 RTC 日期
 */
rt_bool_t mk_busstop_to_response_for_rtc_date(uint8_t *f_year, uint8_t *f_month, uint8_t *f_day)
{
    MarkerData.busstop_year = 0;   // 年
    MarkerData.busstop_month = 0;  // 月
    MarkerData.busstop_day = 0;    // 日
    for (int i = 0; i < 3; i++)
    {
        mk_busstop_to_query_for_rtc_date();
        rt_thread_mdelay(100);
    }
    rt_tick_t TIM = rt_tick_get() + 3000;
    while (1)
    {
        if (rt_tick_get() > TIM)
            return RT_FALSE;
        mk_busstop_to_query_for_rtc_date();
        rt_thread_mdelay(500);
        if (MarkerData.busstop_year != 0 || MarkerData.busstop_month != 0 || MarkerData.busstop_day != 0)
        {
            break;
        }
    }
    rt_thread_mdelay(10);
    *f_year = MarkerData.busstop_year;
    *f_month = MarkerData.busstop_month;
    *f_day = MarkerData.busstop_day;
    return RT_TRUE;
}
/*
 返回 RTC 时间
 */
rt_bool_t mk_busstop_to_response_for_rtc_time(uint8_t *f_hour, uint8_t *f_min, uint8_t *f_sec)
{
    MarkerData.busstop_hour = 0;       //时
    MarkerData.busstop_minutes = 0;    //分
    MarkerData.busstop_seconds = 0;    //秒
    for (int i = 0; i < 3; i++)
    {
        mk_busstop_to_query_for_rtc_time();
        rt_thread_mdelay(100);
    }
    rt_tick_t TIM = rt_tick_get() + 5000;
    while (1)
    {
        if (rt_tick_get() > TIM)
            return RT_FALSE;
        mk_busstop_to_query_for_rtc_time();
        rt_thread_mdelay(500);
        if (MarkerData.busstop_hour != 0 || MarkerData.busstop_minutes != 0 || MarkerData.busstop_seconds != 0)
        {
            break;
        }
    }
    rt_thread_mdelay(10);
    *f_hour = MarkerData.busstop_hour;
    *f_min = MarkerData.busstop_minutes;
    *f_sec = MarkerData.busstop_seconds;
    return RT_TRUE;
}

/*
 返回天气数据与温度数据(16 进制,单位℃)
 f_weat:天气缓冲
 大风 0x00
 多云 0x01
 晴 0x02
 小雪 0x03
 小雨 0x04
 阴天 0x05
 */
rt_bool_t mk_busstop_to_response_for_weather_and_temp(uint8_t *f_weat, uint8_t *f_temp)
{
    MarkerData.busstop_climatic = 0;    //天气
    MarkerData.busstop_temp = 0;    //温度
    for (int i = 0; i < 3; i++)
    {
        mk_busstop_to_query_for_weather_and_temp();
        rt_thread_mdelay(100);
    }
    rt_tick_t TIM = rt_tick_get() + 3000;
    while (1)
    {
        if (rt_tick_get() > TIM)
            return RT_FALSE;
        mk_busstop_to_query_for_weather_and_temp();
        rt_thread_mdelay(500);
        if (MarkerData.busstop_climatic != 0 || MarkerData.busstop_temp != 0)
        {
            break;
        }
    }
    rt_thread_mdelay(10);
    *f_weat = MarkerData.busstop_climatic;
    *f_temp = MarkerData.busstop_temp;
    return RT_TRUE;
}

/**
 * @brief 控制语音播报标志物播报指定文本信息
 * @param *p  --> 需要发送的数据
 * @retval None
 */
void YY1_Play_Zigbee(char *p)
{
    __mk_zigbee_buff_reset__(0xFD, 0x00, 0x00, 0x01, 0x01, 0x00, 0x00, 0x00);
    uint16_t p_len = strlen(p); // 文本长度
    m_global_cmd(1, 0xff & ((p_len + 2) >> 8)); // 数据区长度高八位
    m_global_cmd(2, 0xff & (p_len + 2)); // 数据区长度低八位
    markerWriteByte(marker_global_buff, 5);

    markerWriteByte((uint8_t *) p, p_len);

}

/*======================================================================================================================================*/
/************************************************7.智能报警台标志物控制指令数据结构*********************************************************/
/*======================================================================================================================================*/

/**
 * @brief 智能报警台标志物控制
 *           智能报警台标志物发送六位开启码,并开启,默认开启码:0x03,0x05,0x14,0x45,0xDE,0x92
 *    智能报警台标志物六字节开启码数据接收成功后，标志物将自动开启一次报警表示
 *  开启码数据修改成功。
 *  智能报警台标志物开启码修改完成后掉电不丢失。
 *  标志物通用控制板“按键 S4”可将智能报警台标志物开启码恢复为默认开启码
 * @param  codeX: 该参数为开启码一位数据
 * @retval None
 */
void mk_alarm_to_unlock(uint8_t code1, uint8_t code2, uint8_t code3, uint8_t code4, uint8_t code5, uint8_t code6)
{ /*通信方式：红外无线通信*/
    rt_kprintf("烽火台开启码%x,%x,%x,%x,%x,%x\n", code1, code2, code3, code4, code5, code6);
    __mk_infrare_buff_reset__(code1, code2, code3, code4, code5, code6);
    for (int i = 0; i < 3; i++)
    {
        Infrared_Send(marker_global_buff, 6);
        rt_thread_mdelay(50);
    }
}
/**
 * @brief 智能报警台标志物控制
 *           智能报警台标志物发送六位开启码,并开启,默认开启码:0x03,0x05,0x14,0x45,0xDE,0x92
 *    智能报警台标志物六字节开启码数据接收成功后，标志物将自动开启一次报警表示
 *  开启码数据修改成功。
 *  智能报警台标志物开启码修改完成后掉电不丢失。
 *  标志物通用控制板“按键 S4”可将智能报警台标志物开启码恢复为默认开启码
 * @param  unlock: 该参数为开启码六位数组数据
 * @retval None
 */
void mk_alarm_to_unlock_buf(uint8_t *unlock)
{ /*通信方式：红外无线通信*/
    rt_kprintf("烽火台开启码%x,%x,%x,%x,%x,%x\n", unlock[0], unlock[1], unlock[2], unlock[3], unlock[4], unlock[5]);
    __mk_infrare_buff_reset__(unlock[0], unlock[1], unlock[2], unlock[3], unlock[4], unlock[5]);
    for (int i = 0; i < 3; i++)
    {
        Infrared_Send(marker_global_buff, 6);
        rt_thread_mdelay(50);
    }
}

/**
 * @brief 智能报警台标志物控制
 *           智能报警台标志物修改六位开启码,修改完成后,报警台会启动一次
 * @param  codeX: 该参数为修改码一位数据
 * @retval None
 */
void mk_alarm_to_modify(uint8_t code1, uint8_t code2, uint8_t code3, uint8_t code4, uint8_t code5, uint8_t code6)
{ /*通信方式：ZigBee 无线通信*/
    __mk_zigbee_buff_reset__(0x55, MK_ADDR_ALARM, 0x10, code1, code2, code3, 0x00, 0xBB);
    markerJudgment(marker_global_buff);
    markerWriteByte(marker_global_buff, 8);
    rt_thread_mdelay(100);
    m_global_cmd(2, 0x11);
    m_global_cmd(3, code4);
    m_global_cmd(4, code5);
    m_global_cmd(5, code6);
    markerJudgment(marker_global_buff);
    markerWriteByte(marker_global_buff, 8);
}

/**
 * @brief 智能报警台标志物控制
 *           智能报警台标志物修改六位开启码,修改完成后,报警台会启动一次
 * @param  modify: 该参数为修改码六位数组数据
 * @retval None
 */
void mk_alarm_to_modify_buf(uint8_t *modify)
{ /*通信方式：ZigBee 无线通信*/
    __mk_zigbee_buff_reset__(0x55, MK_ADDR_ALARM, 0x10, modify[0], modify[1], modify[2], 0x00, 0xBB);
    markerJudgment(marker_global_buff);
    markerWriteByte(marker_global_buff, 8);
    rt_thread_mdelay(100);
    m_global_cmd(2, 0x11);
    m_global_cmd(3, modify[3]);
    m_global_cmd(4, modify[4]);
    m_global_cmd(5, modify[5]);
    markerJudgment(marker_global_buff);
    markerWriteByte(marker_global_buff, 8);
}

/**
 * @brief 智能报警台标志物控制
 *       请求回传随机救援位置坐标点
 * @param  None:
 * @retval None
 */
void mk_alarm_to_query(void)
{ /*通信方式：ZigBee 无线通信*/
    __mk_zigbee_buff_reset__(0x55, MK_ADDR_ALARM, 0x09, 0x00, 0x00, 0x00, 0x00, 0xBB);
    markerJudgment(marker_global_buff);
    markerWriteByte(marker_global_buff, 8);
}

/**
 * @brief 智能报警台标志物控制
 *       获取随机救援位置坐标点
 * @param x_coord: 该参数为坐标点X缓存
 * @param y_coord: 该参数为坐标点Y缓存
 * @retval true:返回成功
 */
rt_bool_t mk_alarm_to_get_coord(uint8_t *x_coord, uint8_t *y_coord)
{ /*通信方式：ZigBee 无线通信*/
    MarkerData.alarm = 0;
    mk_alarm_to_query();
    rt_thread_mdelay(500);
    rt_tick_t TIM = rt_tick_get() + 5000;
    while (MarkerData.alarm == 0)
    {
        if (rt_tick_get() > TIM)
            return RT_FALSE;
        mk_alarm_to_query();
        rt_thread_mdelay(500);
    }
    *x_coord = ((MarkerData.alarm & 0xF0) / 16);
    *y_coord = (MarkerData.alarm & 0x0F);
    return RT_TRUE;
}
/*======================================================================================================================================*/
/*********************************************8.多功能信息显示标志物（A/B/C）控制指令数据结构************************************************/
/*======================================================================================================================================*/

/**
 * @brief 多功能信息显示标志物(A/B/C)控制
 *         显示指定图片
 * @param select: 该参数指定多功能信息显示标志物,值可为字符'A','B','C'.
 * @param specify: 该参数指定显示指定图片,范围为1~32
 * @retval None
 */
void mk_multinfodisplay_to_image(char select, uint8_t specify)
{ /*通信方式：ZigBee 无线通信*/
    __mk_zigbee_buff_reset__(0x55, 0x00, 0x10, 0x00, specify, 0x00, 0x00, 0xBB);
    switch (select)
    {
    case 'A':
        m_global_cmd(1, MK_ADDR_MULTINFODISPLAY_A);
        break;
    case 'B':
        m_global_cmd(1, MK_ADDR_MULTINFODISPLAY_B);
        break;
    case 'C':
        m_global_cmd(1, MK_ADDR_MULTINFODISPLAY_C);
        break;
    default:
        return;
    }
    markerJudgment(marker_global_buff);
    markerWriteByte(marker_global_buff, 8);
}
/**
 * @brief 多功能信息显示标志物(A/B/C)控制
 *         图片显示模式
 * @param select: 该参数指定多功能信息显示标志物,值可为字符'A','B','C'.
 * @param specify: 该参数指定显示指定图片模式,值可为以下参数.
 *   @arg 1: 图片显示模式向上翻页
 *   @arg 2: 图片显示模式向下翻页
 *   @arg 3: 图片自动翻页模式(10 秒间隔)
 * @retval None
 */
void mk_multinfodisplay_to_image_mode(char select, uint8_t specify)
{ /*通信方式：ZigBee 无线通信*/
    __mk_zigbee_buff_reset__(0x55, 0x00, 0x10, specify, 0x00, 0x00, 0x00, 0xBB);
    switch (select)
    {
    case 'A':
        m_global_cmd(1, MK_ADDR_MULTINFODISPLAY_A);
        break;
    case 'B':
        m_global_cmd(1, MK_ADDR_MULTINFODISPLAY_B);
        break;
    case 'C':
        m_global_cmd(1, MK_ADDR_MULTINFODISPLAY_C);
        break;
    default:
        return;
    }
    markerJudgment(marker_global_buff);
    for (int i = 0; i < 3; i++)
    {
        markerWriteByte(marker_global_buff, 8);
        rt_thread_mdelay(50);
    }

}
/**
 * @brief 多功能信息显示标志物(A/B/C)控制
 *         车牌显示模式六位数据(ASCII 格式)
 * @param select: 该参数指定多功能信息显示标志物,值可为字符'A','B','C'.
 * @param ascX: 该参数为车牌一位数据,数据格式为ASCII 格式
 * @retval None
 */
void mk_multinfodisplay_to_license_plate(char select, const char asc1, const char asc2, const char asc3,
        const char asc4, const char asc5, const char asc6)
{ /*通信方式：ZigBee 无线通信*/
    __mk_zigbee_buff_reset__(0x55, 0x00, 0x20, asc1, asc2, asc3, 0x00, 0xBB);
    switch (select)
    {
    case 'A':
        m_global_cmd(1, MK_ADDR_MULTINFODISPLAY_A);
        break;
    case 'B':
        m_global_cmd(1, MK_ADDR_MULTINFODISPLAY_B);
        break;
    case 'C':
        m_global_cmd(1, MK_ADDR_MULTINFODISPLAY_C);
        break;
    }
    markerJudgment(marker_global_buff);
    markerWriteByte(marker_global_buff, 8);
    rt_thread_mdelay(100);
    m_global_cmd(2, 0x21);
    m_global_cmd(3, asc4);
    m_global_cmd(4, asc5);
    m_global_cmd(5, asc6);
    markerJudgment(marker_global_buff);
    markerWriteByte(marker_global_buff, 8);
}
/**
 * @brief 多功能信息显示标志物(A/B/C)控制
 *         车牌显示模式六位数据(ASCII 格式)
 * @param select: 该参数指定多功能信息显示标志物,值可为字符'A','B','C'.
 * @param plate: 该参数为车牌六位字符串数组数据,数据格式为ASCII 格式
 * @retval None
 */
void mk_multinfodisplay_to_license_plate_string(char select, const char*plate)
{ /*通信方式：ZigBee 无线通信*/
    for (int i = 0; i < 3; i++)
    {
        __mk_zigbee_buff_reset__(0x55, 0x00, 0x20, plate[0], plate[1], plate[2], 0x00, 0xBB);
        switch (select)
        {
        case 'A':
            m_global_cmd(1, MK_ADDR_MULTINFODISPLAY_A);
            break;
        case 'B':
            m_global_cmd(1, MK_ADDR_MULTINFODISPLAY_B);
            break;
        case 'C':
            m_global_cmd(1, MK_ADDR_MULTINFODISPLAY_C);
            break;
        }
        markerJudgment(marker_global_buff);
        markerWriteByte(marker_global_buff, 8);
        rt_thread_mdelay(100);
        m_global_cmd(2, 0x21);
        m_global_cmd(3, plate[3]);
        m_global_cmd(4, plate[4]);
        m_global_cmd(5, plate[5]);
        markerJudgment(marker_global_buff);
        markerWriteByte(marker_global_buff, 8);
    }
}

/**
 * @brief 多功能信息显示标志物(A/B/C)控制
 *         计时显示模式
 * @param select: 该参数指定多功能信息显示标志物,值可为字符'A','B','C'.
 * @param specify: 该参数指定计时模式,参数可为以下值:
 *   @arg 0: 计时显示关闭
 *   @arg 1: 计时显示打开
 *   @arg 2: 计时显示清零
 * @retval None
 */
void mk_multinfodisplay_to_mode_timer(char select, uint8_t specify)
{ /*通信方式：ZigBee 无线通信*/
    __mk_zigbee_buff_reset__(0x55, 0x00, 0x30, specify, 0x00, 0x00, 0x00, 0xBB);
    switch (select)
    {
    case 'A':
        m_global_cmd(1, MK_ADDR_MULTINFODISPLAY_A);
        break;
    case 'B':
        m_global_cmd(1, MK_ADDR_MULTINFODISPLAY_B);
        break;
    case 'C':
        m_global_cmd(1, MK_ADDR_MULTINFODISPLAY_C);
        break;
    default:
        return;
    }
    markerJudgment(marker_global_buff);
    for (int i = 0; i < 3; i++)
    {
        markerWriteByte(marker_global_buff, 8);
        rt_thread_mdelay(100);
    }
}

/**
 * @brief 多功能信息显示标志物(A/B/C)控制
 *         六位 HEX 显示模式
 * @param select: 该参数指定多功能信息显示标志物,值可为字符'A','B','C'.
 * @param data: 该参数为六位 HEX 数据,范围:0x0~0xFFFFFF
 * @retval None
 */
void mk_multinfodisplay_to_mode_hex(char select, uint32_t data)
{ /*通信方式：ZigBee 无线通信*/
    data = (data & 0x00FFFFFF);
    __mk_zigbee_buff_reset__(0x55, 0x00, 0x40, (uint8_t )((data & 0xFF0000) >> 16), (uint8_t )((data & 0x00FF00) >> 8),
            (uint8_t )(data & 0x00FF), 0x00, 0xBB);
    switch (select)
    {
    case 'A':
        m_global_cmd(1, MK_ADDR_MULTINFODISPLAY_A);
        break;
    case 'B':
        m_global_cmd(1, MK_ADDR_MULTINFODISPLAY_B);
        break;
    case 'C':
        m_global_cmd(1, MK_ADDR_MULTINFODISPLAY_C);
        break;
    default:
        return;
    }
    markerJudgment(marker_global_buff);
    for (int i = 0; i < 3; i++)
    {
        markerWriteByte(marker_global_buff, 8);
        rt_thread_mdelay(50);
    }
}

/**
 * @brief 多功能信息显示标志物(A/B/C)控制
 *         距离显示模式(十进制格式)
 * @param select: 该参数指定多功能信息显示标志物,值可为字符'A','B','C'.
 * @param distance: 该参数为显示距离,范围:[0~999],单位mm
 * @retval None
 */
void mk_multinfodisplay_to_mode_distance(char select, uint16_t dist)
{ /*通信方式：ZigBee 无线通信*/
    __mk_zigbee_buff_reset__(0x55, 0x00, 0x50, 0x00, (uint8_t )to_hex_code(((dist / 100))),
            (uint8_t )to_hex_code((dist % 100)), 0x00, 0xBB);
    switch (select)
    {
    case 'A':
        m_global_cmd(1, MK_ADDR_MULTINFODISPLAY_A);
        break;
    case 'B':
        m_global_cmd(1, MK_ADDR_MULTINFODISPLAY_B);
        break;
    case 'C':
        m_global_cmd(1, MK_ADDR_MULTINFODISPLAY_C);
        break;
    default:
        return;
    }
    markerJudgment(marker_global_buff);
    for (int i = 0; i < 3; i++)
    {
        markerWriteByte(marker_global_buff, 8);
        rt_thread_mdelay(100);
    }

}

/**
 * @brief 多功能信息显示标志物(A/B/C)控制
 *         交通标志显示模式
 * @param select: 该参数指定多功能信息显示标志物,值可为字符'A','B','C'.
 * @param specify: 该参数指定显示交通标志,参数可为以下值:
 *   @arg 1: 显示交通标志“直行”
 *   @arg 2: 显示交通标志“左转”
 *   @arg 3: 显示交通标志“右转”
 *   @arg 4: 显示交通标志“掉头”
 *   @arg 5: 显示交通标志“禁止直行”
 *   @arg 6: 显示交通标志“禁止通行”
 * @retval None
 */
void mk_multinfodisplay_to_mode_traffic(char select, uint16_t specify)
{ /*通信方式：ZigBee 无线通信*/
    __mk_zigbee_buff_reset__(0x55, 0x00, 0x60, specify, 0x00, 0x00, 0x00, 0xBB);
    switch (select)
    {
    case 'A':
        m_global_cmd(1, MK_ADDR_MULTINFODISPLAY_A);
        break;
    case 'B':
        m_global_cmd(1, MK_ADDR_MULTINFODISPLAY_B);
        break;
    case 'C':
        m_global_cmd(1, MK_ADDR_MULTINFODISPLAY_C);
        break;
    default:
        return;
    }
    markerJudgment(marker_global_buff);
    markerWriteByte(marker_global_buff, 8);
}
/*======================================================================================================================================*/
/**************************************************9.智能路灯标志物控制指令数据结构*********************************************************/
/*======================================================================================================================================*/

/**
 * @brief 智能路灯标志物控制
 *         智能路灯标志物控制
 * @param move: 该参数指定加的光源挡位,参数可为以下值:
 *   @arg 1: 光源挡位加一档
 *   @arg 2: 光源挡位加二档
 *   @arg 3: 光源挡位加三档
 * @retval None
 */
void mk_streetlamp_to_light(uint8_t move)
{ /*通信方式：红外无线通信*/
    uint8_t cmd[4] = { 0x00, 0xFF, 0x00, 0x00 };
    switch (move)
    {
    case 1:
        cmd[2] = 0x0C, cmd[3] = 0xF3;
        break;
    case 2:
        cmd[2] = 0x18, cmd[3] = 0xE7;
        break;
    case 3:
        cmd[2] = 0x5E, cmd[3] = 0xA1;
        break;
    default:
        return /*None*/;
    }
    Infrared_Send(cmd, 4);
}

/*****************************************************************
 * 函 数 名 ：  自动调节光照强度函数
 * 参    数 ： gear -> 目标挡位值
 * 返 回 值 ：  gear_init -> 初始挡位值
 * 简     例： gear_init = Light_Inf(3);   // 智能路灯调至3档
 *****************************************************************/
uint8_t Light_Inf(uint8_t gear)
{
    rt_device_t dev = rt_device_find("li_bh1750");
    if (dev == RT_NULL)
    {
        rt_kprintf("没有找到BH1750\r\n");
        return 0;
    }
    /* 以轮询模式打开传感器设备 */
    if (rt_device_open(dev, RT_DEVICE_FLAG_RDONLY) != RT_EOK)
    {
        rt_kprintf("打开BH1750失败\r\n");
        return 0;
    }

    uint8_t gear_init = 0; // 初始挡位值
    struct rt_sensor_data data;
    uint16_t array[2];     // 缓存自学习的光档位数组
    if ((gear > 0) && (gear < 5))
    {
        if (rt_device_read(dev, 0, &data, 1) != 1)
            rt_kprintf("光照传感器数据读取失败\r\n");
        array[0] = (&data)->data.light / 10;
        for (uint8_t i = 0; i < 4; i++)
        {
            gear_init++;
            mk_streetlamp_to_light(1);   // 光源档位加1
            rt_thread_mdelay(1500);
            if (rt_device_read(dev, 0, &data, 1) != 1)
                rt_kprintf("光照传感器数据读取失败\r\n");
            array[1] = (&data)->data.light / 10;
            if (array[0] < array[1])
            {
                array[0] = array[1];
                array[1] = 0;
            }
            else
            {
                gear_init = 5 - gear_init;
                break;
            }
        }
        if (gear == 2)
        {
            mk_streetlamp_to_light(1); // 光源档位加1
        }
        else if (gear == 3)
        {
            mk_streetlamp_to_light(2); // 光源档位加2
        }
        else if (gear == 4)
        {
            mk_streetlamp_to_light(3); // 光源档位加3
        }
    }
    /* 关闭传感器设备 */
    rt_device_close(dev);
    rt_kprintf("\n路灯目标挡位%d档\r路灯初始挡位%d档\r\n", gear, gear_init);
    return gear_init;
}
/*======================================================================================================================================*/
/************************************************10.智能无线充电标志物控制指令数据结构******************************************************/
/*======================================================================================================================================*/

/**
 * @brief 智能无线充电标志物控制
 *         开启/关闭智能无线充电功能
 *    智能无线充电标志物 3 字节开启码数据接收成功后， 智能无线充电标志物将自动
 *  开启一次，表示开启码数据正确。智能无线充电默认开启码为：0xA1,0x23,0xB4。
 *  智能无线充电标志物开启后持续 10 秒，期间可使用关闭指令控制标志物关闭无线
 *  充电，若 10 秒内未收到关闭指令，则无线充电自动关闭。
 *  智能无线充电标志物开启码修改完成后掉电不丢失。
 *  智能无线充电标志物长按开启按键（1 秒以上），可将智能无线充电标志物开启码恢
 *  复为默认开启码。
 * @param enable: 该参数使能/失能开启智能无线充电功能,为ture开启后响一声然后亮起,为false只响一声
 * @retval None
 */
void mk_wirelesscharger_to_unlock(rt_bool_t enable)
{ /*通信方式：ZigBee 无线通信*/
    __mk_zigbee_buff_reset__(0x55, MK_ADDR_WIRELESSCHARGER, 0x01, (enable)?(0x01):(0x02), 0x00, 0x00, 0x00, 0xBB);
    markerJudgment(marker_global_buff);
    markerWriteByte(marker_global_buff, 8);
}

/**
 * @brief 智能无线充电标志物控制
 *         输入智能无线充电开启码并开启无线充电,正确响一声然后亮起,智能无线充电默认开启码为：0xA1,0x23,0xB4
 * @param codeX: 该参数为一位智能无线充电开启码
 * @retval None
 */
void mk_wirelesscharger_to_input(uint8_t code1, uint8_t code2, uint8_t code3)
{ /*通信方式：ZigBee 无线通信*/
    rt_kprintf("\n无线开启码:%#x,%#x,%#x\n", code1, code2, code3);
    __mk_zigbee_buff_reset__(0x55, MK_ADDR_WIRELESSCHARGER, 0x02, code1, code2, code3, 0x00, 0xBB);
    markerJudgment(marker_global_buff);
    for (int i = 0; i < 3; i++)
    {
        markerWriteByte(marker_global_buff, 8);
        rt_thread_mdelay(100);
    }
}

/**
 * @brief 智能无线充电标志物控制
 *         输入智能无线充电开启码并开启无线充电,正确响一声然后亮起,智能无线充电默认开启码为：0xA1,0x23,0xB4
 * @param input: 该参数为无线充电开启码数组，长度为3
 * @retval None
 */
void mk_wirelesscharger_to_input_buf(uint8_t *input)
{ /*通信方式：ZigBee 无线通信*/
    rt_kprintf("\n无线开启码:%#x,%#x,%#x\n", input[0], input[1], input[2]);
    __mk_zigbee_buff_reset__(0x55, MK_ADDR_WIRELESSCHARGER, 0x02, input[0], input[1], input[2], 0x00, 0xBB);
    markerJudgment(marker_global_buff);
    for (int i = 0; i < 3; i++)
    {
        markerWriteByte(marker_global_buff, 8);
        rt_thread_mdelay(100);
    }
}

/**
 * @brief 智能无线充电标志物控制
 *         修改智能无线充电开启码,修改完成会连续响四声
 * @param codeX: 该参数为一位智能无线充电开启码
 * @retval None
 */
void mk_wirelesscharger_to_modify(uint8_t code1, uint8_t code2, uint8_t code3)
{ /*通信方式：ZigBee 无线通信*/

    __mk_zigbee_buff_reset__(0x55, MK_ADDR_WIRELESSCHARGER, 0x03, code1, code2, code3, 0x00, 0xBB);
    markerJudgment(marker_global_buff);
    markerWriteByte(marker_global_buff, 8);
}

/**
 * @brief 智能无线充电标志物控制
 *         修改智能无线充电开启码,修改完成会连续响四声
 * @param modify: 该参数为三位智能无线充电开启码数组
 * @retval None
 */
void mk_wirelesscharger_to_modify_buf(uint8_t *modify)
{ /*通信方式：ZigBee 无线通信*/
    __mk_zigbee_buff_reset__(0x55, MK_ADDR_WIRELESSCHARGER, 0x03, modify[0], modify[1], modify[2], 0x00, 0xBB);
    markerJudgment(marker_global_buff);
    markerWriteByte(marker_global_buff, 8);
}
/*======================================================================================================================================*/
/*************************************************11.智能ETC系统标志物控制指令数据结构******************************************************/
/*======================================================================================================================================*/

/**
 * @brief 智能ETC系统标志物控制
 *         智能 ETC 系统标志物控制,ETC 系统闸门初始角度调节
 * @param l_specify:该参数指定左闸门状态,1:上升,2:下降
 * @param r_specify:该参数指定右闸门状态,1:上升,2:下降
 * @retval None
 */
void mk_ETCsystem_to_angle(uint8_t l_specify, uint8_t r_specify)
{ /*通信方式：ZigBee 无线通信*/
    __mk_zigbee_buff_reset__(0x55, MK_ADDR_ETC_SYSTEM, 0x08, (l_specify == 1)?(0x01):(0x02),
            (r_specify == 1)?(0x01):(0x02), 0x00, 0x00, 0xBB);
    markerJudgment(marker_global_buff);
    markerWriteByte(marker_global_buff, 8);
}

/**
 * @brief 智能ETC系统标志物控制
 *         智能 ETC 系统标志物状态回传
 *  智能ETC系统标志物接收天线在有效区域内感应到900M RFID磁条，闸门自动开启，
 * 同时自动回传闸门开启状态指令。闸门开启 10 秒后自动关闭。
 * @param tim_ms:该参数指定超时时间
 * @retval true: 闸门开启
 */
rt_bool_t mk_ETCsystem_to_get_state(void)
{ /*通信方式：ZigBee 无线通信*/
    rt_tick_t TIM = rt_tick_get() + 10000;
    while (MarkerData.TimEtc < (rt_tick_get() - 7000))
    {
        if (rt_tick_get() > TIM)
            return RT_FALSE;
        Car_Go(70, -100); // 后退
        rt_thread_mdelay(500);
        Car_Track(70, 110); // 小车前进
        rt_thread_mdelay(500);
    }
    return RT_TRUE;
}
/*======================================================================================================================================*/
/**********************************************12.智能交通信号灯标志物（A/B/C/D）控制指令数据结构********************************************/
/*======================================================================================================================================*/

/**
 * @brief 智能交通信号灯标志物（A/B/C/D）控制
 *        请求进入识别模式
 * @param select: 该参数指定智能交通信号灯标志物,值可为字符'A','B','C','D'.
 * @retval: None
 */
void mk_trafficlight_to_action(char select)
{ /*通信方式：ZigBee 无线通信*/
    __mk_zigbee_buff_reset__(0x55, 0x00, 0x01, 0x00, 0x00, 0x00, 0x00, 0xBB);
    switch (select)
    {
    case 'A':
        m_global_cmd(1, MK_ADDR_TRAFFICLIGHT_A);
        break;
    case 'B':
        m_global_cmd(1, MK_ADDR_TRAFFICLIGHT_B);
        break;
    case 'C':
        m_global_cmd(1, MK_ADDR_TRAFFICLIGHT_C);
        break;
    case 'D':
        m_global_cmd(1, MK_ADDR_TRAFFICLIGHT_D);
        break;
    default:
        return /*None*/;
    }
    markerJudgment(marker_global_buff);
    markerWriteByte(marker_global_buff, 8);

}

/**
 * @brief 智能交通信号灯标志物（A/B/C/D）控制
 *        识别结果请求确认
 * @param select: 该参数指定智能交通信号灯标志物,值可为字符'A','B','C','D'.
 * @param color: 该参数校验交通标志物识别结果,参数可为以下值:
 *   @arg 1:“红色”识别结果请求确认
 *   @arg 2:“绿色”识别结果请求确认
 *   @arg 3:“黄色”识别结果请求确认
 * @retval: None
 */
void mk_trafficlight_to_judge(char select, uint8_t color)
{ /*通信方式：ZigBee 无线通信*/
    __mk_zigbee_buff_reset__(0x55, 0x00, 0x02, color, 0x00, 0x00, 0x00, 0xBB);
    switch (select)
    {
    case 'A':
        m_global_cmd(1, MK_ADDR_TRAFFICLIGHT_A);
        break;
    case 'B':
        m_global_cmd(1, MK_ADDR_TRAFFICLIGHT_B);
        break;
    case 'C':
        m_global_cmd(1, MK_ADDR_TRAFFICLIGHT_C);
        break;
    case 'D':
        m_global_cmd(1, MK_ADDR_TRAFFICLIGHT_D);
        break;
    default:
        return /*None*/;
    }
    markerJudgment(marker_global_buff);
    for (int i = 0; i < 5; i++)
    {
        markerWriteByte(marker_global_buff, 8);
        rt_thread_mdelay(100);
    }

}

/**
 * @brief 智能交通信号灯标志物（A/B/C/D）控制
 *        进入识别模式
 * @param select: 该参数指定智能交通信号灯标志物,值可为字符'A','B','C','D'.
 * @retval: None
 */
rt_bool_t mk_trafficlight_to_get_state(char select)
{ /*通信方式：ZigBee 无线通信*/
    MarkerData.trafficlight = 0;
    mk_trafficlight_to_action(select);
    rt_thread_mdelay(500);
    rt_tick_t TIM = rt_tick_get() + 3000;
    while (MarkerData.trafficlight != 1)
    {
        if ((rt_tick_get() > TIM) || MarkerData.trafficlight == 0x02)
            return RT_FALSE;
        mk_trafficlight_to_action(select);
        rt_thread_mdelay(500);
    }
    return RT_TRUE;
}

/*======================================================================================================================================*/
/***************************************************13.特殊地形标志物控制指令数据结构*******************************************************/
/*======================================================================================================================================*/

/**
 * @brief 特殊地形标志物控制
 *        查询车辆通行状态
 * @param None:
 * @retval: None
 */
void mk_special_terrain_to_query(void)
{ /*通信方式：ZigBee 无线通信*/
    __mk_zigbee_buff_reset__(0x55, MK_ADDR_SPECIAL_TERRAIN, 0x10, 0x01, 0x00, 0x00, 0x00, 0xBB);
    markerJudgment(marker_global_buff);
    markerWriteByte(marker_global_buff, 8);
}

/**
 * @brief 特殊地形标志物控制
 *        获取车辆通行状态
 * @param None:
 * @retval: 返回车辆通行状态:
 *  1:车辆顺利通过,通行方向(A → B)
 *  2:车辆顺利通过,通行方向(B → A)
 *  3:车辆未顺利通过
 *  0x00:数据失败
 */
int8_t mk_special_terrain_get_status(void)
{ /*通信方式：ZigBee 无线通信*/

    MarkerData.special_terrain = 0;
    mk_special_terrain_to_query();
    rt_thread_mdelay(500);
    rt_tick_t TIM = rt_tick_get() + 5000;
    while (MarkerData.special_terrain == 0)
    {
        if (rt_tick_get() > TIM)
            break;
        mk_special_terrain_to_query();
        rt_thread_mdelay(500);
    }
    return MarkerData.special_terrain;
}
/*======================================================================================================================================*/
/***************************************************14.智能立体显示标志物控制指令数据结构***************************************************/
/*======================================================================================================================================*/

/**
 * @brief 智能立体显示标志物控制
 *        六位车牌信息显示模式及坐标信息显示模式
 * @param  ascX: 该参数为一位车牌数据,以ASCII码显示
 * @param  x_coor:该参数为横坐标,以ASCII码显示
 * @param  y_coor:该参数为纵坐标,以ASCII码显示
 * @retval None
 */
void mk_stereo_display_to_license_plate_and_coordinate(const char asc1, const char asc2, const char asc3,
        const char asc4, const char asc5, const char asc6, const char x_coor, const char y_coor)
{ /*通信方式：红外无线通信*/
    __mk_infrare_buff_reset__(0xFF, 0x20, asc1, asc2, asc3, asc4);
    Infrared_Send(marker_global_buff, 6);
    rt_thread_mdelay(50);
    m_global_cmd(1, 0x10);
    m_global_cmd(2, asc5);
    m_global_cmd(3, asc6);
    m_global_cmd(4, x_coor);
    m_global_cmd(5, y_coor);
    rt_thread_mdelay(20);
    Infrared_Send(marker_global_buff, 6);
}
/**
 * @brief 智能立体显示标志物控制
 *        六位车牌信息显示模式及坐标信息显示模式
 * @param  plate: 该参数为六位字符串数组车牌数据,以ASCII码显示
 * @param  x_coor:该参数为横坐标,以ASCII码显示
 * @param  y_coor:该参数为纵坐标,以ASCII码显示
 * @retval None
 */
void mk_stereo_display_to_license_plate_and_coordinate_string(const char *plate, const char x_coor, const char y_coor)
{ /*通信方式：红外无线通信*/
    for (int i = 0; i < 3; i++)
    {
        __mk_infrare_buff_reset__(0xFF, 0x20, plate[0], plate[1], plate[2], plate[3]);
        Infrared_Send(marker_global_buff, 6);
        rt_thread_mdelay(50);
        m_global_cmd(1, 0x10);
        m_global_cmd(2, plate[4]);
        m_global_cmd(3, plate[5]);
        m_global_cmd(4, x_coor);
        m_global_cmd(5, y_coor);
        rt_thread_mdelay(20);
        Infrared_Send(marker_global_buff, 6);
        rt_thread_mdelay(100);
    }

}

/**
 * @brief 智能立体显示标志物控制
 *        距离信息显示模式
 * @param  distance: 该参数指定显示的距离(显示单位:CM),范围:0~99
 * @retval None
 */
void mk_stereo_display_to_distance(uint8_t dist)
{ /*通信方式：红外无线通信*/
    __mk_infrare_buff_reset__(0xFF, 0x11, to_hex_code(dist / 10), to_hex_code(dist % 10), 0x00, 0x00);
    Infrared_Send(marker_global_buff, 6);
}

/**
 * @brief 智能立体显示标志物控制
 *        图形信息显示模式
 * @param  image: 该参数指定显示的图片,参数可为以下值:
 *   @arg 1: 矩形
 *   @arg 2: 圆形
 *   @arg 3: 三角形
 *   @arg 4: 菱形
 *   @arg 5: 五角星
 * @retval None
 */
void mk_stereo_display_to_image(uint8_t image)
{ /*通信方式：红外无线通信*/
    __mk_infrare_buff_reset__(0xFF, 0x12, image, 0x00, 0x00, 0x00);
    Infrared_Send(marker_global_buff, 6);
}

/**
 * @brief 智能立体显示标志物控制
 *        颜色信息显示模式
 * @param  color: 该参数指定颜色,参数可为以下值:
 *   @arg 1: 红色(255,0,0)
 *   @arg 2: 绿色(0,255,0)
 *   @arg 3: 蓝色(0,0,255)
 *   @arg 4: 黄色(255,255,0)
 *   @arg 5: 品色(255,0,255)
 *   @arg 6: 青色(0,255,255)
 *   @arg 7: 黑色(0,0,0)
 *   @arg 8: 白色(255,255,255)
 * @retval None
 */
void mk_stereo_display_to_color(uint8_t color)
{ /*通信方式：红外无线通信*/
    __mk_infrare_buff_reset__(0xFF, 0x13, color, 0x00, 0x00, 0x00);
    Infrared_Send(marker_global_buff, 6);
}

/**
 * @brief 智能立体显示标志物控制
 *        交通警示牌信息显示模式
 * @param  warn: 该参数指定交通警示牌,参数可为以下值:
 *   @arg 1: 前方学校 减速慢行
 *   @arg 2: 前方施工 禁止通行
 *   @arg 3: 塌方路段 注意安全
 *   @arg 4: 追尾危险 保持车距
 *   @arg 5: 严禁 酒后驾车！
 *   @arg 6: 严禁 乱扔垃圾！
 * @retval None
 */
void mk_stereo_display_to_traffic_warn(uint8_t warn)
{ /*通信方式：红外无线通信*/
    __mk_infrare_buff_reset__(0xFF, 0x14, warn, 0x00, 0x00, 0x00);
    Infrared_Send(marker_global_buff, 6);
}

/**
 * @brief 智能立体显示标志物控制
 *        交通标志信息显示模式
 * @param  semaphore: 该参数指定交通标志信息,参数可为以下值:
 *   @arg 1: 直行
 *   @arg 2: 左转
 *   @arg 3: 右转
 *   @arg 4: 掉头
 *   @arg 5: 禁止直行
 *   @arg 6: 禁止通行
 * @retval None
 */
void mk_stereo_display_to_traffic_semaphore(uint8_t semaphore)
{ /*通信方式：红外无线通信*/
    __mk_infrare_buff_reset__(0xFF, 0x15, semaphore, 0x00, 0x00, 0x00);
    for (int i = 0; i < 3; i++)
    {
        Infrared_Send(marker_global_buff, 6);
    }

}

/**
 * @brief 智能立体显示标志物控制
 *        显示默认信息
 * @param  None:
 * @retval None
 */
void mk_stereo_display_to_default(void)
{ /*通信方式：红外无线通信*/
    __mk_infrare_buff_reset__(0xFF, 0x16, 0x01, 0x00, 0x00, 0x00);
    Infrared_Send(marker_global_buff, 6);
}

/**
 * @brief 智能立体显示标志物控制
 *        设置文字颜色(RGB 格式)
 * @param r_color: 该参数指定RGB颜色R值,范围0~255
 * @param g_color: 该参数指定RGB颜色G值,范围0~255
 * @param b_color: 该参数指定RGB颜色B值,范围0~255
 * @retval None
 */
void mk_stereo_display_to_text_color(uint8_t r_color, uint8_t g_color, uint8_t b_color)
{ /*通信方式：红外无线通信*/
    __mk_infrare_buff_reset__(0xFF, 0x17, 0x01, r_color, g_color, b_color);
    Infrared_Send(marker_global_buff, 6);
}
/**
 * @brief 智能立体显示标志物显示自定义文本
 *        warn要显示的数据
 *        len要显示数据的长度
 */
void ltxs_zdy(uint8_t *warn, uint8_t len)
{
    __mk_infrare_buff_reset__(0xFF, 0x31, 0x00, 0x00, 0x00, 0x00);
    int i = 0;
    while (1)
    {
        if (warn[i] > 0xA0)
        {
            m_global_cmd(2, warn[i]);
            m_global_cmd(3, warn[i + 1]);
            i += 2;
        }
        else
        {
            m_global_cmd(2, warn[i]);
            m_global_cmd(3, 0);
            i++;
        }
        if (i >= len)
        {
            m_global_cmd(4, 0x55);
            Infrared_Send(marker_global_buff, 6);
            break;
        }

        Infrared_Send(marker_global_buff, 6);
        rt_thread_mdelay(100);
    }
}
/*======================================================================================================================================*/
/***************************************************15.1 嵌入式智能车开发单元（A/B）向自动评分系统***************************************************/
/*======================================================================================================================================*/

/**
 * @brief 自动评分系统
 *        自动评分系统
 * @param id: 该参数指定自动评分系统上传语音编号,该参数可为以下值
 *   @arg 0x01: 技能成才
 *   @arg 0x02: 匠心筑梦
 *   @arg 0x03: 逐梦扬威
 *   @arg 0x04: 技行天下
 *   @arg 0x05: 展行业百技
 *   @arg 0x06: 树人才新观
 * @retval None
 */
void mk_scoring_system(uint8_t id)
{/*通信方式：ZigBee 无线通信*/
    __mk_zigbee_buff_reset__(0xAF, 0x06, id, 0x02, 0x00, 0x00, 0x01, 0xBF);
    markerWriteByte(marker_global_buff, 8);
}
