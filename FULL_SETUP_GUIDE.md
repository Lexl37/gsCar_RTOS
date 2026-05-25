# 完整添加过程: STM32F103VC + W5500 + LAN广播通信

---

## 前置准备

### 硬件确认

```
STM32F103VC       W5500模块           HY951180A          HLK-RM08K
  SPI1_SCK  PA5 ─► SCLK
  SPI1_MISO PA6 ◄─ MISO
  SPI1_MOSI PA7 ─► MOSI
  SPI1_NSS  PA4 ─► SCS                RJ45 ──────► 网线 ──► LAN口
  GPIO      PB0 ─► RST
  GPIO      PB1 ◄─ INT (可不接)
```

> **检查**: 你的硬件接线是否和上面一致？不一致的话记下来，后面要改。

### 软件确认

- [ ] 安装了 RT-Thread env 工具 或 Python + SCons
- [ ] 有串口终端工具 (MobaXterm / Putty / SecureCRT)
- [ ] W5500 网线已插入 HLK-RM08K 的 LAN 口
- [ ] HLK-RM08K 已上电

---

## 第一步：打开 menuconfig 启用组件

在工程根目录打开命令行，输入：

```bash
scons --menuconfig
```

你会看到一个蓝底白字的菜单界面。按以下顺序操作：

### 1.1 启用 SAL 套接字层

```
RT-Thread Components  ──►
  Network  ──►
    Socket abstraction layer  ──►  按 空格键 选中 [*]
      [*] Enable BSD socket API
      [*] Enable lwIP stack
```

### 1.2 启用 lwIP 协议栈

返回 `Network` 菜单，进入 `light weight TCP/IP stack`：

```
RT-Thread Components  ──►
  Network  ──►
    light weight TCP/IP stack  ──►  按 空格键 选中 [*]
      Select lwIP version  ──►  选 lwIP v2.1.2
      [*] Enable UDP
      [*] Enable ICMP
      [*] Enable DHCP (or Static IP)
      [*] Enable IGMP
```

进入 `Static IPv4 Address` 子菜单，设置静态 IP（DHCP 失败时的备用值）：

```
      (192.168.16.100)  Static IP address
      (192.168.16.1)    Gateway IP address
      (255.255.255.0)   Subnet mask
```

> 操作：用方向键移到括号内 → 回车 → 输入 → 回车确认

### 1.3 启用 WIZnet (W5500) 驱动

```
RT-Thread online packages  ──►
  IoT - internet of things  ──►
    [*] WIZnet  ──►  按 空格键 选中
      Select WIZnet Chip  ──►  选 W5500
      Select SPI device name  ──►  填写 "spi10"
      Select SPI bus name  ──►  填写 "spi1"
      (26) Reset PIN number
      (27) IRQ PIN number
```

> 如果你的 RST 接的不是 GET_PIN(B,0)=16，这里填你实际的 PIN 号

### 1.4 启用 SPI 驱动

```
RT-Thread Components  ──►
  Device Drivers  ──►
    [*] Using SPI Bus
    [*] Using SPI1
```

### 1.5 启用 DHCP

```
RT-Thread Components  ──►
  Network  ──►
    light weight TCP/IP stack  ──►
      [*] Enable DHCP
```

### 1.6 保存退出

- 连续按 `Esc` 直到退出
- 提示 "Do you wish to save" → 选 **Yes**

menuconfig 会自动更新 `rtconfig.h`。

---

## 第二步：检查并修正 rtconfig.h

打开 `rtconfig.h`，找到末尾，确认以下宏都存在（menuconfig 应该已生成）：

```c
/* SAL */
#define RT_USING_SAL
#define SAL_USING_POSIX

/* lwIP */
#define RT_USING_LWIP
#define RT_USING_LWIP210
#define RT_LWIP_DHCP
#define RT_LWIP_UDP
#define RT_LWIP_TCP

/* W5500 */
#define RT_USING_WIZNET
#define PKG_USING_WIZNET

/* SPI */
#define RT_USING_SPI
#define BSP_USING_SPI1
```

如果没有，手动补上，**放在 `#endif` 前面**。

---

## 第三步：配置引脚 (board.h)

打开 `drivers/board.h`，找到 SPI 配置区域，改成：

```c
/* ===== SPI1 配置 (W5500) ===== */
#define BSP_USING_SPI1
#define BSP_SPI1_SCK_PIN    GET_PIN(A, 5)
#define BSP_SPI1_MISO_PIN   GET_PIN(A, 6)
#define BSP_SPI1_MOSI_PIN   GET_PIN(A, 7)
#define BSP_SPI1_NSS_PIN    GET_PIN(A, 4)   /* 软件CS */

/* ===== W5500 控制引脚 ===== */
#define W5500_NSS_PIN       GET_PIN(A, 4)
#define W5500_RST_PIN       GET_PIN(B, 0)
```

> **如果你的接线不同，在这里修改引脚号**。
> 例如: RST 接 PC13 → `GET_PIN(C, 13)`

---

## 第四步：添加 LAN 通信代码

### 4.1 新建 `applications/car_lan_client.h`

```c
#ifndef APPLICATIONS_CAR_LAN_CLIENT_H_
#define APPLICATIONS_CAR_LAN_CLIENT_H_

#include <rtthread.h>
#include <stdint.h>
#include <stdbool.h>

bool car_lan_init(void);
bool car_lan_is_ready(void);
int  car_lan_broadcast(uint8_t cmd, uint8_t d1, uint8_t d2, uint8_t d3);
int  car_lan_send_to(const char *ip, uint8_t cmd, uint8_t d1, uint8_t d2, uint8_t d3);
int  car_lan_broadcast_request(uint8_t cmd, uint8_t d1, uint8_t d2, uint8_t d3,
                                uint8_t *resp, uint8_t size, rt_tick_t timeout);
int  car_lan_receive(uint8_t *buf, rt_tick_t timeout);

#endif
```

### 4.2 新建 `applications/car_lan_client.c`

> 内容已生成在此路径，用编辑器复制即可
> `D:\lxl21\W\guosai\gsCar_RTOS_12_28\Car_RTOS_12_28\Car_RTOS_12_28\applications\car_lan_client.c`

---

## 第五步：修改现有文件

### 5.1 修改 `applications/USER.h`

在文件末尾 `#endif` 前添加一行：

```c
#include "car_lan_client.h"     /*  <-- 新增这行 */
```

### 5.2 修改 `applications/main.c`

```c
#include "USER.h"
#include "car_lan_client.h"      /*  <-- 新增 */

int main(void)
{
    Cba_Init();
    correspond_init();
    Infrared_Init();
    tba_init();
    Readcard_daivce_Init();
    MotrReset();

    /* ===== 新增: 启动网络 ===== */
    rt_thread_mdelay(2000);                    /* 等HLK-RM08K启动 */
    extern int rt_hw_wiznet_init(void);
    rt_hw_wiznet_init();                       /* 初始化W5500    */
    if (!car_lan_init())                       /* 初始化LAN通信   */
        rt_kprintf("LAN通信初始化失败!\n");

    /* 创建线程 (不变) */
    thread_ptr = rt_thread_create("thread1", thread_usrt_entry,
                                  RT_NULL, 1024 * 20, 11, 10);
    // ...
}
```

### 5.3 修改 `applications/USER.c`

在 `thread_usrt_entry` 的主循环 `while(1)` 中，`rt_thread_mdelay(100)` 前面插入：

```c
        /* ===== 每5秒广播查询上位机 ===== */
        {
            static rt_tick_t last = 0;
            rt_tick_t now = rt_tick_get();

            if (car_lan_is_ready() && (now - last > 5000))
            {
                last = now;
                uint8_t resp[64];
                int len = car_lan_broadcast_request(
                    0xA0, 0,0,0, resp, sizeof(resp), 3000);
                if (len >= 8)
                {
                    switch (resp[2])
                    {
                    case 0x01: AoutTick = 0; break;   /* 停车   */
                    case 0x02: AoutTick = 1; break;   /* 全任务 */
                    case 0x03: AoutTick = 2; break;   /* 模式2  */
                    }
                }
            }
        }

        rt_thread_mdelay(100);   /* <-- 原有的这行保留 */
```

### 5.4 新建 `applications/SConscript`

```python
# applications/SConscript
import os
from building import *

cwd  = GetCurrentDir()
src  = Glob('*.c')
src += Glob('Hardware/*.c')
CPPPATH = [cwd, cwd + '/Hardware']

group = DefineGroup('Applications', src, depend=[''], CPPPATH=CPPPATH)
Return('group')
```

---

## 第六步：添加 W5500 驱动文件 (如果 WIZnet 包没有自动下载)

如果 menuconfig 开启 WIZnet 包后，执行 `pkgs --update` 自动下载失败，手动创建以下文件：

```
rt-thread/components/drivers/wiznet/
├── SConscript
├── w5500.h
├── w5500_spi.c
└── wiznet_init.c
```

> 这4个文件已生成在项目目录 `rt-thread\components\drivers\wiznet\` 下，直接可用。

---

## 第七步：下载 WIZnet 软件包

```bash
# 在工程根目录执行
pkgs --update
```

这个命令会从 RT-Thread 服务器下载 WIZnet 软件包到 `packages/` 目录。

> 如果提示 `pkgs` 命令不存在，说明 env 工具未安装。跳过此步，使用上一步手动创建的文件即可。

---

## 第八步：编译

```bash
scons
```

### 常见编译错误及解决

| 错误 | 原因 | 解决方法 |
|------|------|----------|
| `wiznet_init.c:2: netif/ethernetif.h: No such file` | lwIP 源文件未加入编译 | `scons --menuconfig` 重新启用 lwIP |
| `undefined reference to 'lwip_init'` | lwIP 库未链接 | 同上 |
| `rt_hw_wiznet_init undefined` | WIZnet 驱动未编译 | 检查 `components/drivers/wiznet/SConscript` 是否存在 |
| `spi10 not found` | SPI 设备未注册 | 检查 `board.h` 中 `BSP_USING_SPI1` 是否启用 |

---

## 第九步：下载 & 验证

```bash
# 1. 下载到STM32 (用你的烧录工具)
# 2. 打开串口终端 115200-8-N-1
# 3. 按复位键，观察启动日志:

# 正常输出:
#  \ | /
# - RT -     Thread Operating System
# [W5500] 初始化成功, 芯片版本: 0x04
# [W5500] MAC: 00-08-DC-11-22-33
# [W5500] IP : 192.168.16.100
# [W5500] 网卡注册完成
# =========================================
# [LAN] 初始化完成!
# [LAN] 广播地址: 192.168.16.255:5678
# [LAN] 本地端口: 5678
# =========================================

# 4. 在FINSH终端测试:
msh />car_lan_test
# 输出: 发送测试广播...
# 如果上位机回复了, 会打印响应内容
```

---

## 完整文件清单 (全部改动)

```
新建:
  applications/car_lan_client.h          ← LAN广播API
  applications/car_lan_client.c          ← LAN广播实现
  applications/SConscript                 ← 编译配置
  rt-thread/components/drivers/wiznet/SConscript
  rt-thread/components/drivers/wiznet/w5500.h
  rt-thread/components/drivers/wiznet/w5500_spi.c
  rt-thread/components/drivers/wiznet/wiznet_init.c

修改:
  rtconfig.h          ← 追加 SAL/lwIP/W5500/SPI/DHCP
  drivers/board.h     ← SPI1引脚 + W5500引脚
  applications/USER.h ← #include "car_lan_client.h"
  applications/main.c ← +rt_hw_wiznet_init() +car_lan_init()
  applications/USER.c ← +广播查询代码

menuconfig 操作:
  启用: SAL → lwIP 2.1.2 → UDP → DHCP → WIZnet W5500 → SPI1
```

---

## 第十步：上位机接收测试 (Python 脚本)

在你的电脑上运行这个脚本，验证能否收到主车广播：

```python
# pc_receiver.py - 电脑上运行
import socket

UDP_IP   = "0.0.0.0"    # 监听所有IP
UDP_PORT = 5678

sock = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
sock.setsockopt(socket.SOL_SOCKET, socket.SO_BROADCAST, 1)
sock.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 1)
sock.bind((UDP_IP, UDP_PORT))

print(f"监听 {UDP_IP}:{UDP_PORT} ...")

while True:
    data, addr = sock.recvfrom(1024)
    hex_str = ' '.join(f'{b:02X}' for b in data)
    print(f"[收到] {addr[0]}:{addr[1]}  len={len(data)}")
    print(f"        {hex_str}")

    # 回复主车
    reply = bytes([0x55, 0x01, 0x02, 0x00, 0x00, 0x00, 0x03, 0xBB])
    sock.sendto(reply, addr)
    print(f"[回复] 0x02 (启动完整任务)")
```

---

**总结**: 按这10步操作，第一步 `scons --menuconfig` 是最关键的一步，它生成的 `rtconfig.h` 决定了哪些组件参与编译。后面的代码添加都是在`applications/` 目录下加业务逻辑。编译通过后，串口看到 `[LAN] 初始化完成!` 就说明成功了。
