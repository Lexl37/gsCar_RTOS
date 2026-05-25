/*
 * w5500_spi.c - W5500 SPI通信驱动
 *
 * 【新手注意】这个文件负责:
 *   1. 通过SPI读写W5500的寄存器
 *   2. 复位和初始化W5500芯片
 *   3. 配置MAC/IP/网关/掩码
 */
#include "w5500.h"
#include <rtdevice.h>
#include <board.h>

/*
 * 引脚配置 - 从board.h中获取
 * 如果你的接线不同, 直接在board.h中修改GPIO号
 */
#ifndef W5500_NSS_PIN
#define W5500_NSS_PIN       GET_PIN(A, 4)
#endif
#ifndef W5500_RST_PIN
#define W5500_RST_PIN       GET_PIN(B, 0)
#endif
#ifndef W5500_INT_PIN
#define W5500_INT_PIN       GET_PIN(B, 1)
#endif

/* SPI设备句柄 */
static struct rt_spi_device *spi_dev_w5500 = RT_NULL;

/* ==================== SPI读写 ==================== */

/*
 * W5500寄存器地址 + 控制字节
 *
 * 16位地址 + 8位控制字节 = 24位传输
 * 控制字节:
 *   BSB[4:0] = 块选择位
 *   RWB = 0读/1写
 *   OM[1:0] = 00(VDM可变长度模式)
 */
static void wiz_spi_select(void)
{
    rt_pin_write(W5500_NSS_PIN, PIN_LOW);  /* 拉低片选 */
}

static void wiz_spi_deselect(void)
{
    rt_pin_write(W5500_NSS_PIN, PIN_HIGH); /* 拉高片选 */
}

/*
 * 写入一个字节到W5500寄存器
 */
void wiz_spi_write_byte(uint16_t addr, uint8_t data)
{
    uint8_t tx[3];
    tx[0] = (uint8_t)(addr >> 8);    /* 地址高8位 */
    tx[1] = (uint8_t)(addr & 0xFF);  /* 地址低8位 + 控制字节(写) */
    tx[1] |= W5500_RWB_WRITE;
    tx[2] = data;                     /* 数据 */

    wiz_spi_select();
    rt_spi_transfer(spi_dev_w5500, tx, tx, 3);
    wiz_spi_deselect();
}

/*
 * 从W5500寄存器读取一个字节
 */
void wiz_spi_read_byte(uint16_t addr, uint8_t *data)
{
    uint8_t tx[3], rx[3];
    tx[0] = (uint8_t)(addr >> 8);
    tx[1] = (uint8_t)(addr & 0xFF);  /* 控制字节(读) */
    tx[2] = 0x00;

    wiz_spi_select();
    rt_spi_transfer(spi_dev_w5500, tx, rx, 3);
    wiz_spi_deselect();

    *data = rx[2];
}

/*
 * 连续写入多个字节
 */
void wiz_spi_write_buf(uint16_t addr, uint8_t *buf, uint16_t len)
{
    uint8_t header[2];
    header[0] = (uint8_t)(addr >> 8);
    header[1] = (uint8_t)(addr & 0xFF) | W5500_RWB_WRITE;

    wiz_spi_select();
    rt_spi_send_then_send(spi_dev_w5500, header, 2, buf, len);
    wiz_spi_deselect();
}

/*
 * 连续读取多个字节
 */
void wiz_spi_read_buf(uint16_t addr, uint8_t *buf, uint16_t len)
{
    uint8_t header[2];
    header[0] = (uint8_t)(addr >> 8);
    header[1] = (uint8_t)(addr & 0xFF);

    wiz_spi_select();
    rt_spi_send_then_recv(spi_dev_w5500, header, 2, buf, len);
    wiz_spi_deselect();
}

/* ==================== 芯片操作 ==================== */

/*
 * W5500硬件复位
 *
 * 两种方式: 硬件复位(RST引脚) + 软件复位(写MR寄存器)
 */
void wiz_hw_reset(void)
{
    /* 1. 硬件复位: 拉低→延时→拉高 */
    rt_pin_write(W5500_RST_PIN, PIN_LOW);
    rt_thread_mdelay(10);
    rt_pin_write(W5500_RST_PIN, PIN_HIGH);
    rt_thread_mdelay(100);  /* 等待芯片上电完成 */

    /* 2. 软件复位: 写MR寄存器的RST位 */
    wiz_spi_write_byte(W5500_MR, W5500_MR_RST);
    rt_thread_mdelay(10);

    rt_kprintf("[W5500] 复位完成\n");
}

/*
 * 初始化W5500 SPI和芯片
 */
int wiz_init(void)
{
    uint8_t version;

    /* 1. 注册SPI设备 */
    spi_dev_w5500 = (struct rt_spi_device *)rt_device_find("spi10");
    if (spi_dev_w5500 == RT_NULL)
    {
        rt_kprintf("[W5500] 找不到SPI设备 spi10! 请检查board.h的SPI配置\n");
        return -RT_ERROR;
    }

    /* 配置SPI参数: 模式0, 最大速率20MHz */
    struct rt_spi_configuration cfg = {
        .mode = RT_SPI_MODE_0 | RT_SPI_MSB,
        .data_width = 8,
        .max_hz = 20 * 1000 * 1000
    };
    rt_spi_configure(spi_dev_w5500, &cfg);

    /* 2. 配置CS引脚为输出, 初始高电平 */
    rt_pin_mode(W5500_NSS_PIN, PIN_MODE_OUTPUT);
    rt_pin_write(W5500_NSS_PIN, PIN_HIGH);

    /* 3. 配置RST引脚 */
    rt_pin_mode(W5500_RST_PIN, PIN_MODE_OUTPUT);

    /* 4. 硬件复位 */
    wiz_hw_reset();

    /* 5. 读取版本号验证通信 */
    wiz_spi_read_byte(W5500_VERSIONR, &version);
    if (version == 0)
    {
        rt_kprintf("[W5500] 读取版本号失败! 请检查SPI接线\n");
        return -RT_ERROR;
    }

    rt_kprintf("[W5500] 初始化成功, 芯片版本: 0x%02X\n", version);
    return RT_EOK;
}

/* ==================== 网络配置读写 ==================== */

void wiz_set_mac(uint8_t *mac)
{
    wiz_spi_write_buf(W5500_SHAR, mac, 6);
}

void wiz_set_ip(uint8_t *ip)
{
    wiz_spi_write_buf(W5500_SIPR, ip, 4);
}

void wiz_set_gateway(uint8_t *gw)
{
    wiz_spi_write_buf(W5500_GAR, gw, 4);
}

void wiz_set_netmask(uint8_t *mask)
{
    wiz_spi_write_buf(W5500_SUBR, mask, 4);
}

void wiz_get_mac(uint8_t *mac)
{
    wiz_spi_read_buf(W5500_SHAR, mac, 6);
}

void wiz_get_ip(uint8_t *ip)
{
    wiz_spi_read_buf(W5500_SIPR, ip, 4);
}

void wiz_get_gateway(uint8_t *gw)
{
    wiz_spi_read_buf(W5500_GAR, gw, 4);
}

void wiz_get_netmask(uint8_t *mask)
{
    wiz_spi_read_buf(W5500_SUBR, mask, 4);
}
