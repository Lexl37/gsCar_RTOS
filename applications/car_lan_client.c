/*
 * car_lan_client.c - 主车LAN广播通信客户端实现
 *
 * 【新手注意】本文件实现主车在局域网中收发UDP数据的功能:
 *   - 发送广播/单播数据(8字节帧格式)
 *   - 后台线程持续接收UDP数据
 *   - 通过消息队列传递接收到的数据给主循环
 *
 * 帧格式:
 *   [0x55] [源地址] [功能码] [D1] [D2] [D3] [校验和] [0xBB]
 */

#include "car_lan_client.h"
#include <rtthread.h>

/*
 * 头文件兼容处理:
 *   如果已启用 SAL (RT_USING_SAL), 使用 POSIX socket API
 *   否则使用 lwIP 原生 API (arch.h 提供网络功能)
 */
#ifdef RT_USING_SAL
#include <sys/socket.h>
#include <netdb.h>
#define HAS_SAL  1
#else
#include <string.h>
#include <stdio.h>
#define HAS_SAL  0
#endif

/* ==================== 可修改的配置 ==================== */

/* 广播地址: 改成你HLK-RM08K的网段, 最后一位置255 */
#define LAN_BROADCAST_IP    "192.168.16.255"

/* 通信端口: 主车和上位机使用同一个端口号 */
#define LAN_PORT            5678

/* 接收缓冲区大小 */
#define LAN_RECV_BUF_SIZE   512

/* ==================== 内部变量 ==================== */
static int              lan_sock    = -1;         /* UDP套接字 */
static struct sockaddr_in broadcast_addr;          /* 广播目标地址 */
static rt_mq_t          lan_rx_mq   = RT_NULL;    /* 接收消息队列 */
static rt_thread_t      lan_rx_thread = RT_NULL;  /* 接收线程句柄 */
static bool             lan_ready   = false;      /* 就绪标志 */

/* ==================== 工具函数 ==================== */

/*
 * 计算校验和: (cmd + d1 + d2 + d3) % 256
 */
static uint8_t calc_chk(uint8_t cmd, uint8_t d1, uint8_t d2, uint8_t d3)
{
    return (uint8_t)((cmd + d1 + d2 + d3) % 256);
}

/* ==================== 接收线程 ==================== */

/*
 * 后台接收线程: 不断从UDP套接字读取数据, 放入消息队列
 */
static void lan_recv_thread_entry(void *parameter)
{
    uint8_t buf[LAN_RECV_BUF_SIZE];
    struct sockaddr_in src_addr;
    socklen_t addr_len = sizeof(src_addr);
    int len;

    rt_kprintf("[LAN RX] 接收线程启动, 监听端口 %d\n", LAN_PORT);

    while (1)
    {
        len = recvfrom(lan_sock, buf, sizeof(buf) - 1, MSG_DONTWAIT,
                       (struct sockaddr *)&src_addr, &addr_len);

        if (len >= 8 && buf[0] == 0x55 && buf[7] == 0xBB)
        {
            /* 校验通过才放入队列 */
            uint8_t chk = calc_chk(buf[2], buf[3], buf[4], buf[5]);
            if (chk == buf[6])
            {
                rt_mq_send(lan_rx_mq, buf, len);

                rt_kprintf("[LAN RX] from %s  cmd=0x%02X  len=%d\n",
                           inet_ntoa(src_addr.sin_addr), buf[2], len);
            }
        }
        else if (len > 0)
        {
            rt_kprintf("[LAN RX] 收到非帧数据 %d字节\n", len);
        }
        else
        {
            rt_thread_mdelay(10);  /* 没有数据时休眠10ms */
        }
    }
}

/* ==================== 对外API ==================== */

/*
 * 初始化LAN通信
 *
 * 调用时机: 在main()中, W5500网卡启动后调用
 *
 * 返回值: true=初始化成功  false=失败
 *
 * 内部流程:
 *   1. 创建UDP socket
 *   2. 设置允许广播
 *   3. 绑定本地端口
 *   4. 创建消息队列
 *   5. 启动接收线程
 */
bool car_lan_init(void)
{
    int opt = 1;
    struct sockaddr_in local;

    /* ---- 1. 创建UDP socket ---- */
    lan_sock = socket(AF_INET, SOCK_DGRAM, 0);
    if (lan_sock < 0)
    {
        rt_kprintf("[LAN] socket() 失败, 返回 %d\n", lan_sock);
        return false;
    }

    /* ---- 2. 允许发送广播包 ---- */
    if (setsockopt(lan_sock, SOL_SOCKET, SO_BROADCAST, &opt, sizeof(opt)) < 0)
    {
        rt_kprintf("[LAN] setsockopt(SO_BROADCAST) 失败\n");
        closesocket(lan_sock);
        return false;
    }

    /* ---- 3. 允许端口复用 (多个程序可绑定同一端口) ---- */
    if (setsockopt(lan_sock, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt)) < 0)
    {
        rt_kprintf("[LAN] setsockopt(SO_REUSEADDR) 失败\n");
        closesocket(lan_sock);
        return false;
    }

    /* ---- 4. 绑定本地IP和端口 ---- */
    memset(&local, 0, sizeof(local));
    local.sin_family      = AF_INET;
    local.sin_port        = htons(LAN_PORT);
    local.sin_addr.s_addr = INADDR_ANY;     /* 监听本机所有IP */

    if (bind(lan_sock, (struct sockaddr *)&local, sizeof(local)) < 0)
    {
        rt_kprintf("[LAN] bind() 失败\n");
        closesocket(lan_sock);
        return false;
    }

    /* ---- 5. 配置广播目标地址 ---- */
    memset(&broadcast_addr, 0, sizeof(broadcast_addr));
    broadcast_addr.sin_family      = AF_INET;
    broadcast_addr.sin_port        = htons(LAN_PORT);
    broadcast_addr.sin_addr.s_addr = inet_addr(LAN_BROADCAST_IP);

    /* ---- 6. 创建接收消息队列 ---- */
    lan_rx_mq = rt_mq_create("lan_rx", LAN_RECV_BUF_SIZE, 8, RT_IPC_FLAG_FIFO);
    if (lan_rx_mq == RT_NULL)
    {
        rt_kprintf("[LAN] rt_mq_create() 失败\n");
        closesocket(lan_sock);
        return false;
    }

    /* ---- 7. 创建接收线程 ---- */
    lan_rx_thread = rt_thread_create("lan_rx",
                                      lan_recv_thread_entry,
                                      RT_NULL,
                                      2048,        /* 栈大小2KB */
                                      12,          /* 优先级 */
                                      10);         /* 时间片 */
    if (lan_rx_thread == RT_NULL)
    {
        rt_kprintf("[LAN] rt_thread_create() 失败\n");
        closesocket(lan_sock);
        return false;
    }
    rt_thread_startup(lan_rx_thread);

    /* ---- 8. 标记就绪 ---- */
    lan_ready = true;

    rt_kprintf("=========================================\n");
    rt_kprintf("[LAN] 初始化完成!\n");
    rt_kprintf("[LAN] 广播地址: %s:%d\n", LAN_BROADCAST_IP, LAN_PORT);
    rt_kprintf("[LAN] 本地端口: %d\n", LAN_PORT);
    rt_kprintf("[LAN] 帧格式: 0x55 + SRC + CMD + D1 + D2 + D3 + CHK + 0xBB\n");
    rt_kprintf("=========================================\n");

    return true;
}

/*
 * 发送UDP广播帧 (发给同网段所有设备)
 *
 * @param cmd:  功能码
 * @param d1,d2,d3: 数据
 * @return: >=0 发送成功, <0 发送失败
 *
 * 示例:
 *   car_lan_broadcast(0xA0, 0, 0, 0);  // 广播请求指令
 */
int car_lan_broadcast(uint8_t cmd, uint8_t d1, uint8_t d2, uint8_t d3)
{
    if (!lan_ready || lan_sock < 0)
        return -1;

    uint8_t tx[8];
    tx[0] = 0x55;
    tx[1] = 0x01;                        /* 源地址=本车 */
    tx[2] = cmd;
    tx[3] = d1;
    tx[4] = d2;
    tx[5] = d3;
    tx[6] = calc_chk(cmd, d1, d2, d3);  /* 校验和 */
    tx[7] = 0xBB;

    int ret = sendto(lan_sock, tx, 8, 0,
                     (struct sockaddr *)&broadcast_addr,
                     sizeof(broadcast_addr));

    if (ret >= 0)
        rt_kprintf("[LAN TX] 广播 cmd=0x%02X d1=0x%02X d2=0x%02X d3=0x%02X\n",
                   cmd, d1, d2, d3);
    else
        rt_kprintf("[LAN TX] 发送失败 ret=%d\n", ret);

    return ret;
}

/*
 * 发送UDP数据到指定IP (单播, 只发给某台设备)
 *
 * @param target_ip: 目标设备IP, 如 "192.168.16.50"
 * @param cmd/d1/d2/d3: 帧数据
 * @return: >=0 成功, <0 失败
 *
 * 示例:
 *   car_lan_send_to("192.168.16.50", 0x01, 0x00, 0x00, 0x00);
 */
int car_lan_send_to(const char *target_ip, uint8_t cmd,
                     uint8_t d1, uint8_t d2, uint8_t d3)
{
    if (!lan_ready || lan_sock < 0 || target_ip == NULL)
        return -1;

    uint8_t tx[8];
    tx[0] = 0x55;
    tx[1] = 0x01;
    tx[2] = cmd;
    tx[3] = d1;
    tx[4] = d2;
    tx[5] = d3;
    tx[6] = calc_chk(cmd, d1, d2, d3);
    tx[7] = 0xBB;

    struct sockaddr_in dest;
    memset(&dest, 0, sizeof(dest));
    dest.sin_family = AF_INET;
    dest.sin_port   = htons(LAN_PORT);
    dest.sin_addr.s_addr = inet_addr(target_ip);

    int ret = sendto(lan_sock, tx, 8, 0,
                     (struct sockaddr *)&dest, sizeof(dest));
    rt_kprintf("[LAN TX] → %s  cmd=0x%02X  ret=%d\n", target_ip, cmd, ret);
    return ret;
}

/*
 * 发送广播并等待响应 (带超时的请求-响应模式)
 *
 * @param cmd:       广播功能码
 * @param d1~d3:     数据
 * @param resp_buf:  存储响应的缓冲区(调用者提供)
 * @param resp_size: 缓冲区大小
 * @param timeout:   超时时间(毫秒), 如3000表示等3秒
 * @return: >0=收到响应字节数, 0=超时, <0=错误
 *
 * 示例:
 *   uint8_t resp[64];
 *   int len = car_lan_broadcast_request(0xA0, 0,0,0, resp, 64, 3000);
 *   if (len > 0) { 处理 resp 中的数据 }
 */
int car_lan_broadcast_request(uint8_t cmd, uint8_t d1, uint8_t d2, uint8_t d3,
                               uint8_t *resp_buf, uint8_t resp_size, rt_tick_t timeout)
{
    if (!lan_ready || resp_buf == NULL)
        return -1;

    /* 清空接收队列, 避免读到旧数据 */
    car_lan_clear_rx_buf();

    /* 发送广播 */
    if (car_lan_broadcast(cmd, d1, d2, d3) < 0)
        return -2;

    /* 等待响应 */
    int len = rt_mq_recv(lan_rx_mq, resp_buf, resp_size, timeout);
    if (len > 0)
    {
        rt_kprintf("[LAN] 收到响应 cmd=0x%02X len=%d\n", resp_buf[2], len);
        return len;
    }

    rt_kprintf("[LAN] 等待响应超时(%dms)\n", timeout);
    return 0;
}

/*
 * 非阻塞接收数据
 *
 * @param buf:     存储数据的缓冲区
 * @param timeout: 0=不等待, >0=等待指定毫秒
 * @return: >0=收到数据长度, 0=无数据, <0=错误
 *
 * 示例:
 *   uint8_t buf[64];
 *   int len = car_lan_receive(buf, 0);   // 立即返回, 不等待
 *   int len = car_lan_receive(buf, 1000); // 等1秒
 */
int car_lan_receive(uint8_t *buf, rt_tick_t timeout)
{
    if (!lan_ready || buf == NULL)
        return -1;

    rt_int32_t flag = (timeout == 0) ? RT_WAITING_NO : timeout;
    return rt_mq_recv(lan_rx_mq, buf, LAN_RECV_BUF_SIZE, flag);
}

/*
 * 清空接收缓冲区
 */
void car_lan_clear_rx_buf(void)
{
    uint8_t dummy[LAN_RECV_BUF_SIZE];
    while (rt_mq_recv(lan_rx_mq, dummy, sizeof(dummy),
                      RT_WAITING_NO) == RT_EOK);
}

/*
 * 检查网络就绪状态
 */
bool car_lan_is_ready(void)
{
    return lan_ready;
}

/* ==================== FINSH 调试命令 ==================== */

/*
 * car_lan_test 命令: 发送广播测试
 *
 * 用法: 在FINSH串口终端输入 car_lan_test
 */
static int cmd_lan_test(int argc, char *argv[])
{
    if (!lan_ready)
    {
        rt_kprintf("错误: 网络未就绪!\n");
        return -1;
    }

    rt_kprintf("发送测试广播...\n");

    /* 发一条测试帧 */
    car_lan_broadcast(0xFF, 0xAA, 0xBB, 0xCC);

    /* 等待响应3秒 */
    uint8_t resp[64];
    int len = car_lan_receive(resp, 3000);

    if (len >= 8)
    {
        rt_kprintf("收到响应: ");
        for (int i = 0; i < len && i < 16; i++)
            rt_kprintf("%02X ", resp[i]);
        rt_kprintf("\n");
    }
    else
    {
        rt_kprintf("超时, 3秒内无响应\n");
    }

    return 0;
}
MSH_CMD_EXPORT(car_lan_test, LAN broadcast test);
