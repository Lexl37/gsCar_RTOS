/*
 * ATK_MV1268D.c
 *
 * created: 2024/10/16
 *  author: 
 */
#include <rtdevice.h>
#include <rtthread.h>
#include <rtdbg.h>
#include "string.h"
#include <stdio.h>
#include <ctype.h>
#include "ATK_MV1268D.h"
rt_mq_t ATK_MV1268D_mqt = RT_NULL;
static rt_sem_t uaart_sem = RT_NULL;
void uart4_interrupt(int vector, void *param);
void uart_thread_entry(void *parameter);
static void ATK_MV1268D_Rx_Check(unsigned char data);
static rt_err_t uart5_rx_ind(rt_device_t dev, rt_size_t size);
static char ATK_MV1268D_tx_data[11] = { 0X00, 0X00, 0X06, 0x55, 0xBC, 0x00, 0x01, 0x00, 0x00, 0x00, 0xbb };
rt_device_t u5_dev;
struct mv1268 mv1268Data;
extern uint8_t AoutTick;

rt_err_t lcd_rx_handler()
{
    rt_kprintf("is okk");
    return 0;
}

void ATK_MV1268D_init(void)
{

    /* step1：查找串口设备 */
    u5_dev = rt_device_find("uart5");
    if (u5_dev == RT_NULL)
    {
        LOG_E("没有找到串口5");
        return;
    }
    /* step2：打开串口设备。以中断接收及轮询发送模式打开串口设备 */
    if (rt_device_open(u5_dev, RT_DEVICE_OFLAG_RDWR | RT_DEVICE_FLAG_INT_RX) != RT_EOK)
    {
        u5_dev = NULL;
        LOG_E("串口5打开失败");
        return;
    }

    /* step3：修改串口配置参数 */
    static struct serial_configure config = RT_SERIAL_CONFIG_DEFAULT; /* 初始化配置参数 */
    /* step2：修改串口配置参数 */
    config.baud_rate = BAUD_RATE_115200;        //修改波特率为115200
    config.data_bits = DATA_BITS_8;             //数据位 8
    config.stop_bits = STOP_BITS_1;             //停止位 1
    config.bufsz = 256;                           //修改缓冲区 buff size 为 128
    config.parity = PARITY_NONE;                //无奇偶校验位

    /* step4：控制串口设备。通过控制接口传入命令控制字，与控制参数 */
    if (rt_device_control(u5_dev, RT_DEVICE_CTRL_CONFIG, &config) != RT_EOK)
    {
        u5_dev = NULL;
        LOG_E("串口5配置失败");
        return;
    }
    /* step4：设置回调函数*/
    if (rt_device_set_rx_indicate(u5_dev, uart5_rx_ind) != RT_EOK)
    {
        u5_dev = NULL;
        LOG_E("串口5设置中断回调函数失败");
        return;
    }
//    rt_device_set_rx_indicate(u5_dev, lcd_rx_handler);
}

void uart_thread_entry(void *parameter)
{
    char buff[256];
    // 创建一个信号量，初始值为 0，类型为二值信号量
    uaart_sem = rt_sem_create("my_sem", 0, RT_IPC_FLAG_PRIO);
    if (uaart_sem == RT_NULL)
    {
        rt_kprintf("信号量初始化失败\n");
    }
    ATK_MV1268D_mqt = rt_mq_create("ATK_MV1268D", 1, 200, RT_IPC_FLAG_FIFO);
    ATK_MV1268D_init();
    while (1)
    {
        rt_thread_mdelay(100);
        rt_err_t result = rt_sem_take(uaart_sem, 1000); // 成功获取信号量，执行相应的操作
        if (result == RT_EOK)
        {
            int i, d = rt_device_read(u5_dev, 0, buff, 256);
            for (i = 0; i < d; i++)
            {
                ATK_MV1268D_Rx_Check(buff[i]);
                //rt_kprintf("%x", buff[i]);
            }
            //rt_kprintf("d=%d\n",d);
        }
    }
}

static rt_err_t uart5_rx_ind(rt_device_t dev, rt_size_t size)
{
    rt_sem_release(uaart_sem);
    return RT_EOK;
}

static void ATK_MV1268D_Rx_Check(unsigned char data)
{
    static unsigned char zigbeeData[8] = { 0 };
    int i = 0;
    if (rt_mq_send(ATK_MV1268D_mqt, &data, 1) != RT_EOK)
        rt_kprintf("LoRa数据写入FIFO失败");
    while (zigbeeData[0] != 0x55)
    {
        if (rt_mq_recv(ATK_MV1268D_mqt, &zigbeeData[0], 1, RT_WAITING_NO) != RT_EOK)
            return;
    }

    if (ATK_MV1268D_mqt->entry < 9)
        return;

    for (i = 1; i < 8; i++)
    {

        if (rt_mq_recv(ATK_MV1268D_mqt, &zigbeeData[i], 1, RT_WAITING_NO) != RT_EOK)
            return;
        //rt_kprintf("%x", zigbeeData[i]);
    }
    //rt_kprintf("\n");
    zigbeeData[0] = 0x00;
    if (zigbeeData[7] != 0xBB) // 验证数据格式是否合法
        return;

    if (((zigbeeData[2] + zigbeeData[3] + zigbeeData[4] + zigbeeData[5]) % 256) != zigbeeData[6]) // 校验
        return;

    if (zigbeeData[1] == 0xBC)
    {
        if (zigbeeData[2] == 1)
        {   //ID
            mv1268Data.TimID[0] = rt_tick_get();

            if (zigbeeData[4] == 1) //除尘
                mv1268Data.ID[0] = 1;
            else if (zigbeeData[5] == 1)  //复位中
                mv1268Data.ID[0] = 2;
            else
                mv1268Data.ID[0] = 0;   //空闲
            if(mv1268Data.setID[0]!=0&&mv1268Data.ID[0]!=mv1268Data.setID[0])
                ATK_MV1268D_Tx_Check(1,mv1268Data.setID[0]);
            else if (mv1268Data.setID[0]!=0&&mv1268Data.ID[0]==mv1268Data.setID[0])
                mv1268Data.setID[0]=0;

        }
        else if (zigbeeData[2] == 2)
        {
            mv1268Data.TimID[1] = rt_tick_get();
            if (zigbeeData[4] == 1) //除尘
                mv1268Data.ID[1] = 1;
            else if (zigbeeData[5] == 1)
                mv1268Data.ID[1] = 2;
            else
                mv1268Data.ID[1] = 0;
            if(mv1268Data.setID[1]!=0&&mv1268Data.ID[1]!=mv1268Data.setID[1])
                ATK_MV1268D_Tx_Check(2,mv1268Data.setID[1]);
            else if (mv1268Data.setID[1]!=0&&mv1268Data.ID[1]==mv1268Data.setID[1])
                mv1268Data.setID[1]=0;
        }
        else if (zigbeeData[2] == 3)
        {
            mv1268Data.TimID[2] = rt_tick_get();
            if (zigbeeData[4] == 1) //除尘
                mv1268Data.ID[2] = 1;
            else if (zigbeeData[5] == 1)  //复位中
                mv1268Data.ID[2] = 2;
            else
                mv1268Data.ID[2] = 0;   //空闲
            if(mv1268Data.setID[2]!=0&&mv1268Data.ID[2]!=mv1268Data.setID[2])
                ATK_MV1268D_Tx_Check(3,mv1268Data.setID[2]);
            else if (mv1268Data.setID[2]!=0&&mv1268Data.ID[2]==mv1268Data.setID[2])
                mv1268Data.setID[2]=0;
        }
        else if (zigbeeData[2] == 4)
        {
            mv1268Data.TimID[3] = rt_tick_get();
            if (zigbeeData[4] == 1) //除尘
                mv1268Data.ID[3] = 1;
            else if (zigbeeData[5] == 1)  //复位中
                mv1268Data.ID[3] = 2;
            else
                mv1268Data.ID[3] = 0;   //空闲
            if(mv1268Data.setID[3]!=0&&mv1268Data.ID[3]!=mv1268Data.setID[3])
                ATK_MV1268D_Tx_Check(4,mv1268Data.setID[3]);
            else if (mv1268Data.setID[3]!=0&&mv1268Data.ID[3]==mv1268Data.setID[3])
                mv1268Data.setID[3]=0;
        }
        else if(zigbeeData[2] == 0)
        {
            AoutTick = 2;
            rt_kprintf("start");
        }
    }
}

void ATK_MV1268D_Tx_Check(unsigned char ATK_MV1268D_address, unsigned charFeature)
{
    ATK_MV1268D_tx_data[0] = ATK_MV1268D_address>>8&0xff;
    ATK_MV1268D_tx_data[1] = ATK_MV1268D_address&0xff;
    ATK_MV1268D_tx_data[5] = ATK_MV1268D_address;
    ATK_MV1268D_tx_data[7] = charFeature == 1 ? 1 : 0;
    ATK_MV1268D_tx_data[8] = charFeature == 2 ? 1 : 0;
    ATK_MV1268D_tx_data[9] = (ATK_MV1268D_tx_data[5] + ATK_MV1268D_tx_data[6] + ATK_MV1268D_tx_data[7]
            + ATK_MV1268D_tx_data[8]) % 256;
    rt_device_write(u5_dev, 0, (void *) ATK_MV1268D_tx_data, sizeof(ATK_MV1268D_tx_data));
}
void set_Photovoltaic_panel_mode(unsigned char ATK_MV1268D_address, unsigned charFeature){
    if(ATK_MV1268D_address<1||ATK_MV1268D_address>4)
        return;
    if(charFeature<1||charFeature>2)
        return;
    mv1268Data.setID[ATK_MV1268D_address-1] = charFeature;
    ATK_MV1268D_Tx_Check(ATK_MV1268D_address,charFeature);
}

void ATK_MV1268D_TxT_Check(unsigned char ATK_MV1268D_address, unsigned charFeature)
{
    ATK_MV1268D_tx_data[0] = ATK_MV1268D_address>>8&0xff;
    ATK_MV1268D_tx_data[1] = ATK_MV1268D_address&0xff;
    ATK_MV1268D_tx_data[5] = ATK_MV1268D_address;
    ATK_MV1268D_tx_data[7] = charFeature == 1 ? 1 : 0;
    ATK_MV1268D_tx_data[8] = charFeature == 2 ? 1 : 0;
    ATK_MV1268D_tx_data[9] = (ATK_MV1268D_tx_data[5] + ATK_MV1268D_tx_data[6] + ATK_MV1268D_tx_data[7]
            + ATK_MV1268D_tx_data[8]) % 256;
    rt_device_write(u5_dev, 0, (void *) ATK_MV1268D_tx_data, sizeof(ATK_MV1268D_tx_data));
}
