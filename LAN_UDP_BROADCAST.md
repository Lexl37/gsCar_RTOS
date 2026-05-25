# STM32F103VC + W5500 局域网UDP广播通信 - 完整实现

## 一、硬件连接

```
STM32F103VC              W5500                  HY951180A          HLK-RM08K
  SPI1_SCK  (PA5) ──► SCLK               TX+ ──────► TD+ ──┬──► LAN口
  SPI1_MISO (PA6) ◄── MISO               TX- ──────► TD- ──┤
  SPI1_MOSI (PA7) ──► MOSI               RX+ ◄────── RD+ ──┤
  SPI1_NSS  (PA4) ──► SCS                RX- ◄────── RD- ──┘
  GPIO (PB0)      ──► RST (可选)
  GPIO (PB1)      ◄── INT (可选)

  HLK-RM08K 创建局域网 192.168.16.0/24
  HLK-RM08K 自身IP: 192.168.16.1
```

## 二、RT-Thread 配置 (rtconfig.h)

在文件末尾追加以下配置:

```c
/* ==================== W5500 以太网配置 ==================== */

/* 启用SAL (Socket Abstraction Layer) */
#define RT_USING_SAL
#define SAL_USING_POSIX
#define SAL_INTERNET_CHECK

/* 启用WIZnet W5500驱动 */
#define RT_USING_WIZNET
#define WIZNET_W5500
#define WIZNET_SPI_DEVICE  "spi10"      /* SPI设备名, 见board.h */
#define WIZNET_SPI_BUS     "spi1"       /* SPI总线名 */
#define WIZNET_RESET_PIN   26           /* RST引脚 (GET_PIN(B,0)) */
#define WIZNET_IRQ_PIN     27           /* INT引脚 (GET_PIN(B,1)) */

/* 启用UDP */
#define SAL_USING_UDP
#define SAL_USING_DHCP

/* 网络缓冲 */
#define SAL_SOCKETS_NUM    8
#define SAL_ACCEPT_NUM     4
```

## 三、W5500 SPI引脚配置 (board.h)

```c
/* 在 board.h 末尾追加 */

/* -------------------------- W5500 SPI CONFIG -------------------------- */
#define BSP_USING_SPI1
#ifdef BSP_USING_SPI1
#define BSP_SPI1_SCK_PIN   GET_PIN(A, 5)    /* SPI1_SCK  */
#define BSP_SPI1_MISO_PIN  GET_PIN(A, 6)    /* SPI1_MISO */
#define BSP_SPI1_MOSI_PIN  GET_PIN(A, 7)    /* SPI1_MOSI */
#define BSP_SPI1_NSS_PIN   GET_PIN(A, 4)    /* SPI1_NSS  */
#endif
```

## 四、W5500初始化 (w5500_init.c)

```c
/*
 * w5500_init.c - W5500以太网初始化
 * 功能: 配置W5500 SPI驱动, 注册网卡, 配置DHCP
 */
#include <rtthread.h>
#include <wiznet.h>
#include <sys/socket.h>
#include <netdb.h>

#define W5500_RST_PIN   GET_PIN(B, 0)
#define W5500_INT_PIN   GET_PIN(B, 1)

/*
 * W5500硬件初始化
 */
static int w5500_hw_init(void)
{
    /* 1. 硬件复位W5500 */
    rt_pin_mode(W5500_RST_PIN, PIN_MODE_OUTPUT);
    rt_pin_write(W5500_RST_PIN, PIN_LOW);   // 拉低复位
    rt_thread_mdelay(10);
    rt_pin_write(W5500_RST_PIN, PIN_HIGH);  // 拉高释放复位
    rt_thread_mdelay(100);

    rt_kprintf("[W5500] 硬件初始化完成\n");
    return RT_EOK;
}

/*
 * 注册W5500 SPI设备
 */
static int w5500_spi_register(void)
{
    /* 挂载W5500到SPI总线 */
    rt_hw_wiznet_init();
    rt_kprintf("[W5500] SPI设备注册完成\n");
    return RT_EOK;
}

/*
 * 网络初始化 (DHCP获取IP)
 */
static int network_init(void)
{
    rt_kprintf("[NET] 正在获取IP(DHCP)...\n");

    /* DHCP获取IP, 最多等30秒 */
    rt_tick_t timeout = rt_tick_get() + 30000;
    while (rt_tick_get() < timeout)
    {
        extern struct netif *wiz_netif;
        if (wiz_netif != NULL && netif_is_up(wiz_netif))
        {
            rt_kprintf("[NET] DHCP成功!\n");
            rt_kprintf("[NET] 本机IP : %s\n", ipaddr_ntoa(&wiz_netif->ip_addr));
            rt_kprintf("[NET] 网关   : %s\n", ipaddr_ntoa(&wiz_netif->gw));
            rt_kprintf("[NET] 子网掩码: %s\n", ipaddr_ntoa(&wiz_netif->netmask));
            return RT_EOK;
        }
        rt_thread_mdelay(500);
    }

    rt_kprintf("[NET] DHCP超时, 使用静态IP\n");

    /* 静态IP(HLK-RM08K默认网段) */
    ip_addr_t ip, gw, mask;
    IP4_ADDR(&ip,   192, 168, 16, 100);  /* 主车IP */
    IP4_ADDR(&gw,   192, 168, 16, 1);    /* HLK-RM08K网关 */
    IP4_ADDR(&mask, 255, 255, 255, 0);
    netif_set_addr(wiz_netif, &ip, &mask, &gw);
    netif_set_up(wiz_netif);

    return RT_EOK;
}

/*
 * W5500总入口 - 在main()中调用
 */
int w5500_network_start(void)
{
    w5500_hw_init();
    w5500_spi_register();
    network_init();
    return RT_EOK;
}
MSH_CMD_EXPORT(w5500_network_start, start w5500 network);
```

## 五、UDP广播通信客户端 (car_lan_client.c)

```c
/*
 * car_lan_client.c - 主车LAN广播通信客户端
 * 功能:
 *   1. 向局域网发送UDP广播包(192.168.16.255:5678)
 *   2. 接收局域网UDP广播响应
 *   3. 多任务间通过消息队列传递网络数据
 */
#include <rtthread.h>
#include <sys/socket.h>
#include <netdb.h>
#include <string.h>
#include "USER.h"

/* ==================== 配置常量 ==================== */
#define LAN_BROADCAST_IP    "192.168.16.255"   /* 局域网广播地址 */
#define LAN_PORT            5678               /* 通信端口 */
#define LAN_SEND_BUF_SIZE   64                 /* 发送缓冲 */
#define LAN_RECV_BUF_SIZE   256                /* 接收缓冲 */
#define LAN_RECV_TASK_STACK 2048               /* 接收线程栈 */
#define LAN_RECV_TASK_PRIO  12                 /* 接收线程优先级 */

/* ==================== 帧格式 (与ZIgBee帧格式兼容) ==================== */
/*
 *  0    1       2     3    4    5    6      7
 * 0x55 | SRC | CMD | D1 | D2 | D3 | CHK | 0xBB
 */

/* ==================== 全局变量 ==================== */
static int              lan_sock    = -1;        /* UDP socket */
static struct sockaddr_in broadcast_addr;         /* 广播目标地址 */
static rt_mq_t          lan_rx_mq   = RT_NULL;   /* 接收消息队列 */
static rt_thread_t      lan_rx_thread = RT_NULL; /* 接收线程 */
static bool             lan_ready   = false;     /* 网络就绪标志 */

/* ==================== 内部函数 ==================== */

/*
 * 计算校验和
 */
static uint8_t lan_checksum(uint8_t cmd, uint8_t d1, uint8_t d2, uint8_t d3)
{
    return (uint8_t)((cmd + d1 + d2 + d3) % 256);
}

/*
 * ==========================================
 *  UDP 接收线程 (持续监听广播响应)
 * ==========================================
 */
static void lan_recv_thread_entry(void *parameter)
{
    uint8_t recv_buf[LAN_RECV_BUF_SIZE];
    struct sockaddr_in src_addr;
    socklen_t addr_len = sizeof(src_addr);
    int recv_len;

    rt_kprintf("[LAN] 接收线程启动, 监听端口 %d\n", LAN_PORT);

    while (1)
    {
        /* 阻塞接收UDP数据, 1秒超时 (防止socket异常时死锁) */
        recv_len = recvfrom(lan_sock, recv_buf, LAN_RECV_BUF_SIZE - 1,
                            MSG_DONTWAIT, (struct sockaddr *)&src_addr, &addr_len);

        if (recv_len > 0)
        {
            recv_buf[recv_len] = '\0';

            /* 验证帧格式: 必须0x55开头0xBB结尾 */
            if (recv_len >= 8 &&
                recv_buf[0] == 0x55 &&
                recv_buf[7] == 0xBB)
            {
                /* 验证校验和 */
                uint8_t chk = lan_checksum(recv_buf[2], recv_buf[3],
                                           recv_buf[4], recv_buf[5]);
                if (chk == recv_buf[6])
                {
                    /* 放入接收队列 */
                    rt_mq_send(lan_rx_mq, recv_buf, recv_len);

                    rt_kprintf("[LAN RX] from %s:%d  cmd=0x%02X  len=%d\n",
                               inet_ntoa(src_addr.sin_addr),
                               ntohs(src_addr.sin_port),
                               recv_buf[2], recv_len);
                }
            }
        }
        else if (recv_len == 0)
        {
            rt_thread_mdelay(10);  /* 无数据, 休眠10ms */
        }
        else
        {
            /* socket错误, 重试 */
            rt_thread_mdelay(1000);
        }
    }
}

/* ==================== 对外API ==================== */

/*
 * 初始化LAN广播通信
 * 返回: true=成功 false=失败
 */
bool car_lan_init(void)
{
    int optval = 1;

    /* 1. 创建UDP socket */
    lan_sock = socket(AF_INET, SOCK_DGRAM, 0);
    if (lan_sock < 0)
    {
        rt_kprintf("[LAN] socket创建失败\n");
        return false;
    }

    /* 2. 允许广播发送 */
    if (setsockopt(lan_sock, SOL_SOCKET, SO_BROADCAST,
                   &optval, sizeof(optval)) < 0)
    {
        rt_kprintf("[LAN] 设置广播选项失败\n");
        closesocket(lan_sock);
        return false;
    }

    /* 3. 允许端口复用 */
    if (setsockopt(lan_sock, SOL_SOCKET, SO_REUSEADDR,
                   &optval, sizeof(optval)) < 0)
    {
        rt_kprintf("[LAN] 设置端口复用失败\n");
        closesocket(lan_sock);
        return false;
    }

    /* 4. 绑定本地端口 */
    struct sockaddr_in local_addr;
    memset(&local_addr, 0, sizeof(local_addr));
    local_addr.sin_family      = AF_INET;
    local_addr.sin_port        = htons(LAN_PORT);
    local_addr.sin_addr.s_addr = INADDR_ANY;  /* 监听所有网络接口 */

    if (bind(lan_sock, (struct sockaddr *)&local_addr, sizeof(local_addr)) < 0)
    {
        rt_kprintf("[LAN] bind失败\n");
        closesocket(lan_sock);
        return false;
    }

    /* 5. 配置广播目标地址 */
    memset(&broadcast_addr, 0, sizeof(broadcast_addr));
    broadcast_addr.sin_family      = AF_INET;
    broadcast_addr.sin_port        = htons(LAN_PORT);
    broadcast_addr.sin_addr.s_addr = inet_addr(LAN_BROADCAST_IP);

    /* 6. 创建接收消息队列 */
    lan_rx_mq = rt_mq_create("lan_rx", LAN_RECV_BUF_SIZE, 8, RT_IPC_FLAG_FIFO);
    if (lan_rx_mq == RT_NULL)
    {
        rt_kprintf("[LAN] 消息队列创建失败\n");
        closesocket(lan_sock);
        return false;
    }

    /* 7. 创建接收线程 */
    lan_rx_thread = rt_thread_create("lan_rx",
                                      lan_recv_thread_entry,
                                      RT_NULL,
                                      LAN_RECV_TASK_STACK,
                                      LAN_RECV_TASK_PRIO,
                                      10);
    if (lan_rx_thread != RT_NULL)
    {
        rt_thread_startup(lan_rx_thread);
    }
    else
    {
        rt_kprintf("[LAN] 接收线程创建失败\n");
        closesocket(lan_sock);
        return false;
    }

    lan_ready = true;
    rt_kprintf("[LAN] 初始化完成\n");
    rt_kprintf("[LAN] 广播地址: %s:%d\n", LAN_BROADCAST_IP, LAN_PORT);
    rt_kprintf("[LAN] 本地端口: %d\n", LAN_PORT);

    return true;
}

/*
 * 发送UDP广播帧
 * @param cmd:  功能码
 * @param d1:   数据1
 * @param d2:   数据2
 * @param d3:   数据3
 * @return: 已发送字节数, <0=发送失败
 */
int car_lan_broadcast(uint8_t cmd, uint8_t d1, uint8_t d2, uint8_t d3)
{
    if (!lan_ready || lan_sock < 0)
        return -1;

    uint8_t tx_buf[8];
    tx_buf[0] = 0x55;                       /* 帧头 */
    tx_buf[1] = 0x01;                       /* 源地址 = 本车 */
    tx_buf[2] = cmd;                        /* 功能码 */
    tx_buf[3] = d1;
    tx_buf[4] = d2;
    tx_buf[5] = d3;
    tx_buf[6] = lan_checksum(cmd, d1, d2, d3);  /* 校验和 */
    tx_buf[7] = 0xBB;                       /* 帧尾 */

    int ret = sendto(lan_sock, tx_buf, 8, 0,
                     (struct sockaddr *)&broadcast_addr,
                     sizeof(broadcast_addr));

    if (ret > 0)
    {
        rt_kprintf("[LAN TX] 广播 cmd=0x%02X d1=0x%02X d2=0x%02X d3=0x%02X\n",
                   cmd, d1, d2, d3);
    }
    else
    {
        rt_kprintf("[LAN TX] 发送失败 ret=%d\n", ret);
    }

    return ret;
}

/*
 * 发送广播并等待响应 (带超时)
 * @param cmd:      功能码
 * @param d1~d3:    数据
 * @param resp_buf: 响应缓冲区 (至少8字节)
 * @param timeout:  超时时间(ms)
 * @return: 响应长度, 0=超时, <0=错误
 */
int car_lan_broadcast_request(uint8_t cmd, uint8_t d1, uint8_t d2, uint8_t d3,
                               uint8_t *resp_buf, rt_tick_t timeout)
{
    if (!lan_ready)
        return -1;

    /* 清空接收队列 */
    uint8_t dummy[LAN_RECV_BUF_SIZE];
    while (rt_mq_recv(lan_rx_mq, dummy, LAN_RECV_BUF_SIZE,
                      RT_WAITING_NO) == RT_EOK);

    /* 发送广播 */
    if (car_lan_broadcast(cmd, d1, d2, d3) <= 0)
        return -1;

    /* 等待响应 */
    int len = rt_mq_recv(lan_rx_mq, resp_buf, LAN_RECV_BUF_SIZE, timeout);
    if (len > 0)
    {
        rt_kprintf("[LAN] 收到响应 cmd=0x%02X len=%d\n",
                   resp_buf[2], len);
        return len;
    }

    return 0;  /* 超时 */
}

/*
 * 检查是否有新收到的广播/响应数据
 * @param buf: 数据缓冲区
 * @param timeout: 等待超时 (0=不等待, >0=等待ms)
 * @return: 数据长度, 0=无数据
 */
int car_lan_receive(uint8_t *buf, rt_tick_t timeout)
{
    if (!lan_ready)
        return -1;

    rt_int32_t wait_flag = (timeout == 0) ? RT_WAITING_NO : timeout;
    return rt_mq_recv(lan_rx_mq, buf, LAN_RECV_BUF_SIZE, wait_flag);
}

/*
 * 发送UDP数据到指定IP (单播, 非广播)
 * @param target_ip: 目标设备IP, 如 "192.168.16.50"
 * @param cmd/d1/d2/d3: 帧数据
 * @return: 已发送字节数, <0=失败
 */
int car_lan_send_to(const char *target_ip, uint8_t cmd,
                     uint8_t d1, uint8_t d2, uint8_t d3)
{
    if (!lan_ready || lan_sock < 0 || target_ip == NULL)
        return -1;

    uint8_t tx_buf[8];
    tx_buf[0] = 0x55;
    tx_buf[1] = 0x01;       /* 源地址 = 本车 */
    tx_buf[2] = cmd;
    tx_buf[3] = d1;
    tx_buf[4] = d2;
    tx_buf[5] = d3;
    tx_buf[6] = lan_checksum(cmd, d1, d2, d3);
    tx_buf[7] = 0xBB;

    struct sockaddr_in dest;
    memset(&dest, 0, sizeof(dest));
    dest.sin_family = AF_INET;
    dest.sin_port   = htons(LAN_PORT);
    dest.sin_addr.s_addr = inet_addr(target_ip);

    int ret = sendto(lan_sock, tx_buf, 8, 0,
                     (struct sockaddr *)&dest, sizeof(dest));
    rt_kprintf("[LAN TX] → %s:%d  cmd=0x%02X  ret=%d\n",
               target_ip, LAN_PORT, cmd, ret);
    return ret;
}

/*
 * 获取网络就绪状态
 */
bool car_lan_is_ready(void)
{
    return lan_ready;
}

/* ==================== FINSH 调试命令 ==================== */

/* 发送广播测试 */
static int cmd_lan_test(int argc, char *argv[])
{
    if (!lan_ready)
    {
        rt_kprintf("网络未就绪\n");
        return -1;
    }

    /* 发送测试广播 */
    car_lan_broadcast(0x01, 0xAA, 0xBB, 0xCC);

    /* 等待响应 3秒 */
    uint8_t resp[32];
    int len = car_lan_receive(resp, 3000);
    if (len > 0)
    {
        rt_kprintf("收到响应 %d 字节: ", len);
        for (int i = 0; i < len && i < 8; i++)
            rt_kprintf("%02X ", resp[i]);
        rt_kprintf("\n");
    }
    else
    {
        rt_kprintf("超时, 无响应\n");
    }

    return 0;
}
MSH_CMD_EXPORT(car_lan_test, LAN broadcast test);

/*
 * 查看网络状态
 */
static int cmd_net_info(int argc, char *argv[])
{
    extern struct netif *wiz_netif;

    if (wiz_netif == NULL)
    {
        rt_kprintf("网卡未注册\n");
        return -1;
    }

    rt_kprintf("===== 网络信息 =====\n");
    rt_kprintf("网卡状态: %s\n", netif_is_up(wiz_netif) ? "UP" : "DOWN");
    rt_kprintf("本机IP : %s\n", ipaddr_ntoa(&wiz_netif->ip_addr));
    rt_kprintf("网关   : %s\n", ipaddr_ntoa(&wiz_netif->gw));
    rt_kprintf("掩码   : %s\n", ipaddr_ntoa(&wiz_netif->netmask));
    rt_kprintf("LAN广播: %s:%d\n", LAN_BROADCAST_IP, LAN_PORT);
    rt_kprintf("LAN状态: %s\n", lan_ready ? "就绪" : "未就绪");
    rt_kprintf("====================\n");

    return 0;
}
MSH_CMD_EXPORT(car_net_info, show network info);
```

## 六、修改main() 启动网络

```c
/* main.c - 在原初始化末尾追加网络启动 */

#include "USER.h"

int main(void)
{
    Cba_Init();
    correspond_init();
    Infrared_Init();
    tba_init();
    Readcard_daivce_Init();
    MotrReset();

    /* ===== 新增: 启动W5500网络 ===== */
    rt_thread_mdelay(2000);         // 等待HLK-RM08K启动
    w5500_network_start();          // 初始化W5500, DHCP获取IP
    car_lan_init();                 // 初始化UDP广播客户端

    thread_ptr = rt_thread_create("thread1", thread_usrt_entry,
                                  RT_NULL, 1024 * 20, 11, 10);
    // ... 其余不变
}
```

## 七、在USER.c中使用广播通信

```c
/* USER.c - thread_usrt_entry 中广播查询上位机指令 */

void thread_usrt_entry(void* parameter)
{
    unsigned int start_time = rt_tick_get();

    while (1)
    {
        /* ===== 原任务状态机 (不变) ===== */
        switch (AoutTick)
        {
        case 1:
            tick();  // 原有完整任务
            break;
        }

        /* ===== 新增: 每5秒广播查询上位机 ===== */
        static rt_tick_t last_broadcast = 0;
        if (car_lan_is_ready() &&
            rt_tick_get() - last_broadcast > 5000)
        {
            last_broadcast = rt_tick_get();

            /* 广播请求上位机指令 */
            uint8_t resp[32];
            int len = car_lan_broadcast_request(0xA0, /* 请求指令 */
                                                 0x00, 0x00, 0x00,
                                                 resp, 3000);  /* 3秒超时 */
            if (len >= 8)
            {
                switch (resp[2])  /* 响应功能码 */
                {
                case 0x01:  /* 停车 */
                    car_operator(no, 0, 0, 0);
                    break;
                case 0x02:  /* 启动完整任务 */
                    AoutTick = 1;
                    break;
                case 0x03:  /* 设置为太阳能板模式 */
                    AoutTick = 2;
                    break;
                }
            }
        }

        /* ===== 新增: 非阻塞检查是否有广播数据 ===== */
        uint8_t rx_buf[64];
        int rx_len = car_lan_receive(rx_buf, 0);  /* 不等待 */
        if (rx_len >= 8 && rx_buf[0] == 0x55 && rx_buf[7] == 0xBB)
        {
            /* 处理紧急广播指令 */
            rt_kprintf("[LAN] 收到紧急指令 cmd=0x%02X\n", rx_buf[2]);
        }

        rt_thread_mdelay(100);

        /* 原有逻辑 */
        if (rt_tick_get() - start_time > 1000)
        {
            start_time = rt_tick_get();
            /* ... 摄像头WiFi上报(如果需要保留) ... */
        }
        LED4_NOT();
        Can_WifiRx_Check();
    }
}
```

## 八、通信流程

```
时间线 ────────────────────────────────────────►

主车(192.168.16.100)      HLK-RM08K        上位机(192.168.16.50)
  │                         │                    │
  │──UDP广播───────────────►│──────WiFi─────────►│  255.255.255.255
  │  0x55,0x01,0xA0,...0xBB │  (全网广播)        │  或 192.168.16.255
  │                         │                    │
  │                         │◄───WiFi───────────│  上位机回复
  │◄──UDP单播──────────────│                    │  单播回主车
  │  0x55,0x01,cmd,...,BB  │                    │
  │                         │                    │
  │ car_lan_broadcast()     │                    │
  │ car_lan_receive()       │                    │
```

## 九、常用调试命令

```bash
# FINSH shell 中输入:

car_net_info          # 查看网络状态(IP/掩码/网关)
car_lan_test          # 发送广播测试, 等待3秒响应
ifconfig              # RT-Thread标准网络命令
list_thread           # 查看线程, 确认lan_rx线程在运行
```

---

## 十、关键API速查

| 函数 | 功能 |
|------|------|
| `car_lan_init()` | 初始化UDP广播客户端 |
| `car_lan_broadcast(cmd, d1, d2, d3)` | 发送8字节广播帧 |
| `car_lan_broadcast_request(...)` | 广播+等待响应(带超时) |
| `car_lan_receive(buf, timeout)` | 非阻塞/阻塞接收数据 |
| `car_lan_is_ready()` | 检查网络是否就绪 |
