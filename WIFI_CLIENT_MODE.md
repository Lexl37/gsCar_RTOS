# WiFi客户端模式 - 完整改造指南

## 一、架构对比

```
【改造前 - 服务端模式】                【改造后 - 客户端模式】
主车  ◄── 被动接收上位机指令              主车 ──主动请求──► 上位机
      ──仅上报摄像头数据                         ◄──被动接收──  上位机响应
```

---

## 二、新增文件: wifi_client.h

```c
/*
 * wifi_client.h - WiFi客户端模式头文件
 * 功能: 定义WiFi主动请求的协议帧和接口
 */
#ifndef APPLICATIONS_WIFI_CLIENT_H_
#define APPLICATIONS_WIFI_CLIENT_H_

#include <rtthread.h>
#include <stdint.h>
#include <stdbool.h>

/* ============ 帧头/帧尾 ============ */
#define WIFI_FRAME_HEAD   0x55    // 帧头
#define WIFI_FRAME_TAIL   0xBB    // 帧尾
#define WIFI_SRC_ADDR     0x01    // 本车源地址
#define WIFI_DST_ADDR     0xCC    // 上位机目标地址

/* ============ 功能码 ============ */
#define WIFI_CMD_QUERY_STATUS      0x01   // 查询状态
#define WIFI_CMD_UPLOAD_SENSOR     0x02   // 上传传感器数据
#define WIFI_CMD_REQUEST_CMD       0x03   // 请求上位机下发指令
#define WIFI_CMD_UPLOAD_RECOGNIZE  0x04   // 上传识别结果
#define WIFI_CMD_HEARTBEAT         0x05   // 心跳包
#define WIFI_CMD_REQUEST_MAP       0x06   // 请求路径规划结果

/* ============ 响应码 ============ */
#define WIFI_RESP_OK               0x01   // 成功
#define WIFI_RESP_TIMEOUT          0x00   // 超时(无响应)
#define WIFI_RESP_ERROR            0xFF   // 错误

/* ============ 客户端状态 ============ */
typedef enum {
    WIFI_CLIENT_IDLE,            // 空闲,等待发送
    WIFI_CLIENT_SENDING,         // 正在发送请求
    WIFI_CLIENT_WAITING,         // 等待响应
    WIFI_CLIENT_RECEIVED,        // 收到响应
    WIFI_CLIENT_TIMEOUT          // 超时
} WifiClientState;

/* ============ WiFi数据帧结构 ============ */
typedef struct {
    uint8_t  head;          // [0] 0x55
    uint8_t  dst_addr;      // [1] 目标地址(上位机=0xCC)
    uint8_t  cmd;           // [2] 功能码
    uint8_t  data1;         // [3] 数据1
    uint8_t  data2;         // [4] 数据2
    uint8_t  data3;         // [5] 数据3
    uint8_t  checksum;      // [6] 校验和 = (cmd+data1+data2+data3) % 256
    uint8_t  tail;          // [7] 0xBB
} wifi_frame_t;

/* ============ API声明 ============ */
bool wifi_client_init(void);
bool wifi_client_send_request(uint8_t cmd, uint8_t d1, uint8_t d2, uint8_t d3);
bool wifi_client_wait_response(uint8_t *resp_buf, uint8_t resp_len, rt_tick_t timeout);
bool wifi_client_request_response(uint8_t cmd, uint8_t d1, uint8_t d2, uint8_t d3,
                                   uint8_t *resp_buf, uint8_t resp_len, rt_tick_t timeout);
void wifi_client_loop(void);

/* 便捷宏: 发请求并等响应 */
#define WIFI_REQ_SIMPLE(cmd) \
    wifi_client_request_response(cmd, 0, 0, 0, NULL, 0, 5000)

#endif
```

---

## 三、新增文件: wifi_client.c

```c
/*
 * wifi_client.c - WiFi客户端模式实现
 * 功能: 主车作为客户端,主动请求上位机数据/指令
 */
#include "wifi_client.h"
#include "USER.h"

/* ============ 内部状态变量 ============ */
static rt_mutex_t  client_mutex = RT_NULL;   // 帧发送互斥锁
static rt_sem_t    resp_sem    = RT_NULL;    // 响应信号量
static WifiClientState client_state = WIFI_CLIENT_IDLE;
static rt_tick_t   request_time = 0;         // 请求发送时间
static uint8_t     rx_response[8] = {0};     // 接收响应缓冲
static bool        has_response  = false;    // 是否有响应

/*
 * 初始化WiFi客户端模块
 * 返回: true=成功 false=失败
 */
bool wifi_client_init(void)
{
    if (client_mutex == RT_NULL)
        client_mutex = rt_mutex_create("wifi_clt", RT_IPC_FLAG_FIFO);
    if (resp_sem == RT_NULL)
        resp_sem = rt_sem_create("wifi_resp", 0, RT_IPC_FLAG_FIFO);
    if (client_mutex == RT_NULL || resp_sem == RT_NULL)
        return false;

    client_state = WIFI_CLIENT_IDLE;
    rt_kprintf("[WiFi Client] 初始化完成, 本车地址=0x%02X, 上位机地址=0x%02X\n",
               WIFI_SRC_ADDR, WIFI_DST_ADDR);
    return true;
}

/*
 * 计算WiFi帧校验和
 * 公式: (cmd + data1 + data2 + data3) % 256
 */
static uint8_t calc_checksum(uint8_t cmd, uint8_t d1, uint8_t d2, uint8_t d3)
{
    return (uint8_t)((cmd + d1 + d2 + d3) % 256);
}

/*
 * 将8字节结构体转换为数组
 */
static void frame_to_array(wifi_frame_t *frame, uint8_t *buf)
{
    buf[0] = frame->head;
    buf[1] = frame->dst_addr;
    buf[2] = frame->cmd;
    buf[3] = frame->data1;
    buf[4] = frame->data2;
    buf[5] = frame->data3;
    buf[6] = frame->checksum;
    buf[7] = frame->tail;
}

/*
 * 构建WiFi请求帧
 * @param cmd:  功能码
 * @param d1:   数据1
 * @param d2:   数据2
 * @param d3:   数据3
 */
static wifi_frame_t build_request_frame(uint8_t cmd, uint8_t d1, uint8_t d2, uint8_t d3)
{
    wifi_frame_t frame;
    frame.head     = WIFI_FRAME_HEAD;          // 帧头 0x55
    frame.dst_addr = WIFI_DST_ADDR;            // 发送给上位机
    frame.cmd      = cmd;
    frame.data1    = d1;
    frame.data2    = d2;
    frame.data3    = d3;
    frame.checksum = calc_checksum(cmd, d1, d2, d3);
    frame.tail     = WIFI_FRAME_TAIL;          // 帧尾 0xBB
    return frame;
}

/*
 * 发送请求帧 (不等待响应)
 * @param cmd:  功能码
 * @param d1~d3: 数据
 * 返回: true=发送成功 false=发送失败
 */
bool wifi_client_send_request(uint8_t cmd, uint8_t d1, uint8_t d2, uint8_t d3)
{
    // 获取互斥锁,防止多线程同时发送
    if (rt_mutex_take(client_mutex, RT_WAITING_FOREVER) != RT_EOK)
        return false;

    wifi_frame_t frame = build_request_frame(cmd, d1, d2, d3);
    uint8_t tx_buf[8];
    frame_to_array(&frame, tx_buf);

    // 清空之前的响应
    has_response = false;
    memset(rx_response, 0, sizeof(rx_response));

    client_state = WIFI_CLIENT_SENDING;
    request_time = rt_tick_get();

    // 通过WiFi发送 (底层经CAN 0x280 → WiFi模块)
    WifiWriteByte(tx_buf, 8);

    client_state = WIFI_CLIENT_WAITING;

    rt_mutex_release(client_mutex);
    return true;
}

/*
 * 等待上位机响应 (阻塞,带超时)
 * @param resp_buf:  接收响应数据的缓冲区
 * @param resp_len:  期望接收字节数
 * @param timeout:   超时时间(ms)
 * 返回: true=收到响应 false=超时或错误
 */
bool wifi_client_wait_response(uint8_t *resp_buf, uint8_t resp_len, rt_tick_t timeout)
{
    // 等待响应信号量
    rt_err_t ret = rt_sem_take(resp_sem, timeout);
    if (ret != RT_EOK)
    {
        client_state = WIFI_CLIENT_TIMEOUT;
        return false;
    }

    client_state = WIFI_CLIENT_RECEIVED;

    // 复制响应数据
    if (resp_buf != NULL && resp_len > 0)
    {
        memcpy(resp_buf, rx_response, resp_len < 8 ? resp_len : 8);
    }

    return true;
}

/*
 * 发送请求并等待响应 (一步到位)
 * @param cmd:       功能码
 * @param d1~d3:    数据
 * @param resp_buf:  响应缓冲区
 * @param resp_len:  响应长度
 * @param timeout:   超时时间(ms)
 * 返回: true=请求成功且有响应 false=发送失败或超时
 */
bool wifi_client_request_response(uint8_t cmd, uint8_t d1, uint8_t d2, uint8_t d3,
                                   uint8_t *resp_buf, uint8_t resp_len, rt_tick_t timeout)
{
    if (!wifi_client_send_request(cmd, d1, d2, d3))
    {
        rt_kprintf("[WiFi Client] 发送请求失败 cmd=0x%02X\n", cmd);
        return false;
    }

    if (!wifi_client_wait_response(resp_buf, resp_len, timeout))
    {
        rt_kprintf("[WiFi Client] 等待响应超时 cmd=0x%02X, timeout=%dms\n", cmd, timeout);
        return false;
    }

    return true;
}

/*
 * 处理接收到的WiFi响应帧
 * 由Can_WifiRx_Save调用此函数
 */
void wifi_client_handle_response(uint8_t *data, uint8_t len)
{
    if (data == NULL || len < 8)
        return;

    // 验证帧格式
    if (data[0] != WIFI_FRAME_HEAD || data[7] != WIFI_FRAME_TAIL)
        return;

    // 验证校验和
    uint8_t chk = calc_checksum(data[2], data[3], data[4], data[5]);
    if (chk != data[6])
        return;

    // 只有目标地址是本车才处理
    if (data[1] != WIFI_SRC_ADDR)
        return;

    // 保存响应数据
    memcpy(rx_response, data, len < 8 ? len : 8);
    has_response = true;

    // 释放信号量,通知等待线程
    rt_sem_release(resp_sem);

    rt_kprintf("[WiFi Client] 收到上位机响应: cmd=0x%02X d1=0x%02X d2=0x%02X d3=0x%02X\n",
               data[2], data[3], data[4], data[5]);
}

/*
 * 客户端主循环
 * 定期发送心跳/查询/上报数据
 */
void wifi_client_loop(void)
{
    static rt_tick_t last_heartbeat = 0;
    static rt_tick_t last_status    = 0;
    rt_tick_t now = rt_tick_get();

    /* ===== 1. 心跳包 - 每2秒 ===== */
    if (now - last_heartbeat > 2000)
    {
        last_heartbeat = now;
        wifi_client_send_request(WIFI_CMD_HEARTBEAT, 0, 0, 0);
    }

    /* ===== 2. 查询状态 - 每5秒 ===== */
    if (now - last_status > 5000)
    {
        last_status = now;
        if (wifi_client_request_response(WIFI_CMD_REQUEST_CMD,
                                          0, 0, 0,
                                          rx_response, 8, 3000))
        {
            // 收到上位机指令,交给控制模块处理
            WIFI_Controls((char *)rx_response);
        }
    }
}

/*
 * 主动上报传感器数据
 * @param type:  数据类型 (1=超声波 2=温度 3=光照)
 * @param value: 数据值
 */
void wifi_client_report_sensor(uint8_t type, uint32_t value)
{
    uint8_t d1 = type;
    uint8_t d2 = (uint8_t)(value >> 8);
    uint8_t d3 = (uint8_t)(value & 0xFF);
    wifi_client_send_request(WIFI_CMD_UPLOAD_SENSOR, d1, d2, d3);
}

/*
 * 主动上报识别结果
 * @param result_type: 识别类型 (1=车牌 2=车辆 3=图形 4=行人)
 * @param count: 数量
 * @param flag:  标志位
 */
void wifi_client_report_recognize(uint8_t result_type, uint8_t count, uint8_t flag)
{
    wifi_client_send_request(WIFI_CMD_UPLOAD_RECOGNIZE, result_type, count, flag);
}
```

---

## 四、修改Can_WifiRx_Save (correspond.c:445)

把响应帧路由到客户端模块,在 `Can_WifiRx_Save` 末尾添加:

```c
void Can_WifiRx_Save(struct rt_can_msg *res)
{
    // ====== 原有光伏板处理(保留) ======
    if (res->len == 8 && res->data[0] == 0x55 && res->data[1] == 0xBB && res->data[7] == 0xBB)
    {
        if (((res->data[2] + res->data[3] + res->data[4] + res->data[5]) % 256) == res->data[6])
        {
            if (res->data[1] == 0xBB)
            {
                set_Photovoltaic_panel_mode(res->data[3],
                    res->data[4]==1?1:res->data[5]==1?2:0);
                return;   // 光伏板数据已处理,不再走后续流程
            }
        }
    }

    // ====== 新增: 客户端模式响应帧处理 ======
    // 如果目标地址是本车地址(0x01),说明是上位机的响应
    if (res->len == 8 && res->data[0] == 0x55 && res->data[1] == WIFI_SRC_ADDR)
    {
        wifi_client_handle_response(res->data, res->len);
        return;   // 客户端响应已处理
    }

    // ====== 原有队列存储(保留) ======
    // 其他数据存入消息队列
    for (int i = 0; i < res->len; i++)
        if (rt_mq_send(mq, &res->data[i], 1) != RT_EOK)
            rt_kprintf("WIFI数据写入FIFO失败");
}
```

---

## 五、修改thread_usrt_entry (USER.c:353)

```c
void thread_usrt_entry(void* parameter)
{
    unsigned int start_time = rt_tick_get();

    /* 初始化WiFi客户端模块 */
    wifi_client_init();

    while (1)
    {
        switch (AoutTick)
        {
        case 0:
            /* ===== 客户端模式 - 主动轮询 ===== */
            wifi_client_loop();
            break;

        case 2:
            // ... 原有太阳能板逻辑(不变)
            break;
        // ... 其他状态不变
        }

        rt_thread_mdelay(100);

        /* 每秒上报摄像头数据(保留) */
        if (rt_tick_get() - start_time > 1000)
        {
            start_time = rt_tick_get();
            for (int i = 1; i <= 4; i++)
            {
                if (mv1268Data.TimID[i - 1] != 0 &&
                    mv1268Data.TimID[i - 1] + 1000 > rt_tick_get())
                {
                    wifi_data[2] = i;
                    wifi_data[3] = 1;
                    wifi_data[4] = mv1268Data.ID[i - 1] == 1 ? 1 : 0;
                    wifi_data[5] = mv1268Data.ID[i - 1] == 2 ? 1 : 0;
                    mv1268Data.TimID[i - 1] = 0;
                    wifi_data[6] = send_verify(wifi_data);

                    /* 客户端模式: 使用WifiWriteByte发送(不变,走CAN 0x280) */
                    WifiWriteByte(wifi_data, 8);
                }
            }
        }

        LED4_NOT();

        /* 保留被动接收,兼容原有指令 */
        Can_WifiRx_Check();
    }
}
```

---

## 六、完整通信时序

```
时间线 ─────────────────────────────────────────────────►

主车(客户端)               CAN总线            上位机(服务端)

  │ wifi_client_loop()        │                    │
  │──WIFI_CMD_HEARTBEAT─────►│────0x55,0xCC,0x05──►│ 每2秒
  │                          │                    │
  │──WIFI_CMD_REQUEST_CMD───►│────0x55,0xCC,0x03──►│ 每5秒
  │                          │                    │
  │◄──响应(0x55,0x01,...)───│◄───────────────────│ 上位机回复
  │                          │                    │
  │ WIFI_Controls()处理指令   │                    │
  │                          │                    │
  │──WIFI_CMD_UPLOAD_SENSOR─►│────距离/温度数据───►│ 上报传感器
  │                          │                    │
```

## 七、关键函数调用链

```
【主动发送】
wifi_client_send_request()
    → build_request_frame()      构建0x55...0xBB帧
    → WifiWriteByte(tx_buf, 8)   写入CAN 0x280
        → CanDrv_TxData()         底层CAN发送

【被动接收】
can_rx_call()                      CAN硬件中断
    → rt_sem_release(rx_sem)      唤醒接收线程
        → can_rx_thread()
            → Can_WifiRx_Save()
                → wifi_client_handle_response()   【新增】客户端响应
                    → rt_sem_release(resp_sem)    唤醒等待线程
                → rt_mq_send(mq,...)              【保留】入队列

【响应等待】
wifi_client_wait_response()
    → rt_sem_take(resp_sem, timeout)   阻塞等待响应信号量
```

## 八、使用示例

```c
/* 示例1: 查询上位机指令 */
uint8_t resp[8];
if (wifi_client_request_response(WIFI_CMD_REQUEST_CMD, 0, 0, 0,
                                  resp, 8, 5000))
{
    rt_kprintf("收到指令: cmd=0x%02X\n", resp[2]);
}

/* 示例2: 主动上报超声波距离 */
wifi_client_report_sensor(1, ranging_more());
```

---

**总结**: 核心改动是 `wifi_client_loop()` 定期发起请求，`wifi_client_handle_response()` 处理响应，取代原来纯被动的 `Can_WifiRx_Check()` 模式。
