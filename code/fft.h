#ifndef __FFT_H
#define __FFT_H



#include "fun.h"

void fft_2(float32_t *fft_input_2,float32_t *fft_output_2,uint16_t *adc_in_2);
void Init_Hanning_Window(void);
void fft_1(float32_t *fft_input_1,float32_t *fft_output_1,uint16_t *adc_in_1);
void generate_flat_top_window(int N);
void flattop(uint16_t Length);
#endif



