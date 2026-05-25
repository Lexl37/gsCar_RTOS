/*
 * Copyright (c) 2006-2021, RT-Thread Development Team
 *
 * SPDX-License-Identifier: Apache-2.0
 *
 * Change Logs:
 * Date           Author       Notes
 * 2024-04-14     lzh28       the first version
 */
#ifndef APPLICATIONS_CARRECOGNITION_H_
#define APPLICATIONS_CARRECOGNITION_H_
rt_bool_t Photovoltai_cpanel(void);
uint8_t Photovoltai(uint8_t res,uint8_t rou);
void WIFI_printf(char *fmt,...);
void camera(char data); //摄像头预设位调用
uint8_t send_verify(uint8_t *data);
void WifiWriteByte(uint8_t *data, uint8_t len);
rt_bool_t camel();
rt_bool_t esp32_cpanel(void);
//**************************** 1.二维码识别 ***************************************************
/*
 Data  二维码数据
 Color 二维码颜色 1 黑 ，2 黄 ，3 红 ，4 绿 ，5 蓝，0 不确定颜色
 */
typedef struct _QrData
{
    uint8_t Data[100];
    uint8_t Color;
} QrData;
extern QrData QRdata[5];
//识别指定颜色二维码
rt_bool_t QRCodeSpecifiedColor(char *data, char Color);
//识别全部二维码（建议配合getQrBuf_Color使用）
uint8_t QR_code(void);
//从指定QrData类型缓冲区中挑选指定颜色的二维码数据
uint8_t *getQrBuf_Color(QrData QRdata[],char len,char *Color);
#define QRCodeYellow(data) QRCodeSpecifiedColor(data,2)    //识别黄色二维码
#define QRCodeBlue(data) QRCodeSpecifiedColor(data,3)      //识别蓝色二维码
#define QRCodeGreen(data) QRCodeSpecifiedColor(data,4)     //识别绿色二维码
#define QRCodeBlack(data) QRCodeSpecifiedColor(data,5)     //识别黑色二维码
#define QRCodeRed(data) QRCodeSpecifiedColor(data,6)       //识别红色二维码
//**************************** 2.交通灯识别 ***************************************************
uint8_t Traffic_light_recognition(uint8_t data);
//**************************** 3.车牌识别 ***************************************************
typedef enum _PlateType
{
    NULL_, XYYYYY, // 1
    XXYYYY, // 2
} PlateType;

typedef struct _PlateData
{
    uint8_t Data[7];
    uint8_t Color;
} PlateData;
extern PlateData Platedata[10];
uint8_t PlateRecognitionAll(PlateType Type); //识别所有车牌（数据去Platedata拿），建议配合GetPlateBuf_Color使用
//从指定PlateData类型缓冲区中挑选指定颜色的车牌数据
uint8_t *GetPlateBuf_Color(PlateData Platedata[], char len, char *Color);
uint8_t PlateRecognition(uint8_t *data, PlateType Type, char style);       //识别指定样式的车牌
#define PlateRecognition_blue(data,Type) PlateRecognition(data,Type,1)    //识别蓝色车牌
#define PlateRecognition_Green(data,Type) PlateRecognition(data,Type,2)    //识别绿色车牌
#define PlateRecognition_GradBlue(data,Type) PlateRecognition(data,Type,3)    //识别渐变蓝色车牌
#define PlateRecognition_yellow(data,Type) PlateRecognition(data,Type,4)    //识别黄色车牌
#define PlateRecognition_black(data,Type) PlateRecognition(data,Type,6)    //识别黑色车牌
#define PlateRecognition_Random(data,Type) PlateRecognition(data,Type,5)    //随机返回一张车牌，适用于只要识别一张车牌，但是不知道车牌样式
//**************************** 4.车型识别 ***************************************************
uint8_t RecognitionCar(uint8_t *motorcycle, uint8_t *bike, uint8_t *sedan, uint8_t *truck); // 车型识别
//**************************** 5.图形识别 ***************************************************
uint8_t RecognitionGraph(uint8_t GraphData[8][6]); // 识别图形及颜色
uint8_t CountShapeOccurrences(uint8_t GraphData[8][6], uint8_t shapeIndex); //统计GraphData数组中某种图形的数量
uint8_t CountColorShapes(uint8_t GraphData[8][6], uint8_t colorIndex); //统计GraphData数组中某种颜色的图形数量
uint16_t FindMaxColorOccurrences(uint8_t GraphData[][8][6], uint16_t groupCount); //统计GraphData数组中所有图形出现最多的颜色的数量
//**************************** 6.行人及口罩识别 ***************************************************
uint8_t RecognitionPedestrianMask(uint8_t *Pedestrian, uint8_t *Mask); // 识别行人及口罩
//**************************** 7.文字识别 ***************************************************
uint8_t RecognitionOCR(uint8_t *data, int DataLength, char mode);
#define RecognitionTypeface(data,len) RecognitionOCR(data,len,1)   //识别文字
#define RecognitionHanzi(data,len) RecognitionOCR(data,len,2)      //识别汉字
uint8_t RecognitionOCR_Judge_character(); //判断摄像头画面里面包不包含某个字符（具体字符由安卓指定）
//**************************** 8.交通标志识别 ***************************************************
uint8_t RecognitionTrafficSign_full(uint8_t *data);
uint8_t RecognitionTrafficSign(uint8_t *data);
#endif /* APPLICATIONS_CARRECOGNITION_H_ */
