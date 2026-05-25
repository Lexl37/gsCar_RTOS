# ESP32 WiFi模块固件 - STA客户端模式完整实现

## 一、硬件连接架构

```
  ┌───────────┐    UART2(PA3/PA2)     ┌──────────────┐
  │  STM32    │◄─────────────────────►│    ESP32     │
  │  F407     │   115200 8N1          │  WiFi模块    │
  └───────────┘                       └────┬─────────┘
                                           │
                                      WiFi STA模式
                                           │
                                    ┌──────┴──────┐
                                    │   路由器     │
                                    │ 192.168.1.1 │
                                    └──────┬──────┘
                                           │
                                    ┌──────┴──────┐
                                    │ 安卓/PC上位机│
                                    │ 192.168.1.50│(服务端)
                                    └─────────────┘
```

## 二、通信协议帧格式 (与STM32侧完全对应)

```
┌──────┬──────────┬────────┬──────┬──────┬──────┬──────┬──────┐
│ 0x55 │ 目标地址  │ 功能码  │ D1  │ D2  │ D3  │校验和│ 0xBB │
├──────┼──────────┼────────┼──────┼──────┼──────┼──────┼──────┤
│ 帧头  │ 地址     │ 命令    │ 数据域              │校验 │ 帧尾 │
└──────┴──────────┴────────┴──────┴──────┴──────┴──────┴──────┘

地址定义:
  0x01 = 主车地址(来自STM32)
  0x03 = 安卓上位机地址(STM32发给安卓时的目标地址)
  0xAA = 安卓上位机发给主车的控制指令(前进/后退等)
  0xBB = 安卓上位机发给主车的光伏板指令
  0xCC = 客户端模式下主车发给上位机的请求
```

## 三、ESP32固件完整代码

### 文件: esp32_sta_client.ino (Arduino框架)

```cpp
/*
 * esp32_sta_client.ino
 * ESP32 WiFi模块固件 - STA客户端模式
 * 功能:
 *   1. 连接WiFi路由器(DHCP获取IP)
 *   2. 作为客户端主动连接上位机服务器
 *   3. 桥接STM32 UART ↔ WiFi TCP/UDP
 */

#include <WiFi.h>
#include <WiFiClient.h>

// ==================== WiFi配置 ====================
const char* WIFI_SSID     = "YourRouterSSID";      // 路由器SSID
const char* WIFI_PASSWORD = "YourRouterPassword";  // 路由器密码

// 上位机服务器配置
const char* SERVER_IP   = "192.168.1.50";  // 安卓/PC上位机的IP(固定或DHCP分配)
const uint16_t SERVER_PORT = 8888;         // 通信端口

// 备用: 通过UDP广播发现服务器
const uint16_t UDP_PORT  = 8889;

// ==================== 串口配置 ====================
#define STM32_SERIAL  Serial2          // ESP32 HardwareSerial2
#define STM32_BAUDRATE 115200          // 与STM32 UART2一致
#define STM32_RX_PIN   16              // ESP32 GPIO16 ← STM32 TX
#define STM32_TX_PIN   17              // ESP32 GPIO17 → STM32 RX

// ==================== 协议常量 ====================
#define FRAME_HEAD     0x55
#define FRAME_TAIL     0xBB
#define WIFI_BUF_SIZE  256             // TCP接收缓冲

// ==================== 全局变量 ====================
static WiFiClient tcpClient;           // TCP客户端
static WiFiUDP    udpClient;           // UDP客户端(用于发现服务器)
static uint8_t    stm32_rx_buf[WIFI_BUF_SIZE];  // STM32→WiFi转发缓冲
static uint8_t    wifi_rx_buf[WIFI_BUF_SIZE];   // WiFi→STM32转发缓冲
static uint16_t   stm32_rx_len = 0;
static bool       server_connected = false;
static unsigned long last_reconnect = 0;

// ==================== 初始化 ====================
void setup()
{
    // 1. 初始化调试串口
    Serial.begin(115200);
    Serial.println("\n[ESP32] 启动 - STA客户端模式");

    // 2. 初始化与STM32的通信串口
    Serial2.begin(STM32_BAUDRATE, SERIAL_8N1, STM32_RX_PIN, STM32_TX_PIN);
    Serial.println("[ESP32] STM32 UART2 初始化完成 (115200 8N1)");

    // 3. 连接WiFi路由器 (DHCP获取IP)
    WiFi.mode(WIFI_STA);              // 【关键】设置为STA客户端模式
    WiFi.begin(WIFI_SSID, WIFI_PASSWORD);

    Serial.printf("[ESP32] 正在连接WiFi: %s", WIFI_SSID);
    int retry = 0;
    while (WiFi.status() != WL_CONNECTED && retry < 30)
    {
        delay(500);
        Serial.print(".");
        retry++;
    }

    if (WiFi.status() == WL_CONNECTED)
    {
        Serial.println("\n[ESP32] WiFi连接成功!");
        Serial.printf("[ESP32] 本机IP: %s\n", WiFi.localIP().toString().c_str());
        Serial.printf("[ESP32] 网关IP: %s\n", WiFi.gatewayIP().toString().c_str());
        Serial.printf("[ESP32] 子网掩码: %s\n", WiFi.subnetMask().toString().c_str());

        // 4. 连接上位机TCP服务器
        connectToServer();
    }
    else
    {
        Serial.println("\n[ESP32] WiFi连接失败! 检查SSID/密码");
    }
}

// ==================== 主循环 ====================
void loop()
{
    // ==== 1. 维护TCP连接 ====
    if (!tcpClient.connected())
    {
        // 断线重连(每5秒尝试一次)
        if (millis() - last_reconnect > 5000)
        {
            last_reconnect = millis();
            Serial.println("[ESP32] TCP断开, 尝试重连...");
            connectToServer();
        }
    }

    // ==== 2. 读取STM32串口数据 → 转发到WiFi TCP ====
    while (Serial2.available() && stm32_rx_len < WIFI_BUF_SIZE)
    {
        stm32_rx_buf[stm32_rx_len++] = Serial2.read();
    }

    // 收到一帧完整数据就转发
    if (stm32_rx_len > 0)
    {
        // 检查帧完整性(帧头0x55 + 帧尾0xBB)
        if (stm32_rx_buf[0] == FRAME_HEAD &&
            stm32_rx_len >= 8 &&
            stm32_rx_buf[7] == FRAME_TAIL)
        {
            if (tcpClient.connected())
            {
                // 转发给上位机服务器
                tcpClient.write(stm32_rx_buf, stm32_rx_len);
                tcpClient.flush();

                // 调试打印
                Serial.printf("[STM32→WiFi] len=%d cmd=0x%02X dst=0x%02X\n",
                              stm32_rx_len, stm32_rx_buf[2], stm32_rx_buf[1]);
            }
            else
            {
                Serial.println("[STM32→WiFi] TCP未连接, 丢弃数据");
            }
            stm32_rx_len = 0;  // 重置缓冲
        }
        else if (stm32_rx_len >= WIFI_BUF_SIZE)
        {
            stm32_rx_len = 0;  // 溢出保护
        }
    }

    // ==== 3. 读取WiFi TCP数据 → 转发到STM32串口 ====
    if (tcpClient.connected() && tcpClient.available())
    {
        uint16_t len = tcpClient.read(wifi_rx_buf, WIFI_BUF_SIZE);

        if (len > 0)
        {
            // 转发给STM32
            Serial2.write(wifi_rx_buf, len);
            Serial2.flush();

            // 调试打印
            if (len >= 8 && wifi_rx_buf[0] == FRAME_HEAD)
            {
                Serial.printf("[WiFi→STM32] len=%d cmd=0x%02X dst=0x%02X\n",
                              len, wifi_rx_buf[2], wifi_rx_buf[1]);
            }
            else
            {
                Serial.printf("[WiFi→STM32] len=%d (非帧数据)\n", len);
            }
        }
    }

    delay(1);  // 避免看门狗超时
}

// ==================== 连接上位机服务器 ====================
void connectToServer()
{
    if (tcpClient.connected())
    {
        tcpClient.stop();
        delay(100);
    }

    Serial.printf("[ESP32] 正在连接上位机 %s:%d ...\n", SERVER_IP, SERVER_PORT);

    if (tcpClient.connect(SERVER_IP, SERVER_PORT, 5000))  // 5秒超时
    {
        server_connected = true;
        Serial.println("[ESP32] TCP连接成功!");

        // 连接成功后,通知STM32
        sendStatusToSTM32(0x01);  // 0x01 = 已连接
    }
    else
    {
        server_connected = false;
        Serial.println("[ESP32] TCP连接失败! 检查上位机是否启动");
    }
}

// ==================== 向STM32发送状态通知 ====================
void sendStatusToSTM32(uint8_t status)
{
    uint8_t status_frame[8] = {
        0x55,       // [0] 帧头
        0x01,       // [1] 目标地址 = STM32主车
        0xF0,       // [2] 功能码 = ESP32状态通知
        status,     // [3] 状态: 0=断开 1=已连接
        0x00,       // [4]
        0x00,       // [5]
        0x00,       // [6] 校验和 (下面重新计算)
        0xBB        // [7] 帧尾
    };
    // 计算校验和
    status_frame[6] = (status_frame[2] + status_frame[3] +
                       status_frame[4] + status_frame[5]) % 256;

    Serial2.write(status_frame, 8);
    Serial2.flush();

    Serial.printf("[ESP32→STM32] 状态通知: %s\n",
                  status == 0x01 ? "已连接" : "已断开");
}
```

---

## 四、ESP32 STA模式关键配置说明

### 4.1 修改你的参数

```cpp
// ====== 必须修改 ======
const char* WIFI_SSID     = "你的WiFi名";
const char* WIFI_PASSWORD = "你的WiFi密码";
const char* SERVER_IP     = "192.168.1.50";  // 上位机的IP(固定IP或DHCP保留地址)

// ====== 按需修改 ======
const uint16_t SERVER_PORT = 8888;
```

### 4.2 AP模式 vs STA模式 对比

```cpp
// 【改造前 - AP模式】
WiFi.mode(WIFI_AP);                       // ESP32自己当热点
WiFi.softAP("ESP32_Car", "12345678");     // SSID=ESP32_Car
// ESP32 IP固定: 192.168.4.1
// 安卓手机连热点 → 安卓是客户端

// 【改造后 - STA模式】
WiFi.mode(WIFI_STA);                      // ESP32连路由器
WiFi.begin("RouterSSID", "password");     // 连WiFi
// ESP32 IP由路由器DHCP分配,如 192.168.1.100
// ESP32主动连上位机 → ESP32是客户端
```

### 4.3 获取ESP32分配到的IP

```cpp
Serial.printf("本机IP: %s\n", WiFi.localIP().toString().c_str());
// 输出: 本机IP: 192.168.1.100

// 也可以设置静态IP(如果需要固定IP):
IPAddress local_IP(192, 168, 1, 99);
IPAddress gateway(192, 168, 1, 1);
IPAddress subnet(255, 255, 255, 0);
WiFi.config(local_IP, gateway, subnet);
WiFi.begin(SSID, PASSWORD);
```

---

## 五、数据流完整路径

```
【STM32主动上报】
USER.c: WifiWriteByte(data, 8)
    → STM32 UART2 TX 发送8字节帧
        → ESP32 Serial2 RX 接收
            → tcpClient.write() 写入TCP
                → WiFi路由器
                    → 上位机(192.168.1.50:8888) 收到帧


【上位机下发指令】
上位机 → tcpClient.send(frame)
    → WiFi路由器
        → ESP32 tcpClient.read() 接收
            → Serial2.write() 写入STM32串口
                → STM32 UART2 RX 接收 → Can_WifiRx_Check()
                    → WIFI_Controls() 执行控制指令
```

---

## 六、STM32侧配合改动

在 `CarRecognition.h` 中添加ESP32状态回调:

```c
// CarRecognition.h
typedef void (*esp32_status_callback)(uint8_t status);
void esp32_set_status_callback(esp32_status_callback cb);
```

在 `CarRecognition.c` 中添加ESP32状态处理:

```c
// CarRecognition.c
static esp32_status_callback status_cb = NULL;

void esp32_set_status_callback(esp32_status_callback cb)
{
    status_cb = cb;
}

// 在Can_WifiRx_Save中添加ESP32状态帧处理
// if (data[1] == 0x01 && data[2] == 0xF0)
// {
//     if (status_cb) status_cb(data[3]);  // 通知上位连接状态
// }
```

---

## 七、编译与烧录

```bash
# 1. 安装ESP32 Arduino核心
# Arduino IDE → 首选项 → 附加开发板管理器URL:
# https://espressif.github.io/arduino-esp32/package_esp32_index.json

# 2. 选择开发板: ESP32 Dev Module

# 3. 修改代码中的 SSID/PASSWORD/SERVER_IP

# 4. 编译上传

# 5. 打开串口监视器(115200), 观察输出:
# [ESP32] 启动 - STA客户端模式
# [ESP32] 本机IP: 192.168.1.100
# [ESP32] TCP连接成功!
```

---

**总结**: ESP32固件的核心改动只有一行 —— `WiFi.mode(WIFI_STA)`，其余都是TCP桥接转发逻辑。STM32侧完全不用改。
