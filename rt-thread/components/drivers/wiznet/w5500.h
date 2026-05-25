/*
 * w5500.h - W5500以太网控制器寄存器定义和API
 */
#ifndef W5500_H_
#define W5500_H_

#include <rtthread.h>

/* W5500 通用寄存器偏移 */
#define W5500_COMMON_BASE     0x0000
#define W5500_MR              (W5500_COMMON_BASE + 0x0000)  /* 模式寄存器 */
#define W5500_GAR             (W5500_COMMON_BASE + 0x0001)  /* 网关IP */
#define W5500_SUBR            (W5500_COMMON_BASE + 0x0005)  /* 子网掩码 */
#define W5500_SHAR            (W5500_COMMON_BASE + 0x0009)  /* 源MAC地址 */
#define W5500_SIPR            (W5500_COMMON_BASE + 0x000F)  /* 源IP地址 */
#define W5500_INTLEVEL        (W5500_COMMON_BASE + 0x0013)
#define W5500_IR              (W5500_COMMON_BASE + 0x0015)
#define W5500_IMR             (W5500_COMMON_BASE + 0x0016)
#define W5500_SIR             (W5500_COMMON_BASE + 0x0017)
#define W5500_PHYCFGR         (W5500_COMMON_BASE + 0x002E)
#define W5500_VERSIONR        (W5500_COMMON_BASE + 0x0039)

/* W5500 Socket寄存器 */
#define W5500_SOCKET_BASE(n)  (0x0400 + (n) * 0x0100)
#define W5500_Sn_MR(n)        (W5500_SOCKET_BASE(n) + 0x0000)
#define W5500_Sn_CR(n)        (W5500_SOCKET_BASE(n) + 0x0001)
#define W5500_Sn_IR(n)        (W5500_SOCKET_BASE(n) + 0x0002)
#define W5500_Sn_SR(n)        (W5500_SOCKET_BASE(n) + 0x0003)
#define W5500_Sn_PORT(n)      (W5500_SOCKET_BASE(n) + 0x0004)
#define W5500_Sn_DHAR(n)      (W5500_SOCKET_BASE(n) + 0x0006)
#define W5500_Sn_DIPR(n)      (W5500_SOCKET_BASE(n) + 0x000C)
#define W5500_Sn_DPORTR(n)    (W5500_SOCKET_BASE(n) + 0x0010)
#define W5500_Sn_TX_FSR(n)    (W5500_SOCKET_BASE(n) + 0x0020)
#define W5500_Sn_TX_RD(n)     (W5500_SOCKET_BASE(n) + 0x0022)
#define W5500_Sn_TX_WR(n)     (W5500_SOCKET_BASE(n) + 0x0024)
#define W5500_Sn_RX_RSR(n)    (W5500_SOCKET_BASE(n) + 0x0026)
#define W5500_Sn_RX_RD(n)     (W5500_SOCKET_BASE(n) + 0x0028)
#define W5500_Sn_TX_BUF(n)    (0x8000 + (n) * 0x0800)
#define W5500_Sn_RX_BUF(n)    (0xC000 + (n) * 0x0800)

/* 操作模式: 可变数据长度模式 + 地址自动递增 */
#define W5500_VDM             0x00
#define W5500_RWB_READ        0x00
#define W5500_RWB_WRITE       0x04
#define W5500_COMMON_R        0x00
#define W5500_COMMON_W        0x04
#define W5500_SOCKET_R(n)     (((n) << 5) & 0xE0)
#define W5500_SOCKET_W(n)     ((((n) << 5) & 0xE0) | 0x04)

/* 模式寄存器位 */
#define W5500_MR_RST          0x80
#define W5500_MR_WOL          0x20
#define W5500_MR_PB           0x10
#define W5500_MR_PPPOE        0x08

/* Socket模式 */
#define W5500_Sn_MR_CLOSE     0x00
#define W5500_Sn_MR_TCP       0x01
#define W5500_Sn_MR_UDP       0x02
#define W5500_Sn_MR_MACRAW    0x04

/* Socket命令 */
#define W5500_Sn_CR_OPEN      0x01
#define W5500_Sn_CR_LISTEN    0x02
#define W5500_Sn_CR_CONNECT   0x04
#define W5500_Sn_CR_DISCON    0x08
#define W5500_Sn_CR_CLOSE     0x10
#define W5500_Sn_CR_SEND      0x20
#define W5500_Sn_CR_SEND_MAC  0x21
#define W5500_Sn_CR_SEND_KEEP 0x22
#define W5500_Sn_CR_RECV      0x40

/* Socket状态 */
#define W5500_Sn_SR_CLOSED    0x00
#define W5500_Sn_SR_INIT      0x13
#define W5500_Sn_SR_LISTEN    0x14
#define W5500_Sn_SR_ESTAB     0x17
#define W5500_Sn_SR_CLOSEWAIT 0x1C
#define W5500_Sn_SR_UDP       0x22
#define W5500_Sn_SR_SYNRECV   0x15
#define W5500_Sn_SR_SYNSENT   0x16
#define W5500_Sn_SR_FINWAIT   0x18
#define W5500_Sn_SR_TIMEWAIT  0x1B
#define W5500_Sn_SR_LASTACK   0x1D

/* Socket中断 */
#define W5500_Sn_IR_CON       0x01
#define W5500_Sn_IR_DISCON    0x02
#define W5500_Sn_IR_RECV      0x04
#define W5500_Sn_IR_TIMEOUT   0x08
#define W5500_Sn_IR_SENDOK    0x10

#define W5500_SOCKETS_NUM     8

/* API */
void wiz_hw_reset(void);
int  wiz_init(void);
void wiz_spi_read_buf(uint16_t addr, uint8_t *buf, uint16_t len);
void wiz_spi_write_buf(uint16_t addr, uint8_t *buf, uint16_t len);
void wiz_spi_read_byte(uint16_t addr, uint8_t *data);
void wiz_spi_write_byte(uint16_t addr, uint8_t data);
void wiz_set_mac(uint8_t *mac);
void wiz_set_ip(uint8_t *ip);
void wiz_set_gateway(uint8_t *gw);
void wiz_set_netmask(uint8_t *mask);
void wiz_get_mac(uint8_t *mac);
void wiz_get_ip(uint8_t *ip);
void wiz_get_gateway(uint8_t *gw);
void wiz_get_netmask(uint8_t *mask);

#endif
