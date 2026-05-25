/*
 * wiznet_init.c - W5500初始化入口(供RT-Thread调用)
 *
 * 功能: rt_hw_wiznet_init() 在main()中被调用, 完成:
 *   1. W5500硬件初始化(SPI通信)
 *   2. 设置MAC地址
 *   3. 注册为RT-Thread网卡
 */
#include <rtthread.h>
#include <netif/ethernetif.h>
#include <lwip/init.h>
#include <netif/etharp.h>
#include "w5500.h"

/* W5500内部buffer大小 */
#define W5500_BUF_SIZE  8192

static uint8_t mac_addr[6] = {0x00, 0x08, 0xDC, 0x11, 0x22, 0x33};
static uint8_t ip_addr[4]  = {192, 168, 16, 100};
static uint8_t gw_addr[4]  = {192, 168, 16, 1};
static uint8_t mk_addr[4]  = {255, 255, 255, 0};

/*
 * W5500硬件初始化入口
 * 在main()中的 w5500_network_start() 里调用
 */
int rt_hw_wiznet_init(void)
{
    /* 1. W5500 SPI初始化 */
    if (wiz_init() != RT_EOK)
    {
        rt_kprintf("[rt_hw_wiznet_init] W5500初始化失败!\n");
        return -1;
    }

    /* 2. 配置MAC地址 */
    wiz_set_mac(mac_addr);

    /* 3. 配置IP (先设静态IP, DHCP会在上层处理) */
    wiz_set_ip(ip_addr);
    wiz_set_gateway(gw_addr);
    wiz_set_netmask(mk_addr);

    uint8_t check_ip[4];
    wiz_get_ip(check_ip);
    rt_kprintf("[W5500] MAC: %02X-%02X-%02X-%02X-%02X-%02X\n",
               mac_addr[0], mac_addr[1], mac_addr[2],
               mac_addr[3], mac_addr[4], mac_addr[5]);
    rt_kprintf("[W5500] IP : %d.%d.%d.%d\n",
               check_ip[0], check_ip[1], check_ip[2], check_ip[3]);

    /* 4. 注册到lwIP协议栈 */
    extern err_t wiznetif_init(struct netif *netif);
    struct netif *wiz_netif = (struct netif *)rt_malloc(sizeof(struct netif));
    if (wiz_netif == RT_NULL)
    {
        rt_kprintf("[W5500] 内存分配失败!\n");
        return -1;
    }

    netif_add(wiz_netif, (ip_addr_t *)ip_addr, (ip_addr_t *)mk_addr,
              (ip_addr_t *)gw_addr, RT_NULL, wiznetif_init, ethernet_input);
    netif_set_default(wiz_netif);
    netif_set_up(wiz_netif);

    rt_kprintf("[W5500] 网卡注册完成\n");

    return 0;
}
