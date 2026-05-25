/*
* Copyright (c) 2006-2021, RT-Thread Development Team
 *
 * SPDX-License-Identifier: Apache-2.0
 *
 * Change Logs:
 * Date           Author       Notes
 * 2024-04-07     lzh28       the first version
 */

#include "USER.h"
#include "Apath.h"
int dis = 0;             //??????????
uint8_t AoutTick = 0;              //??????λ
uint8_t Plate[7] = {0};            //????
uint8_t f_weather = 0;               //?????????
uint8_t f_temp = 0;                  //????????
int t=0;
int r=0;   //·???λ
int h=0;
uint8_t motorcycle = 0, bike = 0, sedan = 0, truck = 0;//????????
rt_tick_t TICK_TIM;                //?????????
PlateType Type = NULL_;                //????????
static char ESC = 0;        //?????????λ
int Garage_level = 0;               // ???????????
int Inf_init = 0, Inf = 0;           //·??????λ??·?????λ
static uint8_t Graph = 0;   //??????????????
uint8_t pedestrian = 0, mack = 0;   //????,????
uint8_t GraphData[5][8][6] = { 0 };   //????????
char A = 0, B = 0, C = 0, D = 0, XX = 0;
uint8_t Car_tx_buf[100] = { 0 };   //??????????????
uint8_t data[32] = "?????�?????????";
uint8_t two_data[32] = "?????�?????????";
uint8_t data_1[32] = "??????20??????????????";
uint8_t data_2[32] = "???С??20??????????";
static int  g_current_step    = 0;    // 0=??????????1=?????1???????2=?????2??????...
static bool g_has_data_for_step= false; // ?????????????????????????
static int  g_temp_diff       = 0;    // ??????????????(?????????????κ?????)
static uint8_t wifi_data[8] = { 0x55, 0x05, 0x00, 0x00, 0x00, 0x00, 0x00, 0xBB };
uint8_t SpecialTerrainFlag = 0;    //?????????λ
uint8_t Camel=0;//????
//uint8_t yy_mode[10]="??????????";
//uint8_t yy_mode1[10]="??????????";
uint8_t flag = 0;
uint8_t jqj = 0;

int beep(int argc, const char *argv[])
{

    if (argc < 2)  // ?????????????
    {
        rt_kprintf("error! No argument passed.\n");
        return -1;  // ?????????????????
    }

    if (g_current_step == 0)
    {
        rt_kprintf("[beep] ?????????????????: %s\n", argv[1]);
        return -1;
    }


    rt_kprintf("???????%d ????:%s\n",strlen(argv[1]),argv[1]);
    // ???????????????????
    if(g_has_data_for_step == true)
    {
        rt_kprintf("[beep] ??????????????: %s\n", argv[1]);
        return -1;
    }
    if(strlen(argv[1]) == 11)
    {

//        Td[0] = (((argv[1][0] - '0') * 10) + (argv[1][1] - '0')) - (((argv[1][6] - '0') * 10) + (argv[1][7] - '0'));
        int value = (((argv[1][0] - '0') * 10) + (argv[1][1] - '0')) - (((argv[1][6] - '0') * 10) + (argv[1][7] - '0'));
        g_temp_diff         = value;    // ????????
        g_has_data_for_step = true;     // ?????????????

        rt_kprintf("[beep] g_current_step=%d, ?????????=%d\n", g_current_step, value);




    }
    else
    {
        rt_kprintf("?????????\n");
        return -1;  // ?????????????????
    }


    return 0;
}

MSH_CMD_EXPORT(beep, Control the buzzer);

void tick(void)
{
    switch (AoutTick)
    {
    case 1:
        mk_display_to_mode_timer(1);

        Car_Track_RFID(40,700);
        Car_Go_RFID(40,210);
        car_operator(hf_right,0,0,0);
//        ????
        rt_thread_mdelay(15*1000);
        if(Photovoltai_cpanel() == Camel){
            rt_kprintf("????:%s\n",Camel);
            YY1_Play_Zigbee("????з??????");
       }else {
           YY1_Play_Zigbee("????з??????");

       }
        car_operator(hf_left  ,0,0,0);
        car_operator(hf_left  ,0,0,0);
        mk_alarm_to_modify(0x01,0x02,0x03,0x04,0x05,0x06);
        car_operator(hf_right,0,0,0);
        car_operator(no,1,2000,0);
        car_operator(go,0,0,700);//???????
        car_operator(no,1,2000,250);
         TICK_TIM = rt_tick_get() + 80000;
         camera(1);
         mk_multinfodisplay_to_image_mode('A', 2);
         rt_thread_mdelay(3000);
         while (TICK_TIM > rt_tick_get())
         {
             if (Plate[0] == 0 && Plate[1] == 0)
             {
                 if (PlateRecognition_blue(Plate, Type) == 1)
                 {
                     rt_kprintf("????:%s\n", Plate);
                     ESC = ESC | 0x01;
                 }
             }
             if (motorcycle == 0 && bike == 0 && sedan == 0 && truck == 0)
             {
                 if (RecognitionCar(&motorcycle, &bike, &sedan, &truck) == 1)
                 {
                     rt_kprintf("????:%d\r?????:%d\rС???:%d\r????:%d\r\n", motorcycle, bike, sedan, truck);
                     ESC = ESC | 0x02;
                 }
             }
             if ((ESC & 0x04) == 0 && RecognitionOCR_Judge_character() == 1)
             {
                  if (RecognitionGraph(GraphData[Graph]) == 1)
                  {
                      ESC = ESC | 0x04;
                      Graph++;
                  }
             }

              if (pedestrian == 0 && mack == 0)
              {
                  if (RecognitionPedestrianMask(&pedestrian, &mack) == 1)
                  {
                      pedestrian = pedestrian + mack;
                      rt_kprintf("????%d\n", pedestrian);
                      ESC = ESC | 0x08;
                  }
              }

              if (ESC == 0x0f)
                  break;
              mk_multinfodisplay_to_image_mode('A', 2);
              rt_thread_mdelay(3000);
           }
           for (int i = 0; i < Graph; i++)
           {
               A += GraphData[i][0][3];
               B += GraphData[i][4][1];
               C += GraphData[i][3][4];
               D += GraphData[i][2][0];
           }
           XX = FindMaxColorOccurrences(GraphData, Graph);
           rt_kprintf("A:%d,B:%d,C:%d,D:%d,XX:%d\n", A, B, C, D, XX);
           mk_multinfodisplay_to_mode_hex('A', A << 20 | B << 16 | C << 12 | D << 8 | to_hex_code(XX));

           car_operator(right_MP,0,0,0);
           car_operator(right_MP,0,0,0);
           car_operator(hf_left,0,0,0);
            if (motorcycle != 0)
                ltxs_zdy((uint8_t *) "????", 6); //???????
            else if (bike != 0)
                ltxs_zdy((uint8_t *) "?????", 6); //???????
            else if (sedan != 0)
                ltxs_zdy((uint8_t *) "С???", 6); //???????
            else if (truck != 0)
                ltxs_zdy((uint8_t *) "????", 4); //???????
            else
                ltxs_zdy((uint8_t *) "?????", 6);
            rt_thread_mdelay(4000);
            car_operator(hf_right,0,0,0);
            car_operator(right_MP,0,0,0);
            mk_gate_to_license_plate_string((char *) Plate);//???
            YY1_Play_Zigbee("??????????");
//            BKRC_Voice_broadcast(2);
            car_operator(no,1,2000,0);
            car_operator(go,0,0,250);

             car_operator(right_MP,0,0,0);
             rt_thread_mdelay(4000);
             Inf_init = Light_Inf(Inf);
             if(Inf==4){
                 BKRC_Voice_broadcast(3);
             }
             else {
                 BKRC_Voice_broadcast(4);
            }
            camera(2);
            car_operator(left_MP,0,0,0);
            car_operator(left_MP,0,0,0);
//                     car_operator(hf_right,0,0,0);
                     //????

            car_operator(no,1,500,0);

            rt_thread_mdelay(3000);
            if (Photovoltai_cpanel() == RT_TRUE) //???
            {
              set_Photovoltaic_panel_mode(1, 1);
              TICK_TIM = rt_tick_get() + 35000;
              rt_thread_mdelay(30000);
              while (TICK_TIM > rt_tick_get())
              {
                  rt_thread_mdelay(100);
                  if (mv1268Data.ID[1] == 0)
                      break;
              }
            }
           /*
            ???????????????

            */
            rt_thread_mdelay(3000);
            car_operator(no,1,2000,250);
            car_operator(no,1,700,0);

            rt_thread_mdelay(3000);
            if (Photovoltai_cpanel() == RT_TRUE) //???
            {
                set_Photovoltaic_panel_mode(2, 1);
                TICK_TIM = rt_tick_get() + 35000;
                rt_thread_mdelay(30000);
                while (TICK_TIM > rt_tick_get())
                {
                    rt_thread_mdelay(100);
                    if (mv1268Data.ID[1] == 0)
                        break;
                }
            }
            rt_thread_mdelay(3000);
            camera(3);
            car_operator(no,1,2000,0);
//                 for (int i = 0; i < 5; i++)
//                 {
//                     if (QR_code() != 0)
//                     {
//                         YY1_Play_Zigbee((char *) QRdata[0].Data);
//                         rt_thread_mdelay(5000);
//                         YY1_Play_Zigbee((char *) QRdata[0].Data);
//
//                     }
//                 }

             //        Car_Track_retreat(40,80);
                dis=ranging_more()+25;
                h=dis/100;
                mk_display_to_mode_distance(dis);//???
                YY1_Play_Zigbee("????????????????????");
                rt_thread_mdelay(2000);
                car_operator(go,0,0,250);
                car_operator(left_MP,0,0,0);
                Car_Track_RFID(40,2000);
                Car_Go_RFID(40,250);
                rt_thread_mdelay(3000);
                Traffic_light_recognition('A');
                car_operator(no,1,2000,250);
                car_operator(left_MP, 0, 0, 0);
                   //????
                camera(2);

                rt_thread_mdelay(3000);

                if (Photovoltai_cpanel() == RT_TRUE) //???
                {
                  set_Photovoltaic_panel_mode(3, 1);
                  rt_thread_mdelay(100);
                  set_Photovoltaic_panel_mode(3, 1);
                  TICK_TIM = rt_tick_get() + 35000;
                  rt_thread_mdelay(30000);
                  while (TICK_TIM > rt_tick_get())
                  {
                      rt_thread_mdelay(100);
                      if (mv1268Data.ID[1] == 0)
                          break;
                  }
                }
                rt_thread_mdelay(3000);
                car_operator(no,1,2000,250);
                car_operator(left_MP,0,0,0);
                car_operator(no,0,0,300);
                car_operator(back,0,0,800);
                mk_display_to_mode_timer(0);



        AoutTick++;
        break;
    case 2:
        AoutTick++;
        break;
    case 3:
        AoutTick++;
        break;
    case 4:

        AoutTick++;
        break;
    case 5:
        AoutTick++;
        break;
    case 6:
        AoutTick++;
        break;
    case 8:
        AoutTick++;
        break;
    case 9:
        AoutTick++;
        break;
    case 10:
        AoutTick++;
        break;
    case 11:
        AoutTick++;
        break;
    case 12:
        AoutTick++;
        break;
    case 13:
        AoutTick++;
        break;
    case 14:
        AoutTick++;
        break;
    case 15:
        AoutTick++;
        break;
    }
}

void thread_usrt_entry(void* parameter)
{
    unsigned int start_time = rt_tick_get();
    rt_tick_t last_broadcast = 0;  /* 上次广播时间 */
    rt_tick_t now;

    while (1)
    {
        now = rt_tick_get();

        /* ===== 原有状态机 ===== */
        switch (AoutTick)
        {

        case 2:
//            set_Photovoltaic_panel_mode(3, 1);

            if(flag == 0)
            {
                flag = 1;
                camera(2);
                car_operator(go, 0, 0, 1000);
                rt_thread_mdelay(3000);
                if (Photovoltai_cpanel() == RT_TRUE) //???
                {
                  set_Photovoltaic_panel_mode(1, 1);
                  TICK_TIM = rt_tick_get() + 10000;
                  rt_thread_mdelay(8000);
                  while (TICK_TIM > rt_tick_get())
                  {
                      rt_thread_mdelay(100);
                      if (mv1268Data.ID[1] == 0)
                          break;

                  }
               }

                g_current_step = 1;
                g_has_data_for_step = false;

                for(int i = 0; i < 20; i++)
                {
                    rt_kprintf("??%d?ε??\n",i);
                    if(g_has_data_for_step)
                    {
                        rt_kprintf("??????????%d\n",g_temp_diff);

                        break;
                    }
                    rt_thread_mdelay(1000);
                }

                rt_thread_mdelay(1000);

                data[18] = (g_temp_diff / 10) + '0';
                data[19] = (g_temp_diff % 10) + '0';
                data[20] = '\0';
                rt_kprintf("????:%s\n",data);

                rt_thread_mdelay(8000);
                if(g_temp_diff >= 10)
                {
                    ATK_MV1268D_TxT_Check(0,1);
                    BEEP_bibi();
                    rt_thread_mdelay(100);
                    ATK_MV1268D_TxT_Check(0,1);
                    LED1_ON();
                    rt_kprintf("123");
                }
                else {
                    rt_thread_mdelay(1000);
                    rt_kprintf("321");
                }

                rt_thread_mdelay(10000);
                car_operator(go, 0, 0, 800);
                rt_thread_mdelay(5000);
                if (Photovoltai_cpanel() == RT_TRUE) //??
                {
                  set_Photovoltaic_panel_mode(2, 1);
                  TICK_TIM = rt_tick_get() + 15000;
                  rt_thread_mdelay(10000);
                  while (TICK_TIM > rt_tick_get())
                  {
                      rt_thread_mdelay(100);
                      if (mv1268Data.ID[1] == 0)
                          break;
                  }
                }

                car_operator(go, 0, 0, 800);
            }
            while(1)
            {
                if(esp32_cpanel() == RT_TRUE)
                {
                    rt_thread_mdelay(2000);
                    set_Photovoltaic_panel_mode(3, 1);
                }
            }


            break;
        case 3:
            set_Photovoltaic_panel_mode(3, 1);

            break;
        case 4:
            set_Photovoltaic_panel_mode(2, 1);

            break;
        }
        rt_thread_mdelay(100);

        /* ===== 新增: LAN广播通信 =====" */
        /* 每5秒广播查询上位机指令 */
        if (car_lan_is_ready() && (now - last_broadcast > 5000))
        {
            last_broadcast = now;

            uint8_t resp[64];
            int len = car_lan_broadcast_request(
                0xA0,           /* 功能码: 请求指令 */
                0x00, 0x00, 0x00,
                resp, sizeof(resp),
                3000            /* 等3秒响应 */
            );

            if (len >= 8)
            {
                /* 根据上位机回复的功能码执行动作 */
                switch (resp[2])
                {
                case 0x01:  /* 停车 */
                    car_operator(no, 0, 0, 0);
                    rt_kprintf("[LAN] 收到停车指令\n");
                    break;
                case 0x02:  /* 启动完整任务 */
                    AoutTick = 1;
                    rt_kprintf("[LAN] 收到启动任务指令\n");
                    break;
                case 0x03:  /* 启动太阳能板模式 */
                    AoutTick = 2;
                    rt_kprintf("[LAN] 收到太阳能板模式指令\n");
                    break;
                default:
                    rt_kprintf("[LAN] 未知指令 0x%02X\n", resp[2]);
                    break;
                }
            }
        }

        /* 非阻塞检查是否有紧急广播数据 */
        {
            uint8_t rx[64];
            int n = car_lan_receive(rx, 0);  /* 不等待 */
            if (n >= 8)
            {
                rt_kprintf("[LAN] 收到紧急数据 cmd=0x%02X\n", rx[2]);
                /* 在这里添加紧急指令处理 */
            }
        }

        /* ===== 原有: 摄像头数据上报 ===== */
        {
            start_time = rt_tick_get();
            for (int i = 1; i <= 4; i++)
            {
                if (mv1268Data.TimID[i - 1] != 0 && mv1268Data.TimID[i - 1] + 1000 > rt_tick_get())
                {
                    wifi_data[2] = i;
                    wifi_data[3] = 1;
                    wifi_data[4] = mv1268Data.ID[i - 1] == 1 ? 1 : 0;
                    wifi_data[5] = mv1268Data.ID[i - 1] == 2 ? 1 : 0;
                    mv1268Data.TimID[i - 1] = 0;
                    wifi_data[6] = send_verify(wifi_data);
                    WifiWriteByte(wifi_data, 8); // ???Wifi???????????
                }
            }
        }
        LED4_NOT()
        ;
        Can_WifiRx_Check();
//        tick();
        ;
    }
}
