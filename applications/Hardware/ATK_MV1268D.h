/*
 * ATK_MV1268D.h
 *
 * created: 2024/10/16
 *  author: 
 */

#ifndef _ATK_MV1268D_H
#define _ATK_MV1268D_H

#ifdef __cplusplus
extern "C" {
#endif
void set_Photovoltaic_panel_mode(unsigned char ATK_MV1268D_address, unsigned charFeature);
void uart_thread_entry(void *parameter);
void ATK_MV1268D_Tx_Check(unsigned char ATK_MV1268D_address, unsigned charFeature);
void ATK_MV1268D_init(void);
void ATK_MV1268D_TxT_Check(unsigned char ATK_MV1268D_address, unsigned charFeature);

struct mv1268 {
    volatile char ID[4],setID[4];
    rt_tick_t TimID[4];
};
extern struct mv1268 mv1268Data;
#ifdef __cplusplus
}
#endif

#endif // _ATK_MV1268D_H

