/*
 * Copyright (c) 2006-2021, RT-Thread Development Team
 *
 * SPDX-License-Identifier: Apache-2.0
 *
 * Change Logs:
 * Date           Author       Notes
 * 2024-04-14     lzh28       the first version
 */
#include "USER.h"
#include"stdio.h"
QrData QRdata[5] = { 0 };
PlateData Platedata[10] = { 0 };
uint8_t send_verify(uint8_t *data)
{ // 发送校验  返回计算结果
    return (data[2] + data[3] + data[4] + data[5]) % 256;
}

uint8_t send_verify_pro(uint8_t *data,uint8_t len)
{
    if(data==NULL||len==0)
        return 0;
    int out = 0;
    for(int i = 0;i<len;i++){
        out+=*data++;
    }
    out%=256;
    return out;
}



uint8_t receive_verify(uint8_t *data)
{ // 接收校验  成功返回1否则0   ，数据长度固定
    if ((data[6] == (data[2] + data[3] + data[4] + data[5]) % 256) && data[7] == 0xbb)
        return 1;
    else
        return 0;
}

/**
 * @brief  读取缓冲区数据
 * @param  *data 数据保存至指定的缓冲区
 * @param  len 缓冲区长度
 * @param  tim 超时时间(单位:ms)
 * @retval 失败0，成功返回读取数据的长度
 */
char ReadWifiFofi(uint8_t *data, uint8_t len, rt_int32_t tim)
{
    if (data == RT_NULL)
        return 0;
    rt_err_t res = -RT_ETIMEOUT;                     //FIFO操作返回结果
    ClearWifiFofo();                                 //清空FIFO数据
    int i = 0;
    res = rt_mq_recv(mq, data, 1, tim);      //等待数据返回，最多等待10S
    if (res == RT_EOK)                                    //上位机有数据返回，接收
    {
        rt_thread_delay(30);                                    //延时一会等待安卓数据完全发送到主车
        for (i = 1; i < len && res == RT_EOK; i++)                       //接收数据
        {
            res = rt_mq_recv(mq, &data[i], 1, RT_WAITING_NO);
        }
        return i;
    }
    //上位机无数据返回，退出
    return 0;
}
// 接收校验  成功返回1否则0  ,可以指定数据长度
uint8_t receive_verify_wifi(uint8_t *data, uint8_t length)
{
    unsigned int receive = 0;
    for (int i = 2; i < (length - 2); i++)
    {
        receive += data[i];
    }
    if (data[length - 2] == receive % 256)
        return 1;
    else
        return 0;
}





/**
 * @brief  WIFI数据发送
 * @param  *data 待发送数据的起始地址
 * @param  len 待发数据长度（注意不能大于8个字节）
 * @retval None
 */
static  rt_mutex_t WifiTxSem = NULL;
void WifiWriteByte(uint8_t *data, uint8_t len)
{
    /* 初始化信号量 */
    if (WifiTxSem == NULL)
        WifiTxSem = rt_mutex_create("WifiTxSem", RT_IPC_FLAG_FIFO);

    rt_mutex_take(WifiTxSem, RT_WAITING_FOREVER);   //获取互斥量
    rt_thread_mdelay(100);
    if (len <= 8)
        CanDrv_TxData(data, len, CAN_WIFI_ID);
    else
    {
        for (int i = 0; i < (len / 8) * 8; i += 8)
        {
            CanDrv_TxData(&data[i], 8, CAN_WIFI_ID);
        }
        CanDrv_TxData(&data[len - (len % 8)], (len % 8), CAN_WIFI_ID);
    }
    rt_mutex_release(WifiTxSem);        //返回前必须要释放互斥量
}
/*********************************************************************************
 * 函 数 名 ：  主车向Android终端发送任务请求函数
 * 参    数 ： Pri  -> 主指令
 : Sec  -> 副职令
 * 返 回 值 ：  无
 */
void Send_Android(uint8_t Pri, uint8_t Sec1, uint8_t Sec2, uint8_t Sec3)
{
    uint8_t Principal_Tab[8] = { 0 };
    Principal_Tab[0] = 0x55;
    Principal_Tab[1] = 0x03;
    Principal_Tab[2] = Pri;
    Principal_Tab[3] = Sec1;
    Principal_Tab[4] = Sec2;
    Principal_Tab[5] = Sec3;
    Principal_Tab[6] = send_verify(Principal_Tab);
    Principal_Tab[7] = 0xbb;
    WifiWriteByte(Principal_Tab, 8); // 通过Wifi上传主车数据
}

rt_bool_t Photovoltai_cpanel(void)
{
    uint8_t Wifi_Rx_Buf[8] = { 0 };                                      //清空FIFO数据
    Send_Android(0x11, 0x01, 0x00, 0x00);
    if (ReadWifiFofi(Wifi_Rx_Buf, 8, 10000) == 0)                                    //上位机有数据返回，接收
        return RT_FALSE;                                    //上位机无数据返回，退出
    if ((Wifi_Rx_Buf[0] == 0x55) && receive_verify_wifi(Wifi_Rx_Buf, 8) && (Wifi_Rx_Buf[1] == 0xAA)
            && (Wifi_Rx_Buf[2] == 0x11))
    {
          if(Wifi_Rx_Buf[3]!=0)
              return RT_TRUE;
          else
              return RT_FALSE;
    }
    return RT_FALSE;
}

rt_bool_t esp32_cpanel(void)
{
    uint8_t Wifi_Rx_Buf[8] = { 0 };                                      //清空FIFO数据
    if (ReadWifiFofi(Wifi_Rx_Buf, 8, 10000) == 0)                                    //上位机有数据返回，接收
        return RT_FALSE;                                    //上位机无数据返回，退出
    if ((Wifi_Rx_Buf[0] == 0x55) && receive_verify_wifi(Wifi_Rx_Buf, 8) && (Wifi_Rx_Buf[1] == 0xAA)
            && (Wifi_Rx_Buf[2] == 0x11))
    {
          if(Wifi_Rx_Buf[3]!=0)
              return RT_TRUE;
          else
              return RT_FALSE;
    }
    return RT_FALSE;
}


/*
 *交通灯控制与识别
 *data 选择A\B标志物
 *返回 1红，2绿，3黄
 */
uint8_t Traffic_light_recognition(uint8_t data)
{
    uint8_t Wifi_Rx_Buf[8] = { 0 };                  //WIFI接收缓冲区
    if (data < 'A' || data > 'D')                    //是否越界
        return 0;
    if (mk_trafficlight_to_get_state(data) == RT_FALSE)  //红绿灯进入识别模式
        return 0;
    rt_thread_delay(2000);                                //延时2S
    Send_Android(0x01, 0x00, 0x00, 0x00);                 //请求上位机识别红绿灯

    if (ReadWifiFofi(Wifi_Rx_Buf, 8, 6000) == 0)                                    //上位机有数据返回，接收
        return 0;                                    //上位机无数据返回，退出
    //校验
    if ((Wifi_Rx_Buf[0] == 0x55) && receive_verify(Wifi_Rx_Buf) && (Wifi_Rx_Buf[1] == 0xAA) && (Wifi_Rx_Buf[2] == 0x01))
    {                       //判断结果
        switch (Wifi_Rx_Buf[3])
        {
        case 1:
            printf("红绿灯结果:红色\n");
            mk_trafficlight_to_judge((char) data, 1);
            return 1;
        case 2:
            printf("红绿灯结果:绿色\n");
            mk_trafficlight_to_judge((char) data, 2);
            return 2;
        case 3:
            printf("红绿灯结果:黄色\n");
            mk_trafficlight_to_judge((char) data, 3);
            return 3;
        }
    }
    return 0;
}

/**
 * @brief  识别指定颜色二维码
 * @param  *data 存放二维码数据的指针
 * @param  Color 要识别的颜色2:黄色,3蓝色，4绿色，5黑色，6红色
 * @retval None
 */
rt_bool_t QRCodeSpecifiedColor(char *data, char Color)
{
    uint8_t Wifi_Rx_Buf[100] = { 0 };                  //WIFI接收缓冲区
    Send_Android(0x08, Color, 0x00, 0x00);
    if (ReadWifiFofi(Wifi_Rx_Buf, 100, 10000) == 0)                                    //上位机有数据返回，接收
        return 0;                                    //上位机无数据返回，退出

    if ((Wifi_Rx_Buf[0] == 0x55) && (Wifi_Rx_Buf[1] == 0xAA) && (Wifi_Rx_Buf[2] == 0x08)
            && (Wifi_Rx_Buf[Wifi_Rx_Buf[4] + 7] == 0xbb) && receive_verify_wifi(Wifi_Rx_Buf, Wifi_Rx_Buf[4] + 8))
    {
        if (Wifi_Rx_Buf[4] >= 100 || Wifi_Rx_Buf[4] == 0)
            return 0; // 二维码内容过长，接收不了
        for (int i = 0; i < Wifi_Rx_Buf[4]; i++)
            data[i] = Wifi_Rx_Buf[i + 6]; // 接收二维码
        data[Wifi_Rx_Buf[4]] = '\0';
        return RT_TRUE;
    }
    return RT_FALSE;
}

/**
 * @brief  识别指定颜色二维码
 * @param  *data 存放二维码数据的指针
 * @param  Color 要识别的颜色2:黄色,3蓝色，4绿色，5黑色，6红色
 * @retval None
 */
rt_bool_t camel()
{
    uint8_t Wifi_Rx_Buf[8] = { 0 };                  //WIFI接收缓冲区
    Send_Android(0x12, 0x01, 0x00, 0x00);
    if (ReadWifiFofi(Wifi_Rx_Buf, 8, 10000) == 0)                                    //上位机有数据返回，接收
        return 0;                                    //上位机无数据返回，退出

    if ((Wifi_Rx_Buf[0] == 0x55) && (Wifi_Rx_Buf[1] == 0xAA) && (Wifi_Rx_Buf[2] == 0x12)
            && (Wifi_Rx_Buf[7] == 0xbb) && receive_verify_wifi(Wifi_Rx_Buf, 8))
    {
         if(Wifi_Rx_Buf[3]==1)
             return RT_TRUE;
         else
             return RT_FALSE;
    }
    return RT_FALSE;
}

/**
 * @brief  清空指定QrData类型数据的缓冲区
 * @param  *QRdata 缓冲区地址
 * @param  len 缓冲区长度
 * @retval RT_TRUE成功，RT_FALSE失败
 */
rt_bool_t ClearanceQrBuf(QrData QRdata[], char len)
{
    if (QRdata == NULL || len == 0)
        return RT_FALSE;
    int MembersLength = sizeof(QRdata->Data);
    for (int i = 0; i < len; i++)
    {
        for (int j = 0; j < MembersLength; j++)
            QRdata->Data[i] = 0;
        QRdata->Color = 0;
    }
    return RT_TRUE;
}

/**
 * @brief  从指定QrData类型缓冲区中挑选指定颜色的二维码数据
 * @param  *QRdata 缓冲区地址
 * @param  len 缓冲区长度
 * @param  Color 要挑选的颜色 Yellow，Blue，Green，Black，Red
 * @retval 成功返回数据地址，失败返回NULL
 */

uint8_t *getQrBuf_Color(QrData QRdata[], char len, char *Color)
{
    int indexing = 0;

    if (QRdata == NULL || len == 0 || Color == NULL)
        return NULL;

    if (strcmp(Color, "Yellow") == 0)
        indexing = 2;
    else if (strcmp(Color, "Blue") == 0)
        indexing = 5;
    else if (strcmp(Color, "Green") == 0)
        indexing = 4;
    else if (strcmp(Color, "Black") == 0)
        indexing = 1;
    else if (strcmp(Color, "Red") == 0)
        indexing = 3;

    for (int i = 0; i < len; i++)
    {
        if (QRdata[i].Color == indexing && indexing != 0)
            return QRdata[i].Data;
    }
    return NULL;
}

/**
 * @brief  二维码识别识别画面里面所有的二维码，数据去QRdata数组结构体拿）
 * @param  None
 * @retval 二维码个数
 */
uint8_t QR_code(void)
{

    uint8_t Wifi_Rx_Buf[110] = { 0 };
    unsigned int quantity = 0; // 识别到的二维码数量
    ClearanceQrBuf(QRdata, 5);
    Send_Android(0x08, 0x01, 0x00, 0x00);
    while (1)
    {
        if (ReadWifiFofi(Wifi_Rx_Buf, 110, 10000) == 0)                                    //上位机有数据返回，接收
            return 0;                                    //上位机无数据返回，退出

        if ((Wifi_Rx_Buf[0] == 0x55) && (Wifi_Rx_Buf[1] == 0xAA) && (Wifi_Rx_Buf[2] == 0x08)
                && (Wifi_Rx_Buf[Wifi_Rx_Buf[4] + 7] == 0xbb) && receive_verify_wifi(Wifi_Rx_Buf, Wifi_Rx_Buf[4] + 8))
        {
            if (Wifi_Rx_Buf[4] >= 100)
                return quantity; // 二维码内容过长，接收不了
            for (int i = 0; i < Wifi_Rx_Buf[4]; i++)
                QRdata[quantity].Data[i] = Wifi_Rx_Buf[i + 6]; // 接收二维码
            QRdata[quantity].Data[Wifi_Rx_Buf[4]] = '\0';
            QRdata[quantity].Color = Wifi_Rx_Buf[5];           // 二维码颜色
            quantity++;
            if (quantity == 5 || Wifi_Rx_Buf[3] == 0xff) // 最大接收5个二维码或接收到了最后一个二维码
                return quantity;
        }
        else
            return quantity;
    }

    return 0;

}

/**
 * @brief  识别文字（文字大于100会失败）
 * @param  *data 保存识别到的文字
 * @param  DataLength 缓冲区长度
 * @param  mode 1识别文字，2识别汉字
 * @retval 返回1成功，0失败
 */
uint8_t RecognitionOCR(uint8_t *data, int DataLength, char mode)
{
    uint8_t Wifi_Rx_Buf[110] = { 0 };                                      //清空FIFO数据
    Send_Android(0x09, mode, 0x00, 0x00);
    if (ReadWifiFofi(Wifi_Rx_Buf, 110, 10000) == 0)                                    //上位机有数据返回，接收
        return 0;                                    //上位机无数据返回，退出

    if ((Wifi_Rx_Buf[0] == 0x55) && receive_verify_wifi(Wifi_Rx_Buf, Wifi_Rx_Buf[3] + 8) && (Wifi_Rx_Buf[1] == 0xAA)
            && (Wifi_Rx_Buf[2] == 0x09))
    {
        if (Wifi_Rx_Buf[3] == 0 || Wifi_Rx_Buf[3] > DataLength)
            return 0;
        for (int i = 0, j = 6; i < Wifi_Rx_Buf[3]; i++, j++)
        {
            data[i] = Wifi_Rx_Buf[j];
        }
        data[Wifi_Rx_Buf[3]] = '\n';
        return 1;
    }
    return 0;
}

/**
 * @brief  判断摄像头画面里面包不包含某个字符（具体字符由安卓指定）
 * @retval 返回 1包含某个字符，0不包含
 */
uint8_t RecognitionOCR_Judge_character()
{
    uint8_t Wifi_Rx_Buf[20] = { 0 };                                      //清空FIFO数据
    Send_Android(0x09, 3, 0x00, 0x00);
    if (ReadWifiFofi(Wifi_Rx_Buf, 20, 10000) == 0)                                    //上位机有数据返回，接收
        return 0;                                    //上位机无数据返回，退出
    if ((Wifi_Rx_Buf[0] == 0x55) && receive_verify_wifi(Wifi_Rx_Buf, 8) && (Wifi_Rx_Buf[1] == 0xAA)
            && (Wifi_Rx_Buf[2] == 0x09))
    {
        if (Wifi_Rx_Buf[4] == 0)
            return 0;
        else
            return 1;
    }
    return 0;
}
/**
 * @brief  识别指定样式的车牌
 * @param  *data 保存识别到的车牌
 * @param  Type 数据样式，比如（XXYYYY）
 * @param  mode 1蓝色车牌，2绿色车牌，3渐变蓝色车牌，4黄色车牌
 * @retval 返回1成功，0失败
 */
uint8_t PlateRecognition(uint8_t *data, PlateType Type, char style)
{
    uint8_t Wifi_Rx_Buf[14] = { 0 };                                      //清空FIFO数据
    Send_Android(0x02, style, Type, 0x00);
    if (ReadWifiFofi(Wifi_Rx_Buf, 14, 10000) == 0)                                    //上位机有数据返回，接收
        return 0;                                    //上位机无数据返回，退出
    if ((Wifi_Rx_Buf[0] == 0x55) && receive_verify_wifi(Wifi_Rx_Buf, 14) && (Wifi_Rx_Buf[1] == 0xAA)
            && (Wifi_Rx_Buf[2] == 0x02))
    {

        if (Wifi_Rx_Buf[6] == '0')
            return 0;
        for (int i = 0; i < 6; i++)
            data[i] = Wifi_Rx_Buf[6 + i];
         rt_kprintf("车牌:%c%c%c%c%c%c", data[0], data[1], data[2], data[3], data[4], data[5]);
        return 1;
    }
    return 0;
}
/**
 * @brief  清空指定QrData类型数据的缓冲区
 * @param  *QRdata 缓冲区地址
 * @param  len 缓冲区长度
 * @retval RT_TRUE成功，RT_FALSE失败
 */
rt_bool_t ClearancePlateBuf(PlateData Platedata[], char len)
{
    if (Platedata == NULL || len == 0)
        return RT_FALSE;
    int MembersLength = sizeof(Platedata->Data);
    for (int i = 0; i < len; i++)
    {
        for (int j = 0; j < MembersLength; j++)
            Platedata[i].Data[j] = 0;
        Platedata[i].Color = 0;
    }
    return RT_TRUE;

}

/**
 * @brief  从指定PlateData类型缓冲区中挑选指定颜色的车牌数据
 * @param  *PlateData 缓冲区地址
 * @param  len 缓冲区长度
 * @param  Color 要挑选的颜色 Yellow，Blue，Green，Black，Gradblue
 * @retval 成功返回数据地址，失败返回NULL
 */
uint8_t *GetPlateBuf_Color(PlateData Platedata[], char len, char *Color)
{
    int indexing = 0;

    if (Platedata == NULL || len == 0 || Color == NULL)
        return NULL;

    if (strcmp(Color, "Yellow") == 0)
        indexing = 4;
    else if (strcmp(Color, "Blue") == 0)
        indexing = 1;
    else if (strcmp(Color, "Green") == 0)
        indexing = 3;
    else if (strcmp(Color, "Black") == 0)
        indexing = 2;
    else if (strcmp(Color, "Gradblue") == 0)
        indexing = 5;

    for (int i = 0; i < len; i++)
    {
        if (Platedata[i].Color == indexing && indexing != 0)
            return Platedata[i].Data;
    }
    return NULL;
}


/**
 * @brief  识别所有车牌（数据去Platedata拿）
 * @param  Type 数据样式，比如（XXYYYY）
 * @retval 返回识别成功的车牌个数
 */
uint8_t PlateRecognitionAll(PlateType Type)
{

    int Platelength = 0;
    uint8_t Wifi_Rx_Buf[14] = { 0 };                                      //清空FIFO数据
    ClearancePlateBuf(Platedata,10);
    Send_Android(0x02, 7, Type, 0x00);
    while (1)
    {
        if (ReadWifiFofi(Wifi_Rx_Buf, 14, 10000) == 0)                                    //上位机有数据返回，接收
            return Platelength;                                    //上位机无数据返回，退出
        if ((Wifi_Rx_Buf[0] == 0x55) && receive_verify_wifi(Wifi_Rx_Buf, 14) && (Wifi_Rx_Buf[1] == 0xAA)
                && (Wifi_Rx_Buf[2] == 0x02))
        {

            if (Wifi_Rx_Buf[3] <= 0 || Wifi_Rx_Buf[3] >= 10)
                return Platelength;
            Platelength = Wifi_Rx_Buf[3];
            for (int i = 0; i < 6; i++)
                Platedata[Platelength-1].Data[i] = Wifi_Rx_Buf[6 + i];
            Platedata[Platelength-1].Color =  Wifi_Rx_Buf[4];

        }
    }
    return Platelength;
}

/**
 * @brief  识别车型
 * @param  motorcycle 摩托车
 * @param  bike 自行车
 * @param  sedan 小轿车
 * @param  truck 货车
 * @retval 返回1成功，0失败
 */
uint8_t RecognitionCar(uint8_t *motorcycle, uint8_t *bike, uint8_t *sedan, uint8_t *truck)
{
    uint8_t Wifi_Rx_Buf[8] = { 0 };                                      //清空FIFO数据
    Send_Android(0x03, 0x00, 0x00, 0x00);
    if (ReadWifiFofi(Wifi_Rx_Buf, 8, 10000) == 0)                                    //上位机有数据返回，接收
        return 0;                                    //上位机无数据返回，退出
    if ((Wifi_Rx_Buf[0] == 0x55) && receive_verify_wifi(Wifi_Rx_Buf, 8) && (Wifi_Rx_Buf[1] == 0xAA)
            && (Wifi_Rx_Buf[2] == 0x03))
    {
        *motorcycle = Wifi_Rx_Buf[3] >> 4;
        *bike = Wifi_Rx_Buf[3] & 0x0f;
        *sedan = Wifi_Rx_Buf[4] >> 4;
        *truck = Wifi_Rx_Buf[4] & 0x0f;
        //rt_kprintf("摩托车:%d\r自行车:%d\r小轿车:%d\r货车:%d\r\n", *motorcycle, *bike, *sedan, *truck);
        if (*motorcycle == 0 && *bike == 0 && *sedan == 0 && *truck == 0)
            return 0;
        return 1;
    }
    return 0;
}
/**
 * @brief  识别行人及口罩
 * @param  Pedestrian 行人
 * @param  Mask 口罩
 * @retval 返回1成功，0失败
 */
uint8_t RecognitionPedestrianMask(uint8_t *Pedestrian, uint8_t *Mask)
{
    uint8_t Wifi_Rx_Buf[8] = { 0 };                                      //清空FIFO数据
    Send_Android(0x06, 0x00, 0x00, 0x00);
    if (ReadWifiFofi(Wifi_Rx_Buf, 8, 10000) == 0)                                    //上位机有数据返回，接收
        return 0;                                    //上位机无数据返回，退出
    if ((Wifi_Rx_Buf[0] == 0x55) && receive_verify_wifi(Wifi_Rx_Buf, 8) && (Wifi_Rx_Buf[1] == 0xAA)
            && (Wifi_Rx_Buf[2] == 0x06))
    {
        *Mask = Wifi_Rx_Buf[3];
        *Pedestrian = Wifi_Rx_Buf[4];
        if (*Pedestrian == 0 && *Mask == 0)
            return 0;
        return 1;
    }
    return 0;
}

/**
 * @brief  识别图形，数组行从索引0-6分别代表:红，白，黄，绿，蓝，青，紫 ，黑    数组列从索引0-4分别代表:三角形，圆，五角星，矩形，菱形，梯形
 * @param  GraphData 保存识别结果的指针 必须传入大于等于48字节的空间，否则数据会溢出（后果很严重）
 * @retval 返回1成功，0失败
 */
uint8_t RecognitionGraph(uint8_t GraphData[8][6])
{
    memset(GraphData,0,sizeof(uint8_t)*(8*6));
    uint8_t Wifi_Rx_Buf[32] = { 0 };                                      //清空FIFO数据
    Send_Android(0x07, 0x00, 0x00, 0x00);
    if (ReadWifiFofi(Wifi_Rx_Buf, 32, 10000) == 0)                                    //上位机有数据返回，接收
        return 0;
    if ((Wifi_Rx_Buf[0] == 0x55) && receive_verify_wifi(Wifi_Rx_Buf, 32) && (Wifi_Rx_Buf[1] == 0xAA)
            && (Wifi_Rx_Buf[2] == 0x07))
    {
        for (int i = 0, k = 6; i < 8; i++)
        {
            for (int j = 0; j < 3; j++, k++)
            {
                GraphData[i][j * 2] = Wifi_Rx_Buf[k] >> 4;
                GraphData[i][j * 2 + 1] = Wifi_Rx_Buf[k] & 0x0f;

            }
        }

        if (Wifi_Rx_Buf[3] != 0)
        {
//            rt_kprintf("    三角形   圆     五角星   矩形    菱形    梯形\n");
//            rt_kprintf("红:  %d        %d         %d         %d      %d      %d\n", GraphData[0][0], GraphData[0][1],
//                    GraphData[0][2], GraphData[0][3], GraphData[0][4], GraphData[0][5]);
//            rt_kprintf("白:  %d        %d         %d         %d      %d      %d\n", GraphData[1][0], GraphData[1][1],
//                    GraphData[1][2], GraphData[1][3], GraphData[1][4], GraphData[1][5]);
//            rt_kprintf("黄:  %d        %d         %d         %d      %d      %d\n", GraphData[2][0], GraphData[2][1],
//                    GraphData[2][2], GraphData[2][3], GraphData[2][4], GraphData[2][5]);
//            rt_kprintf("绿:  %d        %d         %d         %d      %d      %d\n", GraphData[3][0], GraphData[3][1],
//                    GraphData[3][2], GraphData[3][3], GraphData[3][4], GraphData[3][5]);
//            rt_kprintf("蓝:  %d        %d         %d         %d      %d      %d\n", GraphData[4][0], GraphData[4][1],
//                    GraphData[4][2], GraphData[4][3], GraphData[4][4], GraphData[4][5]);
//            rt_kprintf("青:  %d        %d         %d         %d      %d      %d\n", GraphData[5][0], GraphData[5][1],
//                    GraphData[5][2], GraphData[5][3], GraphData[5][4], GraphData[5][5]);
//            rt_kprintf("紫:  %d        %d         %d         %d      %d      %d\n", GraphData[6][0], GraphData[6][1],
//                    GraphData[6][2], GraphData[6][3], GraphData[6][4], GraphData[6][5]);
//            rt_kprintf("黑:  %d        %d         %d         %d      %d      %d\n", GraphData[7][0], GraphData[7][1],
//                    GraphData[7][2], GraphData[7][3], GraphData[7][4], GraphData[7][5]);
            return 1;
        }

    }
    return 0;
}

/**
 * @brief  统计GraphData数组中某种图形的数量
 * @param  GraphData 保存识别结果的二维数组
 * @param  shapeIndex 图形的索引 (0-5，分别代表:三角形，圆，五角星，矩形，菱形，梯形)
 * @retval 返回该图形的总数量
 */
uint8_t CountShapeOccurrences(uint8_t GraphData[8][6], uint8_t shapeIndex)
{
    uint8_t count = 0;

    if (shapeIndex >= 6) {
        return 0; // shapeIndex 超过范围，返回0
    }

    for (int i = 0; i < 8; i++) {
        count += GraphData[i][shapeIndex];
    }

    return count;
}

/**
 * @brief  统计GraphData数组中某种颜色的图形数量
 * @param  GraphData 保存识别结果的二维数组
 * @param  colorIndex 颜色的索引 (0-7，分别代表:红，白，黄，绿，蓝，青，紫，黑)
 * @retval 返回该颜色的图形总数
 */
uint8_t CountColorShapes(uint8_t GraphData[8][6], uint8_t colorIndex)
{
    uint8_t count = 0;
    if (colorIndex >= 8) {
        return 0; // colorIndex 超过范围，返回0
    }

    for (int i = 0; i < 6; i++) {
        count += GraphData[colorIndex][i];
    }
    return count;
}

/**
 * @brief  统计GraphData数组中所有图形出现最多的颜色的数量
 * @param  GraphData 保存识别结果的三维数组
 * @param  groupCount 实际需要统计的组数
 * @retval 返回出现最多的颜色的图形数量
 */
uint16_t FindMaxColorOccurrences(uint8_t GraphData[][8][6], uint16_t groupCount)
{
    uint16_t colorCount[8] = {0}; // 用于存储每种颜色的总数量
    uint16_t maxCount = 0;

    // 遍历groupCount组数据，统计每种颜色的图形数量
    for (int group = 0; group < groupCount; group++)
    {
        for (int color = 0; color < 8; color++)
        {
            for (int shape = 0; shape < 6; shape++)
            {
                colorCount[color] += GraphData[group][color][shape];
            }
        }
    }

    // 找出出现最多的颜色
    for (int color = 0; color < 8; color++)
    {
        if (colorCount[color] > maxCount)
        {
            maxCount = colorCount[color];
        }
    }

    return maxCount; // 返回出现最多颜色的图形数量
}



/**
 * @brief  摄像头预设位调用
 * @param  data 行人1-5（预设位），6 （摄像头复位）
 * @retval None
 */
void camera(char data)
{
    switch (data)
    {
    case 1:
        Send_Android(0x05, 0x01, 0x00, 0x00);
        break;
    case 2:
        Send_Android(0x05, 0x02, 0x00, 0x00);
        break;
    case 3:
        Send_Android(0x05, 0x03, 0x00, 0x00);
        break;
    case 4:
        Send_Android(0x05, 0x04, 0x00, 0x00);
        break;
    case 5:
        Send_Android(0x05, 0x05, 0x00, 0x00);
        break;
    case 6:
        Send_Android(0x05, 0x06, 0x00, 0x00);
        break;
    }
}
// 识别交通标志(只能识别一个交通标志)
// 返回1成功，0失败
// 输入 结果数据指针
// 1：直行 2:禁止直行,3:向左转弯  ,4:最高限速,5:许掉头,6:禁止通行,7:向右转弯,8:禁止掉头，9:禁止直行，10，禁止右转 ，11最低限速
uint8_t RecognitionTrafficSign(uint8_t *data)
{
    uint8_t dataBUF[40] = { 0 };
    uint8_t Wifi_Rx_Buf[30] = { 0 };                                      //清空FIFO数据
    Send_Android(0x04, 0x00, 0x00, 0x00);
    if (ReadWifiFofi(Wifi_Rx_Buf, 30, 10000) == 0)                                    //上位机有数据返回，接收
        return 0;
    if ((Wifi_Rx_Buf[0] == 0x55) && receive_verify_wifi(Wifi_Rx_Buf, Wifi_Rx_Buf[3] + 8) && (Wifi_Rx_Buf[1] == 0xAA)
            && (Wifi_Rx_Buf[2] == 0x04))
    {
        if (Wifi_Rx_Buf[3] == 0 || Wifi_Rx_Buf[3] > 20)
            return 0;
        for (int i = 0; i < Wifi_Rx_Buf[3]; i++)
        {
            dataBUF[i * 2] = Wifi_Rx_Buf[6 + i] & 0x0f;
            dataBUF[i * 2 + 1] = (Wifi_Rx_Buf[6 + i] & 0xf0) >> 4;
        }
        for (int i = 0; i < 11; i++)
            if (dataBUF[i] > 0)
                *data = i + 1;
        if (*data > 0)
            return 1;
        return 0;
    }
    return 0;
}

// 识别交通标志
// 返回1成功，0失败
// 输入 结果数据指针必须大于等于11
/**
 *data[0]:直行                              data[5]:禁止通行
 *data[1]:禁止直行                       data[6]:向右转弯
 *data[2]:向左转弯                       data[7]:禁止掉头
 *data[3]:最高限速                      data[8]:禁止左转
 *data[4]:允许掉头                        data[9]:禁止右转
 *data[10]:最低限速
 */
uint8_t RecognitionTrafficSign_full(uint8_t *data)
{
    uint8_t dataBUF[20] = { 0 };
    uint8_t Wifi_Rx_Buf[30] = { 0 };                                      //清空FIFO数据
    Send_Android(0x04, 0x00, 0x00, 0x00);
    if (ReadWifiFofi(Wifi_Rx_Buf, 30, 10000) == 0)                                    //上位机有数据返回，接收
        return 0;
    if ((Wifi_Rx_Buf[0] == 0x55) && receive_verify_wifi(Wifi_Rx_Buf, Wifi_Rx_Buf[3] + 8) && (Wifi_Rx_Buf[1] == 0xAA)
            && (Wifi_Rx_Buf[2] == 0x04))
    {
        if (Wifi_Rx_Buf[3] == 0 || Wifi_Rx_Buf[3] > 20)
            return 0;
        for (int i = 0; i < Wifi_Rx_Buf[3]; i++)
        {
            dataBUF[i * 2] = Wifi_Rx_Buf[6 + i] & 0x0f;
            dataBUF[i * 2 + 1] = (Wifi_Rx_Buf[6 + i] & 0xf0) >> 4;
        }
        for (int i = 0; i < 11; i++)
            data[i] = dataBUF[i];
        return 1;
    }
    return 0;
}


unsigned char UsartPrintfBuf[200];
void WIFI_printf(char *fmt,...)//用法与printf一样
{
    va_list ap;
    unsigned char *pStr = &UsartPrintfBuf[6];
    va_start(ap, fmt);
    int len = vsnprintf((char *)pStr, sizeof(UsartPrintfBuf)-8, fmt, ap)+1;                         //格式化
    va_end(ap);
    UsartPrintfBuf[0] = 0x55;
    UsartPrintfBuf[1] = 0x04;
    UsartPrintfBuf[2] = len;
    UsartPrintfBuf[3] = 0x00;
    UsartPrintfBuf[4] = 0x00;
    UsartPrintfBuf[5] = 0x00;
    *(pStr+len) = send_verify_pro((unsigned char *)&UsartPrintfBuf[2],len+4);
    *(pStr+len+1) = 0xbb;
    WifiWriteByte((unsigned char *)UsartPrintfBuf,len+8);
}
