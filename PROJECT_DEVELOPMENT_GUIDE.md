# 智能小车RTOS控制系统 - 二次开发指南

## 文档目录

1. [项目整体概述](#1-项目整体概述)
2. [技术架构详解](#2-技术架构详解)
3. [目录结构与模块](#3-目录结构与模块)
4. [硬件资源分配](#4-硬件资源分配)
5. [核心通信协议](#5-核心通信协议)
6. [各模块详解与API](#6-各模块详解与api)
7. [任务与状态机](#7-任务与状态机)
8. [二次开发实战](#8-二次开发实战)
9. [调试与排错](#9-调试与排错)
10. [常见问题FAQ](#10-常见问题faq)

---

## 1. 项目整体概述

### 1.1 项目定位

本项目是为**智能车竞赛**设计的自主导航小车控制系统，采用**RT-Thread RTOS**作为实时操作系统，运行于**STM32F407IG**微控制器平台。

小车具备以下核心能力：

- **循迹导航**: 基于16路红外传感器的路径识别与跟踪
- **无线通信**: ZigBee/WiFi/红外多协议通信，与竞赛场地标志物交互
- **传感器融合**: 超声波测距、RFID读卡、陀螺仪姿态检测
- **图像识别**: 串口摄像头支持车牌/车辆/图形/行人识别
- **电机控制**: PID算法精确控制，支持位置和速度模式

### 1.2 系统特性

| 特性 | 说明 |
|------|------|
| RTOS内核 | RT-Thread 4.0.3 |
| 主频 | 168MHz (Cortex-M4) |
| Flash | 1MB |
| RAM | 128KB |
| 通信接口 | CAN x1, UART x5, I2C x1 |
| 控制周期 | 1ms (1000Hz) |

---

## 2. 技术架构详解

### 2.1 分层架构图

```
┌────────────────────────────────────────────────────────────────────────────────┐
│                          应用层 Application Layer                         │
├────────────────────────────────────────────────────────────────────────────────┤
│  main.c              │ Task_Program.c       │ Car_drive.c             │
│  (系统入口/初始化)    │ (任务通信协议)        │ (小车运动控制)          │
│  USER.c              │ CarRecognition.c    │ Algorithm.c             │
│  (主任务逻辑)        │ (WiFi遥控处理)        │ (数据算法处理)          │
├────────────────────────────────────────────────────────────────────────────────┤
│                       硬件抽象层 Hardware Abstraction Layer                │
├────────────────────────────────────────────────────────────────────────────────┤
│  CBA.c/h             │ motr.c/h            │ correspond.c/h         │
│  (GPIO/按键/LED)     │ (电机驱动)           │ (CAN通信/ZigBee/WiFi)   │
│  Infrared.c/h        │ rc522.c/h            │ ultrasonic.c/h          │
│  (红外通信)          │ (RFID读卡)          │ (超声波测距)           │
│  TY_901S.c/h        │ ATK_MV1268D.c/h     │ voice.c/h               │
│  (陀螺仪)           │ (串口摄像头)        │ (语音模块)             │
├──────────────────────────────────────────���─────────────────────────────────────┤
│                            驱动层 Driver Layer                          │
├────────────────────────────────────────────────────────────────────────────────┤
│  RT-Thread设备驱动   │ STM32 HAL Driver     │Board级配置(board.c/h)   │
│  (serial/can/i2c)   │ (HAL库的二次封装)    │ (管脚/时钟配置)       │
├────────────────────────────────────────────────────────────────────────────────┤
│                           RT-Thread内核                                │
├────────────────────────────────────────────────────────────────────────────────┤
│  线程管理            │ 调度器             │ 内存管理              │
│  信号量/互斥/消息    │ 设备驱动框架       │ FINSH调试Shell        │
└────────────────────────────────────────────────────────────────────────────────┘
```

### 2.2 任务架构

系统创建了4个主要线程：

| 线程名 | 优先级 | 栈大小 | 功能 |
|--------|--------|--------|------|
| thread1 | 11 | 20KB | 主任务处理线程 |
| MV1268D | 11 | 10KB | 串口摄像头数据处理 |
| can_rx | 10 | 2KB | CAN总线接收 |
| tshell | 20 | 4KB | FINSH调试 |

> **优先级说明**: 数值越小优先级越高，RT-Thread支持32级优先级(0-31)

---

## 3. 目录结构与模块

### 3.1 完整目录树

```
Car_RTOS/
├── applications/                 # 【重要】应用层代码
│   ├── main.c                  # 主程序入口
│   ├── USER.c                 # 主任务逻辑
│   ├── USER.h                # 全局头文件
│   ├── Task_Program.c/h       # 【核心】任务通信协议
│   ├── Task_Program.h        # 任务API声明
│   ├── Car_drive.c/h         # 小车运动控制
│   ├── CarRecognition.c/h    # WiFi图像识别
│   └── Hardware/            # 【重要】硬件驱动
│       ├── CBA.c/h          # GPIO/按键/LED/蜂鸣器
│       ├── CBA.h
│       ├── motr.c/h        # 电机控制
│       ├── correspond.c/h   # CAN/ZigBee/WiFi通信 【核心】
│       ├── Infrared.c/h      # 红外遥控
│       ├── rc522.c/h       # RFID读卡器
│       ├── ultrasonic.c/h   # 超声波测距
│       ├── TY_901S.c/h    # 陀螺仪
│       ├── ATK_MV1268D.c/h # 串口摄像头
│       ├── voice.c/h      # 语音模块
│       ├── tba.c/h      # 车灯
│       └── delay.c/h     # 延时
├── algorithm/                 # 算法模块
│   ├── algorithm.c
│   └── algorithm.h
├── drivers/                   # 驱动层
│   ├── board.c/h             # 板级配置
│   ├── drv_can.c            # CAN驱动
│   ├── drv_usart.c          # 串口驱动
│   ├── drv_gpio.c           # GPIO驱动
│   └── include/             # 驱动头文件
├── rt-thread/                # RT-Thread内核源码
├── libraries/               # STM32库
│   ├── CMSIS/
│   └── STM32F4xx_HAL_Driver/
├── cubemx/                  # CubeMX生成代码
├── packages/                 # RT-Thread软件包
│   └── bh1750-latest/      # 光照传感器
├── rtconfig.h                # RT-Thread配置
├── Kconfig                  # Kconfig配置
└── SConstruct              # SCons构建文件
```

---

## 4. 硬件资源分配

### 4.1 MCU引脚分配

| 外设 | 引脚 | 功能 | 备注 |
|------|------|------|------|
| UART1 | PA9/PA10 | 调试串口 | 115200-8-N-1 |
| UART2 | PA0/PD6 | WiFi模块 | 图像传输 |
| UART4 | PA0/PD6 | 备用 | 预留 |
| UART5 | PC12/PD2 | ZigBee | 无线通信 |
| UART6 | PC6/PC7 | 摄像头 | MV1268D |
| CAN1 | PA12/PA13 | CAN总线 | 电机驱动 |
| I2C1 | PB6/PB7 | I2C总线 | 传感器 |
| TIM3 | - | 电机PWM | 4路PWM |
| TIM5 | - | 定时器 | 系统节拍 |

### 4.2 GPIO外设

```c
// 按键引脚 (输入)
#define pin_KEY1  GET_PIN(B, 2)
#define pin_KEY2  GET_PIN(B, 3)
#define pin_KEY3  GET_PIN(B, 4)
#define pin_KEY4  GET_PIN(B, 5)

// LED引脚 (输出)
#define pin_LED1  GET_PIN(E, 2)
#define pin_LED2  GET_PIN(E, 3)
#define pin_LED3  GET_PIN(E, 4)
#define pin_LED4  GET_PIN(E, 5)

// 蜂鸣器引脚
#define pin_BEEP  GET_PIN(E, 6)
```

---

## 5. 核心通信协议

### 5.1 CAN总线协议

CAN是系统主干网络，连接电机驱动、循迹模块、无线通信。

**CAN ID定义:**

| CAN ID | 方向 | 功能 | 数据格式 |
|-------|------|------|----------|
| 0x020 | Rx | 电机角度返回 | 2字节(有符号) |
| 0x0E7 | Rx | 循迹传感器 | 2字节 |
| 0x2A0 | Rx/Tx | ZigBee通信 | 8字节 |
| 0x280 | Rx | WiFi指令 | 8字节 |
| 0x3C0 | Tx | 调试输出 | 字符串 |

**CAN帧格式示例:**

```c
// 发送数据到CAN总线
uint8_t CanDrv_TxData(uint8_t *tbuf, uint8_t len, uint32_t sid);

// 示例: 发送8字节数据到ZigBee (CAN ID = 0x2A0)
uint8_t tx_data[8] = {0x55, 0x03, 0x01, 0x01, 0x00, 0x00, 0x00, 0xBB};
CanDrv_TxData(tx_data, 8, 0x2A0);
```

### 5.2 ZigBee通信协议

ZigBee用于与竞赛场地标志物(Marker)通信。

**通信帧格式:**

```
┌──────┬──────┬──────┬──────┬──────┬──────┬──────┬──────┐
│ 0x55 │ ADDR │ CMD │ D1  │ D2  │ D3  │ CHK │ 0xBB │
├──────┼──────┼──────┼──────┼──────┼──────┼──────┼──────┤
│ 帧头 │目标地址│功能码│数据1 │数据2 │数据3 │校验 │ 帧尾 │
└──────┴──────┴──────┴──────┴──────┴──────┴──────┴──────┘
```

**地址映射表:**

| 地址 | 设备名称 | 功能 |
|------|----------|------|
| 0x01 | 车模主设备 | 小车控制 |
| 0x02 | 车模从设备 | 从车通信 |
| 0x03 | 道闸 | 抬杆/显示车牌 |
| 0x04 | 数码管 | LED显示 |
| 0x05 | 车库B | 楼层控制 |
| 0x06 | 公交站 | 语音/RTC/天气 |
| 0x07 | 报警台 | 密码锁 |
| 0x08 | 信息显示B | TFT屏幕 |
| 0x0A | 无线充电 | 充电控制 |
| 0x0B | 信息显示A | TFT屏幕 |
| 0x0C | ETC系统 | 高速栏杆 |
| 0x0D | 车库A | 楼层控制 |
| 0x0E | 交通灯A | 信号控制 |
| 0x0F | 交通灯B | 信号控制 |
| 0x10 | 特殊地形 | 地形检测 |
| 0x12 | 信息显示C | TFT屏幕 |
| 0x13 | 交通灯C | 信号控制 |
| 0x14 | 交通灯D | 信号控制 |

**校验和计算:**

```c
void markerJudgment(uint8_t *command)
{
    uint16_t tp = command[2] + command[3] + command[4] + command[5];
    command[6] = (uint8_t)(tp % 256);  // 求和取低8位
}
```

---

## 6. 各模块详解与API

### 6.1 主程序main.c

```c
/*
 * main.c - 系统入口
 * 功能: 初始化所有硬件，创建RT-Thread线程
 */

int main(void)
{
    /* ��一��段: 硬件初始化 */
    Cba_Init();              // GPIO/按键/LED/蜂鸣器
    correspond_init();      // CAN/ZigBee/WiFi通信
    Infrared_Init();      // 红外通信
    tba_init();          // 车灯
    Readcard_daivce_Init(); // RFID读卡器
    MotrReset();          // 电机复位
    
    /* 第二阶段: 创建线程 */
    // 主任务线程 (20KB栈, 优先级11)
    thread_ptr = rt_thread_create("thread1",
                               thread_usrt_entry,
                               RT_NULL,
                               1024 * 20,
                               11,
                               10);
    
    // 摄像头线程 (10KB栈, 优先级11)
    thread1_ptr = rt_thread_create("MV1268D",
                                uart_thread_entry,
                                RT_NULL,
                                1024 * 10,
                                11,
                                10);
    
    /* 第三阶段: 启动线程 */
    if (thread_ptr != RT_NULL)
    {
        rt_thread_startup(thread1_ptr);
        rt_thread_startup(thread_ptr);
    }
    else
    {
        // 线程创建失败报警
        while (1) BEEP_bibi();
    }
    
    return RT_EOK;
}
```

### 6.2 任务通信 Task_Program.c/h

这是项目的**核心模块**，封装了与所有竞赛标志物通信的API。

#### 6.2.1 道闸控制 (地址0x03)

```c
// 使能/禁用道闸
void mk_gate_to_enable(rt_bool_t enable);
// enable = RT_TRUE  开启道闸
// enable = RT_FALSE 关闭道闸

// 设置道闸角度
void mk_gate_to_angle(uint8_t specify);
// specify = 1  抬杆
// specify = 2  降杆

// 显示车牌 (ASCII格式)
void mk_gate_to_license_plate_string("A56B43");

// 查询道闸状态 (返回RT_TRUE表示道闸已开启)
rt_bool_t mk_gate_to_get_state(void);

// 使用示例
mk_gate_to_enable(RT_TRUE);                        // 开启道闸
mk_gate_to_license_plate_string("A56B43");      // 显示车牌
```

#### 6.2.2 车库控制 (地址0x0D/0x05)

```c
// 设置车��楼层
void mk_garage_to_floor(char select, uint8_t floor);
// select = 'A' 选择A车库
// select = 'B' 选择B车库
// floor = 1-4 目标楼层

// 查询车库楼层
uint8_t mk_garage_to_response_for_floor(char select);

// 等待到达指定楼层
void mk_garage_to_wait_floor(char select, uint8_t floor);

// 使用示例
mk_garage_to_floor('A', 2);              // A车库到2层
uint8_t floor = mk_garage_to_response_for_floor('A'); // 查询A车库
```

#### 6.2.3 公交站 (地址0x06)

```c
// 设置RTC时间
void mk_busstop_to_set_rtc_time(uint8_t hour, uint8_t min, uint8_t sec);

// 设置日期
void mk_busstop_to_set_rtc_date(uint8_t year, uint8_t month, uint8_t day);

// 设置天气和温度
void mk_busstop_to_set_weather_and_temp(uint8_t weather, uint8_t temp);
// weather: 1-晴 2-雨 3-阴 4-小雪 5-小雨 6-雨夹雪
// temp: 温度值

// 播放语音 (指定)
void mk_busstop_to_voice_assign(uint8_t specify);
// specify: 1-6 对应不同语音

// 播放语音 (随机)
void mk_busstop_to_voice_random(void);

// 获取 RTC 时间/日期/天气
rt_bool_t mk_busstop_to_response_for_rtc_time(uint8_t *hour, uint8_t *min, uint8_t *sec);
rt_bool_t mk_busstop_to_response_for_rtc_date(uint8_t *year, uint8_t *month, uint8_t *day);
rt_bool_t mk_busstop_to_response_for_weather_and_temp(uint8_t *weather, uint8_t *temp);

// 语音播报
void YY1_Play_Zigbee(char *text);

// 使用示例
mk_busstop_to_set_rtc_time(12, 30, 0);      // 设置时间12:30:00
mk_busstop_to_set_weather_and_temp(1, 25);     // 晴天, 25度
mk_busstop_to_voice_assign(3);                // 播放语音3
YY1_Play_Zigbee("请前方车辆注意");          // 语音播报
```

#### 6.2.4 交通灯 (地址0x0E/0x0F/0x13/0x14)

```c
// 控制交通灯动作
void mk_trafficlight_to_action(char select);
// select = 'A'/'B'/'C'/'D'

// 获取交通灯状态
rt_bool_t mk_trafficlight_to_get_state(char select);

// 使用示例
mk_trafficlight_to_action('A');              // 交通灯A动作
rt_bool_t state = mk_trafficlight_to_get_state('A');
```

#### 6.2.5 报警台 (地址0x07)

```c
// 解锁 (发送6位密码)
void mk_alarm_to_unlock(uint8_t code1, uint8_t code2, uint8_t code3,
                    uint8_t code4, uint8_t code5, uint8_t code6);

// 修改密码
void mk_alarm_to_modify(uint8_t code1, uint8_t code2, uint8_t code3,
                     uint8_t code4, uint8_t code5, uint8_t code6);

// 获取坐标
rt_bool_t mk_alarm_to_get_coord(uint8_t *x_coord, uint8_t *y_coord);

// 使用示例
mk_alarm_to_unlock(0x03, 0x05, 0x14, 0x45, 0xDE, 0x92); // 解锁
mk_alarm_to_modify(0x01, 0x02, 0x03, 0x04, 0x05, 0x06); // 修改密码
```

#### 6.2.6 数码管显示 (地址0x04)

```c
// 显示3位数字
void mk_display_to_nixie(rt_bool_t up_down, uint8_t num1, uint8_t num2, uint8_t num3);
// up_down = RT_TRUE  上层显示
// up_down = RT_FALSE 下层显示
// num1-num3: 十六进制数 (0-15)

// 显示6位十进制数
void mk_display_to_number(rt_bool_t up_down, uint32_t num);
// num: 0-999999

// 计时器模式
void mk_display_to_mode_timer(uint8_t mode);
// mode: 0-关闭 1-计时 2-倒计时

// 显示距离 (毫米)
void mk_display_to_mode_distance(uint16_t dist);
// dist: 0-999

// 使用示例
mk_display_to_number(RT_TRUE, 12345);      // 上层显示12345
mk_display_to_mode_distance(250);          // 显示250mm
mk_display_to_mode_timer(1);               // 开启计时
```

#### 6.2.7 TFT屏幕 (地址0x0B/0x08/0x12)

```c
// 显示图像
void mk_multinfodisplay_to_image_mode(char select, uint8_t specify);
// select: 'A'/'B'/'C'  选择屏幕
// specify: 图像编号

// 显示车牌
void mk_multinfodisplay_to_license_plate_string(char select, const char *plate);

// 显示车牌 (单字符)
void mk_multinfodisplay_to_license_plate(char select, const char asc1,...);

// 显��模��
void mk_multinfodisplay_to_mode_hex(char select, uint32_t data);

// 使用示例
mk_multinfodisplay_to_image_mode('A', 2);    // A屏显示图像2
mk_multinfodisplay_to_license_plate_string('A', "A56B43");
```

### 6.3 小车控制 Car_drive.c/h

#### 6.3.1 运动操作枚举

```c
enum operator {
    left,      // 左转
    left_MP,   // 左转90度(通过路口)
    right,     // 右转
    right_MP,  // 右转90度(通过路口)
    back,      // 后退
    hf_left,   // 左转45度
    hf_right,  // 右转45度
    go,       // 前进
    no        // 停止
};
```

#### 6.3.2 综合操作函数

```c
/*
 * car_operator - 小车综合操作
 * 参数:
 *   k_turnX - 操作类型
 *   track   - 循迹次数 (在直行中执行循迹)
 *   MP      - 循迹脉冲数 (距离)
 *   go_MP   - 前进脉冲数
 */
void car_operator(enum operator k_turnX, uint8_t track, uint16_t MP, uint16_t go_MP);

// 使用示例
car_operator(go, 0, 0, 1000);      // 前进1000脉冲
car_operator(hf_left, 0, 0, 0);     // 左转45度
car_operator(left_MP, 0, 0, 0);   // 左转90度过路口
car_operator(no, 1, 2000, 0);    // 循迹2000脉冲
```

#### 6.3.3 基础运动函数

```c
// 前进
void Car_Go(int speed, int angle);
// speed: 速度 (0-255)
// angle: 目标脉冲数

// 左转
void Car_left(int speed);

// 右转
void Car_Right(int speed);

// 定点转向
void Car_Turning(uint8_t speed, int angle, uint8_t direction);

// 循迹
void Car_Track(uint16_t speed, uint16_t Angle);
void Car_Track_RFID(uint16_t speed, uint16_t Angle);

// 离开十字路口
void LeaveCrossing(void);

// 通过路口
void Cross(uint8_t direct);

// 倒车入库
void Reverse_into_the_garage(char Device);
```

#### 6.3.4 速度参数

```c
#define Go           240     // 全速前进
#define left_Speed   100     // 左转速度
#define Right_Speed  100     // 右转速度
#define go_Speed     50     // 直走速度
#define Track_Speed  50     // 循迹速度
```

### 6.4 电机控制 motr.c/h

```c
// 位置控制
void Control_Location(int short L_Location, int short R_Location, int Spend);

// 速度控制
void Control_Send(int L_Spend, int R_Spend);

// 综合控制
void Control(int L_Spend, int R_Spend);

// 电机复位
void MotrReset();

// 获取电机角度
int16_t Get_MotrAngle();

// 获取循迹数据
uint16_t Get_Host_UpTrack(uint8_t mode);
// mode: TRACK_ALL/TRACK_Q7/TRACK_H8/TRACK_L/TRACK_R
```

### 6.5 超声波测距 ultrasonic.c/h

```c
// 单次测距
int ranging_once(void);

// 多次测距取平均
int ranging_more(void);

// 去极值平均滤波
int average(int *distance);
```

### 6.6 传感器数据采集

```c
// 获取循迹传感器数据 (16路)
uint16_t track_data = Get_Host_UpTrack(TRACK_ALL);

// 读取指定位
uint16_t left = Get_Host_UpTrack(TRACK_L);   // 左侧循迹数
uint16_t right = Get_Host_UpTrack(TRACK_R); // 右侧循迹数
```

### 6.7 WiFi遥控 CarRecognition.c/h

```c
// 接收WiFi数据
char ReadWifiFofi(uint8_t *data, uint8_t len, rt_int32_t tim);

// 发送WiFi数据
void WifiWriteByte(uint8_t *data, uint8_t len);

// WiFi指令处理
void WIFI_Controls(char *data);

// 支持的控制指令:
/*
 * 0x01: 停止
 * 0x02: 前进
 * 0x03: 后退
 * 0x04: 左转
 * 0x05: 右转
 * 0x06: 循迹
 * 0x08: 左转角度
 * 0x09: 右转角度
 * 0x10: 设置前红外
 * 0x11: 设置后红外
 * 0x20: 设置车轮灯
 * 0x30: 设置蜂鸣器
 * 0xA0: 启动自动模式
 */
```

---

## 7. 任务与状态机

### 7.1 任务状态定义

系统通过全局变量 `AoutTick` 控制任务流程：

| 状态 | 功能 |
|------|------|
| 0 | 初始状态，等待指令 |
| 1 | 完整竞赛任务流程 |
| 2 | 太阳能板检测模式 |
| 3 | 光伏板模式3 |
| 4 | 光伏板模式2 |
| 5-15 | 预留 |

### 7.2 任务流程示例 (状态1)

```c
// 完整竞赛任务流程 (case 1)
case 1:
    // 1. 开启计时器
    mk_display_to_mode_timer(1);
    
    // 2. 循迹+直行到第一个点
    Car_Track_RFID(40, 700);
    Car_Go_RFID(40, 210);
    
    // 3. 右转45度
    car_operator(hf_right, 0, 0, 0);
    
    // 4. 等待15秒 (可能等待某个标记)
    rt_thread_mdelay(15000);
    
    // 5. 播放语音
    YY1_Play_Zigbee("前方非同方向路");
    
    // 6. 左转 x2 (90度)
    car_operator(hf_left, 0, 0, 0);
    car_operator(hf_left, 0, 0, 0);
    
    // 7. 修改报警台密码
    mk_alarm_to_modify(0x01, 0x02, 0x03, 0x04, 0x05, 0x06);
    
    // 8. 右转45度
    car_operator(hf_right, 0, 0, 0);
    
    // 9. 循迹
    car_operator(no, 1, 2000, 0);
    
    // 10. 前进
    car_operator(go, 0, 0, 700);
    
    // 11. 开启摄像头识别 (80秒超时)
    TICK_TIM = rt_tick_get() + 80000;
    camera(1);
    mk_multinfodisplay_to_image_mode('A', 2);
    rt_thread_mdelay(3000);
    
    // 12. 循环识别 (车牌/车辆/图形/行人)
    while (TICK_TIM > rt_tick_get()) {
        // 车牌识别
        if (PlateRecognition_blue(Plate, Type) == 1) { ... }
        // 车辆识别
        if (RecognitionCar(&moto, &bike, &sedan, &truck) == 1) { ... }
        // 图形识别
        if (RecognitionGraph(GraphData[Graph]) == 1) { ... }
        // 行人识别
        if (RecognitionPedestrianMask(&ped, &mask) == 1) { ... }
    }
    
    // 13. 显示结果
    mk_multinfodisplay_to_mode_hex('A', result);
    
    // 14. 显示车牌在道闸
    mk_gate_to_license_plate_string((char *)Plate);
    
    // 15. 语音播报
    YY1_Play_Zigbee("请前方车辆驶离");
    
    // 16. 路灯检测
    Inf_init = Light_Inf(Inf);
    
    // 17. 超声波测距
    dis = ranging_more() + 25;
    mk_display_to_mode_distance(dis);
    
    // 18. 交通灯识别
    Traffic_light_recognition('A');
    
    // 19. 关闭计时器
    mk_display_to_mode_timer(0);
    
    AoutTick++;  // 进入下一个状态
    break;
```

---

## 8. 二次开发实战

### 8.1 添加新传感器

**步骤1**: 在 `applications/Hardware/` 创建驱动文件

```c
/* my_sensor.h */
#ifndef APPLICATIONS_HARDWARE_MY_SENSOR_H_
#define APPLICATIONS_HARDWARE_MY_SENSOR_H_

#include <rtdevice.h>

int my_sensor_init(void);
int my_sensor_read(void);

#endif

/* my_sensor.c */
#include "my_sensor.h"

static struct rt_i2c_bus_device *i2c_bus = RT_NULL;

int my_sensor_init(void)
{
    /* 查找I2C总线 */
    i2c_bus = rt_i2c_bus_find("i2c1");
    if (i2c_bus == RT_NULL)
    {
        rt_kprintf("i2c1 not found!\n");
        return -RT_ERROR;
    }
    
    rt_kprintf("my_sensor init ok\n");
    return RT_EOK;
}

int my_sensor_read(void)
{
    uint8_t data[2] = {0};
    struct rt_i2c_msg msgs;
    
    msgs.addr = 0x68;       // 传感器地址
    flags = RT_I2C_WR;    // 写
    len = 1;
    buf = data;
    rt_i2c_transfer(i2c_bus, &msgs, 1);
    
    return data[0];
}
```

**步骤2**: 在 USER.h 中添加头文件

```c
#include "Hardware/my_sensor.h"
```

**步骤3**: 在 main.c 中初始化

```c
int main(void)
{
    my_sensor_init();  // 添加这行
    // ... 其他初始化
}
```

### 8.2 添加新的通信设备

在 `Task_Program.c` 中添加新设备的通信函数：

```c
/* 添加设备地址定义 */
#define MK_ADDR_NEW_DEVICE  0x15  // 新设备地址

/* 添加通信函数 */
void mk_newdevice_to_control(uint8_t cmd, uint8_t data1, uint8_t data2)
{
    __mk_zigbee_buff_reset__(0x55, MK_ADDR_NEW_DEVICE, cmd, data1, data2, 0x00, 0x00, 0xBB);
    markerJudgment(marker_global_buff);
    markerWriteByte(marker_global_buff, 8);
}

void mk_newdevice_to_query(void)
{
    __mk_zigbee_buff_reset__(0x55, MK_ADDR_NEW_DEVICE, 0x20, 0x01, 0x00, 0x00, 0x00, 0xBB);
    markerJudgment(marker_global_buff);
    markerWriteByte(marker_global_buff, 8);
}
```

在 `Task_Program.h` 中添加声明：

```c
void mk_newdevice_to_control(uint8_t cmd, uint8_t data1, uint8_t data2);
void mk_newdevice_to_query(void);
```

### 8.3 添加新的WiFi指令

在 `correspond.c` 的 `WIFI_Controls` 函数中添加：

```c
void WIFI_Controls(char *data)
{
    if (data[1] == 0xAA)
    {
        switch (data[2])
        {
        // 现有指令...
        
        case 0x99:  // 新指令: 获取超声波距离
            dis = ranging_more();
            wifi_tx_buf[0] = 0x55;
            wifi_tx_buf[1] = 0x99;
            wifi_tx_buf[2] = dis >> 8;
            wifi_tx_buf[3] = dis & 0xFF;
            WifiWriteByte(wifi_tx_buf, 4);
            break;
        }
    }
}
```

### 8.4 修改PID参数

在 `Car_drive.c` 中找到PID结构体并修改：

```c
typedef struct PIDCS_ {
    float kp;        // 比例系数
    float ki;        // 积分系数  
    float kd;        // 微分系数
    long integral;   // 积分累积
    long Last_error;  // 上次偏差
    int output;      // 输出
} PIDCS;

// 默认 PID 参数
PIDCS pid = {
    .kp = 1.0,
    .ki = 0.1,
    .kd = 0.5
};
```

### 8.5 创建新任务线程

```c
/* 新线程入口函数 */
void new_thread_entry(void *parameter)
{
    while (1)
    {
        // 读取传感器
        int sensor_value = my_sensor_read();
        
        // 处理数据
        // ...
        
        // 延时
        rt_thread_mdelay(100);
    }
}

int main(void)
{
    rt_thread_t new_thread;
    
    /* 创建新线程 */
    new_thread = rt_thread_create("new_task",
                           new_thread_entry,
                           RT_NULL,
                           1024 * 4,    // 4KB栈
                           12,           // 优先级
                           10);          // 时间片
    
    if (new_thread != RT_NULL)
        rt_thread_startup(new_thread);
}
```

### 8.6 添加新的循迹模式

```c
/* 在Car_drive.c中添加新的循迹算法 */
void Car_Track_Custom(uint16_t speed, uint16_t Angle)
{
    uint16_t TrackData = Get_Host_UpTrack(TRACK_ALL);
    
    // 自定义循迹算法
    // 例如: 加权中心法
    
    int16_t weighted_sum = 0;
    int16_t weight = -7;
    
    for (int i = 0; i < 16; i++)
    {
        if (TrackData & (1 << i))
        {
            weighted_sum += weight;
        }
        weight++;
    }
    
    // PID计算
    int output = weighted_sum;  // 简化版
    
    // 限制输出
    if (output > 50) output = 50;
    if (output < -50) output = -50;
    
    // 控制电机
    Control(speed + output, speed - output);
}
```

---

## 9. 调试与排错

### 9.1 常用FINSH命令

连接串口(115200-8-N-1)，在FINSH shell中输入：

```bash
# 列出所有线程
list_thread

# 列出信号量
list_sem

# 列出消息队列
list_mq

# 列出定时器
list_timer

# 列出内存池
list_memp

# 系统运行时间
msh />version
```

### 9.2 调试打印

```c
// 打印调试信息
rt_kprintf("Variable: %d\n", variable);

// 打印浮点数 (需开启RT_USING_DEBUG)
rt_kprintf("Float: %.2f\n", float_var);
```

### 9.3 常见问题排查

| 问题 | 可能原因 | 解决方法 |
|------|----------|----------|
| 线程创建失败 | 栈空间不足 | 增大栈大小 |
| CAN通信失败 | CAN ID不匹配 | 检查ID定义 |
| ZigBee无响应 | 供电问题 | 检查电源 |
| 电机不转 | PWM未输出 | 检查TIM配置 |
| 循迹偏移 | 传感器未校�� | ��整阈值 |
| 串口无数据 | 波特率错误 | 核对波特率 |

### 9.4 调试技巧

```c
// 在关键位置添加调试打印
rt_kprintf("DEBUG: Reached point A\n");
// 或
rt_kprintf("DEBUG: sensor = %d\n", sensor_value);

// 使用LED指示程序状态
LED1_ON();  // 到这里了
// ...
LED1_OFF();
```

---

## 10. 常见问题FAQ

### Q1: 如何切换任务模式?

**答**: 修改 USER.c 中的全局变量 `AoutTick`：

```c
AoutTick = 1;  // 执行完整任务
AoutTick = 2;  // 太阳能板检测模式
// ...
```

### Q2: 如何添加新的场地标志物?

**答**: 参考Task_Program.c中的现有实现，添加新的地址定义和通信函数。

### Q3: 循迹不准确怎么办?

**答**:
1. 调整循迹传感器的阈值
2. 修改PID参数 (kp, ki, kd)
3. 检查传感器是否清洁

### Q4: CAN通信失败如何排查?

**答**:
1. 检查CAN总线终端电阻(120Ω)
2. 确认CAN ID正确
3. 检查接线是否正确

### Q5: 如何禁用某个模块?

**答**: 在main.c中注释掉对应初始化即可：

```c
//#include "Hardware/rc522.h"  // 禁用RFID
//#include "Hardware/ultrasonic.h"  // 禁用超声波
```

---

## 附录A: 快速函数速查

### 运动控制

| 函数 | 功能 |
|------|------|
| `car_operator(go, 0, 0, 1000)` | 前进1000 |
| `car_operator(hf_left, 0, 0, 0)` | 左转45° |
| `car_operator(hf_right, 0, 0, 0)` | 右转45° |
| `car_operator(left_MP, 0, 0, 0)` | 左转90°过路口 |
| `car_operator(right_MP, 0, 0, 0)` | 右转90°过路口 |

### 通信控制

| 函数 | 功能 |
|------|------|
| `mk_gate_to_license_plate_string("A56B43")` | 道闸显示车牌 |
| `mk_garage_to_floor('A', 2)` | 设置A车库到2层 |
| `mk_busstop_to_voice_assign(3)` | 播放语音3 |
| `mk_trafficlight_to_action('A')` | 交通灯A动作 |
| `YY1_Play_Zigbee("text")` | ZigBee语音播报 |

### 传感器

| 函数 | 功能 |
|------|------|
| `ranging_more()` | 超声波测距 |
| `Get_Host_UpTrack(TRACK_ALL)` | 读取循迹 |
| `my_sensor_read()` | 读取自定义传感器 |

---

## 附录B: 引脚复用速查

```
PA0  - KEY1 / UART4_TX
PA1  - KEY2 / UART4_RX  
PA9  - UART1_TX (调试)
PA10 - UART1_RX (调试)
PA12 - CAN1_TX
PA13 - CAN1_RX
PB6  - I2C1_SCL
PB7  - I2C1_SDA
PC6  - UART6_TX (摄像头)
PC7  - UART6_RX (摄像头)
PC12 - UART5_TX (ZigBee)
PD2  - UART5_RX (ZigBee)
```

---

**文档版本**: 2.0  
**更新时间**: 2024年  
**作者**: lzh28  
**说明**: 本文档为二次开发指南，适合学习和扩展项目功能使用