/*
 * car_lan_client.h - 主车LAN广播通信客户端
 * 功能: 向同网段设备发送UDP广播/单播, 接收UDP数据
 */
#ifndef APPLICATIONS_CAR_LAN_CLIENT_H_
#define APPLICATIONS_CAR_LAN_CLIENT_H_

#include <rtthread.h>
#include <stdint.h>
#include <stdbool.h>

/* ==================== 初始化 ==================== */
bool car_lan_init(void);
bool car_lan_is_ready(void);

/* ==================== 发送 ==================== */
int  car_lan_broadcast(uint8_t cmd, uint8_t d1, uint8_t d2, uint8_t d3);
int  car_lan_send_to(const char *target_ip, uint8_t cmd,
                      uint8_t d1, uint8_t d2, uint8_t d3);
int  car_lan_broadcast_request(uint8_t cmd, uint8_t d1, uint8_t d2, uint8_t d3,
                                uint8_t *resp_buf, uint8_t resp_size, rt_tick_t timeout);

/* ==================== 接收 ==================== */
int  car_lan_receive(uint8_t *buf, rt_tick_t timeout);
void car_lan_clear_rx_buf(void);

#endif
