# 智能小车USER.c 完整代码流程详解

## 目录
1. [全局变量定义与功能](#1-全局变量定义与功能)
2. [主程序main()流程](#2-主程序main流程)
3. [主任务线程thread_usrt_entry](#3-主任务线程thread_usrt_entry)
4. [任务状态机tick函数](#4-任务状态机tick函数)
5. [运动控制函数car_operator](#5-运动控制函数car_operator)
6. [完整任务流程图](#6-完整任务流程图)
7. [关键函数功能详解](#7-关键函数功能详解)
8. [任务状态流转分析](#8-任务状态流转分析)

---

## 1. 全局变量定义与功能

### 1.1 传感器与识别数据

```c
/* ==================== 传感器数据变量 ==================== */

int dis = 0;                      // 超声波测距距离值 (单位:cm)
uint8_t AoutTick = 0;            // 【核心】任务状态标记,控制任务流程执行
                                   // 0=等待指令, 1=完整任务, 2=太阳能板检测, 3=模式3, 4=模式2
uint8_t Plate[7] = {0};          // 车牌识别结果数组(存储6位车牌+结束符)
uint8_t f_weather = 0;           // 公交站天气数据
uint8_t f_temp = 0;             // 公交站温度数据

/* ==================== 车辆识别结果 ==================== */
int t = 0;                       // 临时变量
int r = 0;                       // 循迹定位
int h = 0;                       // 高度/距离相关
uint8_t motorcycle = 0, bike = 0, sedan = 0, truck = 0;  // 车辆识别结果

/* ==================== 图像识别相关 ==================== */
static uint8_t Graph = 0;        // 识别到的图形数量计数器
uint8_t pedestrian = 0, mack = 0; // 行人/口罩识别结果
uint8_t GraphData[5][8][6] = { 0 }; // 图形识别数据存储(5组,每组8x6矩阵)

/* ==================== 统计结果 ==================== */
char A = 0, B = 0, C = 0, D = 0, XX = 0;  // 图形颜色统计结果

/* ==================== 任务流程控制 ==================== */
static int  g_current_step    = 0;         // 当前任务步骤
static bool g_has_data_for_step= false;   // 是否已收到当前步骤数据
static int  g_temp_diff       = 0;        // 存储计算的距离差(步骤间差值计算)

/* ==================== WiFi通信数据 ==================== */
static uint8_t wifi_data[8] = { 0x55, 0x05, 0x00, 0x00, 0x00, 0x00, 0x00, 0xBB };

/* ==================== 标志位 ==================== */
rt_tick_t TICK_TIM;                 // 定时器变量(用于超时检测)
PlateType Type = NULL_;             // 车牌类型枚举
static char ESC = 0;              // 识别完成标志位(位域:bit0=车牌,bit1=车辆,bit2=图形,bit3=行人)
int Garage_level = 0;            // 车库层级(1-4)
int Inf_init = 0, Inf = 0;       // 红外初始化位置/红外检测结果
uint8_t SpecialTerrainFlag = 0; // 特殊地形标志位
uint8_t Camel = 0;              // 骆驼(某种检测标志)
uint8_t flag = 0;              // 通用标志位
```

### 1.2 变量功能速查表

| 变量名 | 类型 | 功能 | 备注 |
|--------|------|------|------|
| `AoutTick` | uint8_t | **任务状态控制核心变量** | 根据值执行不同任务 |
| `Plate[7]` | uint8_t[] | 存储识别到的车牌 | 6位字符+结束符 |
| `ESC` | char | 识别完成标志位 | bit位控制各识别任务 |
| `g_temp_diff` | int | 温度差数据 | 从WiFi接收 |
| `TICK_TIM` | rt_tick_t | 超时定时器 | 用于识别超时控制 |
| `dis` | int | 超声波距离 | 厘米单位 |

---

## 2. 主程序main()流程

### 2.1 代码结构

```c
/*
 * main.c - 系统入口
 * 功能: 初始化所有硬件模块,创建并启动RT-Thread任务线程
 */

#include "USER.h"
#include "Apath.h"

// 定义线程句柄
static rt_thread_t thread_ptr = RT_NULL;    // 主任务线程句柄
static rt_thread_t thread1_ptr = RT_NULL; // 摄像头数据处理线程句柄

int main(void)
{
    /* ==================== 第一阶段: 硬件外设初始化 ==================== */
    // 按键、LED、蜂鸣器 - 控制GPIO输出
    Cba_Init();
    
    // CAN通信/ZigBee/WiFi通信 - 建立无线通信链路
    correspond_init();
    
    // 红外通信 - 用于报警台解锁
    Infrared_Init();
    
    // 车灯初始化
    tba_init();
    
    // RFID读卡器 - 读取赛道标签
    Readcard_daivce_Init();
    
    // 电机复位 - 初始化电机驱动
    MotrReset();
    
    /* ==================== 第二阶段: 创建线程 ==================== */
    
    /*
     * 线程1: thread_usrt_entry
     * - 栈大小: 1024 * 20 = 20KB
     * - 优先级: 11 (数值越小优先级越高)
     * - 时间片: 10
     * 功能: 主任务处理,控制小车运动和任务流程
     */
    thread_ptr = rt_thread_create("thread1", 
                               thread_usrt_entry,    // 线程入口函数
                               RT_NULL,              // 传递给线程的参数
                               1024 * 20,           // 栈大小(20KB)
                               11,                  // 优先级
                               10);                 // 时间片
    
    /*
     * 线程2: uart_thread_entry (MV1268D摄像头线程)
     * - 栈大小: 10KB
     * - 优先级: 11
     * 功能: 处理串口摄像头的图像数据
     */
    thread1_ptr = rt_thread_create("MV1268D", 
                               uart_thread_entry, 
                               RT_NULL, 
                               1024 * 10, 
                               11, 
                               10);
    
    /* ==================== 第三阶段: 启动线程 ==================== */
    if (thread_ptr != RT_NULL)
    {
        rt_thread_startup(thread1_ptr);  // 先启动摄像头线程
        rt_thread_startup(thread_ptr);   // 再启动主任务线程
    }
    else
    {
        // 线程创建失败,蜂鸣器报警
        while (1)
            BEEP_bibi();
    }
    
    return RT_EOK;
}
```

### 2.2 初始化流程图

```
┌─────────────────────────────────────────────────────────────┐
│                      main() 开始                             │
└─────────────────────────────────────────────────────────────┘
                              │
                              ▼
┌─────────────────────────────────────────────────────────────┐
│    硬件初始化 (6个设备)                                  │
│  1. Cba_Init()         - GPIO/按键/LED/蜂鸣器              │
│  2. correspond_init() - CAN/ZigBee/WiFi通信            │
│  3. Infrared_Init()   - 红外遥控                      │
│  4. tba_init()        - 车灯                           │
│  5. Readcard_daivce_Init() - RFID读卡器               │
│  6. MotrReset()      - 电机复位                        │
└─────────────────────────────────────────────────────────────┘
                              │
                              ▼
┌─────────────────────────────────────────────────────────────┐
│    创建线程 (2个线程)                                   │
│  1. thread1 (20KB, Prio=11) - 主任务处理线程          │
│  2. MV1268D (10KB, Prio=11) - 摄像头数据处理        │
└─────────────────────────────────────────────────────────────┘
                              │
                              ▼
┌─────────────────────────────────────────────────────────────┐
│    启动线程                                           │
└─────────────────────────────────────────────────────────────┘
                              │
                              ▼
┌─────────────────────────────────────────────────────────────┐
│    进入 thread_usrt_entry 主循环                        │
└─────────────────────────────────────────────────────────────┘
```

---

## 3. 主任务线程thread_usrt_entry

### 3.1 代码结构

```c
/*
 * thread_usrt_entry - 主任务线程函数
 * 功能: 
 *   1. 根据AoutTick状态执行不同任务
 *   2. 周期性检查摄像头数据并上报WiFi
 *   3. 处理WiFi接收指令
 *   4. LED状态指示
 */

void thread_usrt_entry(void* parameter)
{
    unsigned int start_time = rt_tick_get();  // 获取系统滴答作为基准时间
    
    while (1)  // 无限循环,保持线程运行
    {
        /* ==================== 任务状态机 ==================== */
        switch (AoutTick)
        {
            /*-------------------- 状态0: 初始状态 --------------------*/
            case 0:
                // 等待WiFi发送指令改变AoutTick值
                break;
            
            /*-------------------- 状态2: 太阳能板检测模式 --------------------*/
            case 2:
                // 防止重复执行,使用flag标志位
                if(flag == 0)
                {
                    flag = 1;
                    
                    // 步骤1: 启动摄像头识别模式2
                    camera(2);
                    
                    // 步骤2: 前进1000单位距离(循迹)
                    car_operator(go, 0, 0, 1000);
                    rt_thread_mdelay(3000);
                    
                    // 步骤3: 检测太阳能板
                    if (Photovoltai_cpanel() == RT_TRUE)  // 如果检测到太阳能板
                    {
                        // 设置光伏板模式1(某种特定模式)
                        set_Photovoltaic_panel_mode(1, 1);
                        
                        // 设置超时定时器(10秒)
                        TICK_TIM = rt_tick_get() + 10000;
                        rt_thread_mdelay(8000);
                        
                        // 等待检测完成或超时
                        while (TICK_TIM > rt_tick_get())
                        {
                            rt_thread_mdelay(100);
                            if (mv1268Data.ID[1] == 0)  // 摄像头数据ID为0表示完成
                                break;
                        }
                    }
                    
                    /* ==================== 等待WiFi发送温度差数据 ==================== */
                    // 通过WiFi接收温度差数据
                    g_current_step = 1;           // 设置当前步骤为1
                    g_has_data_for_step = false;  // 重��数��接收标志
                    
                    // 循环等待20次,每次延时1秒,共等待20秒
                    for(int i = 0; i < 20; i++)
                    {
                        rt_kprintf("第%d次等待\n", i);
                        if(g_has_data_for_step)  // 收到数据
                        {
                            rt_kprintf("成功得到数据%d\n", g_temp_diff);
                            break;
                        }
                        rt_thread_mdelay(1000);
                    }
                    
                    // 处理距离差数据
                    data[18] = (g_temp_diff / 10) + '0';  // 十位
                    data[19] = (g_temp_diff % 10) + '0';  // 个位
                    data[20] = '\0';  // 字符串结束符
                    
                    rt_thread_mdelay(8000);  // 延时8秒
                    
                    // 根据温差决定下一步动作
                    if(g_temp_diff >= 10)  // 温差大于等于10度
                    {
                        ATK_MV1268D_TxT_Check(0, 1);  // 文本检测
                        BEEP_bibi();        // 蜂鸣器报警
                        rt_thread_mdelay(100);
                        ATK_MV1268D_TxT_Check(0, 1);
                        LED1_ON();         // LED1点亮
                    }
                    else {
                        rt_thread_mdelay(1000);
                    }
                    
                    rt_thread_mdelay(10000);  // 延时10秒
                    
                    // 前进800距离
                    car_operator(go, 0, 0, 800);
                    rt_thread_mdelay(5000);
                    
                    /* ==================== 检测光伏板模式2 ==================== */
                    if (Photovoltai_cpanel() == RT_TRUE)
                    {
                        set_Photovoltaic_panel_mode(2, 1);
                        TICK_TIM = rt_tick_get() + 15000;
                        rt_thread_mdelay(10000);
                        while (TICK_TIM > rt_tick_get())
                        {
                            rt_thread_mdelay(100);
                            if (mv1268Data.ID[1] == 0)
                                break;
                        }
                    }
                    
                    // 继续前进800距离
                    car_operator(go, 0, 0, 800);
                }
                
                /* ==================== 循环检测ESP32面板 ==================== */
                while(1)
                {
                    if(esp32_cpanel() == RT_TRUE)  // 检测ESP32面板
                    {
                        rt_thread_mdelay(2000);
                        set_Photovoltaic_panel_mode(3, 1);  // 设置模式3
                    }
                }
            
            /*-------------------- 状态3: 光伏板模式3 --------------------*/
            case 3:
                set_Photovoltaic_panel_mode(3, 1);
                break;
            
            /*-------------------- 状态4: 光伏板模式2 --------------------*/
            case 4:
                set_Photovoltaic_panel_mode(2, 1);
                break;
        }
        
        /* ==================== 摄像头数据监控与上报 ==================== */
        rt_thread_mdelay(100);  // 延时100ms,降低CPU占用
        
        // 每秒(1000ms)检查一次摄像头数据
        if (rt_tick_get() - start_time > 1000)
        {
            start_time = rt_tick_get();  // 重置基准时间
            
            // 遍历4个摄像头ID
            for (int i = 1; i <= 4; i++)
            {
                // 检查摄像头数据是否有效(存在且未超时)
                if (mv1268Data.TimID[i - 1] != 0 && 
                    mv1268Data.TimID[i - 1] + 1000 > rt_tick_get())
                {
                    // 填充WiFi上报数据帧
                    wifi_data[2] = i;                                      // 摄像头ID
                    wifi_data[3] = 1;                                      // 标志位
                    wifi_data[4] = mv1268Data.ID[i - 1] == 1 ? 1 : 0;     // 类型1
                    wifi_data[5] = mv1268Data.ID[i - 1] == 2 ? 1 : 0;     // 类型2
                    mv1268Data.TimID[i - 1] = 0;                           // 清零
                    wifi_data[6] = send_verify(wifi_data);                 // 计算校验和
                    
                    // 通过WiFi发送数据
                    WifiWriteByte(wifi_data, 8);
                }
            }
        }
        
        /* ==================== 指示灯和WiFi数据处理 ==================== */
        LED4_NOT();        // LED4取反(闪烁指示运行状态)
        Can_WifiRx_Check();  // 检查并处理WiFi接收数据
    }
}
```

---

## 4. 任务状态机tick函数

### 4.1 tick()函数 - 完整竞赛任务流程

```c
/*
 * tick函数 - 任务状态处理函数
 * 说明: case 1的任务执行函数,包含完整的竞赛任务流程
 *      需要在主线程中通过AoutTick=1触发执行
 */

void tick(void)
{
    switch (AoutTick)
    {
        /* ==================== 任务1: 完整的竞赛任务流程 ==================== */
        case 1:
            // 1. 开启计时器显示
            mk_display_to_mode_timer(1);
            
            // 2. 循迹+直行到第一个点
            // 参数说明: 速度40, 循迹脉冲700
            Car_Track_RFID(40, 700);    
            // 前进一段距离
            Car_Go_RFID(40, 210);       
            
            // 3. 右转45度
            car_operator(hf_right, 0, 0, 0);
            
            // 4. 延时15秒(等待处理)
            rt_thread_mdelay(15 * 1000);
            
            // 5. 检测骆驼,播放语音
            if(Photovoltai_cpanel() == Camel){
                YY1_Play_Zigbee("前��非��方向路");
            } else {
                YY1_Play_Zigbee("前方非同方向路");
            }
            
            // 6. 左转两次(90度)
            car_operator(hf_left, 0, 0, 0);
            car_operator(hf_left, 0, 0, 0);
            
            // 7. 修改报警台密码
            mk_alarm_to_modify(0x01, 0x02, 0x03, 0x04, 0x05, 0x06);
            
            // 8. 右转45度
            car_operator(hf_right, 0, 0, 0);
            
            // 9. 循迹2000脉冲,速度1
            car_operator(no, 1, 2000, 0);
            
            // 10. 前进一段距离
            car_operator(go, 0, 0, 700);
            
            // 11. 循迹+直行
            car_operator(no, 1, 2000, 250);
            
            /* ==================== 启动摄像头识别任务 ==================== */
            // 设置超时时间80秒
            TICK_TIM = rt_tick_get() + 80000;
            // 启动摄像头模式1
            camera(1);                          
            // 显示图像
            mk_multinfodisplay_to_image_mode('A', 2);  
            rt_thread_mdelay(3000);            
            
            // 循环识别:车牌/车辆/图形/行人
            while (TICK_TIM > rt_tick_get())
            {
                // ----- 识别车牌 -----
                if (Plate[0] == 0 && Plate[1] == 0)
                {
                    if (PlateRecognition_blue(Plate, Type) == 1)
                    {
                        rt_kprintf("车牌:%s\n", Plate);
                        ESC |= 0x01;  // 设置标志位
                    }
                }
                
                // ----- 识别车辆类型 -----
                if (motorcycle == 0 && bike == 0 && sedan == 0 && truck == 0)
                {
                    if (RecognitionCar(&motorcycle, &bike, &sedan, &truck) == 1)
                    {
                        rt_kprintf("摩托:%d,自行车:%d,小轿车:%d,卡车:%d\n", 
                                   motorcycle, bike, sedan, truck);
                        ESC |= 0x02;
                    }
                }
                
                // ----- 识别图形(OCR) -----
                if ((ESC & 0x04) == 0 && RecognitionOCR_Judge_character() == 1)
                {
                    if (RecognitionGraph(GraphData[Graph]) == 1)
                    {
                        ESC |= 0x04;
                        Graph++;
                    }
                }
                
                // ----- 识别行人和口罩 -----
                if (pedestrian == 0 && mack == 0)
                {
                    if (RecognitionPedestrianMask(&pedestrian, &mack) == 1)
                    {
                        pedestrian = pedestrian + mack;
                        rt_kprintf("行人%d\n", pedestrian);
                        ESC |= 0x08;
                    }
                }
                
                // 所有识别完成则退出
                if (ESC == 0x0f)
                    break;
                
                mk_multinfodisplay_to_image_mode('A', 2);
                rt_thread_mdelay(3000);
            }
            
            /* ==================== 统计数据处理 ==================== */
            // 统计图形数据(颜色累加)
            for (int i = 0; i < Graph; i++)
            {
                A += GraphData[i][0][3];
                B += GraphData[i][4][1];
                C += GraphData[i][3][4];
                D += GraphData[i][2][0];
            }
            
            // 找出出现最多的颜色
            XX = FindMaxColorOccurrences(GraphData, Graph);
            rt_kprintf("A:%d,B:%d,C:%d,D:%d,XX:%d\n", A, B, C, D, XX);
            
            // 显示最终结果(HEX格式)
            mk_multinfodisplay_to_mode_hex('A', A << 20 | B << 16 | C << 12 | D << 8 | to_hex_code(XX));
            
            /* ==================== 动作执行 ==================== */
            // 右转 x2
            car_operator(right_MP, 0, 0, 0);
            car_operator(right_MP, 0, 0, 0);
            // 左转45度
            car_operator(hf_left, 0, 0, 0);
            
            // 显示识别到的车辆类型
            if (motorcycle != 0)
                ltxs_zdy((uint8_t *)"摩托车", 6);
            else if (bike != 0)
                ltxs_zdy((uint8_t *)"自行车", 6);
            else if (sedan != 0)
                ltxs_zdy((uint8_t *)"小轿车", 6);
            else if (truck != 0)
                ltxs_zdy((uint8_t *)"卡车", 4);
            else
                ltxs_zdy((uint8_t *)"自行车", 6);
            
            rt_thread_mdelay(4000);
            car_operator(hf_right, 0, 0, 0);
            car_operator(right_MP, 0, 0, 0);
            
            /* ==================== 道闸显示车牌 ==================== */
            // 显示车牌(ASCII格式)
            mk_gate_to_license_plate_string((char *)Plate);
            // 语音播报
            YY1_Play_Zigbee("请前方车辆驶离");
            
            // 继续前进
            car_operator(no, 1, 2000, 0);
            car_operator(go, 0, 0, 250);
            
            // 右转90度
            car_operator(right_MP, 0, 0, 0);
            rt_thread_mdelay(4000);
            
            /* ==================== 路灯检测 ==================== */
            // 读取光照传感器
            Inf_init = Light_Inf(Inf);
            // 根据环境选择播放语音
            if(Inf == 4)
                BKRC_Voice_broadcast(3);  // 播放语音1
            else
                BKRC_Voice_broadcast(4);  // 播放语音2
            
            // 启动摄像头模式2
            camera(2);
            // 左转90度 x2
            car_operator(left_MP, 0, 0, 0);
            car_operator(left_MP, 0, 0, 0);
            
            // 循迹一小段
            car_operator(no, 1, 500, 0);
            rt_thread_mdelay(3000);
            
            /* ==================== 光伏板检测 - 模式1 ==================== */
            if (Photovoltai_cpanel() == RT_TRUE)
            {
                // 设置光伏板模式1
                set_Photovoltaic_panel_mode(1, 1);
                // 设置35秒超时
                TICK_TIM = rt_tick_get() + 35000;
                rt_thread_mdelay(30000);
                while (TICK_TIM > rt_tick_get())
                {
                    rt_thread_mdelay(100);
                    if (mv1268Data.ID[1] == 0)
                        break;
                }
            }
            
            rt_thread_mdelay(3000);
            car_operator(no, 1, 2000, 250);
            car_operator(no, 1, 700, 0);
            
            rt_thread_mdelay(3000);
            
            /* ==================== 光伏板检测 - 模式2 ==================== */
            if (Photovoltai_cpanel() == RT_TRUE)
            {
                set_Photovoltaic_panel_mode(2, 1);
                TICK_TIM = rt_tick_get() + 35000;
                rt_thread_mdelay(30000);
                while (TICK_TIM > rt_tick_get())
                {
                    rt_thread_mdelay(100);
                    if (mv1268Data.ID[1] == 0)
                        break;
                }
            }
            
            rt_thread_mdelay(3000);
            // 切换摄像头模式3
            camera(3);
            car_operator(no, 1, 2000, 0);
            
            /* ==================== 超声波测距与显示 ==================== */
            // 测距 + 修正值25cm
            dis = ranging_more() + 25;
            h = dis / 100;
            // 数码管显示距离
            mk_display_to_mode_distance(dis);
            // 语音播报
            YY1_Play_Zigbee("请前方车辆保持车距");
            rt_thread_mdelay(2000);
            
            /* ==================== 循迹到下一个站点 ==================== */
            car_operator(go, 0, 0, 250);
            car_operator(left_MP, 0, 0, 0);
            // 循迹
            Car_Track_RFID(40, 2000);
            // 前进
            Car_Go_RFID(40, 250);
            rt_thread_mdelay(3000);
            
            /* ==================== 交通灯识别 ==================== */
            Traffic_light_recognition('A');
            car_operator(no, 1, 2000, 250);
            car_operator(left_MP, 0, 0, 0);
            
            // 摄像头模式2
            camera(2);
            rt_thread_mdelay(3000);
            
            /* ==================== 光伏板检测 - 模式3 ==================== */
            if (Photovoltai_cpanel() == RT_TRUE)
            {
                set_Photovoltaic_panel_mode(3, 1);
                rt_thread_mdelay(100);
                set_Photovoltaic_panel_mode(3, 1);
                TICK_TIM = rt_tick_get() + 35000;
                rt_thread_mdelay(30000);
                while (TICK_TIM > rt_tick_get())
                {
                    rt_thread_mdelay(100);
                    if (mv1268Data.ID[1] == 0)
                        break;
                }
            }
            
            rt_thread_mdelay(3000);
            car_operator(no, 1, 2000, 250);
            car_operator(left_MP, 0, 0, 0);
            car_operator(no, 0, 0, 300);
            // 后退
            car_operator(back, 0, 0, 800);
            // 关闭计时器
            mk_display_to_mode_timer(0);
            
            // 任务完成,切换到下一个状态
            AoutTick++;
            break;
            
        /* ==================== 状态2-15: 预留状态 ==================== */
        case 2:
        case 3:
        case 4:
        case 5:
        case 6:
        case 8:
        case 9:
        case 10:
        case 11:
        case 12:
        case 13:
        case 14:
        case 15:
            AoutTick++;
            break;
    }
}
```

---

## 5. 运动控制函数car_operator

### 5.1 函数定义(Car_drive.h)

```c
/* 运动操作枚举类型 */
enum operator{
    left = 1,      // 左转
    left_MP,        // 左转90度(通过路口)
    right,          // 右转
    right_MP,       // 右转90度(通过路口)
    back,          // 后退
    hf_left,        // 左转45度(半转)
    hf_right,       // 右转45度(半转)
    go,            // 前进
    no             // 停止
};

/*
 * car_operator - 小车综合操作函数
 * 参数:
 *   k_turnX - 操作类型(枚举)
 *   track   - 循迹次数(在直行过程中执行循迹)
 *   MP      - 循迹脉冲数(距离)
 *   go_MP   - 前进脉冲数(前进距离)
 */
void car_operator(enum operator k_turnX, uint8_t track, uint16_t MP, uint16_t go_MP);
```

### 5.2 函数实现(Car_drive.c)

```c
void car_operator(enum operator k_turnX, uint8_t track, uint16_t MP, uint16_t go_MP)
{
    // 根据操作类型执行对应的动作
    switch (k_turnX)
    {
        case left_MP:    // 左转90度并通过路口
            rt_thread_delay(500);
            Cross(left_90);    // 调用左转90度函数
            rt_thread_delay(500);
            break;
            
        case right_MP:   // 右转90度并通过路口
            rt_thread_delay(500);
            Cross(right_90);   // 调用右转90度函数
            rt_thread_delay(500);
            break;
            
        case left:       // 左转(原地)
            rt_thread_delay(500);
            Car_left(left_Speed);    // 左转速度
            rt_thread_delay(500);
            break;
            
        case right:      // 右转(原地)
            rt_thread_delay(500);
            Car_Right(Right_Speed);  // 右转速度
            rt_thread_delay(500);
            break;
            
        case back:     // 后退
            rt_thread_delay(500);
            Car_Go(go_Speed, -go_MP);  // 负角度表示后退
            rt_thread_delay(500);
            break;
            
        case hf_left:  // 半左转(45度)
            rt_thread_delay(500);
            Cross(left_45);
            rt_thread_delay(500);
            break;
            
        case hf_right: // 半右转(45度)
            rt_thread_delay(500);
            Cross(right_45);
            rt_thread_delay(500);
            break;
            
        case go:       // 前进
            Car_Go_RFID(go_Speed, go_MP);
            break;
            
        default:       // no或其他 - 空操作
            ;
    }
    
    // 执行循迹操作(根据track参数决定次数)
    while (track--)
    {
        Car_Track_RFID(Track_Speed, MP);  // 循迹
        Car_Go_RFID(go_Speed, go_MP);     // 前进
    }
}
```

### 5.3 参数说明

```c
/* 速度参数定义 */
#define Go           240     // 全速前进+十路径距离
#define left_Speed   100     // 全速左转速度
#define Right_Speed  100     // 全速右转速度
#define go_Speed     50      // 全速直走速度
#define Track_Speed  50      // 全速循迹速度
```

### 5.4 使用示例

```c
/* 基础运动 */
car_operator(go, 0, 0, 1000);       // 前进1000脉冲
car_operator(hf_left, 0, 0, 0);    // 左转45度
car_operator(hf_right, 0, 0, 0);    // 右转45度
car_operator(left_MP, 0, 0, 0);    // 左转90度过路口
car_operator(right_MP, 0, 0, 0);  // 右转90度过路口
car_operator(back, 0, 0, 800);     // 后退800脉冲

/* ��迹+���进 - 参数track=1表示执行循迹 */
car_operator(no, 1, 2000, 0);      // 循迹2000脉冲
car_operator(no, 1, 2000, 250);   // 循迹2000脉冲后前进250
```

---

## 6. 完整任务流程图

### 6.1 状态1 - 完整竞赛任务流程

```
┌────────────────────────────────────────────────────────────────────────┐
│                    状态1: 完整竞赛任务流程                │
├────────────────────────────────────────────────────────────────────────┤
│  1. mk_display_to_mode_timer(1)  开启计时器                │
│                         ↓                              │
│  2. Car_Track_RFID(40,700)  循迹700脉冲                 │
│                         ↓                              │
│  3. Car_Go_RFID(40,210)  前进210脉冲                    │
│                         ↓                              │
│  4. car_operator(hf_right,0,0,0)  右转45°               │
│                         ↓                              │
│  5. rt_thread_mdelay(15000)  延时15秒                   │
│                         ↓                              │
│  6. YY1_Play_Zigbee("前方非同方向路")  语音播报         │
│                         ↓                              │
│  7. car_operator(hf_left×2,0,0,0)  左转90°            │
│                         ↓                              │
│  8. mk_alarm_to_modify(...)  修改报警台密码                 │
│                         ↓                              │
│  9. car_operator(各种组合)  移动到识别位置              │
│                         ↓                              │
│  10. camera(1) + 识别循环(80秒超时)                   │
│     ├─ 车牌识别                                       │
│     ├─ 车辆识别(摩托/自行车/轿车/卡车)                   │
│     ├─ 图形识别(OCR)                               │
│     └─ 行人/口罩识别                               │
│                         ↓                              │
│  11. 数据统计+显示(mk_multinfodisplay_to_mode_hex)      │
│                         ↓                              │
│  12. 显示车牌到道闸(mk_gate_to_license_plate)      │
│                         ↓                              │
│  13. 路灯检测(Light_Inf) + 语音播报              │
│                         ↓                              │
│  14. 光伏板检测(模式1/2/3)                       │
│                         ↓                              │
│  15. 超声波测距(ranging_more) + 显示              │
│                         ↓                              │
│  16. 交通灯识别(Traffic_light_recognition)       │
│                         ↓                              │
│  17. car_operator(back,0,0,800)  后退800        │
│                         ↓                              │
│  18. mk_display_to_mode_timer(0)  关闭计时器  │
│                         ↓                              │
│  19. AoutTick++  进入下一个状态                 │
└────────────────────────────────────────────────────────────────────────┘
```

### 6.2 任务状态流转图

```
                    AoutTick = ?
┌───────────────────────────────────────────────────���─���────────────┐
│                                                              │
│     ┌─────────┐                                                 │
│     │ 0:等待 │◄───────────────────────────────────┐        │
│     │ 初始  │                                    │        │
│     └────┬──┘                                    │        │
│          │ 设置AoutTick                              │        │
│          ▼                                        │        │
│     ┌─────────┐      完成   ┌─────────┐          │        │
│     │ 1:完整 │ ──────► │ 2:太阳能 │ ────────┼───────┘
│     │ 竞赛  │          │ 板检测   │          │
│     └────┬──┘          └────┬────┘          │
│          │                  │                │
│          │ 完成             │ 完成          │
│          ▼                 ▼                │
│     ┌─────────┐      ┌─────────┐           │
│     │ 3:模式3 │ ────► │ 4:模式2 │ ────► ... (后续递增)
│     └─────────┘      └─────────┘           │
│                                                              │
└──────────────────────────────────────────────────────────────────┘
        
WiFi指令可修改AoutTick值来切换任务模式
```

---

## 7. 关键函数功能详解

### 7.1 循迹函数族

```c
/*
 * Car_Track_RFID - 循迹前进+RFID检测
 * @param speed: 循迹速度
 * @param Angle: 循迹距离(脉冲数)
 * 功能: 
 *   1. 使用PID算法控制循迹
 *   2. 检测RFID标签
 *   3. 检测十字路口
 */
void Car_Track_RFID(uint16_t speed, uint16_t Angle);

/*
 * Car_Go_RFID - 前进+RFID检测
 * @param speed: 前进速度
 * @param Angle: 前进距离
 * 功能:
 *   1. 位置控制方式前进
 *   2. 检测RFID标签
 */
void Car_Go_RFID(uint16_t speed, uint16_t Angle);

/*
 * Cross - 定点转向
 * @param direct: 转向角度
 *   left_45: 左转45度
 *   right_45: 右转45度  
 *   left_90: 左转90度
 *   right_90: 右转90度
 */
void Cross(uint8_t direct);
```

### 7.2 识别函数族

```c
/* 摄像头控制 */
void camera(uint8_t mode);              // 启动摄像头某种模式
void ATK_MV1268D_TxT_Check(...);     // 文本检测识别

/* 车牌识别 */
PlateRecognition_blue(Plate, Type); // 蓝色车牌识别
PlateRecognition_yellow(...);        // 黄色车牌识别

/* 车辆识别 */
RecognitionCar(&motorcycle, &bike, &sedan, &truck);

/* 图形识别 */
RecognitionGraph(GraphData[Graph]);           // 图形OCR
RecognitionOCR_Judge_character();             // 判断是否有图形

/* 行人/口罩识别 */
RecognitionPedestrianMask(&pedestrian, &mack); 

/* 交通灯识别 */
Traffic_light_recognition('A');  // 识别交通灯A状态
```

### 7.3 通信函数族

```c
/* ZigBee通信 - 场地标志物控制 */
mk_gate_to_license_plate_string("A56B43");  // 道闸显示车牌
mk_garage_to_floor('A', 2);                  // 车库到2层
mk_busstop_to_voice_assign(3);                // 播放语音
YY1_Play_Zigbee("text");                    // 语音播报

/* 交通灯 */
mk_trafficlight_to_action('A');               // 交通灯A动作
mk_trafficlight_to_get_state('A');           // 获取状态

/* 报警台 */
mk_alarm_to_unlock(0x03,0x05,0x14,0x45,0xDE,0x92); // 解锁
mk_alarm_to_modify(...);                     // 修改密码

/* 显示 */
mk_display_to_mode_timer(1);     // 开启计时器
mk_display_to_mode_distance(200); // 显示距离200mm
mk_multinfodisplay_to_image_mode('A', 2); // TFT显示图像2
mk_multinfodisplay_to_mode_hex('A', data); // HEX显示
```

---

## 8. 任务状态流转分析

### 8.1 状态说明表

| 状态 | 功能 | 描述 |
|------|------|------|
| `0` | 初始等待 | 系统启动后,等待WiFi发送指令 |
| `1` | 完整竞赛任务 | 执行完整的智能车竞赛流程 |
| `2` | 太阳能板检测 | 等待WiFi发送温度差数据 |
| `3` | 光伏板模式3 | 设置光伏板模式3 |
| `4` | 光伏板模式2 | 设置光伏板模式2 |
| `5-15` | 预留 | 预留扩展 |

### 8.2 如何触发任务

```c
/* 方法1: 直接修改USER.c中的初始值 */
// 在main()之前修改
uint8_t AoutTick = 1;  // 直接设置为1,上电就执行完整任务

/* 方法2: 通过WiFi发送指令 */
// 通过WiFi模块发送指令修改AoutTick值

/* 方法3: 通过串口终端 */
// 在FINSH中输入命令修改值
// (需要实现对应的MSH命令)
```

### 8.3 ESC标志位含义

```c
// ESC = 0x0F (二进制 00001111) 表示所有识别完成
// bit0: 车牌识别完成 (0x01)
// bit1: 车辆识别完成 (0x02)
// bit2: 图形识别完成 (0x04)
// bit3: 行人识别完成 (0x08)
```

---

## 附录: 快速调用速查表

### 运动控制

| 调用 | 功能 |
|------|------|
| `car_operator(go, 0, 0, 1000)` | 前进1000 |
| `car_operator(hf_left, 0, 0, 0)` | 左转45° |
| `car_operator(hf_right, 0, 0, 0)` | 右转45° |
| `car_operator(left_MP, 0, 0, 0)` | 左转90°过路口 |
| `car_operator(right_MP, 0, 0, 0)` | 右转90°过路口 |
| `car_operator(back, 0, 0, 800)` | 后退800 |
| `car_operator(no, 1, 2000, 250)` | 循迹2000+前进250 |

### 通信控制

| 调用 | 功能 |
|------|------|
| `mk_gate_to_license_plate_string("A56B43")` | 道闸显示车牌 |
| `mk_garage_to_floor('A', 2)` | A车库到2层 |
| `mk_busstop_to_voice_assign(3)` | 播放语音3 |
| `mk_trafficlight_to_action('A')` | 交通灯A动作 |
| `YY1_Play_Zigbee("text")` | 语音播报 |

### 识别功能

| 调用 | 功能 |
|------|------|
| `PlateRecognition_blue(Plate, Type)` | 识别车牌 |
| `RecognitionCar(&m,&b,&s,&t)` | 识别车辆 |
| `RecognitionGraph(data)` | 识别图形 |
| `ranging_more()` | 超声波测距 |

---

**文档版本**: 1.0  
**更新时间**: 2024年  
**作者**: 基于代码分析整理