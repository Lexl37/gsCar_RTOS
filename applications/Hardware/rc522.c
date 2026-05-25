#define MAXRLEN 18
#include <math.h>

#include "USER.h"
static uint8_t Rc522_LinkFlag;
/* 用于接收消息的信号量 */
static struct rt_semaphore rx_sem;
static rt_device_t RFID_serial = RT_NULL; /* 串口设备句柄 */
uint8_t CT[2];				     // 卡类型
uint8_t SN[4];				     // 卡号
uint8_t SN1[10][4];			     // 记入卡号
uint8_t RFID_amount = 0;	     // 记入卡号
uint8_t READ_RFID[16] = { 0 };     // 存放RFID
uint8_t WRITE_RFID[16] = { "CCCCCCCCCCCCCCCC" };
uint8_t KEY_A[6] = { 0xff, 0xff, 0xff, 0xff, 0xff, 0xff }; // A密钥
uint8_t KEY_B[6] = { 0xff, 0xff, 0xff, 0xff, 0xff, 0xff }; // B密钥
uint8_t KEY_A1[6] = { 0xfE, 0xff, 0xff, 0xff, 0xff, 0xfE }; // A密钥
uint8_t ADDR_Str[] = { "ADDR:01 OK\n" };
char RFID_Data[10][17] = { 0 };

char RFID1_data[17] = {0};
int RFID1_num = 0;
int shan = 0;
int kuai = 0;
char gongshi[17] = {0};
int shi_num = 0;


/* 指向互斥量的指针 */
static rt_mutex_t dynamic_mutex = RT_NULL;
/********************************************************
 * 函数名：	RC522	RFID读写控制函数
 * 参  数：	card_addr	块地址（范围：0~63）
 mode	RFID_Read -> RFID读操作
 RFID_Write -> RFID写操作
 RFID_Write_Read -> RFID先写操作后读操作
 * 返回值：	无
 ********************************************************/

void RC522(uint8_t card_addr, uint8_t mode)
{
    LED1_OFF()
    ;
    LED2_OFF()
    ;
    LED3_OFF()
    ;
    LED4_OFF()
    ;

    uint8_t card_key = (card_addr / 4) * 4 + 3;   //计算密钥地址

    char REDATA = PcdRequest(PICC_REQALL, CT);   // 寻卡

    if (REDATA == MI_OK)           // 寻卡成功
    {
        LED1_ON()
        ;

        REDATA = PcdAnticoll(SN);   // 防冲撞
    }
    if (REDATA == MI_OK)          // 防冲撞成功
    {
        LED2_ON()
        ;

        REDATA = PcdSelect(SN);  // 选卡
    }
    if (REDATA == MI_OK)        // 选卡成功
    {
        LED3_ON()
        ;

        REDATA = PcdAuthState(KEYA, card_key, KEY_A, SN);  // 验证密钥
    }
    if (REDATA == MI_OK)        // 验证密钥成功
    {
        LED4_ON()
        ;
        ADDR_Str[5] = card_addr / 10 % 10 + 0x30;
        ADDR_Str[3] = card_addr % 10 + 0x30;
        InfoData_TX((char *) ADDR_Str); // 打印读写操作块地址
        if (card_addr == card_key)                   // 读写块地址为密钥块
        {
            mode = 0; // 密钥块禁止读写操作
            InfoData_TX("ADDR ERROR!\n");
        }
    }
    if (REDATA == MI_OK && ((mode == RFID_Write) || (mode == RFID_Write_Read))) // 允许写入数据
    {
        if ((PcdWrite(card_addr, WRITE_RFID) == MI_OK)) // 写入数据
        {
            InfoData_TX("WRITE_RFID-OK\n");
        }
    }
    if (REDATA == MI_OK && ((mode == RFID_Read) || (mode == RFID_Write_Read))) // 允许写入数据
    {
        if (PcdRead(card_addr, READ_RFID) == MI_OK) // 读取数据
        {
            InfoData_TX("READ_RFID-OK\n");
            InfoData_TX("DATA(ASCII):\n");
            char buf[17] = { 0 };
            memcpy(buf, READ_RFID, 16);
            buf[16] = '\n';
            InfoData_TX(buf); // 将读取到的白卡数据打印出来

        }
    }
}
/**
 * @brief  读卡
 * @param  sector 扇区地址
 * @param  block 块地址
 * @param  READ_RFID:保存读取的结果
 * @param  key：选择验证A密钥还是B密钥
 *   0x60 = 验证A密钥
 *   0x61 = 验证B密钥
 * @param  KEY ：卡片密钥
 * @retval 成功返回MI_OK
 */
uint8_t RC522_Read(char sector, char block, uint8_t *READ_RFID, uint8_t key, uint8_t *KEY)
{
    uint8_t card_addr = compute_RFID_address(sector, block);
    uint8_t card_key = (card_addr / 4) * 4 + 3;

    char REDATA = PcdAuthState(key, card_key, KEY, SN);  // 验证密钥

    if (REDATA == MI_OK)        // 验证密钥成功
    {
        LED4_ON()
        ;
        if (card_addr == card_key)                   // 读写块地址为密钥块
        {
            REDATA = MI_ERR;
        }
    }
    else
    {
        return 5;  //密钥错误
    }
    if (REDATA == MI_OK) // 允许写入数据
    {
        REDATA = PcdRead(card_addr, READ_RFID);
        if (REDATA == MI_OK)
        {
            ADDR_Str[5] = card_addr / 10 % 10 + 0x30;
            ADDR_Str[6] = card_addr % 10 + 0x30;
            InfoData_TX((char *) ADDR_Str); // 打印读写操作块地址
            return 1;         //读卡成功
        }
    }
    else
    {
        return 6;  // 读写块地址为密钥块
    }
    return 7;
}

/**
 * @brief  计算RFID地址
 * @param  sector 扇区地址
 * @param  block 块地址
 * @retval 地址
 */
char compute_RFID_address(char sector, char block)
{
    return (sector * 4) + block;
}
/**
 * @brief  寻卡+读卡
 * @param  mode 1寻卡，2读卡
 * @retval 0：没寻到卡， 1：寻到了白卡 ,  读卡过程中没寻到卡2，3防冲撞失败，4选卡失败，5密钥错误，
 * 6读写块地址为密钥块，7读卡失败，10读卡成功 , 11重复读卡
 */

int RFID1_82[4] = { 0 };

char Track_RFID(char mode)
{
    uint8_t result_mode = 0;
    char strbuf[30] = { 0 };
    rt_mutex_take(dynamic_mutex, RT_WAITING_FOREVER);
    if (mode == 1)
    {
        char REDATA = PcdRequest(PICC_REQALL, CT);   // 寻卡
        if (REDATA == MI_OK)           // 寻卡成功
        {
            result_mode = 1;

        }
        else
        {
            result_mode = 0;
        }
    }
    if (mode == 2)
    {
        LED1_OFF()
        ;
        LED2_OFF()
        ;
        LED3_OFF()
        ;
        LED4_OFF()
        ;
        PcdAntennaOff();         //关闭天线
        rt_thread_delay(50);
        PcdAntennaOn();          //打开天线
        rt_thread_delay(10);
        char REDATA = PcdRequest(PICC_REQALL, CT);   // 寻卡
        if (REDATA == MI_OK)           // 寻卡成功
        {
            LED1_ON()
            ;

            REDATA = PcdAnticoll(SN);   // 防冲撞
        }
        else
        {
            result_mode = 2;
            goto ESC;
        }
        if (REDATA == MI_OK)          // 防冲撞成功
        {
            LED2_ON()
            ;
            for (int i = 0; i < RFID_amount; i++)
            {
                if (SN1[i][0] == SN[0])
                {
                    if (SN1[i][1] == SN[1])
                    {
                        if (SN1[i][2] == SN[2])
                        {
                            if (SN1[i][3] == SN[3])
                            {
                                result_mode = 11;
                                goto ESC;
                            }
                        }
                    }
                }
            }
            REDATA = PcdSelect(SN);  // 选卡
        }
        else
        {
            result_mode = 3;
            goto ESC;
        }
        if (REDATA == MI_OK)        // 选卡成功（读卡操作在这里面）
        {
            LED3_ON()
            ;
            ///////////////////////////////////////////////////////////////////////////////

            if (RFID_amount == 0) //task4
            {
                REDATA = RC522_Read(5, 0, (uint8_t*) RFID_Data[0], KEYA, KEY_A);
                for(uint8_t i = 0;i < strlen(RFID_Data[0]);i++)
                {
                    if(RFID_Data[0][i] >= '0' && RFID_Data[0][i] <= '9')
                    {
                        RFID1_data[RFID1_num] = RFID_Data[0][i];
                        RFID1_num++;
                    }
                }
                if(RFID1_num != 2)
                {
                    RFID1_num = 0;
                    shan = 0;
                    kuai = 0;
                }
                else {
                    shan = RFID1_data[0] - 48;
                    kuai = RFID1_data[1] - 48;
                }

                if (REDATA == 1)
                {

                    SN1[RFID_amount][0] = SN[0];
                    SN1[RFID_amount][1] = SN[1];
                    SN1[RFID_amount][2] = SN[2];
                    SN1[RFID_amount++][3] = SN[3];
                    result_mode = 10;
                }
                else
                    result_mode = REDATA;
            }
            else if (RFID_amount == 1)
            {
                if(shan != 0 && kuai != 0)
                {
                    REDATA = RC522_Read(shan, kuai, (uint8_t*) RFID_Data[1], KEYA, KEY_A);
                    for(uint8_t i = 0;i < strlen(RFID_Data[1]);i++)
                    {
                        if((RFID_Data[1][i] >= '0' && RFID_Data[1][i] <= '9') || RFID_Data[1][i] == '+' || RFID_Data[1][i] == '-' || RFID_Data[1][i] == '*' || RFID_Data[1][i] == '/')
                        {
                            gongshi[shi_num] = RFID_Data[1][i];
                            shi_num++;
                        }
                    }
                }
                else {
                    REDATA = RC522_Read(5, 0, (uint8_t*) RFID_Data[1], KEYA, KEY_A);
                    for(uint8_t i = 0;i < strlen(RFID_Data[1]);i++)
                    {
                        if(RFID_Data[1][i] >= '0' && RFID_Data[1][i] <= '9')
                        {
                            RFID1_data[RFID1_num] = RFID_Data[1][i];
                            RFID1_num++;
                        }
                    }
                    if(RFID1_num != 2)
                    {
                        RFID1_num = 0;
                        shan = 0;
                        kuai = 0;
                    }
                    else {
                        shan = RFID1_data[0] - 48;
                        kuai = RFID1_data[1] - 48;
                    }
                }

                if (REDATA == 1)
                {
                    SN1[RFID_amount][0] = SN[0];
                    SN1[RFID_amount][1] = SN[1];
                    SN1[RFID_amount][2] = SN[2];
                    SN1[RFID_amount++][3] = SN[3];
                    result_mode = 10;
                }
                else
                    result_mode = REDATA;
            }
            else if (RFID_amount == 2)
            {
                if(shan != 0 && kuai != 0)
                {
                    if(strlen(gongshi) == 0)
                    {
                        REDATA = RC522_Read(shan, kuai, (uint8_t*) RFID_Data[2], KEYA, KEY_A);
                        for(uint8_t i = 0;i < strlen(RFID_Data[2]);i++)
                        {
                            if((RFID_Data[2][i] >= '0' && RFID_Data[2][i] <= '9') || RFID_Data[2][i] == '+' || RFID_Data[2][i] == '-' || RFID_Data[2][i] == '*' || RFID_Data[2][i] == '/')
                            {
                                gongshi[shi_num] = RFID_Data[2][i];
                                shi_num++;
                            }
                        }
                    }
                    else {
                        REDATA = RC522_Read(5, 0, (uint8_t*) RFID_Data[2], KEYA, KEY_A);
                    }
                }
                else {
                    REDATA = RC522_Read(5, 0, (uint8_t*) RFID_Data[2], KEYA, KEY_A);
                    for(uint8_t i = 0;i < strlen(RFID_Data[2]);i++)
                    {
                        if(RFID_Data[2][i] >= '0' && RFID_Data[2][i] <= '9')
                        {
                            RFID1_data[RFID1_num] = RFID_Data[2][i];
                            RFID1_num++;
                        }
                    }
                    if(RFID1_num != 2)
                    {
                        RFID1_num = 0;
                        shan = 0;
                        kuai = 0;
                    }
                    else {
                        shan = RFID1_data[0] - 48;
                        kuai = RFID1_data[1] - 48;
                    }
                }
                if (REDATA == 1)
                {
                    SN1[RFID_amount][0] = SN[0];
                    SN1[RFID_amount][1] = SN[1];
                    SN1[RFID_amount][2] = SN[2];
                    SN1[RFID_amount++][3] = SN[3];
                    result_mode = 10;
                }
                else
                    result_mode = REDATA;
            }
            else if (RFID_amount == 3)
            {
                if(shan != 0 && kuai != 0)
                {
                    if(strlen(gongshi) == 0)
                    {
                        REDATA = RC522_Read(shan, kuai, (uint8_t*) RFID_Data[3], KEYA, KEY_A);
                        for(uint8_t i = 0;i < strlen(RFID_Data[3]);i++)
                        {
                            if((RFID_Data[3][i] >= '0' && RFID_Data[3][i] <= '9') || RFID_Data[3][i] == '+' || RFID_Data[3][i] == '-' || RFID_Data[3][i] == '*' || RFID_Data[3][i] == '/')
                            {
                                gongshi[shi_num] = RFID_Data[3][i];
                                shi_num++;
                            }
                        }
                    }
                    else {
                        REDATA = RC522_Read(5, 0, (uint8_t*) RFID_Data[2], KEYA, KEY_A);
                    }
                }
                else {
                    REDATA = RC522_Read(5, 0, (uint8_t*) RFID_Data[3], KEYA, KEY_A);
                    for(uint8_t i = 0;i < strlen(RFID_Data[3]);i++)
                    {
                        if(RFID_Data[3][i] >= '0' && RFID_Data[3][i] <= '9')
                        {
                            RFID1_data[RFID1_num] = RFID_Data[3][i];
                            RFID1_num++;
                        }
                    }
                    if(RFID1_num != 2)
                    {
                        RFID1_num = 0;
                        shan = 0;
                        kuai = 0;
                    }
                    else {
                        shan = RFID1_data[0] - 48;
                        kuai = RFID1_data[1] - 48;
                    }
                }
                if (REDATA == 1)
                {
                    SN1[RFID_amount][0] = SN[0];
                    SN1[RFID_amount][1] = SN[1];
                    SN1[RFID_amount][2] = SN[2];
                    SN1[RFID_amount++][3] = SN[3];
                    result_mode = 10;
                }
                else
                    result_mode = REDATA;
            }
            ///////////////////////////////////////////////////////////////////////////////
        }
        else
        {
            result_mode = 4;
            goto ESC;
        }
    }
    ESC: if (result_mode != 0 && result_mode != 1 && result_mode != 10)
    {
        sprintf(strbuf, "ERROR:%d\n", result_mode);
        InfoData_TX(strbuf);
    }
    rt_mutex_release(dynamic_mutex);        //返回前必须要释放互斥量
    return result_mode;
}

/* 接收数据回调函数 */
static rt_err_t uart_input(rt_device_t dev, rt_size_t size)
{
    /* 串口接收到数据后产生中断，调用此回调函数，然后发送接收信号量 */
    rt_sem_release(&rx_sem);

    return RT_EOK;
}
// 初始化IO 串口1
void RC522_Uart_init(void)
{

    RFID_serial = rt_device_find("uart1");
    if (!RFID_serial)
    {
        rt_kprintf("rc522串口初始化失败:1\r\n");
        return;
    }
    struct serial_configure config = RT_SERIAL_CONFIG_DEFAULT; /* 初始化配置参数 */
    /* step2：修改串口配置参数 */
    config.baud_rate = BAUD_RATE_9600;          //修改波特率为9600
    config.data_bits = DATA_BITS_8;             //数据位 8
    config.stop_bits = STOP_BITS_1;             //停止位 1
    config.bufsz = 512;                         //修改缓冲区 buff size 为 512
    config.parity = PARITY_NONE;                //无奇偶校验位

    /* step3：控制串口设备。通过控制接口传入命令控制字，与控制参数 */
    if (rt_device_control(RFID_serial, RT_DEVICE_CTRL_CONFIG, &config) != RT_EOK)
    {
        rt_kprintf("rc522串口初始化失败:2\r\n");
        RFID_serial = NULL;
        return;
    }
    /* step4：打开串口设备。以中断接收及轮询发送模式打开串口设备 */

    if (rt_device_open(RFID_serial, RT_DEVICE_OFLAG_RDWR | RT_DEVICE_FLAG_INT_TX | RT_DEVICE_FLAG_INT_RX) != RT_EOK)
    {
        rt_kprintf("rc522串口初始化失败:3\r\n");
        RFID_serial = NULL;
        return;
    }
    /* 初始化信号量 */
    rt_sem_init(&rx_sem, "rx_sem", 0, RT_IPC_FLAG_FIFO);
    /* 设置接收回调函数 */
    rt_device_set_rx_indicate(RFID_serial, uart_input);
    Rc522_LinkFlag = 0;
}

void WriteRawRC(unsigned char addr, unsigned char datas)
{
    if (WriteRawRC_HDL(addr, datas) != STATUS_SUCCESS)
    {
        rt_kprintf("rc522寄存器读写失败\n");
    }
}

char InitRc522(void)
{
    if (PcdReset() != MI_OK)
        return MI_ERR;
    rt_thread_delay(25);
    PcdAntennaOff();
    rt_thread_delay(25);
    PcdAntennaOn();
    if (M500PcdConfigISOType('A') != MI_OK)
        return MI_ERR;
    Rc522_LinkFlag = 1;
    return MI_OK;
}

void Readcard_daivce_Init(void)
{
    /* 创建一个动态互斥量 */
    dynamic_mutex = rt_mutex_create("RC522_dmutex", RT_IPC_FLAG_PRIO);
    if (dynamic_mutex == RT_NULL)
    {
        rt_kprintf("创建动态互斥RC522_dmutex失败\n");
        while (1)
            ;
    }

    RC522_Uart_init(); // 串口初始化为9600
    rt_thread_delay(50);
    if (InitRc522() != MI_OK)
    {
        rt_kprintf("RC522初始化失败");
        while (1)
            BEEP_bibi();
    }

// 读卡器初始化
}

void Reset_RC522(void)
{
    PcdReset();
    PcdAntennaOff();
    rt_thread_delay(2);
    PcdAntennaOn();
}

/////////////////////////////////////////////////////////////////////
// 功    能：寻卡
// 参数说明: req_code[IN]:寻卡方式
//                 0x52 = 寻感应区内所有符合14443A标准的卡
//                 0x26 = 寻未进入休眠状态的卡
//           	  pTagType[OUT]：卡片类型代码
//                 0x4400 = Mifare_UltraLight
//                 0x0400 = Mifare_One(S50)
//                 0x0200 = Mifare_One(S70)
//                 0x0800 = Mifare_Pro(X)
//                 0x4403 = Mifare_DESFire
// 返    回: 成功返回MI_OK
/////////////////////////////////////////////////////////////////////
char PcdRequest(unsigned char req_code, unsigned char *pTagType)
{
    char status;
    unsigned int unLen;
    unsigned char ucComMF522Buf[MAXRLEN];

    ClearBitMask(Status2Reg, 0x08);
    WriteRawRC(BitFramingReg, 0x07);
    SetBitMask(TxControlReg, 0x03);
    ucComMF522Buf[0] = req_code;

    status = PcdComMF522(PCD_TRANSCEIVE, ucComMF522Buf, 1, ucComMF522Buf, &unLen);
    if ((status == MI_OK) && (unLen == 0x10))
    {
        *pTagType = ucComMF522Buf[0];
        *(pTagType + 1) = ucComMF522Buf[1];
    }
    else
    {
        status = MI_ERR;
    }
    return status;
}

/////////////////////////////////////////////////////////////////////
// 功    能：防冲撞
// 参数说明: pSnr[OUT]:卡片序列号，4字节
// 返    回: 成功返回MI_OK
/////////////////////////////////////////////////////////////////////
char PcdAnticoll(unsigned char *pSnr)
{
    char status;
    unsigned char i, snr_check = 0;
    unsigned int unLen;
    unsigned char ucComMF522Buf[MAXRLEN];

    ClearBitMask(Status2Reg, 0x08);
    WriteRawRC(BitFramingReg, 0x00);
    ClearBitMask(CollReg, 0x80);
    ucComMF522Buf[0] = PICC_ANTICOLL1;
    ucComMF522Buf[1] = 0x20;
    status = PcdComMF522(PCD_TRANSCEIVE, ucComMF522Buf, 2, ucComMF522Buf, &unLen);

    if (status == MI_OK)
    {
        for (i = 0; i < 4; i++)
        {
            *(pSnr + i) = ucComMF522Buf[i];
            snr_check ^= ucComMF522Buf[i];
        }
        if (snr_check != ucComMF522Buf[i])
        {
            status = MI_ERR;
        }
    }
    SetBitMask(CollReg, 0x80);
    return status;
}

/////////////////////////////////////////////////////////////////////
// 功    能：选定卡片
// 参数说明: pSnr[IN]:卡片序列号，4字节
// 返    回: 成功返回MI_OK
/////////////////////////////////////////////////////////////////////
char PcdSelect(unsigned char *pSnr)
{
    char status;
    unsigned char i;
    unsigned int unLen;
    unsigned char ucComMF522Buf[MAXRLEN];

    ucComMF522Buf[0] = PICC_ANTICOLL1;
    ucComMF522Buf[1] = 0x70;
    ucComMF522Buf[6] = 0;
    for (i = 0; i < 4; i++)
    {
        ucComMF522Buf[i + 2] = *(pSnr + i);
        ucComMF522Buf[6] ^= *(pSnr + i);
    }
    CalulateCRC(ucComMF522Buf, 7, &ucComMF522Buf[7]);
    ClearBitMask(Status2Reg, 0x08);
    status = PcdComMF522(PCD_TRANSCEIVE, ucComMF522Buf, 9, ucComMF522Buf, &unLen);

    if ((status == MI_OK) && (unLen == 0x18))
    {
        status = MI_OK;
    }
    else
    {
        status = MI_ERR;
    }
    return status;
}

/////////////////////////////////////////////////////////////////////
// 功    能：验证卡片密码
// 参数说明: auth_mode[IN]: 密码验证模式
//                  0x60 = 验证A密钥
//                  0x61 = 验证B密钥
//           addr[IN]：块地址
//           pKey[IN]：密码
//           pSnr[IN]：卡片序列号，4字节
// 返    回: 成功返回MI_OK
/////////////////////////////////////////////////////////////////////
char PcdAuthState(unsigned char auth_mode, unsigned char addr, unsigned char *pKey, unsigned char *pSnr)
{
    char status;
    unsigned int unLen;
    unsigned char i, ucComMF522Buf[MAXRLEN];

    ucComMF522Buf[0] = auth_mode;
    ucComMF522Buf[1] = addr;
    for (i = 0; i < 6; i++)
    {
        ucComMF522Buf[i + 2] = *(pKey + i);
    }
    for (i = 0; i < 4; i++)
    {
        ucComMF522Buf[i + 8] = *(pSnr + i);
    }
    status = PcdComMF522(PCD_AUTHENT, ucComMF522Buf, 12, ucComMF522Buf, &unLen);
    if ((status != MI_OK) || (!(ReadRawRC(Status2Reg) & 0x08)))
    {
        status = MI_ERR;
    }
    return status;
}

/////////////////////////////////////////////////////////////////////
// 功    能：读取M1卡一块数据
// 参数说明: addr[IN]：块地址
//           pData[OUT]：读出的数据，16字节
// 返    回: 成功返回MI_OK
/////////////////////////////////////////////////////////////////////
char PcdRead(unsigned char addr, unsigned char *pData)
{
    char status;
    unsigned int unLen;
    unsigned char i, ucComMF522Buf[MAXRLEN];

    ucComMF522Buf[0] = PICC_READ;
    ucComMF522Buf[1] = addr;
    CalulateCRC(ucComMF522Buf, 2, &ucComMF522Buf[2]);
    status = PcdComMF522(PCD_TRANSCEIVE, ucComMF522Buf, 4, ucComMF522Buf, &unLen);
    if ((status == MI_OK) && (unLen == 0x90))
    {
        for (i = 0; i < 16; i++)
        {
            *(pData + i) = ucComMF522Buf[i];
        }
    }
    else
    {
        status = MI_ERR;
    }
    return status;
}

/////////////////////////////////////////////////////////////////////
// 功    能：写数据到M1卡一块
// 参数说明: addr[IN]：块地址
//           pData[IN]：写入的数据，16字节
// 返    回: 成功返回MI_OK
/////////////////////////////////////////////////////////////////////
char PcdWrite(unsigned char addr, unsigned char *pData)
{
    char status;
    unsigned int unLen;
    unsigned char i, ucComMF522Buf[MAXRLEN];

    ucComMF522Buf[0] = PICC_WRITE;
    ucComMF522Buf[1] = addr;
    CalulateCRC(ucComMF522Buf, 2, &ucComMF522Buf[2]);
    status = PcdComMF522(PCD_TRANSCEIVE, ucComMF522Buf, 4, ucComMF522Buf, &unLen);

    if ((status != MI_OK) || (unLen != 4) || ((ucComMF522Buf[0] & 0x0F) != 0x0A))
    {
        status = MI_ERR;
    }

    if (status == MI_OK)
    {
        for (i = 0; i < 16; i++)
        {
            ucComMF522Buf[i] = *(pData + i);
        }
        CalulateCRC(ucComMF522Buf, 16, &ucComMF522Buf[16]);
        status = PcdComMF522(PCD_TRANSCEIVE, ucComMF522Buf, 18, ucComMF522Buf, &unLen);
        if ((status != MI_OK) || (unLen != 4) || ((ucComMF522Buf[0] & 0x0F) != 0x0A))
        {
            status = MI_ERR;
        }
    }
    return status;
}

/////////////////////////////////////////////////////////////////////
// 功    能：命令卡片进入休眠状态
// 返    回: 成功返回MI_OK
/////////////////////////////////////////////////////////////////////
char PcdHalt(void)
{
    char status;
    unsigned int unLen;
    unsigned char ucComMF522Buf[MAXRLEN];

    ucComMF522Buf[0] = PICC_HALT;
    ucComMF522Buf[1] = 0;
    CalulateCRC(ucComMF522Buf, 2, &ucComMF522Buf[2]);
    status = PcdComMF522(PCD_TRANSCEIVE, ucComMF522Buf, 4, ucComMF522Buf, &unLen);
    return status;
}

/////////////////////////////////////////////////////////////////////
// 用MF522计算CRC16函数
/////////////////////////////////////////////////////////////////////
char CalulateCRC(unsigned char *pIndata, unsigned char len, unsigned char *pOutData)
{
    unsigned char i, n;
    ClearBitMask(DivIrqReg, 0x04);
    WriteRawRC(CommandReg, PCD_IDLE);
    SetBitMask(FIFOLevelReg, 0x80);
    for (i = 0; i < len; i++)
    {
        WriteRawRC(FIFODataReg, *(pIndata + i));
    }
    WriteRawRC(CommandReg, PCD_CALCCRC);
    i = 0xFF;
    do
    {
        n = ReadRawRC(DivIrqReg);
        i--;
    } while ((i != 0) && !(n & 0x04));
    pOutData[0] = ReadRawRC(CRCResultRegL);
    pOutData[1] = ReadRawRC(CRCResultRegM);
    return MI_OK;
}

/////////////////////////////////////////////////////////////////////
// 功    能：复位RC522
// 返    回: 成功返回MI_OK
/////////////////////////////////////////////////////////////////////
char PcdReset(void)
{
    if (Rc522_OutSRst() != MI_OK)
        return MI_ERR;
    WriteRawRC(CommandReg, PCD_RESETPHASE);
    WriteRawRC(ModeReg, 0x3D); // 和Mifare卡通讯，CRC初始值0x6363
    WriteRawRC(TReloadRegL, 30);
    WriteRawRC(TReloadRegH, 0);
    WriteRawRC(TModeReg, 0x8D);
    WriteRawRC(TPrescalerReg, 0x3E);
    WriteRawRC(TxAutoReg, 0x40);

    return MI_OK;
}
//////////////////////////////////////////////////////////////////////
// 设置RC522的工作方式
//////////////////////////////////////////////////////////////////////
char M500PcdConfigISOType(unsigned char type)
{
    if (type == 'A') // ISO14443_A
    {
        ClearBitMask(Status2Reg, 0x08);
        WriteRawRC(ModeReg, 0x3D);	 // 3F
        WriteRawRC(RxSelReg, 0x86);	 // 84
        WriteRawRC(RFCfgReg, 0x7F);	 // 4F
        WriteRawRC(TReloadRegL, 30); // tmoLength);// TReloadVal = 'h6a =tmoLength(dec)
        WriteRawRC(TReloadRegH, 0);
        WriteRawRC(TModeReg, 0x8D);
        WriteRawRC(TPrescalerReg, 0x3E);
        rt_thread_delay(10);
        PcdAntennaOn();
    }
    else
    {
        return ((char) -1);
    }
    return MI_OK;
}
/*************************************************
 Function:       Send_data
 Description:
 write a byte to serial port
 Parameter:
 ch            the byte to write
 Return:
 None
 **************************************************/
void Send_data(unsigned char ch)
{
    if (RFID_serial != RT_NULL)
        rt_device_write(RFID_serial, 0, &ch, 1);
}

/*************************************************
 Function:       Rece_data
 Description:
 get a byte from serial port
 Parameter:
 ch            the byte to save the received byte
 WaitTime      the counter for polling, avoid endless loop.
 Return:
 STATUS_SUCCESS         get a byte data successfully
 STATUS_IO_TIMEOUT      time out
 **************************************************/
short Rece_data(unsigned char *ch, unsigned int WaitTime)
{
    if (RFID_serial != RT_NULL)
    {
        /* 阻塞等待接收信号量*/
        if (RT_EOK == rt_sem_take(&rx_sem, WaitTime))
        {
            if (rt_device_read(RFID_serial, -1, ch, 1) != 0) // 读取 USART1 数据
                return STATUS_SUCCESS;
        }
    }
    Rc522_LinkFlag = 0;
    return STATUS_IO_TIMEOUT;
}
/////////////////////////////////////////////////////////////////////
// 功    能：读RC632寄存器
// 参数说明：Address[IN]:寄存器地址
// 返    回：读出的值
/////////////////////////////////////////////////////////////////////
unsigned char ReadRawRC(unsigned char Address)
{
    unsigned char RegVal;
    short status;
    Address = (Address & 0x3f) | 0x80; // code the first byte
    Send_data(Address);
    status = Rece_data(&RegVal, 5);
    if (status != STATUS_SUCCESS)
        return 0xff;
    return RegVal;
}

short WriteRawRC_HDL(unsigned char Address, unsigned char value)
{
    unsigned char EchoByte;
    short status;
    uint8_t e = 3;

    Address &= 0x3f; // code the first byte
    for (e = 0; e < 3; e++)
    {
        Send_data(Address);
        status = Rece_data(&EchoByte, 10000);
        if (status == STATUS_SUCCESS)
        {
            if (Address == EchoByte)
            {
                Send_data(value);
                break;
            }
            else
            {
                status = STARUS_ADDR_RERR;
            }
        }
    }
    return status;
}

/////////////////////////////////////////////////////////////////////
// 功    能：置RC522寄存器位
// 参数说明：reg[IN]:寄存器地址
//           mask[IN]:置位值
/////////////////////////////////////////////////////////////////////
char SetBitMask(unsigned char reg, unsigned char mask)
{
    char tmp = 0x0;
    tmp = ReadRawRC(reg);
    WriteRawRC(reg, tmp | mask); // set bit mask
    return MI_OK;
}

/////////////////////////////////////////////////////////////////////
// 功    能：清RC522寄存器位
// 参数说明：reg[IN]:寄存器地址
//           mask[IN]:清位值
/////////////////////////////////////////////////////////////////////
char ClearBitMask(unsigned char reg, unsigned char mask)
{
    char tmp = 0x0;
    tmp = ReadRawRC(reg);
    WriteRawRC(reg, tmp & ~mask); // clear bit mask
    return MI_OK;
}

/////////////////////////////////////////////////////////////////////
// 功    能：通过RC522和ISO14443卡通讯
// 参数说明：Command[IN]:RC522命令字
//           pInData[IN]:通过RC522发送到卡片的数据
//           InLenByte[IN]:发送数据的字节长度
//           pOutData[OUT]:接收到的卡片返回数据
//           *pOutLenBit[OUT]:返回数据的位长度
/////////////////////////////////////////////////////////////////////
char PcdComMF522(unsigned char Command, unsigned char *pInData, unsigned char InLenByte, unsigned char *pOutData,
        unsigned int *pOutLenBit)
{
    char status = MI_ERR;
    unsigned char irqEn = 0x00;
    unsigned char waitFor = 0x00;
    unsigned char lastBits;
    unsigned char n;
    unsigned int i;

    switch (Command)
    {
    case PCD_AUTHENT:
        irqEn = 0x12;
        waitFor = 0x10;
        break;

    case PCD_TRANSCEIVE:
        irqEn = 0x77;
        waitFor = 0x30;
        break;

    default:
        break;
    }
    WriteRawRC(ComIEnReg, irqEn | 0x80);
    ClearBitMask(ComIrqReg, 0x80);
    WriteRawRC(CommandReg, PCD_IDLE);
    SetBitMask(FIFOLevelReg, 0x80);
    for (i = 0; i < InLenByte; i++)
    {
        WriteRawRC(FIFODataReg, pInData[i]);
    }
    WriteRawRC(CommandReg, Command);
    if (Command == PCD_TRANSCEIVE)
    {
        SetBitMask(BitFramingReg, 0x80);
    }
    i = 6; // 根据时钟频率调整，操作M1卡最大等待时间25ms
    do
    {
        n = ReadRawRC(ComIrqReg);
        i--;
    } while ((i != 0) && !(n & 0x01) && !(n & waitFor));
    ClearBitMask(BitFramingReg, 0x80);
    if (i != 0)
    {
        if (!(ReadRawRC(ErrorReg) & 0x1B))
        {
            status = MI_OK;
            if (n & irqEn & 0x01)
            {
                status = MI_NOTAGERR;
            }
            if (Command == PCD_TRANSCEIVE)
            {
                n = ReadRawRC(FIFOLevelReg);
                lastBits = ReadRawRC(ControlReg) & 0x07;
                if (lastBits)
                {
                    *pOutLenBit = (n - 1) * 8 + lastBits;
                }
                else
                {
                    *pOutLenBit = n * 8;
                }
                if (n == 0)
                {
                    n = 1;
                }
                if (n > MAXRLEN)
                {
                    n = MAXRLEN;
                }
                for (i = 0; i < n; i++)
                {
                    pOutData[i] = ReadRawRC(FIFODataReg);
                }
            }
        }
        else
        {
            status = MI_ERR;
        }
    }
    SetBitMask(ControlReg, 0x80); // stop timer now
    WriteRawRC(CommandReg, PCD_IDLE);
    if (status)
    {
    }
    return status;
}

/////////////////////////////////////////////////////////////////////
// 开启天线
// 每次启动或关闭天险发射之间应至少有1ms的间隔
/////////////////////////////////////////////////////////////////////
void PcdAntennaOn()
{
    unsigned char i;
    i = ReadRawRC(TxControlReg);
    if (!(i & 0x03))
    {
        SetBitMask(TxControlReg, 0x03);
    }
}

/////////////////////////////////////////////////////////////////////
// 关闭天线
/////////////////////////////////////////////////////////////////////
void PcdAntennaOff()
{
    ClearBitMask(TxControlReg, 0x03);
}

// 等待卡离开
char WaitCardOff(void)
{
    unsigned char status, TagType[2];

    status = PcdRequest(REQ_ALL, TagType);
    if (status)
    {
        status = PcdRequest(REQ_ALL, TagType);
        if (status)
        {
            status = PcdRequest(REQ_ALL, TagType); //三次读不到卡说明离开了读卡范围
            if (status)
            {
                return 0;
            }
        }
    }
    return 1;
}

uint8_t Rc522_GetLinkFlag(void)
{
    return Rc522_LinkFlag;
}

void Rc522_LinkTest(void)
{
    ReadRawRC(TxControlReg);
}

int8_t Rc522_OutSRst(void)
{
    char Rt = MI_ERR;
    uint8_t Rd = 0;
    uint16_t i = 0;

    for (i = 0; i < 100; i++)
    {
        Send_data(0x55);
        if (Rece_data(&Rd, 25) == STATUS_SUCCESS)
        {
            Send_data(0x55);
            rt_thread_delay(100);
            Rt = MI_OK;
            break;
        }
    }
    return Rt;
}
