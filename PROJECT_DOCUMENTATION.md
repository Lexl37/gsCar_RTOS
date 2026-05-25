# 智能小车RTOS控制系统项目说明文档

## 目录
1. [项目概述](#1-项目概述)
2. [系统架构](#2-系统架构)
3. [目录结构](#3-目录结构)
4. [核心模块详解](#4-核心模块详解)
5. [通信系统](#5-通信系统)
6. [传感器与执行器](#6-传感器与执行器)
7. [任务系统](#7-任务系统)
8. [算法模块](#8-算法模块)
9. [二次开发指南](#9-二次开发指南)
10. [配置与编译](#10-配置与编译)

---

## 1. 项目概述

### 1.1 项目简介

本项目是基于**RT-Thread RTOS**的智能小车控制系统，专为智能车竞赛设计。系统运行于**STM32F407IG**微控制器，实现了多传感器数据采集、多协议通信、智能控制决策等功能。

### 1.2 技术栈

| 类别 | 技术选型 |
|------|----------|
| RTOS | RT-Thread 4.0.3 |
| MCU | STM32F407IG (Cortex-M4, 168MHz) |
| 通信协议 | CAN、ZigBee、WiFi、红外 |
| 传感器 | 循迹传感器、RFID读卡器、超声波测距、陀螺仪等 |
| 驱动 | STM32 HAL Driver |

### 1.3 主要功能

- 循迹导航与路径规划
- RFID标签识别与处理
- 多协议无线通信
- 超声波测距与避障
- 电机PWM控制与PID调速
- 与竞赛场地标志物通信

---

## 2. 系统架构

### 2.1 整体架构图

```
┌─────────────────────────────────────────────────────────────────┐
│                        应用层 (Applications)                     │
├─────────────────────────────────────────────────────────────────┤
│  main.c        │ Task_Program.c  │ Car_drive.c  │ CarRecognition.c │
│  (主程序/任务)  │ (任务通信系统)  │ (小车控制)   │ (WiFi通信处理)    │
├─────────────────────────────────────────────────────────────────┤
│                        硬件抽象层 (Hardware)                     │
├─────────────────────────────────────────────────────────────────┤
│  CBA.c (GPIO)   │ motr.c (电机)  │ ultrasonic.c (超声波)        │
│  correspond.c   │ infrared.c (红外) │ rc522.c (RFID)            │
│  (CAN通信)      │ TY_901S.c (陀螺仪) │ ATK_MV1268D.c (摄像头)     │
├─────────────────────────────────────────────────────────────────┤
│                        算法层 (Algorithm)                         │
├─────────────────────────────────────────────────────────────────┤
│  algorithm.c (字符串处理、RFID解析、数学运算等)                    │
├─────────────────────────────────────────────────────────────────┤
│                        驱动层 (Drivers)                          │
├─────────────────────────────────────────────────────────────────┤
│  stm32f4xx_hal_driver / RT-Thread 设备驱动                       │
├─────────────────────────────────────────────────────────────────┤
│                        RT-Thread 内核                            │
├─────────────────────────────────────────────────────────────────┤
│  线程管理 │ 调度器 │ IPC (信号量/消息队列/邮箱) │ 内存管理 │ 设备驱动   │
└─────────────────────────────────────────────────────────────────┘
```

### 2.2 任务架构

系统创建了以下RT-Thread线程：

| 线程名 | 优先级 | 栈大小 | 功能描述 |
|--------|--------|--------|----------|
| thread1 | 11 | 20KB | 主任务处理线程 |
| MV1268D | 11 | 10KB | 摄像头数据处理线程 |
| can_rx | 10 | 2KB | CAN总线数据接收线程 |
| tshell | 20 | 4KB | FINSH调试Shell |

---

## 3. 目录结构

```
Car_RTOS/
├── applications/              # 应用层代码
│   ├── main.c                # 主程序入口
│   ├── USER.h                # 全局头文件引用
│   ├── Task_Program.c/h      # 任务通信协议实现
│   ├── Task_Program.h        # 任务API接口声明
│   ├── Car_drive.c/h        # 小车运动控制
│   ├── CarRecognition.c/h    # WiFi/通信数据处理
│   └── Hardware/             # 硬件驱动
│       ├── CBA.c/h           # GPIO按键/LED/蜂鸣器
│       ├── correspond.c/h    # CAN通信/ZigBee/WiFi
│       ├── motr.c/h         # 电机控制
│       ├── ultrasonic.c/h   # 超声波测距
│       ├── Infrared.c/h     # 红外通信
│       ├── rc522.c/h       # RFID读卡器
│       ├── TY_901S.c/h     # 陀螺仪
│       ├── ATK_MV1268D.c/h # 串口摄像头
│       ├── delay.c/h       # 延时函数
│       ├── tba.c/h         # 车灯/蜂鸣器控制
│       └── voice.c/h       # 语音模块
├── algorithm/                # 算法模块
│   ├── algorithm.c          # 基础算法实现
│   └── algorithm.h          # 算法API声明
├── drivers/                  # 驱动层
│   ├── board.c/h            # 板级初始化
│   ├── drv_*.c              # RT-Thread设备驱动
│   └── include/             # 驱动头文件
├── rt-thread/               # RT-Thread内核源码
├── libraries/               # STM32 HAL库
│   ├── CMSIS/              # CMSIS标准
│   └── STM32F4xx_HAL_Driver/ # HAL驱动
├── cubemx/                 # CubeMX生成代码
├── packages/               # RT-Thread软件包
│   └── bh1750-latest/      # 光照传感器
├── linkscripts/            # 链接脚本
├── rtconfig.h              # RT-Thread配置
├── rtconfig.py             # 配置脚本
└── Kconfig                 # Kconfig配置
```

---

## 4. 核心模块详解

### 4.1 主程序入口 (main.c)

```c
int main(void)
{
    // 硬件初始化
    Cba_Init();                    // 按键/LED/蜂鸣器初始化
    correspond_init();              // CAN/通信初始化
    Infrared_Init();                // 红外初始化
    tba_init();                     // 车灯初始化
    Readcard_daivce_Init();        // RFID读卡器初始化
    MotrReset();                   // 电机复位
    
    // 创建RT-Thread线程
    thread_ptr = rt_thread_create("thread1", thread_usrt_entry, RT_NULL, 1024 * 20, 11, 10);
    thread1_ptr = rt_thread_create("MV1268D", uart_thread_entry, RT_NULL, 1024 * 10, 11, 10);
    
    // 启动线程
    rt_thread_startup(thread_ptr);
    rt_thread_startup(thread1_ptr);
    
    return RT_EOK;
}
```

### 4.2 任务通信系统 (Task_Program.c/h)

这是项目的核心模块，提供了与竞赛场地各种标志物（Marker）通信的API接口。

#### 通信协议格式
```
[0x55] [目标地址] [功能码] [数据1] [数据2] [数据3] [校验和] [0xBB]
  帧头    设备地址   功能码    数据域              校验         帧尾
```

#### 主要功能模块

| 功能模块 | 地址 | 功能描述 |
|----------|------|----------|
| 车辆通信 | 0x01/0x02 | 小车间的数据传输 |
| 道闸 | 0x03 | 控制抬杆/显示车牌 |
| 数码管显示 | 0x04 | LED数码管显示 |
| 车库A | 0x0D | A车库楼层控制 |
| 车库B | 0x05 | B车库楼层控制 |
| 公交站 | 0x06 | 语音播报/RTC/天气 |
| 报警台 | 0x07 | 密码锁控制 |
| 信息显示屏 | 0x0B/0x08/0x12 | TFT屏幕显示 |
| 无线充电 | 0x10 | 充电桩控制 |
| ETC系统 | 0x0C | 高速ETC栏杆 |
| 交通灯A-D | 0x0E/0x0F/0x13/0x14 | 红绿灯控制 |
| 特殊地形 | 0x10 | 特殊地形检测 |
| 路灯 | (ZigBee) | 路灯控制 |

#### 核心API示例

```c
// 道闸控制
void mk_gate_to_enable(rt_bool_t enable);       // 使能/禁用道闸
void mk_gate_to_angle(uint8_t specify);         // 设置道闸角度
void mk_gate_to_license_plate_string("A56B43"); // 显示车牌

// 车库控制
void mk_garage_to_floor('A', 2);                // 设置A车库到2层
uint8_t mk_garage_to_response_for_floor('A');   // 获取A车库当前层

// 公交站
void mk_busstop_to_set_rtc_time(12, 30, 0);     // 设置时间12:30:00
void mk_busstop_to_voice_assign(3);             // 播放指定语音

// 交通灯
void mk_trafficlight_to_action('A');            // 控制交通灯A动作
rt_bool_t mk_trafficlight_to_get_state('A');   // 获取交通灯状态

// 报警台
void mk_alarm_to_unlock(0x03, 0x05, 0x14, 0x45, 0xDE, 0x92); // 解锁
rt_bool_t mk_alarm_to_get_coord(&x, &y);       // 获取坐标
```

### 4.3 小车控制 (Car_drive.c/h)

#### 运动控制函数

```c
// 基础运动
void Car_Go(int speed, int angle);              // 前进
void Car_left(int speed);                        // 左转
void Car_Right(int speed);                       // 右转
void Car_Turning(uint8_t speed, int angle, uint8_t direction); // 定点转向

// 循迹控制
void Car_Track(uint16_t speed, uint16_t Angle); // 循迹行驶
void Car_Track_RFID(uint16_t speed, uint16_t Angle); // RFID循迹

// 特殊动作
void LeaveCrossing(void);                        // 离开十字路口
void Cross(uint8_t direct);                     // 通过路口
void Reverse_into_the_garage(char Device);       // 倒车入库

// PID控制
typedef struct PIDCS_ {
    float kp, ki, kd;
    long integral, Last_error;
    int output;
} PIDCS;
```

#### 速度参数定义

```c
#define Go           240     // 全速前进十路径距离
#define left_Speed   100     // 全速左转速度
#define Right_Speed  100     // 全速右转速度
#define go_Speed     50      // 全速直走速度
#define Track_Speed  50      // 全速循迹速度
```

---

## 5. 通信系统

### 5.1 CAN总线通信 (correspond.c/h)

CAN是系统的主干通信网络，用于连接电机驱动、传感器和无线通信模块。

#### CAN ID定义

| CAN ID | 功能 | 用途 |
|--------|------|------|
| 0x020 | 电机角度 | 接收编码器角度 |
| 0x0E7 | 循迹数据 | 接收循迹传感器数据 |
| 0x2A0 | ZigBee | ZigBee无线通信 |
| 0x280 | WiFi | WiFi无线通信 |
| 0x3C0 | 调试 | 调试信息输出 |

#### 核心函数

```c
// 初始化CAN通信
void correspond_init(void);

// CAN发送数据
uint8_t CanDrv_TxData(uint8_t *tbuf, uint8_t len, uint32_t sid);

// 获取电机角度
int16_t Get_MotrAngle();

// 获取循迹数据
uint16_t Get_Host_UpTrack(uint8_t mode);
// 参数: TRACK_ALL/TRACK_Q7/TRACK_H8/TRACK_L/TRACK_R
```

### 5.2 ZigBee无线通信

ZigBee用于与场地标志物通信，采用自定义协议帧格式。

#### 通信帧格式
```
0x55 | 目标地址 | 功能码 | 数据1 | 数据2 | 数据3 | 校验和 | 0xBB
```

#### 发送函数

```c
// 发送ZigBee数据
void markerWriteByte(uint8_t *data, uint8_t len);

// 测试ZigBee发送
void Test_Zigbee(uint8_t Head, uint8_t Pri, uint8_t Sec1, uint8_t Sec2, uint8_t Sec3);
```

### 5.3 WiFi通信 (CarRecognition.c/h)

WiFi模块用于接收上位机/手机APP的遥控指令。

#### 核心函数

```c
// WiFi数据接收
char ReadWifiFofi(uint8_t *data, uint8_t len, rt_int32_t tim);

// WiFi数据发送
void WifiWriteByte(uint8_t *data, uint8_t len);

// WiFi控制指令处理
void WIFI_Controls(char *data);

// 支持的指令:
/*
  0x01: 停止
  0x02: 前进
  0x03: 后退
  0x04: 左转
  0x05: 右转
  0x06: 循迹
  0x08: 左转角度
  0x09: 右转角度
  0x10: 设置前红外
  0x11: 设置后红外
  0x12: 发送红外信号
  0x20: 设置车轮灯
  0x30: 设置蜂鸣器
  0x61-63: 路灯控制
  0xA0: 启动自动模式
*/
```

### 5.4 红外通信 (Infrared.c/h)

红外用于与报警台通信。

```c
// 红外初始化
void Infrared_Init(void);

// 发送红外信号
void Infrared_Send(uint8_t *data, uint8_t len);
```

---

## 6. 传感器与执行器

### 6.1 电机控制 (motr.c/h)

```c
// 位置控制
void Control_Location(int short L_Location, int short R_Location, int Spend);

// 速度控制
void Control_Send(int L_Spend, int R_Spend);

// 综合控制
void Control(int L_Spend, int R_Spend);

// 电机复位
void MotrReset();

// 获取循迹数据
uint16_t Get_Host_UpTrack(uint8_t mode);
```

### 6.2 超声波测距 (ultrasonic.c/h)

```c
// 单次测距
int ranging_once(void);

// 多次测距取平均
int ranging_more(void);

// 去极值平均滤波
int average(int *distance);
```

### 6.3 RFID读卡器 (rc522.c/h)

```c
// 读卡初始化
void Readcard_daivce_Init();

// 读卡操作（需要查看具体实现）
```

### 6.4 陀螺仪 (TY_901S.c/h)

用于获取小车角度和姿态信息。

### 6.5 摄像头 (ATK_MV1268D.c/h)

串口摄像头，用于图像识别相关功能。

### 6.6 GPIO外设 (CBA.c/h)

```c
// 按键引脚
extern rt_base_t pin_KEY1, pin_KEY2, pin_KEY3, pin_KEY4;

// LED引脚
extern rt_base_t pin_LED1, pin_LED2, pin_LED3, pin_LED4;

// 蜂鸣器
extern rt_base_t pin_BEEP;

// 宏定义
#define LED1_ON()  rt_pin_write(pin_LED1, PIN_HIGH);
#define LED1_OFF() rt_pin_write(pin_LED1, PIN_LOW);
#define KEY1()     rt_pin_read(pin_KEY1)

// 初始化
void Cba_Init();

// 按键读取
char KEY_READ();
```

---

## 7. 任务系统

### 7.1 主任务线程 (thread_usrt_entry)

主任务线程处理主要的控制逻辑，包括：
- 传感器数据采集
- 决策逻辑执行
- 与标志物通信协调

### 7.2 摄像头线程 (uart_thread_entry)

处理串口摄像头的数据接收和解析。

### 7.3 CAN接收线程

后台运行的CAN数据接收线程，处理CAN总线上的所有数据。

---

## 8. 算法模块

### 8.1 基础算法 (algorithm.c/h)

```c
// 进制转换
int to_hex(int dec);              // 10进制转16进制
int to_dec(int hex);              // 16进制转10进制

// 字符判断
int is_upper(const char asc);     // 是否大写
int is_lower(const char asc);     // 是否小写
int is_number(const char asc);    // 是否数字
int is_hex(const char chr);       // 是否16进制
int is_prime(int n);              // 是否素数

// 字符串处理
char *str_get_internal_sub(const char *__s, char *buf, ...);
char* str_replace_sub(char *__s, const char *olds, const char *news);
char* str_del_sub(char *__s, const char *sub);

// RFID处理
void GET_valid_RFID(char *RFID, char *output);
int rfid_card_handle_task4(char *infoA, char *infoB);
void rfid_card_handle_task11(char *card1, char *card2_1, char *card2_2, int *x, int *z);
```

---

## 9. 二次开发指南

### 9.1 添加新的传感器

1. 在`applications/Hardware/`目录创建驱动文件
2. 实现初始化和数据读取函数
3. 在`main.c`的初始化序列中添加初始化调用

示例：
```c
// 1. 创建 my_sensor.h
#ifndef APPLICATIONS_HARDWARE_MY_SENSOR_H_
#define APPLICATIONS_HARDWARE_MY_SENSOR_H_

int my_sensor_init(void);
int my_sensor_read(void);

#endif

// 2. 实现驱动
#include "my_sensor.h"
int my_sensor_init(void) {
    // 初始化代码
}

int my_sensor_read(void) {
    // 读取数据
}

// 3. 在main.c中调用
int main(void) {
    // ... 其他初始化
    my_sensor_init();
    // ...
}
```

### 9.2 添加新的通信协议

在`Task_Program.c`中添加新的通信函数：

```c
// 示例：添加新设备通信
void mk_newdevice_control(uint8_t cmd, uint8_t data)
{
    __mk_zigbee_buff_reset__(0x55, MK_ADDR_NEW_DEVICE, cmd, data, 0x00, 0x00, 0x00, 0xBB);
    markerJudgment(marker_global_buff);
    markerWriteByte(marker_global_buff, 8);
}
```

### 9.3 添加新的控制任务

1. 在`Task_Program.h`中声明函数
2. 在`Task_Program.c`中实现
3. 在主线程或新线程中调用

### 9.4 修改PID参数

在`Car_drive.c`中修改PID结构体参数：

```c
PIDCS pid = {
    .kp = 1.0,    // 比例系数
    .ki = 0.1,    // 积分系数
    .kd = 0.5     // 微分系数
};
```

### 9.5 添加新的WiFi控制指令

在`correspond.c`的`WIFI_Controls`函数中添加：

```c
void WIFI_Controls(char *data)
{
    if (data[1] == 0xAA)
    {
        switch (data[2])
        {
        // 现有case...
        
        case 0x99:  // 新指令
            // 执行新功能
            break;
        }
    }
}
```

---

## 10. 配置与编译

### 10.1 RT-Thread配置 (rtconfig.h)

主要配置项：
- `RT_TICK_PER_SECOND`: 系统时钟节拍(1000)
- `RT_THREAD_PRIORITY_MAX`: 最大优先级(32)
- `RT_USING_SEMAPHORE/MUTEX/EVENT/MAILBOX/MESSAGEQUEUE`: IPC配置
- `RT_USING_CAN/SERIAL/I2C/PIN/ADC/SENSOR`: 设备驱动
- `RT_USING_FINSH`: 命令行Shell

### 10.2 编译方法

使用SCons构建：
```bash
scons
```

或使用Eclipse/GCC环境（项目已配置.cproject）

### 10.3 调试

连接串口终端（波特率115200），使用FINSH命令调试：
- `list_thread`: 列出所有线程
- `list_sem`: 列出信号量
- `list_mq`: 列出消息队列

---

## 附录

### A. CAN ID速查表

| ID | 设备 | 功能 |
|----|------|------|
| 0x020 | 电机驱动 | 电机角度回传 |
| 0x0E7 | 循迹模块 | 循迹传感器数据 |
| 0x2A0 | ZigBee | 无线通信 |
| 0x280 | WiFi模块 | 遥控指令 |
| 0x3C0 | 调试串口 | 日志输出 |

### B. ZigBee地址速查表

| 地址 | 设备 |
|------|------|
| 0x01 | 车模主设备 |
| 0x02 | 车模从设备 |
| 0x03 | 道闸 |
| 0x04 | 数码管显示 |
| 0x05 | 车库B |
| 0x06 | 公交站 |
| 0x07 | 报警台 |
| 0x08 | 信息显示B |
| 0x0A | 无线充电 |
| 0x0B | 信息显示A |
| 0x0C | ETC系统 |
| 0x0D | 车库A |
| 0x0E | 交通灯A |
| 0x0F | 交通灯B |
| 0x10 | 特殊地形 |
| 0x12 | 信息显示C |
| 0x13 | 交通灯C |
| 0x14 | 交通灯D |

### C. 常用宏定义

```c
// 循迹模式
#define TRACK_Q7  7   // 前7位循迹
#define TRACK_H8  8   // 后8位循迹
#define TRACK_ALL 0   // 全部循迹
#define TRACK_L   1   // 左侧循迹点数
#define TRACK_R   2   // 右侧循迹点数

// 电机控制
#define left_45  0    // 左转45度
#define right_45 1    // 右转45度
#define left_90  2    // 左转90度
#define right_90 3    // 右转90度
```

---

**文档版本**: 1.0  
**更新时间**: 2024年  
**项目维护者**: lzh28