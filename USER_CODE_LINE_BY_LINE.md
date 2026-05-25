# USER.c 逐行代码详细解读

## 文件信息
- **文件名**: USER.c
- **功能**: 主任务逻辑实现
- **作者**: lzh28
- **日期**: 2024-04-07

---

## 第一部分：头文件引用 (第1-12行)

```c
1: /*
2:  * Copyright (c) 2006-2021, RT-Thread Development Team
3:  *
4:  * SPDX-License-Identifier: Apache-2.0
5:  *
6:  * Change Logs:
7:  * Date           Author       Notes
8:  * 2024-04-07     lzh28       the first version
9:  */
```
**解读**: RT-Thread标准版权声明，Apache 2.0开源协议

```c
10: 
11: #include "USER.h"
12: #include "Apath.h"
```
**解读**: 
- `USER.h`: 包含所有硬件驱动的头文件汇总
- `Apath.h`: A*路径规划算法头文件

---

## 第二部分：全局变量定义 (第13-45行)

```c
13: int dis = 0;             //超声波测距
```
**功能**: 存储超声波测距的距离值，单位cm

---

```c
14: uint8_t AoutTick = 0;              //任务标记
```
**功能**: 【核心任务状态控制变量】
- `0`: 初始等待状态
- `1`: 完整竞赛任务
- `2`: 太阳能板检测模式
- `3`: 光伏板模式3
- `4`: 光伏板模式2
- 其他值预留扩展

---

```c
15: uint8_t Plate[7] = {0};            //车牌
```
**功能**: 存储摄像头识别到的车牌号，6位ASCII字符+结束符

---

```c
16: uint8_t f_weather = 0;               //公交站天气
```
**功能**: 存储从公交站获取的天气数据

---

```c
17: uint8_t f_temp = 0;                  //公交站温度
```
**功能**: 存储从公交站获取的温度数据

---

```c
18: int t=0;
```
**功能**: 临时变量，用于中间计算

---

```c
19: int r=0;   //循迹定位
```
**功能**: 循迹定位相关变量

---

```c
20: int h=0;
```
**功能**: 高度或距离相关变量，用于距离转换计算

---

```c
21: uint8_t motorcycle = 0, bike = 0, sedan = 0, truck = 0;//车辆识别结果
```
**功能**: 存储4种车辆类型识别结果
- `motorcycle`: 摩托车
- `bike`: 自行车
- `sedan`: 小轿车
- `truck`: 卡车

---

```c
22: rt_tick_t TICK_TIM;                //任务定时器
```
**功能**: RT-Thread系统滴答定时器，用于超时检测

---

```c
23: PlateType Type = NULL_;                //车牌类型
```
**功能**: 车牌类型枚举变量

---

```c
24: static char ESC = 0;        //识别完成标志位
```
**功能**: 识别任务完成标志，使用位域存储
- bit0 (0x01): 车牌识别完成
- bit1 (0x02): 车辆识别完成
- bit2 (0x04): 图形识别完成
- bit3 (0x08): 行人识别完成
- 0x0F表示全部识别完成

---

```c
25: int Garage_level = 0;               //车库层级
```
**功能**: 车库楼层(1-4)

---

```c
26: int Inf_init = 0, Inf = 0;           //光照初始值和光照检测值
```
**功能**: 
- `Inf_init`: 光照传感器初始化值
- `Inf`: 实时光照检测值

---

```c
27: static uint8_t Graph = 0;   //识别到的图形数量
```
**功能**: 图形识别计数器

---

```c
28: uint8_t pedestrian = 0, mack = 0;   //行人,口罩
```
**功能**: 
- `pedestrian`: 行人数量
- `mack`: 口罩检测数量

---

```c
29: uint8_t GraphData[5][8][6] = { 0 };   //图形识别数据
```
**功能**: 存储图形识别数据，5组8x6矩阵

---

```c
30: char A = 0, B = 0, C = 0, D = 0, XX = 0;
```
**功能**: 图形颜色统计结果，A/B/C/D为各颜色计数，XX为最多颜色

---

```c
31: uint8_t Car_tx_buf[100] = { 0 };   //发送给从车的数据
```
**功能**: 主从车通信数据缓冲区

---

```c
32: uint8_t data[32] = "前���设备距离差为";
```
**功能**: 数码管显示字符串(显示温度差)

---

```c
33: uint8_t two_data[32] = "左侧设备距离差为";
```
**功能**: 备用显示字符串

---

```c
34: uint8_t data_1[32] = "下车距离20厘米异常退出";
```
**功能**: 错误提示字符串1

---

```c
35: uint8_t data_2[32] = "下车小于20厘米异常";
```
**功能**: 错误提示字符串2

---

```c
36: static int  g_current_step    = 0;    //当前任务步骤
```
**功能**: 当前任务步骤标记
- 0=需要接收数据
- 1=需要步骤1的数据
- 2=需要步骤2的数据

---

```c
37: static bool g_has_data_for_step= false; //是否已收到需要的数据
```
**功能**: 是否已成功接收温差的标志位

---

```c
38: static int  g_temp_diff       = 0;    //存储计算的温度差
```
**功能**: 存储WiFi接收到的温度差数值

---

```c
39: static uint8_t wifi_data[8] = { 0x55, 0x05, 0x00, 0x00, 0x00, 0x00, 0x00, 0xBB };
```
**功能**: WiFi发送数据帧
| 字节 | 值 | 说明 |
|------|------|------|
| [0] | 0x55 | 帧头 |
| [1] | 0x05 | 目标地址 |
| [2] | i | 摄像头ID |
| [3] | 1 | 标志位 |
| [4] | type1 | 类型1 |
| [5] | type2 | 类型2 |
| [6] | 校验和 | 校验 |
| [7] | 0xBB | 帧尾 |

---

```c
40: uint8_t SpecialTerrainFlag = 0;    //特殊地形标志位
```
**功能**: 特殊地形检测标志

---

```c
41: uint8_t Camel=0;//骆驼
```
**功能**: 骆驼检测标志(特殊标志物检测)

---

```c
42: //uint8_t yy_mode[10]="已超声波完成播报";
43: //uint8_t yy_mode1[10]="已超声播报";
```
**注释**: 预留的语音播报内容

---

```c
44: uint8_t flag = 0;
```
**功能**: 通用标志位，防止状态2重复执行

---

```c
45: uint8_t jqj = 0;
```
**功能**: 临时标志位

---

## 第三部分：beep命令函数 (第47-94行)

```c
47: /*
48:  * @brief FINSH调试命令，用于通过串口输入温度差数据
49:  * @param argc 参数数量
50:  * @param argv 参数内容(传入11位字符串格式: "12:30-15:30")
51:  */
52: int beep(int argc, const char *argv[])
53: {
54:     // 检查参数数量，如果少于2个则报错
55:     if (argc < 2)  // 参数数量不正确
56:     {
57:         rt_kprintf("error! No argument passed.\n");
58:         return -1;  // 没有提供数据时返回错误
59:     }
60: 
61:     // 检查当前步骤，如果还在等待数据阶段则继续
62:     if (g_current_step == 0)
63:     {
64:         rt_kprintf("[beep] 当前需要接收数据，忽略: %s\n", argv[1]);
65:         return -1;
66:     }
67: 
68:     // 打印输入参数的长度
69:     rt_kprintf("数据长度%d 内容:%s\n",strlen(argv[1]),argv[1]);
70: 
71:     // 如果已经收到过数据则忽略
72:     if(g_has_data_for_step == true)
73:     {
74:         rt_kprintf("[beep] 已接收到数据，忽略: %s\n", argv[1]);
75:         return -1;
76:     }
77: 
78:     // 验证输入是否为11位
79:     if(strlen(argv[1]) == 11)
80:     {
81:         /* 计算温度差(格式: "12:30-15:30")
82:          * args[0]-args[1] 为前一个时间(如12和30)
83:          * args[6]-args[7] 为后一个时间(如15和30)
84:          * 温度差 = (12*10+30) - (15*10+30)
85:          */
86:         int value = (((argv[1][0] - '0') * 10) + (argv[1][1] - '0')) 
87:                - (((argv[1][6] - '0') * 10) + (argv[1][7] - '0'));
88:         g_temp_diff         = value;    // 保存温度差
89:         g_has_data_for_step = true;     // 标记已收到数据
90: 
91:         rt_kprintf("[beep] g_current_step=%d, 温度差值=%d\n", g_current_step, value);
92:     }
93:     else
94:     {
95:         rt_kprintf("长度不正确\n");
96:         return -1;  // 长度不正确返回错误
97:     }
98:     
99:     return 0;
100: }
```
**功能**: FINSH命令行接口，用于WiFi未连接时通过串口手动输入温度差数据

---

```c
101: MSH_CMD_EXPORT(beep, Control the buzzer);
```
**功能**: 导出beep命令到FINSH shell

---

## 第四部分：tick任务函数 (第96-351行)

```c
102: /*
103:  * @brief 任务状态处理函数
104:  * @note 包含完整竞赛任务流程(Case 1)
105:  * 说明: 这个函数在主线程中调用，通过AoutTick=1触发
106:  */
107: void tick(void)
108: {
109:     // 根据任务状态执行不同任务
110:     switch (AoutTick)
111:     {
112:     /* ==================== 任务1: 完整竞赛任务流程 ==================== */
113:     case 1:
114:         /* 1. 开启计时器显示 */
115:         mk_display_to_mode_timer(1);
116:         
117:         /* 2. 循迹到第一个点，速度40，循迹脉冲700 */
118:         Car_Track_RFID(40,700);
119:         
120:         /* 3. 前进到第一个点，速度40，距离210 */
121:         Car_Go_RFID(40,210);
122:         
123:         /* 4. 右转45度 */
124:         car_operator(hf_right,0,0,0);
125:         
126:         /* 5. 延时15秒(等待处理) */
127:         rt_thread_mdelay(15*1000);
128:         
129:         /* 6. 检测骆驼标志物，播放语音 */
130:         if(Photovoltai_cpanel() == Camel){
131:             rt_kprintf("检测:%s\n",Camel);
132:             YY1_Play_Zigbee("前方非同方向路");
133:        }else {
134:            YY1_Play_Zigbee("前方非同方向路");
135: 
136:        }
137:         
138:         /* 7. 左转90度(x2) */
139:         car_operator(hf_left  ,0,0,0);
140:         car_operator(hf_left  ,0,0,0);
141:         
142:         /* 8. 修改报警台密码为: 01 02 03 04 05 06 */
143:         mk_alarm_to_modify(0x01,0x02,0x03,0x04,0x05,0x06);
144:         
145:         /* 9. 右转45度 */
146:         car_operator(hf_right,0,0,0);
147:         
148:         /* 10. 循迹，速度1，脉冲2000 */
149:         car_operator(no,1,2000,0);
150:         
151:         /* 11. 前进700 */
152:         car_operator(go,0,0,700);
153:         
154:         /* 12. 循迹+前进，速度1，循迹脉冲2000，前进250 */
155:         car_operator(no,1,2000,250);
156:         
157:         /* ==================== 摄像头识别任务 ==================== */
158:         /* 设置80秒超时 */
159:         TICK_TIM = rt_tick_get() + 80000;
160:         
161:         /* 启动摄像头模式1 */
162:         camera(1);
163:         
164:         /* TFT屏幕显示图像模式2 */
165:         mk_multinfodisplay_to_image_mode('A', 2);
166:         
167:         /* 等待3秒稳定 */
168:         rt_thread_mdelay(3000);
169:         
170:         /* 循环识别(直到超时或全部识别完成) */
171:         while (TICK_TIM > rt_tick_get())
172:         {
173:             /* ----- 识别车牌 ----- */
174:             if (Plate[0] == 0 && Plate[1] == 0)
175:             {
176:                 if (PlateRecognition_blue(Plate, Type) == 1)
177:                 {
178:                     rt_kprintf("车牌:%s\n", Plate);
179:                     ESC = ESC | 0x01;  // 设置完成标志
180:                 }
181:             }
182:             
183:             /* ----- 识别车辆类型 ----- */
184:             if (motorcycle == 0 && bike == 0 && sedan == 0 && truck == 0)
185:             {
186:                 if (RecognitionCar(&motorcycle, &bike, &sedan, &truck) == 1)
187:                 {
188:                     rt_kprintf("摩托:%d\r自行车:%d\r小轿车:%d\r卡车:%d\r\n", 
189:                                motorcycle, bike, sedan, truck);
190:                     ESC = ESC | 0x02;
191:                 }
192:             }
193:             
194:             /* ----- 图形识别(OCR) ----- */
195:             if ((ESC & 0x04) == 0 && RecognitionOCR_Judge_character() == 1)
196:             {
197:                  if (RecognitionGraph(GraphData[Graph]) == 1)
198:                  {
199:                      ESC = ESC | 0x04;
200:                      Graph++;
201:                  }
202:             }
203: 
204:              /* ----- 识别行人和口罩 ----- */
205:              if (pedestrian == 0 && mack == 0)
206:              {
207:                  if (RecognitionPedestrianMask(&pedestrian, &mack) == 1)
208:                  {
209:                      pedestrian = pedestrian + mack;
210:                      rt_kprintf("行人%d\n", pedestrian);
211:                      ESC = ESC | 0x08;
212:                 }
213:             }
214: 
215:              /* 全部识别完成则退出 */
216:              if (ESC == 0x0f)
217:                  break;
218:              
219:              /* 每3秒更新一次显示 */
220:              mk_multinfodisplay_to_image_mode('A', 2);
221:              rt_thread_mdelay(3000);
222:         }
223:         
224:         /* ==================== 统计数据处理 ==================== */
225:         /* 颜色统计 */
226:         for (int i = 0; i < Graph; i++)
227:         {
228:             A += GraphData[i][0][3];
229:             B += GraphData[i][4][1];
230:             C += GraphData[i][3][4];
231:             D += GraphData[i][2][0];
232:         }
233:         
234:         /* 找最多颜色 */
235:         XX = FindMaxColorOccurrences(GraphData, Graph);
236:         rt_kprintf("A:%d,B:%d,C:%d,D:%d,XX:%d\n", A, B, C, D, XX);
237:         
238:         /* HEX格式显示结果 */
239:         mk_multinfodisplay_to_mode_hex('A', A << 20 | B << 16 | C << 12 | D << 8 | to_hex_code(XX));
240: 
241:         /* ==================== 动作执行 ==================== */
242:         /* 右转x2 */
243:         car_operator(right_MP,0,0,0);
244:         car_operator(right_MP,0,0,0);
245:         
246:         /* 左转45度 */
247:         car_operator(hf_left,0,0,0);
248:         
249:         /* 显示识别到的车辆类型 */
250:          if (motorcycle != 0)
251:              ltxs_zdy((uint8_t *) "摩托车", 6); //显示摩托车
252:          else if (bike != 0)
253:              ltxs_zdy((uint8_t *) "自行车", 6); //显示自行车
254:          else if (sedan != 0)
255:              ltxs_zdy((uint8_t *) "小轿车", 6); //显示小轿车
256:          else if (truck != 0)
257:              ltxs_zdy((uint8_t *) "卡车", 4); //显示卡车
258:          else
259:              ltxs_zdy((uint8_t *) "自行车", 6);
260:         
261:         /* 延时4秒 */
262:         rt_thread_mdelay(4000);
263:         
264:         /* 右转45度+右转90度 */
265:         car_operator(hf_right,0,0,0);
266:         car_operator(right_MP,0,0,0);
267:         
268:         /* 道闸显示车牌 */
269:         mk_gate_to_license_plate_string((char *) Plate);
270:         
271:         /* 语音播报 */
272:         YY1_Play_Zigbee("请前方车辆驶离");
273:         
274:         /* 循迹+前进 */
275:         car_operator(no,1,2000,0);
276:         car_operator(go,0,0,250);
277: 
278:          /* 右转90度 */
279:          car_operator(right_MP,0,0,0);
280:         
281:         /* 延时4秒 */
282:          rt_thread_mdelay(4000);
283:         
284:          /* 光照检测 */
285:          Inf_init = Light_Inf(Inf);
286:          /* 根据光照值播放语音 */
287:          if(Inf==4){
288:              BKRC_Voice_broadcast(3);
289:          }
290:          else {
291:              BKRC_Voice_broadcast(4);
292:         }
293:         
294:         /* 摄像头模式2 */
295:         camera(2);
296:         
297:         /* 左转90度x2 */
298:         car_operator(left_MP,0,0,0);
299:         car_operator(left_MP,0,0,0);
300: 
301:         /* 循迹500 */
302:         car_operator(no,1,500,0);
303: 
304:         /* 延时3秒 */
305:         rt_thread_mdelay(3000);
306:         
307:         /* ==================== 光伏板检测 - 模式1 ==================== */
308:         if (Photovoltai_cpanel() == RT_TRUE) //光伏
309:         {
310:           /* 设置光伏板模式1 */
311:           set_Photovoltaic_panel_mode(1, 1);
312:           
313:           /* 35秒超时检测 */
314:           TICK_TIM = rt_tick_get() + 35000;
315:           rt_thread_mdelay(30000);
316:           while (TICK_TIM > rt_tick_get())
317:           {
318:               rt_thread_mdelay(100);
319:               if (mv1268Data.ID[1] == 0)
320:                   break;
321:           }
322:         }
323:         
324:         /* 延时3秒 */
325:         rt_thread_mdelay(3000);
326:         
327:         /* 循迹+直行 */
328:         car_operator(no,1,2000,250);
329:         car_operator(no,1,700,0);
330: 
331:         /* 延时3秒 */
332:         rt_thread_mdelay(3000);
333:         
334:         /* ==================== 光伏板检测 - 模式2 ==================== */
335:         if (Photovoltai_cpanel() == RT_TRUE) //光伏
336:         {
337:             /* 设置光伏板模式2 */
338:             set_Photovoltaic_panel_mode(2, 1);
339:             TICK_TIM = rt_tick_get() + 35000;
340:             rt_thread_mdelay(30000);
341:             while (TICK_TIM > rt_tick_get())
342:             {
343:                 rt_thread_mdelay(100);
344:                 if (mv1268Data.ID[1] == 0)
345:                     break;
346:             }
347:         }
348:         
349:         /* 延时3秒 */
350:         rt_thread_mdelay(3000);
351:         
352:         /* 摄像头模式3 */
353:         camera(3);
354:         
355:         /* 循迹2000 */
356:         car_operator(no,1,2000,0);
357: 
358:         /* ==================== 超声波测距与显示 ==================== */
359:          /* 测距 + 修正值25cm */
360:              dis=ranging_more()+25;
361:              h=dis/100;
362:              
363:              /* 数码管显示距离 */
364:              mk_display_to_mode_distance(dis);
365:              
366:              /* 语音播报 */
367:              YY1_Play_Zigbee("请前方车辆保持车距");
368:              
369:              /* 延时2秒 */
370:              rt_thread_mdelay(2000);
371:              
372:              /* 前进250 */
373:              car_operator(go,0,0,250);
374:              
375:              /* 左转90度 */
376:              car_operator(left_MP,0,0,0);
377:              
378:              /* 循迹2000 */
379:              Car_Track_RFID(40,2000);
380:              
381:              /* 前进250 */
382:              Car_Go_RFID(40,250);
383:              
384:              /* 延时3秒 */
385:              rt_thread_mdelay(3000);
386:              
387:              /* ==================== 交通灯识别 ==================== */
388:              /* 识别交通灯A */
389:              Traffic_light_recognition('A');
390:              
391:              /* 循迹+前进 */
392:              car_operator(no,1,2000,250);
393:              car_operator(left_MP, 0, 0, 0);
394:                 
395:                 /* 摄像头模式2 */
396:                 camera(2);
397: 
398:                 /* 延时3秒 */
399:                 rt_thread_mdelay(3000);
400: 
401:                 /* ==================== 光伏板检测 - 模式3 ==================== */
402:                 if (Photovoltai_cpanel() == RT_TRUE) //光伏
403:                 {
404:                   /* 设置光伏板模式3(x2发送确保可靠) */
405:                   set_Photovoltaic_panel_mode(3, 1);
406:                   rt_thread_mdelay(100);
407:                   set_Photovoltaic_panel_mode(3, 1);
408:                   
409:                   /* 35秒超时 */
410:                   TICK_TIM = rt_tick_get() + 35000;
411:                   rt_thread_mdelay(30000);
412:                   while (TICK_TIM > rt_tick_get())
413:                   {
414:                       rt_thread_mdelay(100);
415:                       if (mv1268Data.ID[1] == 0)
416:                           break;
417:                   }
418:                 }
419:                 
420:                 /* 延时3秒 */
421:                 rt_thread_mdelay(3000);
422:                 
423:                 /* 循迹+直行 */
424:                 car_operator(no,1,2000,250);
425:                 
426:                 /* 左转90度 */
427:                 car_operator(left_MP,0,0,0);
428:                 
429:                 /* 停止 */
430:                 car_operator(no,0,0,300);
431:                 
432:                 /* 后退800 */
433:                 car_operator(back,0,0,800);
434:                 
435:                 /* 关闭计时器 */
436:                 mk_display_to_mode_timer(0);
437: 
438: 
439:         /* 任务完成，状态+1 */
440:         AoutTick++;
441:         break;
442:         
443:     /* ==================== 其他状态处理 ==================== */
444:     case 2:
445:         AoutTick++;
446:         break;
447:     case 3:
448:         AoutTick++;
449:         break;
450:     case 4:
451: 
452:         AoutTick++;
453:         break;
454:     case 5:
455:         AoutTick++;
456:         break;
457:     case 6:
458:         AoutTick++;
459:         break;
460:     case 8:
461:         AoutTick++;
462:         break;
463:     case 9:
464:         AoutTick++;
465:         break;
466:     case 10:
467:         AoutTick++;
468:         break;
469:     case 11:
470:         AoutTick++;
471:         break;
472:     case 12:
473:         AoutTick++;
474:         break;
475:     case 13:
476:         AoutTick++;
477:         break;
478:     case 14:
479:         AoutTick++;
480:         break;
481:     case 15:
482:         AoutTick++;
483:         break;
484:     }
485: }
```

---

## 第五部分：主任务线程 thread_usrt_entry (第353-484行)

```c
353: /*
354:  * @brief 主任务线程入口函数
355:  * @param parameter 传递给线程的参数(未使用)
356:  * 功能:
357:  *   1. 处理AoutTick状态机
358:  *   2. 周期性上报摄像头数据
359:  *   3. 处理WiFi指令
360:  *   4. LED状态指示
361:  */
362: void thread_usrt_entry(void* parameter)
363: {
364:     /* 获取系统滴答作为时间基准 */
365:     unsigned int start_time = rt_tick_get();
366:     
367:     /* 主循环 */
368:     while (1)
369:     {
370:         /* 根据任务标记执行任务 */
371:         switch (AoutTick)
372:         {
373: 
374:         /*==================== 状态2: 太阳能板检测模式 ====================*/
375:         case 2:
376:             /* 防止重复执行 */
377:             if(flag == 0)
378:             {
379:                 flag = 1;
380:                 
381:                 /* 启动摄像头模式2 */
382:                 camera(2);
383:                 
384:                 /* 前进1000 */
385:                 car_operator(go, 0, 0, 1000);
386:                 
387:                 /* 延时3秒 */
388:                 rt_thread_mdelay(3000);
389:                 
390:                 /* 检测太阳能光伏板 */
391:                 if (Photovoltai_cpanel() == RT_TRUE) //光伏
392:                 {
393:                   /* 设置模式1 */
394:                   set_Photovoltaic_panel_mode(1, 1);
395:                   
396:                   /* 10秒超时 */
397:                   TICK_TIM = rt_tick_get() + 10000;
398:                   rt_thread_mdelay(8000);
399:                   while (TICK_TIM > rt_tick_get())
400:                   {
401:                       rt_thread_mdelay(100);
402:                       if (mv1268Data.ID[1] == 0)
403:                           break;
404: 
405:                   }
406:                }
407: 
408:                 /* 标记需要步骤1数据 */
409:                 g_current_step = 1;
410:                 g_has_data_for_step = false;
411: 
412:                 /* 循环等待WiFi数据，最多20秒 */
413:                 for(int i = 0; i < 20; i++)
414:                 {
415:                     rt_kprintf("第%d次等待\n",i);
416:                     if(g_has_data_for_step)  /* 已收到数据 */
417:                     {
418:                         rt_kprintf("成功得到数据%d\n",g_temp_diff);
419: 
420:                         break;
421:                     }
422:                     rt_thread_mdelay(1000);
423:                 }
424: 
425:                 /* 延时1秒 */
426:                 rt_thread_mdelay(1000);
427: 
428:                 /* 构建显示字符串 */
429:                 data[18] = (g_temp_diff / 10) + '0';  /* 十位 */
430:                 data[19] = (g_temp_diff % 10) + '0';  /* 个位 */
431:                 data[20] = '\0';  /* 结束符 */
432:                 
433:                 /* 打印显示 */
434:                 rt_kprintf("数据:%s\n",data);
435: 
436:                 /* 延时8秒 */
437:                 rt_thread_mdelay(8000);
438:                 
439:                 /* 根据温差判断动作 */
440:                 if(g_temp_diff >= 10)  /* 温差>=10 */
441:                 {
442:                     /* 文本检测 */
443:                     ATK_MV1268D_TxT_Check(0,1);
444:                     BEEP_bibi();        /* 蜂鸣器报警 */
445:                     rt_thread_mdelay(100);
446:                     ATK_MV1268D_TxT_Check(0,1);
447:                     LED1_ON();         /* LED1点亮 */
448:                     rt_kprintf("123");
449:                 }
450:                 else {  /* 温差<10 */
451:                     rt_thread_mdelay(1000);
452:                     rt_kprintf("321");
453:                 }
454: 
455:                 /* 延时10秒 */
456:                 rt_thread_mdelay(10000);
457:                 
458:                 /* 前进800 */
459:                 car_operator(go, 0, 0, 800);
460:                 
461:                 /* 延时5秒 */
462:                 rt_thread_mdelay(5000);
463:                 
464:                 /* 光伏板模式2检测 */
465:                 if (Photovoltai_cpanel() == RT_TRUE)
466:                 {
467:                   set_Photovoltaic_panel_mode(2, 1);
468:                   TICK_TIM = rt_tick_get() + 15000;
469:                   rt_thread_mdelay(10000);
470:                   while (TICK_TIM > rt_tick_get())
471:                   {
472:                       rt_thread_mdelay(100);
473:                       if (mv1268Data.ID[1] == 0)
474:                           break;
475:                   }
476:                 }
477: 
478:                 /* 前进800 */
479:                 car_operator(go, 0, 0, 800);
480:             }
481:             
482:             /* 循环检测ESP32面板 */
483:             while(1)
484:             {
485:                 if(esp32_cpanel() == RT_TRUE)
486:                 {
487:                     rt_thread_mdelay(2000);
488:                     set_Photovoltaic_panel_mode(3, 1);
489:                 }
490:             }
491: 
492: 
493:             break;
494:             
495:         /*==================== 状态3: 光伏板模式3 ====================*/
496:         case 3:
497:             set_Photovoltaic_panel_mode(3, 1);
498: 
499:             break;
500:             
501:         /*==================== 状态4: 光伏板模式2 ====================*/
502:         case 4:
503:             set_Photovoltaic_panel_mode(2, 1);
504: 
505:             break;
506:         }
507:         
508:         /* 延时100ms降低CPU占用 */
509:         rt_thread_mdelay(100);
510:         
511:         /* 周期性任务：每秒上报摄像头数据 */
512:         if (rt_tick_get() - start_time > 1000)
513:         {
514:             start_time = rt_tick_get();
515:             
516:             /* 遍历4个摄像头 */
517:             for (int i = 1; i <= 4; i++)
518:             {
519:                 /* 检查数据有效且未超时 */
520:                 if (mv1268Data.TimID[i - 1] != 0 && mv1268Data.TimID[i - 1] + 1000 > rt_tick_get())
521:                 {
522:                     /* 填充WiFi数据帧 */
523:                     wifi_data[2] = i;                                      /* 摄像头ID */
524:                     wifi_data[3] = 1;                                      /* 标志位 */
525:                     wifi_data[4] = mv1268Data.ID[i - 1] == 1 ? 1 : 0;     /* 类型1 */
526:                     wifi_data[5] = mv1268Data.ID[i - 1] == 2 ? 1 : 0;     /* 类型2 */
527:                     mv1268Data.TimID[i - 1] = 0;                           /* 清零 */
528:                     wifi_data[6] = send_verify(wifi_data);                 /* 校验和 */
529:                     
530:                     /* 通过WiFi发送 */
531:                     WifiWriteByte(wifi_data, 8); 
532:                 }
533:             }
534:         }
535:         
536:         /* LED4状态指示(闪烁) */
537:         LED4_NOT()
538:         ;
539:         
540:         /* 检查WiFi接收指令 */
541:         Can_WifiRx_Check();
542: 
543:         /* 调用tick函数(备用) */
544: //        tick();
545:         ;
546:     }
547: }
```

---

## 函数功能速查表

### 循迹与运动函数

| 函数名 | 功能 |
|--------|------|
| `Car_Track_RFID(speed, angle)` | 循迹+RFID检测前进 |
| `Car_Go_RFID(speed, angle)` | 位置控制前进+RFID |
| `car_operator(type, track, mp, go_mp)` | 综合运动操作 |

### 通信函数

| 函数名 | 功能 |
|--------|------|
| `mk_gate_to_license_plate_string(str)` | 道闸显示车牌 |
| `YY1_Play_Zigbee(text)` | ZigBee语音播报 |
| `mk_display_to_mode_timer(mode)` | 计时器控制 |
| `mk_display_to_mode_distance(mm)` | 距离显示 |
| `mk_multinfodisplay_to_mode_hex(...)` | HEX显示 |

### 识别函数

| 函数名 | 功能 |
|--------|------|
| `PlateRecognition_blue(buf, type)` | 车牌识别 |
| `RecognitionCar(..)` | 车辆类型识别 |
| `RecognitionGraph(buf)` | 图形识别 |
| `RecognitionPedestrianMask(..)` | 行人口罩识别 |
| `Photovoltai_cpanel()` | 光伏板检测 |
| `Traffic_light_recognition('A')` | 交通灯识别 |
| `Light_Inf(&val)` | 光照检测 |
| `ranging_more()` | 超声波测距 |

### 控制函数

| 函数名 | 功能 |
|--------|------|
| `camera(mode)` | 摄像头模式切换 |
| `set_Photovoltaic_panel_mode(m, v)` | 光伏板模式设置 |
| `mk_alarm_to_modify(...)` | 报警台密码修改 |
| `BEEP_bibi()` | 蜂鸣器响 |
| `LED1_ON()/LED4_NOT()` | LED控制 |

---

## car_operator参数说明

```c
enum operator {
    left,      // 左转
    left_MP,   // 左转90度(过路口)
    right,     // 右转
    right_MP,  // 右转90度(过路口)
    back,     // 后退
    hf_left,  // 左转45度(半转)
    hf_right, // 右转45度(半转)
    go,      // 前进
    no       // 停止
};
```

参数: `car_operator(操作枚举, 循迹次数, 循迹脉冲, 前进脉冲)`

---

**文档版本**: 1.0  
**更新时间**: 2024年  
**说明**: 本文档对USER.c每一行代码进行详细解读，方便学习和二次开发