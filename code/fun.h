#ifndef __FUN_H
#define __FUN_H

#include "main.h"
#include "adc.h"
#include "dma.h"
#include "memorymap.h"

#include "tim.h"
#include "usart.h"
#include "gpio.h"
#include "usart.h"

#include "stdio.h"
#include "arm_math.h"
#include "arm_const_structs.h"
//#include "AD9834.h"
#include "bisai.h"
#include "stdio.h"
#include "string.h"
#include "lvbo.h"
#include "fft.h"
#include "suanfa.h"
#include "ad9834.h"
#define fft_size  ((uint32_t)1024)
void send_cmd(uint8_t addr, uint64_t data);
void uart_rac(void);
extern uint8_t tigao_flag;
extern uint8_t state_flag;
extern uint8_t rac_buffer[50];
extern uint16_t BESSEL_TABLE_LEN;
void Send_ADC_Array(uint16_t* data, uint16_t len);
extern uint8_t rx_ready_flag;
extern uint8_t rac_buffer_4[50];
void UART_SendData_chuankopin(int sample_count,float32_t *adc_data_2);
extern float cap_value_1,cap_value_2,cap_xaingwei;
extern float ture_dianya;
extern float ture_fudu;
extern float ture_fudu_state;
extern float ture_dianya_state;
extern uint8_t state_ut;
#endif


