#ifndef ALGORITHM_H_
#define ALGORITHM_H_

#include <stdio.h>
#include <stdlib.h>
#include <ctype.h>
#include <string.h>
#include <math.h>
#include <stddef.h>
#include <stdbool.h>

void Get_Number( char *input, char *output);
char* extractDeepestData( char* input, const char* startSymbol, const char* endSymbol, int nth);
void Get_NumAndOper( char *input, char *output);
double evaluateExpression(char *expr);
void GET_valid_RFID(char *RFID,char *output);
void extract_chars(const char *input, char *result);
char transform_char(char ch);
void transform_string( char *input, char *output);

//////////////////////////////////////////////////////////////////
int Retu_abs_value(char * p1,char*p2);
int sumber(const char* str);
char GetAscii(const char *instring, int len, char *outstring);
int RFID3_4_25(char*str1);
/////////////////////////////////////////////////
extern const unsigned char ITA1[36];
extern const unsigned char ITA2[36][7];
int rfid_card_handle_task4(char *infoA, char *infoB);
void rfid_card_handle_task11(char *card1, char *card2_1, char *card2_2, int *x, int *z);
void rfid_card_handle_task11_get_key(char *card1, uint8_t *key);


/**
 *                                                  Base Function
 *   *******************************************************************************************************************|
 * */
  int to_hex(int dec);
  int to_dec(int hex);
  int is_upper(const char asc);
  int is_lower(const char asc);
  int is_number(const char asc);
  int is_hex(const char chr);
  int is_symbol(const char asc);
  int is_prime(int n);
  int is_leap_year(int year);
  char to_char(const int num);
  int to_number(const char asc);
  int to_normal_number(const char * __s);
  float str_operator(const char *expr);
  int maxProfit(int prices[], int n);
  int to_base64(char asc);
  char base64_to(int val);
  unsigned char get_approach_val(unsigned char*buf, int buf_len, int app_val);
  void get_bitval(const int var, int *bit_buf, int bit_len);
  int num_add(int x, int y);
  int str_hex_anlyze(const char *__s);
  void sort(char *buf, int size, int u);
/**
 *                                                  String Handle Function
 *   *******************************************************************************************************************|
 * */
  char *str_get_internal_sub(const char *__s, char *buf, const char *l_sig, const char *r_sig, int skip, int empty);
  char* str_get_chrs(const char *__s, char *buf, int upper, int lower, int num, int sign);
  int str_get_sub_num(const char *__s, const char *sub);
  int str_get_chr_num(const char *__s, const char chr);
  char* str_del_sub(char *__s, const char *sub);
  char* str_insert_sub(char *__s, int index, const char *sub);
  char* str_replace_sub(char *__s, const char * olds, const char *news);
  char* str_replace_chr(char *__s, const char olds, const char news);
  char *str_del_type_chrs(char *__s, const char type);
  char str_get_max_chr(const char *__s, int upper, int lower, int num, int sign);
  char str_get_min_chr(const char *__s, int upper, int lower, int num, int sign);
  int str_get_type_num(const char *__s, const char type);
  char* str_find_chr(const char *__s, const char chr);
  void str_get_count_type(const char *__s, int *upper, int *lower, int *num, int *sign);
  char *str_set(char *__s);
  int str_find_peripheral_chr(const char *__s, const char *l_sig, const char *r_sig, const char chr);



  void bubbleSort(int arr[], int n, int ascending);



  void task2_handle(char *qrr, char *qrg, char *qrb, char *qry, unsigned char *cmd);
  void task7_handle(char *qr_data, unsigned char *cmd);
  int Get_Number_int(char*p, char*relust);
  void LFSR(char *Y,char *D,int *out);


  ////////////****************** 7.25 第三模块 任务二*********************///////////////////
  char to_ascii(int dec);
  void qr_get_data(char *qr_data, unsigned char cmd[]);


 ///////////////////////////////////////8.13第二模块////////////////////////////////////

  void RFID1_second( char *str,char *output);
  void jingtai7_second(char *str, char *output);
  void RFID2_second( char *str,char *output);
  char renwu12_second(char * _s, char * str);


  int RW2_RFID(char *rfid1, char *rfid2, char *rfid3);
#endif
