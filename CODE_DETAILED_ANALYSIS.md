# 智能小车完整代码详解 - USER.c任务流程分析

## 目录
1. [全局变量定义](#1-全局变量定义)
2. [主程序入口main.c](#2-主程序入口mainc)
3. [任务主线程thread_usrt_entry](#3-任务主线程thread_usrt_entry)
4. [任务状态机tick函数](#4-任务状态机tick函数)
5. [小车控制模块Car_drive](#5-小车控制模块car_drive)
6. [通信模块Task_Program](#6-通信模块task_program)

---

## 1. 全局变量定义

```c
/* USER.c 全局变量定义详解 */

// ==================== 传感器数据变量 ====================

int dis = 0;                      // 超声波测距距离值 (单位:cm)
uint8_t AoutTick = 0;            // 【重要】任务状态标记,控制任务流程执行

// ==================== 识别结果存储 ====================

uint8_t Plate[7] = {0};          // 车牌识别结果数组(存储6位车牌+结束符)
uint8_t f_weather = 0;            // 公交站天气数据
uint8_t f_temp = 0;              // 公交站温度数据
uint8_t motorcycle = 0, bike = 0, sedan = 0, truck = 0;  // 车辆识别结果(摩托车/自行车/轿车/卡车)

// ==================== 循迹与定位 ====================

int t = 0;                       // 临时变量
int r = 0;                       // 循迹定位
int h = 0;                       // 高度/距离相关
int Garage_level = 0;            // 车库层级(1-4)
int Inf_init = 0, Inf = 0;       // 红外初始化位置 / 红外检测结果

// ==================== 图像识别相关 ====================

static uint8_t Graph = 0;        // 识别到的图形数量计数器
uint8_t pedestrian = 0, mack = 0; // 行人/口罩识别结果
uint8_t GraphData[5][8][6] = { 0 }; // 图形识别数据存储(5组,每组8x6矩阵)

// ==================== 计算与处理 ====================

char A = 0, B = 0, C = 0, D = 0, XX = 0;  // 图形颜色统计结果
uint8_t Car_tx_buf[100] = { 0 };          // 发送给从车的数据缓冲

// ==================== 字符串显示数据 ====================

uint8_t data[32] = "前方设备距离差为";    // 数码管显示字符串
uint8_t two_data[32] = "左侧设备距离差为";  // 备用显示
uint8_t data_1[32] = "下车距离20厘米异常退出"; // 错误提示1
uint8_t data_2[32] = "下车小于20厘米异常";    // 错误提示2

// ==================== 任务流程控制 ====================

static int  g_current_step    = 0;         // 当前任务步骤(0=等待数据,1=需要步骤1数据,2=需要步骤2数据...)
static bool g_has_data_for_step= false;   // 是否已收到当前步骤数据
static int  g_temp_diff       = 0;        // 存储计算的距离差(步骤间差值计算)

// ==================== WiFi通信数据 ====================

static uint8_t wifi_data[8] = { 0x55, 0x05, 0x00, 0x00, 0x00, 0x00, 0x00, 0xBB };

// ==================== 标志位 ====================

uint8_t SpecialTerrainFlag = 0;    // 特殊地形标志位
uint8_t Camel = 0;                  // 骆驼(某种检测标志)
uint8_t flag = 0;                   // 通用标志位
uint8_t jqj = 0;                   // 临时标志位

rt_tick_t TICK_TIM;                 // 定时器变量(用于超时检测)
PlateType Type = NULL_;             // 车牌类型枚举
static char ESC = 0;               // 识别完成标志位(位域:bit0=车牌,bit1=车辆,bit2=图形,bit3=行人)
```

---

## 2. 主程序入口 (main.c)

```c
/*
 * main.c - 主程序入口
 * 功能: 初始化所有硬件模块,创建并启动RT-Thread任务线程
 */

#include "USER.h"

// 定义线程句柄
static rt_thread_t thread_ptr = RT_NULL;    // 主任务线程句柄
static rt_thread_t thread1_ptr = RT_NULL;   // 摄像头数据处理线程句柄

int main(void)
{
    /* ==================== 第一阶段: 硬件外设初始化 ==================== */
    
    Cba_Init();              // 初始化GPIO(按键/LED/蜂鸣器)
    correspond_init();      // 初始化CAN通信/ZigBee/WiFi
    Infrared_Init();        // 初始化红外通信(用于报警台)
    tba_init();             // 初始化车灯/蜂鸣器
    Readcard_daivce_Init(); // 初始化RFID读卡器
    MotrReset();            // 初始化/复位电机驱动
    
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
                                   1024 * 20,            // 栈大小(20KB)
                                   11,                   // 优先级
                                   10);                  // 时间片
    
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
        // 线程创建失败,报警提示
        while (1)
            BEEP_bibi();
    }
    
    return RT_EOK;
}
```

---

## 3. 任务主线程 thread_usrt_entry

```c
/*
 * thread_usrt_entry - 主任务线程函数
 * 功能: 
 *   1. 响应WiFi遥控指令
 *   2. 监控摄像头数据变化并上报
 *   3. 根据AoutTick状态执行不同任务
 *   4. 处理循迹传感器数据
 */

// 线程入口函数
void thread_usrt_entry(void* parameter)
{
    unsigned int start_time = rt_tick_get();  // 获取系统滴答作为基准时间
    
    while (1)  // 无限循环,保持线程运行
    {
        /* ==================== 任务状态机 - 根据AoutTick执行不同任务 ==================== */
        
        switch (AoutTick)
        {
            /* -------------------- 任务状态2: 太阳能板检测任务 -------------------- */
            case 2:
                // 防止重复执行,使用flag标志位
                if(flag == 0)
                {
                    flag = 1;  // 设置标志,防止重复执行
                    
                    // 步骤1: 启动摄像头识别模式2
                    camera(2);
                    
                    // 步骤2: 前进1000单位距离(循迹)
                    car_operator(go, 0, 0, 1000);
                    rt_thread_mdelay(3000);  // 延时3秒
                    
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
                    
                    /* ==================== 等待上位机发送温度差数据 ==================== */
                    g_current_step = 1;           // 设置当前步骤为1
                    g_has_data_for_step = false;  // 重置数据接收标志
                    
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
                    
                    rt_thread_mdelay(1000);
                    
                    // 处理距离差数据
                    data[18] = (g_temp_diff / 10) + '0';  // 十位
                    data[19] = (g_temp_diff % 10) + '0';  // 个位
                    data[20] = '\0';  // 字符串结束符
                    rt_kprintf("数据:%s\n", data);
                    
                    rt_thread_mdelay(8000);  // 延时8秒
                    
                    // 根据温差决定下一步动作
                    if(g_temp_diff >= 10)  // 温差大于等于10度
                    {
                        // 发送文本检测指令
                        ATK_MV1268D_TxT_Check(0, 1);
                        BEEP_bibi();        // 蜂鸣器报警
                        rt_thread_mdelay(100);
                        ATK_MV1268D_TxT_Check(0, 1);
                        LED1_ON();         // LED1点亮
                        rt_kprintf("123");
                    }
                    else {
                        rt_thread_mdelay(1000);
                        rt_kprintf("321");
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
                // break;  // 注意:这里没有break,会一直循环执行上面的内容
                
            /* -------------------- 任务状态3: 设置光伏板模式3 -------------------- */
            case 3:
                set_Photovoltaic_panel_mode(3, 1);
                break;
                
            /* -------------------- 任务状态4: 设置光伏板模式2 -------------------- */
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

## 4. 任务状态机 tick函数

```c
/*
 * tick函数 - 任务状态处理函数
 * 说明: 这是一个备用任务处理函数,根据AoutTick的值执行不同的任务序列
 *      这个函数在USER.c中定义但未被调用(被注释掉了)
 */

void tick(void)
{
    switch (AoutTick)
    {
        /* ==================== 任务1: 完整的竞赛任务流程 ==================== */
        case 1:
            // 1. 开启计时器显示
            mk_display_to_mode_timer(1);
            
            // 2. 循迹+直行
            Car_Track_RFID(40, 700);    // 循迹速度40,脉冲700
            Car_Go_RFID(40, 210);       // 前进速度40,距离210
            
            // 3. 右转45度
            car_operator(hf_right, 0, 0, 0);
            
            // 4. 延时15秒(可能用于等待某个设备)
            rt_thread_mdelay(15 * 1000);
            
            // 5. 检测骆驼,播放语音
            if(Photovoltai_cpanel() == Camel){
                YY1_Play_Zigbee("前方非同方向路");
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
            
            // 9. 循迹前进2000脉冲,速度1
            car_operator(no, 1, 2000, 0);
            
            // 10. 前进700距离
            car_operator(go, 0, 0, 700);
            
            // 11. 循迹+直行
            car_operator(no, 1, 2000, 250);
            
            /* ==================== 启动摄像头识别任务 ==================== */
            
            TICK_TIM = rt_tick_get() + 80000;  // 80秒超时
            camera(1);                          // 摄像头模式1
            mk_multinfodisplay_to_image_mode('A', 2);  // 显示图像
            rt_thread_mdelay(3000);            // 等待3秒
            
            // 循环识别:车牌/车辆/图形/行人
            while (TICK_TIM > rt_tick_get())
            {
                // 识别车牌
                if (Plate[0] == 0 && Plate[1] == 0)
                {
                    if (PlateRecognition_blue(Plate, Type) == 1)
                    {
                        rt_kprintf("车牌:%s\n", Plate);
                        ESC |= 0x01;  // 设置标志位
                    }
                }
                
                // 识别车辆类型
                if (motorcycle == 0 && bike == 0 && sedan == 0 && truck == 0)
                {
                    if (RecognitionCar(&motorcycle, &bike, &sedan, &truck) == 1)
                    {
                        rt_kprintf("摩托:%d,自行车:%d,小轿车:%d,卡车:%d\n", 
                                   motorcycle, bike, sedan, truck);
                        ESC |= 0x02;
                    }
                }
                
                // 识别图形(OCR)
                if ((ESC & 0x04) == 0 && RecognitionOCR_Judge_character() == 1)
                {
                    if (RecognitionGraph(GraphData[Graph]) == 1)
                    {
                        ESC |= 0x04;
                        Graph++;
                    }
                }
                
                // 识别行人和口罩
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
            
            // 统计图形数据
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
            
            // 显示最终结果
            mk_multinfodisplay_to_mode_hex('A', A << 20 | B << 16 | C << 12 | D << 8 | to_hex_code(XX));
            
            /* ==================== 动作执行 ==================== */
            
            car_operator(right_MP, 0, 0, 0);
            car_operator(right_MP, 0, 0, 0);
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
            
            mk_gate_to_license_plate_string((char *)Plate);  // 显示车牌
            YY1_Play_Zigbee("请前方车辆驶离");                // 语音播报
            
            car_operator(no, 1, 2000, 0);
            car_operator(go, 0, 0, 250);
            car_operator(right_MP, 0, 0, 0);
            rt_thread_mdelay(4000);
            
            /* ==================== 路灯检测 ==================== */
            
            Inf_init = Light_Inf(Inf);  // 读取光照传感器
            if(Inf == 4)
                BKRC_Voice_broadcast(3);  // 播放语音1
            else
                BKRC_Voice_broadcast(4);  // 播放语音2
            
            camera(2);  // 摄像头模式2
            car_operator(left_MP, 0, 0, 0);
            car_operator(left_MP, 0, 0, 0);
            
            car_operator(no, 1, 500, 0);
            rt_thread_mdelay(3000);
            
            /* ==================== 光伏板检测 - 模式1 ==================== */
            
            if (Photovoltai_cpanel() == RT_TRUE)
            {
                set_Photovoltaic_panel_mode(1, 1);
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
            camera(3);
            car_operator(no, 1, 2000, 0);
            
            /* ==================== 超声波测距与显示 ==================== */
            
            dis = ranging_more() + 25;  // 测距并加上修正值
            h = dis / 100;              // 转换为百位
            mk_display_to_mode_distance(dis);  // 数码管显示距离
            YY1_Play_Zigbee("请前方车辆保持车距");
            rt_thread_mdelay(2000);
            
            /* ==================== 循迹到下一个站点 ==================== */
            
            car_operator(go, 0, 0, 250);
            car_operator(left_MP, 0, 0, 0);
            Car_Track_RFID(40, 2000);  // 循迹
            Car_Go_RFID(40, 250);      // 前进
            rt_thread_mdelay(3000);
            
            /* ==================== 交通灯识别 ==================== */
            
            Traffic_light_recognition('A');  // 识别交通灯A
            car_operator(no, 1, 2000, 250);
            car_operator(left_MP, 0, 0, 0);
            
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
            car_operator(back, 0, 0, 800);
            mk_display_to_mode_timer(0);  // 关闭计时器
            
            AoutTick++;  // 进入下一个状态
            break;
            
        /* ==================== 任务状态2-15: 保留状态 ==================== */
        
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

## 5. 小车控制模块 car_operator函数

```c
/*
 * car_operator - 小车综合操作函数
 * 参数:
 *   k_turnX - 操作类型(枚举):
 *             left     = 左转
 *             left_MP  = 左转90度(通过十字路口)
 *             right    = 右转
 *             right_MP = 右转90度(通过十字路口)
 *             back     = 后退
 *             hf_left  = 左转45度(半转)
 *             hf_right = 右转45度(半转)
 *             go       = 前进
 *             no       = 停止
 *   track    - 循迹次数(在直行过程中执行循迹)
 *   MP       - 循迹脉冲数
 *   go_MP    - 前进脉冲数(前进距离)
 */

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
            
        case left:       // 左转
            rt_thread_delay(500);
            Car_left(left_Speed);    // 左转速度
            rt_thread_delay(500);
            break;
            
        case right:      // 右转
            rt_thread_delay(500);
            Car_Right(Right_Speed);  // 右转速度
            rt_thread_delay(500);
            break;
            
        case back:       // 后退
            rt_thread_delay(500);
            Car_Go(go_Speed, -go_MP);  // 负角度表示后退
            rt_thread_delay(500);
            break;
            
        case hf_left:    // 半左转(45度)
            rt_thread_delay(500);
            Cross(left_45);
            rt_thread_delay(500);
            break;
            
        case hf_right:   // 半右转(45度)
            rt_thread_delay(500);
            Cross(right_45);
            rt_thread_delay(500);
            break;
            
        case go:         // 前进
            Car_Go_RFID(go_Speed, go_MP);
            break;
            
        default:         // no或其他 - 空操作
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

### 5.1 前进函数 Car_Go

```c
/*
 * Car_Go - 电机位置控制方式前进
 * 参数:
 *   speed - 电机速度(0-255)
 *   angle - 目标角度(脉冲数)
 * 
 * 原理: 通过控制电机转动到指定位置(脉冲数)来实现精确前进
 */
void Car_Go(int speed, int short angle)
{
    MotrReset();           // 电机复位
    rt_thread_mdelay(50); // 延时50ms
    
    Roadway_Angle_syn();   // 同步角度(获取当前角度)
    
    // Control_Location: 位置控制函数
    // 参数: 左电机位置, 右电机位置, 速度
    Control_Location(angle, angle, speed);
    
    // 等待转动到目标角度(带容差-50)
    while (Roadway_Angle_Get() < (abs(angle) - 50))
    {
        rt_thread_mdelay(100);
    }
}
```

### 5.2 循迹函数 Car_Track

```c
/*
 * Car_Track - 循迹行驶函数
 * 参数:
 *   speed - 循迹速度
 *   Angle - 循迹脉冲数(距离)
 * 
 * 原理: 
 *   1. 读取循迹传感器数据(16个点位)
 *   2. 根据黑白线位置计算偏差
 *   3. 使用PID算法调整左右轮速度实现循迹
 */
void Car_Track(uint16_t speed, uint16_t Angle)
{
    uint16_t TrackData = 0;
    int Error = 0;
    static int LastError = 0;
    
    // 读取循迹传感器数据
    TrackData = Get_Host_UpTrack(TRACK_ALL);  // 获取全部16位数据
    
    // 计算偏差(需要根据实际赛道调整算法)
    // 假设黑线在中间时偏差为0
    Error = ...;  // 计算当前偏差
    
    // PID计算
    int P = Error * KP;
    int I = (LastError + Error) * KI;
    int D = (Error - LastError) * KD;
    int output = P + I + D;
    
    // 控制电机
    Control(speed + output, speed - output);
    
    LastError = Error;
}
```

---

## 6. 通信模块 API详解

### 6.1 通信协议格式

```
帧格式: [0x55] [目标地址] [功能码] [数据1] [数据2] [数据3] [校验和] [0xBB]
         帧头    设备地址   功能码   数据域(4字节)         校验     帧尾
```

### 6.2 常用通信函数

```c
/* ==================== 道闸控制 ==================== */

// 使能/禁用道闸
void mk_gate_to_enable(rt_bool_t enable);  
// enable = RT_TRUE: 开启道闸
// enable = RT_FALSE: 关闭道闸

// 设置道闸角度
void mk_gate_to_angle(uint8_t specify);
// specify = 1: 抬杆
// specify = 2: 降杆

// 显示车牌
void mk_gate_to_license_plate_string("A56B43");

// 查询道闸状态(5秒超时)
rt_bool_t mk_gate_to_get_state(void);

/* ==================== 车库控制 ==================== */

// 设置车库楼层
void mk_garage_to_floor(char select, uint8_t floor);
// select = 'A' 或 'B' 选择车库
// floor = 1-4 选择楼层

// 获取车库当前楼层
uint8_t mk_garage_to_response_for_floor(char select);

/* ==================== 公交站控制 ==================== */

// 设置RTC时间
void mk_busstop_to_set_rtc_time(uint8_t hour, uint8_t min, uint8_t sec);

// 设置天气和温度
void mk_busstop_to_set_weather_and_temp(uint8_t weather, uint8_t temp);
// weather: 1-6 对应晴/雨/阴/小雪/小雨/雨夹雪
// temp: 温度值

// 播放语音(指定)
void mk_busstop_to_voice_assign(uint8_t specify);
// specify: 1-6 对应不同语音

// 播放语音(随机)
void mk_busstop_to_voice_random(void);

/* ==================== 交通灯控制 ==================== */

// 控制交通灯动作
void mk_trafficlight_to_action(char select);
// select = 'A'/'B'/'C'/'D'

// 获取交通灯状态
rt_bool_t mk_trafficlight_to_get_state(char select);

/* ==================== 报警台控制 ==================== */

// 解锁(发送6位密码)
void mk_alarm_to_unlock(0x03, 0x05, 0x14, 0x45, 0xDE, 0x92);

// 修改密码
void mk_alarm_to_modify(0x01, 0x02, 0x03, 0x04, 0x05, 0x06);

// 获取坐标
rt_bool_t mk_alarm_to_get_coord(&x_coord, &y_coord);

/* ==================== 显示控制 ==================== */

// 数码管显示数字
void mk_display_to_number(rt_bool_t up_down, uint32_t num);
// up_down: RT_TRUE=上层显示, RT_FALSE=下层显示
// num: 0-999999

// 数码管显示距离(毫米)
void mk_display_to_mode_distance(uint16_t dist);
// dist: 0-999 (单位mm)

// 计时器模式
void mk_display_to_mode_timer(uint8_t mode);
// mode: 0=关闭, 1=计时, 2=倒计时

// TFT显示图像
void mk_multinfodisplay_to_image_mode(char select, uint8_t specify);
// select: 'A'/'B'/'C' 屏幕选择
// specify: 图像编号

// TFT显示车牌
void mk_multinfodisplay_to_license_plate_string(char select, const char *plate);

/* ==================== 语音播报 ==================== */

// ZigBee语音播报
void YY1_Play_Zigbee("播报内容");
```

---

## 7. 任务流程图

```
┌─────────────────────────────────────────────────────────────────────────┐
│                           系统启动流程                                    │
└─────────────────────────────────────────────────────────────────────────┘
                                    │
                                    ▼
┌─────────────────────────────────────────────────────────────────────────┐
│  main() 初始化                                                           │
│  ├─ Cba_Init()          GPIO/按键/LED/蜂鸣器                            │
│  ├─ correspond_init()  CAN/ZigBee/WiFi通信                            │
│  ├─ Infrared_Init()     红外通信                                        │
│  ├─ tba_init()         车灯初始化                                       │
│  ├─ Readcard_daivce_Init() RFID读卡器                                  │
│  └─ MotrReset()         电机复位                                         │
└─────────────────────────────────────────────────────────────────────────┘
                                    │
                                    ▼
┌─────────────────────────────────────────────────────────────────────────┐
│  线程创建与启动                                                          │
│  ├─ thread1 (thread_usrt_entry) - 主任务线程                            │
│  └─ MV1268D (uart_thread_entry) - 摄像头数据处理                       │
└─────────────────────────────────────────────────────────────────────────┘
                                    │
                                    ▼
┌─────────────────────────────────────────────────────────────────────────┐
│  thread_usrt_entry 主循环                                               │
│                                                                         │
│  ┌─────────────────────────────────────────────────────────────────┐   │
│  │ switch(AoutTick)  // 任务状态选择                               │   │
│  └─────────────────────────────────────────────────────────────────┘   │
│                              │                                         │
│         ┌────────────────────┼────────────────────┐                   │
│         │                    │                    │                   │
│         ▼                    ▼                    ▼                   │
│  ┌─────────────┐     ┌─────────────┐     ┌─────────────┐            │
│  │  case 1:    │     │  case 2:    │     │  case 3-4:  │            │
│  │ 完整竞赛任务│     │ 太阳能板检测│     │ 模式设置    │            │
│  │ (tick函数)  │     │             │     │             │            │
│  └─────────────┘     └─────────────┘     └─────────────┘            │
│                              │                                         │
│                              ▼                                         │
│  ┌─────────────────────────────────────────────────────────────────┐   │
│  │ 常时处理:                                                        │   │
│  │ ├─ LED4闪烁 (运行指示)                                          │   │
│  │ ├─ Can_WifiRx_Check() (WiFi指令处理)                           │   │
│  │ ├─ 摄像头数据监控与WiFi上报                                     │   │
│  │ └─ 延时100ms                                                    │   │
│  └─────────────────────────────────────────────────────────────────┘   │
└─────────────────────────────────────────────────────────────────────────┘
```

---

## 8. 任务状态说明

| 状态值 | 功能描述 | 备注 |
|--------|----------|------|
| 0 | 初始状态 | 系统启动后的默认状态 |
| 1 | 完整竞赛任务 | 执行完整的比赛流程(循迹+识别+通信) |
| 2 | 太阳能板检测模式1 | 等待WiFi发送温度差数据 |
| 3 | 光伏板模式3 | 设置光伏板为模式3 |
| 4 | 光伏板模式2 | 设置光伏板为模式2 |
| 5-15 | 预留状态 | 预留扩展 |

---

## 9. 关键函数速查表

### 9.1 小车运动控制

| 函数 | 功能 |
|------|------|
| `car_operator(go, 0, 0, 1000)` | 前进1000距离 |
| `car_operator(hf_left, 0, 0, 0)` | 左转45度 |
| `car_operator(hf_right, 0, 0, 0)` | 右转45度 |
| `car_operator(left_MP, 0, 0, 0)` | 左转90度过路口 |
| `car_operator(right_MP, 0, 0, 0)` | 右转90度过路口 |
| `car_operator(no, 1, 2000, 0)` | 循迹2000脉冲 |

### 9.2 通信控制

| 函数 | 功能 |
|------|------|
| `mk_gate_to_license_plate_string("A56B43")` | 道闸显示车牌 |
| `mk_garage_to_floor('A', 2)` | 设置A车库到2层 |
| `mk_busstop_to_voice_assign(3)` | 公交站播放语音3 |
| `mk_trafficlight_to_action('A')` | 交通灯A动作 |

### 9.3 识别功能

| 函数 | 功能 |
|------|------|
| `PlateRecognition_blue(Plate, Type)` | 识别蓝色车牌 |
| `RecognitionCar(&m,&b,&s,&t)` | 识别车辆类型 |
| `RecognitionGraph(GraphData[0])` | 识别图形 |
| `Traffic_light_recognition('A')` | 识别交通灯 |

---

**文档版本**: 1.0  
**更新时间**: 2024年  
**项目维护者**: lzh28