/*
 * Copyright (c) 2006-2021, RT-Thread Development Team
 *
 * SPDX-License-Identifier: Apache-2.0
 *
 * Change Logs:
 * Date           Author       Notes
 * 2024-04-08     lzh28       the first version
 */
#ifndef APPLICATIONS_HARDWARE_TASK_PROGRAM_H_
#define APPLICATIONS_HARDWARE_TASK_PROGRAM_H_

int to_hex_code(int dec);
int to_dec_code(int hex);

void markerWriteByte(uint8_t *data, uint8_t len);
void BEEP_bibi(void);
//#########################################################################################################################################
/*2.主从通信*/

int16_t mk_car_rx(uint8_t *rx_buff, uint8_t buff_len, rt_tick_t stetim);
char mk_car_tx(uint8_t *tx_buf, int buf_len);
/*3.智能道闸标志物控制指令数据结构*/
void mk_gate_to_enable(rt_bool_t enable);
void mk_gate_to_angle(uint8_t specify);
void mk_gate_to_license_plate(const char asc1, const char asc2, const char asc3, const char asc4, const char asc5,
        const char asc6);
void mk_gate_to_license_plate_string(const char* plate);
void mk_gate_to_query(void);
rt_bool_t mk_gate_to_get_state(void);

/*4.智能显示标志物控制指令数据结构 [LED标志物]*/
void mk_display_to_nixie(rt_bool_t up_down, uint8_t num1, uint8_t num2, uint8_t num3);
void mk_display_to_number(rt_bool_t up_down, uint32_t num);
void mk_display_to_mode_timer(uint8_t mode);
void mk_display_to_mode_distance(uint16_t dist);

/*5.智能立体车库标志物（A/B）控制指令数据结构*/
void mk_garage_to_floor(char select, uint8_t floor);
void mk_garage_to_query(char select, uint8_t type);
uint8_t mk_garage_to_response_for_floor(char select);
void mk_garage_to_wait_floor(char select, uint8_t floor);

/*6.智能公交站标志物（新）控制指令数据结构*/
void mk_busstop_to_voice_assign(uint8_t specify);
void mk_busstop_to_voice_random(void);
void mk_busstop_to_set_rtc_date(uint8_t year, uint8_t month, uint8_t day);
void mk_busstop_to_set_rtc_time(uint8_t hour, uint8_t min, uint8_t sec);
void mk_busstop_to_set_weather_and_temp(uint8_t weather, uint8_t temp);
void mk_busstop_to_query_for_rtc_date(void);
void mk_busstop_to_query_for_rtc_time(void);
void mk_busstop_to_query_for_weather_and_temp(void);
void mk_busstop_to_synthesis_contrl(uint8_t specify);
rt_bool_t mk_busstop_to_response_for_rtc_date(uint8_t *f_year, uint8_t *f_month, uint8_t *f_day);
rt_bool_t mk_busstop_to_response_for_rtc_time(uint8_t *f_hour, uint8_t *f_min, uint8_t *f_sec);
rt_bool_t mk_busstop_to_response_for_weather_and_temp(uint8_t *f_weat, uint8_t *f_temp);
void YY1_Play_Zigbee(char *p);

/*7.智能报警台标志物控制指令数据结构*/
void mk_alarm_to_unlock(uint8_t code1, uint8_t code2, uint8_t code3, uint8_t code4, uint8_t code5, uint8_t code6);
void mk_alarm_to_unlock_buf(uint8_t *unlock);
void mk_alarm_to_modify(uint8_t code1, uint8_t code2, uint8_t code3, uint8_t code4, uint8_t code5, uint8_t code6);
void mk_alarm_to_modify_buf(uint8_t *modify);
void mk_alarm_to_query(void);
rt_bool_t mk_alarm_to_get_coord(uint8_t *x_coord, uint8_t *y_coord);

/*8.多功能信息显示标志物（A/B/C）控制指令数据结构(TFT)*/
void mk_multinfodisplay_to_image(char select, uint8_t specify);
void mk_multinfodisplay_to_image_mode(char select, uint8_t specify);
void mk_multinfodisplay_to_license_plate(char select, const char asc1, const char asc2, const char asc3,
const char asc4, const char asc5, const char asc6);
void mk_multinfodisplay_to_license_plate_string(char select, const char*plate);
void mk_multinfodisplay_to_mode_timer(char select, uint8_t specify);
void mk_multinfodisplay_to_mode_hex(char select, uint32_t data);
void mk_multinfodisplay_to_mode_distance(char select, uint16_t dist);
void mk_multinfodisplay_to_mode_traffic(char select, uint16_t specify);

/*9.智能路灯标志物控制指令数据结构*/
void mk_streetlamp_to_light(uint8_t move);
uint8_t Light_Inf(uint8_t gear);

/*10.智能无线充电标志物控制指令数据结构*/
void mk_wirelesscharger_to_unlock(rt_bool_t enable);
void mk_wirelesscharger_to_input(uint8_t code1, uint8_t code2, uint8_t code3);
void mk_wirelesscharger_to_input_buf(uint8_t *input);
void mk_wirelesscharger_to_modify(uint8_t code1, uint8_t code2, uint8_t code3);
void mk_wirelesscharger_to_modify_buf(uint8_t *modify);
/*11.智能ETC系统标志物控制指令数据结构*/
void mk_ETCsystem_to_angle(uint8_t l_specify, uint8_t r_specify);
rt_bool_t mk_ETCsystem_to_get_state(void);

/*12.智能交通信号灯标志物（A/B/C/D）控制指令数据结构*/
void mk_trafficlight_to_action(char select);
void mk_trafficlight_to_judge(char select, uint8_t color);
rt_bool_t mk_trafficlight_to_get_state(char select);

/*13.特殊地形标志物控制指令数据结构*/
void mk_special_terrain_to_query(void);
int8_t mk_special_terrain_get_status(void);

/*14.智能立体显示标志物控制指令数据结构*/
void mk_stereo_display_to_license_plate_and_coordinate(const char asc1, const char asc2, const char asc3,
        const char asc4, const char asc5, const char asc6, const char x_coor, const char y_coor);
void mk_stereo_display_to_license_plate_and_coordinate_string(const char *plate, const char x_coor, const char y_coor);
void mk_stereo_display_to_distance(uint8_t dist);
void mk_stereo_display_to_image(uint8_t image);
void mk_stereo_display_to_color(uint8_t color);
void mk_stereo_display_to_traffic_warn(uint8_t warn);
void mk_stereo_display_to_traffic_semaphore(uint8_t semaphore);
void mk_stereo_display_to_default(void);
void mk_stereo_display_to_text_color(uint8_t r_color, uint8_t g_color, uint8_t b_color);
void ltxs_zdy(uint8_t *warn, uint8_t len);

/*15. 自动评分系统与嵌入式智能车开发单元（A/B）控制指令数据结构*/
void mk_scoring_system(uint8_t id);

#endif /* APPLICATIONS_HARDWARE_TASK_PROGRAM_H_ */
