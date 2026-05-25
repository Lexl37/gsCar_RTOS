/*
 * Copyright (c) 2006-2021, RT-Thread Development Team
 *
 * SPDX-License-Identifier: Apache-2.0
 *
 * Change Logs:
 * Date           Author       Notes
 * 2024-04-06     lzh28       the first version
 */

#include "USER.h"
static rt_device_t can_dev; /* CAN 设备句柄 */
static rt_sem_t rx_sem = RT_NULL;
uint8_t ZigBeeRxBuf[4] = { 0 };                 //从车数据
static int16_t MotrAngle = 0;  //电机角度
static uint8_t Track_buf[2] = { 0, 0 };  //循迹板数据
uint8_t Infrared_Tab[6]; // 红外数据存放数组
/* 消息队列控制块 */
rt_mq_t mq = RT_NULL;
rt_mq_t zibee_mqt = RT_NULL;
static void Can_WifiRx_Save(struct rt_can_msg *res);
static void motr_angle_data(uint8_t * data);
static void Host_Receive_UpTrack(uint8_t *x1, uint8_t *x2);
static void Can_ZigBeeRx_Check(uint8_t *data, uint8_t len);
static rt_thread_t thread = NULL;
static void can_rx_thread(void *parameter)
{
    struct rt_can_msg rxmsg = { 0 };
    while (1)
    {
        /* hdr 值为 - 1，表示直接从 uselist 链表读取数据 */
        rxmsg.hdr = -1;
        /* 阻塞等待接收信号量 */
        rt_sem_take(rx_sem, RT_WAITING_FOREVER);
        /* 从 CAN 读取一帧数据 */
        rt_device_read(can_dev, 0, &rxmsg, sizeof(rxmsg));

        switch (rxmsg.id)
        {
        case CAN_MOTR_ANGLE_ID:  //电机角度数据
            motr_angle_data(rxmsg.data);
            break;
        case CAN_TRACK_ID:  //循迹板数据
            Host_Receive_UpTrack(&rxmsg.data[0], &rxmsg.data[1]);
            break;
        case CAN_ZIGBEE_ID:  //zigbee数据
            Can_ZigBeeRx_Check(rxmsg.data, rxmsg.len);
            break;

        case CAN_WIFI_ID:  //WIFI数据
            Can_WifiRx_Save(&rxmsg);
            break;

        }

    }
}

/**
 * @brief  CAN总线发送数据
 * @param  *tbuf 待发送数据数组指针
 * @param  len 待发数据长度
 * @param  sid 标准ID
 * @retval 发送结果（成功发送了多少字节）
 */
uint8_t CanDrv_TxData(uint8_t *tbuf, uint8_t len, uint32_t sid)
{
    if (tbuf == NULL || len > 8 || len < 1)
        return 0;
    static struct rt_can_msg msg = { 0 };
    msg.id = sid; /* ID */
    msg.ide = RT_CAN_STDID; /* 标准格式 */
    msg.rtr = RT_CAN_DTR; /* 数据帧 */
    msg.len = len; /* 数据长度 */

    memcpy(msg.data, tbuf, len);
    /* 发送一帧 CAN 数据 */
    return rt_device_write(can_dev, 0, &msg, sizeof(msg));

}

void InfoData_TX(char *p)
{
    uint8_t len = (uint8_t) strlen(p); // 文本长度

    if (len <= 8)
        CanDrv_TxData((uint8_t *) p, len, CAN_DEBUG_ID);
    else
    {
        for (int i = 0; i < (len / 8) * 8; i += 8)
        {
            CanDrv_TxData((uint8_t *) &p[i], 8, CAN_DEBUG_ID);
        }
        CanDrv_TxData((uint8_t *) &p[len - (len % 8)], (len % 8), CAN_DEBUG_ID);
    }
}
/* 接收数据回调函数 */
static rt_err_t can_rx_call(rt_device_t dev, rt_size_t size)
{
    /* CAN 接收到数据后产生中断，调用此回调函数，然后发送接收信号量 */
    rt_sem_release(rx_sem);

    return RT_EOK;
}

void correspond_init(void)
{
    /* 查找 CAN 设备 */
    can_dev = rt_device_find(CAN_DEV_NAME);
    if (!can_dev)
    {
        rt_kprintf("没有找到CAN设备\n");
        return;
    };
    /* 以中断接收及发送方式打开 CAN 设备 */
    if (rt_device_open(can_dev, RT_DEVICE_FLAG_INT_RX | RT_DEVICE_FLAG_INT_TX) != RT_EOK)
    {
        rt_kprintf("打开CAN设备失败\n");
        can_dev = NULL;
        return;
    }
    /* 设置 CAN 通信的波特率为 1m bit/s*/
    if (rt_device_control(can_dev, RT_CAN_CMD_SET_BAUD, (void *) CAN1MBaud) != RT_EOK)
    {
        rt_kprintf("CAN错误\n");
        can_dev = NULL;
        return;
    }
    /* 设置 CAN 的工作模式为正常工作模式 */
    if (rt_device_control(can_dev, RT_CAN_CMD_SET_MODE, (void *) RT_CAN_MODE_NORMAL) != RT_EOK)
    {
        rt_kprintf("CAN错误\n");
        can_dev = NULL;
        return;
    }
    struct rt_can_filter_item items[] = {
    RT_CAN_FILTER_ITEM_INIT(CAN_MOTR_ANGLE_ID, 0, 0, 0x01, 0x00, RT_NULL, RT_NULL),
    RT_CAN_FILTER_ITEM_INIT(CAN_TRACK_ID, 0, 0, 0x01, 0x00, RT_NULL, RT_NULL),
    RT_CAN_FILTER_ITEM_INIT(CAN_ZIGBEE_ID, 0, 0, 0x01, 0x00, RT_NULL, RT_NULL),
    RT_CAN_FILTER_ITEM_INIT(CAN_WIFI_ID, 0, 0, 0x01, 0x00, RT_NULL, RT_NULL) };

    struct rt_can_filter_config cfg = { 4, 1, items }; /* 一共有 1 个过滤表 */
    /* 设置硬件过滤表 */
    if (rt_device_control(can_dev, RT_CAN_CMD_SET_FILTER, &cfg) != RT_EOK)
    {
        rt_kprintf("CAN错误\n");
        can_dev = NULL;
        return;
    }
    /* 创建数据接收线程 */
    thread = rt_thread_create("can_rx", can_rx_thread, RT_NULL, 1024 * 2, 10, 10);
    if (thread != RT_NULL)
    {
        rt_thread_startup(thread);
    }
    else
    {
        rt_kprintf("create can_rx thread failed!\n");
    }
    rx_sem = rt_sem_create("rx_sem", 0, RT_IPC_FLAG_FIFO);
    if (rx_sem == RT_NULL)
    {
        rt_kprintf("rx_sem信号量创建失败!\n");
    }

    /* 设置接收回调函数 */
    rt_device_set_rx_indicate(can_dev, can_rx_call);

    /* 初始化消息队列 */
    mq = rt_mq_create("mqt", 1, 200, RT_IPC_FLAG_FIFO);

    if (mq == RT_NULL)
    {
        rt_kprintf("init message queue failed.\n");
        return;
    }

    zibee_mqt = rt_mq_create("zibee_mqt", 1, 200, RT_IPC_FLAG_FIFO);

    if (zibee_mqt == RT_NULL)
    {
        rt_kprintf("init message queue failed.\n");
        return;
    }
}
/**
 * @brief  电机角度数据接收
 * @param  data CAN接收数组指针
 * @retval None
 */
static void motr_angle_data(uint8_t * data)
{
    if (data[0] == 0x02)
        MotrAngle = (data[2] << 8 & 0XFF00) | (data[1] & 0XFF);

    //rt_kprintf("%d\r\n",MotrAngle);
}

/**
 * @brief  循迹数据接收
 * @param  x1 低八位数据指针
 * @param  x2 高七位数据指针
 * @retval None
 */
static void Host_Receive_UpTrack(uint8_t *x1, uint8_t *x2)
{
    Track_buf[0] = *x1;
    Track_buf[1] = *x2;
}

/**
 * @brief  获取、处理循迹数据
 * @param  mode : TRACK_ALL 获取所有数据 TRACK_Q7 获取七位循迹数据 TRACK_H8 获取八位循迹数据
 * @retval None
 */
uint16_t Get_Host_UpTrack(uint8_t mode)
{
    uint16_t Rt = 0;
    switch (mode)
    {
    case TRACK_ALL:
        Rt = (uint16_t) ((Track_buf[0] << 8) + Track_buf[1]);
        break;
    case TRACK_Q7:
        Rt = Track_buf[1];
        break;
    case TRACK_H8:
        Rt = Track_buf[0];
        break;
    case TRACK_L:
        Rt = ((Track_buf[0] & 0X80) >> 7) + ((Track_buf[0] & 0X40) >> 6) + ((Track_buf[0] & 0X20) >> 5)
                + ((Track_buf[0] & 0X10) >> 4) + ((Track_buf[1] & 0X40) >> 6) + ((Track_buf[1] & 0X20) >> 5)
                + ((Track_buf[1] & 0X10) >> 4);
        break;
    case TRACK_R:
        Rt = ((Track_buf[0] & 0X08) >> 3) + ((Track_buf[0] & 0X04) >> 2) + ((Track_buf[0] & 0X02) >> 1)
                + (Track_buf[0] & 0X01) + ((Track_buf[1] & 0X04) >> 2) + ((Track_buf[1] & 0X02) >> 1)
                + (Track_buf[1] & 0X01);

        break;

    }
    return Rt;
}
/**
 * @brief  获取电机角度数据
 * @param  None
 * @retval 电机角度
 */
int16_t Get_MotrAngle()
{
    return MotrAngle;
}

struct marker MarkerData = { 0 };
/**
 * @brief  ZigBee数据监测
 * @param  None
 * @retval None
 */
static void Can_ZigBeeRx_Check(uint8_t *data, uint8_t len)
{
    static uint8_t zigbeeData[8] = { 0 };

    for (int i = 0; i < len; i++)
        if (rt_mq_send(zibee_mqt, &data[i], 1) != RT_EOK)
            rt_kprintf("ZIBEE数据写入FIFO失败");
    while (zigbeeData[0] != 0x55)
    {
        if (rt_mq_recv(zibee_mqt, &zigbeeData[0], 1, RT_WAITING_NO) != RT_EOK)
            return;
    }

    if (zibee_mqt->entry < 7)
        return;

    for (int i = 1; i < 8; i++)
    {
        if (rt_mq_recv(zibee_mqt, &zigbeeData[i], 1, RT_WAITING_NO) != RT_EOK)
            return;
    }
    zigbeeData[0] = 0x00;
    if (zigbeeData[7] != 0xBB)   //验证数据格式是否合法
        return;
    // rt_kprintf("%#x,%#x,%#x,%#x\r\n",zigbeeData[2],zigbeeData[3],zigbeeData[4],zigbeeData[5]);
    if (zigbeeData[1] == 0x06) // 语音播报返回                                         //百科的语音播报标志物有问题，校验过不了，所以不能校验
    {
        if (zigbeeData[2] == 0x01)
        {
            MarkerData.busstop = zigbeeData[3];    // 语音芯片状态返回
        }
        else if (zigbeeData[2] == 0x02)
        {
            MarkerData.busstop_year = zigbeeData[3];   // 年
            MarkerData.busstop_month = zigbeeData[4];  // 月
            MarkerData.busstop_day = zigbeeData[5];    // 日
        }
        else if (zigbeeData[2] == 0x03)
        {
            MarkerData.busstop_hour = zigbeeData[3];       //时
            MarkerData.busstop_minutes = zigbeeData[4];    //分
            MarkerData.busstop_seconds = zigbeeData[5];    //秒
        }
        else if (zigbeeData[2] == 0x04)
        {
            MarkerData.busstop_climatic = zigbeeData[3];    //天气
            MarkerData.busstop_temp = zigbeeData[4];    //温度
        }
    }
    if (((zigbeeData[2] + zigbeeData[3] + zigbeeData[4] + zigbeeData[5]) % 256) != zigbeeData[6])  //校验
        return;

    if (zigbeeData[1] == 0x01)   // 从车
    {
        ZigBeeRxBuf[0] = zigbeeData[2];
        ZigBeeRxBuf[1] = zigbeeData[3];
        ZigBeeRxBuf[2] = zigbeeData[4];
        ZigBeeRxBuf[3] = zigbeeData[5];
        MarkerData.mk_car_rx_flag = 1;
    }
    else if (zigbeeData[1] == 0x03)   // 道闸
    {
        if (zigbeeData[2] == 0x01)
        {
            if (zigbeeData[4] == 0x05)
            {
                MarkerData.gate = 1;     //道闸打开
                //rt_kprintf("道闸打开\r\n");
            }

        }
    }
    else if (zigbeeData[1] == 0x0c) // ETC
    {
        if (zigbeeData[2] == 0x01)
        {
            if (zigbeeData[3] == 0x01)
            {
                if (zigbeeData[4] == 0x06)
                {
                    MarkerData.TimEtc = rt_tick_get();  //记录ETC打开的时间
                }
            }
        }
    }
    else if (((zigbeeData[1] == 0x0E) || (zigbeeData[1] == 0x0F) || (zigbeeData[1] == 0x13) || (zigbeeData[1] == 0x14))
            && (zigbeeData[2] == 0x01) && (zigbeeData[3] == 0x01)) // 交通灯标志物
    {
        if (zigbeeData[4] == 0x07) // 0x01进入识别模式 0x02 未进入识别模式
            MarkerData.trafficlight = 0x01;
        else if (zigbeeData[4] == 0x08)
            MarkerData.trafficlight = 0x02;
    }
    else if ((zigbeeData[1] == 0x10) && (zigbeeData[2] == 0x10)) // 特殊地形标志物
    {
        if (zigbeeData[3] == 0x01)
        {
            if (zigbeeData[4] == 0x31)
                MarkerData.special_terrain = 0x01;  //车俩顺利通过，通信方向A-B
            else if (zigbeeData[4] == 0x32)
                MarkerData.special_terrain = 0x02;  //车俩顺利通过，通信方向B-A
            else if (zigbeeData[4] == 0x33)
                MarkerData.special_terrain = 0x03;  //车俩未顺利通过
        }
    }
    else if (((zigbeeData[1] == 0x0D) || (zigbeeData[1] == 0x05)) && (zigbeeData[2] == 0x03)) // 立体车库标志物
    {
        if (zigbeeData[3] == 0x01) // 获取立体车库当前层数
        {
            switch (zigbeeData[4])
            {
            case 1:
                if (zigbeeData[1] == 0x0D)
                    MarkerData.garageA = 1; // 第一层
                else
                    MarkerData.garageB = 1;
                break;
            case 2:
                if (zigbeeData[1] == 0x0D)
                    MarkerData.garageA = 2;
                else
                    MarkerData.garageB = 2; // 第二层
                break;
            case 3:
                if (zigbeeData[1] == 0x0D)
                    MarkerData.garageA = 3;
                else
                    MarkerData.garageB = 3; // 第三层
                break;
            case 4:
                if (zigbeeData[1] == 0x0D)
                    MarkerData.garageA = 4;
                else
                    MarkerData.garageB = 4; // 第四层
                break;
            }
        }
        else if (zigbeeData[3] == 0x02) // 获取立体车库当前红外状态
        {
            if ((zigbeeData[4] == 0x01) && (zigbeeData[5] == 0x01))
            {
                if (zigbeeData[1] == 0x0D) // 前侧红外触发、后侧红外触发
                    MarkerData.garageA_infrared = 1;
                else
                    MarkerData.garageB_infrared = 1;

            }
            else if ((zigbeeData[4] == 0x02) && (zigbeeData[5] == 0x02))
            {
                if (zigbeeData[1] == 0x0D) // 前侧红外未触发、后侧红外未触发
                    MarkerData.garageA_infrared = 2;
                else
                    MarkerData.garageB_infrared = 2;
            }
            else if ((zigbeeData[4] == 0x01) && (zigbeeData[5] == 0x02))
            {
                if (zigbeeData[1] == 0x0D) // 前侧红外触发、后侧红外未触发
                    MarkerData.garageA_infrared = 3;
                else
                    MarkerData.garageB_infrared = 3;
            }
            else if ((zigbeeData[4] == 0x02) && (zigbeeData[5] == 0x01))
            {
                if (zigbeeData[1] == 0x0D) // 前侧红外未触发、后侧红外触发
                    MarkerData.garageA_infrared = 4;
                else
                    MarkerData.garageB_infrared = 4;
            }

        }
    }
    else if ((zigbeeData[1] == 0x07) && (zigbeeData[2] == 0x01))
    {
        MarkerData.alarm = zigbeeData[3];           //智能报警台回传随机救援坐标点
    }

}
uint8_t send_verify(uint8_t *data);
void WifiWriteByte(uint8_t *data, uint8_t len);
/**
 函数功能：保存Wifi数据
 参    数: 无
 返 回 值：无
 */
void Can_WifiRx_Save(struct rt_can_msg *res)
{
//    for(int i = 0;i<res->len;i++){
//        rt_kprintf("%x ",res->data[i]);
//    }
//    rt_kprintf("\n");
   // uint8_t Principal_Tab[8] = { 0 };
    if (res->len == 8 && res->data[0] == 0x55 && res->data[1] == 0xBB && res->data[7] == 0xBB)
    {
        if (((res->data[2] + res->data[3] + res->data[4] + res->data[5]) % 256) == res->data[6])  //校验
        {
            //rt_kprintf("%x,%x,%x,%x,%x,%x,%x,%x\n",res->data[0],res->data[1],res->data[2],res->data[3],res->data[4],res->data[5],res->data[6],res->data[7]);
             if (res->data[1] == 0xBB)
            {
                 set_Photovoltaic_panel_mode(res->data[3],res->data[4]==1?1:res->data[5]==1?2:0);
            }
        }

    }
    else {
        for (int i = 0; i < res->len; i++)
            if (rt_mq_send(mq, &res->data[i], 1) != RT_EOK)
                rt_kprintf("WIFI数据写入FIFO失败");
    }

}
/**
 * @brief  清空WIFI接收缓冲区
 * @param  None
 * @retval None
 */
void ClearWifiFofo(void)
{
    char buf = 0;
    while (rt_mq_recv(mq, &buf, 1, RT_WAITING_NO) == RT_EOK)
        ;
}
extern char bint;
void WIFI_Controls(char *data)
{
    if (data[1] == 0xAA)
    {
        switch (data[2])
        {
        case 0x01: // 停止
            Control_Location(0, 0, 0);
            break;
        case 0x02:            // 前进
            Car_Go(data[3], data[5] << 8 | data[4]);
            break;
        case 0x03:            // 后退
            Car_Go(data[3], -(data[5] << 8 | data[4]));
            break;
        case 0x04: // 左转
            Car_left(data[3]);
            break;
        case 0x05: // 右转
            Car_Right(data[3]);
            break;
        case 0x06: // 循迹
            Car_Track(data[3], 2000);
            break;
        case 0x07: // 码盘清零
            break;
        case 0x08:             // 左转弯--角度
            Car_Turning(data[3], data[5] << 8 | data[4], 1);
            break;
        case 0x09:             // 右转弯--角度
            Car_Turning(data[3], data[5] << 8 | data[4], 0);
            break;
        case 0x10: // 红外前三位数据
            Infrared_Tab[0] = data[3];
            Infrared_Tab[1] = data[4];
            Infrared_Tab[2] = data[5];
            break;
        case 0x11:                            // 红外后三位数据
            Infrared_Tab[3] = data[3]; // 数据第四位
            Infrared_Tab[4] = data[4]; // 低位校验码
            Infrared_Tab[5] = data[5]; // 高位校验码
            break;
        case 0x12: // 通知小车单片机发送红外线
            Infrared_Send(Infrared_Tab, 6);
            break;
        case 0x20: // 转向灯控制
            Set_tba_WheelLED(L_LED, data[3]);
            Set_tba_WheelLED(R_LED, data[4]);
            break;
        case 0x30:
            Set_tba_Beep(data[3]); // 蜂鸣器
            break;
        case 0x61: // 红外发射控制光源强度档位加1
            mk_streetlamp_to_light(1);
            break;
        case 0x62: // 红外发射控制光源强度档位加2
            mk_streetlamp_to_light(2);
            break;
        case 0x63: // 红外发射控制光源强度档位加3
            mk_streetlamp_to_light(3);
            break;
        case 0xA0:
            AoutTick = 1;
            break;
        default:
            break;
        }
    }
//    else if (data[1] == 0xBB && data[2] == 0x05)
//    {
//        uint8_t Principal_Tab[8] = { 0 };
//        if (1 == data[3])
//        {
//            if (data[4] == 1)
//            {
//                bint = 1;
//            }
//            else if (data[5] == 1)
//            {
//                bint = 2;
//            }
//        }
//
//    }
    else
    {
        markerWriteByte((uint8_t *) data, 8);
    }
}
void Normal_data(void) // 正常接收8字节控制指令
{
    char buf[8] = { 0 };
    buf[0] = 0x55;
    uint8_t sum = 0;
    for (int i = 1; i < 8; i++)
    {
        rt_mq_recv(mq, &buf[i], 1, RT_WAITING_NO);
    }
    if (buf[7] == 0xbb) // 判断包尾
    {
        // 主指令与三位副指令左求和校验
        // 注意：在求和溢出时应该对和做256取余。
        sum = (buf[2] + buf[3] + buf[4] + buf[5]) % 256;
        if (sum == buf[6])
        {
            WIFI_Controls(buf);
        }
    }
}
/**
 函数功能：Wifi数据监测
 参    数：无
 返 回 值：无
 */
void Can_WifiRx_Check(void)
{
    char buf = 0;
    /* 从消息队列中接收消息 */
    if (rt_mq_recv(mq, &buf, sizeof(buf), RT_WAITING_NO) == RT_EOK)
    {
        if (buf == 0xFD)
        {
            rt_thread_delay(10);
            rt_err_t res = RT_EOK;
            char rx_buf[200] = { 0 };
            rx_buf[0] = buf;
            int i;
            for (i = 1; res == RT_EOK && i < 200; i++)
            {
                res = rt_mq_recv(mq, &rx_buf[i], 1, RT_WAITING_NO);
            }
            markerWriteByte((uint8_t *) rx_buf, (uint8_t) i - 1);
        }
        else if (buf == 0x55)
        {
            Normal_data();
        }

    }
}

